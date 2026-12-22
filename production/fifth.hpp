#pragma once
#include "breach.hpp"
// The two flagships fly through the gap. Main battle coordinates are metres relative
// to Malta. All of the following range and intercept calculations share this datum.
constexpr V carCenter={-47,-61,0};
const V descent=norm3(v(-.833,-.40,-.39));
constexpr float overMalta=171.65f;
inline Pose flagship(float t,int id=0){
    if(id){
        // The bow crosses Malta on the projected radius to the East African coast.
        // Integrate the burn, then coast. The eye remains with the defences.
        float k=t-overMalta,h=std::clamp(k,-5.f,6.f);
        float d=h*(2100+104*h)+(k-h)*(2100+208*h);
        return {descent*d+v(-88,227,113),face(descent)*rx(-.087f+.246f*s(k,-5,4))};
    }
    V dir=v(-237,-14,17);
    // Losing the shield kicks Day into a banking turn. Her ventral projector
    // rolls into view from Cairo as the stern crosses beyond the battery.
    float b=std::max(t-209.91f,0.f),k=std::min(1.f,b/9.f);
    float integral=9*k*k*k*(1-.5f*k)+std::max(0.f,b-9);
    V trajectory=v(9843,-1171,1517)+dir*(t-166)+(v(-72,22,8)-dir)*integral;
    // With the cruiser's screen out of the way the drives continue the
    // Earthward run. Integrate the thrust. At the entry rim the position,
    // velocity and acceleration still agree with the projector shot.
    constexpr float duration=15.1f;
    float travel=std::max(0.f,t-Closing::entryOrbit),frac=sat(travel/duration);
    float burn=duration*frac*frac*frac*(1.f-.5f*frac)+std::max(0.f,travel-duration);
    trajectory+=v(-192,-68,-57)*burn;
    return {trajectory,face(dir)*rx(-.085f+1.517f*s(t,209.91,236))};
}
inline Pose screenCruiser(float t,int i){
    constexpr V formation[]={{-2345,1084,-2747},{783,-2452,-3429},{3446,2048,4776},{5066,3986,-1843},{4212,-793,-6851},{7311,1263,-3682},{6414,-4571,-5469},{9812,4212,5581}};
    V d=v(-189,-3,-12);
    return {flagship(176.1).p+formation[i]+d*(t-176),face(d)*rx(-.163+.047*i)};
}
inline V vent(Pose ship){return ship*v(-938,-488,0);}
inline void wreckField(Battle &a,float score){
    sundered(a,malta,143,score-maltaBeat,0);
    sundered(a,athens,144,score-athensBeat,0);
    // These are the smaller fragments ejected at each station's destruction.
    // The linear motion is in the original defence cluster frame.
    for(int j:{143,144}){
        Rng r(412*j);
        V origin=j==143?malta.p:athens.p;
        float age=score-(j==143?maltaBeat:athensBeat);
        for(int i=0;i<415;i++){
            V dir=r.dir();
            float speed=r.f(56,137);
            V q=origin+dir*age*speed;
            V spin=r.dir();
            float w=1.6+26*powf(r.f(),5);
            a.obj(DEBRIS,{q,axis(spin,age*r.f(.08,.71)).scale(r.box(W*.4)*w+W*w)},{},{},{},false,0);
            if(w>19&&i%4==0)a.glow(q,w*2.4,EMBERS*.27,3.6);
        }
    }
}
// The impacts are solved in the local frame of Penance's forward shield.
// Each fragment starts at Malta. Its velocity changes at this contact once.
void splashes(Battle &a,float t){
    Pose ship=flagship(t,1);
    for(int i=0;i<77;i++){
        Rng r(i*31471+381);
        float hit=i==0?169.52f:i==1?170.86f:i==2?171.57f:r.f(169.02,172.15);
        float dt=t-hit;
        Pose arrival=flagship(hit,1);
        float angle=i<3?.39f*(i-1):r.f(-2.9f,2.9f);
        float radius=i<3?.51f+.081f*i:r.f(.16f,.904f);
        V unit={sqrtf(1-radius*radius),radius*sinf(angle),-radius*cosf(angle)};
        const auto& field=Veil::field(Veil::Syfon);
        V local=field.first(v(3881,-264+unit.y*512,unit.z*577),v(895,-214+unit.y*696,unit.z*396));
        V normal=arrival.b*field.normal(local);
        V hitPoint=arrival*local,start=malta*r.box({104,579,70});
        V vel=(hitPoint-start)/(hit-167.12f+149.84f-maltaBeat);
        V relative=vel-(flagship(hit+.01f,1).p-flagship(hit-.01f,1).p)*50;
        float size=i<3?53+8*i:r.f(6,31);
        if(dt<0){
            V center=hitPoint+vel*dt;
            V spin=r.dir(),scale=(W+r.box(W*.63))*size;
            a.obj(DEBRIS,{center,axis(spin,dt*.57+i).scale(scale)},{},{},{},true);
            if(i%4==1||i<3)a.glow(center+Z*size*.21,1.1*size,EMBERS*.27);
            continue;
        }
        V scatter=vel-normal*dot(relative,normal)*1.47;
        float big=size/61;
        V p=hitPoint+scatter*dt;
        if(i<3){
            a.shield(ship,Veil::Syfon,local,dt,.72,.92);
            a.shake+=pulse(dt,.031,.036,.219)*.0031;
            a.fire(p,46,dt,.296,i+31,SUN,0,.51);
        }
        if(dt>1.6)continue;
        V point=ship*local;
        a.flare(hitPoint+(point-hitPoint)*.67,164*big,dt,.043,ICE,1.21);
        if(i%7==0&&i>2)a.shield(ship,Veil::Syfon,local,dt,.51,.39);
        // Solid chips tumble clear. Hot dust forms a short spray tangential
        // to the carrier's field. No frictional trails in the empty sky.
        for(int k=0;k<(i<3?82:9);k++){
            V v0=scatter*r.f(.64,1.14)+r.dir()*r.f(94,657);
            float half=r.f(.09,.48);
            V at=hitPoint+v0*dt;
            V heat=(k%7?EMBERS:ARC)*expf(-dt/half)*big;
            if(k%7==0)a.obj(DEBRIS,{at,axis(normal,dt*4.91+k).scale(W*(size*.26))},{},{},{},false);
            a.line(at,at-v0*std::min(dt,.046f),r.f(.93f,3.32f),heat*1.69f,.81);
            if(i<3)a.glow(at,6,heat,.81);
        }
    }
}
void gate(Battle &a,float t){
    localOrbit(a);a.weave=.0038;a.exposure=.801;a.bloom=1.146;
    Pose one=Theatre::shipAt(Cast::Day,t-17.28f),two=Theatre::shipAt(Cast::Penance,t-17.28f);
    float u=lin(t,167.12,178.04);
    float score=149.84f+(t-167.12f);
    const LensMark pass[]={
        {167.12,{-1703,1050,10269},{6121,2580,2324},74,-0.028},
        {168.16,{-1708,1062,10314},{5722,2258,2176},70,-0.054},
        {168.88,{-1461,1098,9770},{4839,1911,2066},66,-0.083},
        {170.18,{34,771,6243},{2882,1104,743},67,-0.097},
        {171.43,{704,522,4013},{461,102,341},83,-0.042},
        {172.4,{900,457,3481},{-1614,-804,-375},78,0.06},
        {173.57,{735,716,3277},{-4587,-1876,-1144},66,0.117},
        {175.63,{-92,1063,2978},{-8155,-3923,-2577},57,0.133},
        {178.04,{-1261,1128,2471},{-12423,-6227,-4951},66,0.113}};
    auto m=moveLens(pass,t);
    a.frame(m.eye,m.point,m.fov,m.roll);
    a.span=4830;a.sc=two.p;a.iris=1.04;
    a.focus=length(two.p-a.eye);a.iris=1.06;
    a.span=4873;a.sc=two.p;
    // Regret clears Cairo before she can come to bear. A short vibration
    // bridges his passage and the station sound heard with the hatch open.
    a.shake=.0041*pulse(t,171.38,.36,.79);
    a.platform(cairo,142,0,.27f*s(u,.63,.114));
    splashes(a,t);
    wreckField(a,score);
    // Slower mass from the keel. Leave a gap for the camera to drift
    // between the near and far walls of the torn docking arms.
    for(int i=0;i<197;i++){
        Rng g(i*184+8132);V dir=g.dir();
        V start={g.sym(126),g.sym(44),g.sym(143)};
        V velocity=dir*v(78,34,96);
        velocity.z=velocity.z*.71+42;
        V p=start+velocity*(score-maltaBeat);
        float r=g.f(8,54),omega=g.sym(.6);
        Basis orientation=axis(g.dir(),t*omega+13*i);
        V l=g.box(W*.37)+W;
        a.obj(DEBRIS,{p,orientation.scale(l*v(1.71,.52,.86)*r)},{},{},{},true,0);
        if(i%4==0){
            V edge=p+orientation.x*r*.37;
            a.glow(edge,r,EMBERS*.23,1.61);a.spark(edge,r*.19,EMBERS*.41);
        }
    }
    ship(a,Cast::Day,one,0,1.18);ship(a,Cast::Penance,two,0,1.07+1.12*s(t,167.48,169.36));
    for(int i=0;i<8;i++){
        int id=K(i==6?10:i+1);
        if(Cast::present(id,score))ship(a,id,Theatre::shipAt(id,score),2,.68);
    }
}

