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
// Per-frame inventory of the launch unit at all shutter times. The fixed
// track includes the lens path, the moving payload and accessories. The
// performance also includes the armour and lights parented to the helmet.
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
            auto lens=onArm(r);
            set.add(lens.eye);set.add(lens.point);set.add(lens.roll);set.add(lens.fov);
            auto h=Ventral::chargeAt(t);
            set.add(h.p);set.add(h.b);
            if(t<225.51f)continue;
            Battle b(sec);Ventral::release(b,t);
            for(auto &p:b.placements){
                auto &sha=((p.mesh/3>=MK_HELM&&p.mesh/3<=MK_BOOT)||p.mesh/3==MK_NECK)?body:set;
                sha.add(p.mesh);sha.add(p.obj);
            }
            body.bytes(b.lights.data(),b.lights.size()*sizeof(b.lights[0]));
        }
        printf("%d ",f);set.print();printf(" ");body.print();puts("");
    }
}
