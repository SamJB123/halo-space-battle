#pragma once
#include "crucible.hpp"
namespace Crucible {
inline Pose anchor(float b){
    return through(zero+b);
}
inline State arm(float b){
    // Float forward on the near handhold. Bring the right wrist over the
    // axis of the recessed switch before making contact with its surround.
    auto z=passenger(zero+b);
    float reach=s(b,3.76,6.27)*s(b,9.93,7.74);
    float look=s(b,2.36,5.82);
    float swing=s(b,5.08,6.29);
    float touch=s(b,6.202,6.418);
    float right=swing*s(b,9.335,7.87);
    z.pelvis.p+=v(.144,.026,-.019)*reach;
    z.chest.p+=v(.144,.026,-.019)*reach;
    z.chest.b=z.chest.b*rx(.024*reach)*ry(.049*reach);
    z.look=MarkVI::interpolate(z.look,rz(-.486-.064*touch)*ry(.083),look);
    for(int i=0;i<2;i++){
        z.ankle[i].p+=v(.132,.08,.015)*reach;
        z.elbow[i]=mix(z.elbow[i],v(-.214,.151,-.97),reach*(1-i));
        z.wrist[i]=Ventral::graspSpine(z,i);
    }
    State key=z;
    Pose dial={v(.819,1.101-.0862*touch,.137),ry(.589)*rz(-.469)*Basis{-Z,-X,Y}};
    key.wrist[1]=dial;
    key.elbow[1]=v(.44,.837,.41);
    Ventral::swingArm(z,1,z,key,right,.04f);
    z.wrist[1].p+=v(.054,.26,.038)*sinf(PI*right);
    float peel=s(right,.0,.141)*s(right,.447,.141);
    z.wrist[1].p+=v(-.109,.016,.135)*peel+v(.033,.178,-.018)*s(right,.071,.234)*s(right,.534,.234);
    Ventral::settleHand(z,1,.597f+.47f*s(right,.64,.975));
    z.open[1]=s(b,4.93,5.47)*s(b,9.47,9.08);
    return z;
}
#include "spring.inc"
inline void switchLens(Battle& a,float b,Pose h,State z){
    const LensMark move[]={
        {5.8,{1.55,1.71,-1.96},{.884,1.057,.032},52,.179},
        {6.43,{1.492,1.62,-1.752},{.881,.984,.017},51,.192},
        {7.18,{1.423,1.57,-1.633},{.937,.94,-.029},51,.223},
        {8.03,{1.381,1.62,-1.898},{.81,.986,-.027},52,.233},
        {8.85,{1.08,1.883,-3.694},{.512,.987,.031},54,.171},
        {10.06,{.58,2.544,-6.611},{.061,1.053,.013},58,.084},
        {11.47,{-.58,2.75,-7.911},{-.101,1.17,-.057},59,.041},
        {12.182,{-1.18,3.08,-8.812},{-.563,1.086,-.061},60,.023},
        {12.689,{-1.971,3.45,-10.51},{-1.68,1.017,-.056},61,.019},
        {12.94,{-2.78,3.74,-11.872},{-2.91,1.013,-.048},62,.009},
        {13.51,{-5.94,4.67,-15.75},{-6.19,1.07,-.044},64,-.013},
        {14.266,{-13.67,6.24,-21.899},{-9.772,1.133,-.057},64,-.049},
        {15.116,{-25.44,7.26,-29.77},{-11.545,1.11,-.085},62,-.139},
        {16.489,{-44.71,7.413,-29.61},{-7.35,.694,-.872},57,-.292},
        {17.539,{-52.02,7.616,-21.36},{-4.61,.341,-1.034},51,-.418},
        {18.13,{-57.11,7.814,-18.13},{-2.21,.031,-.84},49,-.452}};
    auto m=moveLens(move,b);
    a.frame(h*m.eye,h*m.point,m.fov,m.roll,h.b.y);
    V mark=mix(v(.903,.928,.063),m.point,s(b,7.71,9.63));
    a.focus=length(a.eye-h*mark);
    a.iris=.019;a.bloom=1.091;a.exposure=.608;
    a.exposure-=.103f*s(b,8.11,11.22)+.238f*s(b,13.34,15.88);
    a.iris+=.019*s(b,9.23,12.47);
    a.weave=.00143;
    a.shake=.0051*pulse(b,click,.038,.111)+.0032*pulse(b,push,.027,.134);
    a.light(h*v(1.39,1.13,-.95),v(.71,.782,1.184)*3.06,1.873);
    a.light(h*v(.53,2.143,.511),v(.63,.843,1.28)*2.47,1.764);
}
inline void station(Battle& a,float b,Pose h,State z){
    a.sc=h.p;a.span=7;a.skyLight=0;a.power=.043;a.stars=0;
    a.earth=-Y;a.north=X;a.radius=0;a.blue=.61;
    a.sun=norm3(v(-.121,.626,-.81));a.furnace.z=1;
    bounce(a,b,h,z,1);
    if(b>10){
        float f=s(b,10.01,12.4);
        auto hip=h*z.pelvis.p;
        a.light(hip+h.b*v(1.78,3.64,-2.41),v(.461,.673,1.256)*f*3.85,5.51);
        a.light(hip+h.b*v(-2.74,1.73,1.46),v(1.27,.471,.173)*f*2.169,3.737);
    }
    float on=s(b,click+.018,click+.113);
    float wind=on*(b-click)*.491;
    float energy=.003+on*(.83+.13*cosf(wind*18.71)+pulse(b,6.548,.063,.193)*.413);
    a.light(h*v(.774,.798,-.139),v(1.27,.43,.019)*energy*2.73,.48);
    a.light(h*v(.891,.864,.071),v(1.33,.014,.016)*energy*2.98,.236);
    warhead(a,h,wind,energy,1);
    MarkVI::draw(a,h,z);
    a.obj(GALLERY,{},Q{0,0,0,-8},{},{},false);
    chamber(a,b);
}
inline void rite(Battle& a,float b){
    Pose h=anchor(b);
    State z=voyager(b);
    transform(z,inverseFrame(h));
    a.time=zero+b;
    if(b<Closing::trigger-Closing::core)driftLens(a,b,h,z);
    else switchLens(a,b,h,z);
    station(a,b,h,z);
}
}


