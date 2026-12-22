constexpr V stake={-25.114f,0,-15.331f};
inline Pose bull(float t){
    float p=s(t,8.144f,17.481f);
    float brace=s(t,16.05f,17.206f);
    float kneel=pulse(t,Protos::spear+.087f,.287f,.41f);
    float recoil=pulse(t,Protos::flow+.096f,.146,.309);
    float weight=sinf((t-8.11f)*3.571)*4.f*p*(1-p);
    float aim=.72f*(1.f-s(t,10.5,16.361));
    V root=v(7.09-5.31*p+1.06*recoil,33.767+.72*weight-.462*brace-.931*kneel+.55*recoil,
            -85.46+87.218*p+.187*sinf(t*2.69));
    return {root,ry(PI+aim+.023f*sinf(t*.845f))*rz(.044*weight-.056*kneel+.105*recoil-.067*s(t,17.71,19.96))*rx(.031*weight-.021*kneel)};
}
inline V hoof(int i,float t){
    using namespace Protos;
    float sign=i%2?-1:1;
    V d=v(i<2?25.12f:-25.02f,0,sign*17.48);
    auto fixed=[&](float when){
        Pose h=bull(when);
        return (h*d)*v(1,0,1);
    };
    float first[]={8.176,9.201,9.322,8.232};
    float period=2.12f;
    V hold=fixed(8);
    for(int n=0;n<5;n++){
        float from=first[i]+period*n;
        if(t<from)return hold;
        bool strike=i==0&&n==3;
        float until=strike?spear+.067f:from+1.09f;
        V goal=strike?stake:fixed(until+.53f);
        if(i==0&&n>=3)goal=stake;
        float u=lin(t,from,until);
        if(strike){
            float v=s(t,from,from+1.149f);
            float elevated=s(t,from,from+1.036f);
            float drop=lin(t,spear-.326f,spear+.067f);
            return mix(hold,goal,v)+Y*(11.82f*elevated*(1.-drop*drop));
        }
        if(u<1.f){
            float up=sinf(PI*u);
            return mix(hold,goal,smooth(u))+Y*up*up*(i<2?6.77f:4.86f);
        }
        hold=goal;
    }
    return hold;
}
struct Limb{ Pose upper,tibia; V socket,heel; float error; };
inline Limb plant(Pose body,int i,float t){
    using namespace Protos;
    float side=i%2?-1:1;
    V hip=body*v(i<2?9.f:-9.f,-1,12.91f*side);
    V goal=hoof(i,t);
    V bend=Y*1.251f+body.b.z*side*.1052f+body.b.x*(i<2?.086f:-.121f);
    auto leg=MarkVI::solve(hip,goal,bend,femur,tarsus);
    return {{hip,face(leg.mid-hip,body.b.z*side)},{leg.mid,face(leg.end-leg.mid,body.b.z*side)},hip,leg.end,leg.error};
}
inline Pose projector(float t){
    Pose h=bull(t);
    V p=h*Protos::origin;
    V goal=forehead();
    V survey=h.b*norm3(v(.96,-.35,.136));
    V forward=mix(survey,norm3(goal-p),s(t,16.836,19.763));
    return {p,face(forward,h.b.y)};
}
inline float aaFlight(int i){return i==1?.207f:.242f;}
inline float hitMoment(int i){return i==1?port:starboard;}
inline V duct(int i){return v(1.34,1.61,i==1?5.163f:-5.163f);}
inline V fireControl(int i,float t){
    float end=hitMoment(i);
    float u=std::min(t+aaFlight(i),end+.51f);
    float scatter=s(u,end-.009f,end-.152f);
    V drift=i==1?v(2.41,8.94,-13.11):v(-4.63,13.47,12.313);
    drift.y+=.973*sinf(t*21);
    return wing(u,i)*duct(i)+drift*scatter;
}
inline Pose aa(float t){
    Pose h=bull(t);
    V p=h*Protos::crown;
    V a=norm3(fireControl(2,t)-p),b=norm3(fireControl(1,t)-p);
    float pivot=s(t,22.512f,23.542f);
    float theta=acosf(std::clamp(dot(a,b),-.99999f,.99999f));
    V sweep=theta>.0001?(a*sinf((1-pivot)*theta)+b*sinf(pivot*theta))/sinf(theta):a;
    V d=norm3(mix(h.b.x,sweep,s(t,19.743,21.74)));
    return {p,face(d)};
}
inline V aaMuzzle(int j){return Protos::pupil+Z*(j%2?-.476f:.476f);}
inline V breakSurface(int i){
    float when=hitMoment(i)-aaFlight(i);
    auto gun=aa(when);
    int j=i==1?1:0;
    V source=gun*aaMuzzle(0),target=fireControl(i,when);
    Pose pod=wing(hitMoment(i),i)*D77::pan(j,rotor(hitMoment(i),i,j));
    D77::Dropship h("Duct");h.pod(j);
    Sight::Query geometry(h);
    float end=1.1f;
    int tri=geometry.first(pod.b.inv(source-pod.p),pod.b.inv(target-source),end);
    assert(tri>=0);
    return mix(source,target,end);
}
inline V aaContact(int i){
    static const V cuts[]={O,breakSurface(1),breakSurface(2)};
    return cuts[i];
}
inline void turretFire(Battle& a,float t){
    for(int i:{2,1}){
        float den=aaFlight(i);
        for(int j=0;j<6;j++){
            float when=hitMoment(i)-den-j*(i==1?.114f:.129f);
            float dt=t-when;
            if(dt<0||dt>1.52f)continue;
            Pose gun=aa(when);
            V tip=aaMuzzle(j);
            V source=gun*tip,target=j?fireControl(i,when):aaContact(i);
            V f=norm3(target-source);
            float step=dt/den;
            V head=mix(source,target,step);
            V tail=head-f*std::min(18.f,length(head-source));
            V pigment=v(5.736,.157,.073);
            float flash=pulse(dt,.031,.036,.061);
            V emit=aa(t)*tip;
            a.spark(emit,2.911,pigment*(flash*1.624));
            if(flash>.034)a.light(emit+f*.194,pigment*flash*.47,4.46);
            if(j==0&&step>=1)continue;
            float burn=s(dt,1.51,1.17);
            a.line(head,tail,1.464,pigment*(burn*.661),1);
            a.line(head,tail,.449,v(6.918,2.251,2.168)*burn,1);
            a.glow(head,1.857,pigment*burn*.619);
        }
    }
}
inline void walker(Battle& a,float t){
    Pose h=bull(t);
    a.obj(BEETLE,h);a.sortie(880);
    for(int i=0;i<4;i++){
        auto leg=plant(h,i,t);
        a.obj(LEG,leg.upper);a.sortie(881+i);
        a.obj(FOOT,leg.tibia);a.sortie(885+i);
    }
    Pose lens=projector(t);
    float core=s(t,17.946,19.863)*s(t,22.442,21.907);
    a.obj(MANDIBLE,lens,{core,1,0,-709});a.sortie(889);
    V p=lens*Protos::crystal;
    V haze=v(.127,2.752,2.42);
    a.spark(p,1.611+core*4.26,haze*(core*1.971+.131));
    a.light(p+lens.b.x*.41,haze*core*1.92,9);
    a.obj(TURRET,aa(t));a.sortie(890);
}

