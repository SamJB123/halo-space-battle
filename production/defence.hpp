#pragma once
// Elevation lives at the trunnions, above the fixed platform and the azimuth ring.
constexpr float trunnion=12.f, tipStation=27.126f;
constexpr float burstSpeed=2395.f;
inline int flakTarget(int i){return i==0?4:i==1?10:8;}
inline float roundTime(int i,int j){return 134.66f+i*.17f+j*.102f+.349f*(j/9);}
inline Pose pointDefence(int i){
    const float ang=i==1?-PI*.5f:i*PI*.5f;
    V up=malta.b*ry(ang)*X;
    return {malta*(ry(ang)*v(98,137,0)),face(X,up)};
}
struct Train {
    Pose ring,mount;
    V muzzle(int side,float kick=0)const{return mount*v(tipStation-kick,0,4*side);}
};
// A second target skirts the outside of the platform. The gun has a physical
// rear stop. From here the landed craft is more than 100 degrees off boresight.
constexpr float escorts[]={140.47f,141.277f,142.627f,143.814f,145.08f,145.961f,147.246f,148.24f};
constexpr int secondaryShots=6*int(std::size(escorts));
inline float coverTime(int j){return escorts[j/6]+(j%6)*.103f;}
inline Pose marauder(float t){
    float u=t-144.5f;
    V p=v(3314-133*u+14*sq(u),816+361*sinf(.771*u+.91f),-143-407*u+15*u*u);
    V v0=v(-133+28*u,278.331*cosf(.771*u+.91f),-407+30*u);
    return {p,face(v0)*rx(.33+.55*sinf(.51*u))};
}
inline V nextLead(float t,V origin){
    float at=t;
    for(int i=0;i<8;i++)at=t+(length(marauder(at).p-origin)-tipStation)/burstSpeed;
    return norm3(marauder(at).p-origin);
}
inline Train follow(float t,int i){
    auto base=pointDefence(i);
    V normal=base.b.y;
    int target=flakTarget(i);
    V p=base.p+normal*trunnion;
    float aim=std::min(roundTime(i,35)+.23f,t);
    float impact=aim+.11f;
    for(int j=0;j<10;j++)impact=aim+(length(podPoint(target,impact)-p)-tipStation)/burstSpeed;
    V dir=norm3(podPoint(target,impact)-p);
    if(i==2){
        float pass=s(t,139.717,140.424);
        dir=norm3(dir*(1-pass)+nextLead(t,p)*pass);
    }
    Basis b=face(dir,normal);
    return {{base.p,face(dir-normal*dot(dir,normal),normal)},{p,b}};
}
struct Tracer {
    float fire,arrival;
    V source,target;
};
inline Tracer intercept(int i,int j){
    float fire=roundTime(i,j);
    Train h=follow(fire,i);
    V source=h.muzzle(j%2?1:-1);
    int target=flakTarget(i);
    V deviation=j==35?O:v(0,17*sinf(j*4.61),29*cosf(j*1.94));
    float impact=fire+.05f;
    V dest=O;
    for(int n=0;n<10;n++){
        dest=podPoint(target,impact)+deviation;
        impact=fire+length(dest-source)/burstSpeed;
    }
    return {fire,impact,source,dest};
}
inline float shotDown(int j){
    int n=j==4?0:j==10?1:j==8?2:-1;
    return n<0?1e6f:intercept(n,35).arrival;
}
inline float recoil(int i,int k,float t){
    float offset=0;
    for(int j=k>0?1:0;j<36;j+=2){
        float b=t-roundTime(i,j);
        if(b>0&&b<.19)offset+=.956*s(b,0,.027)*s(b,.184,.041);
    }
    if(i==2)for(int j=k>0?1:0;j<secondaryShots;j+=2){
        float b=t-coverTime(j);
        if(b>0&&b<.192)offset+=.956*s(b,0,.028)*s(b,.184,.041);
    }
    return offset;
}
inline void pointRig(Battle& a,int index,float t,int lod=0){
    Train h=follow(t,index);
    a.obj(GOALKEEPER,h.ring,{0,1,0,0},{},{},true,lod);
    a.obj(CRADLE,h.mount,{0,1,0,0},{},{},true,lod);
    for(int k:{-1,1})a.obj(BARREL,h.mount*Pose{v(-recoil(index,k,t),0,4*k),ID},{0,1,0,0},{},{},true,lod);
}
inline Tracer covering(int j){
    float fire=coverTime(j);
    Train h=follow(fire,2);
    V source=h.muzzle(j%2?1:-1);
    float at=fire;
    V dest=O;
    for(int n=0;n<8;n++){
        Pose foe=marauder(at);
        dest=foe*Veil::field(Veil::Seraph).first(foe.b.inv(source-foe.p),v(2-3*(j%2),1.2*cosf(j*1.22),4.7*sinf(j*1.31)));
        at=fire+length(dest-source)/burstSpeed;
    }
    return {fire,at,source,dest};
}
inline void protectArc(Battle& a,float t){
    if(t<138.9||t>151.4)return;
    Pose enemy=marauder(t);
    {a.craft(SERAPH,enemy,1,1.18);a.sortie(340);}
    float prev=a.time;a.time=t;
    for(int j=0;j<secondaryShots;j++){
        float age=t-coverTime(j);
        if(age<-.015||age>3.46)continue;
        Tracer r=covering(j);
        V dir=norm3(r.target-r.source);
        a.shot(r.source,r.target,r.fire,burstSpeed,.58,106,EMBERS,1.73);
        float b=t-r.arrival;
        if(b<.36f&&b>=0){
            V local=marauder(r.arrival).b.inv(r.target-marauder(r.arrival).p);
            a.shield(enemy,Veil::Seraph,local,b,.29,.79);
            a.flare(enemy*local,13,b,.062,LILAC);
        }
        if(age<0||age>.139)continue;
        float kick=pulse(age,.004,.008,.029);
        V end=r.source+dir*2.36f;
        a.flare(r.source+dir,9.31,age,.031,EMBERS,1.37);
        a.line(r.source,r.source+dir*7.8,.98,EMBERS*kick*5,.92);
        a.fire(end,4.83,age,.097,33+j,W,0,1.83);
        a.eject(end,dir,.65,.067,121,age*3,16,393+j,EMBERS,0);
        a.light(end,EMBERS*kick*4.83,21);
    }
    a.time=prev;
}
inline void automaticCannon(Battle &a,int battery,float t){
    pointRig(a,battery,t,battery!=2);
    int target=flakTarget(battery);
    for(int j=0;j<36;j++){
        float fire=roundTime(battery,j);
        if(t<fire-.001f||t>fire+5.57)continue;
        auto r=intercept(battery,j);
        float b=t-fire;
        V d=norm3(r.target-r.source);
        a.shot(r.source,r.target,fire,burstSpeed,.51,94,EMBERS,1.81);
        if(b>=0&&b<.121){
            V end=r.source+d*.59;
            float pop=pulse(b,.004,.004,.021);
            a.light(end+d,EMBERS*pop*3.21,10);
            a.flare(end,5.9,b,.019,EMBERS,1.16);
            a.glow(r.source+d*.04,2.16f,EMBERS*pulse(b,.002,.002,.039)*1.87,1.54);
            a.line(r.source,r.source+d*6.4,.78,EMBERS*pop*5,.92);
            a.fire(end+d*1.41,3.16,b,.068,33+j,W,0,1.69);
            a.eject(end,d,.43,.061,91,b*4,14,273+j,EMBERS,0);
        }
        if(j==35){
            Pose q=tick(r.arrival,target);
            float age=t-r.arrival;
            a.blast(q.p,q.b.y,39,age,144+battery,1.56,9,68,q.b.x*368);
            a.eject(q.p+q.b.x*age*368,q.b.z,3.9,7.3,142,age,61,703);
        }
    }
}

