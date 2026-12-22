#pragma once
// Timing shared by the boarding and departure views. Several of the
// peripheral Ticks reached their berths late. They must still complete
// their cuts before breaking away from the station.
namespace Grapple {
inline float clock(int j,float age){
    float span=unlatch(j)+70.56f-capture(j);
    return age+std::max(0.f,age-.16f)*(std::max(1.f,3.21f/(span-.411f))-1);
}
inline Pose berth(int j){return {stationFor(j).p+datum(j),face(-X)};}
inline V wall(int j){return berth(j)*edge(j,O);}
inline Pose tool(int j,Pose pod,float age,float leaving){
    float retract=s(leaving,-.039f,.422f);
    return pod*Pose{X*(cutterX(age)+(nested-head)*retract),rx(angle(clock(j,age)))};
}
inline V impact(int j,int k,float elapsed){
    V a=rx(angle(elapsed))*electrode(k);
    return berth(j)*edge(j,a);
}
inline void swarf(Battle& a,int j,int k,float age,float elapsed){
    // Birth coordinates are evaluated at the time of release, never
    // dragged around the shell with the next position of the torch.
    int latest=std::min(int(elapsed*73),int(73*(complete+.04f)));
    for(int n=std::max(14,latest-57);n<=latest;n++){
        Rng h(947*(n+1)+797*j+2111*k);
        float birth=(n+h.f())/73;
        float b=age-(.16f+(birth-.16f)/(clock(j,1.16f)-.16f));
        float life=h.f(.118,.631);
        if(b<0||b>life||birth>complete+.032f)continue;
        V source=impact(j,k,birth);
        V radial=face(-X)*rx(angle(birth))*rx(k*tau/3)*Y;
        V tangent=cross(radial,X);
        float size=h.f(.022,.065),velocity=h.f(5,24);
        V dir=norm3(radial*h.f(.32,1.3)+tangent*h.sym(1.11f)+X*h.f(.049,.53));
        V p=source+dir*velocity*b;
        float fade=1.f-b/life;
        V tint=v(5.77,1.57,.24)+W*(1.49f*fade*fade);
        if(n%9==0)tint=ICE*4;
        a.line(p,p-dir*velocity*std::min(b,h.f(.009,.043)),size,tint*fade*fade*2.27f,1);
        a.glow(p,size*3.7f,tint*(.4f*fade),1.47f);
    }
}
inline void engage(Battle& a,int j,Pose pod,float age,int lod){
    bool close=length_squared(a.eye-pod.p)<sq(510.f);
    float leaving=age-(unlatch(j)+70.56f-capture(j));
    auto motor=tool(j,pod,age,leaving);
    int detail=close?0:1;
    a.obj(COLLAR,motor,{0,1,0,-709},{},{},true,detail);
    if(age<-.71f||leaving>.463f||!survived(j))return;
    float elapsed=clock(j,age);
    const Pose site=berth(j);
    float gap=s(leaving,-.096f,.337f);
    // Independent slides stay seated through the shock absorber's rebound.
    for(int k=0;k<3;k++){
        V rim=tine(k);
        float probe=anchorX(j,k,age);
        probe+=(28.6f-probe)*gap;
        a.obj(STING,pod*Pose{rim+X*probe,rx(clocking(k))},{0,1,0,-709},{},{},true,detail);
        V tip=site*edge(j,rim);
        if(age>=0&&age<.58f){
            a.flare(tip+X*.119f,close?3.97f:6.81f,age,.063f,ICE,.776);
            if(close){
                a.light(tip+X*.82,ICE*1.53f*expf(-age*14),3.68);
                a.eject(tip,X+site.b*norm3(rim),.984,.071,28,age*1.37,42,187+37*j+k,EMBERS*.81,0);
            }
        }
    }
    float boot=sealExtension(elapsed)*(1-s(leaving,-.14f,.058f));
    if(boot>.0001f){
        // The two prongs are related by a half roll. The inner two
        // sites are different castings and require their own outline.
        Basis b=(j/6==1?rx(PI):ID).scale(v(boot,1,1));
        int id=j>=15?BELLOWS_PORT:j>=12?BELLOWS_FLAT:BELLOWS;
        a.obj(id,pod*Pose{X*head,b},{0,1,0,-709},{},{},true,detail);
    }
    if(age<0||elapsed>complete+.75f)return;
    float power=s(elapsed,onset-.043f,onset+.05f)*s(elapsed,complete+.025f,complete-.063f);
    if(age<.651f)a.flare(wall(j)+X*2.21f,14.17,age,.061,LILAC,.627);
    for(int k=0;k<3;k++){
        V tip=motor*electrode(k),hit=impact(j,k,elapsed);
        float heat=power*(.91f+.117f*sinf(53*age+2.7*k)+.08f*sinf(137*age-13*k));
        if(power>0){
            // All three nested rays terminate on the casting. The outer
            // plasma sheath is turbulent, with a much thinner hot core.
            a.line(tip,hit,.454f,LILAC*(heat*.487f));
            a.fx(11,tip,hit,.27f,v(.54,1.61,4.97)*heat,age,k+31,4.71f);
            a.line(tip,hit,.094f,v(7.74,11.64,17.9)*heat);
            a.glow(tip,.913,ARC*(.61*heat),1.78);
            a.spark(hit+X*.079f,1.179f,(ICE*2.733+ARC)*heat,.84);
            a.glow(hit+X*.206,3.33f,(EMBERS+LILAC)*(.186f*heat));
            if(close){
                a.light(hit+X*.834,(ARC*1.021+ICE*.58)*heat,4.72f);
                a.light(tip-X*.64,LILAC*(heat*.726),3.817f);
                for(int n=0;n<3;n++){
                    float t=fmodf(elapsed+.119f*n+.11f*k,.357f);
                    V seed=impact(j,k,std::max(onset,elapsed-t));
                    V air=seed+X*(.084f+t*3.4f)+norm3(hit-wall(j))*t*3.82f;
                    a.fx(4,air,{},.81f+4.13f*t,v(.69,.74,1.04),t*1.9,n+4*k,
                         .491f*heat*s(t,0,.091f)*s(t,.357f,.191f));
                }
            }
        }
        if(close&&elapsed>=onset)swarf(a,j,k,age,elapsed);
    }
    if(!close)a.glow(wall(j)+X*3.81f,19,ARC*.33*power,1.119);
    if(close&&elapsed>complete-.1f){
        // A short blow-through carries the last slivers from the
        // pressure skin out into the mouth of the sleeve.
        float part=elapsed-complete;
        a.flare(wall(j)+X*.416,4.63,part+.019,.079,v(2.3,1.357,.686),.57);
        for(int n=0;n<14;n++){
            V rim=rx(n*tau/14)*Y;
            V p=site*edge(j,rim*throat);
            float t=part-.033f*sinf(n*2.381);
            V d=X*(.67f+.29f*cosf(8*n))+site.b*rim*.438f;
            if(t>0&&t<.487){
                float burst=s(t,0,.057f)*s(t,.487,.105f);
                a.fx(4,p+d*(t*13.2f),{},.489f+t*7.31f,v(.844,.612,.523),t*2.3f,n*13,.64*burst);
                a.eject(p,d,.728,.043,17,t*1.372,5,n*7+3,EMBERS*.83,0);
                a.glow(p+X*.317,1.047,EMBERS*.33f*burst);
            }
        }
        a.light(wall(j)+X*2.7,EMBERS*(.43*pulse(elapsed,complete,.187,.285)),8);
        a.eject(wall(j),X,1.46,.071,14,elapsed-complete,38,817+j,EMBERS,0);
    }
}
}

