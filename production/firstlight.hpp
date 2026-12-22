#pragma once
#include "mac.hpp"
#include "crossfire.hpp"
#include "prologue.hpp"
void firstLight(Battle &a,float t){
    // A held breath on the piano, then the two battle lines come together.
    a.exposure=.79;a.bloom=1.21;a.weave=.0023;
    if(t<57.16){
        float u=lin(t,49.28,57.16);
        a.fade=s(t,49.28,50.36);
        a.frame(v(1346-2667*u,1599-342*u,3329+3540*u),v(-611-1487*u,42,-655),63-16*u,.191-.12*u);
        a.sun=norm3(v(-.52,.34,-.68));
        a.span=3900;a.sc=v(-1080-420*u,0,0);
        a.world(-.68,-1.41,.594,.87,.68);
        a.iris=3.3;
        // Keep the carrier that owns the next launch rack in the lead.
        // The camera is in the same orbital space as the cut to the bay.
        a.translate(Theatre::approachFleet(Cast::Penance).p);
        localOrbit(a);
        for(int id=Cast::Day;id<Cast::Amber;id++)
            ship(a,id,Theatre::approachFleet(id),id==Cast::Penance?0:id==Cast::Day?1:2,.761);
        return;
    }
    Riposte::duel(a,t);

}

