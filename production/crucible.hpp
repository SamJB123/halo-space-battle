#pragma once
#include "debt.hpp"
#include "chamber.hpp"
// Coordinates fixed to the torn ventral gallery. +X points through the
// opening into the ship. Positions in metres preserve suit-scale detail.
namespace Crucible {
using MarkVI::State;
using MarkVI::mix;
using MarkVI::transform;
inline Pose inverseFrame(Pose r){
    Basis b={r.b.inv(X),r.b.inv(Y),r.b.inv(Z)};
    return {b*(-r.p),b};
}
inline Pose gate(){return {Daylight::wound,face(Daylight::cutAxis(),Z)};}
inline Pose outer(float t){return flagship(Closing::entryOrbit+(t-rimAt))*gate();}
inline Pose through(float t){
    float u=t-rimAt,b=t-zero;
    if(u<=0)return inverseFrame(outer(t))*Ventral::chargeWorld(Ventral::entry+u);
    // Torque from the stream gradually aligns the casing with the
    // channel. Match both the last velocity and the ongoing roll.
    static const Pose coast=inverseFrame(outer(rimAt))*Ventral::chargeWorld(Ventral::entry);
    float roll=atan2f(coast.b.y.z,coast.b.y.y);
    float tilt=.031f*(sinf((Ventral::entry+u)*2.23f)-sinf(Ventral::entry*2.23f));
    Basis spin=coast.b*rz(tilt)*rx(.144f*u);
    Basis slip=rx(roll+.144f*u-.062f*std::max(u-3.48f,0.f)*s(u,3.48,5.27));
    Basis slow=slip*rz(.072f+.08f*sinf(.32f*b))*ry(.051-.016f*cosf(.59f*b));
    return {X*entrySpeed(b),MarkVI::interpolate(spin,slow,s(u,.08,4.52))};
}
inline State passenger(float t){
    float b=t-rimAt;
    auto z=Ventral::ride(Ventral::entry+b);
    float squint=s(b,-.43,.69)*s(b,2.37,1.33);
    z.look=z.look*rz(-.177*squint)*ry(.219*s(b,.29,1.62));
    for(int i=0;i<2;i++){
        float k=2*i-1;
        float relax=s(t,212.4,214.51);
        z.elbow[i]=mix(z.elbow[i],v(-.422,-.234,.773*k),relax);
        z.wrist[i]=Ventral::graspSpine(z,i);
    }
    return z;
}
inline void coals(Battle& a,float t,float along){
    Rng r(3326);
    for(int j=0;j<1230;j++){
        float flight=t-213.04;
        float x=r.f(-126,279);
        float toss=r.f(9,51),speed=r.f(-26,6.3);
        float d=r.f(.1,1.47);
        Basis b=rx(r.sym(PI));
        V dir=b*Y;
        V pos=dir*toss+X*(x+flight*speed);
        V spin=r.dir();
        float turn=r.sym(4.9);
        float scale=r.f(.037,.57);
        float power=r.f(.19,1.82);
        if(fabsf(pos.x-along)>199.f)continue;
        float heat=s(t,219.42,216.1)*power;
        float flicker=.68+.27*sinf(7.3*t+j);
        if(j%3){
            a.line(pos,pos+(X+dir*.27)*d,scale*.137,EMBERS*heat*flicker*1.461,.74);
            a.glow(pos,scale*1.3,EMBERS*heat*flicker*.51);
        }else{
            Basis basis=::axis(spin,turn*flight);
            a.obj(DEBRIS,{pos,basis.scale(v(1,.142,.39)*d)},{},{},{},false);
            a.glow(pos,d*1.16,EMBERS*heat*.097,2);
        }
    }
}
// Shards in the shear layer. The charge is inside the slow central
// column. These travel in the outward jet, in the hull frame, and
// retain a fixed phase all the way through the mouth of the gallery.
inline void spray(Battle& a,float offset,float along){
    Rng r(35687);
    float lights=s(offset,-2.33,-1.97)*s(offset,3.98,2.16);
    if(lights<.0001f)return;
    for(int j=0;j<1187;j++){
        float phase=r.sym(PI);
        float x=r.f(-347,401);
        float speed=r.f(6.73,24.1);
        float spiral=phase+r.sym(.163)*offset;
        float dist=r.f(1.56,6.84);
        V at=v(x-speed*offset,dist*cosf(spiral),dist*sinf(spiral));
        float seed=r.f(),width=r.f(.007,.052);
        float glow=r.f(.41,1.53);
        V spin=r.dir();
        float turn=r.sym(5.77);
        float len=r.f(.04,.31);
        float bright=r.f(.18,.874);
        if(abs(at.x-along)>79)continue;
        V line=v(1,.062*sin(spiral),-.062*cos(spiral));
        float flicker=.65f+.35f*sinf(offset*turn*3.81f+x);
        float power=glow*(.56+.93*flicker)*lights;
        if(seed<.47f){
            V tint=mix(EMBERS,v(1.8,1.19,.231),bright);
            a.line(at,at+line*len,width,tint*power*7.64,.827);
            a.glow(at,width*2.68,tint*power*.586,1.118);
        }else{
            V shape=v(1,.146,.463)*width*1.83f;
            a.obj(DEBRIS,{at,axis(spin,turn*offset).scale(shape)},{},{},{},false);
            if(seed>.795)a.glow(at,width*1.62,EMBERS*power*1.28);
        }
    }
}
// An uninterrupted tilt off the visor. Keep John to camera right so
// the reactor appears ahead of him through the mouth of the bore.
// The first column of the move is azimuth, distance and rise.
inline void driftLens(Battle &a,float b,Pose h,State z){
    const LensMark orbit[]={
        {-6.72,{36,1.34,.162},{.045,.004,-.081},54,-.197},
        {-5.81,{46,1.14,.087},{.062,.002,-.113},51,-.239},
        {-4.86,{58,1.071,.041},{.063,-.015,-.116},51,-.26},
        {-3.92,{72,1.238,.090},{.103,-.021,-.122},52,-.246},
        {-2.79,{97,2.106,.182},{.232,-.071,-.14},55,-.181},
        {-1.65,{126,4.57,.396},{.492,-.356,-.289},59,-.109},
        {-.61,{149,7.461,.692},{.861,-.518,-.79},62,-.012},
        {.612,{160,9.576,.893},{1.02,-.61,-1.313},63,.033},
        {1.94,{162,10.61,1.014},{.911,-.681,-1.826},62,.062},
        {3.32,{156,9.59,1.101},{.739,-.641,-1.513},58,.088},
        {4.54,{142,7.27,1.25},{.327,-.484,-.832},54,.104},
        {5.62,{128,5.31,1.19},{.279,-.36,-.37},51,.122},
        {6.37,{121,4.36,1.079},{.242,-.273,-.23},49,.128}};
    auto m=moveLens(orbit,b);
    V helm=z.helmet().p;
    V pivot=helm+m.point;
    V side=ry(rad(m.eye.x))*X;
    V pos=pivot+side*m.eye.y+Y*m.eye.z;
    auto eye=h*pos;
    auto p=h*pivot;
    a.frame(eye,p,m.fov,m.roll,h.b.y);
    float rack=s(b,-.87,.88)*s(b,4.13,2.43);
    float near=length(pos-(helm+z.look*v(.119,.011,-.038)));
    near+=(length(eye-p)-near)*s(b,-4.06,-.91);
    a.focus=1/((1-rack)/near+rack/length(eye-focus));
    a.iris=.019f+.041f*s(b,-3.7,-1.3)-.038f*rack;
    a.shake=.0044*s(b,-1.55,-5.7)+.008*bell(b,-4.79,.331);
    a.weave=.00211-.00146*s(b,-3.37,-.31);
    a.exposure=.349+.167*s(b,-3.94,-2.16)-.289*s(b,-1.67,.213)+.237*s(b,2.58,4.88);
    a.bloom=.87+.31*s(b,-3.71,-1.28);
}
inline void bounce(Battle& a,float b,Pose h,State z,float strength){
    auto lamp=[&](V p,V e,float r){a.light(p,e*strength,r);};
    auto helm=h*z.helmet();
    float dist=length(h.p-focus);
    float rim=1+.048*sinf(7.23*b);
    lamp(focus,v(.781,.771,1.47)*rim*7.84,std::max(19.f,dist*1.15f));
    lamp(helm*v(-2.01,2.16,.639),v(.35,.521,.846)*.811,4.61);
    lamp(h*v(.241,1.431,-2.61),v(.531,.746,1.434)*1.102,4.5);
    lamp(helm*v(1.47,.75,2.29),v(.291,.454,.847)*.881,4.11);
    lamp(h*v(.63,2.49,2.21),v(.613,.694,1.241)*1.311,4.46);
    lamp(h*v(-1.737,2.617,-.552),v(.507,.69,1.26)*.991,3.89);
    lamp(h*v(2.93,1.84,-.38),v(.453,.628,1.37)*3.67,3.35);
    lamp(h*v(-.739,.071,2.12),v(.67,.36,.94)*.992,3.06);
}
inline void passage(Battle &a,float t){
    float u=t-rimAt;
    localOrbit(a);
    a.rebase(inverseFrame(outer(t)));
    Pose d=inverseFrame(gate());
    Pose h=through(t);
    State z=passenger(t);
    float breachTime=Daylight::impact+(Closing::hull-Closing::first)+u;
    a.bloom=.96;a.weave=.0022;a.blue=.92;
    a.skyLight=.197*s(t,215.15,213.74);
    float heat=s(u,-2.31,-1.233)*s(u,3.22,1.51);
    float transit=s(u,-2.17,-1.76)*s(u,3.58,2.61);
    a.furnace={transit,u,0,heat};
    a.cargo=q(h.p);
    a.time=t;
    if(u<Closing::visor-Closing::hull){
        const LensMark shoulder[]={
            {-2.93,{-9.51,2.473,-6.57},{1.6,.31,-1.748},63,-.164},
            {-2.22,{-7.68,2.36,-6.88},{1.12,.494,-.837},60,-.196},
            {-1.53,{-6.48,2.29,-6.71},{.88,.675,-.386},58,-.223}};
        auto m=moveLens(shoulder,u);
        a.frame(h*m.eye,h*m.point,m.fov,m.roll,h.b.y);
        a.focus=length(m.eye-m.point);a.iris=.041;
        a.shake=.004+.009*pulse(t,212.83,.127,.193);
        a.exposure=.46-.126*heat;
    }else driftLens(a,t-zero,h,z);
    a.sc=h.p;a.span=8.7;
    a.sun=norm3(v(-.86,.43,.25));
    a.power=.368+heat*.49;
    V orange=v(1.12,.275,.033),red=v(1.4,.141,.021);
    float jitter=1+.097*sinf(t*27)+.128*sinf(t*12.62)+.23*sinf(6.34*t);
    // Two washes of light as the molten lips pass across the visor.
    float plume=.82f*bell(h.p.x,-99.f,24.f)+1.87f*bell(h.p.x,51.f,18.f)+.61f*bell(h.p.x,113.f,11.f);
    jitter*=.873f+plume*.81f;
    // Sheets of burning fuel stream out of the fixed gallery. Passing
    // successive plumes rakes the light along the charge and its rider.
    for(int i=0;i<9;i++){
        float angle=i*2.3947f-.51f;
        V near=rx(angle)*v(-132.7f+37.16f*i-10.1f*u,6.7f+.6f*cosf(2.73f*i),0);
        float fold=1+.144*sinf(19.6f*u+angle)+.19f*sinf(8.3f*u-angle);
        a.light(near,v(1.37f,.261f,.053f)*(5.21f*fold*heat),6.3f);
    }
    float out=s(t,214.86,212.56);
    if(u<4.19){
        auto lamp=[&](V p,V l,float d){a.light(p,l*s(u,4.19,2.42),d);};
        lamp(h*v(2.7,3.01,-.336),ICE*1.23*heat,4.78);
        float cold=s(u,1.677,3.27);
        lamp(h*v(2.71,2.33,-3.18),orange*(9.9*heat*jitter+2.13*out),6.19);
        lamp(h*v(.6,3.24,2.81),red*(5.761*heat*jitter+1.81*out),5.64);
        lamp(h*v(-2,3.43,-.141),v(1.21,.285,.053)*(5.3f+6.9f*plume)*heat,5.1);
        lamp(h*v(-1.72,4.33,2.71),ICE*(1.09+1.78*out-.82*cold),7.41);
        lamp(h*v(3.18,1.87,.32),v(.37,.423,1)*4.91*cold,6.09);
        lamp(h*v(.22,.72,-3.12),v(.489,.671,1.17)*(1.1+out-.93*cold),5.27);
    }
    float interior=s(u,2.42,4.19);
    if(interior>0)bounce(a,t-zero,h,z,interior);
    warhead(a,h,.24,.003,0);
    MarkVI::draw(a,h,z);
    // The lens can see both the exposed frame and the gallery while
    // crossing the wound. Keep both in the reflection probe as well.
    Daylight::breachedShip(a,breachTime,d);
    Daylight::galleryBlast(a,breachTime,d);
    {
        float occult=s(h.p.x,-102.,76.);
        a.obj(GALLERY,{},Q{0,0,0,-8},{},{},false);
        a.skyLight*=1.-occult;
        a.power+=occult*((.021f+heat*.42f)-a.power);
        a.stars*=1.-occult;
        a.blue=.92f-.31f*interior;
        a.span=8.7f-1.7f*interior;
        a.sun=norm3(mix(a.sun,norm3(v(-.121,.626,-.81)),interior));
        a.power+=.022*interior;
        float pool=occult*s(u,4.02,2.823);
        a.light(v(112,23,-11),v(1.31,.261,.043)*4.12*pool,99);
        a.light(v(156,-13,41),v(1.31,.151,.017)*2.41*pool,53);
        a.light(v(243,16,6),v(.23,.374,.86)*pool,43);
        a.light(v(299,13,-16),v(.23,.31,.94)*2.1*pool,37);
        chamber(a,t-zero);
        a.furnace.z=s(u,.24,2.51);
        for(int i=0;i<29;i++){
            Rng r(773+i*773);
            float age=t-r.f(215.89,217.12);
            float size=r.f(15,69);
            V centre=v(r.f(36,123),r.sym(42),r.sym(42));
            a.fire(centre+X*age*4,size,age,r.f(2.31,3.78),632+i,v(1.1,.85,.66),0,r.f(.93,2.3));
        }
        for(int j=0;j<12;j++){
            Rng r(4321+j*921);
            V c=rx(j*2.4)*v(68+j*9,49-j*.46,0);
            a.eject(c,-norm3(v(0,c.y,c.z)),1.68,.59,27,t-216.67f-.043f*j,31,j*198,SUN);
        }
    }
    if(t<219.42)coals(a,t,h.p.x);
    spray(a,u,h.p.x);
    // Keep the exterior plumes alive until the end of their burn.
    Rng r(9717);
    for(int i=0;i<33;i++){
        V radial=rx(i*2.39996)*Y;
        float age=t-r.f(211.92,214.52);
        V p=radial*r.f(34,88)+X*r.f(-71,151);
        float w=r.f(32,94),life=r.f(2.83,4.37);
        float power=r.f(.61,1.37);
        a.fire(p-radial*age*3.61,w,age,life,732+i,v(1.01,1.13,1.171),0,power);
    }
}
}



