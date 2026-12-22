#pragma once
#include "transit.hpp"
namespace Recovery {
namespace K=Theatre::Keyes;
using MarkVI::State;
using MarkVI::mix;
using MarkVI::interpolate;
constexpr float change=Closing::sec(4573);
constexpr float bow=Closing::sec(4638);
constexpr float away=Closing::sec(4909);
constexpr float first=Closing::touchdown-5.73f;
inline Basis stand(){return face(v(-.926,0,.376),Y);}
inline V path(float dt){
    if(dt<0){
        if(dt>=-4.49f)return K::guide(dt);
        Pose h=K::rescue(K::touchdown+dt);
        return h.b.inv(K::star(K::strike+dt)-h.p);
    }
    // Decelerate on the closed soles. Do not translate the deck or drift
    // back into a prescribed mark once the magnets have taken hold.
    auto skid=[](float dt,float t){
        float k=sat(dt/t);
        return t*k*(1.f-k*(1.f-k/3.f));
    };
    return K::roof+K::relativeSpeed()*v(1,0,1)*skid(dt,.439f)
         -Y*(K::roof.y-K::deck);
}
inline Pose footing(int side){
    return {v(side?-.201:.237,.13481,side?.268:-.273),ry(side?-.294:.193)};
}
inline State grounded(float dt){
    // The two boots have their own points of purchase, and the right hand
    // takes the last of the travel. Delay both the head and the free arm.
    // The soles meet the same point at the same speed. Flex the knees
    // before contact, while the feet are still free. The remaining
    // compression starts at the ship-relative descent speed and dies
    // into the braced pose with no change of velocity at either end.
    constexpr float loaded=.088f,stroke=.6387f-loaded;
    float prepare=loaded*s(dt,-.581f,-.067f);
    float travel=5.f*stroke/(-K::relativeSpeed().y);
    float dip=1.f-powf(1.f-sat(dt/travel),5.0f);
    float settle=s(dt,.155f,.418f);
    float breathe=s(dt,.41f,1.88f);
    float standUp=s(dt,1.57f,3.91f);
    float ready=s(dt,4.39f,6.74f);
    float hold=s(dt,-.91f,-.018f);
    float plant=s(dt,.017f,.153f)*s(dt,.749f,.394f);
    float free=s(dt,.42f,1.941f);
    float bend=s(dt,-.091f,.187f);
    float inhale=sinf(3.6f*dt)*s(dt,1.36f,3.96f);
    float hipDrop=prepare+stroke*dip-.026f*settle-.12f*breathe-.427f*standUp+.061f*ready-.004f*inhale;
    float bracePitch=s(dt,-.324f,-.03f);
    float side=-.036f*dip+.02f*breathe+.024f*standUp;
    float pitch=-.247-.103f*hold-.776f*bend-.055f*bracePitch+.12f*free+.968f*standUp-.156f*ready+.008f*inhale;
    float yaw=.027f+.153f*bend-.231f*free+.314f*standUp-.571f*ready;
    State z;
    z.pelvis={v(.031f*dip-.079f*free+.018f*standUp,1.096f-hipDrop,side),
              ry(yaw*.35f)*rz(-.059-.257*dip+.242*standUp)};
    z.chest={z.pelvis.p,ry(yaw)*rz(pitch)*rx(.055*plant-.041*ready)};
    // His eyes lead the rise. Keep them on the horizon while his chest
    // comes up; let him glance at the passing carrier before he turns.
    float sight=s(dt,1.43f,3.42f);
    float turnBack=s(dt,4.05f,5.87f);
    float trace=-.267*hold+.5f*s(dt,-.138,.164)+.439f*s(dt,.294,1.13)
              -.555f*s(dt,2.03,3.82)-.082f*s(dt,3.82,4.67)+.099f*turnBack+.061f*ready;
    float attention=.206f*s(dt,.25,1.5)-.446*s(dt,1.69,2.41)+.526f*s(dt,2.48,3.81)-.795f*turnBack;
    z.look=ry(yaw+attention)*rz(pitch+trace)*rx(-.134f*plant+.058*standUp-.106*turnBack);
    for(int i=0;i<2;i++){
        float k=2*i-1;
        z.ankle[i]=footing(i);
        z.knee[i]=v(1,-.037,k*(.259f+.256f*dip+.062f*bracePitch-.274*standUp));
        V loose=v(.26f,-.32f,.432f*k);
        V reach=i?v(.386,-.538,.203):v(-.293,-.179,-.561);
        V counter=i?v(.223,-.57,.087):v(-.521,.105,-.384);
        V ease=i?v(.19,-.566,.17):v(-.094,-.598,-.209);
        V to=mix(loose,reach,hold);
        to=mix(to,counter,s(dt,-.006,.376));
        to=mix(to,ease,free);
        // The hand that arrested the fall is the last to relax. The other
        // arm follows the rotation of the rib cage with a little lag.
        float set=s(dt,3.12f+.33f*i,4.32f+.64f*i);
        float hang=s(dt,4.38f+.36f*i,6.71f+.21f*i);
        float drift=sinf(4.07f*dt-.74f*i)*.015f*sight*(1.f-.8f*set);
        V drop=v((i?.243f:.049f)-.068f*set+drift,-.621f-(i?.031f:.059f)*set,k*(i?.081f:.067f));
        V brace=v(i?.252f:.287f,i?-.503f:-.562f,k*(i?.235f:.167f));
        to=mix(to,ry(yaw*.81f)*mix(drop,brace,hang),standUp);
        z.wrist[i].p=mix(z.shoulder(i)+to,i?v(.861,.14738,.463):z.shoulder(i)+to,plant);
        z.elbow[i]=i?v(-.879,-.377,.63f+.483f*plant):v(-.952,-.14,-.158);
        z.elbow[i]=mix(z.elbow[i],ry(yaw)*v(-1,-.228,k*(.312+.165*hang)),standUp);
        V reachArm=z.wrist[i].p-z.shoulder(i);
        float maximum=.719f;
        if(length(reachArm)>maximum)z.wrist[i].p=z.shoulder(i)+norm3(reachArm)*maximum;
        // Sweep the knuckles into contact, with clearance for the
        // rotation of the closed fist. Release before shifting the wrist.
        if(i)z.wrist[i].p.y+=.018f*plant*(1-plant)+.061f*s(dt,.379,.54)*s(dt,.884,.612);
        z.wrist[i].b=rz(.371f+.273f*ready)*rx(-.649*k);
        if(i)z.wrist[i].b=interpolate(z.wrist[i].b,ry(.113),plant);
        else z.wrist[i].b=interpolate(z.wrist[i].b,rz(-.816)*rx(.88),bend*(1-free));
        z.wrist[i].b=interpolate(z.wrist[i].b,ry(yaw-.162*k)*rz((i?.409:.283)+.351*hang)*rx(-.339*k),standUp);
        z.open[i]=(i?.143f:.77f)*(1-standUp)*(i?1-hold:1.f)+
                  ((i?.096f:.226f)+.172f*set-.207f*hang)*standUp;
        z.spread[i]=.37f*(1-free);
        Ventral::settleHand(z,i,.416f+(i?.429f*plant:0.f));
    }
    Basis turn=stand();
    MarkVI::transform(z,{path(dt)-(dt<0?Y*1.096f:O),turn});
    return z;
}
inline State approach(float r){
    float dt=r-Closing::touchdown;
    State brace=grounded(dt);
    if(dt>=-1.07f)return brace;
    float since=r-first;
    float cont=std::min(1.82f,std::max(0.f,since));
    float b=std::min(r,first)-Closing::core+cont*(1-cont*(.5f/1.82f));
    Pose h=K::rescue(K::touchdown+dt);
    auto z=Crucible::voyager(b);
    Pose f=Ventral::relative(h,Crucible::outer(Crucible::zero+b));
    MarkVI::transform(z,{path(dt)-f.b*z.pelvis.p,f.b});
    if(since<=0)return z;
    // Roll out of the inherited tumble, then extend the legs. The blend
    // uses the local pole vectors so neither knee ever passes through a hip.
    auto local=[](State z){
        MarkVI::transform(z,Crucible::inverseFrame(z.pelvis));return z;
    };
    State p=local(z),q=local(brace);
    float t=s(dt,-5.454f,-1.085f);
    float legs=s(dt,-4.104f,-1.074f);
    State joint=MarkVI::tween(p,q,t);
    for(int i=0;i<2;i++){
        float reach=s(dt,-4.72f-.29*i,-1.713f+.391*i);
        Ventral::swingArm(joint,i,p,q,reach);
        Ventral::settleHand(joint,i,.569);
        auto armature=[&](const State& k){return face(k.ankle[i].p-k.hip(i),k.knee[i]);};
        auto U=armature(p),V=armature(q);
        auto turn=interpolate(U,V,legs);
        joint.ankle[i].p=joint.hip(i)+turn.x*(length(p.ankle[i].p-p.hip(i))*(1-legs)+length(q.ankle[i].p-q.hip(i))*legs);
        joint.ankle[i].b=interpolate(p.ankle[i].b,q.ankle[i].b,legs);
        joint.knee[i]=turn.y;
    }
    MarkVI::transform(joint,mix(z.pelvis,brace.pelvis,t));
    return joint;
}
#include "pickup.inc"
}

