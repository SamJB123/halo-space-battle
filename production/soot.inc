inline void boil(Battle& a,V anchor,V velocity,float elapsed,float size,float duration,int seed,int count){
    if(elapsed<0||elapsed>duration*2.43f)return;
    Rng r(seed);
    for(int j=0;j<count;j++){
        V spread=r.box(v(1,.77,1));
        float av=elapsed/duration-r.f(.011,.26);
        float radius=size*r.f(.341,.811);
        float hot=r.f(.653,1.024);
        if(av<=0)continue;
        V p=anchor+velocity*brakeRun(av*duration,.78*duration)+spread*size*(.26+.92*s(av,0,1.41));
        p.y=std::max(p.y,.54f)+size*av*av*.23f;
        float pressure=s(av,0,.169)*s(av,2.17,1.113);
        float width=radius*(.32f+.99f*s(av,0,.61)+.302f*av);
        if(pressure>.0001){
            float grey=.086f+.068f*av;
            a.fx(12,p,p,width*1.258,v(grey,grey*.927,grey*.827),av*.416f,seed+j,.83*s(av,.053,.462)*pressure);
        }
        if(av<1.f)a.fx(10,p,p,width,v(1.467,.516,.119)*hot,av,seed+716+j,.982*pressure*s(av,1,.71));
    }
}
inline V chimney(float t,int i){
    int j=i==1?1:0;
    if(i==1&&t<wingwall)return nozzlePose(t,1,1)*v(-2.172,1.816,7.318);
    return carried(t,i)*v(.519,1.81,j?3.94:-3.94);
}
inline void stream(Battle& a,float t,int i){
    float when=i?hitMoment(i):focus;
    if(t<=when||t>when+6.732)return;
    float dt=t-when;
    int samples=static_cast<int>(dt/.049f);
    for(int n=std::max(0,samples-41);n<=samples;n++){
        Rng wind(34261+i*234+n*181);
        float time=when+n*.049f;
        float age=t-time;
        V p=i?chimney(time,i):section(time,1)*v(.11,3.351,.16);
        V off=wind.box(v(1.03,.919,1.186));
        float puff=wind.f(.716,1.218);
        float force=s(time,when+6.29f,when+4.272f)*s(age,0,.071)*s(age,2.01,1.217);
        if(force<.001)continue;
        p+=off*(.88+age*2.813)+v(7.42*age,4.237*age+age*age*1.623,age*2.41);
        float width=puff*(1.696f+4.841f*sqrtf(age));
        float lum=.073+.097*age;
        a.fx(12,p,p,width,v(lum,lum*.901,lum*.956),age*.431,n+i*315,.429*force);
        if(age<.713)a.fx(2,p+Y*.247,p,width*.814,v(2.317,.77,.21),age*1.319,n+819,.827*force*s(age,.706,.491));
    }
}
inline void fireball(Battle& a,float t){
    for(int i:{0,2,1}){
        float when=i?hitMoment(i):focus;
        float dt=t-when;
        if(dt<0)continue;
        V source=i?aaContact(i):forehead();
        float size=i?5.4f:11.9f;
        float glare=pulse(dt,.063,.064,.237);
        V warm=v(4.163,1.536,.301);
        if(dt<1.67){
            a.light(source,warm*(glare*2.7),size*2.784f);
            a.glow(source,size*1.486,warm*(glare*1.281));
            a.glow(source,size*.683,v(9.63,6.318,2.714)*glare);
            fragments(a,dt,source,size*.366,.94f+.066f*size,817367+i,i?86:184);
        }
        V vel=i==2?v(15,1.43,9.11):i==1?v(19.7,1.21,-6.122):v(7.94,1.91,1.11);
        boil(a,source,vel,dt,size,i?.723f:.917f,40134+i,11);
        if(!i){
            V core=wing(focus+.116f,0).p;
            float age=dt-.079f;
            float flare=pulse(age,.168,.169,.291);
            a.light(core,warm*(flare*4.72),28);
            a.spark(core,21.26,warm*(flare*1.93));
            boil(a,core,v(15.71,3,0),age,18.26,1.415,4275,16);
            fragments(a,age,core,6.669,2.714,3287,133);
        }
        stream(a,t,i);
        V engine=i?chimney(t,i):section(t,1)*v(0,3.381,0);
        float pulse=.832f+.177f*sinf(t*33.91f);
        a.light(engine,warm*pulse,6.31);
        a.glow(engine,6.94,warm*(pulse*.416));
        if(i==1&&t>=wingwall){
            V leak=nozzlePose(t,1,1)*v(-.981,.617,8.43);
            boil(a,leak,O,t-wingwall,4.08f,1.226,8213,7);
        }
    }
    float dt=t-roofTime();
    if(dt>0){
        Rng r(6174);
        for(int j=0;j<16;j++){
            float age=dt-.0341*j;
            V dir=r.box(v(1.11,.57,.82));
            float size=r.f(1.9,4.14);
            V p=stake+Y*.721f+dir*(1.073+6.71f*s(age,0,1.412));
            p.y=std::max(p.y,.34f)+age*1.147;
            a.fx(12,p,p,size*(.58+.73*age),v(.413,.319,.226),age*.243,9177+j,.67*s(age,0,.23)*s(age,3,.629));
        }
    }
}

