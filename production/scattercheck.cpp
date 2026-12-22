#include "shots.hpp"
#include "sightlines.hpp"
#include <map>
#include <cstdio>
using namespace Sight;
using namespace Cast;
int main(){
    HomeFleet cover("Medii");
    cover.frigate();Query outer(cover);
    float nearSuit=1e7,nearEye=1e7,clearance=1e7;
    int qSuit=-1,qEye=-1;
    int count=0,close=0;
    std::map<int,float> investigate;
    for(int k=0;k<2280;k++){
        float r=148.23f+k/120.f,u=Closing::orbit(r);
        Battle a(u);
        Pose d=flagship(u);
        Pose h=Theatre::Keyes::rescue(u-17.28f);
        auto z=Recovery::approach(r);
        if(r>=Recovery::change)Recovery::rescueView(a,r,h,z);
        else Closing::thirdWatch(a,r,d);
        V cam=h.b.inv(a.eye-h.p);
        if(r>=Recovery::change){
            float range=1.e4;
            if(outer.first(cam,Y,range)>=0){if(!close)printf("%.4f upwards hit %.4f\n",r,range);close++;}
            range=1.e4;
            if(outer.first(cam,-Y,range)>=0)clearance=std::min(clearance,range);
            if(r<Recovery::away){
                V dir=z.pelvis.p-cam;float end=1;
                if(outer.first(cam,dir,end)>=0){if(!close)printf("%.4f pelvis hidden %f\n",r,end);close++;}
            }
        }
        Closing::ventBattle(a,r,d);
        for(auto &p:a.placements)if(p.mesh/3==DEBRIS&&p.flight<=-1000){
            int id=-p.flight;
            V pos=h.b.inv(p.obj.origin.xyz-h.p);
            float radius=std::max({length(p.obj.x.xyz),length(p.obj.y.xyz),length(p.obj.z.xyz)});
            float suit=length(pos-z.pelvis.p)-radius;
            float eye=length(pos-cam)-radius;
            if(suit<nearSuit){nearSuit=suit;qSuit=id;}
            if(eye<nearEye){nearEye=eye;qEye=id;}
            if(eye<9||suit<8)investigate[id]=r;
            V offset=simd_max(simd_abs(pos)-v(243,76,81),O);
            if(length_squared(offset)<sq(radius+6)){
                for(auto axis:{X,Y,Z}){
                    float end=(radius+6)*2;
                    if(outer.first(pos-axis*(radius+6),axis,end)>=0)investigate[id]=r;
                }
            }
            ++count;
        }
    }
    printf("%d pieces sampled, near suit %.2f id %d, near lens %.2f id %d, closest %.2fm above bridge, %d occlusions\n",count,nearSuit,qSuit,nearEye,qEye,clearance,close);
    for(auto &[id,r]:investigate)printf("%d %.4fs\n",id,r);
}
