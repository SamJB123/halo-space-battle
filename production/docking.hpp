#pragma once
#include "math.hpp"
// One structural datum for all four radial berths, including the live
// pressure chamber. +Z in hatch space points along the launch track.
namespace Berth {
constexpr float halfHeight=3.74f;
inline Pose socket(){
    Basis b=rx(.594f)*rz(-PI*.5f)*rx(.146f);
    return {v(0,-2.1f,187.6f)-b.y*halfHeight,b};
}
inline Pose arm(int end,int side){
    Basis b=ry(end*PI);
    return {b*v(side*110,0,188),b};
}
inline Pose chamber(int end=1,int side=-1){
    return arm(end,side)*socket();
}
}

