#pragma once
#include "weapons.hpp"
#include "magazine.hpp"
#include "projectors.hpp"
#include "roster.hpp"

// Origin at the platform. Station local +Y (the bore) is world +X.
// The shot is fixed in space. Only the rate at which film time traverses the line changes.
static constexpr float muzzle=98.975f, penetration=107.676f;
constexpr float speedMAC=19680,rangeMAC=51250;
constexpr float supportAt[2]={97.543f,98.333f};
constexpr V bore={722,0,0},strike={722+rangeMAC,0,0};
const Basis rollDeck=rx(-2.17f);
const Pose mainGun={O,rollDeck*rz(-PI*.5f)};
const V earthVector=rollDeck*norm3(v(-.833,-.40,-.39));
const V keySun=norm3(rollDeck*v(.39,.79,.44));
constexpr float ramp=.67f;
inline float impactClock(float b){
    float x=fabsf(b),u=sat((x-.20f)/.24f);
    float lag=std::min(x,.2f)+.24f*(u-u*u*u+.5f*u*u*u*u);
    return b-copysignf(ramp*lag,b);
}
struct SpeedMark {float time,dist,rate;};
constexpr SpeedMark travel[]={
    // Time dilates across the first 250 metres. The accelerating camera
    // closes beside the single piece of tungsten before the fleet fly-through.
    {muzzle,0,0},{99.098,166,2388},{99.209,627,7238},
    {99.536,6370,23783},{100.04,(100.04f-muzzle)*speedMAC,speedMAC},{100.58,26340,3716},
    {101.35,29020,3270},{103.84,37000,2450},{104.35,37860,975},
    {106.24,39570,916},{107.07,45524,10950},{penetration-.20f,rangeMAC-.20f*(1-ramp)*speedMAC,speedMAC*(1-ramp)}
};
inline float travelled(float t){
    if(t<=muzzle)return 0;
    for(int i=1;i<std::size(travel);i++){
        auto a=travel[i-1],b=travel[i];
        if(t<=b.time){
            float span=b.time-a.time,u=(t-a.time)/span;
            return a.dist+(b.dist-a.dist)*smooth(u)+span*u*(1-u)*((1-u)*a.rate-u*b.rate);
        }
    }
    return rangeMAC+speedMAC*impactClock(t-penetration);
}
inline V penetrator(float t){return bore+X*travelled(t);}
inline Pose prey(float t){
    Basis orbit=ry(-2.14)*rx(.11)*rz(-.061);
    return {v(-55*t,-4*t,31*t)-orbit*v(-96,0,0),orbit};
}
struct Sortie {int hull; V offset;float yaw,bank;};
const Sortie outer[]={
    {KET,{6292,1294,-8463},-2.86,.07}, {SYFON,{11308,2042,-10595},-2.93,-.06},
    {KET,{1875,-1047,4625},3.03,.08},{KET,{1719,773,-3420},-3.06,-.13},
    {KET,{4740,2020,7897},3.01,.1},{KET,{5351,-2280,-4500},-2.92,.15},
    {SYFON,{7900,-2230,8597},3.03,-.11},{KET,{-1690,1424,2599},3.11,-.19},
    {KET,{133,-1153,-2031},-2.95,.21},{KET,{2875,2011,-167},3.04,.02},
    {KET,{-3352,-1396,8632},2.92,-.15},{KET,{8529,57,4293},3.1,.09},
    {KET,{7011,249,-13546},-2.51,.2},{KET,{-5201,1761,-6602},-3.08,.12}
};
inline Pose oldContact(int i,float t){
    const auto &c=outer[i];Basis b=ry(c.yaw)*rx(c.bank);
    return {strike+c.offset+b.x*(t-100)*68,b};
}
inline Pose opposition(int i,float t);
struct ScreenShip {int type;V location;int objective;float bank,fire,volley;};
const ScreenShip lineShips[]={
    {MARATHON,{31390,133,-580},3,-.063,101.42,100.99},
    {STALWART,{31820,-161,633},7,.16,101.68,101.28},
    {STALWART,{32910,329,1258},2,-.18,100.84,101.57},
    {MARATHON,{34590,-133,688},2,.08,102.41,101.98},
    {STALWART,{33835,-296,-1177},8,-.22,102.04,101.67},
    {STALWART,{35911,146,-392},3,.21,103.12,102.74},
    {STALWART,{36977,-82,474},7,-.1,103.33,102.98},
    {MARATHON,{36201,706,-2691},0,-.15,101.87,102.24},
    {MARATHON,{37820,653,2379},4,.19,102.93,102.44},
    {STALWART,{38894,119,-1255},3,-.17,103.84,103.32},
    {STALWART,{38080,347,1390},7,.19,102.94,103.97},
    {STALWART,{40376,-817,2360},2,.17,102.51,103.23},
    {MARATHON,{42023,-3380,-7560},8,-.15,103.27,104.29},
    {STALWART,{41266,648,-2923},0,.09,103.54,104.41},
    {STALWART,{41931,881,3530},4,-.17,104.61,104.35},
    {MARATHON,{42502,1515,-5717},0,.28,104.06,103.54},
    {STALWART,{42717,-1947,6425},6,.17,103.26,103.08},
};
inline Pose lineTrack(int index,float t){
    const auto &c=lineShips[index];
    Basis b=face(opposition(c.objective,c.fire+3.5f).p-c.location)*rx(c.bank);
    // Clear the flank of the advancing Ket after this division's volley.
    V clear=index==15?-Y*(68*std::max(0.f,t-109.f)):O;
    return {c.location+clear+b.x*(t-102.f)*(c.type==MARATHON?49.f:88.f),b};
}
inline Pose defender(int index,float t);
namespace Corridor {
constexpr int contacts[]={K(12),Cast::Penance,K(2),K(3),K(4),K(5),Cast::Day,K(6),K(7),K(8),K(9),K(10),K(11),K(1)};
constexpr int escorts[]={C(1),F(1),F(3),C(2),F(4),F(6),F(8),C(3),C(4),F(9),F(11),F(14),C(5),F(20),F(21),C(6),F(22)};
}
#include "bubble.inc"
// The missiles begin on a numbered dorsal launch cell on the moving ship. The rack
// kicks the missile clear before it pitches onto its intercept bearing.
void fireArchers(Battle& a,int i,int registry,int target){
    auto c=lineShips[i];
    bool cruiser=c.type==MARATHON;
    Rng rng(1219+77*i);
    for(int n=0;n<(cruiser?14:8);n++){
        float start=c.volley+n*.057f+rng.sym(.016);
        float age=a.time-start, duration=rng.f(8.8,10.2);
        Pose hull=defender(i,start);
        int k=n%2?1:-1;
        V cell=Deck::launch(cruiser,n);
        V launch=hull*cell;
        rng.next();rng.next();
        Pose hostile=opposition(c.objective,start+duration);
        auto kind=outer[c.objective].hull==SYFON?Veil::Syfon:Veil::Ket;
        V mark=Veil::field(kind).first(hostile.b.inv(launch-hostile.p),rng.box(v(179,47,102)));
        V intercept=hostile*mark;
        float climb=rng.f(103,263),fan=rng.f(92,290)*k;
        Deck::Flight f{launch,intercept,defender(i,start+1).p-hull.p,hull.b.y*climb,hull.b.z*fan,duration};
        a.cell(registry,n,age);
        if(age<0){
            auto now=defender(i,a.time);
            a.ejectArcher(now*cell,now.b,age,climb);
            continue;
        }
        if(age>duration+1.7f)continue;
        float fade=1-.87*s(age,1.14,3.42);
        auto stop=Ballistics::opening(registry,n,target,start,f,mark);
        duration=stop.age;
        if(age>duration+1.7f)continue;
        auto pos=[&](float t){return f.at(std::min(t,duration));};
        V p=pos(age);
        a.trajectory(launch,pos(duration),p,2,age<duration,registry,stop.id,7800000+registry*100+n);
        a.glow(launch,32,EMBERS*pulse(age,0,.01,.076)*.82);
        if(age<duration){
            float ignition=s(age,.004,.043);
            a.archerBody(f,hull.b,age,ignition);
            a.spark(p,3.35,EMBERS*1.27*fade*ignition);
            a.line(p,pos(age-.047),3.2,EMBERS*2.9*fade*ignition,.86);
        }
        if(age>=duration&&age<duration+.34f){
            Pose hull=Theatre::intoGun(Theatre::shipAt(stop.id,a.time));
            if(n%5==0||stop.id!=target)a.shield(hull,Ballistics::field(stop.id),stop.local,age-duration,.34,.41);
            a.flare(hull*stop.local,64,age-duration,.061,LILAC,.83);
        }
        for(int j=0;j<15;j++){
            float x=age-j*.088f;
            if(x<.001||x>duration+.08)continue;
            a.line(pos(x),pos(x-.09f),4.9f+.72f*j,SUN*.58f*fade*expf(-j*.201f));
        }
    }
}
inline Pose opposition(int i,float t){
    return Theatre::intoGun(Theatre::shipAt(Corridor::contacts[i],t));
}
inline Pose reserveGun(int i){
    V p=rollDeck*(i?v(-5858,526,-16103):v(-3289,-1275,-14849));
    V end=opposition(i?3:0,supportAt[1-i]+3).p;
    return {p,face(norm3(end-p),rollDeck.y)*rz(-PI*.5f)};
}
inline Pose defender(int index,float t){
    return Theatre::intoGun(Theatre::shipAt(Corridor::escorts[index],t));
}
#include "return.inc"
void fleetCorridor(Battle& a,float t){
    for(int i=0;i<std::size(outer);i++){
        Pose p=opposition(i,t);
        int lod=length(a.eye-p.p)<9700?1:2;
        constexpr auto members=Corridor::contacts;
        if(i==0&&t>113.35)lod=0;
        ship(a,members[i],p,lod,(i==0&&t>113.35)?.94:.73,false);
    }
    for(int i=0;i<std::size(lineShips);i++){
        auto c=lineShips[i];Pose hull=defender(i,t);
        bool heavy=c.type==MARATHON;
        float d=length(a.eye-hull.p);
        constexpr auto members=Corridor::escorts;
        ship(a,members[i],hull,d<2050?0:d<5830?1:2,heavy?.89:1.07,false);
        if(t<99.3f||t>117.8f)continue;
        fireArchers(a,i,members[i],Corridor::contacts[c.objective]);
        for(int j=0;j<(heavy?2:1);j++){
            float start=c.fire+j*.137f;
            Pose mount=defender(i,start);
            V gun=heavy?v(584,33+48*j,0):v(231,-15,0);
            V p=mount*gun;
            float speed=heavy?5263.f:4561.f;
            Pose initial=opposition(c.objective,start);
            V origin=initial.b.inv(p-initial.p),relative=initial.b.inv(mount.b.x*speed)-X*68;
            auto kind=outer[c.objective].hull==SYFON?Veil::Syfon:Veil::Ket;
            float reach=Veil::field(kind).contact(origin,norm3(relative),45000);
            float duration=(reach<0?45000:reach)/length(relative),impact=start+duration;
            Pose tgt=opposition(c.objective,t);
            V end=p+mount.b.x*duration*speed;
            a.shot(p,end,start,speed,heavy?4.8:3.2,heavy?506:352,ICE,3.7);
            auto& trace=a.paths.back();
            trace.gun=members[i];trace.mark=reach<0?-1:Corridor::contacts[c.objective];trace.trace=7900000+members[i]*100+j;
            float age=t-start;
            a.light(hull*gun,ARC*4*pulse(age,0,.097,.128),heavy?168:85);
            a.flare(hull*gun,heavy?137:79,age,.091,ICE,1.74);
            if(age>0&&age<.72)a.wake(p,mount.b.x*std::min(583.f,speed*age),heavy?31:17,ARC*expf(-age*6.12f),age);
            if(reach>=0&&t>impact&&t<impact+.66){
                V hit=tgt.b.inv(end-opposition(c.objective,impact).p);
                a.shield(tgt,kind,hit,t-impact,.66,j?.32:.64);
                a.flare(tgt*hit,142,t-impact,.147,LILAC);
            }
        }
    }
    Ballistics::reply(a,t);
}
// The two fights play in depth. Wingmen lag the leader's turn and roll through it.
inline Pose crossing(int wave,int pilot,bool human,float t){
    float sign=wave?-1:1;
    float u=t-(104.94f+wave*1.095f)-pilot*.084f;
    V p,d;
    float bank;
    if(human){
        p=v(39352+wave*929+292*u-pilot*106,39+wave*28+pilot*23+31*u+8*u*u,sign*(185-wave*157-153*u+pilot*52-27*u*u));
        d=v(292,31+16*u,sign*(-153-54*u));bank=sign*(-.41-.86*s(u,-.51,1.01)+pilot*.134);
    }else{
        p=v(39646+wave*810-391*u+pilot*148,122-wave*149+pilot*16-112*u,sign*(-79-wave*5+310*u-pilot*105));
        d=v(-391,-112,sign*310);bank=sign*(-1.57+1.09*s(u,-.34,.85)-pilot*.098);
    }
    return {p,face(d)*rx(bank)};
}
void crossfire(Battle& a,float t){
    for(int wave=0;wave<2;wave++)for(int i=0;i<4;i++){
        float when=104.94f+wave*1.095f+i*.084f;
        Pose p=crossing(wave,i,true,t),q=crossing(wave,i,false,t);
        {a.craft(LONGSWORD,p,0,1.32);a.sortie(400+wave*4+i);}
        {a.craft(SERAPH,q,0,1.14);a.sortie(408+wave*4+i);}
        for(int j=0;j<(i==2?5:3);j++){
            float fire=when-.659f+j*.097f;
            V src=crossing(wave,i,true,fire)*swordPort(j+1);
            bool mark=(i==1&&j==2);
            V off=mark?O:v(38,-21-13*j,38*j-41);
            float flight=length(crossing(wave,i,false,fire+.43).p+off-src)/1623;
            Pose tgt=crossing(wave,i,false,fire+flight);
            V local=mark?Veil::field(Veil::Seraph).first(tgt.b.inv(src-tgt.p),O):O;
            V end=tgt.p+off+tgt.b*local;
            a.shot(src,end,fire,length(end-src)/flight,.59,42,EMBERS,1.34);
            a.flare(src,7,t-fire,.028,EMBERS);
            if(mark){
                a.shield(q,Veil::Seraph,local,t-fire-flight,.42,1.28);
                a.flare(q*local,31,t-fire-flight,.09,LILAC);
            }
        }
        for(int j=0;j<(i?2:3);j++){
            float fire=when-.726f+j*.171;
            V src=crossing(wave,i,false,fire)*v(10,0,1);
            a.port(q,v(10,0,1),3*s(t-fire,-.08f,-.021f)*s(t-fire,.13,.053));
            V dest=crossing(wave,i,true,fire+.36).p+v(-27,17+31*j,-44);
            a.shot(src,dest,fire,1590,1.05,48,LILAC,1.55);
            a.flare(src,14,t-fire,.056,LILAC,1.44);
        }
    }
}
void trackingRound(Battle &a,float t){
    float turn=s(t,100.1,101.53),set=s(t,100.95,101.76);
    float dog=s(t,103.45,104.65),rush=s(t,106.19,107.04);
    float az=.299f+2.55f*turn+.067f*dog+.029f*rush;
    float push=bell(t,100.76,.37);
    float radius=407-227*push+55*set-123*dog+327*rush;
    float slide=sin(2.26*(t-101.54))*set*(1-rush);
    V eye=v(cosf(az)*radius,19+38*turn-21*dog+9*slide+s(t,106.24,107.04)*21,sinf(az)*radius+slide*21);
    V aim=v(72-76*push+set*(427+523*rush),6-8*push+5*set+14*dog+slide*8,set*(103-42*dog-38*rush)-slide*18);
    a.frame(eye,aim,46-6*push+19*set-11*dog-21*rush,-.179-.164*push+.294*set-.151*dog+.114*slide-.163*rush);
    a.exposure=.72;a.weave=.008;a.shake=.0026+.0047*bell(t,102.39,.14)+.006*bell(t,105.39,.24);
    a.iris=.18-.11*turn;a.focus=radius+13+222*set;
    float age=t-muzzle;
    float r=s(age,.002,.163),near=s(age,.09,.62);
    float burn=1-s(age,.003,.246);
    a.obj(ROUND,{O,rx((t-100)*8)});
    float shift=.073f*s(t,106.493,107.04);
    a.slug(-X*(17*(1-shift)),X,1.94+3.81*burn+5.06*shift,std::min(travelled(t),246.f+274.f*burn+844*shift),.72+1.21*burn+1.58*shift,ICE);
    a.light(-X*22,ARC*3.7,15);
    a.spark(O,1.91+11.3*burn,ICE*(.62+1.01*burn));
    a.glow(-X*5,20+51*burn,ICE*(.09+.22*burn));
    a.line(O,-X*20,6,ICE*.19);
    a.sc=O;a.span=43;
    V p=-X*18;
    for(int i=0;i<4;i++){
        float phase=.02*i;
        a.fx(3,p-X*phase*103,p-X*(300+phase*60),5+1.5*i,ARC*.26*r,t,52+i,37);
    }
    Rng rnd(428);
    for(int i=0;i<118;i++){
        float u=rnd.f()+(t-100)*rnd.f(.78,1.43);
        u-=floorf(u);
        V d=norm3(v(-1,rnd.sym(.057),rnd.sym(.057)));
        V loc=p+d*u*217;
        a.line(loc,loc+12*d,.45,ICE*(1-u)*2.7*near,1);
    }
}

