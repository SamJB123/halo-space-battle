#pragma once
#include "firstlight.hpp"
#include "grapple.hpp"

const V breachLight=norm3(v(-.22,.64,-.77));
// Dorsal is +Y. Looking out from Earth, Covenant ships travel along -X.
// Vectors in the landing diagram remain fixed as the three platforms drift in and out of frame.
const Basis forwardGun=rz(-PI*.5f);
const Pose malta={O,forwardGun},athens={v(-2231,-1859,2079),forwardGun},cairo={v(1329,-319,6951),forwardGun};
inline Pose nest(float t){
    return {v(61640,1662,-1408),ry(PI)};
}
const int nTicks=18;
inline float embark(int j){return 125.746f+j*.198f+.21f*(j%3);}
inline V latch(int i){return Grapple::datum(i);}
inline Pose stationFor(int j){return j%3==0?malta:j%3==1?athens:cairo;}
inline float capture(int j){return 141.99f+.116f*j+.57f*(j%3);}
// The ejector imparts lateral velocity, independent of the craft's attitude.
// Integral of smoothstep. After the short stroke the craft coasts linearly.
inline float rampIntegral(float t,float span){
    if(t<=0)return 0;
    if(t>=span)return t-.5f*span;
    float u=t/span;
    return span*u*u*u*(1.f-.5f*u);
}
constexpr float driveCatch=.99f;
inline V offRack(float age){
    float y=84.6f*(rampIntegral(age,.209)-rampIntegral(age-2.19f,1.22f));
    float burn=rampIntegral(age-driveCatch,.19);
    float x=3.66f*rampIntegral(age,.233)+376*burn*burn;
    return v(x,-y,0);
}
inline float transfer(float b){float u=lin(b,1.74,4.23);return u*u*u*(10.f+u*(6.f*u-15.f));}
inline float relight(float b){return 1.52f*s(b,driveCatch-.062f,driveCatch+.127f)+.53f*bell(b,driveCatch+.121f,.087f);}
inline V inbound(int j,float t){
    float at=embark(j),b=t-at;
    int slot=j%6;
    Pose h=nest(at);
    V bay=dock(slot)-Y*33;
    V src=h*bay;
    V dst=stationFor(j).p+latch(j);
    float duration=capture(j)-at,u=sat(b/duration);
    if(b<=0){
        float y=-33;
        for(int m=slot;m<j;m+=6)
            y+=TransferBay::pitch*(1-TransferBay::indexStroke(t,embark(m),embark(m+6)));
        return nest(t)*TransferBay::guide(slot,y);
    }
    V drop=h*(bay+offRack(b));
    if(b<1.74f)return drop;
    float push=s(u,0,.111);
    float f=u*u*(3.14-2.14*u)-.14f*u*u*u*(1-u);
    // A horizontal final approach with the nose of the linking tube 30 m off the pressure door.
    float standby=s(t,at+1.01f,at+9.41f);
    // Taper the last kick of the long burn so the nose can lead the
    // turn. The unmodified slide reaches zero thrust all at once.
    if(j==0&&b>8.36f&&b<10.46f){
        float h=rampIntegral(10.46f-b,2.1f)/8.4f;
        standby=1.f-h*h*(3.f-2.f*h);
    }
    float outer=src.x-11040.f-bay.x*(-1)+81*(at-125);
    src.x-=outer;
    V p=src+(dst-src)*f+X*outer*(1-standby);
    float curve=sinf(PI*u)*s(u,1,.69);
    float k=j%2?1:-1;
    p.y-=413*push*s(u,.78,.29)+(.4+(j%4)*.27)*202*curve;
    p.z+=k*(68*push*s(u,.75,.23)+(124+43*(j/3))*curve);
    // Bleed off the last few hundred metres with a finite approach speed.
    // At contact the body coasts forward onto the sprung boarding tube.
    float toGo=capture(j)-t;
    float z=std::max(0.f,toGo);
    float travel=27*z+32.3*z*z;
    V berth=dst+X*(travel+Grapple::stroke(-toGo));
    float align=s(toGo,2.68,1.26);
    V routed=p+(berth-p)*align;
    // This craft enters the upper gun's field of fire en route to Cairo.
    // It is intercepted before it can pass the station's protected flank.
    if(j==8){
        float u=t-139.7f;
        V crossing=v(3165-627*u,471+41*u,1299+548*u);
        routed+=(crossing-routed)*s(t,132.1,136.84);
    }
    return b<4.23f?drop+(routed-drop)*transfer(b):routed;
}
// Follow a single braking arc onto the final straight. Blend position,
// velocity and acceleration at the two ends. Crossing between two
// independently moving targets used to produce a second burst of speed.
struct ApproachArc {
    static constexpr float cruise=4.086f,straight=.788f,span=cruise-straight;
    V p[6];
    explicit ApproachArc(int j){
        float t=capture(j)-cruise;
        constexpr float h=.0625f;
        V x=inbound(j,t),m=inbound(j,t-h),n=inbound(j,t+h);
        V u=(n-m)/(2*h),a=((n-x)+(m-x))/(h*h);
        V y=stationFor(j).p+latch(j)+X*(1.32f+straight*(27.f+32.3f*straight));
        V v=-X*(27.f+64.6f*straight);
        p[0]=x;p[1]=x+u*(span*.2f);p[2]=p[1]+u*(span*.2f)+a*(span*span*.05f);
        p[5]=y;p[4]=y-v*(span*.2f);p[3]=p[4]-v*(span*.2f)+X*(64.6f*span*span*.05f);
    }
    V at(float remaining)const{
        float u=(cruise-remaining)/span;
        V q[6];
        for(int i=0;i<6;i++)q[i]=p[i];
        for(int n=5;n>0;n--)
            for(int i=0;i<n;i++)q[i]+=(q[i+1]-q[i])*u;
        return q[0];
    }
};
inline V podPoint(int j,float t){
    float remaining=capture(j)-t;
    if(j!=0||remaining>=ApproachArc::cruise||remaining<=ApproachArc::straight)return inbound(j,t);
    static const ApproachArc path(0);
    return path.at(remaining);
}
inline Pose tick(float t,int j){
    float b=t-embark(j),until=capture(j)-t;
    V p=podPoint(j,t);
    V d=norm3(podPoint(j,t+.05)-podPoint(j,t-.05));
    float active=s(b,1.25,2.87)*s(until,.44,1.68);
    d=norm3(d*active-X*(1-active));
    float bank=.23f;
    if(j==0)bank-=.095f*s(b,3.f,6.f);
    return {p,face(d)*rx(bank*sinf(1.17*b+j*3)*active)};
}
#include "defence.hpp"
inline Pose picket(float t){
    return {v(4416+88*(t-137),-33,-962),ry(-.14)*rx(.17)};
}
void flakScreen(Battle &a,float t){
    ship(a,F(9),picket(t),1,.76);
    if(t>=138)return;
    ship(a,C(3),{v(4939+66*(t-132),-856,-3297),ry(.13)*rx(-.11)},1,.69);
    ship(a,F(21),{v(6781+118*(t-132),-286,-2501),ry(-.15)*rx(-.08)},1,.76);
    for(int j=0;j<3;j++){
        float b=t-132.34f-j*.181f;
        V d=norm3(v(1,.21,.41));
        V p=podPoint(0,132.34)+v(0,46,-137)+d*528*b+v(0,-32*j,-77*j);
        {a.craft(LONGSWORD,{p,face(d)*rx(-.79-.31*sinf(b*3))},0,1.16);a.sortie(300+j);}
    }
    for(int j=0;j<11;j++){
        float start=136.21+j*.077;
        float age=t-start;
        if(age<-.05||age>1.58)continue;
        V local=v(-144,36,37)+face(v(-.917,.228,.33))*(v(26,12.56,j%2?4:-4)*.49);
        V source=picket(start)*local;
        float hit=137.4+(j-9)*.075;
        V p=podPoint(6,hit)+v(-11,j==9?0:39*sinf(j*3.5),j==9?0:34);
        a.shot(source,p,start,length(p-source)/(hit-start),1.24,95,EMBERS,1.96);
        a.flare(source,19,age,.043,EMBERS);
        a.light(source,EMBERS*.68*pulse(age,.012,.016,.038),46);
    }
    V impact=podPoint(6,137.4);float b=t-137.4;
    V d=tick(137.4,6).b.x;
    a.blast(impact,Y,75,b,54,1.57,9,115,d*691);
    a.eject(impact+d*b*691,Z,4,6,177,b,121,74,EMBERS);
    a.shake+=.0027*pulse(b,.061,.117,.224)*s(b,.599,.402);
}
// An earlier wave from Penance and the rest of the second carrier's complement.
// The camera follows eighteen individuals from the later wave. Distant flights
// have their own launch slots and headings from a moving bay to a specific gun.
inline Pose sister(float t){return {v(63217,2831,-8681),ry(PI-.013)*rx(-.085)};}
constexpr int otherWings=19, wingSize=12;
inline float sail(int j){
    int f=j/wingSize,k=j%wingSize;
    Rng r(83937+819*j);
    return (f>=9?124.07f:123.42f)+(f>=9?f-9:f)*.986f+.38f*(k/6)+.057f*(k%6)+r.sym(.066);
}
inline V spreadLane(int j){
    switch(j){
    #include "lanes.inc"
    default:return O;
    }
}
inline float spread(float age){return s(age,.19f,2.12f);}
inline void wings(Battle &a,float t,bool launch=true){
    Pose other=sister(t);
    if(launch)ship(a,Cast::Day,other,1,.84);
    for(int j=0;j<otherWings*wingSize;j++){
        int flight=j/wingSize,slot=j%wingSize,bay=slot%6;
        bool day=flight>=9;
        int group=day?flight-9:flight;
        Rng r(83937+819*j);
        float start=sail(j);
        (void)r.sym(.066);
        // Account for every stowed row before the first lift advances.
        float arrive=145.07f+.74f*group+.091f*slot+r.f(0,2);
        float u=(t-start)/(arrive-start);
        Pose carrier=day?sister(start):nest(start);
        V src=carrier*((day?dock(bay):outerCradle(bay))+v(0,-37,slot/6?31:-31));
        // Penance's outboard rails feed the earlier waves. The six inner
        // transfer stations remain reserved for the group we follow.

        Pose destination=stationFor(group);
        V dst=destination.p+v(51,r.sym(216),r.sym(304));
        V fan=v(r.sym(332),r.sym(417),r.sym(461));
        float sign=(slot%2?1.f:-1.f);
        V egress=carrier.b*v(94,-456-r.f(0,387),sign*(219+r.f(0,253))*(day?-1:1));
        auto pos=[&](float k){
            float a=lin(k,0,1);
            float travel=(.91f*s(a,.123,.96)+.09f*a);
            float age=a*(arrive-start),handoff=transfer(age);
            V throwPath=src+carrier.b*offRack(age);
            V escape=src+(dst-src)*travel+fan*1.23*sinf(PI*a)+egress*s(a,0,.091)*s(a,.69,.21);
            // The distant waves split around the outer screen. Keep a
            // continuous outward velocity on each side of the guns while
            // the inner eighteen make their terminal approaches.
            float turn=s(k,.237,.798);
            float wing=day?-1:1;
            float row=group-4.5f;
            V lane=v(1597-934*row,
                     -3941.f-447*group+188*(slot/4)+fan.y*.42f,
                     wing*(8520+721*group+211*(slot%4))+fan.z*.5f);
            V transit=lane+v(-3978+58*slot,-362+row*91,wing*(1917+112*slot))*((k-1)*(arrive-start));
            V disperse=escape*(1-turn)+transit*turn;
            return throwPath*(1-handoff)+disperse*handoff+spread(age)*spreadLane(j);
        };
        V p=pos(u);
        if(t<start){
            float level=-37;
            int rack=day?bay:bay+6;
            for(int row=j-group*wingSize;row<j;row+=wingSize)
                level+=TransferBay::pitch*(1-TransferBay::indexStroke(t,sail(row),sail(row+wingSize)));
            p=carrier*(TransferBay::guide(rack,level)+Z*(slot/6?31.f:-31.f));
        }
        V dir=norm3(pos(u+.0008)-pos(u-.0008));
        float d=length(p-a.eye);
        float power=.824*relight(t-start)*(1-.82*s(u,.63,1.26));
        float fly=s(t-start,1.28,2.62);
        dir=norm3(dir*fly+carrier.b.x*(1-fly));
        Pose pod={p,face(dir)*rx(.37*sinf(t+j)*fly)};
        float distant=s(d,1060,1950);
        a.obj(BOARDER,pod,{0,power,0,-709},{},{},true,d<1413?1:2);
        if(distant<1)for(float k:{-1.f,1.f})
            a.plume(pod,v(-30,0,5*k),3.7,24,power,LILAC*(1-distant));
        V nozzle=pod*(-X*30);
        a.glow(nozzle,29,LILAC*(.67*power*distant),2);
        a.fx(6,nozzle,nozzle-dir*41,9.15,LILAC*(power*.94*distant),t,44,4.6);
        a.sortie(50+j);
    }
}
// Match the launch-rack clock on the preceding wide. The pilot IDs,
// physical queues and already departing waves are shared across the cut.
inline void beforeLaunch(Battle& a,float clock){
    wings(a,clock,false);
    for(int j=0;j<nTicks;j++){
        auto p=tick(clock,j);
        a.craft(BOARDER,p,length(p.p-a.eye)>1920,0);a.sortie(j);
        a.obj(COLLAR,p*Pose{X*Grapple::nested,rx(Grapple::index)},{0,1,0,-709},{},{},true,1);
    }
}
inline bool survived(int j);
inline float unlatch(int j);
inline void vacate(Battle& a,int j,float score,int lod);
#include "arccut.hpp"
void raidingParty(Battle& a,float t){
    wings(a,t);
    flakScreen(a,t);
    Pose h=nest(t);
    ship(a,Cast::Penance,h,t<131?0:2,.55);
    for(int j=0;j<nTicks;j++){
        float b=t-embark(j),st=t-capture(j);
        if(t>=shotDown(j)||(j==6&&t>137.4))continue;
        if(survived(j)&&t-70.56f>=unlatch(j)-.14f){
            vacate(a,j,t-70.56f,1);continue;
        }
        Pose p=tick(t,j);
        float power=relight(b)*s(st,-.19,-1.09);
        {a.craft(BOARDER,p,length(p.p-a.eye)>1920, power);a.sortie(j);}
        Grapple::engage(a,j,p,st,0);
        if(t<132&&j%4==1){
            // The Seraph crosses the rack as the Tick clears it. It
            // cannot appear already alongside a ship in the shot.
            float run=std::min(0.f,b-1.17f);
            V lane=v(148+80*run,72-247*run*run,76-428*run);
            Pose escort={p*lane,p.b*rx(sinf(t+j)*.37f)};
            {a.craft(SERAPH,escort,0,1.08);a.sortie(310+j);}
        }
    }
    Pose ring=malta;
    float weld=t-capture(0);
    a.obj(MALTA,ring,{0,1,std::max(0.f,weld),143},{},{},true,t>135?0:2);
    if(weld>Grapple::complete)a.obj(SCAR,{Grapple::wall(0),ID});
    if(t>133.8){
        for(int j=0;j<3;j++)automaticCannon(a,j,t);
        protectArc(a,t);
    }
    a.platform(athens,144,t>=140.24?0:2);a.platform(cairo,142,t>=140.24?0:2);
    ship(a,F(20),{v(3425+67*(t-132),594,-1641),ry(.104)},1,1.16);
    ship(a,C(4),{v(5920+44*(t-132),-1089,4119),ry(.121)*rx(.12)},2,.78);
    ship(a,K(2),{h.p+v(-2647,471,-3860),ry(PI+.08)},2,.65);
    ship(a,K(3),{h.p+v(-3547,-921,-5157),ry(PI+.15)},2,.71);
}
void localOrbit(Battle& a){
    a.sun=rollDeck.inv(keySun);a.earth=rollDeck.inv(earthVector);a.radius=.804f;
    a.north=axis(a.earth,-.247f)*Y;a.longitude=.5236f;a.latitude=.170f;
}
void incoming(Battle &a,float t){
    localOrbit(a);
    a.weave=.004;a.exposure=.82;a.bloom=1.23;
    Pose h=nest(t),lead=tick(t,0);
    if(t<127.76){
        float u=lin(t,124.88,127.76);
        V opening=h*dock(0);
        float b=t-embark(0),stroke=s(b,-.06,1.26);
        float catchup=s(b,driveCatch,1.86);
        V rack=opening-Y*33;
        V p=lead.p;
        float lag=rampIntegral(b-driveCatch,.16);
        // The operator follows the cradle down, then lags behind ignition. With
        // the roll held steady the gap opening above the Tick reads as free fall.
        V eye=v(-62+105*u+34*catchup,-34-21*stroke,84+31*stroke+16*catchup);
        eye+=p+v(lag*38,(rack.y-p.y)*.109,0);
        V aim=p+v(-3+1.5*stroke+lag*39,1+(rack.y-p.y)*.106-12*catchup,-1);
        a.frame(eye,aim,62+6*stroke+6*catchup,.027-.032*u-.036*catchup);
        a.iris=.268;a.focus=length(eye-p);a.sc=p;a.span=268;
        a.power=1.46;a.exposure=.794;
        // Work lights are bolted inside the carrier lip. Let the
        // leading edges pick up the loading channel as the craft drops
        // out of its blue light, before the drive lights from behind.
        float fall=s(b,.28,1.54);
        a.light(p+v(-23,-27,36),ICE*(.527f+.373f*fall),42);
        a.light(opening+v(-27,-18,57),v(.332,.732,1.246)*1.576,41);
        a.light(opening+v(24,-16,-53),v(.724,.349,1.24)*1.432,44);
        a.light(opening+v(58,-16,6),v(.416,.383,1.24)*.898,42);
        a.light(opening+v(8,-21,43),v(.65,.27,1.06)*.294,19);
        a.light(opening+v(-3,-19,-51),v(.288,.756,1.33)*1.58,39);
        a.light(opening+v(-51,-9,-17),v(.862,.746,.867)*.581,32);
        float b0=b-driveCatch;
        a.shake=.0026*pulse(b,.01,.073,.096)+.008*pulse(b0,.092,.096,.21);
        for(int k:{-1,1}){
            V lit=lead*v(-30.37,1,k*6.09);
            a.flare(lit,9.8,b0-.076,.079,LILAC,1.31);
            a.light(lit+X*2,LILAC*(.17*s(b0,-.24,.02)+.84*pulse(b0,.097,.099,.21)),13.);
            float chill=s(b0,-.157,.023)*s(b0,.26,.089);
            a.glow(lit,9.3,LILAC*chill*.57,1.5);
            if(b>0&&b<.83){
                for(float x:{-12.f,12.f}){
                    V vent=opening+v(x,-24,39*k);
                    a.fx(4,vent-Y*(b*36),{},4+11*b,ICE*.41,b*1.17f,162+k*2+x,s(b,0,.12)*s(b,.829,.17)*.39);
                    a.eject(vent,-Y,.41,.036,63,b,13,581+x+k,ICE*.34,0);
                }
            }
        }
    }else if(t<130.64){
        float u=lin(t,127.76,130.64);
        float snap=s(u,.17,.69)-.113*s(u,.59,.77);
        a.frame(h.p+v(-1827-557*u,-1031-693*u,3011+793*u),h.p+v(-231-561*u,-481+37*snap,-32),63+21*snap,.17-.071*u);
        a.sc=h.p;a.span=2684;
        a.iris=1.71;
    }else if(t<134.48){
        float u=lin(t,130.64,134.48);
        V eye=lead.p+v(152-37*u,14+18*u,69-27*u);
        V aim=lead.p+v(-34*u,6-7*u,21);
        a.frame(eye,aim,61+9*u,-.28+.27*u);
        a.sc=lead.p;a.span=278;
        a.iris=.165;a.focus=160;
        a.weave=.0032;
    }else if(t<137.84){
        float u=lin(t,134.48,137.84);
        V p=lead.p;
        // Leave room below the boarding craft for the flak screen.
        // Hold a steady pan across the explosion, with no recentring.
        V eye=p+v(-315+203*u,43-69*u,71+83*u);
        float pull=.28f*u+.72f*smooth(u);
        a.frame(eye,p,57-11*pull,.184-.34*u);
        a.aim=eye+a.dir(.115f+.076f*pull,.075f-.314f*pull)*length(eye-p);
        a.focus=length(eye-p);
        a.weave=.0027;
        a.sc=p;a.span=1418;
        a.iris=.124;
    }else if(t<140.24){
        float u=lin(t,137.84,140.24);
        auto h=follow(t,2);
        V p=h.mount.p;
        V eye=p+v(12+16*u,26-12*u,66-7*u);
        V target=p+h.mount.b.x*(6.1+4.2*u);
        a.frame(eye,target,56-10*u,-.161+.143*u);
        a.span=58;a.sc=p;
        a.iris=.094;a.focus=length(eye-(p+h.mount.b.x*21));
        a.weave=.0021;a.shake=.0024;
        for(int j=0;j<36;j++)a.shake+=.0047*pulse(t-roundTime(2,j),.019,.012,.038);
        a.light(p+v(39,23,36),ICE*.49,19);
    }else{
        float u=lin(t,140.24,145.52),b=t-capture(0);
        V seal=Grapple::wall(0);
        // Drift past the casing on approach. The lens does not ride
        // the extending pressure sleeve or the spring at impact.
        float pan=s(b,-1.224f,.193f);
        float depth=Grapple::depth(0,O);
        V tip=lead.p+lead.b.x*(28.f+(depth+.317f-28.f)*pan);
        // Stay broadside through the intercept, favouring the leading edge.
        // Ease past the joint only once the outer locking arms have seated.
        float close=s(b,-.34,2.81),drift=s(b,-1.74,2.85);
        float settle=s(b,-.094f,.273f);
        V contact=tip+(seal-tip)*settle;
        V look=contact+X*(21-13.31*close)+Y*(.83+.341*drift);
        // Slip under the near claw. The cut and the forward lenses both
        // remain in sight through the narrowing space between the tines.
        float rise=s(b,-1.311f,2.217f);
        float elev=.249f-.647f*rise;
        V eye=look+v(28-14.21*drift,sinf(elev)*(120-69*close),cosf(elev)*(120-69*close));
        a.frame(eye,look,59-9.2*close,-.171+.176*s(b,-1.67,3.5));
        a.sc=contact;a.span=97;a.iris=.055+.064*close;
        a.focus=length(eye-(contact+v(6,.5,2)));
        a.weave=.0023;a.shake=.002+.022*pulse(b,.033,.036,.23);
        a.exposure=1.04;
        a.light(contact+v(19,16,33),ICE*1.05,21);
    }
    raidingParty(a,t);
}
