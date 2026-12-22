#pragma once
// A hard-docked lander uses bow thrusters to back clear of the platform.
// All departures continue on the same trajectory after we cut to the charge.
inline bool survived(int j){return j!=6&&j!=4&&j!=10&&j!=8;}
inline float unlatch(int j){
    float order[]={.39f,.22f,1.45f,-.73f,.17f,.43f,.94f,-.43f,0.f,.92f,0.f,-.38f,-.96f,.13f,1.29f,.52f,.87f,.18f};
    return (j%3==0?74.96f:j%3==1?77.47f:82.14f)+order[j];
}
inline float impulseTravel(float t,float duration){
    t=std::max(0.f,t);
    float hold=std::min(t,duration);
    return hold*(t-.5f*hold);
}
inline Pose releasePose(int j,float score){
    Pose berth=tick(149,j);
    float t=score-unlatch(j),age=std::max(0.f,t);
    float back=7.f*impulseTravel(age,.46f)+(32.f+float(j*17%21))*impulseTravel(age-.227f,1.72f);
    float bank=s(age,1.51,5.06);
    float across=impulseTravel(age-.749f,1.213);
    float k=j%2?-1.f:1.f;
    V slide=v(0,j%3?-6.f:7.f,11.f*k);
    V p=berth.p+X*back+slide*across;
    // Reverse, rotate in free flight, then accelerate along the new boresight.
    // Slightly different headings separate the four craft from Athens in depth.
    float yaw=k*(.205f+.112f*(j%4)),pitch=k*.161f-.067f*(j%3);
    if(j%3==1){
        yaw=j==1?.31f:j==7?-.47f:j==13?-.11f:.18f;
        pitch=j==1?.18f:j==7?.271f:j==13?.53f:.213f;
    }
    V out=ry(-yaw)*rz(pitch)*X;
    float turn=(k*PI+yaw)*bank;
    p+=out*(146+3.f*(j%4))*impulseTravel(age-5.06f,3.46f);
    return {p,ry(PI-turn)*rz(pitch*s(age,1.61,4.87))*rx(k*(.036f*s(age,.35,1.2)+.23f*bank))};
}
inline void vacate(Battle& a,int j,float score,int lod){
    if(!survived(j))return;
    Pose pod=releasePose(j,score);
    float t=score-unlatch(j);
    float gas=s(t,.175,.42)*s(t,2.16,1.64);
    float kick=pulse(t,.11,.083,.17);
    V seam=Grapple::wall(j);
    float gap=s(t,-.14,.41);
    float thrust=s(t,4.92,5.17)*(1.f-.66f*s(t,8.12,8.77));
    {a.craft(BOARDER,pod,lod,thrust);a.sortie(j);}
    if(thrust>0){
        float lamp=s(t,4.97,5.4)*(.62f+.38f*thrust);
        V nozzle=pod*v(-30,0,0);
        a.fx(6,nozzle,nozzle-pod.b.x*(41+76*thrust),11,LILAC*lamp*.78,score,j,3.5);
        a.glow(nozzle,43,LILAC*(.63*lamp),3.6);
        a.glow(nozzle,18,ICE*(1.8*lamp),2);
    }
    Grapple::engage(a,j,pod,score+70.56f-capture(j),lod);
    if(t<.81){
        a.glow(seam,19,ARC*(.038*(1.-gap)+kick*.147),2);
        a.eject(seam,X,1.73,.051,22,t,39,797+j,EMBERS,0);
    }
    if(t>-.12&&t<1.93){
        Rng r(102+j);
        for(int n=0;n<9;n++){
            V edge=rx(tau*n/9)*Z;
            V p=seam+X*(1.13+t*4)+edge*(6.1+t*4.13)+r.dir()*1.1;
            if(t>0)a.fx(4,p,{},(1.2+5*t)*r.f(.88,1.34),ICE*.59,t*.51,n, .33f*pulse(t,.147,.19,.656));
        }
    }
    if(gas>0){
        for(float k:{-1.f,1.f}){
            V nozzle=pod*Grapple::bowJet(k);
            V d=pod.b*norm3(v(1,.08,k*.38));
            a.glow(nozzle,5.7,(LILAC+ICE)*gas*.32,3);
            a.fx(6,nozzle,nozzle+d*(3+8*gas),1.39,(LILAC+ICE*.31)*gas,score,38*k,3.24);
            if(lod==0)a.light(nozzle+d*2,LILAC*gas*.64,5.8);
        }
    }
}
inline void evacuate(Battle& a,float score){
    localOrbit(a);
    float u=lin(score,74.96,78.32);
    Pose pod=releasePose(0,score);
    V hot=Grapple::wall(0);
    V delta=pod.p-latch(0);
    // Retreat on the same side of the wall. Focus drifts to the scorched
    // hatch as the last reverse burn carries the nearest craft across lens.
    V eye=hot+v(46+47*u,22-17*u,88+37*u);
    float track=s(u,.08,.85);
    V look=hot+v(23+16*u,2,-1)+delta*(.29f*(1-s(u,.63,1.f)));
    a.frame(eye,look,54+7*track,-.077+.132*u);
    a.weave=.0022;a.shake=.007*pulse(score,75.43,.096,.136);
    a.focus=length(eye-(pod.p*(1-s(u,.62,.91))+hot*s(u,.62,.91)));
    a.span=232;a.sc=hot;a.iris=.147+.081*track;
    a.exposure=.96;a.bloom=1.09;
    a.light(hot+v(33,27,49),ICE*.71,41);
    a.obj(MALTA,malta,{0,1,8.f+u*4.f,143});
    a.obj(SCAR,{hot,ID});
    a.light(hot-X*5,EMBERS*(.16+.05*sinf(21*score)),7);
    a.light(hot+X*1.2,EMBERS*.051,5.8);
    for(int j=0;j<9;j++){
        float t=fmodf((score-74.96f)+j*.137f,1.21f);
        float power=s(t,0,.24)*s(t,1.21,.32)*s(u,.86,.22);
        V jet=hot+v(1+10*t,3.61*sinf(j*18.)+4*t,4.17*cosf(j*6.731)-t*11);
        a.fx(4,jet,{},2.84f+6.1f*t,ICE*.44,t,j*29,.21*power);
    }
    for(int i=0;i<3;i++)pointRig(a,i,score+70.56f,1);
    protectArc(a,score+70.56f);
    a.platform(athens,144,0);a.platform(cairo,142,0);
    wings(a,score+70.56f,false);
    for(int j=0;j<nTicks;j++)vacate(a,j,score,j?1:0);
}


