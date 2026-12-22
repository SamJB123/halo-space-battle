#pragma once
#include "ordnance.hpp"
#include "suit.hpp"
namespace MarkVI {
constexpr float upper=.381f,lower=.357f,thigh=.512f,shin=.503f;
struct State {
    Pose pelvis=Pose{Y*1.095f,ID},chest=pelvis;
    Basis look=ID;
    // Order is anatomical left, right. World space in the keyframe's parent frame.
    Pose wrist[2]={{v(.109,1.043,-.39),ID},{v(.107,1.042,.39),ID}};
    Pose ankle[2]={{v(.082,.135,-.205),ID},{v(-.146,.135,.21),ID}};
    V elbow[2]={{-.81f,-.31f,-.51f},{-.81f,-.31f,.51f}};
    V knee[2]={{1,0,-.196},{1,0,.196}};
    float open[2]={0,0},spread[2]={0,0};
    float guard=0; // independent travel of the upper plate around the raised deltoid
    // The spine drives the base of the neck. The upper joint then follows
    // the gaze. Nodding rotates around the occipital joint below the skull,
    // not about an immobile point in the middle of the visor.
    Pose helmet() const{
        V up=look.y,fore=look.x;
        float stretch=dot(chest.b.x,up);
        float raised=s(-stretch,.1,.89);
        // Compress the flexible seal at rest. When he lifts his face or
        // banks to one side the skull clears the rigid power pack again.
        float upright=s(dot(up,chest.b.y),.932f,.998f);
        // Extension also carries the pivot forward. The lower shell
        // stays seated in the gasket when the body is nearly prone.
        float reach=s(-stretch,.289f,.791f)*s(dot(chest.b.z,look.z),.681f,.947f);
        float travel=.790f+.068f*raised-.010f*upright
                   -reach*(.029f-.021f*s(-stretch,.83f,.929f));
        V pivot=chest*v(.021f+.014f*raised+.045f*reach,travel,0);
        return {pivot+up*.101f+fore*.023f,look};
    }
    Pose throat() const{
        auto h=helmet();
        V root=chest*v(.007,.699,0);
        V end=h.p-h.b.x*.027f-h.b.y*.071f;
        V y=norm3(end-root);
        V x=norm3(cross(y,look.z+chest.b.z));
        return {root,Basis{x,(end-root)/.151f,cross(x,y)}};
    }
    V shoulder(int i) const{
        float k=2*i-1;
        float raised=spread[i];
        return chest*v(-.008+.025*raised,.616+.017*raised,k*(.318+.021*raised));
    }
    V hip(int i) const{return pelvis*v(0,-.006,(2*i-1)*.121);}
};
struct Solution {
    V end,mid;
    float error;
};
inline Solution solve(V a,V goal,V pole,float l,float r){
    V dir=norm3(goal-a);
    float distance=length(a-goal);
    float d=std::clamp(distance,fabsf(l-r)+.001f,l+r-.0001f);
    float x=.5f*(d+(l*l-r*r)/d);
    V toward=pole-dir*dot(pole,dir);
    if(length_squared(toward)<1.e-7)toward=tangent(dir);
    V h=norm3(toward)*sqrtf(std::max(0.f,l*l-x*x));
    return {a+dir*d,a+dir*x+h,abs(distance-d)};
}
// The joints keep their rest lengths. Orient the knees along the bend
// and keep the outer armour on the outside during twisted reaches.
inline Basis bone(V a,V b,V side,float k){
    V y=norm3(a-b),x=norm3(cross(y,side));
    return {x,y,cross(x,y)*k};
}
inline void draw(Battle& a,Pose parent,const State& state,int lod=0){
    auto piece=[&](int id,Pose p){a.obj(id,parent*p,{0,1,0,-709},{},{},true,lod);};
    const auto& z=state;
    piece(MK_BODY,z.chest);
    piece(MK_HIP,z.pelvis);
    piece(MK_HELM,z.helmet());
    for(int i=0;i<2;i++){
        float k=2*i-1;
        V shoulder=z.shoulder(i),hip=z.hip(i);
        auto arm=solve(shoulder,z.wrist[i].p,z.elbow[i],upper,lower);
        auto leg=solve(hip,z.ankle[i].p,z.knee[i],thigh,shin);
        // Shoulder abduction is a swing first, then a humeral twist
        // toward the bending forearm. Keep a continuous plane for the
        // guard when the upper arm points out along the clavicle.
        V axisY=norm3(shoulder-arm.mid);
        V across=z.chest.b.z;
        V bend=norm3(cross(arm.end-arm.mid,axisY));
        V down=norm3(arm.mid-arm.end);
        V sideArm=across-axisY*dot(across,axisY);
        V pole=norm3(cross(-z.elbow[i],axisY));
        float bent=s(length(cross(axisY,down)),.02,.17);
        V hinge=norm3(pole*(1-bent)+bend*bent);
        // The flexion axis of the elbow belongs to the upper arm. The
        // cap follows that axis, with a small bias toward the clavicle.
        V s=norm3(hinge+.235f*sideArm);
        V hand=z.wrist[i].b.z;
        V flat=hand-down*dot(hand,down);
        V f=norm3(flat*.87+hinge*.13);
        V side=norm3(cross(z.knee[i],hip-leg.end));
        // A raised elbow turns the elbow axis inside-out relative to
        // the suit. Let the floating left cap ride on top of the shoulder.
        if(!i&&z.guard!=0)s=axis(axisY,z.guard)*s;
        piece(MK_BICEPS,{shoulder,bone(shoulder,arm.mid,s,k)});
        piece(MK_ELBOW,{arm.mid,bone(arm.mid,arm.end,f,k)});
        piece(z.open[i]>=.9999f?MK_OPEN:MK_HAND,{arm.end,z.wrist[i].b.scale(v(1,1,k))});
        a.placements.back().obj.y.w=sat(z.open[i]);
        piece(MK_THIGH,{hip,bone(hip,leg.mid,side,k)});
        piece(MK_SHIN,{leg.mid,bone(leg.mid,leg.end,side,k)});
        piece(MK_BOOT,{leg.end,z.ankle[i].b.scale(v(1,1,k))});
    }
    piece(MK_NECK,z.throat());
}
}
