#pragma once
// A running fight crosses between the second carrier and Cairo. The nearer
// pair carries the eye from the shield downbeat to the Earth-facing gantry.
namespace Interdict {
inline V rail(float t){
    const LensMark flight[]={
        {206.5,{-5407,-2479,2476}},{210.4,{-4177,-2186,5598}},
        {212.58,{-3031,-1648,6804}},{214.18,{-2113,-1321,7709}},
        {215.4,{-1398,-1148,7636}},{216.73,{-587,-966,7066}},
        {218.1,{355,-767,6338}},{219.64,{1431,-653,5932}},
        {221.2,{2232,-55,5969}},{223.7,{3092,1109,6891}},
        {231.5,{5841,4961,12477}}};
    if(t<flight[0].t)
        return flight[0].eye+(flight[1].eye-flight[0].eye)*((t-flight[0].t)/(flight[1].t-flight[0].t));
    if(t>flight[10].t)
        return flight[10].eye+(flight[10].eye-flight[9].eye)*((t-flight[10].t)/(flight[10].t-flight[9].t));
    return moveLens(flight,t).eye;
}
inline V position(int id,float t){
    bool pursuer=id%2;
    int pair=id/2;
    float h=t+(pair==1?1.34f:pair==2?-.23f:0);
    V offset=pair==0?O:pair==1?v(415,513,824):v(281,-573,-514);
    V p=rail(h-(pursuer?.52f:0.f));
    if(pursuer){
        p+=v(44,-39,-87)+v(41,116,103)*s(h,216,218);
        float u=s(h,218.19,221.59);
        p+=v(176,418,-1137)*u;
    }else{
        p.y+=37*sinf(2.17f*h+pair*2.18f);
        p.z+=61*cosf(1.5f*h+pair*1.078f);
    }
    return offset+p;
}
inline Pose at(int id,float t){
    V p=position(id,t);
    V v0=position(id,t+.014f)-position(id,t-.014f);
    float bank=.24f+.55f*sinf(t*1.4f+id*.724f);
    if(id%2)bank+=-1.13f*bell(t,215.14f,.96f)+1.39f*bell(t,219.3f,.77f);
    else bank+=1.81f*s(t,214.24f,216.04f);
    return {p,face(v0)*rx(bank)};
}
inline float finish(int pair){return pair==0?218.171f:pair==1?220.48f:213.48f;}
inline V lossAt(int i,float t){
    float h=finish(i);
    return position(2*i,h)+(position(2*i,h+.01f)-position(2*i,h-.01f))*(50*(t-h));
}
void pulseBatteries(Battle& a,float t){
    for(int i=0;i<3;i++){
        for(int j=0;j<4;j++){
            float start=209.96f+i*.614f+j*.147f;
            float b=t-start;
            if(b<-.267f||b>3.27f)continue;
            V port=Plasma::bore(2-i,-1);
            V from=flagship(start)*port;
            V tip=flagship(t)*port;
            int id=i==2?1:5;
            V aim=position(id,start);
            V drift=v(59*sinf(4.37*j),106*cosf(j*2.72+i),17);
            for(int n=0;n<10;n++)aim=position(id,start+length(from-aim)/3380)+drift;
            V direction=norm3(aim-from);
            float energy=s(b,-.223,-.017)*s(b,.11,.029);
            a.glow(tip,181,LILAC*.43*energy);
            a.flare(tip,95,b,.066,LILAC,1.36);
            if(energy>.08)a.light(tip-flagship(t).b.z*31,LILAC*energy*1.9,233);
            a.shot(from,aim+direction*2894,start,3380,5.1,268,LILAC,1.76);
        }
    }
}
void cross(Battle& a,float t){
    pulseBatteries(a,t);
    if(t<206.5||t>229)return;
    for(int i=0;i<6;i++){
        int pair=i/2;
        float death=finish(pair),age=t-death;
        Pose h=at(i,t);
        if(i%2||age<0){
            float dist=length(h.p-a.eye);
            {a.craft(i%2?LONGSWORD:SERAPH,h,dist<1304?0:1,(i%2?1.67:1.84)+.14*cosf(6.93*t));a.sortie(600+i);}
            if(dist<2700){
                a.light(h.p+v(-8,-3,-19),ICE*.51,35);
                a.light(h.p+v(6,14,9),ICE*.62,24);
            }
        }
        if(i%2)continue;
        if(age>-.03&&age<4.92){
            V p=lossAt(pair,t);
            V d=at(i,death).b.x;
            a.blast(p,-d,36,age,521+i,1.08,6,56);
            a.eject(p,-d,2.76,2.4,174,age,115,269+i,EMBERS);
            a.shake+=.0038*pulse(age,.036,.047,.25);
        }
        int n=pair==0?3:3;
        for(int group=0;group<n;group++)for(int j=0;j<10;j++){
            float u=death-(n-1-group)*(pair?.932:1.159)-.057f*(9-j);
            if(t<u-.63||t>u+.58)continue;
            int side=j%2?1:-1;
            V miss=(group==n-1&&j>=8)?O:v(5,22*sinf(1.66f*j+5),24*cosf(3.9f*j-1));
            V target=position(i,u)+miss;
            float fire=u;
            for(int k=0;k<6;k++)fire=u-length(at(i+1,fire)*v(24.16,-1.21,3.62*side)-target)/1921;
            Pose p=at(i+1,fire);
            V tube=p*v(24.16,-1.21,3.62*side);
            V axis=norm3(target-tube);
            if(dot(axis,p.b.x)<.72&&group<n-1)continue;
            float b=t-fire;
            float weight=s(length(a.eye-tube),370,2484);
            a.shot(tube,target+axis*(length_squared(miss)>1?761:0),fire,1921,.341+1.023*weight,42+62*weight,SUN*.48+EMBERS*.39,2.4);
            V now=at(i+1,t)*v(24.16,-1.21,3.62*side);
            a.flare(now,5.6+14*weight,b,.027,EMBERS,1.19);
            if(b>=0&&b<.081)a.light(now+axis*1.91,EMBERS*pulse(b,.012,.024,.031)*1.81,12);
        }
    }
}
}

