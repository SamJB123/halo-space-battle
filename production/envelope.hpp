#pragma once
#include "mesh.hpp"
// The same signed surface is sampled for the firing solutions and for
// the mesh drawn over a vessel. Coordinates and tolerances are metres.
namespace Veil {
enum Class {Ket,Syfon,Seraph};
inline const char *stem(Class tag){return tag==Ket?"ket":tag==Syfon?"syfon":"seraph";}
struct Grid {
    int nx,ny,nz;
    V lo,hi;
    float dx,clear;
    vector<float> data;
    Grid(Class tag){
        std::ifstream f("build/"+string(stem(tag))+".sdf",std::ios::binary);
        if(!f){fprintf(stderr,"Missing %s field. Rebuild with sh production/envelope.sh\n",stem(tag));abort();}
        int n[3];float a[5];f.read((char*)n,12);f.read((char*)a,20);
        nx=n[0];ny=n[1];nz=n[2];dx=a[3];clear=a[4];
        lo=v(a[0],a[1],a[2]);hi=lo+v(nx-1,ny-1,nz-1)*dx;
        data.resize(nx*ny*nz);
        f.read((char*)data.data(),data.size()*4);assert(f.good());
    }
    int index(int x,int y,int z)const{return (z*ny+y)*nx+x;}
    float sample(V p)const{
        V q=simd::clamp(p,lo,hi);
        float excess=length(q-p);
        q=(q-lo)/dx;
        int i=std::min(nx-2,int(q.x)),j=std::min(ny-2,int(q.y)),k=std::min(nz-2,int(q.z));
        q-=v(i,j,k);
        auto blend=[&](int at){
            float l=data[at]+(data[at+1]-data[at])*q.x;at+=nx;
            float h=data[at]+(data[at+1]-data[at])*q.x;
            return l+(h-l)*q.y;
        };
        int a=index(i,j,k);float b=blend(a),c=blend(a+nx*ny);
        return b+(c-b)*q.z+excess;
    }
    V normal(V p)const{
        auto component=[&](V r){return sample(p+dx*r*.767f)-sample(p-dx*r*.767f);};
        return norm3(v(component(X),component(Y),component(Z)));
    }
    V nearest(V p)const{
        for(int i=0;i<23;i++){
            float d=sample(p);
            if(fabsf(d)<.002f*dx)break;
            p-=normal(p)*d*.93f;
        }
        return p;
    }
    // Search only inside the volume. Sphere tracing finds the *first*
    // intersected shoulder, even when a ray cuts the shell many times.
    float contact(V start,V dir,float end)const{
        V u=dir;
        float lo0=0,hi0=end;
        for(int j=0;j<3;j++){
            if(fabsf(u[j])<1.e-7f){if(start[j]<lo[j]||start[j]>hi[j])return -1;}
            else{
                float a=(lo[j]-start[j])/u[j],b=(hi[j]-start[j])/u[j];
                lo0=std::max(lo0,std::min(a,b));hi0=std::min(hi0,std::max(a,b));
            }
        }
        float t=lo0;
        for(int i=0;i<160&&t<=hi0;i++){
            float d=sample(start+u*t);
            if(d<dx*.003f)return t;
            t+=std::max(d*.87f,dx*.001f);
        }
        return -1;
    }
    V first(V start,V target)const{
        V v0=norm3(target-start);float l=length(target-start);
        float t=contact(start,v0,l+length(hi-lo)*.36f);
        return t>=0?start+v0*t:nearest(target);
    }
    // Surface nets. The representative vertex in a crossed cell is
    // projected onto the implicit surface after edge averaging.
    void skin(Mesh& m,int h)const{
        struct Node{V p,n;};
        vector<int> grid(data.size(),-1);
        vector<Node> pts;
        const int a[3]={h,nx*h,nx*ny*h};
        int tail[8];V off[8];
        const float w=dx*h;
        for(int i=0;i<8;i++){
            tail[i]=((i&1)?a[0]:0)+((i&2)?a[1]:0)+((i&4)?a[2]:0);
            off[i]=v(i&1,(i>>1)&1,(i>>2)&1)*w;
        }
        auto add=[&](int i,int j,int k){
            for(int b:{i,j,k}){
                auto r=pts[b];
                m.vertex(r.p,r.n,PLASMA,1);
            }
        };
        for(int z=0;z<nz-h;z+=h)for(int y=0;y<ny-h;y+=h)for(int x=0;x<nx-h;x+=h){
            int at=index(x,y,z);float d0=data[at];
            if(fabsf(d0)>w*2.51f)continue;
            int mask=0;
            for(int j=0;j<8;j++)if(data[at+tail[j]]<0)mask|=1<<j;
            if(!mask||mask==255)continue;
            V center=O;int n=0;
            for(int j=0;j<8;j++)for(int step:{1,2,4}){
                if(j&step)continue;
                float l=data[at+tail[j]],r=data[at+tail[j+step]];
                if((l<0)==(r<0))continue;
                center+=off[j]+off[step]*(l/(l-r));n++;
            }
            V point=nearest(lo+v(x,y,z)*dx+center/float(n));
            int p=int(pts.size());grid[at]=p;
            pts.push_back({point,normal(point)});
            for(int j=0;j<3;j++){
                if((d0<0)==(data[at+a[j]]<0))continue;
                int b=a[(j+1)%3],c=a[(j+2)%3];
                int q=grid[at-b],r=grid[at-b-c],s=grid[at-c];
                assert(q>=0&&r>=0&&s>=0);
                if(d0>0)std::swap(q,s);
                if(length_squared(point-pts[r].p)<length_squared(pts[q].p-pts[s].p)){
                    add(p,q,r);add(p,r,s);
                }else{add(p,q,s);add(q,r,s);}
            }
        }
    }
};
#ifdef TRACE_SHIELD_USAGE
inline uint64_t lookups[3]={};
#endif
inline const Grid& field(Class tag){
#ifdef TRACE_SHIELD_USAGE
    ++lookups[int(tag)];
#endif
    if(tag==Ket){static const Grid a(Ket);return a;}
    if(tag==Syfon){static const Grid b(Syfon);return b;}
    static const Grid c(Seraph);return c;
}
inline Class type(float span){return span>2000.f?Syfon:span>100.f?Ket:Seraph;}
}