// All the way from the incoming volley to Penance's departure, the only
// timebase for the camera is the number of seconds since the MAC strike.
// World coordinates stay centred on Malta, including the shadows and lights.
inline void counterpass(Battle& a,float t){
    const float coast=t+17.28f;
    a.time=coast;
    gate(a,coast);
    if(t>155.4)return;
    Battle b(t);
    Riposte::duel(b,t);
    b.translate(Riposte::flank);
    float reveal=s(t,149.47,150.11);
    if(reveal<1){
        auto m=Riposte::track({t,b.eye,b.aim,b.fov,b.roll},{t,a.eye,a.aim,a.fov,a.roll},reveal);
        a.frame(m.eye,m.point,m.fov,m.roll);
        auto h=[&](float x,float y){return x+(y-x)*reveal;};
        a.span=h(b.span,a.span);a.sc=b.sc*(1-reveal)+a.sc*reveal;
        a.iris=h(b.iris,a.iris);a.focus=h(b.focus,a.focus);
        a.exposure=h(b.exposure,a.exposure);a.bloom=h(b.bloom,a.bloom);
        a.power=h(b.power,a.power);a.shake=h(b.shake,a.shake);a.weave=h(b.weave,a.weave);
    }
    a.placements.insert(a.placements.end(),b.placements.begin(),b.placements.end());
    a.paths.insert(a.paths.end(),b.paths.begin(),b.paths.end());
    a.windows.insert(a.windows.end(),b.windows.begin(),b.windows.end());
    a.effects.insert(a.effects.end(),b.effects.begin(),b.effects.end());
    a.lights.insert(a.lights.end(),b.lights.begin(),b.lights.end());
}

// A common lens on both sides of the salvo. Place the impact frame of
// the MAC shot in the coordinate system of the receiving ships. A single
// transformation registers all three emitter sockets, shells and wakes.
// Take time out of the last of the descent once the bridge and
// both engine banks have cleared the debris field.
inline float retreatClock(float song){
    // One continuous clock through the field and the call to engage.
    // Ease from the strike cadence to the cadence of the firing line.
    constexpr float v=6.88f/5.88f;
    constexpr float shift=(184.76f+(160.94f-157.56f)*v-17.28f)-160.94f;
    constexpr float boost=(shift-(v-1.f)*(160.94f-159.07f))/(159.07f-152.5f);
    return song+boost*Pursuit::ramped(song,150.36,4.28)
        +(v-1.f-boost)*Pursuit::ramped(song,157.2,3.74);
}
inline void broadside(Battle& a,float t){
    t=retreatClock(t);
    if(t<130.64f){
        firstMac(a,t);
        a.rebase(Theatre::gunToOrbit());
        localOrbit(a);
    }else{
        counterpass(a,t);
        a.time=t;
    }
}


