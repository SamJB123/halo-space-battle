// The new thermal ramp is confined to the moving Malta electrode track.
// Its two guards are identical to the ones in shade.metal.
#include "shots.hpp"
#include <cstdio>
int main(){
    int total=0,nf=0,begin=-1,end=-1;
    constexpr double dt=1001./30000.;
    for(int f=0;f<9527;f++){
        int cut=cutIndex(float((f+.5)*dt));
        if(reel[cut].media)continue;
        int n=(f>=1729&&f<2599?96:1);
        int hits=0;
        float minAge=300.f,maxAge=-300.f;
        for(int j=0;j<n;++j){
            float sub=(j+.5f)/n;
            float t=float((f+.5+.47f*(sub-.5f))*dt);
            t=std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin);
            auto s=film(t,0);
            for(auto& p:s.placements){
                if(p.mesh/3!=MALTA)continue;
                float age=p.obj.state.z;
                if(age>.146f && age<2.84f){
                    hits++;
                    minAge=std::min(minAge,age);
                    maxAge=std::max(maxAge,age);
                }
            }
        }
        if(hits){
            if(begin<0)begin=f;
            if(end>=0&&f!=end)return 2;
            if(f<2340||f>=2498)return 3;
            end=f+1;total+=hits;nf++;
            printf("frame %d samples %d age %.7f to %.7f\n",f,hits,minAge,maxAge);
        }
    }
    printf("Active frames [%d, %d), %d pictures, %d samples.\n",begin,end,nf,total);
    return !nf;
}
