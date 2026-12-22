#pragma once
#include "moncton.hpp"
// Tick-local coordinates. The same axes drive mesh, spring travel,
// electrode trajectories, debris release and the pressure skirt.
namespace Grapple {
constexpr int blades=3;
constexpr float reach=13.71f, throat=5.16f, head=32.36f;
constexpr float nested=28.29f, onset=.196f, complete=2.635f, index=.247f;
inline float sweep(float age){
    // Lead in and out over a few degrees. Most of the cut has a
    // constant feed rate, then the kerfs overlap before release.
    float u=lin(age,onset,complete);
    return .81f*u+.19f*smooth(u);
}
inline float angle(float age){return index+tau/3*1.024f*sweep(age);}
inline float clocking(int arm){return arm==0?PI:(arm==1?1.397f:-1.397f);}
inline V tine(int arm){return rx(clocking(arm))*Y*reach;}
inline V electrode(int k){return rx(k*tau/3)*Y*throat;}
inline V datum(int i){
    int k=(i/3)%2?-1:1;
    switch(i/6){
        case 0:return v(62.52,k*110,350);
        case 1:return v(62.52,k*110,-350);
        default:return v(57.44,k*184.77,76.54);
    }
}
// A projection of the actual station skin, kept in the frame of a
// latched craft. No hand-authored plane. Store only candidate triangles
// in the footprint of the loading arm. Decals do not carry load.
struct Skin {
    struct Facet{
        V a,dy,dz;
        float depth(float y,float z,float limit)const{
            float y0=y-a.y,z0=z-a.z;
            float u=dy.y*y0+dy.z*z0,v=dz.y*y0+dz.z*z0;
            constexpr float eps=.000008f;
            if(u<-eps||v<-eps||u+v>1.f+eps)return limit;
            return std::min(limit,a.x+u*dy.x+v*dz.x);
        }
    };
    array<vector<Facet>,6> patch;
    Skin(){
        Yard m("Mount");m.station(true);
        for(int id=0;id<6;id++){
            auto& face=patch[id];
            V base=datum(id*3);
            for(int i=0;i<m.verts.size();i+=3){
                int mat=int(m.verts[i].attrib.z);
                if((mat>=STENCIL&&mat<=GLYPH)||mat==EAGLE||mat==ROUNDEL)continue;
                auto local=[&](V p){return v(base.x-p.y,-p.x-base.y,base.z-p.z);};
                V a=local(m.verts[i].p),b=local(m.verts[i+1].p),c=local(m.verts[i+2].p);
                V lo=simd::min(a,simd::min(b,c)),hi=simd::max(a,simd::max(b,c));
                if(lo.x>47||hi.x<26||lo.y>16||hi.y<-16||lo.z>16||hi.z<-16)continue;
                b-=a;c-=a;
                float det=b.y*c.z-b.z*c.y;
                if(fabsf(det)<.000001f)continue;
                face.push_back({a,v(b.x,c.z/det,-c.y/det),v(c.x,-b.z/det,b.y/det)});
            }
        }
    }
    float distance(int id,V offset)const{
        float depth=1.e6f;
        for(auto &f:patch[id/3])depth=f.depth(offset.y,offset.z,depth);
        assert(depth>26&&depth<47);
        return depth;
    }
};
inline float depth(int j,V offset){
    static const Skin surface;
    return surface.distance(j,offset);
}
inline V edge(int j,V p){
    return v(depth(j,p),p.y,p.z);
}
inline float stroke(float age){
    // The spring receives the incoming 27 m/s and stops the mass over
    // 1.32 m, without pausing at the first touch of the hooks.
    float u=lin(age,0.f,.087f);
    return 1.32f*sq(1-u)*(1+(2.f-27.f*.087f/1.32f)*u)+.28f*bell(age,.162f,.059f);
}
inline float cutterX(float age){
    return nested+(head-nested)*s(age,-.537f,.146f)+stroke(age)*s(age,-.47f,0.f);
}
inline float sealExtension(float age){return s(age,complete+.031f,3.237f);}
inline float anchorX(int j,int arm,float age){
    return 28.6f+(depth(j,tine(arm))+.09f-28.6f+stroke(age))*s(age,-.692f+.04f*arm,-.021f);
}
inline V bowJet(float k){return v(26.27,2.47,k*14.692);}
// A chamfered panel cut from a cylindrical sleeve. Include both
// flanks, even on the underside of the grapple caught in silhouette.
inline void shell(Mesh& m,float start,float end,float angle,float span,float r,float top,int mat,float val=1,float taper=0){
    int n=std::max(3,int(span*(m.lod?9:29)));
    auto point=[&](float t,float angle,float radius){
        return v(start+(end-start)*t+(t*taper)*fabsf(angle),radius*cosf(angle*span*.5f),radius*sinf(angle*span*.5f));
    };
    m.group({{},rx(angle)},[&]{
        auto roof=[&](float u,float v){return point(u,v*2-1,top);};
        m.grid(m.lod?2:7,n,mat,roof,val);
        for(float side:{-1.f,1.f}){
            float h=side>0;
            m.grid(1,n,mat,[&](float u,float v){return point(h,v*2-1,r+(top-r)*u);},val*.71f);
            m.quad(point(0,side,r),point(1,side,r),point(1,side,top),point(0,side,top),mat,val*.81f);
        }
    });
}
}
