#pragma once
#include "reelclock.hpp"
// The montage and the closing reel retain their own sample clocks.
constexpr float lead=8.40f;
constexpr float originalEnd=274.72f,introEnd=49.28f+lead;
constexpr float descentStart=Closing::frame(5010),tail=descentStart-240.12f;
constexpr float when(float t){
    return t<190.08f?t+lead:t==Closing::impactClock-17.28f?Closing::frame(3053):
       t==Closing::lostDay?Closing::frame(4459):t+tail;
}
constexpr float shieldTime=when(176.76f),launch=Closing::frame(2341),coreHold=Closing::core+Closing::offset;
constexpr int frameCount=int((originalEnd+tail)*25+.5f);
enum Unit{PLATE_REEL,LINE,HOLD,ASSAULT_WAVE,RETREAT,BOMB_BAY,THE_GUN,EXCHANGE,HARPER,RAIN,OVERFLIGHT,DOORS,DROP,DEBT,BREACH,CORE,ESCAPE,COAST,ENDCARD};
struct Cut {
    float time;
    const char* slug;
    Unit unit;
    float source=0;
    float speed=1;
    int media=0;
    int endFrame=0;  // Exclusive limit, so fractional frame rates cannot borrow from a following shot.
};
constexpr Cut openPlate(float t,const char* label){return {t,label,PLATE_REEL,4913+t*30000/1001,1,2};}
constexpr Cut ext(float t,const char* label,Unit u,float source=-1,float speed=1){return {when(t),label,u,source<0?t:source,speed};}
constexpr Cut synced(int f,const char* label,Unit u){return {Closing::frame(f),label,u,Closing::sec(f)};}
constexpr Cut reel[]={
    openPlate(0,"The alert"),openPlate(5.24,"Fifteen"),openPlate(9.44,"Fifth Fleet"),
    {14.96,"Defensive perimeter",LINE,20.92,5.159f/2.76f},openPlate(17.72,"Orders"),
    openPlate(23.6,"Gladly"),openPlate(28.32,"Something is wrong"),openPlate(36.08,"Additional contacts"),
    openPlate(41.76,"Defend this station"),openPlate(48.56,"Right this way"),
    ext(49.28,"Outside the kill zone",HOLD,49.28,7.879f/5.04f),
    ext(54.32,"Launch rails",ASSAULT_WAVE,124.88,2.88f/2.84f),
    ext(57.16,"Two carriers",ASSAULT_WAVE,127.76,2.88f/2.92f),
    ext(60.08,"Boarding run",ASSAULT_WAVE,130.64),ext(63.92,"The screen",ASSAULT_WAVE,134.48),
    ext(67.28,"Point defence",ASSAULT_WAVE,137.84),ext(69.68,"Contact",ASSAULT_WAVE,140.24),
    ext(74.96,"Withdrawal",RETREAT),
    ext(78.32,"Detonator",BOMB_BAY),
    ext(82.64,"Defiance",THE_GUN),
    ext(107.04,"Through",THE_GUN),ext(110.48,"The exit wound",THE_GUN),ext(113.36,"Through the fire",EXCHANGE),
    // The snare drops out before the first shot. First MAC on 161.38,
    // widen to the firing line at 167.14, follow the converging salvo to Day.
    ext(157.56,"Canberra",HARPER,184.76,6.88f/5.88f),
    ext(163.44,"Missile batteries",HARPER,191.64,5.28f/3.68f),
    ext(167.12,"The firing line",HARPER,196.92,3.36f/2.48f),
    ext(169.60,"Combined salvo",RAIN,200.28,3.36f/2.80f),
    ext(172.40,"Second carrier",RAIN,203.64,6.28f/4.36f),
    ext(176.76,"Under the guns",OVERFLIGHT,Closing::start),
    synced(2225,"One question",DOORS),synced(2341,"The airlock",DOORS),
    synced(2590,"Release",DROP),synced(2675,"From Cairo",DROP),
    synced(2805,"The other carrier",DEBT),synced(2983,"Feeling Lucky",DEBT),
    synced(3224,"Afterburn",DEBT),synced(3442,"The Longswords",DEBT),
    synced(3585,"The breach",BREACH),synced(3615,"Inside the fire",BREACH),
    synced(3666,"Through the fire",BREACH),
    synced(3741,"Pressure decks",BREACH),
    {coreHold,"The core",CORE,Closing::core},synced(3988,"The trigger",CORE),
    synced(4061,"Release the bomb",CORE),synced(4211,"Separation",CORE),
    synced(4322,"Day of Jubilation",ESCAPE),synced(4573,"Recovery",ESCAPE),
    synced(4638,"On the bow",ESCAPE),synced(4703,"In Amber Clad",ESCAPE),synced(4909,"Pursuit",ESCAPE),
    ext(240.12,"Mombasa",COAST),ext(251.16,"The convoy",COAST),
    ext(253.60,"Twelve o’clock",COAST),
    ext(256.48,"Scarab",COAST),
    ext(260.16,"Across the avenue",COAST),
    ext(262.31,"Crossfire",COAST),
    ext(268.16,"End title",ENDCARD),ext(originalEnd,"End",ENDCARD)
};
inline int cutIndex(float t){
    int first=0,last=int(std::size(reel))-1;
    while(first+1<last){
        int mid=(first+last)/2;if(t>=reel[mid].time)first=mid;else last=mid;
    }
    return first;
}
inline float sourceTime(const Cut& c,float t){
    // All exterior and interior views use the very same subtraction.
    // Avoid cumulative rounding in offsets re-derived at editorial marks.
    if(c.unit>=OVERFLIGHT&&c.unit<=ESCAPE)return float(double(t)-Closing::shift*1001./30000.);
    return c.source+(t-c.time)*c.speed;
}
constexpr float edgeMargin=.000125f; // Four ULPs at the last shot.
inline int plateFrame(const Cut& c,float t){
    int n=int(floorf(c.source+(t-c.time)*c.speed*30000.f/1001.f+.00001f));
    return c.endFrame?std::min(n,c.endFrame-1):n;
}
inline float scoreTime(float t){return t<shieldTime?t-lead:t<descentStart?Closing::orbit(t-Closing::offset)-17.28f:t-tail;}
constexpr float maltaBeat=82.648f,athensBeat=86.963f;

