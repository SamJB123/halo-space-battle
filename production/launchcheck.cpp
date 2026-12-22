#include "shots.hpp"
#include <map>
#include <cstdio>
#include <set>
using namespace Cast;
// Check the actual shared vertex buffer and shutter timeline. Compare the
// largest radius of a missile, fins included, with an open lid. Check the
// actuation of each cell independently even in the fleet behind the lens.
int main(int argc,char**argv){
    int hz=argc>1?atoi(argv[1]):120;
    int problems=0;
    auto models=geometry();
    float clearance=9999,rocket=0;
    for(auto& vtx:models[ARCHER*3].verts)rocket=std::max(rocket,length(vtx.p.yz));
    for(int ship:{STALWART,MARATHON})for(int lod=0;lod<=1;lod++){
        bool heavy=ship==MARATHON;
        std::set<int> seen;
        for(const auto& vtx:models[ship*3+lod].verts){
            if(vtx.attrib.z<1000)continue;
            int cell=(int(vtx.attrib.z)-1000)/100;
            seen.insert(cell);
            V p=Deck::launch(heavy,cell);
            V hinge=v(p.x,vtx.attrib.x,vtx.attrib.y);
            V open=hinge+rx(-1.602f)*(vtx.p-hinge);
            clearance=std::min(clearance,p.z-open.z-rocket);
        }
        printf("%s L%d  %zu actuated lids\n",heavy?"Marathon":"Stalwart",lod,seen.size());
        if(int(seen.size())!=(heavy?32:28))problems++;
    }
    printf("Max rocket radius including fins %.4f m, minimum free space %.4f m\n",rocket,clearance);
    if(clearance<=0)problems++;
    using Bank=std::array<std::array<float,32>,Fifth>;
    Bank previous={};
    int doors=0,partials=0,missing=0,steps=0,fire=0;
    // Compare hinge speeds on the same battle clock that issued the
    // orders. A lens mark can span several seconds of orbital motion.
    auto clockAt=[](float t){
        auto& q=reel[cutIndex(t)];float u=sourceTime(q,t);
        if(q.unit==EXCHANGE)return retreatClock(u);
        if(q.unit==HARPER||q.unit==RAIN)return u-17.28f;
        if(q.unit>=OVERFLIGHT&&q.unit<=ESCAPE)return Closing::orbit(u)-17.28f;
        return t-lead;
    };
    float maxrate=0,when=0;
    for(int f=104*hz;f<283*hz;f++){
        float time=f/float(hz);
        auto scene=direct(time);
        float dt=clockAt(time)-clockAt((f-1)/float(hz));
        Bank actual={};
        for(auto& p:scene.placements){
            if(p.registry<0||p.registry>=Fifth)continue;
            if(p.mesh/3!=MARATHON&&p.mesh/3!=STALWART)continue;
            for(int j=0;j<32;j++){
                float q=p.obj.lids[j]/65535.f;
                actual[p.registry][j]=q;
            }
        }
        for(const auto& h:scene.launches){
            auto [id,slot,t]=h;
            if(t>=-.149&&t<=.19f&&actual[id][slot]<.9999f){
                if(missing++<6)printf("Closed %d/%d at %.5f age %.5f\n",id,slot,time,t);
            }
            if(std::abs(t)<=.5f/hz)fire++;
        }
        for(int id=0;id<Fifth;id++)for(int j=0;j<32;j++){
            float q=actual[id][j],was=previous[id][j];
            if(q>.5f&&was<=.5f)doors++;
            float rate=was==q?0:fabsf(was-q)/std::max(dt,1e-6f);
            if(rate>maxrate){maxrate=rate;when=time;}
            // A smoothstep over 227 ms has peak derivative 1.5 / .227.
            if(rate>1.5f/.227f+.045f){
                if(steps++<12)printf("Step %d/%d at %.5f %.3f -> %.3f\n",id,j,time,was,q);
            }
            if(q>0&&q<1)partials++;
        }
        previous=actual;
    }
    printf("%d Hz  %d openings  %d samples in motion  %d fire samples  %.3f widths/battle s at %.5f  %d closed  %d discontinuities\n",
       hz,doors,partials,fire,maxrate,when,missing,steps);
    return problems||missing||steps||!doors;
}
