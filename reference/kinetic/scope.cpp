// Emit common, serialised staging data for comparing two builds. No
// padding from the scene graph, three-vectors or model enum is emitted.
// Time samples use the native half frame and the real shutter strata.
#include "shots.hpp"
#include <cstdio>
static void send(const void* p,size_t n){
    if(n&&fwrite(p,1,n,stdout)!=n)exit(2);
}
template<class T> static void append(const T& what){send(&what,sizeof(what));}
int main(int argc,char**argv){
    int start=atoi(argv[1]),end=atoi(argv[2]),density=atoi(argv[3]);
    static_assert(sizeof(Object)==15*16);
    for(int f=start;f<end;++f){
        const double dt=1001./30000.;
        int cut=cutIndex(float((f+.5)*dt));
        for(int k=0;k<density;k++){
            int j=(density==1?48:(95*k)/(density-1));
            float point=(j+.5f)/96.f;
            float t=float((f+.5+.47f*(point-.5f))*dt);
            if(reel[cut].media)t=float((f+.5)*dt);
            else t=std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin);
            Stage a=film(t,0);
            auto g=a.globals(3840,1608,0,0,{},f);
            int hdr[7]={f,k,a.plate,a.sourceReel,int(a.placements.size()),int(a.lights.size()),int(a.effects.size())};
            append(hdr);
            append(g.eye);append(g.right);append(g.up);append(g.forward);
            append(a.iris);append(a.focus);append(a.roll);append(a.shake);
            append(g.sun);append(g.planet);append(g.pole);append(g.east);
            append(g.env);append(g.grade);append(g.sr);append(g.su);append(g.so);
            append(g.sky);append(g.charge);append(g.furnace);append(g.wakeVolume);
#ifdef NEWLOCK
            append(a.orbitSun);append(a.gate);
#else
            append(Q{});append(Q{});
#endif
            for(auto& p:a.placements){
                append(float(p.mesh));append(float(p.shadow));append(p.obj);
            }
            send(a.lights.data(),sizeof(Light)*a.lights.size());
            send(a.effects.data(),sizeof(Fx)*a.effects.size());
        }
    }
}
