#pragma once
#include "flank.hpp"
namespace Closure {
constexpr float join=157.56f;  // guide time
inline float approach(float t){return retreatClock(t)+17.28f;}
// Withdraw from the dead frigate, then stop on Canberra's starboard
// quarter. Once here the operator can watch both ships through a single
// lens. Pan and focal length carry the descent. Never chase the carrier.
constexpr V balcony={-12240,1512,5516};
inline void dolly(Battle& a,float t){
    if(t<=149.085f||t>=164.78f)return;
    float now=approach(t);
    Pose principal=deployed(Cast::Canberra,now),regret=flagship(now,1);
    const LensMark glass[]={
        // X gives the fraction of pan handed to Canberra. Y is focus.
        // Z is the horizontal shift of the chosen subject from centre.
        {149.08,{0,0,.099},{},73.1,.031},
        {149.87,{0,0,.052},{},71.1,.016},
        {151.28,{0,0,.019},{},55.6,.013},
        {152.67,{0,0,.013},{},40.7,.009},
        {153.46,{0,0,.018},{},41.9,.007},
        {154.69,{0,0,.04},{},45.9,.023},
        {155.73,{0,0,.072},{},38.24,.043},
        {156.48,{0,0,.074},{},23.6,.047},
        {157.03,{0,0,.046},{},19.41,.037},
        {157.53,{.057,0,.02},{},23.51,.022},
        {158.12,{.37,.181,.003},{},36.31,.011},
        {158.68,{.632,.76,-.012},{},42.71,.006},
        {159.43,{.866,1,-.026},{},39.98,.003},
        {160.25,{.991,1,-.071},{},33.57,-.008},
        {161.38,{1,1,-.091},{},30.21,-.019},
        {162.07,{1,1,-.041},{},31.16,-.022},
        {163.57,{1,1,.021},{},35.87,-.012},
        {165.31,{1,1,.03},{},53.14,.041},
        {166.7,{1,1,.031},{},70,.062}};
    auto m=moveLens(glass,t);
    float enter=s(t,149.085,150.37);
    float settle=s(t,149.27,153.71);
    float finish=s(t,161.82,164.78);
    V stop=v(-1710,1054,10271);
    V eye=stop+(balcony-stop)*settle;
    V front=principal*v(63,37,0),back=regret*v(-117,32,0);
    V over=norm3(back-eye),near=norm3(front-eye);
    float pan=m.eye.x,rack=m.eye.y;
    V aim=norm3((1-pan)*over+pan*near),right=norm3(cross(aim,Y));
    V look=norm3(aim-2*m.eye.z*tanf(.5f*rad(m.fov))*right);
    float focus=1.f/((1-rack)/length(back-eye)+rack/length(front-eye));
    float strength=enter*(1-finish);
    V up=a.top*(1-strength)+Y*strength;
    V heading=norm3(norm3(a.aim-a.eye)*(1-strength)+look*strength);
    eye=eye*strength+a.eye*(1-strength);
    auto scale=[&](float base,float value){return (1-strength)*base+strength*value;};
    float depth=scale(length(a.aim-a.eye),focus);
    V target=finish>0?a.aim*finish+(balcony+look*focus)*(1-finish):eye+heading*depth;
    if(finish>0)focus=length(principal.p-eye);
    a.frame(eye,target,scale(a.fov,m.fov),scale(a.roll,m.roll),norm3(up));
    a.focus=scale(a.focus,focus);
    a.iris=scale(a.iris,1.9+4.06*bell(t,158.38,.832));
    a.span=scale(a.span,4974-3831*rack);
    a.sc=a.sc*(1-strength)+(back*(1-rack)+front*rack)*strength;
    a.exposure=scale(a.exposure,.836-.096*rack-.283*pulse(now-harperVolley,.091,.151,.35));
    a.bloom=scale(a.bloom,1.147+.099*rack);
    a.weave=scale(a.weave,.00177-.000578*rack);
    if(now>186)a.shake*=1-.681*strength;
}
inline void echelon(Battle& a,float t){
    // Keep the rest of the engagement present as it comes into view.
    bool seen[Cast::Fifth]={};
    for(auto &q:a.placements)if(q.registry>=0&&q.registry<Cast::Fifth)seen[q.registry]=true;
    for(int i=0;i<Cast::Fifth;i++)if(!seen[i]&&Cast::present(i,t)){
        Pose p=deployed(i,approach(t));ship(a,i,p,i==Cast::Canberra?0:Cast::detail(length(a.eye-p.p)),i==1?1.49:.94);
    }
}
inline bool arc(float t){return t>=join&&t<157.92;}
inline void change(Battle& a,float t){
    float u=approach(t);
    a.time=u;
    if(arc(t)){
        gate(a,u);
        Flank::fold(a,u-17.28f);
        dolly(a,t);echelon(a,t);
    }else{
        fifthFleet(a,u);
        dolly(a,t);
    }
}
}


