#pragma once
#include "mesh.hpp"
// Cutter, casing, rails and flight deck use one set of hardpoints.
inline V dock(int i){
    return v(-650+312*(i%3),-403+55*(i%3),i%2?350:-350);
}
inline V outerCradle(int i){
    return v(-1587+289*(i%3),-382-23*(i%3),i%2?649:-649);
}
namespace TransferBay {
constexpr float d0=-12.f, elbow=4.f, turn=204.f, head=421.f;
inline bool dogleg(int i){return i<6&&i%3==1;}
inline V anchor(int i){return i<6?dock(i):outerCradle(i-6);}
inline Basis axes(int i){return i%2?ID:ry(PI);}
inline float step(float y){return .813f*std::clamp(y-elbow,0.f,turn-elbow);}
inline V centre(float y,bool bend){return v(0,y,bend?step(y):0);}
inline V tube(int i,float y){return anchor(i)+axes(i)*centre(y,dogleg(i));}
// The flexure through each bend has the same slope as the trunk
// except within twelve metres of its shoulder. The moving racks follow
// the centre of the sleeve, with a gradual take-up into the next guide.
inline V guide(int i,float y){
    auto rounded=[](float h){
        if(h<=-9.f)return 0.f;
        if(h>=9.f)return h;
        return sq(h+9.f)/36.f;
    };
    float z=.813f*(rounded(y-elbow)-rounded(y-turn));
    return anchor(i)+Y*y+(dogleg(i)?axes(i)*Z*z:O);
}
constexpr float pitch=48.f;
inline float indexStroke(float now,float fired,float next){
    return s(now,fired+.276f,next-.043f);
}
// Subtract a convex length of shaft from the actual plating, preserving
// material and normal at every seam. The cut lies inside the casing.
inline void excavate(vector<Vertex>& verts,size_t start,int i,float y0,float y1){
    V foot=tube(i,y0),top=tube(i,y1);
    float h=y1-y0,dz=(top.z-foot.z)/h;
    constexpr float reach=76.2f;
    constexpr int facets=12;
    V bound=v(reach*1.06,0,reach*1.06);
    V low=simd_min(foot,top)-bound,high=simd_max(foot,top)+bound;
    V n[facets+2];float plane[facets+2];
    n[0]=-Y;plane[0]=0;n[1]=Y;plane[1]=h;
    for(int k=0;k<facets;k++){
        V q=ry(tau*k/facets)*X;
        n[k+2]=q-Y*(dz*q.z);plane[k+2]=reach;
    }
    auto touches=[&](V l,V r){
        return l.x<=high.x&&l.y<=high.y&&l.z<=high.z&&r.x>=low.x&&r.y>=low.y&&r.z>=low.z;
    };
    vector<Vertex> slivers;size_t keep=start;
    for(size_t j=start;j<verts.size();j+=3){
        V a=verts[j].p,b=verts[j+1].p,c=verts[j+2].p;
        if(!touches(simd_min(a,simd_min(b,c)),simd_max(a,simd_max(b,c)))){
            if(keep!=j)std::copy_n(&verts[j],3,&verts[keep]);
            keep+=3;continue;
        }
        Vertex p[24],out[24],in[24];
        std::copy_n(&verts[j],3,p);int count=3;
        for(int k=0;k<facets+2&&count>=3;k++){
            int r=0,t=0;
            for(int f=0;f<count;f++){
                auto &a=p[f],&b=p[(f+1)%count];
                float u=dot(a.p-foot,n[k])-plane[k],v=dot(b.p-foot,n[k])-plane[k];
                if(u>0)out[r++]=a;
                else in[t++]=a;
                if((u>0)!=(v>0)){
                    float s=u/(u-v);
                    Vertex x={a.p+(b.p-a.p)*s,norm3(a.n+(b.n-a.n)*s),a.attrib+(b.attrib-a.attrib)*s};
                    out[r++]=x;in[t++]=x;
                }
            }
            for(int f=1;f+1<r;f++){
                auto &a=out[0],&b=out[f],&c=out[f+1];
                if(length_squared(cross(b.p-a.p,c.p-a.p))>.0000001f)slivers.insert(slivers.end(),{a,b,c});
            }
            count=t;std::copy_n(in,t,p);
        }
    }
    verts.resize(keep);
    verts.insert(verts.end(),slivers.begin(),slivers.end());
}
inline void cut(vector<Vertex>& verts,size_t first){
    for(int i=0;i<12;i++){
        if(!dogleg(i)){excavate(verts,first,i,d0,head);continue;}
        excavate(verts,first,i,d0,elbow);
        excavate(verts,first,i,elbow,turn);
        excavate(verts,first,i,turn,head);
    }
}
}

