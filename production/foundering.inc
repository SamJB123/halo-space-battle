// In her own frame the two ends coast apart about the line of penetration.
// The secondary explosions move down the ship, eventually reaching the drives.
inline Pose remnant(Pose l,float b,float k){
    float x=std::max(0.f,b-.331f);
    float drift=x*s(x,0,.71);
    Basis turn=rx(drift*k*.039f)*rz(-drift*k*.022f)*ry(drift*k*.025f);
    V shift=v(k*31.6f,-13.7f-4.22f*k,8.36f*k)*drift;
    return l*Pose{cut+shift-turn*cut,turn};
}
inline float flameout(float t){
    // First pressure drop, recovery, two short misfires, dark by the
    // last snare before the Longswords bank into the frame.
    const LensMark p[]={
        {204.5,{1.43}},{204.85,{1.27}},{205.09,{.71}},{205.57,{1.17}},
        {206.11,{.94}},{206.52,{.63}},{207.014,{1.09}},{207.75,{.91}},
        {207.929,{.55}},{207.981,{.12}},{208.094,{.14}},{208.134,{.81}},
        {208.266,{.99}},{208.415,{.39}},{208.467,{.09}},{208.52,{.68}},
        {208.666,{.31}},{208.753,{.109}},{208.823,{.07}},
        {208.876,{.313}},{208.936,{.146}},{209.035,{.014}},{209.14,{0}}};
    float jitter=1+s(t,207.03,208.94)*(.23f*sinf(118*t)+.155f*cosf(t*47.18f));
    return moveLens(p,t).eye.x*jitter;
}
inline void lance(Battle& a,float t,Pose d,Pose l){
    float b=t-lost;
    V from=vent(d),to=l*cut,beam=norm3(to-from);
    if(b<-.57||b>.778)return;
    float burn=s(b,-.53,-.023);
    float ignite=s(b,-.054,-.006);
    float pass=s(b,.008,.101);
    float f=s(b,.696,.437);
    V tint=v(.518,.554,1.69);
    a.glow(from,299,tint*sq(burn)*3.62*f,3.17);
    a.light(from+beam*43,tint*11*burn*f,563);
    a.fx(5,from,{},2200,tint*sq(burn)*f*.63,0,0,0,.015);
    if(ignite<=0)return;
    float p=ignite*f*(.96+.061*sinf(97*b));
    V end=from+(to-from)*ignite+beam*(2389*pass);
    a.line(from,end,49,tint*p*14.2);
    a.line(from,end,23,W*36*p);
    a.line(from,end,132,tint*p*.63);
    a.light(to-beam*151,tint*7.91*p,462);
    a.glow(to,223,tint*p*2.3*pass);
    a.trajectory(from,to,end,1);
}
inline void foundering(Battle& a,float t,Pose l,float drive=-1){
    float b=t-lost;
    if(b<0){ship(a,Cast::Lucky,l,0,drive<0?flameout(t):drive);return;}
    Pose d=flagship(luckyAt),at=deployed(Cast::Lucky,luckyAt);
    V dir=at.b.inv(norm3(at*cut-vent(d)));
    Pose rear=remnant(l,b,-1),front=remnant(l,b,1);
    float radius=19.31+32*s(b,0,.161)+16*s(b,.621,1.16)+21*s(b,1.43,2.31);
    float feed=drive<0?flameout(t):drive;
    for(int side:{-1,1}){
        auto h=side>0?front:rear;
        Q bore=q(cut,radius),normal=q(dir,side);
        auto ix=a.placements.size();
        a.craft(MARATHON,h,0,side<0?feed:0,71,bore,normal,b);
        Cast::identify(a,Cast::Lucky,ix);
        a.obj(CRUISER_FRAME,h,{0,0,b,-8},q(cut,radius*.49),normal,false);
        a.splinters(h,cut,MARATHON,side,b);
    }
    // Radiators and dorsal magazines. The aperture starts on the starboard
    // side, seen in silhouette against the beam, then vents in several places.
    struct Blow {float at;int part;V point;V vent;float size,life;};
    constexpr Blow bleed[]={
        {204.612,-1,{-221,-44,106},{-.59,-.27,.73},81,1.07},
        {204.642,1,{64,64,-113},{.32,.37,-.81},83,1.44},
        {204.923,-1,{-154,-6,98},{-.25,.1,1},62,1.21},
        {205.103,1,{-8,66,109},{-.44,.24,.83},54,1.71},
        {205.432,-1,{-208,-54,89},{.76,-.27,.44},74,.99},
        {205.566,-1,{-238,22,108},{.29,.72,.52},96,1.21},
        {205.711,1,{6,-33,101},{-.84,-.36,.38},72,1.61},
        {206.064,-1,{-139,127,-31},{.26,.89,-.14},58,1.41},
        {206.31,1,{7,79,99},{-.47,.29,.86},71,1.88},
        {206.574,1,{32,19,-111},{.26,-.71,-.52},88,1.64},
        {207.014,-1,{-112,32,-104},{.31,.07,-.96},78,1.83},
        {207.492,-1,{-232,60,-114},{-.47,.19,-.9},92,1.21},
        {207.811,-1,{-359,-41,-137},{-.58,-.51,-.59},65,1.72},
        {208.134,-1,{-390,93,-112},{-.67,.19,-.72},61,1.41},
        {208.453,-1,{-441,83,-109},{-.47,.51,-.73},47,1.29},
        {208.575,-1,{-472,47,-119},{-.09,.16,-.96},31,1.31},
        {208.71,-1,{-484,114,-72},{-.66,.41,-.68},35,1.06},
        {208.942,-1,{-478,14,-91},{-.44,.47,-.51},39,1.14},
        {207.236,-1,{-286,57,122},{-.32,.49,.85},63,1.68},
        {207.612,-1,{-347,-29,132},{-.11,.14,.97},46,1.581},
        {207.899,-1,{-393,-56,132},{-.25,.284,.76},39,1.387},
        {208.139,-1,{-421,48,121},{-.09,.571,.79},42,1.457},
        {208.374,-1,{-456,8,114},{-.56,.16,.81},24,1.186},
        {208.569,-1,{-482,-51,89},{-.89,.32,-.04},13,.873},
        {208.751,-1,{-481,-41,91},{-.916,-.08,.224},12,.916},
        {208.854,-1,{-442,-33,101},{-.24,.209,.913},31,1.24},
        {209.039,-1,{-478,3,107},{-.125,.151,.964},33,1.53},
        {209.142,-1,{-482,-12,90},{-.82,.29,.61},43,1.53},
        // The inboard edge of the starboard vernier shears first, then
        // the fuel line on the other side of it. Coordinates are on the
        // casing surface. The feedback glints with the same timing.
        {208.493,-1,{-502.6,-5,67},{-.58,.67,-.36},8.4,.532},
        {208.773,-1,{-504.9,-17,67},{-.63,.217,-.33},15,.694},
        {208.961,-1,{-485.8,-26,67},{-.75,-.18,-.285},13,.721}};
    float f=luckyExposure(b);
    float arc=s(f,3351,3392)*s(f,3576,3450)*(.971+.124*cosf(.917*f)+.118*sinf(1.476*f));
    if(arc>0)a.light(rear*v(-539,8,104),v(5.681,1.82,.619)*arc,89);
    int seed=3051;
    for(const auto& k:bleed){
        seed+=1043;
        float u=t-k.at;
        if(u<-.04||u>k.life*1.67f)continue;
        auto h=k.part<0?rear:front;
        V p=h*k.point,n=norm3(h.b*k.vent);
        Rng r(seed);
        float s0=k.size;
        float kick=pulse(u,0,.031,.053);
        int seedBurst=seed%761;
        float flame=s(u,0,.113)*s(u,k.life*1.54,k.life*.319);
        float pulseTrain=.774+.096*sinf(16.76*u+seedBurst)+.117*cosf(39.16*u-seedBurst);
        float shut=s(u,k.life*1.358,k.life*.119);
        float edge=s(u,.0,.047);
        V metal=v(1.,.448,.178);
        a.light(p+n*s0*.41,metal*(kick*5.4+flame*1.716*pulseTrain),s0*2.249);
        a.flare(p,s0*.737,u,.058,SUN,.95);
        a.eject(p,n,1.24,s0*.022,225,u,71,seed+3719,v(2.31,1.171,.487));
        if(u<=0)continue;
        // An expanding jet is fed by a breach, not an isolated fireball.
        // Its two ends and the first fragments ride with the ruptured deck.
        float length0=s0*(.35+.74*s(u,.0,.296))*shut;
        V plume=p+n*length0;
        float radius=s0*(.263+.181*flame)*edge;
        a.fx(13,p-n*s0*.097,plume,radius,W*(1.36*pulseTrain),u/k.life*.63,seedBurst,shut*edge,.849*u);
        a.glow(p+n*s0*.25,s0*1.37,metal*.154*flame,3);
        // Thin jets and shreds of incandescent skin breaking away around
        // the pressurised centre. First ignition walks out along the seam.
        for(int i=0;i<8;i++){
            V radial=r.dir();
            float age=u-r.f(.009,.32)*k.life;
            float span=r.f(.481,1.33)*k.life;
            float width=s0*r.f(.124,.32);
            V vent=norm3(n+radial*.982f);
            V at=p+(radial+n*.27f)*s0*.283;
            V speed=vent*r.f(26,73);
            float heat=r.f(.84,2.88);
            if(age<0)continue;
            V centre=at+speed*age;
            float time=age/span;
            float spread=width*(.881+.43*time)*s(time,0,.069);
            if(time<1.468){
                V start=centre-speed*std::min(age,.31f);
                V end=centre+vent*(spread*(.45+time));
                float pressure=s(time,1.468,.39)*s(time,0,.06);
                a.fx(13,start,end,spread,v(1.1,.91,.814)*heat,time,seedBurst+i*37,pressure,age*1.94);
            }
            if(i%3==1)a.eject(at,n,.874,.187,199,age,33,seed+i*41,SUN*.796);
        }
    }
    // Exposed bright decks and the much slower peeling of the armour.
    for(int i=0;i<124;i++){
        Rng r(119663+i*895);int side=i%2?1:-1;
        float start=r.f(.063,2.514);
        float age=b-start;
        if(age<0||age>4.1)continue;
        auto h=side>0?front:rear;
        V rim=rx(r.f(0,tau))*Y;
        V anchor=cut+v(r.f(21,99)*side,0,0)+rim*r.f(62,132);
        V toss=(rim*.576+r.dir()*.63f)*r.f(47,129);
        V p=h*(anchor+toss*age);
        float f=r.f(2.36,14.3);
        V size=v(r.f(1,2.5),r.f(.063,.31),r.f(.31,1.58))*f;
        Basis spin=h.b*axis(r.dir(),r.sym(3.69)*age);
        a.obj(DEBRIS,{p,spin.scale(size)},{},{},{},false);
        a.glow(p,f*1.41,EMBERS*r.f(.047,.59)*s(age,1.41,.03),2.72);
    }
    // The secondary nozzle is backlit by the last fuel-line explosion.
    float kick=pulse(t,208.84,.36,.61);
    if(kick>.0001)a.light(rear*v(-603,37,-157),v(2.87,1.143,.547)*kick,188);
}



