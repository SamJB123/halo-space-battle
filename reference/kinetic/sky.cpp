// Inspect geography through the fully staged deck's coordinate frame.
#include "shots.hpp"
using namespace Ventral;
using namespace Closing;
int main(){
    Pose c=launchBay();auto fmt=[](V p){printf("%8.3f %8.3f %8.3f ",p.x,p.y,p.z);};
    auto angle=[](V p){printf("az%7.2f el%7.2f ",atan2(p.x,p.z)*180/PI,asinf(norm3(p).y)*180/PI);};
    auto eye=[&](V v){return c.b.inv(v-c.p);};
    for(int f:{5950,6025,6070,6090,6100,6130,6160,6180}){
        float r=sec(f-shift);
        auto a=locked(frame(f-shift));V d=c.b.inv(norm3(a.aim-a.eye));
        V center=c.b.inv(a.earth);
        printf("%d eye ",f);fmt(eye(a.eye));angle(d);
        printf("Sun ");angle(c.b.inv(a.sun));
        printf("Earth ");angle(center);printf(" radius %5.2f, ",a.radius*180/PI);
        auto ship=flagship(orbit(r));V h=eye(ship.p);
        printf(" carrier ");angle(h);printf("d%7.1f\n",length(h));
        if(f==6070){
           for(V v0:{c.b.inv(a.sun),center,c.b.inv(a.north),c.b.inv(rollDeck.inv(keySun)),outward()}){fmt(v0);puts("");}
           printf("lon %.4f lat %.4f\n",a.longitude,a.latitude);
        }
    }
}

