#pragma once
#include "airlock.hpp"
namespace Ventral {
inline const Pose& launchBay(){
    static const Pose value=cairo*Berth::chamber();
    return value;
}
inline Pose relative(Pose a,Pose b){
    return {a.b.inv(b.p-a.p),{a.b.inv(b.b.x),a.b.inv(b.b.y),a.b.inv(b.b.z)}};
}
inline void bay(Battle& a,float t){
    const Pose& threshold=launchBay();
    float separation=travel(t);
    float b=t-231.90f;
    constexpr int lod=0; // keep the interior pressure seal for the entire approach
    float blink=sq(.5+.5*cosf((t-230.726)*9.1));
    float red=.033+.878f*blink*s(t,223,226);
    a.obj(AIRLOCK,threshold,{red,0,0,142},{},{},true,lod);
    for(int k:{-1,1}){
        auto gate=threshold*Pose{X*(separation*(k<0?.917f:1.231f)*k),ID};
        a.obj(k<0?LDOOR:RDOOR,gate,{red,0,0,142},{},{},true,lod);
        a.obj(k<0?PORT_GLASS:STARBOARD_GLASS,gate,{red,0,0,142},{},{},false,lod);
        V beacon=threshold*v(k*6.61,8.96,2.59);
        a.light(beacon+threshold.b.z*.52,v(3.1,.131,.037)*red,1.79);
        a.glow(beacon,2.63,v(3.7,.1,.012)*red*.33,2.56);
        a.fx(5,beacon,{},14,v(1.31,.014,.004)*red*.29,0,0,0,.036);
        for(int i=0;i<3;i++){
            V strip=threshold*v(7.18*k,1.197+i*2.52,1.514);
            a.glow(strip,2.71,ICE*.073);
        }
        V rail=threshold*v(k*7.02,4.11,2.51);
        a.light(rail,ICE*.47,2.76);
        float rim=s(t,231.83,232.56);
        a.light(threshold*v(4.3*k,5.6,-7.42),v(.207,.368,.651)*.069,3.17);
        if(b>-.07){
            V lamp=threshold*v(k*separation,1.9,.32);
            a.fx(5,lamp,{},9.7,ARC*.081*rim*s(b,3.22,.51),0,0,0,.014);
            a.glow(lamp,1.7,ARC*.081*rim*s(b,3.33,.98));
        }
    }
    float day=s(b,.02,2.11);
    // The upper switch lights only its guard and the gauntlet. The lift
    // gets a cold kicker low behind the casing, clear of the safety rail.
    a.light(threshold*v(.429,1.174,-12.782),v(.53,.81,1.07)*.95,1.21);
    a.light(threshold*v(postX-.175,1.639,postZ-1.257),v(2.4,.044,.018)*(.24+red*.079),.218);
    a.light(threshold*v(1.413,1.627,2.59),v(.66,.826,1.13)*(.034+.242*day),5.06);
    // External lamps rake across the opening and cast light on the clamps.
    a.light(threshold*v(-7.4,8.62,4.87),v(.288,.431,.66),5.94);
    a.light(threshold*v(11.7,-3.61,2.96),v(.34,.47,.65),6.17);
    a.light(threshold*v(3.1,9.7,1.77),ICE*.31,4.84);
    if(b>0&&b<5.8){
        Rng r(983);
        for(int i=0;i<351;i++){
            Rng r(983+i*53);
            float launch=.04+r.f()*.71f,age=b-launch;
            V velocity=v(r.sym(2),r.sym(2),r.f(5.2,28.6));
            V p=v(r.sym(1.91)*launch,r.f(.11,6.21),.3);
            p.x+=joint(p.y);
            if(age<0)continue;
            V pt=threshold*(p+velocity*age);
            float power=s(age,0,.13)*s(age,2.37,.37);
            a.line(pt,pt-threshold.b*velocity*.043,.018,ICE*power*r.f(.06,.74),1);
            a.glow(pt,.071,ICE*power*.26);
        }
        for(int i=0;i<14;i++){
            Rng r(1788+i*23);
            float h=b-r.f(.071,.57);
            if(h<=0||h>2)continue;
            V p=threshold*v(r.sym(.72)-.41,r.f(.64,6.72),.79+h*r.f(5.83,13.7));
            a.fx(4,p,{},.71+1.52*h,V{.47,.67,.92},h*.38f,193+i,.27*s(h,0,.19)*s(h,1.87,.31));
        }
    }
}
}
