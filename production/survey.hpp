#pragma once
#include "shots.hpp"
// Survey the active exterior in one orbital reference frame. During the
// closed chamber shot, the fleet still moves on the same mission clock.
inline Battle survey(float now){
    auto kind=reel[cutIndex(now)].unit;
    if(kind==BOMB_BAY){
        float t=now-lead;
        Battle ext(t);evacuate(ext,t);
        Theatre::lineOfBattle(ext,t);
        gantries(ext,kind,t);
        return ext;
    }
    if(kind==CORE){
        Battle ext(0);Closing::exterior(ext,now-Closing::offset);
        return ext;
    }
    auto a=direct(now);
    if(kind==THE_GUN)a.rebase(Theatre::gunToOrbit());
    if(kind==BREACH)a.rebase(Crucible::outer(a.time));
    if(kind==ESCAPE&&now>=Closing::offset+Recovery::change)a.translate(Theatre::Keyes::rescue(a.time-17.28f).p);
    return a;
}

