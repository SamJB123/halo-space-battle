#pragma once
#include "mac.hpp"
// Solar plane. The carriers sail to screen left and the defenders counter to the right.
const Basis gunAxis=rz(-PI*.5f);
void comms(Battle &a,float t){
    bool cortana=t<4.12, command=t<18.48, chart=t>=27.8&&t<32.8;
    a.sun=norm3(v(-.71,.13,.125));a.power=.84;a.stars=.0;
    a.span=4;a.exposure=1.13;a.bloom=1.38;a.iris=.012;a.weave=.0011;
    a.light(v(-1.9,1.67,1.33),v(.32,1,2),1.4);
    a.light(v(2.4,-1,1.2),v(1,.43,.11),.76);
    if(cortana){
        float u=lin(t,0,4.12);
        a.frame(v(1.91-.83*u,.28-u*.17,3.58+u*.29),v(.28-u*.22,.09,0),70-4*u,-.081+.062*u);
        a.fade=s(t,.39,1.41);
        a.focus=2.03+2.01*s(t,.75,1.81);
    }else if(command){
        float u=lin(t,13.24,18.48);
        a.frame(v(-1.32+.79*u,.23-.4*u,3.89-.32*u),v(-.19+.35*u,-.06,0),71-7*u,.037-.039*u);
    }else if(chart){
        float u=lin(t,27.8,32.8);
        a.frame(v(.36-.63*u,.03+.02*u,4.66-.74*u),v(0+.16*u,0,0),62-1.2*u,.013-.032*u);
        a.iris=.003;
    }else if(t<27.8){
        float u=lin(t,26.08,27.8);
        a.frame(v(.92-.26*u,-.24,3.72),v(.15,-.03,0),68-3*u,-.034+.009*u);
    }else{
        float u=lin(t,32.8,39.96);
        a.frame(v(-1.32+1.81*u,-.15+.32*u,4.44-.58*u),v(-.14+.26*u,.03,0),66-9*u,.037-.048*u);
        a.focus=length(a.eye-a.aim)-.41*bell(t,36.34,.11);
    }
    for(int j=-1;j<=1;j++)a.obj(MONITOR,{v(j*5.22,0,-.56*abs(j)),ry(-.17*j)},{0,0,0,j?181.f:142.f});
    a.glow({-1.95,1.09,.06},.54,ARC*.067);
    a.fx(5,{1.95,.24,.07},{},1.7,ARC*.04,0,0,0,.021);
}
// The full 2 + 13 formation, reused for the first scope view and fleet reveal.
void armada(Battle &a,float t,bool arriving=false){
    Rng r(13226);
    Basis b=ry(PI-.255)*rx(-.068);
    for(int i=0;i<15;i++){
        V p=i==0?O:i==1?v(-2657,1148,-7544):
            v((i%5-2)*3430+r.sym(980),((i%3)-1)*1350+r.sym(341),-3020-(i%4)*2118+r.sym(713));
        if(i==4||i==10||i==12)p+=v(0,-1560,-420);
        if(i>1&&length(p-v(-2657,1148,-7544))<3520)p.z-=4641;
        float enter=4.24+r.f(.01,1.85);
        float u=arriving?s(t,enter,enter+.84):1;
        float k=i<2?1:.37;
        p+=b.x*((t-6)*(arriving?59:1.7));
        if(arriving){
            float age=t-enter;
            V center=p-b.x*(k*1900);
            a.flare(center,1690*k,age,.31,ICE,1.61);
            if(age>0&&age<2.9){
                float size=k*2210*(.39+.61*s(age,.02,.47));
                float power=s(age,2.32,.24);
                a.fx(7,center,{},size*1.48,ICE*power*2.74,age,33+i);
                a.fx(4,center,{},size*1.05,ARC*power*1.26,age,61,1.36*power);
                a.glow(center,size*1.84,ARC*power*.41);
            }
            p-=b.x*k*1712*(1-u);
        }
        if(u>.023)ship(a,Cast::Day+i,{p,b},i==0?0:i==1?1:2,.62+u*.2);
    }
}
void intro(Battle &a,float t){
    a.weave=.0015;a.exposure=.76;a.bloom=1.17;
    if(t<4.12||(t>=13.24&&t<18.48)||(t>=26.08&&t<39.96)){comms(a,t);return;}
    if(t<9.12){
        float u=lin(t,4.12,9.12);
        a.frame(v(-8360+1390*u,3126-1453*u,20214),v(-194,-39,-3461),56-14*s(u,.36,.81),-.09-.032*u);
        a.sun=norm3(v(-.21,.65,-.76));
        a.span=4021;
        a.stars=.53;a.shake=.006*bell(t,5.7,.73);
        a.world(-2.23,-2.12,.38,.32);
        armada(a,t,true);
        return;
    }
    if(t<13.24){
        // The order to Keyes. A pair of umbilicals in the foreground frame her frigate.
        float u=lin(t,9.12,13.24);
        a.frame(v(416-173*u,123-68*u,766-51*u),v(39,-12,439),67+5*u,-.124+.10*u);
        a.world(-.52,-1.74,.95,.79,.36);
        a.sun=norm3(v(-.62,.48,.52));
        a.sc=v(0,0,324);a.span=492;a.iris=.61;
        a.platform({O,ID},142);
        ship(a,Cast::Amber,{v(0,-8,450+3*u),ID},0,.14);
        ship(a,F(26),{v(-435,361,-1204),ry(.37)},1);
        for(int j=0;j<3;j++)a.craft(LONGSWORD,{v(-345+254*u-j*62,-52+u*31,518+j*49),ry(.18)*rx(-.31)},1,.51);
        return;
    }
    if(t<20.92){
        float u=lin(t,18.48,20.92);
        a.frame(v(915-55*u,121-37*u,74+32*u),v(664-54*u,0,0),54-6*u,-.18-.07*u);
        a.sun=norm3(v(.42,.82,-.56));
        a.sc=X*682;a.span=188;
        a.iris=.42;a.focus=219-7*u;
        a.world(-.22,.16,.72,.87,.039);
        a.platform({O,gunAxis},142,0,.006+s(u,.08,.92)*.24);
        return;
    }
    if(t<26.08){
        float u=lin(t,20.92,26.08);
        float drift=s(u,.015,.91);
        a.frame(v(-1512+995*u,261+352*u,1852+593*u),v(6+607*drift,11+145*drift,-217-813*u),
                61+17*drift,.16-.09*u);
        a.sun=norm3(v(.68,.49,-.77));
        a.world(-1.03,-.86,.69,.28,.28);
        a.span=1711;a.iris=1.03;
        a.translate(v(-13680,182,3127));
        for(int id=0;id<Cast::Fifth;id++){
            V p=v(-13680,182,3127)+Cast::station(id)+v(id>=8?310*u:155*u,-21*u,-51*u);
            ship(a,id,{p,ry(.144+.076*sinf(id)) * rx(.093*cosf(id*.72))},
                 Cast::detail(length(p-a.eye)),.76+.08*cosf(2*id+.61*u));
        }
        return;
    }
    // The end of the ceremony. Follow a fighter flight as it peels away from the station.
    float u=lin(t,39.96,49.28),pull=s(u,.085,.82);
    a.frame(v(337+1461*pull,-158-338*pull,506+1695*pull),v(127-164*u,-43+112*u,245*(1-pull)),66+12*pull,-.081-.73*u);
    a.world(.13,-.84,.57,.72,-.12);
    a.span=995;
    a.iris=.47;a.exposure=.96;
    a.sun=norm3(v(-.81,.52,.38));
    a.platform({O,ID},142);
    a.platform({v(-3577,-1022,-4163),rz(-.11)},143,1);
    a.platform({v(3711,899,-4008),rz(-.06)},144,1);
    ship(a,Cast::Amber,{v(0,-8,451+21*u),ID},0,.32);
    for(int i=0;i<4;i++){
        V p=v(-258+897*u-87*i,84+921*u-81*i,453+51*i-318*u);
        a.craft(LONGSWORD,{p,face(v(897,921,-318))*rx(.48+u*1.6)},1,1);
    }
    a.fade=1-s(t,47.96,49.08);
}

