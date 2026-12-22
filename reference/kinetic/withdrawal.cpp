// Identify the full-detail geometry and closed geometry used by the
// withdrawal, independently of placement, using the exact native shutter.
#include "shots.hpp"
#include <cstdio>
#include <set>
#include <CommonCrypto/CommonDigest.h>
int main(){
    std::set<int> used;
    for(int f=2498;f<2599;f++)for(int j=0;j<96;j++){
        auto dt=1001./30000.;
        int cut=cutIndex((f+.5)*dt);
        float t=float((f+.5+.47f*((j+.5f)/96.f-.5f))*dt);
        auto a=film(std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin),0);
#ifdef NEWLOCK
        assert(a.gate.x==0 && a.gate.y==0 && a.gate.z==0 && a.gate.w==0 && a.orbitSun.w==0);
#endif
        for(auto& o:a.placements)used.insert(o.mesh);
    }
    auto g=geometry();
    for(auto k:used){
        auto&m=g.at(k);
        CC_SHA256_CTX ctx;
        CC_SHA256_Init(&ctx);
        for(auto& v:m.verts){
            CC_SHA256_Update(&ctx,&v.p,12);
            CC_SHA256_Update(&ctx,&v.n,12);
            CC_SHA256_Update(&ctx,&v.attrib,16);
        }
        unsigned char hash[32];
        CC_SHA256_Final(hash,&ctx);
        printf("%d %d %d %zu ",k,k/3,k%3,m.verts.size());
        for(auto c:hash)printf("%02x",c);
        puts("");
    }
}
