#pragma once
#include "math.hpp"
namespace Plasma {
// Pulse-laser turrets along Day's two forward shoulders, at the actual
// transverse stations of the loft. Shared by the model and firing solution.
inline V blister(int i,int side){
    V p=i==0?v(1242,97,403*side):i==1?v(1611,18,554*side):v(1948,-91,639*side);
    return p;
}
inline V bore(int i,int side){return blister(i,side)+Z*(21*side)+X*37;}
inline V pointDefense(int i,int side){
    return v(811-32*i,-36+4*i,side*(141+8*i));
}
// The aft cluster sits over the engine shoulders. A gun on the nose
// cannot fire back past the neck at a ship that has already crossed.
inline Pose sternPort(int i,float side){
    float height=i?17.f:-20.f;
    V point=i?v(-722-28*i,height,side*(219-8*i)):v(-803,height,side*207);
    return {point,face(v(-.933,i?.056:-.14,.348*side))};
}
inline Pose throat(int j,float side){
    V port=j==0?v(617,-20,side*176):j==1?v(466,-44,side*147):v(311,-66,side*124);
    return {port,face(v(.977,-.089,side*.193))};
}
}

