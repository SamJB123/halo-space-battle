#pragma once
#include "corridor.hpp"
// Curved camera path in the target's frame. Keep both the bearing to the
// projectile and the point it will strike in view during the reverse.
inline void overtake(Battle& a,float t){
    if(t<106.213f||t>=107.526f)return;
    const LensMark marks[]={
        {106.213,{-12043,28,57},{.731,0,0},54,-.144},
        {106.295,{-11953,30,73},{.721,0,0},52,-.15},
        {106.441,{-11750,-8,215},{.661,0,0},47,-.124},
        {106.60,{-11330,-162,795},{.563,0,0},50,.093},
        {106.78,{-10254,-876,2257},{.507,0,0},62,.15},
        {106.898,{-8289,-2101,4654},{.49,0,0},71,.134},
        {107.03,{-4235,-2362,6355},{.5,0,0},75,.019},
        {107.16,{-154,-194,5368},{.551,0,0},69,-.054},
        {107.26,{2043,318,3353},{.644,0,0},62,-.131},
        {107.4,{3456,510,1637},{.78,0,0},44,-.19},
        {107.526,{3504,494,1485},{.716,0,0},39,-.21}};
    auto m=moveLens(marks,t);
    float w=s(t,106.213,106.471)*s(t,107.526,107.304);
    V eye=a.eye*(1-w)+(strike+m.eye)*w;
    V nearPoint=penetrator(t)-eye,farPoint=strike-eye;
    V step=norm3(norm3(nearPoint)*(1-m.point.x)+norm3(farPoint)*m.point.x);
    V f=norm3(norm3(a.aim-a.eye)*(1-w)+step*w);
    float distance=length(nearPoint)*(1-m.point.x)+length(farPoint)*m.point.x;
    a.frame(eye,eye+f*distance,(1-w)*a.fov+w*m.fov,(1-w)*a.roll+w*m.roll);
    a.focus=(1-w)*a.focus+w*(length(nearPoint)*.63+length(farPoint)*.37);
    float settle=s(t,106.54,107.393);
    a.iris=.074f+1.306f*settle;
    a.exposure=.72+.16*settle;
    a.weave=.008-.0035*settle;
    a.shake=.0026*(1-settle);
    a.bloom=1+.17*settle;
    a.span=43+1177*settle;
    a.sc=penetrator(t)*(1-settle)+strike*settle;
}
