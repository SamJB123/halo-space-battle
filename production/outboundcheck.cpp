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
    int ok=0;
    float gapMin[3][110],nearAt[3][110];
    for(auto &a:gapMin)for(auto &x:a)x=1e8f;
    float minLeg=1e9;
    for(int step=0;step<47*120;step++){
        float r=120.28f+step/120.f,u=Closing::orbit(r),t=u-17.28f;
        for(int i=0;i<3;i++){
            auto p=Closing::runningHome(r,i);
            Box jet={i==2?v(18,9,11):v(34,11,38),p};
            auto record=[&](int id,Pose h){
                V point=h.b.inv(p.p-h.p);
                float dist=length(simd_max((simd_abs(point)-size(id)),O));
                if(dist<gapMin[i][id]){gapMin[i][id]=dist;nearAt[i][id]=r;}
                if(dist>72)return;
                V w;
                if(gap(jet,{size(id),h},w)>=0)ok++;
            };
            for(int id=0;id<Total;id++){
                if(!present(id,t))continue;
                record(id,Theatre::shipAt(id,t));
            }
            record(100,cairo);
            for(int j=0;j<i;j++)minLeg=std::min(minLeg,length(p.p-Closing::runningHome(r,j).p));
        }
    }
    printf("Overlaps %d  formation %.1f\n",ok,minLeg);
    for(int i=0;i<3;i++){
        for(int id=0;id<110;id++)if(gapMin[i][id]<282||id==Amber)printf("%d vs %d %.3f   %.3f\n",i,id,gapMin[i][id],nearAt[i][id]);
    }
}
