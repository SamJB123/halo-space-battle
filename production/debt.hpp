#pragma once
#include "assault.hpp"
namespace Daylight {
// Simulation coordinates relative to the moving hull. +Y is up into the
// carrier. Keep the dodging cruiser and the fighters separated in depth.
constexpr float lost=204.596f; // Local VFX frames, relative to beam contact.
constexpr V cut={-72,17,17};
// The ordnance and the wreck are separately timed effects. The
// spacecraft, velocity at release and impact all use the orbital clock.
constexpr float impact=211.33f;
inline float clock(float t){return Closing::orbit(Closing::first+(t-impact));}
inline Pose cockpit(float t,int wing){
    float b=t-209.40f;
    float j=wing?1.f:-1.f;
    float evade=std::max(0.f,b-.84f-.08f*j);
    V pos=v(-1434-89*wing,-1473-9*wing,538+84*wing)+b*v(512,222,-124);
    V d=v(512,222,-124);
    // A split-S away from the belly, following the first release. Each
    // aircraft takes a different side of the hot debris cone.
    V bank=v(-24,-145,219*j);
    float pull=std::min(evade,2.16f);
    pos+=bank*pull*(evade-.5f*pull);
    d+=bank*pull;
    return {pos,face(d)*rx(PI+.21*j-.044+1.24*j*s(evade,0,.83))};
}
inline Pose wingman(float t,int i){return flagship(clock(t))*cockpit(t,i);}
inline float drop(int wing,int j){return impact+(Closing::rack-Closing::first)+wing*.193f+j*.122f;}
inline float reach(int wing,int j){return impact+wing*.329f+j*.122f;}
inline V rack(int j){return v(-1.85,-2.24,j?13.6:-13.6);}
// First hit on the actual gallery plating along each line of approach.
constexpr V breaches[2][2]={{{-510.06,-387.18,165.78},{-508.73,-391.15,182.89}},
                            {{-457.41,-424.20,193.06},{-446.34,-410.60,199.77}}};
inline V bull(int wing,int j){return breaches[wing][j];}
constexpr V wound={-481,-401,184};
inline V forwardMark(int wing,int j){
    constexpr V aim[2][2]={{{-512.36,-391.17,167.14},{-510.92,-395.30,183.87}},
                           {{-459.79,-428.06,194.64},{-448.76,-414.57,200.94}}};
    return aim[wing][j];
}
inline V dart(float t,int i,int j){
    float start=drop(i,j);
    float u=lin(t,start,reach(i,j));
    Pose h=cockpit(start,i);
    V tip=h*rack(j),mark=forwardMark(i,j);
    V p=tip+(mark-tip)*u;
    V d=v(512,222,-124)*(reach(i,j)-start);
    return p+(tip+d-mark)*u*(1-u)*(1-u)+h.b.z*(j?18:-18)*sq(sinf(PI*u));
}
inline V cutAxis(){
    float cruise=(Ventral::journey(Ventral::entry)-Ventral::journey(Ventral::entry-1));
    V relative=Ventral::launchBay().b*Ventral::outward()*cruise-v(-72,22,8);
    return norm3(flagship(Closing::entryOrbit).b.inv(relative));
}
inline float detonation(){return reach(1,1)+.032f;}
inline void breachedShip(Battle& a,float t,Pose d,int lod=0,float power=.8){
    float elapsed=t-detonation();
    if(t<reach(0,0)){ship(a,Cast::Day,d,lod,power);return;}
    // Let all four bombs strike solid armour. Don't remove the common
    // section until the last fuse blows below the gallery.
    Q hole=q(wound,96.f*s(elapsed,0,.238)+21.f*s(elapsed,.186,.713));
    Q axis=q(cutAxis());
    auto start=a.placements.size();
    ship(a,Cast::Day,d,lod,power,true,hole,axis,elapsed);
    if(elapsed>=0)a.obj(SYFON_FRAME,d,{0,0,elapsed,-8},hole,axis,false,lod);
    for(auto ix=start;ix<a.placements.size();ix++){
        auto &o=a.placements[ix].obj;
        for(int i=0;i<2;i++)for(int j=0;j<2;j++){
            float age=t-reach(i,j);
            o.seams[i*2+j]=q(bull(i,j),age<0?0:1.8+7.6*s(age,0,.13));
        }
    }
}
inline void strikeStores(Battle &a,float t,Pose carrier,const std::array<Pose,2> &formation){
    for(int i=1;i>=0;i--){
        Pose h=formation[i];
        for(int j=0;j<2;j++){
            float start=drop(i,j),age=t-start;
            float b=t-reach(i,j);
            V p=carrier*bull(i,j);
            if(b<0){
                V at=t<start?h*rack(j):carrier*dart(t,i,j);
                V dir=t<start?h.b.x:carrier.b*norm3(dart(t+.006,i,j)-dart(t-.006,i,j));
                Pose missile={at,face(dir,h.b.y).scale(W*.54f)};
                float power=s(age,.068,.196);
                a.obj(ARCHER,missile,{0,power,0,-709});
                if(t<start)continue;
                V fire=wingman(start,i)*rack(j);
                a.trajectory(fire,flagship(clock(reach(i,j)))*bull(i,j),at,2);
                a.flare(fire,5.8,age-.041,.071,SUN,.53);
                a.glow(at,4.9,EMBERS*power*.79,4);
                a.plume(missile,-X*.34,.48,18,power,EMBERS);
                for(int n=0;n<18;n++){
                    float x=t-.031*n;
                    if(x<start+.083)break;
                    V y=flagship(clock(x))*dart(x,i,j);
                    V z=flagship(clock(x-.032f))*dart(x-.032f,i,j);
                    a.line(y,z,.82+.132*n,EMBERS*.52*power*expf(-.191f*n));
                }
            }else{
                V normal=-carrier.b.y;
                a.blast(p,normal,j?63:83,b,1436+i*79+j*31,1.43,7,87);
                a.eject(p,normal,1.74,1.23,486,b,116,1408+i*31+j,SUN);
                a.light(p+normal*48,EMBERS*3.44*expf(-b*3),196);
            }
        }
    }
}
inline void galleryBlast(Battle& a,float t,Pose carrier){
    V surface=carrier*wound;
    float b=t-detonation();
    if(b>=0)a.blast(surface,-carrier.b.y,241,b,971,2.07,18,248);
    if(b>0){
        a.fire(surface-carrier.b.y*(144*b+39),160,b,.76,253,W,0,1.527);
        a.eject(surface,-carrier.b.y,1.19,5.91,553,b,161,7300,EMBERS);
    }
}
#include "foundering.inc"
inline void across(Battle& a,float t,Pose d,Pose l){
    float b=t-lost;
    V nozzle=vent(d);
    V charge=Ventral::chargeWorld(clock(t)).p;
    V breach=l*cut;
    float z=s(b,-2.42,-1.1),tight=s(b,-2.2,-.18);
    float late=s(b,.43,4.69);
    V mid=nozzle+(breach-nozzle)*(.56-.147*tight+.149*late);
    V up=d.b.z;
    V sight=norm3(mid-charge);
    float roll=.084-.047*tight-.094*late+1.29*s(b,-.17,-2.617);
    V right=axis(sight,roll)*norm3(cross(sight,up));
    V high=cross(right,sight);
    float d0=11.39+1.57*z+3.44*sq(std::max(b+1.919f,0.f))+9.86f*s(b,-1.52f,.05f);
    float fov=60.6-24.2*tight+10.9*late+14*s(b,.63,2.1);
    float tan0=tanf(rad(fov*.5f));
    float relx=-.331+.452*s(b,-2.57,-.21)-.266*late;
    float rely=-.051-.19*tight+.1*late;
    V eye=charge-(sight+(right*relx+high*rely)*tan0)*d0;
    V correction=(right*.026f+high*.009f)*tight*s(b,2.36,1.09);
    a.frame(eye,eye+norm3(sight-correction)*144,fov,roll,up);
    a.shake=.012*pulse(b,.083,.083,.26)+.007*pulse(b,.812,.192,.421);
    float rack=s(b,-1.83,-.71);
    a.iris=.089-.078*rack;a.focus=1.f/((1-rack)/d0+rack/length(eye-breach));
    a.exposure-=.29*pulse(b,.054,.108,.274)+.188*tight;
    a.skyLight=.267-.182*tight;
    a.light(d*v(-1788,-1190,-96),v(.62,.71,1.11)*.245,1294);
    a.light(d*v(-221,-1300,-97),v(.52,.603,1.12),1719);
    a.light(l*v(311,499,-203),v(.48,.53,.71),787);
    Ventral::release(a,clock(t));
}
inline void lastLight(Battle& a,float t,Pose d,Pose l){
    Pose h=remnant(l,t-lost,-1);
    auto charge=Ventral::chargeWorld(clock(t));
    const LensMark relative[]={
        {206.52,{1.9,4.8,13.04},{0,0.61,-0.97},65,-0.57},
        {206.82,{1.99,5.27,13.87},{0,0.47,0.09},63,-0.59},
        {207.08,{-5.87,7.61,13.54},{0,0.33,-0.27},59,-0.48},
        {207.31,{-22.4,18.2,21.54},{-2.2,2,-1.7},57,-0.52},
        {207.55,{-117,35,46},{-17,-8,6.4},63,-0.39},
        {207.84,{-361,105,2},{-82,-45,35},72,-0.224},
        {208.11,{-538,59,20},{-318,-111,134},72,-0.12},
        {208.46,{-619,-12,130},{-379,-79,212},66,-0.143},
        {208.92,{-612,-47,332},{-399,-70,329},56,-0.237},
        {209.4,{-579,-71,442},{-309,-83,456},54,-0.302}};
    auto v0=moveLens(relative,t);
    V origin=charge.p;
    V eye=origin+h.b*v0.eye,aim=origin+h.b*v0.point;
    a.frame(eye,aim,v0.fov,v0.roll,-h.b.y);
    a.sc=aim;a.span=671;
    float rack=s(t,207.27,207.66);
    a.focus=length(eye-aim);
    a.iris=.094+.058*rack;
    a.shake=.011*pulse(t,207.043,.16,.21)+.006*bell(t,207.86,.184)+.009*bell(t,208.913,.09);
    a.skyLight=.31;
    a.exposure*=.784;
    a.light(h*v(-751,26,-93),v(.467,.609,1.04),321);
    a.light(h*v(-351,303,12),v(.68,.611,.713),261);
    a.light(h*v(-389,62,-284),v(.393,.44,.69),224);
    Ventral::release(a,clock(t));
}
void debt(Battle& a,float t){
    localOrbit(a);
    float b=t-lost,u=lin(t,206.52,209.40);
    Pose d=flagship(clock(t)),l=deployed(Cast::Lucky,clock(t));
    V from=vent(d),to=l*cut,ray=norm3(to-from);
    a.weave=.0031;a.bloom=1.16;a.exposure=.795;a.span=3132;a.sc=from;
    if(t<209.40){
        if(t<206.52)across(a,t,d,l);else lastLight(a,t,d,l);
    }else{
        // Ride with the leading wing, then follow the two pairs of weapons.
        auto attach=[](LensMark k){Pose h=cockpit(k.t,1);k.eye=h*k.eye;k.point=h*k.point;return k;};
        const LensMark pursuit[]={
            attach({209.4,{-83,-1.21,0.71},{-38,-0.29,1.36},51,0.023}),
            attach({209.54,{-105,-6,4},{-22,-0.56,4},54,0.012}),
            attach({209.79,{-163,-13,9},{3,0.62,18},61,0.018}),
            attach({210.11,{-216,-21,11},{41,-15,32},65,0.037}),
        {210.64,{-1114,-1389,441},{-786,-1112,436},71,0.094},
        {211.19,{-918,-1267,346},{-487,-621,214},66,0.028},
        {211.51,{-791,-1117,319},{-424,-366,156},61,-0.068},
        {211.95,{-653,-955,268},{-449,-296,161},57,-0.093},
        {212.28,{-551,-892,246},{-466,-333,177},56,-0.106}};
        LensMark m=moveLens(pursuit,t);
        a.frame(d*m.eye,d*m.point,m.fov,m.roll,d.b.y);
        a.light(d*v(-148,-1100,515),v(.79,.86,1.42),1280);
        a.light(d*v(-1096,-751,-240),v(.47,.592,1.02),981);
        float transfer=s(t,210.17,211.23);
        a.sc=d*m.point;a.span=473+413*transfer;
        a.focus=length(m.eye-m.point);a.iris=.283+.257*transfer;
        a.exposure*=1-.55*s(t,211.39,211.931);
        a.bloom=1-.35*s(t,211.39,211.89);
        a.skyLight=.16+.33*s(t,209.42,210.71);
        a.shake=.007*pulse(t,210.18,.12,.23)+.013*pulse(t,211.46,.078,.28)+.021*pulse(t,211.89,.151,.262);
    }
    lance(a,t,d,l);
    breachedShip(a,t,d);
    if(t<209.4)foundering(a,t,l);
    std::array<Pose,2> group{wingman(t,0),wingman(t,1)};
    for(int i=1;i>=0;i--){
        a.craft(LONGSWORD,group[i],t<208?1:0,1.28+.53*s(t,210.89,211.32));
        a.sortie(620+i);
    }
    strikeStores(a,t,d,group);galleryBlast(a,t,d);
}
}



