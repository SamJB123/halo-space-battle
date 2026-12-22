#pragma once
#include "prologue.hpp"
#include "sacrifice.hpp"
#include "theatre.hpp"
#include "cues.hpp"
#include "fallout.hpp"
#include "coast.hpp"
#include "breach.hpp"
#include "gantries.inc"
Battle direct(float time){
    const auto& c=reel[cutIndex(time)];
    float t=sourceTime(c,time);
    Battle a(c.media?time:t);
    switch(c.unit){
        case PLATE_REEL:
            a.plate=plateFrame(c,time);a.sourceReel=c.media;
            a.fade=time<.7f?s(time,0,.55f):1;break;
        case LINE:intro(a,t);break;
        case HOLD:firstLight(a,t);beforeLaunch(a,Theatre::boardingClock(time-lead));break;
        case ASSAULT_WAVE:incoming(a,t);break;
        case RETREAT:evacuate(a,t);break;
        case BOMB_BAY:countdown(a,t);break;
        case THE_GUN:
            firstMac(a,t);
            if(t<100.97f)fallenBatteries(a,t);
            break;
        case EXCHANGE:broadside(a,t);Theatre::flightHead(a,t);break;
        case HARPER:
            if(time<when(163.44f))Closure::change(a,time-lead);
            else{fifthFleet(a,t);Closure::dolly(a,time-lead);}
            break;
        case RAIN:suppression(a,t);break;
        case OVERFLIGHT:case DOORS:case DROP:case DEBT:Closing::crossDeck(a,t);break;
        case BREACH:{
            float local=Crucible::rimAt+(t-Closing::hull);
            Crucible::passage(a,local);
            {
                float u=Closing::orbit(t);
                Pose gate=Crucible::outer(local);
                Battle exterior(u);
                exterior.eye=gate*a.eye;exterior.aim=gate*a.aim;
                Closing::perimeter(exterior,t,flagship(u),deployed(Cast::Lucky,u),false);
                exterior.rebase(Crucible::inverseFrame(gate));
                a.background(exterior);
            }
            break;
        }
        case CORE:Crucible::rite(a,t-Closing::core);break;
        case ESCAPE:Closing::exterior(a,t);break;
        case COAST:Sea::crossing(a,t);break;
        case ENDCARD:{
            float u=time-when(268.16);
            a.time=u;
            a.atm=-3;
            a.fade=s(u,.771f,2.131f)*s(u,5.683f,4.291f);
            a.exposure=1;a.bloom=.151;a.blue=0;a.black=0;
            break;
        }
        default:a.fade=0;break;
    }
    // Begin before the first outer wing opens its covers at 106.441.
    if(c.unit==THE_GUN&&t>=106.23f)Flank::corridor(a,t);
    if(c.unit==EXCHANGE){
        Flank::fold(a,retreatClock(t));
        Closure::dolly(a,t);
        if(t>149.085)Closure::echelon(a,t);
    }
    if((c.unit==HARPER&&!Closure::arc(time-lead))||c.unit==RAIN||c.unit==OVERFLIGHT||c.unit==DOORS||c.unit==DROP)Flank::net(a,a.time);
    Theatre::populate(a,c.unit,t);
    gantries(a,c.unit,t);
    if(c.unit>=THE_GUN&&c.unit<=ESCAPE){
        float history=c.unit==THE_GUN?t:c.unit==EXCHANGE?retreatClock(t):time-lead;
        Ballistics::scars(a,history);
    }
    a.fields();
    return a;
}
// Keep the planet in inertial space as the operator pans or changes focal length.
Stage locked(float t){
    int i=cutIndex(t);
    static int last=-1;
    static V center=O,north=Y;
    static float h=0;
    if(last!=i){
        Battle b=direct((reel[i].time+reel[i+1].time)*.5f);
        center=b.earth;north=b.north;h=b.longitude;last=i;
    }
    Battle a=direct(t);
    a.cameraTime=t;
    a.earth=center;a.north=north;a.longitude=h;
    return a;
}



