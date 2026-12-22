#pragma once
#include "markvi.hpp"
#include "payload.hpp"
#include "lockshot.hpp"
namespace MarkVI {
inline Basis interpolate(Basis a,Basis b,float u){
    if(u<=0)return a;if(u>=1)return b;
    auto rot=[](Basis r){return simd_quaternion(simd_float3x3{r.x,r.y,r.z});};
    auto q=simd_slerp(rot(a),rot(b),u);
    return {simd_act(q,X),simd_act(q,Y),simd_act(q,Z)};
}
inline V mix(V a,V b,float u){return a+(b-a)*u;}
inline Pose mix(Pose a,Pose b,float u){return {mix(a.p,b.p,u),interpolate(a.b,b.b,u)};}
inline void transform(State& z,Pose p){
    z.chest=p*z.chest;z.pelvis=p*z.pelvis;z.look=p.b*z.look;
    for(int i=0;i<2;i++){
        z.wrist[i]=p*z.wrist[i];z.ankle[i]=p*z.ankle[i];
        z.elbow[i]=p.b*z.elbow[i];z.knee[i]=p.b*z.knee[i];
    }
}
inline State tween(State a,const State& b,float u){
    a.chest=mix(a.chest,b.chest,u);
    a.pelvis=mix(a.pelvis,b.pelvis,u);
    a.look=interpolate(a.look,b.look,u);
    for(int i=0;i<2;i++){
        a.wrist[i]=mix(a.wrist[i],b.wrist[i],u);
        a.ankle[i]=mix(a.ankle[i],b.ankle[i],u);
        a.elbow[i]=mix(a.elbow[i],b.elbow[i],u);
        a.knee[i]=mix(a.knee[i],b.knee[i],u);
        a.spread[i]+=(b.spread[i]-a.spread[i])*u;
        a.open[i]+=(b.open[i]-a.open[i])*u;
    }
    return a;
}
}
namespace Ventral {
using MarkVI::State;
constexpr float meet=236.78f,clear=239.04f,entry=Closing::entryLocal;
constexpr V wound={-481,-401,184};
constexpr V sill={-.39,1.14,0};
inline V destination(){return flagship(Closing::entryOrbit)*wound;}
inline V outward(){
    auto port=launchBay();
    return norm3(port.b.inv(destination()-port*sill));
}
// The outer and inner cameras see one centre of mass. The launch plays
// in slow motion and the motion ramps continuously as Cairo drops away.
inline float journey(float t){
    constexpr float h=clear-236.942f;
    constexpr float v=6.651f+3.3f*h;
    constexpr float at=6.651f*h+1.65f*h*h;
    constexpr float ramp=3.24f;
    float L=length(destination()-launchBay()*sill);
    float cruise=(L-at-v*(.5f*ramp))/(entry-clear-.5f*ramp);
    float age=t-clear,k=sat(age/ramp);
    return at+v*age+(cruise-v)*(ramp*k*k*k*(1-.5f*k)+std::max(0.f,age-ramp));
}

// Use elapsed film time for translation, roll and the athlete. The
// earlier pose clock deliberately expands eleven exposures for the rig,
// which would create a spurious acceleration if used as a distance.
inline float airTime(float t);
constexpr float toe=235.762f,stepTime=1001.f/30000.f;
inline float strokeFrame(float t){
    if(t<=toe)return (t-toe)/(1.053f*stepTime);
    return t<meet?11.f*airTime(t):11.f+(t-meet)/stepTime;
}
inline float strokeClock(float f){return Closing::pilot(Closing::leap+f*stepTime);}
// Fifth-order Hermite with a dead start, joined at position, velocity
// and acceleration to the existing outbound track. Seconds in deck space.
inline float runout(float f,float start,float end,float base,float stop,float speed,float accel){
    float u=lin(f,start,end),v=1-u,h=(end-start)*stepTime;
    return base+u*u*u*((stop-base)*(1+3*v+6*v*v)-speed*h*v*(1+3*v)+.5f*accel*h*h*v*v);
}
constexpr float freeFrame=48.f;
inline V chargeCenter(float t){
    V d=outward();
    auto meters=[](float t){
        float run=t-236.942f;
        return t>=clear?journey(t):6.651f*run+1.65f*sq(run);
    };
    float done=strokeClock(freeFrame);
    if(t>=done)return sill+d*meters(t);
    float f=strokeFrame(t);
    V target=sill+d*meters(done);
    V velocity=d*(6.651f+3.3f*(done-236.942f));
    V accel=d*3.3f;
    float lift=s(f,-67.f,-54.f);
    return v(runout(f,3.f,freeFrame,Loading::liftX,target.x,velocity.x,accel.x),
             runout(f,-59.f,freeFrame,.68458f+.052f*lift,target.y,velocity.y,accel.y),
             runout(f,-59.f,freeFrame,-10.098f,target.z,velocity.z,accel.z));
}
inline Pose chargeAt(float t){
    float u=s(t,234.04f,237.47f),q=std::max(t-236.91f,0.f);
    Basis flight=face(norm3(Z*(1-u)+outward()*u));
    Basis orientation=flight*rz(.031f*sinf(t*2.23f)*s(t,234.018f,234.941f)-.021f*u)*rx(.037*u+.144*q*s(q,0,.52));
    if(t<strokeClock(freeFrame)){
        float f=strokeFrame(t);
        float wake=s(f,-56,-14),depart=s(f,-3,52);
        Basis turn=face(norm3(Z*(1-depart)+outward()*depart));
        Basis leveled=turn*rz(.013f*wake-.04f*depart)*rx((.023f+.0031f*(f+16.f))*wake);
        orientation=MarkVI::interpolate(leveled,orientation,s(f,24,freeFrame));
    }
    return {chargeCenter(t),orientation};
}

inline Pose chargeWorld(float t){return launchBay()*chargeAt(t);}
inline Pose handAt(const State& z,int i,Pose shaft,float shift=0){
    float k=2*i-1;
    V x=shaft.b.x;
    V point=shaft*(X*(Payload::grasp+shift));
    V shoulder=z.shoulder(i);
    V y=norm3(-X+x*x.x);
    Pose hand;
    for(int iter=0;iter<=6;iter++){
        V dorsal=norm3(cross(x,y));
        hand={point+y*.0975f+dorsal*(k*.0578f),Basis{x,y,dorsal}};
        auto sol=MarkVI::solve(shoulder,hand.p,z.elbow[i],MarkVI::upper,MarkVI::lower);
        V backward=sol.mid-hand.p;
        V aim=norm3(backward-x*dot(x,backward));
        y=norm3(aim*.791+norm3(-X+x*x.x)*.209);
    }
    return hand;
}

inline Pose graspSpine(const State& z,int i,float shift=0,bool aft=false){
    return handAt(z,i,aft?Payload::rearSpine(i):Payload::sideSpine(i),shift);
}
inline State coast(float t){
    float q=t-meet,blend=s(q,-.1f,1.63f);
    State z;
    // The sternum clears the bomb before the head lifts. The pelvis trails
    // the shoulders and the legs extend with different delays after contact.
    float sag=.054f*bell(q,.36,.36);
    float heave=.019f*sinf(q*.76-.41);
    float bank=.048f*sinf(q*.836+.47);
    V hip=v(-.451-.017*sinf(q*.849)-.038*bell(q,.29,.374),1.158f+heave+.072*bell(q,.02,.343),.022f*sin(q*.793));
    // Lift from the thoracic spine as the elbows take tension. Keep
    // the same line of sight without cranking the neck to its stop.
    float straighten=.073f*blend;
    float rake=-1.53f+.125f*blend+.02*cosf(q*.97)+straighten;
    Basis body=rz(rake)*ry(.025*sinf(.674f*q))*rx(bank);
    z.pelvis={hip,rz(-1.617f+.031*sinf(.52f*q))*rx(bank+.061*sinf(q*.716))};
    z.chest={hip+v(.016f,-sag,0),body};
    z.look=body*rz(.548+.652*blend+.036*sinf(q*1.15)-straighten)*ry(-.136+.103f*sinf(.77f*q));
    for(int i=0;i<2;i++){
        float k=2*i-1;
        z.spread[i]=1;
        z.elbow[i]=v(-.44f,.12f,.968f*k);
        z.knee[i]=v(-.208,-1,.32*k);
        z.wrist[i]=graspSpine(z,i);
        float ease=s(q,-.09+i*.132,1.52+.29*i);
        float lag=bell(q,.19+.218*i,.336f);
        float curl=(1-ease)*(.202+.081*i)+.055+.029*(1.+cosf(q*1.169+2.74*i));
        z.ankle[i]={hip+v(-.981+.492*curl+.023*lag,.105+.065*i+.617*curl+.118*lag+.045*sinf(.96*q+2.*i),
                         k*(.203+.063*curl+.026*sin(.562*q+1.13*i))),
                         z.pelvis.b*rz(-.991-.36*ease+.103*sinf(.981*q+i))*ry(-.184*k)};
    }
    return z;
}

// Blend endpoints on the reach sphere. A world-space linear blend can
// collapse a heavily flexed elbow midway through a passing pose.
inline V swingBetween(V a,V b,float t,V via=O){
    V d=MarkVI::mix(norm3(a),norm3(b),t)+via*sinf(PI*t);
    return norm3(d)*(length(a)+(length(b)-length(a))*t);
}
inline void settleHand(State& z,int i,float limit=.45f){
    auto w=z.wrist[i];
    V shoulder=z.shoulder(i);
    auto e=MarkVI::solve(shoulder,w.p,z.elbow[i],MarkVI::upper,MarkVI::lower);
    V dir=norm3(e.mid-w.p);
    float theta=acosf(std::clamp(dot(w.b.y,dir),-1.f,1.f));
    float turn=std::max(0.f,theta-limit);
    if(turn>0)z.wrist[i].b=axis(cross(w.b.y,dir),turn)*w.b;
}
// Swing and elbow plane form an orthonormal frame. Interpolate those
// frames and the bend angle separately. At neither end of a reach should
// the elbow pole be allowed to run through the forearm.
inline void swingArm(State& z,int i,const State& from,const State& to,float u,float curl=0){
    auto socket=[&](const State& key){
        V d=key.wrist[i].p-key.shoulder(i);
        auto elbow=key.elbow[i];
        return face(key.chest.b.inv(d),norm3(key.chest.b.inv(elbow)));
    };
    auto A=socket(from),B=socket(to);
    auto q=z.chest.b*MarkVI::interpolate(A,B,u);
    auto angle=[&](const State& key){
        V d=key.wrist[i].p-key.shoulder(i);
        return acosf(std::clamp((length_squared(d)-sq(MarkVI::upper)-sq(MarkVI::lower))/(2*MarkVI::upper*MarkVI::lower),-1.f,1.f));
    };
    float phi=angle(from)*(1-u)+angle(to)*u+curl*sinf(PI*u);
    float dist=sqrtf(sq(MarkVI::upper)+sq(MarkVI::lower)+2.f*MarkVI::upper*MarkVI::lower*cosf(phi));
    z.wrist[i].p=z.shoulder(i)+q.x*dist;
    z.elbow[i]=q.y;
    auto hand=[&](const State& key,Basis f){
        Basis r=key.chest.b*f;
        Basis h=key.wrist[i].b;
        return Basis{r.inv(h.x),r.inv(h.y),r.inv(h.z)};
    };
    z.wrist[i].b=q*MarkVI::interpolate(hand(from,A),hand(to,B),u);
}
// Invert the legacy pose clock to recover elapsed screen time
// over the eleven exposures of the leap. The diver has his own inertia.
inline float airTime(float t){
    constexpr float d=Closing::caught-Closing::leap;
    float a=lin(t,235.762f,meet),u=a;
    float m0=1.053f*d/(meet-235.762f),m1=d/(meet-235.762f);
    float a2=3-2*m0-m1,a3=m0+m1-2;
    for(int i=0;i<5;i++){
        float f=u*(m0+u*(a2+u*a3))-a;
        u=sat(u-f/(m0+u*(2*a2+3*u*a3)));
    }
    return u;
}
inline float turnOver(float t,float ramp=.184f){
    float p=sat(t);
    if(p<ramp)return p*p*.5f/(ramp*(1-ramp));
    if(p>1-ramp)return 1-(1-p)*(1-p)*.5f/(ramp*(1-ramp));
    return (p-ramp*.5f)/(1-ramp);
}

// Shelter inboard of the post. His left fist stays on the release
// rail through decompression, while he looks back down the lift.
inline State brace(float t){
    float f=strokeFrame(t);
    float shock=s(f,-250,-231)*s(f,-174,-208);
    float watch=s(f,-126,-36),ready=s(f,-97,-24);
    float load=s(f,-20,-4.15f),leave=s(f,-9.7f,.48f),press=sq(lin(f,-4.21f,0));
    float draw=s(f,-209,-98)*s(f,-14,-38);
    float tuck=s(f,-178,-105)*s(f,-19,-62);
    float crouch=.077f*draw+.106f*shock+.068f*ready+.221f*load-.21f*press;
    float breath=.008f*sinf(t*3.71f)*s(f,-50,-148);
    State z;
    V hip=v(-2.947f+.059f*draw+.057f*watch+.129f*leave+.112f*press,
            1.027f-crouch+breath,-4.126f+.108f*draw+.031f*shock-.066f*load+.028f*press);
    // Load up over the drive foot. Build to the departure velocity
    // under pressure rather than starting the dive at full speed.
    float u=lin(f,-3.19f,0);
    hip.z-=.143f*s(f,-23.5f,0);
    hip+=v(.084f,.052f,.043f)*smooth(u)+v(4.014f,2.352f,-1.374f)*(3.19f*stepTime*u*u*(u-1));
    z.pelvis={hip,ry(.413f-.258f*leave)*rz(-.196f*load-.084f*press)};
    z.chest={hip,ry(.947f-.103f*draw+.098f*watch-.848f*leave-.191f*shock)*
               rz(-.144f-.09f*draw-.113f*shock-.061f*watch-.417f*load-.179f*press)*rx(-.073f*load+.132f*s(f,-21,-49))};
    z.look=ry(.448f+.283f*tuck+.601f*watch-.94f*leave-.102f*shock)
           *rz(-.078f-.207f*tuck-.039f*shock-.071f*watch+.112f*leave-.055f*press);
    // 03, 2461–2472: as the warning light recedes the chin comes up.
    // Look across the deck, then turn to the approaching end of the bomb.
    float warn=s(f,-167,-132)*s(f,-119,-130);
    float listen=s(f,-131,-118)*s(f,-62,-89);
    float heading=s(f,-148,-117)*s(f,-67,-96);
    z.look=ry(-.397f*heading)*z.look*rz(-.217f*warn+.247f*listen);
    z.ankle[0]={v(-3.235,.135,-4.399),ry(.469)};
    z.ankle[1]={v(-2.629,.135,-3.912),ry(-.239)};
    for(int i=0;i<2;i++){
        float lift=i?.379f*press:.603f*s(f,-7.3f,1.f)+.124f*press;
        V tip=v(.2287f,-.1345f,0);
        auto& foot=z.ankle[i];
        foot.p+=foot.b*(tip-rz(-lift)*tip);
        foot.b=foot.b*rz(-lift);
    }
    // The exterior shot cuts past the actual grab. The close view
    // at 2159–2165 shows the four fingers coming over a horizontal
    // handle. +X is the left glove's thumb and points to the visor.
    // Permit rotation about the bar, keeping the palm and forearm
    // aligned as the elbow carries his weight.
    auto& w=z.wrist[0];
    float brace=s(z.shoulder(0).x,-3.136f,-3.01f);
    z.elbow[0]=v(-.571f-.99f*brace,.141f-.296f*brace,-.491f);
    float letGo=s(f,-56.f,-49.18f);
    float part=s(f,-52.09f,-47.27f);
    z.open[0]=letGo;
    z.guard=-2.249f*s(f,-29.f,-49.f);
    float swivel=.63f;
    for(int k=0;k<9;k++){
        w.b=rx(PI+swivel);
        w.p=grab+w.b*v(0,.0975f,-.0578f-.082f*part);
        auto a=MarkVI::solve(z.shoulder(0),w.p,z.elbow[0],MarkVI::upper,MarkVI::lower);
        V to=a.mid-w.p;
        swivel=.57f*swivel+.43f*atan2f(-to.z,-to.y);
    }
    // Unload the grip, let the elbow drop and then open the arm
    // behind him as the bomb comes alongside.
    float drop=s(f,-49.3f,-25.2f);
    if(drop>0){
        State hanging=z;
        float fan=s(f,-34.f,-13.f);
        auto& h=hanging.wrist[0];
        h.p=z.shoulder(0)+v(-.256f-.184f*fan,-.523f+.194f*fan,.092f-.224f*fan);
        h.b=ry(1.52f)*rz(.21f+.29f*fan)*rx(.33f+.499f*fan);
        hanging.elbow[0]=v(-.89f,-.293f,.61f-.593f*fan);
        settleHand(hanging,0,.26f);
        State pin=z;
        swingArm(z,0,pin,hanging,drop,.068f);
        if(f>-16.21f){
            float arc=s(f,-6.05f,4.61f);
            State back=z;
            back.wrist[0].p=z.shoulder(0)+v(-.183f+.294f*arc,-.387f+.542f*arc,-.276f-.181f*arc);
            back.wrist[0].b=ry(1.02f)*rz(.53f+1.144f*arc)*rx(-.16f);
            back.elbow[0]=v(-.88f,-.44f,-.108f);
            State from=z;
            swingArm(z,0,from,back,s(f,-16.21f,-1.13f));
        }
        settleHand(z,0,.339f+.169f*s(f,-9.18f,-2.f));
    }
    float carry=s(f,-8.36f,3.31f);
    auto& free=z.wrist[1];
    free.p=z.shoulder(1)+v(.243f-.18f*ready+.461f*carry,-.433f-.104f*ready+.47f*carry,
                           -.183f+.299f*ready-.111f*carry);
    free.b=ry(.148f+.53f*(1-ready))*rz(.729f+1.279f*carry)*rx(.237f*load);
    z.elbow[1]=v(-.713,-.936,.376)+v(-.319f,.38f,.316f)*ready;
    z.open[1]=s(f,-34,-9);
    settleHand(z,1,.553f+.074f*(1-ready));
    return z;
}

// Native 03, frames 2597–98. He catches the first tall spine on
// the rear cap and swings below its top. Once the sill clears he can
// use the next row to recover and walk both hands forward.
constexpr float firstHold=8.23f,secondHold=52.34f,unhook=57.42f,regrip=72.06f;
constexpr float leftOff=75.2f,leftOn=92.2f,rightOff=96.f,rightOn=112.f,settled=130.f;
inline bool aftGrip(int i,float f){return i==1&&f<=unhook+6.f;}
inline bool fixedGrip(int i,float f){
    return i==1?((f>=firstHold&&f<=unhook)||(f>=regrip&&f<=rightOff)||f>=rightOn):
                ((f>=secondHold&&f<=leftOff)||f>=leftOn);
}
inline Pose gripPost(int i,float f){
    if(aftGrip(i,f))return Payload::tailSpine(i);
    return f<(i?rightOff+6.f:leftOff+6.f)?Payload::rearSpine(i):Payload::sideSpine(i);
}
// A nonuniform cubic through authored poses. The same tangent is used
// on the way into and out of each key, including the free-arm sweep.
template<class Key,size_t N>
inline V traceStroke(const Key (&keys)[N],float f,V Key::*field){
    int j=0;
    while(j+2<N&&keys[j+1].frame<f)j++;
    const auto &a=keys[std::max(0,j-1)],&b=keys[j],&c=keys[j+1],&d=keys[std::min(int(N)-1,j+2)];
    float h=c.frame-b.frame,x=lin(f,b.frame,c.frame);
    V v0=(c.*field-a.*field)*(h/(c.frame-a.frame));
    V v1=(d.*field-b.*field)*(h/(d.frame-b.frame));
    return MarkVI::mix(b.*field,c.*field,smooth(x))+x*(1-x)*((1-x)*v0-x*v1);
}
// The near arm arrests his sideways dive. The ribs rotate around it
// before the belt follows. Both boots drift past the line of travel.
inline State swingBody(float f){
    struct Swing {float frame; V hip,torso,belt,farLeg,nearLeg;};
    const Swing keys[]={
        {firstHold,{-.985,1.352,1.662},{1.182,-1.45,.384},{1.383,-1.09,.191},{1.23,.108,.373},{1.611,.913,.511}},
        {11.f,{-1.387,1.476,1.109},{.881,-1.605,.452},{1.166,-1.434,.279},{1.13,-.317,.351},{1.463,.669,.429}},
        {14.f,{-1.764,1.433,.519},{.374,-1.746,.346},{.729,-1.689,.258},{.589,-.393,.481},{1.13,.398,.697}},
        {17.f,{-1.872,1.293,.181},{.098,-1.723,.161},{.287,-1.703,.073},{-.067,-.26,.676},{.441,.29,.604}},
        {21.f,{-1.685,1.247,-.077},{-.171,-1.65,.064},{-.131,-1.69,-.117},{-.851,.044,.867},{-.425,.195,.438}},
        {25.7f,{-1.557,1.199,-.159},{-.286,-1.588,-.029},{-.337,-1.593,-.179},{-1.169,.392,.976},{-.819,.122,.312}},
        {31.34f,{-1.601,1.187,-.048},{-.177,-1.548,.047},{-.164,-1.552,-.052},{-.963,.263,.795},{-.499,.355,.597}},
        {37.9f,{-1.678,1.218,.162},{.097,-1.592,.133},{.132,-1.563,.061},{-.317,.102,.461},{.174,.463,.777}},
        {43.f,{-1.438,1.251,.083},{-.047,-1.557,.158},{.083,-1.632,.109},{.059,.147,.473},{.493,.253,.504}},
        {47.57f,{-1.016,1.204,-.184},{-.421,-1.588,.059},{-.216,-1.591,.052},{-.134,.202,.676},{.405,.047,.332}},
        {secondHold,{-.677,1.153,-.412},{-.649,-1.626,-.009},{-.453,-1.592,-.093},{-.354,.142,.469},{.113,-.069,.311}},
        {57.f,{-.686,1.182,-.387},{-.6,-1.627,0},{-.505,-1.589,-.081},{-.592,.172,.512},{-.067,.173,.607}},
        {62.6f,{-.682,1.232,-.238},{-.385,-1.599,.091},{-.401,-1.571,-.021},{-.631,.091,.425},{-.154,.277,.811}},
        {67.8f,{-.552,1.207,-.07},{-.118,-1.519,.047},{-.189,-1.593,.062},{-.493,.012,.317},{-.014,.311,.63}},
        {regrip,{-.432,1.163,.044},{.046,-1.474,.062},{.024,-1.596,.067},{-.208,.092,.424},{.203,.238,.564}},
        {77.f,{-.541,1.199,.034},{.071,-1.438,.053},{.021,-1.57,.053},{-.142,.124,.352},{.231,.136,.495}},
        {83.f,{-.695,1.216,-.169},{-.301,-1.563,.056},{-.268,-1.596,.022},{-.439,.164,.39},{.088,.044,.44}},
        {89.f,{-.687,1.177,-.414},{-.637,-1.597,0},{-.48,-1.593,-.081},{-.59,.17,.512},{-.066,.17,.607}},
        {94.f,{-.68,1.168,-.412},{-.634,-1.621,-.011},{-.453,-1.592,-.093},{-.354,.142,.469},{.113,-.069,.311}},
        {100.f,{-.673,1.213,-.252},{-.412,-1.6,.085},{-.39,-1.564,-.055},{-.556,.112,.47},{-.138,.166,.505}},
        {106.f,{-.552,1.207,-.07},{-.118,-1.519,.047},{-.189,-1.593,.062},{-.493,.012,.317},{-.014,.311,.63}},
        {rightOn,{-.432,1.163,.044},{.046,-1.474,.062},{.024,-1.596,.067},{-.208,.092,.424},{.203,.238,.564}},
        {119.f,{-.491,1.158,.034},{.041,-1.392,.053},{.056,-1.57,.053},{-.113,.129,.352},{.303,.146,.505}},
        {settled,{-.469,1.152,.011},{0,-1.35,.05},{.008,-1.581,.027},{-.133,.076,.379},{.207,.128,.447}}
    };
    auto hip=traceStroke(keys,f,&Swing::hip);
    auto body=traceStroke(keys,f,&Swing::torso);
    auto belt=traceStroke(keys,f,&Swing::belt);
    auto frame=[](V p){return ry(p.x)*rz(p.y)*ry(p.z);};
    // After contact the lower body swings past the centreline.
    float turn=-.248f*s(f,12.35f,22.84f)*s(f,36.64f,24.18f);
    V pin=Payload::rearHold(1);
    hip=pin+ry(turn)*(hip-pin);
    body.x+=turn;belt.x+=turn;
    State z;
    z.pelvis={hip,frame(belt)};
    z.chest={hip+v(.016f,-.019f-.036f*bell(f,18.6f,2.59f),0),frame(body)};
    float sight=.627f-.166f*bell(f,13.73f,3.72f)+.481f*s(f,32.36f,83.25f);
    z.look=ry(body.x*.833f)*rz(body.y+sight)*ry(body.z*.32f-.087f)*rx(-body.z*.367f);
    for(int i=0;i<2;i++){
        float k=2*i-1;
        z.spread[i]=1;
        z.elbow[i]=v(-.463f,.123f,.958f*k);
        if(i){
            z.elbow[i]+=v(-.351f,-.568f,.107f)*s(f,16.7f,8.f);
            float drive=s(f,23.14f,51.63f)*s(f,70.51f,58.f);
            z.elbow[i]+=v(-.735f,-.791f,-.63f)*drive;
        }
        auto p=traceStroke(keys,f,i?&Swing::nearLeg:&Swing::farLeg);
        Basis upper=ry(p.x)*rz(-PI*.5f+p.y)*ry(-.123f*k);
        Basis lower=upper*rz(-p.z);
        z.knee[i]=upper.x;
        z.ankle[i]={z.hip(i)-upper.y*MarkVI::thigh-lower.y*MarkVI::shin,
                    lower*rz(-.576f-.142f*s(f,12,29))*ry(-.112f*k)};
    }
    // Arc about the tooth. The helmet is at the dark end of the
    // charge while the boots continue the path of the leap.
    Pose tooth=Payload::tailSpine(1);
    V a=Payload::rearHold(1), b=tooth*(X*Payload::grasp);
    float swing=s(f,49,32);
    float tilt=(.456f+.255f*bell(f,16.1f,5.71f))*swing;
    Basis rot=rz(tilt);
    V mid=Payload::rearHold(0)-Payload::hold(0);
    V delta=(b-rot*a)*swing+mid*(1.f-swing);
    // Preserve momentum on the pelvis through contact. The hand
    // arrests first, then the belt swings past the end cap.
    delta+=X*.207f*s(f,14.26f,8.14f);
    delta+=v(.054,.053,-.035)*s(f,36,47)*s(f,64,57);
    delta+=Y*.023f*s(f,45,53)*s(f,65,58);
    delta-=mid*s(f,76.8,90.8);
    delta+=v(.122f,.006f,0)*bell(f,81.9f,2.5f);
    MarkVI::transform(z,{delta,rot});
    for(int i=0;i<2;i++){
        float k=2*i-1;
        float pull=s(f,66,87)*s(f,108,95);
        if(i){
            z.elbow[i]+=v(-.335,-.61,-.633)*pull;
            z.elbow[i]+=v(.04,-.956,-.059)*bell(f,47.f,4.114f);
            z.elbow[i]+=v(-.246,-.724,-.03)*bell(f,72.62f,3.87f);
        }
        else z.elbow[i]+=v(-.34,-.533,.054)*s(f,43,52)*s(f,83,74);
        z.wrist[i]=handAt(z,i,gripPost(i,f));
    }
    return z;
}
struct Stroke {float frame;V reach,elbow,forearm,back;};
// The right hand catches the spine closest to the wall. His left arm
// clears the helmet before sweeping down onto the opposite spine.
inline void catchBar(State& z,int i,float f,Pose heading,Pose now){
    float end=i?firstHold:secondHold;
    auto grip=swingBody(end);
    auto key=[&](const State& pose,float at)->Stroke{
        V d=pose.wrist[i].p-pose.shoulder(i);
        return {at,d,face(d,pose.elbow[i]).y,pose.wrist[i].b.y,pose.wrist[i].b.z};
    };
    auto free=brace(toe);
    const auto launch=chargeAt(strokeClock(firstHold));
    MarkVI::transform(free,relative(launch,Pose{}));
    Stroke leave=key(free,0),arrival=key(grip,end);
    const Stroke near[]={
        leave,
        {1.71f,{.192,-.11,-.434},{.258,-.763,.49},{-.08,-.212,.965},{.945,.051,.181}},
        {3.43f,{.204,.038,-.499},{-.129,-.821,.408},{-.189,-.235,.934},{.916,-.168,.215}},
        {5.14f,{.023,-.106,-.537},{-.472,-.631,.43},{-.451,-.121,.85},{.797,-.241,.411}},
        {6.58f,{-.128,-.286,-.436},{-.609,-.557,.588},{-.419,-.186,.889},{.872,-.037,.418}},
        {7.54f,{-.157,-.411,-.413},{-.471,-.544,.689},{-.236,-.266,.932},{.92,.123,.301}},
        arrival
    };
    const Stroke far[]={
        leave,
        {2.98f,{-.248,.153,-.502},{-.754,-.398,-.163},{-.27,-.376,.873},{.865,-.414,.221}},
        {5.2f,{-.139,.431,-.468},{-.971,.042,.092},{-.376,-.715,.5},{.805,-.427,.234}},
        {8.1f,{.112,.569,-.323},{-.886,.371,-.146},{-.616,-.74,.351},{.657,-.302,.68}},
        {10.92f,{.341,.419,-.352},{-.721,.534,-.204},{-.834,-.42,.238},{.416,-.109,.894}},
        {13.45f,{.382,.061,-.533},{-.594,.688,-.392},{-.806,.027,.421},{.442,.114,.881}},
        {16.82f,{.157,-.112,-.581},{-.817,.414,-.488},{-.521,.494,.669},{.721,.21,.574}},
        {21.54f,{-.095,.195,-.546},{-.85,.439,.047},{-.361,.161,.891},{.921,.266,.312}},
        {26.51f,{-.33,.396,-.283},{-.661,.329,.654},{-.039,-.423,.916},{.872,.456,.14}},
        {31.24f,{-.412,.405,-.255},{-.59,.389,.788},{.118,-.37,.928},{.83,.491,.075}},
        {37.22f,{-.264,.336,-.427},{-.704,.482,.447},{-.141,-.174,.932},{.892,.243,.208}},
        {41.68f,{.069,.389,-.418},{-.677,.644,-.503},{-.424,-.136,.867},{.88,.016,.407}},
        {46.55f,{.534,.223,-.321},{-.547,.696,-.382},{-.872,-.267,.341},{.369,-.016,.916}},
        {49.37f,{.427,-.086,-.479},{-.676,.371,-.565},{-.934,.164,.302},{.371,.027,.923}},
        {51.25f,{.318,-.18,-.543},{-.838,-.113,-.49},{-.834,.237,.423},{.389,.068,.888}},
        arrival
    };
    auto sample=[&](V Stroke::*field){return i?traceStroke(near,f,field):traceStroke(far,f,field);};
    V reach=sample(&Stroke::reach);
    if(!i)reach+=v(-.101,.051,-.021)*bell(f,49.45f,.816f)*s(f,end,end-1.3f);
    z.wrist[i].p=z.shoulder(i)+heading.b*reach;
    z.elbow[i]=heading.b*sample(&Stroke::elbow);
    V y=norm3(sample(&Stroke::forearm)),axis=norm3(cross(y,sample(&Stroke::back)));
    z.wrist[i].b=heading.b*Basis{axis,y,cross(axis,y)};
    float stick=s(f,end-(i?2.16f:2.11f),end);
    z.wrist[i]=MarkVI::mix(z.wrist[i],now*grip.wrist[i],stick);
    z.elbow[i]=MarkVI::mix(z.elbow[i],now.b*grip.elbow[i],stick);
    settleHand(z,i,.565f+.269f*s(f,end-1.54f,end));
    z.open[i]=s(f,end,end-(i?1.56f:1.34f));
}
// Once the far side is secure the first hand can reach forward.
inline void changeGrip(State& z,float f){
    auto from=swingBody(unhook),to=swingBody(regrip);
    float u=s(f,unhook+1.34f,regrip-.68f);
    float clear=s(f,unhook+1.03f,unhook+3.61f)*s(f,regrip-3.4f,unhook+4.62f);
    swingArm(z,1,from,to,u,.314f);
    z.wrist[1].p+=MarkVI::mix(v(-.112f,.123f,-.107f),v(.032f,.227f,.02f),u)*clear;
    auto a=MarkVI::mix(from.wrist[1],to.wrist[1],u);
    z.wrist[1]=MarkVI::mix(a,z.wrist[1],s(f,unhook+1.15f,unhook+3.72f)*s(f,regrip-.23f,regrip-3.f));
    z.wrist[1].p+=from.wrist[1].b.z*.123f*s(f,unhook+.74f,unhook+2.f)*s(f,63.f,61.21f);
    z.wrist[1].p-=Z*.224f*s(f,59.36f,61.18f)*s(f,65.69f,62.15f);
    z.open[1]=s(f,unhook,unhook+2.33f)*s(f,regrip,regrip-2.84f);
    settleHand(z,1,.686f);
}
// All reaches leave at least one firm, load-bearing hand on the casing.
inline void advance(State& z,int i,float f,float start,float stop){
    float u=s(f,start+.74f,stop-.73f);
    float clear=s(f,start+.57f,start+3.4f)*s(f,stop-1.01f,stop-4.11f);
    auto from=swingBody(start),to=swingBody(stop);
    auto a=MarkVI::mix(from.wrist[i],to.wrist[i],u);
    swingArm(z,i,from,to,u,.317f);
    z.wrist[i]=MarkVI::mix(a,z.wrist[i],clear);
    z.wrist[i].p+=v(-.136f+.15f*u,.319f,.041f*(2*i-1))*clear;
    z.wrist[i].p+=from.wrist[i].b.z*((2*i-1)*.163f*s(f,start+.37f,start+2.28f)*s(f,start+5.78f,start+2.75f));
    z.wrist[i].p-=Z*((2*i-1)*.187f*s(f,start+2.44f,start+4.77f)*s(f,start+8.51f,start+5.591f));
    z.wrist[i].p+=v(i?-.057f:-.126f,.096f,0)*bell(f,start+3.75f,1.25f)*clear;
    if(i)z.wrist[i].p-=v(.12,-.067,.021)*bell(f,start+4.25f,.87f)*clear;
    z.wrist[i].p+=v(-.123f,-.089f,.023f)*bell(f,stop-3.25f,1.667f)*clear;
    z.open[i]=s(f,start,start+2.33f)*s(f,stop,stop-3.33f);
    settleHand(z,i,.641f+.14f*(1.-clear));
}
inline State ride(float t){
    float f=strokeFrame(t);
    if(f>=settled)return coast(t);
    auto z=swingBody(f);
    if(f<secondHold)catchBar(z,0,f,{},{});
    if(f>unhook&&f<regrip)changeGrip(z,f);
    if(f>leftOff&&f<leftOn)advance(z,0,f,leftOff,leftOn);
    if(f>rightOff&&f<rightOn)advance(z,1,f,rightOff,rightOn);
    if(f>rightOn){
        z=MarkVI::tween(z,coast(t),s(f,rightOn,settled));
        for(int i=0;i<2;i++)z.wrist[i]=graspSpine(z,i);
    }
    return z;
}
// Bend and steering are independent. The loaded boot finishes the
// push while the other leg is already coming up behind the pelvis.
inline void leaveDeck(State& z,int i,const State& from,const State& to,float u){
    auto leg=[&](const State& key){
        V hip=key.hip(i);
        auto l=MarkVI::solve(hip,key.ankle[i].p,key.knee[i],MarkVI::thigh,MarkVI::shin);
        V a=norm3(hip-l.mid),b=norm3(l.mid-l.end),side=norm3(cross(b,a));
        Basis frame{cross(a,side),a,side};
        float bend=acosf(std::clamp(dot(a,b),-1.f,1.f));
        return std::make_pair(frame,bend);
    };
    auto [a,la]=leg(from);
    auto [b,lb]=leg(to);
    float stretch=i?.115f:.085f;
    float whip=u+stretch*(1-u)*(1-expf(-7.8f*u));
    auto pose=ry(.13f*sinf(PI*u))*MarkVI::interpolate(a,b,whip);
    if(i)pose=pose*rz(-.045f*s(u,.426f,.814f)*s(u,1,.846f));
    float angle=la+(.368f-la)*s(u,-.042f,i?.315f:.391f)+(lb-.368f)*s(u,i?.286f:.338f,1);
    angle+=(la-.368f)*s(0,-.042f,i?.315f:.391f)*s(u,.248f,0);
    Basis below=pose*rz(-angle);
    z.knee[i]=pose.x;
    auto boot=[](Basis leg,Basis shoe){
        return Basis{leg.inv(shoe.x),leg.inv(shoe.y),leg.inv(shoe.z)};
    };
    Basis fromBoot=boot(a*rz(-la),from.ankle[i].b),toBoot=boot(b*rz(-lb),to.ankle[i].b);
    z.ankle[i]={z.hip(i)-pose.y*MarkVI::thigh-below.y*MarkVI::shin,
                below*MarkVI::interpolate(fromBoot,toBoot,s(u,0,.872f))};
    if(i&&u<.445f){
        // The toe is the hinge for the last extension, and peels
        // up only once the weight has come off the forefoot.
        V tip=v(.2287f,-.1345f,0);
        float roll=1.09f*(1-expf(-2.42f*u));
        Pose pivot=from.ankle[i];
        pivot.p+=pivot.b*(tip-rz(-roll)*tip);
        pivot.b=pivot.b*rz(-roll);
        float peel=s(u,.114f,.443f);
        z.ankle[i]=MarkVI::mix(pivot,z.ankle[i],peel);
        // Let the sole lift as the leg length is used up. Keep a little
        // bend at full extension instead of hitting a locked knee.
        V reach=z.ankle[i].p-z.hip(i);
        float rest=.909f,travel=.093f;
        float full=length(reach);
        if(full>rest){
            float use=rest+travel*tanhf((full-rest)/travel);
            z.ankle[i].p+=norm3(reach)*(use-full)*s(u,.444f,.331f);
        }
    }
}

inline State launchMan(float t){
    if(t<=toe)return brace(t);
    float f=strokeFrame(t);
    auto now=chargeAt(t);
    if(f>=firstHold){
        auto z=ride(t);
        MarkVI::transform(z,now);
        return z;
    }
    const auto target=chargeAt(strokeClock(firstHold));
    State grip=swingBody(firstHold);
    MarkVI::transform(grip,target);
    auto from=brace(toe);
    float u=sat(f/firstHold);
    constexpr float dt=firstHold*1001.f/30000.f;
    V away=v(5.755f,5.27f,-1.037f);
    V landing=v(5.455f,1.37f,-.849f);
    auto z=MarkVI::tween(from,grip,u);
    z.pelvis.p=MarkVI::mix(from.pelvis.p,grip.pelvis.p,smooth(u))+dt*u*(1-u)*((1-u)*away-u*landing);
    z.chest.p=z.pelvis.p+MarkVI::mix(from.chest.p-from.pelvis.p,grip.chest.p-grip.pelvis.p,u);
    z.chest.b=z.chest.b*rz(-.024f*sinf(PI*u));
    z.pelvis.b=z.pelvis.b*rz(.128f*sinf(PI*u));
    z.look=MarkVI::interpolate(from.look,grip.look,u)*rz(.141f*sinf(PI*u));
    for(int i=0;i<2;i++){
        z.spread[i]=s(u,0,.86f);
        catchBar(z,i,f,target,now);
        leaveDeck(z,i,from,grip,u);
    }
    return z;
}
inline void release(Battle& a,float t){
    if(t<225.51)return;
    auto d=chargeWorld(t);
    // Return to the distant casting once the charge has left the frame.
    warhead(a,d,.24f,.003f,0,t<strokeClock(334.f)?1:0);
    auto z=launchMan(t);
    MarkVI::draw(a,launchBay(),z,length(a.eye-d.p)>91);
    V helm=launchBay()*z.helmet().p;
    float air=s(t,235.39f,237.17f);
    a.light(helm+launchBay().b*v(.641,1.43,-.22),ICE*(1.54+1.28*air),2.21);
    a.light(helm+launchBay().b*v(-.92,.87,1.43),SUN*(1.32+1.21*air),2.19);
    a.light(helm+launchBay().b*v(.21,.29,1.13),ICE*(.42+1.17*air),1.21);
}
}
