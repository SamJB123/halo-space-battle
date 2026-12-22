// Compare camera and render inputs for possible carry-over, at the exact
// exposure times, with both the frozen source and the current renderer.
#include "shots.hpp"
#include <cstdio>
#include <CommonCrypto/CommonDigest.h>
#include <cstddef>
#include <set>
struct Summary {
    CC_SHA256_CTX ctx;
    Summary(){CC_SHA256_Init(&ctx);}
    void bytes(const void* p,size_t n){if(n)CC_SHA256_Update(&ctx,p,n);}
    template<typename T> void add(const T& t){bytes(&t,sizeof(t));}
    void print(){
        unsigned char h[32];
        CC_SHA256_Final(h,&ctx);
        for(auto b:h)printf("%02x",int(b));
    }
};
// Camera marks in the bay, with the handoff to Closing::follow. The
// rest of Closing::follow and all later shots retain the original lens.
using namespace Ventral;

inline LensMark unitCamera(float t){
    auto c=Closing::onArm(t);
    if(t<87.57f||t>=96.37f)return c;
    auto u=Closing::orbit(t);
    Pose h=Ventral::chargeWorld(Closing::pilot(t));
    auto b=launchBay();
    Battle a(t);
    Closing::follow(a,t,h,flagship(u),deployed(Cast::Lucky,u));
    c.eye=b.b.inv(a.eye-b.p);c.point=b.b.inv(a.aim-b.p);c.fov=a.fov;c.roll=a.roll;
    return c;
}
int main(){
    using namespace Closing;
    constexpr int count=96;
    constexpr double dt=1001./30000.;
    for(int f=5690;f<7200;f++){
        Summary set,body;
        for(int j=0;j<count;j++){
            float a=(j+.5f)/count;
            float sec=float((f+.5+.47f*(a-.5f))*dt);
            float r=sec-Closing::offset;
            float t=pilot(r);
            auto lens=unitCamera(r);
            set.add(lens.eye);set.add(lens.point);set.add(lens.roll);set.add(lens.fov);
            if(t<225.51f)continue;
            auto h=Ventral::chargeAt(t);
            body.add(h.p);body.add(h.b);
            Battle b(sec);Ventral::release(b,t);
            for(auto &p:b.placements){
                body.add(p.mesh);body.add(p.obj);
            }
            body.bytes(b.lights.data(),b.lights.size()*sizeof(b.lights[0]));
        }
        printf("%d ",f);set.print();printf(" ");body.print();puts("");
    }
}
