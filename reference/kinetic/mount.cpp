#include "shots.hpp"
#include "sightlines.hpp"
using namespace Sight;
int main(){
    Payload body("Body");body.core(false); Query solid(body);
    Payload assembled("Loaded");assembled.launchCasting=true;
    assembled.onMount=[&](Pose p,float len,float width) {
        if(len>0 && p.p.y>.1 && p.p.z>0)
            printf("%+.3f %+.3f %+.3f | %+.3f %+.3f %+.3f | %.3f\n",p.p.x,p.p.y,p.p.z,p.b.x.x,p.b.x.y,p.b.x.z,len);
    };
    assembled.core();
    for(float x:{-1.68f,-1.61f,-1.501f,-1.375f,-1.241f,-1.117f,-.986f,-.815f,-.516f}){
        printf("%+.3f",x);
        for(float z:{.24f,.35f,.44f,.53f,.61f,.66f}){
            float d=10.f;
            auto id=solid.first(v(x,1,z),-Y,d);
            printf("  %.4f",1-d);
        }
        puts("");
    }
}

