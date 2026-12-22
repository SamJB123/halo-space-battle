// Recheck transfer into each hand independently. Probe the final
// solve either side of the key, including wrists, fingers and boots.
#include "shots.hpp"
#include <cstdio>
using namespace Ventral;
using namespace MarkVI;
int main(){
    int bad=0;
    auto compare=[&](const char *name,float t){
        State z0=launchMan(nextafterf(t,-INFINITY)),z1=launchMan(nextafterf(t,INFINITY));
        Battle a(0),b(0);draw(a,{},z0);draw(b,{},z1);
        float translation=0,rotation=0,finger=0;
        for(int j=0;j<a.placements.size();j++){
            auto o=a.placements[j].obj,p=b.placements[j].obj;
            translation=std::max(translation,1000*length(o.origin.xyz-p.origin.xyz));
            auto angle=[](V x,V y){return length(norm3(x)-norm3(y))*180.f/PI;};
            rotation=std::max({rotation,angle(o.x.xyz,p.x.xyz),angle(o.y.xyz,p.y.xyz),angle(o.z.xyz,p.z.xyz)});
            finger=std::max(finger,fabsf(o.y.w-p.y.w));
        }
        printf("%-20s %.4f mm, %.5f degrees, %.6f curl\n",name,translation,rotation,finger);
        if(translation>1.1f||rotation>.16f||finger>.001f)bad++;
    };
    compare("Anticipation",234.57f);compare("Rail",235.104f);compare("Leaving deck",toe);
    auto gripEdge=[&](float f){
        float t=strokeClock(f);
        while(strokeFrame(t)<f)t=nextafterf(t,INFINITY);
        while(strokeFrame(nextafterf(t,-INFINITY))>=f)t=nextafterf(t,-INFINITY);
        return t;
    };
    compare("First anchor",gripEdge(firstHold));
    compare("Clock crossover",meet);
    compare("Second anchor",gripEdge(secondHold));
    compare("Recovery",gripEdge(29.f));
    compare("Original flight",gripEdge(59.f));
    printf("Film frame   Reel   Near gap   Far gap   Near curl  Far curl  Lateral hip  Chest yaw\n");
    float farthest=0,travel=0,drift=0;
    int rightAlone=0,firstNear=-1,firstBoth=-1;
    for(int n=6074;n<=6098;n++){
        float t=Closing::pilot((n+.5f-Closing::shift)*1001.f/30000.f);
        auto x=launchMan(t);
        auto p=chargeAt(t);float gap[2];
        for(int i=0;i<2;i++){
            auto a=solve(x.shoulder(i),x.wrist[i].p,x.elbow[i],upper,lower);
            V q=a.end-x.wrist[i].b*v(0,.0975,(2*i-1)*.0578);
            gap[i]=length(q-p*Payload::hold(i));
        }
        V y=p.b.inv(x.chest.b.y);float lateral=p.b.inv(x.pelvis.p-p.p).z;
        bool right=gap[1]<.00001f&&x.open[1]<.001f;
        bool left=gap[0]<.00001f&&x.open[0]<.001f;
        if(right&&firstNear<0){firstNear=n;farthest=lateral;}
        if(right&&!left){rightAlone++;travel=farthest-lateral;}
        if(right&&left&&firstBoth<0)firstBoth=n;
        if(firstNear>=0&&!right)bad++;
        if(firstBoth>=0&&!left)bad++;
        if(n==6084&&x.open[0]<.98f)bad++;
        printf("%10d %6d %10.4f %9.4f %10.3f %9.3f %11.4f m %9.2f deg\n",
              n,n-Closing::shift,gap[1]*1000,gap[0]*1000,1-x.open[1],1-x.open[0],lateral,atan2f(-y.z,y.x)*180/PI);
    }
    printf("%d first held, %d both held at exposure centres, %d exposures supported on the near grip, %.3f m sideways during swing.\n",firstNear,firstBoth,rightAlone,travel);
    if(firstNear!=6078||firstBoth!=6087||rightAlone!=9||travel<1)bad++;
    printf("Failed checks %d\n",bad);return bad?1:0;
}
