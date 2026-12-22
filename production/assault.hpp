#pragma once
#include "harper.hpp"
#include "picket.hpp"
#include "lockshot.hpp"
#include "breach.hpp"
#include "freefall.hpp"
#include "approach.hpp"
inline void failure(Battle &a,float t){
    float b=t-collapseAt;
    if(b< -1.62||b>1.86)return;
    Pose p=flagship(t);
    // Stress propagates through the shield from the exposed bow toward the flanks.
    float u=s(b,-.48,-.01),peak=pulse(b,.019,.123,.19);
    V color=LILAC+.47*ICE;
    const auto& field=Veil::field(Veil::Syfon);
    V bow=field.first(v(3300,-311,0),v(1940,-321,0));
    a.shield(p,Veil::Syfon,bow,b+.87,1.741,.51+.84*u,true);
    a.shield(p,Veil::Syfon,bow,b+.41,.943,1.05*u,true);
    for(int k:{-1,1}){
        V hit=field.first(v(817,-194,k*1721),v(817,123,0));
        a.shield(p,Veil::Syfon,hit,b+.251,.724,1.17*u,true);
    }
    if(b<-.43)return;
    Rng r(47601);
    float fade=s(b,.452,.071)*s(b,-.43,0);
    for(int j=0;j<34;j++){
        float angle=r.f(0,tau),x=r.f(.04,1.41);
        float b0=r.f(-.266f,.014f),life=r.f(.27,.57);
        float age=b-b0;
        float bright=s(age,0,.072)*s(age,life,life*.31);
        V arc=rx(angle)*Y;
        auto track=[&](V aim){return field.first(aim*4651,v(0,0,0));};
        V src=p*track(X*cosf(x)+arc*sinf(x));
        float step=age*2.7;
        for(int i=1;i<18;i++){
            float at=x+step*i/17;
            V v0=rx(r.sym(.026))*(X*cosf(at)+arc*sinf(at));
            V next=p*track(v0);
            if(age>0&&age<life){
                a.line(src,next,6.1,color*bright*1.4);
                a.line(src,next,29,color*.26*bright);
            }
            src=next;
        }
        if(j%4==0)a.flare(src,166,age-.12,.073,LILAC,1.57*fade);
    }
    a.glow(p.p,3972,color*(.26*peak));
    a.light(p*v(0,-541,-926),color*(.42*peak),1931);
    a.exposure*=1-.41*peak;
    a.shake+=.012*peak;
}
void suppression(Battle& a,float t,float r=0){
    localOrbit(a);
    a.weave=.004;a.exposure=.71;a.bloom=1.11;
    Pose day=flagship(t);
    if(t>=205.61f){
    const LensMark gantry[]={
        {223.68,{-119,26,732},{-26,23,-32},55,0.069},
        {225.51,{-71,18,426},{-5,10,-19},53,0.067},
        {227.18,{-45,13,239},{-3,6.21,-8},50,0.048},
        {228.52,{-26,7.82,134},{-2.17,4.52,-3},49,0.04},
        {230.72,{-8.4,4.57,52},{-1.34,3.64,-.81},51,0.021},
        {231.91,{-4.41,2.43,29.4},{-0.92,3.43,-.21},57,0.018},
        {233.73,{-1.14,1.11,14.2},{-1.1,2.81,-1.43},67,0.04},
        {234.24,{-1.93,1.39,11.71},{-1.93,2.47,-2.1},64,0.054},
        {235.45,{-3.08,1.81,7.06},{-2.77,1.34,-3.02},53,0.069},
        {236.11,{-4.24,2.31,5.02},{-2.36,1.755,-2.61},51,0.043},
        {236.68,{-4.33,2.93,4.2},{-1.32,1.8070000000000002,-1.32},54,0.021},
        {237.23,{-4.57,3,5.53},{-0.098,1.7369999999999999,1.44},54,-0.018},
        {237.67,{-3.65,3.29,8.96},{1.24,1.71,4.62},57,-0.038},
        {238.19,{-2.54,4.39,14.41},{3.39,1.79,9.83},61,-0.05},
        {239.04,{0.73,6.15,27.99},{7.58,1.82,19.62},62,-0.073}};
    auto into=[](LensMark l){l.eye=Ventral::launchBay()*l.eye;l.point=Ventral::launchBay()*l.point;return l;};
    auto inbound=[](LensMark m){V p=flagship(m.t).p;m.eye+=p;m.point+=p;return m;};
    const LensMark overrun[]={
               inbound({203.25,{-7150,1031,-1788},{-6670,982,-1564},70,.026}),
               inbound({204.14,{-6594,1047,-1286},{-5231,978,-1293},69,.038}),
               inbound({204.78,{-6017,1031,-349},{-4157,877,-908},68,.039}),
               inbound({205.61,{-5440,970,1175},{-2681,540,-633},67,.052}),
               inbound({206.73,{-4783,933,3418},{-882,321,-321},64,.071}),
        {211.51,{-1580,-986,9212},{516,-1180,2711},76,0.018},
        {213.28,{-1815,-1163,8783},{724,-888,3593},82,-0.054},
        {214.47,{-1988,-1301,8281},{-251,-1032,5285},73,-0.119},
        {215.28,{-1885,-1270,7921},{-642,-1002,6601},65,-0.165},
        {215.88,{-1663,-1246,7830},{-725,-1102,7112},63,-0.147},
        {216.57,{-1376,-1131,7597},{-263,-941,7065},58,-0.053},
        {217.37,{-1146,-985,7043},{616,-658,6643},59,0.037},
        {218.33,{-921,-843,6365},{916,-501,6674},57,0.089},
        {219.64,{-693,-827,5683},{1248,-452,6832},52,0.084},
        {221.94,{493,-602,5677},{1290,-432,6651},57,0.093},
        into(gantry[0]),into(gantry[1]),into(gantry[2]),into(gantry[3]),into(gantry[4]),into(gantry[5]),into(gantry[6]),into(gantry[7]),into(gantry[8]),into(gantry[9]),into(gantry[10]),into(gantry[11]),into(gantry[12]),into(gantry[13]),into(gantry[14])};
    auto m=moveLens(overrun,t);
        a.frame(m.eye,m.point,m.fov,m.roll);
        float close=s(t,214.78,218.25),hatch=s(t,218.26,225.11);
        a.sc=day.p*(1-close)+(cairo.p*(1-hatch)+m.point*hatch)*close;
        a.span=(6190-5337*close)*(1-hatch)+hatch*(333-296*s(t,225,231.9));
        a.iris=1.31-1.14*close-.127*hatch;
        a.focus=length(day.p-a.eye)*(1-close)+length(m.point-a.eye)*close;
        float follow=s(t,213.88,214.82)*s(t,218.94,217.51);
        if(follow>0){
            V p=Interdict::position(1,t);
            a.sc=a.sc*(1-follow)+p*follow;
            a.span=(1-follow)*a.span+follow*421;
            a.focus=1/((1-follow)/a.focus+follow/length(p-a.eye));
            a.iris=.48*follow+(1-follow)*a.iris;
        }
        float blend=s(t,208.04,218.37);
        a.light(cairo.p+norm3(a.earth)*884,ICE*(.39+.32*blend),984);
        a.light(cairo.p+v(62,-787,882),v(.24,.41,.74),887);
        a.exposure+=.155*blend;
        if(t>233.59f){
            float blend=s(t,233.59,236.0);
            a.iris-=.013f*blend;
            a.span-=27.f*blend;
        }
        // Once the arm fills the lens the overhead sun is occulted by
        // Cairo. Key off the bright upper rim of Earth. The leaves and
        // sill cast their own moving shadows through the pressure room.
        if(t>225.7f){
            auto port=Ventral::launchBay();
            float change=s(t,225.7f,228.37f);
            float bounce=s(t,226.7f,230.49f);
            V blue=port.b*norm3(v(.412,.501,.961));
            a.sun=norm3(a.sun*(1-change)+blue*change);
            a.power=4.2f*(1-s(t,225.7f,226.74f))+bounce*(1.01+3.72*s(t,231.86,234.82));
            a.exposure*=1-.22*s(t,232.47,234.61);
            a.iris+=.039f*s(t,233.07,235.62)*s(t,239,237.4);
        }
        if(r>0)Closing::armApproach(a,r);
        else{Ventral::release(a,t);Ventral::bay(a,t);}
        Interdict::cross(a,t);
        a.platform(cairo,142,0,.01,{},0,true);
        if(t<222.48)wreckField(a,t-31.68);
        if(r<=0)a.weave=.004;
    }
    // Arc across the bow in depth, without sliding the far subject out
    // of the picture when it crosses a camera station.
    if(t>=205.61f&&t<209.81f){
        float take=s(t,202.82,204.61)*s(t,209.81,207.36);
        float pull=s(t,204.52,207.73);
        float relief=s(t,203.46,205.67)*s(t,209.72,206.42);
        V aim=norm3(day.p-a.eye),right=norm3(cross(aim,Y)),up=cross(right,aim);
        float offset=.154f-.132f*pull;
        float height=.048f-.017f*pull;
        float fov=a.fov+4.55f*relief;
        V look=norm3(aim+(up*height-right*offset)*tanf(rad(fov*.5)));
        V d=norm3(a.aim-a.eye);
        a.aim=a.eye+norm3(d*(1-take)+look*take)*((1-take)*length(a.aim-a.eye)+take*length(day.p-a.eye));
        a.fov=fov;
        a.focus=a.focus+(length(day.p-a.eye)-a.focus)*take;
        a.weave*=1-.39*relief;
    }
    BroadsideLens::compose(a,t);
    failure(a,t);
    ship(a,Cast::Day,day,0,.91);
    ship(a,Cast::Penance,flagship(t,1),1,.92);
    net(a,t<213.42f);
}


