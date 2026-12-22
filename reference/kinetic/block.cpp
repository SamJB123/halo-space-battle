// World-space marks for matching the continuous take to the supplied reel.
#include "shots.hpp"
using namespace Ventral;
using namespace Closing;
int main(){
    for(int j=2320;j<=2740;j++){
        float r=(j+.5)*1001./30000.,t=pilot(r);
        auto c=onArm(r);auto b=chargeAt(t);
        auto z=launchMan(t);
        printf("%d",j);
        auto put=[](V a){printf(",%.7f,%.7f,%.7f",a.x,a.y,a.z);};
        put(b.p);put(b.b.x);put(b.b.y);put(b.b.z);
        put(z.helmet().p);put(z.pelvis.p);
        for(int i=0;i<2;i++){
            put(z.ankle[i].p);
            put(z.wrist[i].p-z.wrist[i].b*v(0,.0975f,(2*i-1)*.0578f));
            put(z.shoulder(i));
        }
        put(c.eye);put(c.point);
        printf(",%.6f,%.6f\n",c.fov,c.roll);
    }
}
