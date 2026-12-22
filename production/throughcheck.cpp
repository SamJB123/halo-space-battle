#include "survey.hpp"
#include <set>
// Follow both groups across hidden interiors. Compare their placements
// to their release clocks, the intended re-entry and the speed between
// adjacent probes, even if they have left the field of view.
struct Result {
    int checked=0,bridged=0,bad=0,shortfall=0;
    float offset=0,angle=0;
    std::map<int,std::pair<Pose,float>> old;
    std::map<int,float> top,spin;
    std::set<int> ids;
    void match(int id,Pose p,Pose expected,float t,bool closed){
        checked++;bridged+=closed;ids.insert(id);
        auto angular=[](Pose a,Pose b){
            return std::max({length(a.b.x-b.b.x),length(a.b.y-b.b.y),length(a.b.z-b.b.z)})*180/PI;
        };
        float dx=length(p.p-expected.p),da=angular(p,expected);
        if(!std::isfinite(dx+da)||dx>.23f||da>.04f){
            if(bad++<6)printf("%d route at %.6f: %.5f m %.5f degrees\n",id,t,dx,da);
        }
        offset=std::max(offset,dx);angle=std::max(angle,da);
        if(old.contains(id)){
            auto [previous,at]=old[id];
            float lapse=t-at,step=length(p.p-previous.p)/lapse,turn=angular(p,previous)/lapse;
            top[id]=std::max(top[id],step);spin[id]=std::max(spin[id],turn);
            float limit=id<50?14500:id<620?7000:1600;
            if(!(step<=limit&&turn<205.f)){
                if(bad++<6)printf("%d excursion %.6f %.4f m/s %.5f degrees/s\n",id,t,step,turn);
            }
        }
        old[id]={p,t};
    }
    void check(float t,bool attack){
        auto scene=survey(t);
        auto kind=reel[cutIndex(t)].unit;
        std::map<int,Pose> roster,truth;
        auto pose=[](const Placement& z){auto& p=z.obj;return Pose{p.origin.xyz,{p.x.xyz,p.y.xyz,p.z.xyz}};};
        for(auto& z:scene.placements){
            int f=z.flight;
            if(attack?f==620||f==621||f==653:z.mesh/3==BOARDER){
                if(!roster.emplace(f,pose(z)).second)bad++;
            }
        }
        if(attack){
            for(int i=0;i<3;i++)truth[i==2?653:620+i]=Closing::runningHome(t-Closing::offset,i);
        }else{
            float clock=Theatre::boardingClock(t-lead);
            Battle rack(clock);wings(rack,clock,false);
            for(auto& z:rack.placements)if(z.flight>=50)truth[z.flight]=pose(z);
            for(int j=0;j<nTicks;j++){
                if(clock>=shotDown(j)||(j==6&&clock>137.4f))continue;
                float h=clock-70.56f;
                truth[j]=h>=unlatch(j)-.14f&&survived(j)?releasePose(j,h):tick(clock,j);
            }
        }
        for(auto [id,target]:truth){
            if(!roster.contains(id)){
                if(shortfall++<6)printf("Missing %d at %.6f\n",id,t);continue;
            }
            match(id,roster[id],target,t,kind==CORE||kind==BOMB_BAY);
        }
        for(auto [id,h]:roster)if(!truth.contains(id)&&bad++<6)printf("Surplus %d at %.6f\n",id,t);
    }
    void report(const char* name,int count){
        if(ids.size()!=count)shortfall++;
        float maxV=0,maxW=0;
        for(auto id:ids){maxV=std::max(maxV,top[id]);maxW=std::max(maxW,spin[id]);}
        printf("%s %zu backed flights, %d poses (%d behind interiors). Largest deviation %.5f m %.5f deg. Peak %.2f m/s %.2f deg/s. %d missing, %d faults.\n",
            name,ids.size(),checked,bridged,offset,angle,maxV,maxW,shortfall,bad);
    }
};
int main(int argc,char **argv){
    int hz=argc>1?std::atoi(argv[1]):120;Result ships,attack;
    for(int i=0;i<51.68f*hz;i++)ships.check(when(49.28f)+i/float(hz),false);
    for(int i=0;i<74*hz;i++){
        float t=Closing::frame(2805)+i/float(hz);if(t>=Closing::frame(5010))break;
        attack.check(t,true);
    }
    ships.report("Boarding",246);attack.report("Breach",3);
    return (ships.shortfall||ships.bad||attack.shortfall||attack.bad)?1:0;
}
