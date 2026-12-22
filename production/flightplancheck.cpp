#include "shots.hpp"
#include <map>
#include <cstdio>
using namespace Cast;
// Screening test for the inertial plan. Keep every angular basis, including
// off-frame ships, and the projection of the oriented hull on all fifteen
// separating axes. Exact mesh tests in continuity.cpp run on the actual cut.
struct Box {
    V size; Pose at;
    float support(V n)const{return dot(simd_abs(at.b.inv(n)),size);}
};
static V size(int id){
    if(id>=100)return v(178,728,208);
    switch(model(id)){
        case MARATHON:return {600,186,154};
        case STALWART:return {242,72,78};
        case KET:return {895,164,449};
        default:return {2673,535,1140};
    }
}
struct Hit{
    float start=0,end=0,depth=-1,at=0;
    V axis;
};
inline float gap(const Box& a,const Box& b,V& witness){
    V delta=a.at.p-b.at.p;
    float depth=1e9;
    auto apart=[&](V axis){
        float l=length_squared(axis);if(l<1e-7)return false;
        float p=dot(delta,axis);
        float pad=a.support(axis)+b.support(axis)-fabsf(p);
        if(pad<0)return true;
        float d=pad/sqrtf(l);
        if(d<depth){depth=d;witness=(p<0?-axis:axis)/sqrtf(l);}
        return false;
    };
    auto r=a.at.b,s=b.at.b;
    for(auto n:{r.x,r.y,r.z,s.x,s.y,s.z})if(apart(n))return -1;
    for(auto n:{r.x,r.y,r.z})for(auto m:{s.x,s.y,s.z})if(apart(cross(n,m)))return -1;
    return depth;
}
int main(int argc,char**argv){
    float start=argc>1?atof(argv[1]):17.72f,end=argc>2?atof(argv[2]):234.2f;
    float hz=argc>3?atof(argv[3]):22;
    std::map<std::pair<int,int>,Hit> pairs;
    Box hulls[105];float radii[105];float speeds[105]={},angular[105]={},at[105]={},when[105]={};
    for(int i=0;i<105;i++){hulls[i].size=size(i);radii[i]=length(size(i));}
    int total=0;
    for(int j=0;j<=(end-start)*hz;++j){
        float t=start+j/hz;
        int n=0,ids[105];
        auto add=[&](int id,Pose p){
            auto old=hulls[id].at;
            if(j>0&&!(id>=Day&&id<Amber&&t<49.28f+1.f/hz)){
                float speed=length(p.p-old.p)*hz;
                if(speed>speeds[id]){speeds[id]=speed;at[id]=t;}
                float a=std::max({length(p.b.x-old.b.x),length(p.b.y-old.b.y),length(p.b.z-old.b.z)});
                a=2*asinf(std::min(.5f*a,1.f))*180/PI*hz;
                if(a>angular[id]){angular[id]=a;when[id]=t;}
            }
            hulls[id].at=p;
            for(int k=0;k<n;k++){
                int q=ids[k];
                if(length_squared(p.p-hulls[q].at.p)>sq(radii[q]+radii[id]))continue;
                V axis;
                float depth=gap(hulls[id],hulls[q],axis);
                if(depth>=0){
                    auto &h=pairs[{id,q}];
                    if(!h.start)h.start=t;
                    h.end=t;
                    if(depth>h.depth){h.depth=depth;h.at=t;h.axis=axis;}
                }
            }
            ids[n++]=id;
        };
        for(int id=0;id<Total;id++){
            bool alive=present(id,t);
            if(!alive||(id>=Day&&id<Amber&&t<49.28f))continue;
            add(id,Theatre::shipAt(id,t));
        }
        add(100,cairo);
        if(t<maltaBeat)add(101,malta);
        if(t<athensBeat)add(102,athens);
        for(int i:{0,1}){
            add(103+i,Theatre::gunToOrbit()*reserveGun(i));
        }
        total+=n;
    }
    for(auto [p,h]:pairs)
        printf("%3d %3d %6.2f %6.2f %6.2f  %5.1f   %5.2f %5.2f %5.2f\n",p.first,p.second,h.start,h.end,h.at,h.depth,h.axis.x,h.axis.y,h.axis.z);
    FILE *v=fopen("build/angular.txt","w");
    for(int i=0;i<Total;i++)fprintf(v,"%3d %6.1f %7.2f  %7.1f %7.2f\n",i,speeds[i],at[i],angular[i],when[i]);
    fclose(v);
    fprintf(stderr,"%d poses, %zu overlapping boxes\n",total,pairs.size());
    return pairs.size()>0;
}

