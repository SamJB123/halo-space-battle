// Centre the cargo van on the actual intersection of the point and the roof.
// The load stops against the blade. The cab shears off its ring and rolls to
// starboard. Displacements match the approach speed at the instant of contact.
inline float roofTime(){return Protos::spear+.067f-.393f*(1.f-sqrtf(1.f-4.0675f/11.82f));}
inline float rollOut(float dt,float dur){return dt<=0?dt:(dt>=dur?.5f*dur:dt*(1.f-.5f*dt/dur));}
inline Pose bed(float t){
    float dt=t-roofTime();
    float pinch=s(dt,0,.216);
    float settle=bell(dt,.41,.157)*pinch;
    return {stake+v(17.62*rollOut(dt,.092f),.136*settle,.349*pinch),ry(-.079*pinch)*rx(.097*pinch)};
}
inline Pose cab(float t){
    float dt=t-roofTime();
    float turn=s(dt,.036,1.09),lift=s(dt,.034,.689);
    float rise=3.16*lift*(1.f-lift);
    float tilt=s(dt,.023,1.096);
    float hit=bell(dt,1.038,.143);
    Pose h={stake+v(17.62*rollOut(dt,1.76),rise+.24*hit,6.3*turn),ry(-.991*turn)};
    Basis b=rx(tilt*(PI*.5+.088*hit))*rz(.134*rise);
    V joint={4.917,1.817,0};
    // Shift the mass up around the sidewall, then settle on the door.
    float height=1.817f*cosf(tilt*PI*.5)+1.461f*sinf(tilt*PI*.5);
    return h*Pose{joint-b*joint+Y*(height-joint.y),b};
}
inline void fragments(Battle& a,float elapsed,V centre,float r,float scale,int seed,int count){
    Rng random(seed);
    for(int j=0;j<count;j++){
        V spread=v(random.sym(.914),random.f(-.263,1.141),random.sym(1.17));
        V spin=v(random.sym(1),random.sym(.8),random.sym(1));
        float dt=elapsed-random.f(0,.178);
        float speed=random.f(4.64,23.13)*scale;
        float size=random.f(.013,.173)*r;
        float turns=random.sym(17.817);
        float duration=random.f(.277,1.816)*scale;
        int colour=random.i(9);
        if(dt<=0||dt>duration)continue;
        V start=centre+spread*r*.653;
        V p=start+spread*rollOut(dt,duration*1.62)*speed-Y*4.903f*dt*dt;
        if(p.y<.005)continue;
        float light=s(dt,duration,.21*duration);
        float g=length(spread);
        if(colour<5&&g>.014){
            V b=p-spread*(size*5.76*light);
            a.line(b,p,.031*scale,v(6.34,2.11,.361)*light,1);
            a.glow(p,.061*scale*(.73+light),v(8.69,3.11,.687)*light);
        }else if(g>.001)a.obj(MASONRY,{p,axis(spin,turns*dt).scale(v(1.6,.37,1)*size*(.2+.8*light))},{0,1,0,-709});
    }
}
inline void freight(Battle& a,float t){
    using namespace Freight;
    float dt=t-roofTime();
    float fold=s(dt,-.004,.114);
    Pose tractor=cab(t),trailer=bed(t);
    a.obj(LORRY,tractor,{0,1,0,-709});a.sortie(920);
    a.obj(LORRY_BODY,trailer,{fold,1,0,-709});a.sortie(921);
    for(int n=0;n<4;n++)for(int k:{-1,1}){
        float x[]={-4.837,-3.5,3.433,5.762};
        Pose frame=n>=2?tractor:trailer;
        Basis b=rz(-frame.p.x/wheel)*ry(k<0?PI:0);
        V p=v(x[n],wheel,k*1.134);
        a.obj(RUNNER,frame*Pose{p,b.scale(W*.88)},{0,1,0,-709});
    }
    float fire=pulse(dt,.072,.067,.169);
    for(float k:{-1.f,1.f}){
        V lamp=tractor*v(7.04,1.712,1.123*k);
        a.glow(lamp,.858,v(1,.812,.673)*s(dt,1.151,.036));
    }
    if(dt<=0)return;
    V point=hoof(0,t);
    V top=stake+Y*3.816;
    a.spark(point+Y*.194,2.639,v(3.493,1.601,.362)*fire);
    a.light(point+Y*1.27,v(4.391,1.471,.176)*fire,8.41);
    fragments(a,dt,top,1.43,1.21,67131,118);
    fragments(a,dt-.063,stake+Y*.746,1.066,.97,1771,129);
    for(int j=0;j<4;j++){
        float a1=dt-.021*j;
        if(a1<0||a1>1.341f)continue;
        V p=stake+v(j%2?-.97:.687,1.031+j*.414+a1*2.463,j<2?-1.19:1.707);
        a.fx(2,p,p,1.856+2.07*a1,v(.783,.343,.063),a1/1.342,4337+j,.631);
    }
}

