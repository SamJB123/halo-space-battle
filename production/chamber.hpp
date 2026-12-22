#pragma once
#include "freefall.hpp"
namespace Crucible {
constexpr V focus={399,0,0};
inline Pose house(){return {focus,rx(2.866)};}
constexpr float rimAt=214.64f, zero=rimAt+(Closing::core-Closing::hull);
constexpr float push=Closing::kick-Closing::core,click=Closing::click-Closing::core,burst=Closing::primer-Closing::core;
inline float entrySpeed(float b){
    // Integrate from the measured closing velocity at the rim. The
    // backblast takes most of it out of the charge in the first 4 s.
    float u=b+Closing::core-Closing::hull;
    constexpr float drift=3.13f, drag=1.83f;
    static const float v=length(Ventral::launchBay().b*Ventral::outward()*
           (Ventral::journey(Ventral::entry)-Ventral::journey(Ventral::entry-1))-::v(-72,22,8));
    float x=(v-drift)*drag*(-expm1f(-u/drag))+drift*u;
    // Reaction from John extending against the plate, carried all the
    // way to the pinch. Half a pulse is accumulated during extension.
    float k=std::max(0.f,b-push+.03f),r=sat(k/.06f);
    return x+4.39f*(.06f*r*r*r*(1.f-.5f*r)+std::max(0.f,k-.06f));
}
inline void chamber(Battle& a,float b){
    Pose base=house();
    float out=s(b,-.781,.74);
    float glimpse=s(b,-1.18,.03);
    float fire=s(b,burst-.43f,burst);
    float power=(.916+.043*sinf(5.3*b)+.041*sinf(8.74*b))*(1+1.7*fire);
    a.obj(POWER_HALL,base,{0,0,0,-517},{},{},false);
    for(int side:{-1,1}){
        Pose bore=base*Pose{O,ry((side<0?.21f:0.f))*rx(side<0?PI:0)};
        a.obj(PINCH,{bore.p,bore.b.scale(W*.82)},{},{},{},false);
        V q=bore*v(0,11.4,0);
        a.glow(q,23,ARC*.718*power,1.9);
        a.glow(q,15,ICE*.98*power,2.5);
        // Flicker along the inboard channels, asymmetrically. Each
        // streamer has a foot on an actual emitter and a bright tip.
        for(int k=0;k<15;k++){
            V v0=ry(tau*(k+.183f)/15)*v(12.391f,4.99,0);
            V v1=ry(tau*(k+.183f)/15)*v(12.168f,6.21,0);
            V src=bore*v0;
            float run=b*1.77+k*.91f+side*.38;
            float charge=.63+.28*sinf(run+.27*sin(run*7.1))+.09*sinf(run*11.f);
            a.glow(src,3.17,v(.47,.55,1.36)*power*charge,1.23);
            a.line(bore*v1,src,.136,v(.53,.79,1.12)*power*charge,0);
            V old=src;
            for(int i=1;i<=13;i++){
                float u=i/13.f;
                V dir=norm3(v0);
                V p=(1-u)*v0+Y*(2.017f*u);
                p+=(Y*(.853+.59f*sinf(6*u+run))+cross(dir,Y)*(1.16f*sin(5*u-run)+.5f*cos(13*u+run*.77f)))*sin(u*PI);
                V n=bore*p;
                a.line(old,n,(.045+.17*charge)*power,v(.357,.491,1.497)*(1.+u*2)*charge*power,0);
                old=n;
            }
        }
        a.light(bore*v(0,6,0),v(.71,.69,1.21)*.44*power,29);
        for(int i=0;i<15;i++){
            V dir=ry((i+.183f)*tau/15)*X;
            V end=bore*(dir*11.87+Y*6.3);
            a.line(end,base.p,.43,v(.33,.59,1.361)*power,.947);
            a.glow(end,4.4,v(.18,.31,.69)*power,2.21);
        }
    }
    float hot=power*glimpse;
    V color=v(.578,.619,1.17)*hot;
    a.fx(9,focus,{},13.6,W*hot,b,14,1);
    a.glow(focus,98,color*.096);
    a.glow(focus,52,color*.517,1.5);
    a.glow(focus,27,color*3.87,2.74);
    a.fx(5,focus,{},127,color*.329,0,0,0,.063);
    a.fx(5,focus,{},237,color*.158,0,0,0,.0063);
    Rng r(556742);
    for(int i=0;i<24;i++){
        V p=r.box(v(7.44,7.11,8.3));
        p+=r.dir()*cosf(3.1*b+i)*1.73;
        a.fx(4,focus+p*1.81,{},r.f(5,16),v(.293,.433,.711)*hot,.56+.28*sinf(.41*b+i*2.1),i+163,.13);
    }
    // Very sparse mist. Condensate is only visible when backlit.
    V f=norm3(a.aim-a.eye);
    for(int i=0;i<1964;i++){
        V p=focus+r.box(v(111,86,97));
        p+=r.dir()*(b*r.f(.091,.613));
        float distance=length(p-a.eye);
        float facing=dot(norm3(p-a.eye),f);
        float radius=r.f(.019,.088);
        float w=r.f(.047,.56)*glimpse*s(facing,.31,.65);
        if(distance<1.623||w<.001)continue;
        V travel=norm3(p-focus)*(.15+.29*(1+cosf(i*.441)));
        float fade=w*(.71+.29*sinf(i+b*.72));
        a.line(p,p+travel*radius*1.3,radius,v(.391,.54,.87)*fade,.83);
    }
    if(b>.51){
        V x=focus-139*X;
        a.glow(x,73,EMBERS*.015*s(b,12.,2.4));
    }
}
}


