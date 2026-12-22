#pragma once
#include "stage.hpp"
// Split the existing Syfon model at the boundaries of the reactor group.
// Each edge is intersected in the undeformed carrier. Adjacent compartments
// therefore share the entire seam, down to the last vertex, before separation.
namespace Riven {
inline constexpr float aft=-1414, mid=-804, bow=-217;
inline float shear(V p){return p.x+.105f*p.z-.073f*p.y+42*sinf(.0121f*p.z+.014f*p.y)+26*cosf(.0411f*p.y-.008f*p.z);}
inline float shearY(V p){return p.y-34.f+26.7f*sinf(.0131f*p.z-.017f*p.x);}
inline float shearZ(V p){return p.z-28.f*cosf(.0164f*p.x+.021f*p.y);}
inline int which(V p){
    float x=shear(p);
    if(x<aft)return 0;
    if(x>=bow)return 1;
    return 2+int(x>mid)*4+int(shearY(p)>0)*2+int(shearZ(p)>0);
}
using Split=std::array<Mesh*,10>;
inline Vertex cutVertex(const Vertex& x,const Vertex& y,float u){
    auto n=x.n+(y.n-x.n)*u;
    return {x.p+(y.p-x.p)*u,length_squared(n)>1.e-6?norm3(n):x.n,x.attrib+(y.attrib-x.attrib)*u};
}
struct Polygon{
    int count=0;
    Vertex points[12];
    void append(const Vertex& v){points[count++]=v;}
    template<class F>
    void slice(Polygon& left,Polygon& right,F field)const{
        if(!count)return;
        Vertex last=points[count-1];float a=field(last.p);
        for(int i=0;i<count;i++){
            auto& v=points[i];float b=field(v.p);
            if((a<0)!=(b<0)){
                Vertex q=cutVertex(last,v,a/(a-b));
                left.append(q);right.append(q);
            }
            (b<0?left:right).append(v);
            last=v;a=b;
        }
    }
    void fill(Mesh* target)const{
        for(int i=2;i<count;i++){
           if(length_squared(cross(points[0].p-points[i-1].p,points[i].p-points[i-1].p))<1.e-11)continue;
           target->verts.insert(target->verts.end(),{points[0],points[i-1],points[i]});
        }
    }
};
inline void sever(const Mesh& from,Split part){
    for(size_t i=0;i<from.verts.size();i+=3){
        auto a=from.verts.data()+i;
        int n=which(a[0].p);
        if(n==which(a[1].p)&&n==which(a[2].p)){
            part[n]->verts.insert(part[n]->verts.end(),a,a+3);continue;
        }
        Polygon input;
        for(int k=0;k<3;k++)input.append(a[k]);
        Polygon stern,fore,first,rest;
        input.slice(stern,first,[](V p){return shear(p)-aft;});
        first.slice(rest,fore,[](V p){return shear(p)-bow;});
        stern.fill(part[0]);fore.fill(part[1]);
        Polygon decks[2];
        rest.slice(decks[0],decks[1],[](V p){return shear(p)-mid;});
        for(int i=0;i<2;i++){
            if(!decks[i].count)continue;
            Polygon level[2];
            decks[i].slice(level[0],level[1],shearY);
            for(int j=0;j<2;j++){
                Polygon side[2];
                level[j].slice(side[0],side[1],shearZ);
                for(int k=0;k<2;k++)side[k].fill(part[2+4*i+2*j+k]);
            }
        }
    }
}
// Longitudinal coolant loops, stacked internal bulkheads and transverse
// conveyors. The interior clearance shrinks toward the long forward neck.
struct Ribs: Mesh {
    using Mesh::Mesh;
    void populate(){
        Rng rand(458194);
        int rows=lod?22:42;
        float step=1536.f/rows;
        for(int j=0;j<=rows;j++){
            float x=-1530+j*step;
            float upper=65.f+55*s(x,-667.f,-136.f);
            float reach=776-(213*s(x,-1021,-1567)+392*s(x,-876,-57));
            float height=147+42*s(x,-1528,-964)-66*s(x,-763,-161);
            int slices=lod?9:15;
            for(int i=-slices;i<=slices;i++){
                float k=float(i)/slices;
                float h=height*sqrtf(1-k*k*.93);
                V c=v(x,upper,reach*k);
                box(c,{step*.89f,2*h,reach/slices*.917f},i%3?GILL:VANE,rand.f(.141,.48));
                box(c+X*(step*.475f),{step*.117f,2*h+3,reach/slices*.88f},i%4?STEEL:SKIN,rand.f(.16,.66));
                for(int g=-2;g<=2;g++){
                    float size=rand.f(.177f,.897f);
                    V h1=c+v(step*.55f,g*h*.352,rand.sym(reach/slices*.17));
                    box(h1,v(.11f*step,4.19f,reach/slices*size),rand.i(6)?BLACK:HOT,rand.f(.27,1.4));
                    if(!lod&&rand.i(3))box(h1+Y*4.13f,v(.178f*step,5.11f,reach/slices*.69),GILL,.5);
                }
                if(!lod){
                    box(c+Y*(h+1),v(step*1.341f,6.41f,4.31f),STEEL,.71);
                    box(c+Y*(h-11),v(9.1f,17.1f,reach/slices*1.21),BLACK);
                }
            }
        }
        for(int t=0;t<106;t++){
            V p={-1517,rand.f(-49,163),rand.sym(376)};
            float radius=rand.f(2.7,14);
            rod(p,p+X*1394,radius,rand.i(3)?VANE:STEEL,8);
            for(int j=0;j<11;j++){
                V q=p+X*(j*119.f);
                rod(q,q+X*21,radius*1.13f,rand.i(6)?STEEL:BLUE,8,-1,.51f);
            }
        }
    }
};
inline void make(vector<Mesh>& meshes){
    // Index the wet structure separately from the hull for TAA and shadows.
    int top=meshes.size();
    for(int i=0;i<10;i++)for(int level=0;level<3;level++)meshes.emplace_back("Carrier relic "+std::to_string(i),level);
    for(int level=0;level<2;level++){
        Split parts;
        for(int i=0;i<10;i++)parts[i]=&meshes[top+i*3+level];
        sever(meshes[SYFON*3+level],parts);
        Ribs reserve("Ribs",level);reserve.populate();
        sever(reserve,parts);
        // Lower armour envelopes the charge track. Preserve the actual
        // burst galleries behind the rim to keep the hole in both views.
        const auto& full=meshes[SYFON_FRAME*3+1];
        Mesh under("Pressure decks");
        for(size_t j=0;j<full.verts.size();j+=3){
            auto v=full.verts.data()+j;
            if(v[0].p.y<-80&&v[0].p.x< -329&&fabsf(v[0].p.z)<392)
                under.verts.insert(under.verts.end(),v,v+3);
        }
        sever(under,parts);
    }
}
}

