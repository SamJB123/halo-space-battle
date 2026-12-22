#include "shots.hpp"
#include <map>
#include "sightlines.hpp"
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

bool test(const Sight::Query& mesh,int node,const Box& b){
    const auto& n=mesh.tree[node];
    V d=(n.box.hi-n.box.lo)*.5f; V p=n.box.lo+d,sep;
    if(gap({d,{p,ID}},b,sep)<0)return false;
    if(n.left>=0)return test(mesh,n.left,b)||test(mesh,n.right,b);
    return true;
}
int main(){
    vector<Mesh> all(RELIC*3,Mesh("tmp"));
    {Aux d("Day");d.syfon(); Section ins("deck",1);ins.core();
     all[SYFON*3]=std::move(d);all[SYFON_FRAME*3+1]=std::move(ins);}
    Riven::make(all);
    int calls=0,near=0;
    for(int i=0;i<10;i++){
        Sight::Query q(all[(RELIC+i)*3]);
        std::map<int,Hit> contacts;
        for(int step=0;step<2520;step++){
            float r=Closing::venting+step/120.f,u=Closing::orbit(r),t=u-17.28f;
            Pose d=flagship(u)*Closing::arc(i,r-Closing::collapse);
            auto record=[&](int id,Pose p,V dims){
                if(length_squared(p.p-d.p)>11500.f*11500.f)return;
                Box b={dims,Ventral::relative(d,p)};
                ++calls;
                if(!test(q,0,b))return;
                if(id==104){
                    // Treat the narrowest possible aperture from shade.metal as
                    // empty. Bound every point of the suit throughout the turn.
                    float pad=length(dims);V q=b.at.p-Daylight::wound;
                    V axis=Daylight::cutAxis();float z=dot(axis,q);
                    float throat=117.f*(1.08f-.23f-.095f-.065f)*(1-.43f*s(z+pad,0,425));
                    if(z-pad>-233&&z+pad<461&&length(q-axis*z)+pad<throat)return;
                }
                Hit& h=contacts[id];if(!h.start)h.start=r;
                h.end=r;
            };
            for(int id=0;id<Total;id++){
                if(id==Day||!present(id,t))continue;
                record(id,Theatre::shipAt(id,t),size(id));
            }
            record(100,cairo,size(100));
            for(int j=0;j<2;j++)record(105+j,Theatre::gunToOrbit()*reserveGun(j),size(100));
            for(int j=0;j<3;j++)record(120+j,Closing::runningHome(r,j),j==2?v(18,9,11):v(34,11,38));
            V star=Theatre::Keyes::star(r-Closing::core);
            if(r<Closing::touchdown)record(104,{star,ID},W*1.41);
        }
        for(auto& [id,h]:contacts){
            printf("Block %-2d vs %3d at %8.4f..%8.4f\n",i,id,h.start,h.end);near++;
        }
    }
    printf("Checks %d, investigate %d\n",calls,near);
}
