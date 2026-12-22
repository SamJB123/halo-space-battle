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
int main(int argc,char**argv){
    const int spans[]={0,448,531,1729,2052,2340,2599,2728,3068,3460,3649,4000,4350,4670,4974,5260,5549,5821,5960};
    const double dt=1001./30000.;
    const int n=argc>1?atoi(argv[1]):96;
    const bool quick=n!=96;
    int arg=argc>2?atoi(argv[2]):0;
    auto geo=geometry();
    std::set<int> total;
    for(int k=0;k+1<std::size(spans);k++){
        int a=spans[k],b=spans[k+1];
        if(arg>0&&a!=arg)continue;
        if(!quick&&((a>=1729&&a<3460)||a>=5260))continue;
        Summary sha;std::set<int> models;
        long samples=0,chamber=0,pod=0,charge=0,others=0;
        for(int f=a;f<b;f++){
            int cut=cutIndex(float((f+.5)*dt));
            Rng r(f*13803+913);float start=r.f(),rot=r.f(0,tau);
            int points[96],count=0;
            for(int j=0;j<128;j++){
                int point=0;for(int x=0;x<7;x++)point=point*2+bool(j&(1<<x));
                if(point<n)points[count++]=point;
            }
            for(int j=0;j<(reel[cut].media?1:n);j++){
                float sub=(j+.5f)/n;
                float t=float((f+.5+.47f*(sub-.5f))*dt);
                t=std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin);
                if(reel[cut].media)t=float((f+.5)*dt);
                auto s=film(t,0);
                float u=fmodf(.5f+j*.75487766f,1.f),v=fmodf(.5f+j*.56984029f,1.f);
                float th=rot+points[j]*2.39996323f,dr=sqrtf((points[j]+.38f+.24f*start)/n);
                UV iris={dr*cosf(th),dr*sinf(th)};
                auto camera=s.globals(3840,1608,u-.5f,v-.5f,iris,f);
                if(reel[cut].media)camera=s.globals(3840,1608,0,0,{},f);
                sha.add(f);sha.add(j);sha.add(s.sourceReel);sha.add(s.plate);
                sha.bytes(&camera,offsetof(Globals,orbitalSample)+sizeof(int));
                sha.add(s.iris);sha.add(s.focus);
                sha.add(s.placements.size());sha.add(s.lights.size());sha.add(s.effects.size());
                for(auto &p:s.placements){
                    int id=p.mesh/3,lev=p.mesh%3;
                    if(id==BOARDER||(id==COLLAR&&lev!=2)||id>=96)pod++;
                    if(id==BOMB||id==LOCKER||id==SPINDLE)charge++;
                    if((id==AIRLOCK&&lev<2)||id==LDOOR||id==RDOOR)chamber++;
                    if(id==SCAR||id==SALLY)others++;
                    models.insert(p.mesh);sha.add(p.mesh);sha.add(p.registry);sha.add(p.flight);sha.add(p.shadow);sha.add(p.obj);
                }
                sha.bytes(s.effects.data(),s.effects.size()*sizeof(s.effects[0]));
                sha.bytes(s.lights.data(),s.lights.size()*sizeof(s.lights[0]));
                samples++;
            }
        }
        printf("span %d %d %ld %ld %ld %ld %ld ",a,b,samples,chamber,pod,charge,others);
        sha.print();for(int m:models)printf(" %d",m);puts("");fflush(stdout);
        total.insert(models.begin(),models.end());
    }
    if(!quick)for(int i:total){
        Summary sha;auto &g=geo.at(i);
        for(auto& v:g.verts){
            sha.bytes(&v.p,12);sha.bytes(&v.n,12);sha.add(v.attrib);
        }
        printf("geometry %d %zu ",i,g.verts.size());sha.print();puts("");
    }
}
