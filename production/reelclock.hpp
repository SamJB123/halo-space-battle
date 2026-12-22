#pragma once
// The user's 03 closing reel is the only clock from the question through recovery.
// Frame zero is the leading edge of the first exposure, not its centre.
namespace Closing {
constexpr float sec(int f){return f*1001.0/30000.0;}
constexpr int shift=3480;
constexpr float offset=sec(shift);
constexpr float frame(int f){return sec(f+shift);}
constexpr float cutIn=185.16f, start=cutIn-offset;
constexpr float door=sec(2341),leap=sec(2590),caught=sec(2601);
constexpr float projector=sec(3023),victim=sec(3053),black=sec(3440),pilots=sec(3442);
constexpr float rack=sec(3467),first=sec(3529),visor=sec(3615),hull=sec(3666);
constexpr float trigger=sec(3988),click=sec(4004),core=click-6.4167f,kick=sec(4196);
constexpr float primer=sec(4353),venting=sec(4396),collapse=sec(4459);
constexpr float touchdown=sec(4703);
constexpr float impactClock=241.436f;
// The carrier's bank after the shield hit finishes before the leap. Coast
// into the same clock as the projector, then one second per second to the end.
inline float orbit(float r){
    float ideal=impactClock+(r-victim);
    float along=209.92f+(r-start);
    return along+(ideal-along)*s(r,71.1,85.71);
}
constexpr float entryOrbit=impactClock+hull-victim;
constexpr float lostDay=impactClock+collapse-victim-17.28f;
// A separate local coordinate for the slide, the character and the bomb.
// The catch, hand contacts and seal are all posed in this local frame.
inline float pilot(float r){
    constexpr float airborne=236.78f;
    constexpr float push=235.762f;
    if(r<=leap)return (push+(r-leap)*1.053f);
    if(r>=caught)return airborne+(r-caught);
    float x=lin(r,leap,caught);
    return push+(airborne-push)*smooth(x)+(caught-leap)*x*(1-x)*(1.053f*(1-x)-x);
}
constexpr float entryLocal=236.78f+hull-caught;
inline float leaves(float r){return 231.9f+.096f+(r-door)*.888f;}
}


