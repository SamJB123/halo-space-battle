#pragma once
#include "transit.hpp"
#include "riven.hpp"
#include "recovery.hpp"
namespace Closing {
using namespace Theatre::Keyes;
#include "mangled.inc"
#include "flareout.inc"
inline void thirdWatch(Battle& a,float r,Pose d){
    // Start over the flank which faces Cairo. A longer lens would hide
    // the secondaries and Keyes's parallel flight under the ventral fin.
    const LensMark wide[]={
        {143.78,{-2307,-2287,2385},{-815,-417,6},57,.257},
        {145.46,{-2398,-2655,2685},{-638,-367,51},59,.203},
        {147.36,{-2451,-3016,3121},{-473,-265,62},61,.132},
        {148.91,{-2503,-3439,3587},{-309,-181,83},62,.087},
        {151.063,{-2576,-3848,4099},{-176,-101,67},62,.034},
        {153.12,{-2711,-3991,4521},{-72,-157,41},60,.016}};
    auto m=moveLens(wide,r);
    a.frame(d*m.eye,d*m.point,m.fov,m.roll,d.b.y);
    a.iris=.97;
    a.sc=d*m.point;a.span=5167;a.focus=length(m.point-m.eye);
    float peak=pulse(r,collapse+.043,.086,.335);
    a.exposure=.608-.039*s(r,venting,collapse-.27)-.381*peak-.313*s(r,collapse,collapse+.61)+.107*s(r,149.54,152.77);
    a.skyLight=.44;a.weave=.00229;a.bloom=.991;
    a.shake=.0028*pulse(r,venting+.06,.043,.144)+.018*pulse(r,collapse+.081,.057,.326);
    a.light(d*v(-1342,-1611,2671),v(.677,.796,1.41)*.528,3131);
}
inline void exterior(Battle& a,float r){
    float u=orbit(r);
    a.time=u;
    Pose d=flagship(u),frig=rescue(u-17.28f);
    localOrbit(a);
    MarkVI::State state;
    bool airborne=r>=Recovery::change;
    if(airborne){
        state=Recovery::approach(r);
        Recovery::rescueView(a,r,frig,state);
    }else thirdWatch(a,r,d);
    body(a,r,d);
    ventBattle(a,r,d);
    gunnery(a,r);
    ship(a,Cast::Amber,frig,0,.71+.45*s(r,Recovery::away,Recovery::away+1.4));
    a.platform(cairo,142,1,.01f,{},0,true);
    Ventral::bay(a,leaves(r));
    auto l=deployed(Cast::Lucky,u);
    Daylight::foundering(a,split(r),l,0);
    Flank::net(a,u);
    Theatre::lineOfBattle(a,u-17.28f);
    if(airborne){
        a.translate(-frig.p);
        MarkVI::draw(a,{O,frig.b},state);
    }else if(r>Closing::collapse){
        auto z=Recovery::approach(r);
        MarkVI::draw(a,frig,z);
    }
}
}

