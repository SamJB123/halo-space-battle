#include "survey.hpp"
#include <map>
#include <cstdio>
using namespace Cast;
struct Audit{
   int n=0,missing=0,extra=0;
   float metres=0,angle=0,at=0,onset=1e8,until=0;
};
int main(int argc,char**argv){
    int lo=argc>1?atoi(argv[1]):0,hi=argc>2?atoi(argv[2]):exposures;
    double fps=30000./1001.;
    std::map<std::pair<int,int>,Audit> exceptions;
    int positions=0,frames=0;
    float dx=0,da=0;
    for(int f=lo;f<hi;f++){
        float time=(f+.5)/fps;
        int q=cutIndex(time);
        auto c=reel[q];Unit u=c.unit;
        float s=sourceTime(c,time);
        if(c.media||u==COAST||u==ENDCARD)continue;
        // A closed interior draws no orbit. Continue to survey the
        // surrounding ships on the same clock throughout both inserts.
        Stage a(0);
        if(u==BOMB_BAY||u==CORE)a=survey(time);
        else a=film(time,0);
        float t=time-lead;
        if(u==THE_GUN)a.rebase(Theatre::gunToOrbit());
        if(u==BREACH){
            a.rebase(Crucible::outer(a.time));
            a.time=Closing::orbit(s);
            t=a.time-17.28f;
        }
        if(u==EXCHANGE)t=retreatClock(s);
        if(u==HARPER||u==RAIN||u==OVERFLIGHT||u==DOORS||u==DROP)t=a.time-17.28f;
        if(u==LINE)t=14.96f+(s-20.92f)*(2.76f/5.159f);
        if(u==DEBT||u==CORE||u==ESCAPE)t=a.time-17.28f;
        if(u==ESCAPE&&s>=Recovery::change)a.translate(Theatre::Keyes::rescue(t).p);
        bool pieces=u==ESCAPE&&s>=Closing::venting;
        ++frames;
        int seen[130]={};
        auto expect=[&](int id){
            if(u==LINE)return id<Fifth||id==Amber;
            if(id>=110)return pieces;
            if(id>=100)return true;
            if(id==Day&&pieces)return false;
            return present(id,t);
        };
        for(const auto& p:a.placements){
            int id=p.registry;
            auto& o=p.obj;
            if(p.mesh/3==CAIRO&&o.state.w==142)id=100;
            if(p.mesh/3==CAIRO&&o.state.w<0.f)id=length(o.origin.xyz-cairo.p)>16100?105:106;
            if(p.mesh/3>=RELIC&&p.mesh/3<RELIC+10)id=110+p.mesh/3-RELIC;
            if(id<0||(id<110&&fabsf(o.path.w)>.5))continue;
            if(u==LINE&&id>Amber)continue;
            seen[id]++;
            Pose at=id>=110?flagship(a.time)*Closing::arc(id-110,s-Closing::collapse):id==100?cairo:id>=105?Theatre::gunToOrbit()*reserveGun(106-id):Theatre::shipAt(id,t);
            float off=length(o.origin.xyz-at.p);
            float angle=std::max({length(norm3(o.x.xyz)-at.b.x),length(norm3(o.y.xyz)-at.b.y),length(norm3(o.z.xyz)-at.b.z)})*180/PI;
            positions++;dx=std::max(dx,off);da=std::max(da,angle);
            if(off<=.15&&angle<.03&&expect(id)&&seen[id]==1)continue;
            auto& e=exceptions[{q,id}];
            if(!expect(id)||seen[id]>1)e.extra++;
            if(off>e.metres){e.metres=off;e.at=time;}
            e.angle=std::max(e.angle,angle);++e.n;
            e.onset=std::min(e.onset,time);e.until=time;
        }
        for(int id=0;id<120;id++){
            if(id>Amber&&id<110&&id!=100&&id!=105&&id!=106)continue;
            if(expect(id)&&!seen[id]){
                auto& e=exceptions[{q,id}];e.missing++;
                e.onset=std::min(e.onset,time);e.until=time;
            }
        }
    }
    for(auto [k,e]:exceptions)printf("%2d %3d %7.3f..%7.3f  %4d  %4d- %4d+  %9.3fm %8.3f° peak %7.2f\n",k.first,k.second,e.onset,e.until,e.n,e.missing,e.extra,e.metres,e.angle,e.at);
    fprintf(stderr,"%d frames  %d poses  max %.5fm %.5f°  %zu exceptions\n",frames,positions,dx,da,exceptions.size());
    return exceptions.size()!=0;
}
