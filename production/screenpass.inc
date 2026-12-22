// One pass across the egress corridor. Both formations fly through the
// same inertial plane. No part of a course is adjusted by the active view.
inline Pose runners(int i,float r){
    const Pose berth=Ventral::launchBay();
    V path=berth.b*Ventral::outward();
    V starboard=norm3(cross(path,berth.b.y));
    V high=cross(starboard,path);
    Basis b={starboard,high,path};
    float t=r-92.43f;
    static const V centre=Ventral::chargeWorld(pilot(92.43f)).p;
    // The leading Seraph breaks up into the plane of the retreat, the
    // other banks down to clear a short burst across its port edge.
    struct Way {V at,velocity;float roll;};
    const Way k[]={
      {{286,61,496},{524,14,168},-.67},
      {{123,-67,647},{497,-11,204},.173},
      {{-211,43,479},{527,-9,158},-.73},
      {{-348,-69,636},{572,16,222},-.284},
      {{-587,69,935},{578,31,311},-.043}};
    auto leg=k[i];
    float base=i==0?.08f:i==1?.47f:1.2f;
    float dt=std::max(0.f,t-base);
    float slope=std::min(dt,1.7f);
    V steer=i==0?v(-18,162,-36):i==1?v(36,-96,-71):v(-11,54+18*i,56);
    V p=centre+b*(leg.at+leg.velocity*t+steer*slope*(dt-.5f*slope));
    V d=b*(leg.velocity+steer*slope);
    float bank=leg.roll+(.28+.071*i)*sinf(t*2.12+i*.8)+s(t,base-.42f,base+.731f)*(i==0?1.72f:i==1?-.83f:.647f);
    return {p,face(d,high)*rx(bank)};
}
inline void runningFight(Battle& a,float r){
    if(r<82||r>113)return;
    for(int j=0;j<5;j++){
        Pose f=runners(j,r);
        bool pilot=j>=2;
        a.craft(pilot?LONGSWORD:SERAPH,f,length(f.p-a.eye)>2387?1:0,pilot?1.41:1.32);
        a.sortie(640+j);
        if(length(f.p-a.eye)<1157){
            a.light(f.p+v(-11,23,-18),ICE*1.2,53);
            a.light(f.p+v(9,-16,9),v(.53,.44,.79)*.8,37);
        }
        if(!pilot)continue;
        int target=j==3?1:0;
        for(int k=0;k<8;k++){
            float when=91.148f+.492f*(j-2)+k*.078f;
            if(r<when-.1f||r>when+1.46)continue;
            V port=swordPort(k+1);
            V start=runners(j,when)*port;
            V local=v(0,(k%2?1:-1)*(14+8*sinf(when*23)),34*cosf(k*2.7));
            bool hit=(k==5&&j<4);
            if(hit)local=Veil::field(Veil::Seraph).first(runners(target,when).b.inv(start-runners(target,when).p),O);
            float speed=1998;
            float reach=when;
            for(int h=0;h<7;h++)reach=when+length(runners(target,reach)*local-start)/speed;
            V end=runners(target,reach)*local;
            V dir=norm3(end-start);
            float flash=r-when;
            float age=r-reach;
            a.shot(start,end+(hit?O:dir*976),orbit(when),speed,1.03,63,EMBERS,2.43);
            V gun=f*port;
            a.flare(gun,7.11,flash,.035,EMBERS,1.32);
            if(hit&&age>0&&age<.51){
                auto foe=runners(target,r);
                a.shield(foe,Veil::Seraph,local,age,.39,1.7);
                a.flare(foe*local,26,age,.063,LILAC,1.34);
                a.eject(foe*local,-dir,.4,.31,54,age,18,722+j,LILAC);
            }
        }
    }
}

