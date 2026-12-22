// At first the puncture is the only path out. Pressure then finds
// individual hangar doors on the underside of the ship. The shell itself
// holds until the transverse webs go. Every subsequent plume is anchored
// to a visible section and detaches with its velocity.
inline void ventBattle(Battle& a,float r,Pose h){
    float u=r-venting,k=r-collapse;
    if(u<-.043f)return;
    V outlet=h*Daylight::wound;
    V along=h.b*(-Daylight::cutAxis());
    float head=s(u,.0f,.21f)*s(u,3.68f,1.93f);
    a.flare(outlet,187,u,.09,LILAC,1.28f);
    a.glow(outlet,372,ICE*head*.49);
    a.light(outlet+along*167,v(1.37,.61,.28)*head*8.72,733);
    for(int j=0;j<9;j++){
        Rng rand(1561+j*41771);
        float age=u-j*.119f;
        float span=rand.f(1.14,1.84);
        float size=rand.f(66,135);
        V stream=norm3(along+rand.dir()*.37);
        float meters=age*rand.f(76,176);
        V p=outlet+stream*meters;
        a.fire(p,size,age,span,4666+j,j<3?v(.62,.72,1.17):v(1.1,.93,.61),j<3,1.251f);
    }
    a.eject(outlet,along,.521f,4.73f,277.f,u,129,34076,EMBERS,0);
    struct Fail{float when;V site,dir;float radius,hold;};
    constexpr Fail ports[]={
        {.302,{-732,-399,194},{-.2,-1,.26},116,2.16},
        {.379,{-901,-409,106},{-.4,-1,.11},183,2.36},
        {.461,{-664,-301,-342},{0,-1,-.51},124,2.11},
        {.697,{-974,-387,-276},{-.2,-1,-.18},104,1.848},
        {.884,{-455,-281,-148},{.11,-1,-.26},94,2.86},
        {1.068,{-1093,-171,-780},{-.41,-.1,-1},134,2.53},
        {1.164,{-719,-165,-819},{.21,-.26,-1},146,2.34},
        {1.218,{-373,-87,-537},{.64,-.14,-.99},138,2.86},
        {1.374,{-587,-233,-321},{.23,-.63,-.93},218,2.191},
        {1.521,{-1217,-188,-695},{-.57,-.38,-.86},138,2.77},
        {1.641,{-1251,12,986},{.13,-.3,.87},185,2.46},
        {1.765,{-658,449,-116},{.37,1,.16},141,3.76},
        {1.922,{-1183,-269,426},{.29,-.69,.751},200,2.31},
        {2.02,{-392,-129,-502},{.68,-.369,-.8},117,1.84},
        {2.311,{-1427,-78,-739},{-.72,-.135,-.83},227,3.37},
        {2.413,{-1463,147,586},{-.61,.174,1},173,3.01},
        {2.754,{-214,-148,133},{.686,-1,.08},143,3.19},
        {2.811,{-584,37,-851},{.13,.21,-1},256,3.49},
        {3.092,{-141,-103,-352},{.615,-.399,-.689},166,3.8},
        {3.491,{-1691,-239,-55},{-.23,-.71,-.37},96,3.83},
        {3.574,{-1941,-167,55},{-.26,-.88,-.2},134,3.21},
        {3.937,{-2111,-99,-131},{-.41,-.86,-.51},157,3.61},
        {4.311,{206,64,-438},{.35,-.4,-1},129,2.74},
        {4.82,{523,31,-297},{.49,-.23,-.78},71,2.63}};
    int ix=0;
    for(auto g:ports){
        float age=u-g.when;
        int seed=22717+787*ix++;
        if(age<-.052f)continue;
        int segment=Riven::which(g.site);
        auto rem=h*arc(segment,k);
        V p=rem*g.site;
        V normal=norm3(rem.b*g.dir);
        a.blast(p,normal,g.radius,age,seed,g.hold,5,54);
        a.glow(p,g.radius*.968f,v(1.7,.466,.149)*s(age,7.1f,.23f)*s(age,0,.153),2);
    }
    V epicentre=h*(Crucible::gate()*Crucible::focus);
    V charge=h*v(-716,-149,0);
    float light=pulse(r,collapse,.041,.177);
    a.light(epicentre+along*313,W*24*light,2954);
    a.fx(5,epicentre,{},5516,W*(1.14f*light),0,0,0,.013f);
    if(k<-.061)return;
    // A blue-white detonation appears through the first vent. The
    // engine rooms flash orange behind it, moving aft under the skin.
    V breach=h*v(-821,-331,716);
    V core=v(.709,.743,1.f);
    a.flare(breach,759,k,.139,core,2.793);
    a.glow(breach,2188,core*light*.61);
    a.light(breach,core*light*12,2761);
    a.flare(outlet,471,k,.23,SUN,2.46);
    a.blast(charge,along,494,k,9122,3.78f,11,143);
    for(int i=0;i<41;i++){
        Rng f(61240+i*3889);
        float age=k-f.f(0,i<16?.298f:2.417f);
        if(age<0)continue;
        V where=v(f.f(-1382,-317),f.f(-199,211),f.sym(516));
        V radial=norm3(where-v(-842,0,0)+f.dir()*197);
        V dir=norm3(radial+f.dir()*.799f);
        V gas=h*(where+dir*age*f.f(113,231));
        float life=f.f(1.81,4.1);
        float extent=f.f(115,261);
        a.fire(gas,extent,age,life,719+i,v(1.13,.915,.753),0,f.f(.89,1.49));
        a.fire(gas+dir*3.11,extent*.611f,age,life*.318f,644+i,core,1,2.193f);
    }
    // A runaway chain through the exposed plant. Breaches on opposite
    // sides are successive events. By the time the stern blows the first
    // ejected gas has already expanded into a spray of white fragments.
    for(int i=0;i<188;i++){
        Rng f(61901+i*63893);
        float theta=2.39996f*i+f.sym(.717f);
        float from=f.f(-1,1);
        float u0=std::max(0.f,-.09f+sq(from)*1.83f+f.f(.08,2.38));
        float age=k-u0;
        if(age<0)continue;
        V wall=rx(theta)*Z;
        V point=v(-833+from*931,47,0)+wall*v(0,344,886)*f.f(.677,1.083);
        V outward=norm3(wall+f.dir()*.541f+v(from*.21f,0,0));
        int segment=Riven::which(point);
        Pose part=h*arc(segment,k);
        V centre=part*(point+outward*(age*f.f(17,97)));
        float duration=f.f(1.75,4.77);
        float p=age/duration;
        float radius=f.f(42,266)*powf(sat(p*2.3f),.516f);
        float fade=s(age,0,.139)*s(p,1.41,.371);
        if(p>1.41)continue;
        float heat=f.f(.31,1.14);
        a.fx(10,centre,{},radius,v(1.173,.942,.829)*heat,p,1837+i,fade);
        V fromSite=part*point;
        V thread=part.b*norm3(v(f.sym(1),f.sym(1),.36f))*f.f(61,156);
        for(int j=0;j<6;j++){
            float offset=j/6.f;
            V drift=fromSite+(centre-fromSite)*offset+thread*offset+f.dir()*f.f(14,73);
            a.fx(10,drift,{},radius*f.f(.118,.47),v(1.13,.783,.489)*heat*1.07,p*.97f,331+i*7+j,fade);
            a.line(drift,drift+thread*.49f,2.23f,v(1.45f,.63,.278)*fade*heat,.81);
        }
        a.glow(centre,radius*1.91f,v(1.26,.723,.451)*fade*heat*(.619*s(p,.92,.023)+.054));
        if(i%4==0)a.eject(centre,part.b*outward,.861,4.36,292,age,41,861+i,v(1.33,.96,.76),0);
        if(i%7==0)a.flare(centre,128,age,.091,SUN,.654);
    }
    // The engine feed and dorsal gallery don't all vent on the
    // circumference. Run a separate failure along the exposed decks.
    for(int i=0;i<136;i++){
        Rng f(7171+i*1551);
        float reach=f.f(-1091,863);
        float age=k-.11f-f.f(.06,1.281)-.84f*sq(reach*.001f);
        if(age<=0)continue;
        V point=v(-733+reach,-81+f.sym(203),f.f(422,878));
        V end=v(-43+f.sym(92),-63+f.sym(107),f.f(81,172));
        V centre=h*(point+age*end);
        float p=age/f.f(1.25,3.78);
        float r=f.f(29,171)*s(age,-.084,.54);
        float fade=s(age,0,.146)*s(p,1.4,.33)*f.f(.7,1.41);
        a.fx(10,centre,{},r,v(1.21,.96,.815),p,617+i,fade);
        a.glow(centre,1.6f*r,W*fade*.381);
        for(int j=0;j<19;j++){
            V spin=f.dir();
            float roll=f.sym(2.3f);
            V base=point+f.dir()*f.f(11,83);
            V speed=end+f.dir()*f.f(51,338);
            if(i==17&&j==2)speed+=Z*68; // peel off the pressure web before the frigate goes under
            V p=h*(base+speed*age);
            float size=f.f(1.61,9.76);
            float heat=fade*f.f(.19,3.9);
            if(j<4){
                a.obj(DEBRIS,{p,h.b*axis(spin,roll*age)*rx(i+k*.311f).scale(v(1.41,.23,.66)*size)},{},{},{},false);
                a.sortie(-1000-4*i-j);
            }
            a.glow(p,size*1.19f,W*heat,2.91);
            a.line(p,p-h.b*speed*.036f,size*.491f,v(2.68,1.57,.706)*heat,.77);
        }
    }
    for(int i=0;i<646;i++){
        Rng f(3511+29354*i);
        float age=k-f.f(-.214,1.49);
        if(age<0)continue;
        V dir=f.dir();
        V size=v(f.f(5,12),f.f(.27,2.33),f.f(1.6,8))*f.f(.19,3.1);
        V base=v(-754,0,0)+dir*v(551,269,621);
        V velocity=norm3(dir+f.dir()*.281f)*f.f(115,442);
        if(i==11||i==426)velocity+=Z*89; // port hangar sill, same outward impulse
        V p=h*(base+velocity*age);
        Basis spin=h.b*axis(f.dir(),age*f.sym(1.56)+i*.116);
        a.obj(DEBRIS,{p,spin.scale(size)},{0,0,age,-2},{},{},false);
        a.sortie(-2000-i);
        float ember=f.f(.03f,.75f)*s(age,4.65,.01);
        if(ember>.01){
            a.glow(p,size.x*1.53f,EMBERS*ember,2.07);
            a.line(p,p-h.b*velocity*.092,size.z*.12,EMBERS*ember*2.91,.833);
        }
    }
}

