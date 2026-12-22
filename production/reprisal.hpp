#pragma once
#include "weapons.hpp"
#include "projectors.hpp"
inline void localOrbit(Battle&);
// All three reverses take place in the same inertial frame. The first pulse
// starts on the Ket and terminates at a moving hull, even as the camera
// changes its working coordinates.
namespace Counterfire {
constexpr float strike=Cast::lost(C(7));
const V impact={-82,11,2};
inline Pose attacker(float t){
    auto h=Theatre::shipAt(K(12),t);
    h.p-=Theatre::salvoCentre();
    return h;
}
inline Pose defender(float t){
    return {v(66,-1,4)*(t-strike),ry(.13)*rx(-.11)};
}
inline V wound(int j){return impact+v(71,13,42)*j;}
inline V port(int j){return Plasma::throat(j,-1).p;}
inline float ignition(int j){return 129.04f+.201f*j;}
inline float contact(int j){return strike+.119f*j;}
inline V exit(int j){return attacker(ignition(j))*port(j);}
inline V entry(int j){return defender(contact(j))*wound(j);}
// Fire-control solves each intercept in the moving hull's frame. The three
// packets separate slightly in transit. At each end the derivative is used
// for the local muzzle flash, wake direction and the through-shot.
inline V bend(int j){
    V d=norm3(entry(j)-exit(j)),beam=norm3(cross(d,Y)),high=cross(beam,d);
    return high*(671.f-513.f*j)+beam*(1231.f-719.f*j);
}
// A small continuous steering correction from launch until contact.
// The wake follows the same path as the tip.
inline float rudder(float u){
    return 4.f*u*(1.f-u);
}
inline float rudderRate(float u){
    return 4.f-8.f*u;
}
// Leave along the actual port axis. A short range correction makes
// room for the lip and the nose before the long steering sweep takes
// over. Both position and incoming tangent are preserved at the target.
inline V guidance(int j){
    V straight=entry(j)-exit(j);
    Pose tube=attacker(ignition(j))*Plasma::throat(j,-1);
    return tube.b.x*length(straight)-(straight+4.f*bend(j));
}
inline float capture(float u){
    float v=1.f-u;
    return u*sq(sq(sq(sq(v))));
}
inline float captureRate(float u){
    float v=1.f-u;
    return (1.f-17.f*u)*v*sq(v)*sq(sq(v))*sq(sq(sq(v)));
}
inline V packet(float t,int j=0){
    float u=lin(t,ignition(j),contact(j));
    return exit(j)+(entry(j)-exit(j))*u+bend(j)*rudder(u)+guidance(j)*capture(u);
}
inline V bearing(float t,int j=0){
    float u=lin(t,ignition(j),contact(j));
    return norm3(entry(j)-exit(j)+bend(j)*rudderRate(u)+guidance(j)*captureRate(u));
}
void accelerator(Battle& a,int j,float t,Pose frame={}){
    V p=frame*(attacker(t)*port(j)),d=frame.b*bearing(t,j);
    V first=frame*exit(j),last=frame*entry(j);
    float fire=t-ignition(j),b=t-contact(j);
    float wind=s(fire,-2.17,-.19)*s(fire,.18,.06);
    float peak=pulse(fire,.04,.054,.16);
    a.port(frame*attacker(t),port(j),79*s(fire,-.31,-.067)*s(fire,.491,.135));
    if(wind>0||peak>.01){
        V axis=frame.b*attacker(t).b*Plasma::throat(j,-1).b.x;
        V nozzle=p+axis*(7+wind*9);
        a.glow(nozzle,19+21*wind,ARC*(wind*.41+peak*1.4),3.1);
        a.fx(5,nozzle,{},385,ICE*(.08*wind+.31*peak),0,0,0,.009);
        a.light(nozzle+frame.b*v(1,-21,31),ARC*(.69*wind*wind+peak*2.43),111);
        a.flare(nozzle,86,fire,.19,ARC,1.74);
    }
    if(fire<0||b>1.17)return;
    float rate=length(last-first)/(contact(j)-ignition(j));
    V head=frame*packet(t,j);
    a.trajectory(first,last,head,1,b<=0,K(12),C(7),7300010+j);
    float width=j==0?7.1f:5.84f;
    V prev=head;
    // The hot core dissipates fast. A thin blue afterglow shows where
    // the packet actually was, including its course corrections.
    constexpr int samples=35;
    float span=std::min(1.92f,fire);
    auto level=[](float age){return (.785f*expf(-7.2*age)+.215f*expf(-1.41*age))*s(age,1.92f,.91f);};
    float old=level(0);
    for(int k=1;k<=samples;k++){
        float past=span*sq(k/float(samples));
        V edge=frame*packet(t-past,j);
        float heat=level(past),spread=1+.28*past;
        if(length_squared(prev-edge)>.05&&old>0){
            float tail=1-heat/old;
            a.line(prev,edge,width*4.2f*spread,ARC*(1.57*old),tail);
            a.line(prev,edge,width*1.55f*spread,ICE*(5.86*old),tail);
            a.line(prev,edge,width*.56f,W*(12.5*old),tail);
        }
        prev=edge;old=heat;
    }
    if(fire>0&&b<=0){
        float heat=1+.117*sinf(31.f*t-1.36*j);
        a.wake(head,-d*std::min(387.f,fire*rate),width*7,ARC*.94*heat,t);
        a.glow(head,width*13,ARC*.43*heat,3.4);
        a.fx(2,head,{},width*3.3,ARC*heat*1.42,.28+.043*sinf(17*t),j+13,.92,1);
        a.spark(head,width*3.11,ICE*3.31*heat);
        a.fx(5,head,{},width*18,ARC*.29*heat,0,0,0,.037);
    }
    if(b>0){
        a.flare(last-d*61,121,b,.214,ARC,1.47);
        a.shot(last,last+d*7921,contact(j)+.027f,rate*.88,width*.87,864,ARC,1.84);
        a.eject(last-d*131,-d,1.04,3.7,513,b,69,112+j,ICE);
    }else if(b>-.68)a.light(head,ARC*3,327);
}
// The counterpass is directed in the shared orbital frame in fifth.hpp.
}

