// Camera in the falling suit's frame. In Amber Clad closes entirely by
// her own motion in the background. A second operator is aboard the ship.
inline void rescueView(Battle& a,float r,Pose h,const State& z){
    float t=r-Closing::touchdown;
    V body=z.pelvis.p;
    V eye,at;
    float lens,bank;
    float approachLight=s(r,152.58,155.49);
    a.weave=.00171;
    a.skyLight=.416;a.bloom=1.013;
    a.exposure=.657;
    if(r<bow){
        float n=lin(r,change,bow);
        a.exposure=.796;
        V delta=body-v(-18,9,5);
        V along=norm3(delta);
        V side=norm3(cross(along,Y));
        V above=cross(side,along);
        V lift=2.6f*side+above*.317f;
        eye=body+along*(5.91f+2.34f*n)+lift;
        at=eye-(along+side*(.259f-.068f*n)-above*(.114f-.056f*n))*(5.51f+2.34f*n);
        a.focus=length(eye-z.chest.p);
        a.iris=.0034;
        lens=55+8.3*n;
        bank=.666-.153*n;
        a.sc=h*body;a.span=12;
    }else if(r<away){
        // Place the lens just above the visor, travel with the right rail,
        // then let the ship and the sky turn together as Keyes calls the dive.
        const LensMark marks[]={
            {-2.5,{201,.576,.218},{.15,.051,.06},52,.047},
            {-1.863,{143,.531,.231},{.173,.029,.041},51,.034},
            {-1.262,{81,.418,.251},{.188,.001,.027},50,.008},
            {-.695,{36,.236,.297},{.194,-.026,.023},49,-.012},
            {-.281,{14.1,.092,.345},{.112,-.143,.019},49,-.031},
            {-.079,{10.24,.009,.369},{.16,-.269,0},49,-.038},
            {.184,{8.63,-.075,.401},{.19,.313,-.016},49,-.047},
            {1.083,{7.48,-.071,.488},{.152,.391,-.082},48,-.041},
            {2.457,{6.17,-.017,.609},{.078,.388,-.118},45,-.032},
            {3.881,{4.115,.014,.617},{.086,.562,-.152},43,-.044},
            {5.32,{3.47,.019,.504},{.209,.705,-.061},41,-.022},
            {6.741,{4.522,.004,.221},{.127,.577,-.036},44,.016},
            {7.71,{5.81,-.044,-.142},{.19,.456,-.012},47,.037}};
        auto m=moveLens(marks,t);
        V d=ry(m.eye.z)*rz(m.eye.y)*X;
        // Cushion the last centimetres with the mount. The camera itself
        // never penetrates the deck during the landing.
        V base=body+m.point;
        // Let the pelvis shift over the planted foot independently of
        // the sightline. The lens follows the flight and the short skid.
        V offset=(body-path(t))*v(1,0,1);
        base-=offset*s(t,-.38f,-.09f)*s(t,.562f,.112f);
        // Integrate the speed ramp across contact instead of abruptly
        // stopping the dolly at t=0. The deck comes up through the frame.
        constexpr float stop=.073f;
        float k=sat((t+stop)/(2*stop));
        float gliding=std::min(0.f,t+stop)-stop+2*stop*k*(1-k*k*(1-.5f*k));
        float incoming=K::guide(gliding).y-.23f;
        base.y+=(incoming-base.y)*s(t,-.253f,-.061f)*s(t,.281f,.061f);
        at=base;eye=at-d*m.eye.x;
        auto glass=z.helmet()*v(.174,.005,.008);
        float rack=s(t,1.19,3.82);
        a.focus=m.eye.x+(dot(glass-eye,d)-m.eye.x)*rack;
        a.iris=.009f+.015f*s(t,2.88,4.83);
        a.sc=h*body;
        a.span=14;
        lens=m.fov;bank=m.roll;
        a.shake=.012f*pulse(t,.049,.044,.114);
        a.exposure=.454f+.189f*s(r,155.38,157.5);
    }else{
        float d=r-away;
        const LensMark lift[]={
            {-.182,{-239,43,-52},{-75,16,28},67,.232},
            {.318,{-373,91,-103},{-105,14,14},62,.18},
            {1.068,{-659,161,-212},{-131,12,16},55,.102},
            {2.208,{-1218,261,-334},{-93,-4,2},51,.043},
            {3.76,{-2325,314,-567},{77,6,-52},48,-.068}};
        auto m=moveLens(lift,d);
        eye=m.eye;at=m.point;
        lens=m.fov;bank=m.roll;
        a.iris=.36;
        a.focus=length(eye-at);
        a.sc=h*at;a.span=674;
        a.exposure=.409;
    }
    a.frame(h*eye,h*at,lens,bank,h.b.y);
    V hero=h*mix(z.pelvis.p,K::roof,s(t,-.633,.012));
    float deck=s(t,-.3,1.89);
    float halo=1-.22*s(t,1.43,4.96);
    // Bronze re-entry light against cold starlight on the shadow side.
    a.light(hero+h.b*v(26,22,-23),v(1.16,.748,.497)*(3.11f*halo),38);
    a.light(hero+h.b*v(-7,6,11),v(.61,.817,1.21)*(1.13+.519*approachLight-.844*deck),15);
    a.light(hero+h.b*mix(v(-9,2.9,-5.2),v(-6.8,7.5,-3.6),deck),v(1.16,1.019,.839)*(1.37f+1.83f*deck),13);
    // Grazing light from the sunward leading edge above the deck.
    // Each remains fixed in ship space as the camera comes around.
    a.light(hero+h.b*v(3.54,4.4,8.13),v(.618,.816,1.05)*(5.26f*deck),11);
    a.light(hero+h.b*v(-7.61,.823,4.14),v(.728,.846,1.08)*(.974f*deck),11);
    a.light(hero+h.b*v(3,-5,7),v(.217,.351,.757)*.48,8);
    a.light(h*v(121,124,-109),v(.64,.822,1.33)*.911,268);
    if(t>=-.04f&&t<.83f){
        for(int i=0;i<102;i++){
            Rng f(9481+i*717);
            float time=f.f(0,.239),age=t-time;
            if(age<0)continue;
            int side=f.i(2);
            Pose sole=Pose{path(time),stand()}*footing(side);
            // Pick an individual tread pad. A spark detaches from the
            // skid position it actually occupied at the time of release.
            V foot=sole*v((39*f.i(9)-102)*.001f,-.131f,(f.i(2)?1.f:-1.f)*f.f(.014f,.061f));
            V velocity=v(f.f(1.3,7.6),f.f(.19,2.61),f.sym(4.88));
            V tint=EMBERS*s(age,f.f(.134,.439),0)*f.f(.753,2.89);
            a.line(h*(foot+velocity*age),h*(foot+velocity*std::max(0.f,age-.025f)),.0054,tint);
        }
    }
}

