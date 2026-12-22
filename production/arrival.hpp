#pragma once
#include "breach.hpp"
// Show the three stations in one space, with all boarding tubes physically attached.
inline void grappled(Battle &a,float t){
    localOrbit(a);
    float u=lin(t,73.52,74.96);
    a.frame(v(4113-813*u,1437-327*u,-4017+201*u),v(-720+374*u,-683,1671+479*u),58-9*u,.117-.08*u);
    a.span=2048;a.weave=.004;a.exposure=.85;
    for(int i=0;i<3;i++){
        Pose station=stationFor(i);
        int id=i==0?143:i==1?144:142;
        a.platform(station,id,1);
    }
    for(int i=0;i<nTicks;i++){
        if(i==6||shotDown(i)<1e6f)continue;
        Pose craft=tick(148,i);
        a.craft(BOARDER,craft,1,0);
        Grapple::engage(a,i,craft,t+70.56f-capture(i),1);
        a.glow(craft*X*35,37,LILAC*.7,2);
    }
}

