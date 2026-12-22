#pragma once
#include "pursuit.hpp"
// From the first detonation down to the blue conductors, then rise to the
// broadside. Lens and focus change during the move, without an edit or a second stage.
const LensMark railDolly[]={
    // Pull away from Malta. Athens falls into the open side of the frame.
    // The camera then passes behind Cairo and dives along its upper rails.
    {82.64,{-1141,844,-3787},{-1198,317,-6951},38,.124},
    {83.17,{-1123,873,-3436},{-1188,318,-6951},41,.109},
    {84.21,{-1091,834,-2541},{-1252,319,-6893},46,.037},
    {85.05,{-1109,595,-1555},{-1833,-247,-6199},50,-.233},
    {86.11,{-1148,132,-188},{-2559,-1067,-5375},53,-.359},
    {86.96,{-743,-127,1116},{-2581,-1116,-4761},50,-.349},
    {87.49,{-329,-122,1679},{-2221,-923,-4253},51,-.346},
    {88.43,{329,55,2256},{-1144,-458,-2148},56,-.316},
    {89.37,{767,175,2374},{-273,-161,-467},51,-.35},
    {89.84,{879,201,2295},{-119,-111,-143},47,-.34},
    {91.63,{815,195,1889},{4,-74,-68},42,-.32},
    {92.78,{749,138,1321},{44,-45,0},49,-.20},
    {93.52,{694,57,882},{107,-37,12},57,-.244},
    {94.34,{592,6,531},{233,-22,16},64,-.109},
    {95.33,{600,-13,348},{414,-26,22},67,.12},
    {95.88,{662,27,425},{527,-7,15},62,.05},
    {96.56,{835,94,625},{552,-2,-17},52,-.188},
    {97.26,{1109,126,1069},{503,-11,-29},39,-.311},
    {97.92,{1147,133,1144},{527,-4,-18},36.3,-.297},
    {98.845,{1140,149,1181},{537,0,-14},36,-.284},
    {muzzle,{1108,137,1096},{604,0,-14},37,-.284}
};
// These marks live in the moving frame of the projectile. The initial mark is
// exactly the camera at the end of the deployment move, expressed about the bore.
const LensMark pickup[]={
    {muzzle,{386,137,1096},{-118,0,-14},37,-.284},
    {99.024,{303,109,876},{-92,7,-14},43,-.268},
    {99.073,{162,48,499},{-54,2,-9},56,-.214},
    {99.121,{33,13,147},{-11,1,-2},61,-.143},
    {99.155,{16,9,89},{-3,0,0},59,-.092},
    {99.214,{61,9,95},{4,0,0},54,-.072},
    {99.338,{126,14,103},{22,3,0},47,-.149},
    {99.54,{239,26,132},{31,5,0},46,-.229},
    {99.813,{359,29,132},{58,9,-3},46,-.214},
    {100.04,{389,19,120},{70,6,0},46,-.18},
    {100.36,{303,26,119},{50,2,0},44,-.21}
};
void gunDeck(Battle &a,float t){
    float b=t-muzzle;
    float charge=(.87f*s(t,92.28,97.46)+.13f*s(t,97.41,98.91))*s(b,.55,.04);
    float flash=pulse(b,.0,.012,.17);
    auto l=moveLens(railDolly,t);
    V relative=O;
    float close=s(t,93.04,94.38)*s(t,96.83,95.89);
    Stage deck(t);
    deck.frame(rollDeck*l.eye,rollDeck*l.point,l.fov,l.roll,rollDeck.y);
    deck.span=942-655*close;
    deck.sc=rollDeck*l.point*close;
    deck.exposure=.79-.47*flash;deck.bloom=1.28;
    deck.weave=.0032+bell(t,93.34,.68)*.0028;
    deck.shake=pulse(b,.054,.055,.29)*.036+bell(t,supportAt[0]+.02,.093)*.006+bell(t,supportAt[1]+.017,.076)*.008;
    deck.iris=.32-.16*close;
    deck.focus=length(l.eye-l.point)-56*bell(t,98.41,1.28);
    if(b<0){
        static_cast<Stage&>(a)=std::move(deck);
    }else{
        relative=penetrator(t);
        trackingRound(a,t);
        float change=s(t,99.78,100.17);
        float lens=s(t,99.03,99.93);
        if(change<1){
            auto m=moveLens(pickup,t);
            Basis orbit=rx(-2.17f*(1-s(t,99.047,99.235)));
            a.frame((orbit*m.eye)*(1-change)+a.eye*change,
                    (orbit*m.point)*(1-change)+a.aim*change,
                    m.fov*(1-change)+a.fov*change,m.roll*(1-change)+a.roll*change,orbit.y);
            a.focus=(length(m.eye)+37*s(t,99.11,98.981))*(1-change)+a.focus*change;
        }
        a.span=deck.span*(1-s(t,98.981,99.17))+a.span*s(t,98.981,99.17);
        a.sc=(deck.sc-relative)*(1-s(t,muzzle,99.114));
        a.exposure=deck.exposure*(1-lens)+a.exposure*lens;
        a.weave=deck.weave*(1-lens)+a.weave*lens;
        a.shake+=deck.shake;
        a.iris=deck.iris*(1-lens)+a.iris*lens-.258f*bell(t,99.156,.114f);
        a.bloom=deck.bloom*(1-lens)+a.bloom*lens;
        a.translate(relative);
    }
    a.platform(mainGun,142,t<99.46?0:t<100.68?1:2,charge);
    if(charge>.01&&b<0){
        V wave=mainGun*(Y*(865*charge-19));
        float power=s(charge,.08,.32)*s(charge,.9,.68);
        for(int j=0;j<4;j++){
            V at=wave+rollDeck*rx(j*PI*.5f)*v(0,56,0);
            a.light(at,ARC*.96*power,31);
            a.glow(at,41,ARC*.086*power);
        }
    }
    if(b>0&&b<.93f)a.wakeVolume=q(bore,b);
    if(b>-.46&&b<2.5)a.mac(mainGun,muzzle,rangeMAC,speedMAC,1,travelled(t));
}
void pierce(Battle &a,float t){
    float b=t-penetration;
    Pose target=prey(impactClock(b));
    V x={-96,0,0},dir=X,origin=target*x,local=target.b.inv(dir);
    const auto& field=Veil::field(Veil::Ket);
    V contact=target*field.first(x-local*1600,x);
    V exit=target*field.first(x+local*1600,x);
    float kick=pulse(b,.097,.108,.29)+.67*pulse(b,.81,.13,.37);
    a.weave=.0045;a.shake=kick*.017;
    a.span=1220;a.sun=norm3(v(-.22,.45,-.89));
    a.exposure=.88-.37*pulse(b,.06,.08,.24);a.bloom=1.17;
    if(t<110.48){
        // Cut on the moving round. These two views share both the bearing
        // across the screen and a lower-left point of interest. The long lens
        // holds its ground until the shield goes and the operator punches in.
        float u=lin(t,107.04,110.48);
        float zoom=s(b,.173,.728)-.091*s(b,.652,1.07);
        float lag=s(b,-.38,.548);
        V eye={5090-254*u,-1626+173*u,2652+264*u};
        V aim={-227+240*lag+127*zoom,-210+161*lag+64*zoom,531-399*lag-94*zoom};
        a.frame(eye,aim,38.4-14*zoom,-.317+.073*u);
        a.focus=length(eye-origin);a.iris=1.89;
    }else if(t<113.36){
        float u=lin(t,110.48,113.36);
        a.frame(v(1221-144*u,64-93*u,183-91*u),origin+v(69,-19+18*u,0),53+11*u,.12+.24*u);
        a.sun=norm3(v(-.6,.31,-.56));
        a.focus=1399-302*u;a.iris=.94;
    }else{
        float u=lin(t,113.36,117.2);
        float snap=s(u,.19,.39)-.066*s(u,.37,.53);
        a.frame(v(738-331*u,718-945*u,3023+311*u),origin+v(9+214*u,26,0),44+21*snap,-.11-.10*u);
        a.sun=norm3(v(-.38,.63,-.78));
        a.focus=3161-902*s(u,.7,.88);a.iris=1.6;
        a.shake+=.019*pulse(t,115.29,.08,.5);
        Pursuit::sweep(a,t);
    }
    size_t base=a.placements.size();
    a.split(KET,target,x,local,b,64,39);
    Cast::identify(a,K(0),base);
    // The tracer disappears into the shield. The molten exit spray continues on the same bearing.
    if(b>-.79&&b<.53){
        V p=penetrator(t)-strike;
        if(b<.22f)a.obj(ROUND,{p,rx((t-100)*8)});
        float incoming=s(b,-.041,-.58);
        a.slug(p,dir,7+4.64*incoming,1090+836*incoming,2.3+.72*incoming,ICE);
        a.glow(p,217,ICE*.57*incoming,3.18);
        a.fx(5,p,p,847,ICE*.24*incoming,0,0,0,.014);
        a.light(p,ICE*7,361);
    }
    auto shield=Veil::field(Veil::Ket).first(x-local*1600,x);
    a.shield(target,Veil::Ket,shield,b+length(x-shield)/(speedMAC*(1-ramp)),.86,.99,true);
    a.flare(contact,364,b+.045,.072,LILAC);
    a.blast(contact,-dir,118,b+.063,32,1.88,7,94);
    a.blast(exit,dir,158,b-.064,42,2.9,14,278);
    if(b>.065){
        V end=penetrator(t)-strike;
        a.wake(exit,end-exit,(30+b*52),ICE*1.37*expf(-3*b),b);
        a.eject(exit,dir,.34,13,1370,b-.059,218,713,EMBERS);
        a.eject(exit,dir,.19,12,2867,b-.05,185,49,ICE);
    }
    a.blast(origin+v(0,117,20),Y,136,b-.73,471,2.44,11,101);
    a.blast(origin+v(-35,-107,55),-Y,87,b-1.05,4571,2.4,9,84);
    a.blast(origin+v(62,55,139),v(.44,.58,1),90,b-1.89,158,2.28,5,73);
    for(float k:{-1.f,1.f}){
        V fracture=origin+target.b*v(0,29,124*k)+v(.17,k*.42,.31)*47*b;
        a.blast(fracture,v(.4,k,.2),79,b-3.25-k*.27,947+int(k),2.4,5,51);
    }
    a.blast(origin+v(233,141,202),norm3(v(.24,.88,.44)),344,b-7.614,753,3.24,21,365);
    a.blast(origin+v(74,-109,-61),norm3(v(-.29,-1,.3)),222,b-8.12,419,3.,12,202);
    a.eject(origin,Y,3.76,28,238,b,210,262);
}
void firstMac(Battle &a,float t){
    if(t<107.04f)gunDeck(a,t);
    else{pierce(a,t);a.translate(strike);}
    a.sun=keySun;a.earth=earthVector;a.radius=.804f;a.north=axis(earthVector,-.247f)*rollDeck.y;a.longitude=.5236f;a.latitude=.170f;
    a.trajectory(bore,strike,penetrator(std::clamp(t,muzzle,penetration)),0,t>=muzzle&&t<=penetration);
    if(t>=107.04f)a.platform(mainGun,142,2);
    if(t<107.04f)ship(a,K(0),Theatre::intoGun(Theatre::shipAt(K(0),t)),t<105?2:t<106.3?1:0,.91);
    for(int i=0;i<2;i++){
        int objective=i?3:0;
        // At the time of Cairo's first shot the other two guns in this cluster
        // are wreckage. Two much more distant batteries have intersecting arcs.
        Pose standby=reserveGun(i);
        float start=supportAt[1-i];
        V end=opposition(objective,start+3).p;
        V dir=norm3(end-standby.p);
        float charge=s(t,start-4.7f,start-.15f)*s(t,start+.56f,start+.02f);
        a.platform(standby,-1,t<100.54?1:2,charge);
        V src=standby*(Y*722);
        float flight=length(end-src);
        a.mac(standby,start,flight,speedMAC,1.07f);
        if(t>start-.08f&&t<start+.51f){
            float age=t-start;
            a.flare(src,678,age,.137,ICE,3.1);
            a.glow(src,1690,ARC*.19*pulse(age,.034,.067,.122));
        }
        a.trajectory(src,end,src+dir*std::clamp((t-start)*speedMAC,0.f,flight),0,t>=start&&t<start+flight/speedMAC);
    }
    fleetCorridor(a,t);
    if(t>99.56&&t<109.8)crossfire(a,t);
}

