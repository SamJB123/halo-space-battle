#ifndef __METAL_VERSION__
#pragma once
#endif
// The camera, object and vertex layouts are shared by the native host and GPU.
#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;
#else
#include <simd/simd.h>
using namespace simd;
#endif
struct Vertex {
    float3 p;
    float3 n;
    float4 attrib; // uv, material, value
};
struct Object {
    float4 x,y,z,origin;
    float4 state; // charge / thrust / damage / identifier
    float4 hit;   // local origin and radius of wound
    float4 path;  // direction of wound, second effect
    unsigned short lids[32]; // hinge angles for individual launch cells
    float4 seams[4]; // firing windows on shields or independent impact sites on plating
};
struct Light {
    float4 pos, energy;
};
struct Globals {
    float4 eye, right, up, forward;  // w: fov scale, x/y offset, time
    float4 sun, planet, pole, east; // light and strength, zenith and angular radius
    float4 env;  // haze, stars, exposure, frame seed
    float4 sr,su,so; // shadow
    float4 grade; // bloom, blue, black level, flash
    float4 wakeVolume; // electromagnetic launch cloud in world space with its age
    float4 furnace;
    float4 charge; // casing centre in the gallery, advects the innermost plume
    float4 sky; // atmosphere, horizon, light, fade
    // All sources for this instant are supplied in fragment buffer 4.
    int nlights;
    int probe;
    float aspect;
    float iw,ih;
    int orbitalSample; // zero for auxiliary views and non-ray passes
    float4 hatch; // active launch sill, in the current scene basis
    float4 orbitSun; // independent infinity key through the pressure lock, exposure mix
    float4 gate; // deck light, highlight ghosts, emulsion response, interior
};
struct Fx {
    float4 a, b, color, params;
};

// The time scale of the torn cruiser is local to the two fragments.
// Convert it back to a fractional exposure on the supplied closing reel.
// This drives both the light inside each port and the gas outside it.
inline float luckyExposure(float seconds){
    return 3053.f+seconds*((3440.f-3053.f)/4.546f);
}
inline float pressureFall(float f,float end,float start){
    float x=(end-f)/(end-start);
    x=x<0?0:(x>1?1:x);
    return x*x*(3.f-2.f*x);
}
// Twenty return ports clocked from +Y toward starboard. The upper
// drive loses its pump first. The feed on the lower one breaks in
// sections. One tube sputters back and the last to die is number 8.
inline float returnPressure(float f,int slot,bool upper){
    if(upper)f+=31.f;
    if(slot<7||slot>17)return pressureFall(f,3368.f+float(slot%4),3329.f+float(slot%6));
    switch(slot){
        case 17:return pressureFall(f,3384,3374);
        case 16:return pressureFall(f,3396,3390);
        case 15:return pressureFall(f,3399,3391);
        case 14:return pressureFall(f,3391,3380);
        case 13:return pressureFall(f,3402,3392);
        case 12:return pressureFall(f,3406,3396);
        case 11:return pressureFall(f,3417,3405)*(.154f+.846f*pressureFall(f,3414,3408));
        case 10:return pressureFall(f,3420,3409)*(.174f+.826f*pressureFall(f,3416,3409));
        case 9:return pressureFall(f,3419,3408)*(.22f+.78f*pressureFall(f,3414,3408));
        case 8:return pressureFall(f,3423,3413)*(.16f+.84f*pressureFall(f,3418,3412));
        default:return pressureFall(f,3398,3387)+.033f*pressureFall(f,3406,3401);
    }
}
