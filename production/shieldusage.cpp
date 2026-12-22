// Verify all shutter samples of the carried section, including offscreen
// calculations and all paths. Warm up the all-film visibility survey
// separately. Hash the data that the camera and draw calls consume to
// cover the survey's effect on every selected detail level.
#define TRACE_SHIELD_USAGE
#include "shots.hpp"
#include <cstdio>
#include <CommonCrypto/CommonDigest.h>
int main(int argc,char** argv){
    int first=argc>1?atoi(argv[1]):0,end=argc>2?atoi(argv[2]):2599;
    int spp=argc>3?atoi(argv[3]):96;
    const double dt=1001./30000.;
    uint64_t samples=0,plates=0;
    int uses[3]={},lookups[3]={},firstAccess[3]={-1,-1,-1};
    auto warm=film(float(448.5*dt),0);
    printf("All-film detail survey includes later shots, %llu Ket lookups.\n",(unsigned long long)Veil::lookups[0]);
    CC_SHA256_CTX ctx;CC_SHA256_Init(&ctx);
    auto add=[&](const auto &value){CC_SHA256_Update(&ctx,&value,sizeof(value));};
    for(int f=first;f<end;f++){
        int i=cutIndex(float((f+.5)*dt));
        if(reel[i].media){plates++;continue;}
        for(int j=0;j<spp;j++){
            float sub=(j+.5f)/spp;
            float t=float((f+.5+.47f*(sub-.5f))*dt);
            t=std::clamp(t,reel[i].time+edgeMargin,reel[i+1].time-edgeMargin);
            for(auto &n:Veil::lookups)n=0;
            auto stage=film(t,0);
            auto camera=stage.globals(3840,1608,0,0,{},f);
            add(f);add(j);add(camera);add(stage.iris);add(stage.focus);
            add(stage.placements.size());add(stage.lights.size());add(stage.effects.size());
            for(auto &p:stage.placements){add(p.mesh);add(p.registry);add(p.flight);add(p.shadow);add(p.obj);}
            for(auto &p:stage.effects)add(p);
            for(auto &p:stage.lights)add(p);
            samples++;
            for(auto &p:stage.placements)if(p.mesh/3==SHIELD){
                int k=p.mesh%3;
                ++uses[k];if(firstAccess[k]<0)firstAccess[k]=f;
            }
            for(int k=0;k<3;k++)if(Veil::lookups[k]){
                ++lookups[k];if(firstAccess[k]<0)firstAccess[k]=f;
            }
        }
    }
    printf("Frames [%d,%d), %llu samples at %d per picture, %llu source frames\n",first,end,(unsigned long long)samples,spp,(unsigned long long)plates);
    for(int i=0;i<3;i++)printf("%s: %d samples accessed field, %d meshes placed, first frame %d\n",Veil::stem(Veil::Class(i)),lookups[i],uses[i],firstAccess[i]);
    unsigned char hash[CC_SHA256_DIGEST_LENGTH];CC_SHA256_Final(hash,&ctx);
    printf("Camera, meshes, objects, light and effects SHA-256 ");
    for(auto c:hash)printf("%02x",int(c));puts("");
    return end<=2599&&(lookups[0]||uses[0]||!samples);
}

