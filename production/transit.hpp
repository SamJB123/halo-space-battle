#pragma once
#include "theatre.hpp"
namespace Closing {
using MarkVI::mix;
inline float holes(float r){return Daylight::impact+(r-first);}
inline float split(float r){
    float age=r-victim;
    // A delayed run of explosions walks aft. Between impact and the
    // last engine failure both halves still coast on their old course.
    return Daylight::lost+age*(4.546f/(black-victim));
}
inline float drivePower(float r){
    const LensMark key[]={
        {101.84,{1.47}},{102.96,{.624}},{104.76,{1.18}},{107.57,{.73}},
        {109.72,{1.2}},{111.241,{.79}},{111.82,{.264}},{112.216,{.34}},
        {112.73,{.79}},{113.08,{1.17}},{113.43,{1.161}},{113.67,{.54}},
        {113.81,{.15}},{113.91,{.21}},{114.037,{.228}},{114.111,{.057}},
        {114.24,{.031}},{114.35,{.048}},{114.59,{.009}},{black,{0}}};
    float jitter=1+s(r,110.78,113.99)*(.189*sinf(71.83*r)+.134*cosf(r*49.13f));
    return moveLens(key,r).eye.x*jitter;
}
inline void beam(Battle& a,float r,Pose d,Pose l){
    if(r<projector-.76||r>sec(3079))return;
    float ignition=r-projector,b=r-victim;
    V from=vent(d);
    // The cruiser crosses a live beam. At contact the projector cuts
    // through the armoured waist and stays on the vessel as she shears.
    auto hit=deployed(Cast::Lucky,impactClock)*Daylight::cut;
    auto nozzle=vent(flagship(impactClock));
    V to=l*Daylight::cut;
    float x=std::clamp(-b/.13f,0.f,1.f);
    float lead=std::max(0.f,-b-.13f)+.13f*x*x*(2-x);
    V rake=d.b*v(-211,0,-1418)*(.421f*tanhf(lead/.421f));
    V dir=norm3(mix(hit-nozzle+rake,to-from,s(b,-.013,.233)));
    float start=s(ignition,-.021,.021),out=s(r,sec(3078),sec(3067));
    float heat=s(ignition,-.51,.0)*out;
    V tint=v(.519,.566,1.72);
    a.light(from+dir*51,tint*12.4*heat,561);
    a.glow(from,321,tint*sq(heat)*3.73,3.13);
    a.fx(5,from,{},2781,tint*sq(heat)*.57,0,0,0,.016);
    if(ignition<-.023)return;
    float pulse=start*out*(1+.047*sinf(r*72));
    V end=from+dir*(start*4281);
    a.line(from,end,31,tint*pulse*9.91);
    a.line(from,end,17.3,W*25*pulse);
    a.line(from,end,99,tint*pulse*.571);
    float on=s(b,-.283,.1);
    a.light(to-dir*177,tint*7.62*pulse*on,487);
    a.glow(to,226,tint*pulse*on*2.11);
    a.trajectory(from,from+dir*length(to-from),end,1);
    if(b>-.116f){
        float age=b+.105;
        V spark=l*v(-69,146,7);
        a.flare(spark,74,age,.073,ICE,1.14);
        a.eject(spark,l.b.y,1.04,1.72,238,age,48,2206,SUN);
    }
    a.shake+=.0061*::pulse(r,projector,.043,.23)+.0093*::pulse(r,victim,.093,.337);
}
inline void follow(Battle& a,float r,Pose h,Pose d,Pose l){
    // Leave the aperture behind the viewer. Cross from the substructure
    // into the open sky on the charge's right beam, no change of orbit.
    Pose bay=Ventral::launchBay();
    V flight=bay.b*Ventral::outward();
    V across=norm3(cross(flight,bay.b.y));
    V high=cross(across,flight);
    V aim=vent(d)+(l*Daylight::cut-vent(d))*(.43+.178*s(r,97.1,100.32));
    V view=norm3(aim-h.p);
    // Keep the exit in the charge's frame until its course is clear.
    float blend=s(r,sec(2657),sec(2676));
    auto anchor=onArm(r);
    const LensMark track[]={
       {87.42,{10.32,2.35,-3.03},{-.244,.359,.29},61,-.038},
       {88.18,{13.33,3.05,-9.86},{.379,.391,-1.26},60,-.027},
       {89.11,{17.446,4.08,-19.03},{.739,.586,-2.13},61,-.02},
       {90.51,{14.3,4.64,-23.74},{1.22,.818,-1.94},59,-.029},
       {92.42,{6.97,3.49,-16.82},{1.14,.36,-.77},56,-.071},
       {94.38,{2.64,1.83,-10.41},{.69,-.38,-.23},54,-.097},
       {96.21,{1.9,.66,-9.74},{.217,-.256,.0},53,-.101},
       {98.47,{1.34,.14,-13.41},{-.044,-.014,.01},46,-.083},
       {100.28,{1.26,.81,-23.44},{-.282,.21,.019},39,-.074}};
    auto m=moveLens(track,r);
    Basis local={across,high,flight};
    V eye=mix(bay*anchor.eye,h.p+local*m.eye,blend);
    V forward=norm3(h.p+local*m.point-eye);
    float pull=s(r,93.81,98.73);
    V line=norm3(mix(forward,view,pull*.91f));
    V gaze=norm3(mix(norm3(bay*anchor.point-bay*anchor.eye),line,blend));
    a.frame(eye,eye+gaze*length(h.p-eye),anchor.fov+blend*(m.fov-anchor.fov),anchor.roll+blend*(m.roll-anchor.roll),norm3(mix(bay.b.y,high,blend)));
    float deep=s(r,96.03,99.79);
    a.focus=1.f/((1-deep)/length(h.p-eye)+deep/length(aim-eye));
    a.iris=(.011+.060*s(r,sec(2635),sec(2683)))*(1-.87*pull)+.042*deep;
    a.span=61; a.sc=h.p;
    float sky=s(r,87.57,89.17);
    a.exposure=.708+.074*sky; a.weave=.001+.00131*sky;
    a.bloom=1.11-.116*sky;
}
inline void stern(Battle& a,float r,Pose d,Pose l){
    Pose rear=Daylight::remnant(l,split(r)-Daylight::lost,-1);
    const LensMark dying[]={
        {104.23,{-2121,802,733},{-109,56,182},55,-.162},
        {106.31,{-1792,556,591},{-171,81,133},54,-.168},
        {108.57,{-1447,367,488},{-262,34,91},52,-.183},
        {110.12,{-1256,180,391},{-345,29,64},49,-.209},
        {111.64,{-1081,95,293},{-429,5,44},47,-.166},
        {112.91,{-964,39,231},{-474,-42,34},47.5,-.089},
        {113.81,{-897,8,191},{-495,-54,27},47.3,.026},
        {114.99,{-809,-26,138},{-523,-52,24},46.5,.121}};
    auto m=moveLens(dying,r);
    a.frame(rear*m.eye,rear*m.point,m.fov,m.roll,rear.b.y);
    a.weave=0;
    a.exposure=.663;a.span=1421;a.sc=rear.p;
    a.focus=length(a.aim-a.eye);a.iris=.417;
    a.light(rear*v(-749,211,561),v(.332,.451,.783)*(.73*s(r,104.56,107.91)),579);
}
inline void ventral(Battle& a,float r,Pose h,Pose d,Pose l){
    // The projector, centre of the cruiser and stern belong to one
    // observation. As the bow clears the frame the stern leads the pan.
    const LensMark path[]={
        {96.08,{-3274,-3564,-1165},{57,-784,0},53,-.101},
        {97.48,{-3091,-3394,-1113},{-144,-787,-53},49,-.093},
        {98.82,{-2727,-3231,-1166},{-325,-825,-83},42,-.071},
        {100.13,{-2148,-3074,-1289},{-509,-857,-71},36,-.061},
        {101.64,{-1497,-2891,-1431},{-695,-934,-83},38,-.049},
        {103.23,{-962,-2672,-1509},{-861,-1097,-79},42,-.063},
        {104.71,{-711,-2463,-1574},{-1117,-1243,-93},49,-.103},
        {106.26,{-722,-2399,-1637},{-1505,-1434,-65},54,-.126},
        {108.61,{-1246,-2328,-1521},{-1879,-1534,-93},54,-.164}};
    auto m=moveLens(path,r);
    V eye=d*m.eye,at=d*m.point;
    V top=Y;float roll=m.roll,fov=m.fov;
    float exposure=.78-.203*s(r,100.73,100.91)*s(r,103.47,102.29);
    float focus=length(at-eye);
    float iris=.57;
    if(r<99.92){
        follow(a,r,h,d,l);
        float ease=s(r,96.37,99.92);
        eye=mix(a.eye,eye,ease);
        V direction=norm3(mix(norm3(a.aim-a.eye),norm3(at-eye),ease));
        float range=length(at-eye);
        focus=1/((1-ease)/a.focus+ease/range);
        iris=a.iris+(.57f-a.iris)*s(ease,.46,1);
        at=eye+direction*range;
        top=norm3(mix(a.top,Y,ease));
        roll=a.roll+(roll-a.roll)*ease;
        fov=a.fov+(fov-a.fov)*ease;
    }
    if(r>104.56){
        stern(a,r,d,l);
        float ease=s(r,104.56,108.43);
        eye=mix(eye,a.eye,ease);at=mix(at,a.aim,ease);
        top=norm3(mix(top,a.top,ease));
        roll+=(a.roll-roll)*ease;
        fov+=(a.fov-fov)*ease;
        exposure+=(a.exposure-exposure)*ease;
        iris+=(a.iris-iris)*ease;
        focus=length(eye-at);
    }
    a.frame(eye,at,fov,roll,top);
    a.exposure=exposure;
    float tr=s(r,96.37,99.29);
    a.weave=.00231;
    a.span=61+tr*2880;a.sc=mix(h.p,at,tr);
    a.focus=focus;a.iris=iris;
    float away=s(r,108.43,105.61);
    a.light(d*v(-426,-925,-1109),v(.729,.87,1.71)*away,2474);
    a.light(l.p+v(12,169,-624),ICE*.94*away,1025);
    a.weave=.00231*away;
}
inline void fighters(Battle& a,float r,Pose d){
    // Fly in the bomber formation. Keep the entire approach on the
    // same side of the ship as the opening, past each pair of trails.
    const LensMark sortie[]={
        {114.68,{-2411,-1931,771},{-2018,-1741,746},56,-.183},
        {115.41,{-2114,-1782,706},{-1659,-1549,651},54,-.138},
        {116.12,{-1773,-1614,671},{-1221,-1304,514},53,-.071},
        {116.84,{-1459,-1469,639},{-847,-963,401},53,-.007},
        {117.44,{-1217,-1327,624},{-601,-658,257},54,.044},
        {118.17,{-973,-1116,568},{-491,-446,191},51,.063},
        {118.96,{-795,-923,479},{-478,-415,181},49,.036},
        {119.72,{-692,-771,377},{-481,-423,162},47,-.028},
        {120.48,{-627,-652,281},{-516,-459,161},51,-.088}};
    auto m=moveLens(sortie,r);
    // Match the unlit engine to the two hot exhausts of the trailing
    // Longsword. Fall behind the formation as their pylons empty.
    float follow=s(r,115.02,117.14);
    if(follow<1){
        auto wing=Daylight::cockpit(holes(r),1);
        auto front=Daylight::cockpit(holes(r),0);
        Basis along=face(wing.b.x);
        float age=std::max(0.f,r-pilots),dist=79.f+age*(33+31*age);
        V eye=wing.p+along*v(-dist,10+8*age,11*age-7);
        V aim=wing.p+(front.p-wing.p)*(.078+.31*s(age,0,1.27));
        V dir=norm3(mix(norm3(aim-eye),norm3(m.point-m.eye),follow));
        float range=length(aim-eye)+(length(m.point-m.eye)-length(aim-eye))*follow;
        m.eye=mix(eye,m.eye,follow);
        m.point=m.eye+dir*range;
        m.fov=58+(m.fov-58)*follow;
        m.roll=-.161+(m.roll+.161)*s(age,0,2.45);
        a.light(d*(wing.p+along*v(-16,33,21)),ICE*(2.41*s(r,117.14,116.57)),55);
        a.light(d*(front.p+along*v(-14,29,-11)),ICE*(2.04*s(r,117.14,116.57)),62);
    }
    a.frame(d*m.eye,d*m.point,m.fov,m.roll,d.b.y);
    float hot=s(r,117.76,118.91);
    a.focus=length(m.point-m.eye);
    a.sc=d*m.point;a.span=1148;
    a.iris=.093+.17*follow;a.bloom=.93-.224*hot;a.exposure=.718-.433*hot;
    a.light(d*v(-214,-991,614),v(.79,.89,1.411),1311);
    a.light(d*v(-1036,-739,-128),v(.626,.711,1.117),952);
    a.shake=.006*pulse(r,rack+.021,.087,.19)+.012*pulse(r,first,.061,.25)+.017*pulse(r,first+.491,.181,.34);
}
#include "screenpass.inc"
#include "sortie.inc"
// Both sides of the cut into the breach share the exterior blocking.
// When filming on the charge, the hull, its local fire and the passenger
// are already drawn in millimetre precision by the gallery unit.
inline void perimeter(Battle& a,float r,Pose d,Pose l,bool drawNear){
    const float u=orbit(r);
    runningFight(a,r);
    beam(a,r,d,l);
    Daylight::foundering(a,split(r),l,drivePower(r));
    if(drawNear)Daylight::breachedShip(a,holes(r),d);
    gunnery(a,r);
    if(drawNear)Daylight::galleryBlast(a,holes(r),d);
    if(drawNear)Ventral::release(a,pilot(r));
    a.platform(cairo,142,1,.01f,{},0,true);
    Ventral::bay(a,leaves(r));
    net(a,false,true);
    Flank::net(a,u);
    Theatre::lineOfBattle(a,u-17.28f,false,drawNear?-1:Cast::Day);
}
inline void crossDeck(Battle& a,float r){
    const float u=orbit(r);
    Pose h=Ventral::chargeWorld(pilot(r));
    Pose d=flagship(u),l=deployed(Cast::Lucky,u);
    a.time=u;
    // Let the outside camera inherit the release lens. Hold the
    // atmospheric blue through the turn and open up to the terrain
    // over the long pass back to the cruiser.
    if(r>=sec(2683)&&r<sec(2964))a.orbitSun=q(rollDeck.inv(keySun),s(r,sec(2964),sec(2701)));
    if(r<sec(2805)){
        suppression(a,u,r);
        if(r>=87.57){
            float nearFocus=a.focus,stop=a.iris;
            follow(a,r,h,d,l);
            float hand=s(r,87.57f,88.19f);
            a.focus=1.f/((1-hand)/nearFocus+hand/a.focus);
            a.iris=stop+hand*(a.iris-stop);
        }
        runningFight(a,r);
        return;
    }
    localOrbit(a);
    a.weave=.00274;
    if(r<96.37)follow(a,r,h,d,l);
    else if(r<108.43)ventral(a,r,h,d,l);
    else if(r<pilots)stern(a,r,d,l);
    else fighters(a,r,d);
    perimeter(a,r,d,l,true);
}
}
