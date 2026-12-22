#pragma once
#include "math.hpp"
// A door and its flight are indexed to exactly the same socket.
namespace Deck {
struct Flight{
    V origin,impact,velocity,rise,crossrange;
    float life;
    V at(float b)const{
        float u=sat(b/life);b=life*u;
        // A cold launch carries ship velocity. The motor turns toward the
        // predicted contact only after the missile has cleared the bridge.
        float turn=1-expf(-b*1.62f),go=u*u*(1.31f-.31f*u);
        float steer=s(b,.112,.482);
        V curve=rise*(1-expf(-1.37f*b))*(.254f+.746f*s(b,0,.814))
            +crossrange*turn*turn*steer;
        V carry=velocity*b*(1-steer*u*(2-u));
        return origin+carry+(impact-origin)*(go*steer)+curve*(1-u);
    }
    V course(float age)const{
        float t=std::max(.0081f,age);
        return norm3(at(t+.008)-at(t-.008)-velocity*.016f*s(age,.78,.152));
    }
};
// Ejection begins below the lid. The rail slides the full-length model out
// before its motor can light. Match tail speed to the first derivative of at().
inline float ram(float age,float rise){
    constexpr float d=.148;
    float u=lin(age,-d,0);
    return -9.46f*(1-smooth(u))-u*u*(1-u)*d*.254f*1.37f*rise;
}
struct Bank {
    V p;float step;
    int nx,nz;
    V hatch(int row,int column)const{return p+v((row-(nx-1)*.5f)*step,1.93f,(column-(nz-1)*.5f)*step);}
};
inline Bank frigate(int end,int k){
    if(end)return {v(-85,26.4,30*k),4.278f,7,3};
    return {v(39,24.1,31*k),3.404f,8,4};
}
inline Bank cruiser(int n,int k){
    return {v(-236+77*n,151.2,61*k),5.658f,12,4};
}
inline V launch(bool heavy,int index){
    int k=index%2?1:-1;
    int pair=index/2;
    if(heavy){
        Bank b=cruiser(pair%4,k);
        return b.hatch(6+pair/4, k>0?2:1);
    }
    Bank b=frigate(pair%2,k);
    int i=pair/2;
    return b.hatch((3+i)%b.nx,k<0?1:2);
}
}
