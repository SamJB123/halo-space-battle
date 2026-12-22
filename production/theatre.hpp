#pragma once
#include "closure.hpp"
// The orbital scene uses one flight plan per registry entry. Malta is the
// origin. Each camera is allowed a different local basis, never a different
// history for a hull. Time here is the battle clock, not the output frame.
namespace Theatre {
using namespace Cast;
inline Pose gunToOrbit(){
    return {cairo.p,{rollDeck.inv(X),rollDeck.inv(Y),rollDeck.inv(Z)}};
}
inline Pose intoGun(Pose p){return {rollDeck*(p.p-cairo.p),rollDeck*p.b};}
inline V salvoCentre(){return Riposte::flank+Riposte::screen;}
inline float boardingClock(float s){
    int i=cutIndex(s+lead);
    return s>=60.08f?s+70.56f:s>=54.32f?sourceTime(reel[i],s+lead):124.88f+(s-54.32f)*(2.88f/2.84f);
}
inline Pose approachFleet(int id){
    switch(id){
        case Day:return sister(124.88);
        case Penance:return nest(124.88);
        case K(2):return {nest(124.88).p+v(-2647,471,-3860),ry(PI+.08)};
        case K(3):return {nest(124.88).p+v(-3547,-921,-5157),ry(PI+.15)};
    }
    // Wide guard around the launch lanes. Each row is the actual holding
    // station of a Ket, in metres from Malta. Leave the bay faces clear.
    constexpr V guard[]={
      {59900,-711,2795},{57440,3520,5135},O,O,
      {60380,-3632,1031},{65400,5710,8370},{60100,-2475,5240},
      {60310,301,7311},{59960,-1880,11014},{57910,-4296,937},
      {65780,-4622,-4184},{67250,5831,12621},{66360,4988,8131}};
    return {guard[id-FirstKet],ry(PI+.068*sinf(id))*rx(.114*sin(1.3*id))};
}
// Quintic position polynomials interpolate end point values and velocities
// with zero acceleration at both burns. Opposed ships may turn in the coast
// interval and brake before acquiring the incoming line.
struct Transfer {
    float begin,end;
    Pose a,b;
    V entering,leaving,bow;
    bool turn;
    template<class A,class B>
    Transfer(float lo,float hi,A from,B to,V bend=O,bool steer=false):
       begin(lo),end(hi),a(from(lo)),b(to(hi)),bow(bend),turn(steer){
        entering=(from(lo+.125f).p-from(lo-.125f).p)*4;
        leaving=(to(hi+.125f).p-to(hi-.125f).p)*4;
    }
    Pose operator()(float t)const{
        float u=lin(t,begin,end),w=1-u,h=end-begin;
        float blend=u*u*u*(10+u*(-15+6*u));
        float approach=u*w*w*w*(1+3*u);
        float settle=-u*u*u*w*(4-3*u);
        V p=a.p+(b.p-a.p)*blend+h*(approach*entering+settle*leaving)+bow*(64*u*u*u*w*w*w);
        Basis attitude=MarkVI::interpolate(a.b,b.b,s(u,0,1));
        if(turn){
            Basis coast=face(b.p-a.p+bow*2,a.b.y);
            attitude=MarkVI::interpolate(MarkVI::interpolate(a.b,coast,s(u,.019,.359)),b.b,s(u,.59,.984));
        }
        return {p,attitude};
    }
};
#include "medii.inc"
inline int stationIndex(int id){
    for(int i=0;i<std::size(Corridor::escorts);i++)if(id==Corridor::escorts[i])return i;
    return -1;
}
inline int outerIndex(int id){
    for(int i=0;i<std::size(Corridor::contacts);i++)if(id==Corridor::contacts[i])return i;
    return -1;
}
inline Pose advance(int id,float t){
    if(id==K(0))return gunToOrbit()*Pose{::strike+prey(impactClock(t-penetration)).p,prey(0).b};
    return gunToOrbit()*oldContact(outerIndex(id),t);
}
inline Pose intercept(int id,float t){
    if(id==Day||id==Penance)return flagship(t+17.28f,id==Penance);
    if(id==K(7))return Pose{Riposte::flank,ID}*Riposte::target(t);
    if(id==K(11)||id==K(9)||id==K(12))return advance(id,t);
    return screenCruiser(t+17.28f,id==K(10)?6:id-FirstKet-1);
}
inline Pose spear(int id,float t){
    if(id==K(0)||id==K(9)||id==K(11)||id==K(12))return advance(id,t);
    float depart=id==K(7)?105.3f:110.55f+float(id%4)*.761f;
    float arrive=id==K(7)?130.36f:id==Penance?147.1f:id==K(4)?139.32f:146.4f+float(id%3)*1.13f;
    if(t<=depart)return advance(id,t);
    if(t>=arrive)return intercept(id,t);
    // Separate the fast penetrators from the slower echelon behind.
    V arc=id==K(10)?v(0,-1940,475):id==K(2)?v(0,1674,-3741):
          id==K(4)?v(0,574,774):id==Penance?v(0,-1650,351):id==K(1)?v(0,-2912,147):O;
    Transfer voyage(depart,arrive,[&](float q){return advance(id,q);},
      [&](float q){return intercept(id,q);},arc);
    return voyage(t);
}
inline Pose covenant(int id,float t){
    if(t<=87.36f)return approachFleet(id);
    float arrive=100.44f-.28f*(id%5);
    if(t>=arrive)return spear(id,t);
    V lane=id==K(0)?v(0,-1547,2845):id==K(5)?v(0,2184,-2937):id==K(3)?v(-2309,-2006,-1191):id==K(7)?v(-1603,1258,733):id==K(12)?v(-2230,-2159,115):O;
    Transfer voyage(87.36f,arrive,[&](float){return approachFleet(id);},
          [&](float q){return advance(id,q);},lane);
    return voyage(t);
}
inline bool isScout(int id){
    for(auto& k:Flank::scouts)if(k.id==id)return true;
    return false;
}
inline bool isGuard(int id){
    for(auto& k:Flank::guard)if(k.id==id)return true;
    return false;
}
inline bool inshore(int id){
    return id==C(4)||id==C(5)||id==C(7)||id==F(21)||id==F(16)||id==F(38)
        ||id==F(33)||id==F(13)||id==F(66);
}
inline Pose screenCourse(int id,float t){
    for(auto &k:Flank::scouts)if(k.id==id)return Flank::path(k,t-124);
    for(auto &k:Flank::guard)if(k.id==id)return Flank::path(k,t-152);
    const Pose f={Riposte::flank,ID};
    const V screen=Riposte::screen;
    const float c=t-Counterfire::strike;
    switch(id){
        case C(7):return Pose{salvoCentre(),ID}*Counterfire::defender(t);
        case F(38):return f*Pose{screen+v(-1477+89*c,-249,303),ry(.18)};
        case C(4):return f*Pose{screen+v(-2267+66*c,426,-3745),ry(.11)*rx(.093)};
        case F(21):return f*Pose{screen+v(-877+89*c,717,-2526),ry(.198)};
        case F(16):return f*Pose{screen+v(2487+89*c,-1629,-784),ry(-.102)};
        case F(33):case F(13):case F(66):return f*Riposte::frigate(id,t);
        case C(5):return f*Pose{v(-223,968,-1811)+v(108,0,7)*(t-138),ry(.09)};
        default:return firingLine(id,t+17.28f);
    }
}
inline Pose defence(int id,float t){
    Pose p=screenCourse(id,t);
    if(id==F(16))p.p.y+=807*s(t,140,158);
    if(id==F(13))p.p.y+=1290*s(t,148,178);
    if(id==F(52))p.p.y-=704*s(t,177,202);
    return p;
}
inline Pose later(int id,float t){
    // Retain the outward velocity of the divisions still fighting by
    // Malta. Their second volleys come from here, including every missile.
    if(!inshore(id)&&!isGuard(id)&&!isScout(id))return firingLine(id,t+17.28f);
    if(t<=155.41f||!present(id,t))return defence(id,t);
    Pose a=defence(id,t);
    if(t>=170.95f)return firingLine(id,t+17.28f);
    Pose b=firingLine(id,t+17.28f);
    a.b=MarkVI::interpolate(a.b,b.b,s(t,155.41f,170.95f));
    return a;
}
inline Pose line(int id,float t){return gunToOrbit()*lineTrack(stationIndex(id),t);}
inline Pose picketDuty(int id,float t){
    float b=boardingClock(t);
    switch(id){
        case F(9):return picket(b);
        case C(3):return {v(4939+66*(b-132),-856,-3297),ry(.13)*rx(-.11)};
        case F(21):return {v(6781+118*(b-132),-286,-2501),ry(-.15)*rx(-.08)};
        case F(20):return {v(3425+67*(b-132),594,-1641),ry(.104)};
        case C(4):return {v(5920+44*(b-132),-1089,4119),ry(.121)*rx(.12)};
    }
    return {};
}
inline bool atGuns(int id){return id==F(9)||id==C(3)||id==F(21)||id==F(20)||id==C(4);}
inline Pose muster(int id,float t){
    float u=(t-14.96f)/2.76f;
    return {v(-13680,182,3127)+Cast::station(id)+v(id>=8?310*u:155*u,-21*u,-51*u),
           ry(.144+.076*sinf(id))*rx(.093*cosf(id*.72))};
}
inline Pose ready(int id,float t){
    if(stationIndex(id)<0)return later(id,t);
    if(t<100.39f){
        if(!atGuns(id))return line(id,t);
        if(t<75.31f)return picketDuty(id,t);
        return Transfer(75.31f,100.39f,[&](float q){return picketDuty(id,q);},
             [&](float q){return line(id,q);})(t);
    }
    float start=inshore(id)?105.13f+.21f*(id%4):108.61f+.33f*(id%6);
    float end=inshore(id)?130.53f:159.57f+(id%5)*.86f;
    if(t<start)return line(id,t);
    if(t>end)return later(id,t);
    V lane=id==Lucky?v(38,3823,-370):id==F(20)?v(0,1922,2942):id==F(9)?v(0,319,-494):O;
    return Transfer(start,end,[&](float q){return line(id,q);},
        [&](float q){return later(id,q);},lane,true)(t);
}
inline Pose shipAt(int id,float t){
    if(id==Amber)return Keyes::rescue(t);
    if(id>=Day&&id<Amber)return covenant(id,t);
    float end=atGuns(id)?51.12f:stationIndex(id)>=0?91.96f:isScout(id)?101.37f:114.72f;
    if(t>=end)return ready(id,t);
    if(t<=18.14f)return muster(id,t);
    V dock=id==Lucky?v(427,-2116,1839):id==F(49)?v(0,-331,-614):id==F(38)?v(0,0,431):O;
    return Transfer(18.14f,end,[&](float q){return muster(id,q);},
         [&](float q){return ready(id,q);},dock)(t);
}
#include "salvo.inc"
// Camera distance controls mesh detail only. Never make appearance depend
// on the shot number, location of the view frustum, or selected hero ship.
inline void lineOfBattle(Battle& a,float t,bool gun=false,int foreground=-1){
    bool drawn[Total]={},platform=false,reserves=false;
    for(const auto& p:a.placements){
        if(p.registry>=0&&p.registry<Total)drawn[p.registry]=true;
        if(p.mesh/3>=RELIC&&p.mesh/3<RELIC+10)drawn[Day]=true;
        if(p.mesh/3==CAIRO&&int(p.obj.state.w)==142)platform=true;
        if(p.mesh/3==CAIRO&&p.obj.state.w<0)reserves=true;
    }
    if(!platform)a.platform(gun?mainGun:cairo,142,2);
    if(!reserves)for(int i=0;i<2;i++)a.platform(gunToOrbit()*reserveGun(i),-1,2);
    for(int i=0;i<Total;i++){
        if(i==foreground||!present(i,t)||drawn[i])continue;
        Pose h=shipAt(i,t);
        if(gun)h=intoGun(h);
        float d=length(a.eye-h.p);
        ship(a,i,h,detail(d),i>=Day?.82:.89);
    }
}
inline void populate(Battle& a,Unit unit,float source){
    switch(unit){
        case LINE:{float t=14.96f+(source-20.92f)*(2.76f/5.159f);
            ship(a,Amber,shipAt(Amber,t),2,.211);break;}
        case HOLD:lineOfBattle(a,49.28f+(source-49.28f)*5.04f/7.879f);break;
        case ASSAULT_WAVE:lineOfBattle(a,source<127.76f?54.32f+(source-124.88f)*(2.84f/2.88f):
                     source<130.64f?57.16f+(source-127.76f)*(2.92f/2.88f):source-70.56f);break;
        case RETREAT:lineOfBattle(a,source);break;
        case THE_GUN:lineOfBattle(a,source,true);break;
        case EXCHANGE:lineOfBattle(a,retreatClock(source));break;
        case HARPER:case RAIN:case OVERFLIGHT:case DOORS:case DROP:lineOfBattle(a,a.time-17.28f);break;
        default:break;
    }
}
}

