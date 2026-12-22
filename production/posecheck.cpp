#include "shots.hpp"
#include <cstdio>
// Check a change of parent / IK solver on both sides of its exact
// boundary, in the local action frame to avoid counting orbital motion.
int main(){
    using MarkVI::State;
    int failures=0;
    auto compare=[&](const char* label,const State& za,const State& zb){
        Battle a(0),b(0);
        MarkVI::draw(a,{},za);MarkVI::draw(b,{},zb);
        float translation=0,rotation=0,grip=0;int tr=0,ro=0;
        for(size_t j=0;j<a.placements.size();j++){
            auto m=a.placements[j].obj,n=b.placements[j].obj;
            auto travel=length(m.origin.xyz-n.origin.xyz)*1000;
            auto turn=[](V x,V y){ return length(norm3(x)-norm3(y))*180.f/PI; };
            float delta=std::max({turn(m.x.xyz,n.x.xyz),turn(m.y.xyz,n.y.xyz),turn(m.z.xyz,n.z.xyz)});
            if(travel>translation){translation=travel;tr=j;}
            if(delta>rotation){rotation=delta;ro=j;}
            grip=std::max(grip,abs(m.y.w-n.y.w));
        }
        printf("%-23s  %8.4f mm (%2d)  %8.5f deg (%2d)  %8.6f grip\n",label,translation,tr,rotation,ro,grip);
        if(translation>1.1f||rotation>.16f||grip>.001f)failures++;
    };
    constexpr float push=235.762f;
    auto l=[](float v){return nextafterf(v,-INFINITY);};
    auto r=[](float v){return nextafterf(v,INFINITY);};
    compare("Push from partition",Ventral::launchMan(push),Ventral::launchMan(r(push)));
    auto edge=[&](const char* name,float frame){
        float t=Ventral::strokeClock(frame);
        using namespace Ventral;
        auto z0=launchMan(l(t)),z1=launchMan(r(t));
        // The release accelerates to orbital speeds as he climbs.
        // Evaluate changes of grip in their moving reference frame.
        if(frame>=secondHold){
            MarkVI::transform(z0,relative(chargeAt(l(t)),Pose{}));
            MarkVI::transform(z1,relative(chargeAt(r(t)),Pose{}));
        }
        compare(name,z0,z1);
    };
    edge("Aft grip",Ventral::firstHold);
    edge("Second grip",Ventral::secondHold);
    edge("First hand free",Ventral::unhook);
    edge("Middle pair",Ventral::regrip);
    edge("Left free",Ventral::leftOff);
    edge("Left forward",Ventral::leftOn);
    edge("Right free",Ventral::rightOff);
    edge("Right forward",Ventral::rightOn);
    edge("Carry",Ventral::settled);
    compare("Pose clock",Ventral::launchMan(l(Ventral::meet)),Ventral::launchMan(Ventral::meet));
    compare("Transit to hull",Ventral::ride(Ventral::entry+(Closing::sec(3585)-Closing::hull)),Crucible::passenger(Crucible::rimAt+(Closing::sec(3585)-Closing::hull)));
    compare("Inside gallery",Crucible::passenger(Crucible::zero),Crucible::arm(0));
    compare("Release rail",Crucible::arm(9.04f),Crucible::gather(r(9.04f)));
    auto exit=[](float b){
        auto z=Crucible::voyager(b);
        MarkVI::transform(z,Crucible::inverseFrame(Crucible::anchor(b)));
        return z;
    };
    compare("Kick from warhead",exit(Crucible::freeAt),exit(r(Crucible::freeAt)));
    float turn=Closing::touchdown-1.07f;
    auto relativeToHip=[](State z){MarkVI::transform(z,{-z.pelvis.p,ID});return z;};
    // The whole body is approaching the deck at nearly 90 m/s. Compare
    // its pose in the hip frame, then check translation at the same instant.
    compare("Recovery gear",relativeToHip(Recovery::approach(l(turn))),relativeToHip(Recovery::approach(r(turn))));
    compare("Recovery centre",Recovery::approach(l(turn)),Recovery::grounded(l(turn)-Closing::touchdown));
    compare("Boots on bridge",Recovery::grounded(-.000001f),Recovery::grounded(0));
    printf("Discontinuities over tolerance %d\n",failures);
    return failures?1:0;
}
