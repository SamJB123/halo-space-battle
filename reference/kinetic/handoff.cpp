// Recheck transfer into each hand independently. Probe the final
// solve either side of the key, including wrists, fingers and boots.
#include "shots.hpp"
#include <cstdio>
using namespace Ventral;
using namespace MarkVI;
int main(){
    int bad=0;
    auto compare=[&](const char *name,float t){
        State z0=launchMan(nextafterf(t,220.f)),z1=launchMan(nextafterf(t,270.f));
        // Remove translation of the shared mount during the sample.
        // At 120 m/s even adjacent float times differ by several mm.
        // Rotation, joint positions and finger curl remain under test.
        if(t>strokeClock(secondHold-1.f)){
            MarkVI::transform(z0,relative(chargeAt(nextafterf(t,220.f)),Pose{}));
            MarkVI::transform(z1,relative(chargeAt(nextafterf(t,270.f)),Pose{}));
        }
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
    compare("Anticipation",234.57f);compare("Rail",strokeClock(-56.f));compare("Leaving deck",toe);
    auto gripEdge=[&](float f){
        float t=strokeClock(f);
        while(strokeFrame(t)<f)t=nextafterf(t,270.f);
        while(strokeFrame(nextafterf(t,220.f))>=f)t=nextafterf(t,220.f);
        return t;
    };
    compare("First anchor",gripEdge(firstHold));
    compare("Clock crossover",meet);
    compare("Second anchor",gripEdge(secondHold));
    compare("Rear release",gripEdge(unhook));
    compare("Middle pair",gripEdge(regrip));
    compare("Left moves",gripEdge(leftOff));
    compare("Left forward",gripEdge(leftOn));
    compare("Right moves",gripEdge(rightOff));
    compare("Right forward",gripEdge(rightOn));
    compare("Original flight",gripEdge(settled));
    printf("Film frame   Reel  Right gap  Left gap   R curl   L curl    Hip aft   Hip across    R post\n");
    float first=0,lag=0;
    int rightAlone=0,firstNear=-1,firstBoth=-1,firstTransfer=-1,middle=-1,forward=-1;
    for(int n=6074;n<=6200;n++){
        float t=Closing::pilot((n+.5f-Closing::shift)*1001.f/30000.f),f=strokeFrame(t);
        auto x=launchMan(t);
        auto p=chargeAt(t);float gap[2];
        for(int i=0;i<2;i++){
            auto a=solve(x.shoulder(i),x.wrist[i].p,x.elbow[i],upper,lower);
            V q=a.end-x.wrist[i].b*v(0,.0975,(2*i-1)*.0578);
            gap[i]=length(q-p*(gripPost(i,f)*(X*Payload::grasp)));
        }
        V hip=p.b.inv(x.pelvis.p-p.p);
        bool right=gap[1]<.00001f&&x.open[1]<.001f;
        bool left=gap[0]<.00001f&&x.open[0]<.001f;
        if(right!=fixedGrip(1,f)||left!=fixedGrip(0,f))bad++;
        if(right&&firstNear<0){firstNear=n;first=hip.x;}
        if(right&&!left&&firstBoth<0){rightAlone++;lag=std::max(lag,first-hip.x);}
        if(right&&left&&firstBoth<0)firstBoth=n;
        if(left&&!right&&firstTransfer<0)firstTransfer=n;
        if(left&&right&&!aftGrip(1,f)&&middle<0)middle=n;
        if(left&&right&&f>rightOff&&forward<0)forward=n;
        if(firstNear>=0&&!right&&!left)bad++;
        if(n<=6105&&x.open[0]<.98f)bad++;
        printf("%10d %6d %10.4f %9.4f %8.3f %8.3f %9.4f %11.4f    %s\n",
              n,n-Closing::shift,gap[1]*1000,gap[0]*1000,1-x.open[1],1-x.open[0],hip.x,hip.z,
              !right?"free":aftGrip(1,f)?"aft":f<rightOff?"mid":"forward");
    }
    printf("%d rear, %d both, %d left alone, %d middle, %d both forward. %d exposures on the aft grip alone. Aft travel from first contact %.3f m.\n",firstNear,firstBoth,firstTransfer,middle,forward,rightAlone,lag);
    if(firstNear!=6078||firstBoth!=6122||firstTransfer!=6127||middle!=6142||forward!=6182||rightAlone!=44||lag<.8f)bad++;
    printf("Failed checks %d\n",bad);return bad?1:0;
}
