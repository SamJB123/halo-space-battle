#pragma once
#include "corridor.hpp"
#include "reprisal.hpp"
// The three fighters cross the first kill, then bend into the screen of
// the next Ket. All distances here are relative to the original MAC strike.
namespace Pursuit {
constexpr float intercept=122.34f;
inline float ramped(float t,float start,float span){
    float u=sat((t-start)/span);
    return span*u*u*u*(1-.5f*u)+std::max(t-start-span,0.f);
}
inline V lead(float t){
    float b=t-115.23f,turn=ramped(b,-.32,2.96),depart=ramped(b,7.19,1.73);
    return v(18,-108,1410)+v(1022,91,-164)*b+v(-811,29,-803)*turn+
           v(-423,-306,178)*depart+v(23*sinf(b*1.54),29*sinf(b*1.21),13*cosf(b*1.36));
}
inline V velocity(float t){
    return (lead(t+.01)-lead(t-.01))*50;
}
inline Pose interceptor(float t,int i=0){
    float d=i*.141f;
    float b=t-d-115.23f;
    V dir=velocity(t-d);
    Basis turn=face(dir);
    float bank=-.238f-.86f*s(b,-.6,1.17)+1.71f*s(b,1.29,4.42)
        -.97f*s(b,4.48,5.87)+.24f*sinf(b*2.8)+1.24f*s(b,6.58,8.44);
    float spread=s(b,6.97,9.42);
    V escort=i==0?O:i==1?v(0,28+72*spread,-108-151*spread):v(0,71-97*spread,143+357*spread);
    return {lead(t-d)+turn*escort,turn*rx(bank+i*.11)};
}
inline V outrider(float t,int j){
    float h=t-intercept;
    float b=h-.18*j;
    V p=lead(t)+s(t,116.69,114.76)*v(483,-42,719);
    return p+v(47-27*sinf(b*2.37)+j*(-87-311*s(h,-.34,1.78)),
                48-17*cosf(b*2.1)+j*(24+179*s(h,-1,1.77)),
                -214+26*b+23*cosf(b*1.83)-167*j);
}
inline Pose quarry(float t,int j=0){
    V dir=outrider(t+.02,j)-outrider(t-.02,j);
    return {outrider(t,j),face(dir)*rx(-.161+1.17*cosf((t-120.7)*1.52)+j*.31)};
}
inline Pose cruiser(float t){
    Pose h=opposition(0,t);
    h.p-=strike;
    return h;
}
inline Pose toFleet(){
    auto h=cruiser(129.04);
    auto g=Counterfire::attacker(129.04);
    Basis inv={g.b.inv(X),g.b.inv(Y),g.b.inv(Z)};
    Basis turn=h.b*inv;
    return {h.p-turn*g.p,turn};
}
inline void fighters(Battle& a,float t){
    Pose close=interceptor(t),foe=quarry(t);
    float b=t-intercept;
    for(int j=0;j<3;j++){a.craft(LONGSWORD,interceptor(t,j),0,j?1.25:1.42);a.sortie(500+j);}
    if(b<.006){a.craft(SERAPH,foe,0,1.17);a.sortie(503);}
    else{
        Pose hit=quarry(intercept);
        V drift=(outrider(intercept+.01f,0)-outrider(intercept-.01f,0))*50;
        V d=hit.b.x;
        a.blast(hit.p,d,19,b,301,.87,9,94,drift);
        a.blast(hit.p-X*6,-Z,8,b-.17,38,1.26,3,45,drift*.94f);
        a.eject(hit.p+drift*b,Z,2.5,3.8,96,b,93,76);
    }
    {a.craft(SERAPH,quarry(t,1),0,1.25);a.sortie(504);}
    for(int k=0;k<3;k++)for(int j=0;j<10;j++){
        float at=119.06f+1.287f*k+j*.061f;
        if(at>122.19)continue;
        Pose gun=interceptor(at);
        V from=gun*swordPort(j);
        float flight=.145;
        for(int i=0;i<5;i++)flight=length(outrider(at+flight,0)-from)/2280;
        bool kill=k==2&&j==9;
        if(kill)flight=intercept-at;
        float arrive=at+flight;
        V offset=kill?O:v(12*sinf(j*1.83)-2,14*cosf(1.29*j)+8,0);
        Pose reached=quarry(arrive);
        V spot=j==3?Veil::field(Veil::Seraph).first(reached.b.inv(from-reached.p),O):O;
        V dest=j==3?reached*spot:reached.p+offset;
        a.shot(from,dest,at,length(dest-from)/flight,.38,49,EMBERS,2.5);
        V muzzle=close*swordPort(j);
        a.flare(muzzle,3.62,t-at,.021,EMBERS);
        if(t-at>-.027&&t-at<.125){
            float lamp=pulse(t-at,0,.019,.032);
            a.light(muzzle+close.b*v(1.4,-2,j%2?.69:-.69),EMBERS*lamp*2.43,8.4);
            a.light(muzzle+close.b*v(-6,6,4),EMBERS*lamp*.61,6.1);
        }
        if(j==3&&b<0)a.shield(foe,Veil::Seraph,spot,t-arrive,.39,1.42);
    }
    for(int j=0;j<2;j++){
        float crossing=118.78f+j*.34f;
        V vel=v(-239,-59,511),p=lead(crossing)+v(93+91*j,59,-31);
        auto raider=Pose{p+vel*(t-crossing),face(vel)*rx(.58+(t-crossing)*.66)};
        {a.craft(SERAPH,raider,0,1.32);a.sortie(505+j);}
        for(int k=0;k<3;k++){
            float fire=crossing-.781f+k*.133f;
            V from=raider*v(10,0,0)-vel*(t-fire);
            V to=interceptor(fire+.27,0).p+v(56,34,16);
            a.shot(from,to,fire,length(to-from)/.27,.98,91,LILAC,1.4);
        }
    }
    if(t>=126.51){
        static const Pose fleet=toFleet();
        for(int j=0;j<3;j++)Counterfire::accelerator(a,j,t,fleet);
    }
}
inline void sweep(Battle& a,float t){
    fighters(a,t);
    float b=t-intercept;
    if(t<115.06f)return;
    // Coordinates relative to the nose of the lead C709 and then the spine
    // of the cruiser. Blend directions on the sphere so that a distant
    // target cannot pull the lens off the fighter before it banks away.
    const LensMark escort[]={
        {115.06,{731,403,1712},{-220,57,-1190},64,-0.155},
        {115.72,{412,228,1359},{-181,23,-593},62,-0.173},
        {116.34,{253,119,644},{-52,11,-92},56,-0.224},
        {116.92,{187,56,246},{-19,5,-31},51,-0.27},
        {117.57,{131,41,92},{-7,2,-12},55,-0.282},
        {118.29,{100,37,63},{-3,0,-4},61,-0.319},
        {119.04,{68,21,85},{7,5,-9},68,-0.117},
        {119.61,{35,13,107},{11,4,-26},65,0.097},
        {120.25,{12,14,124},{11,9,-51},56,0.21},
        {120.83,{-3,19,137},{22,14,-87},51,0.11},
        {121.37,{-8,25,123},{26,17,-95},47,-0.071},
        {122.32,{-15,23,121},{29,16,-84},48,-0.156},
        {122.77,{-13,26,153},{39,22,-114},48,-0.11},
        {123.16,{19,39,206},{98,41,-176},49,-0.066},
        {123.64,{79,69,226},{214,75,-265},51,0.023},
        {124.25,{254,111,323},{405,61,-431},57,0.063},
        {124.98,{579,293,450},{655,213,-613},61,0.085}};
    const LensMark station[]={
        {123.19,{-2007,-335,2904},{-501,13,157},47,-0.09},
        {123.76,{-1821,-165,2360},{-335,-17,104},53,0.011},
        {124.51,{-1615,68,1811},{-246,3,93},61,0.097},
        {125.42,{-1421,254,1467},{-170,0,59},63,0.106},
        {126.52,{-1181,273,1222},{-224,-37,81},64,0.076},
        {127.46,{-947,74,1062},{-374,-59,142},63,-0.054},
        {128.12,{-814,-91,907},{-529,-68,146},59,-0.081},
        {129.04,{-680,-152,987},{-684,-43,197},61,-0.113},
        {129.22,{-827,-174,1531},{-934,-40,372},69,-0.112},
        {129.51,{-1437,-164,2608},{-1662,-66,748},70,-0.111},
        {129.88,{-2549,41,3683},{-2675,-208,1092},65,-0.101},
        {130.25,{-3910,433,5157},{-4041,-259,1597},62,-0.04},
        {130.88,{-5531,820,7177},{-6444,-337,2724},57,0.022},
        {131.63,{-6117,990,8666},{-8971,-559,4105},51,0.061},
        {132.56,{-8302,764,9172},{-11964,-826,5640},43,0.112}};
    auto m=moveLens(escort,t),k=moveLens(station,t);
    V p=lead(t),c=cruiser(t).p;
    float take=s(t,115.06,116.18),hand=s(t,122.82,124.47);
    auto mix=[](V a,V b,float u){return a+(b-a)*u;};
    V eye=mix(p+m.eye,c+k.eye,hand);
    V f=norm3(mix(norm3(m.point-m.eye),norm3(k.point-k.eye),hand));
    V initial=norm3(a.aim-a.eye);
    float rack=s(t,122.48,123.91),foe=s(t,119.46,120.73);
    float follow=length(eye-p)*(1-foe)+length(eye-outrider(t,0))*foe;
    float wide=length(eye-(c+k.point));
    float focus=1.f/((1-rack)/follow+rack/wide);
    float dist=(length(m.eye-m.point)*(1-hand)+length(k.eye-k.point)*hand);
    float angle=m.fov*(1-hand)+k.fov*hand;
    a.eye=mix(a.eye,eye,take);
    a.aim=a.eye+norm3(mix(initial,f,take))*(3100*(1-take)+dist*take);
    a.fov+=take*(angle-a.fov);
    a.roll+=take*(m.roll*(1-hand)+k.roll*hand-a.roll);
    a.focus=1.f/((1-take)/a.focus+take/focus);
    a.iris=1.6f-1.516f*s(t,115.71,117.19)+.87f*rack;
    a.exposure+=.021*take-.29*pulse(b,.04,.05,.21)-.088*rack;
    a.weave+=.002*take-.003*rack;
    a.shake+=.016*pulse(b,.074,.08,.34)+.012*pulse(t,129.12,.11,.43);
    a.span=1220+6000*s(t,129.58,130.89)-1011*s(t,115.5,117.26)+996*rack;
    a.sc=mix(mix(O,p,s(t,115.29,116.59)),c,rack);
    // Broad wrap from the sunlit planet and a warm kick from the burning
    // magazine. Keep the sun on the same side of the frame throughout.
    float pass=s(t,114.4,116.8)*s(t,123.81,122.51);
    a.light(p+v(168,298,197),v(.63,.71,.81)*pass,563);
    a.light(p+v(-141,-301,174),v(.4,.51,.87)*pass,438);
    float ash=pulse(t,115.44,.217,1.52)+.61*pulse(t,115.88,.139,.41);
    a.light(v(0,102,273),v(2.71,.68,.21)*ash,2237);
    float gleam=s(t,120.84,124.32);
    a.light(c+v(-1391,4262,2734),v(.96,.93,1.11)*gleam,6900);
    a.light(c+v(729,-2936,3521),v(.61,.65,1.06)*gleam,3705);
}
}


