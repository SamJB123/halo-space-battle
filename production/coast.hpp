#pragma once
#include "pelican.hpp"
#include "savannah.hpp"
#include "protos.hpp"
#include "silo.hpp"
#include "riven.hpp"
#include "sightlines.hpp"
namespace Sea {
using MarkVI::mix;
constexpr float focus=21.275f;
constexpr float beach=240.12f;
constexpr float start=Closing::frame(5010);
inline float run(float t){
    float d=t-focus; return -109.f+64.0f*d-2.64f*d*d;
}
inline float height(float t){
    return 32+119*s(t,13.78f,-2.146f)-8.1*bell(t,14.74f,2.13f);
}
inline V inbound(float t,int i){
    float z=i==1?-1:i==2?1:0;
    float converge=s(t,5.83,12.42);
    float x=run(t)-(i==0?0:i==1?48:53)+z*5.6*s(t,1.56,6.1);
    float y=height(t)+(i==0?0:i==1?2.43:3.6)*(.761+.239*converge);
    float slip=5.62f*bell(t,6.51,4.28)*sinf(t*.7);
    return v(x,y+.92f*sinf(t*.731f+i*.84f),z*(41.6f-converge*8.7f)+slip+z*3.3*sinf(.63*t));
}
#include "swoop.inc"
inline V forehead(){return wing(focus,0)*v(15.84,-1.618,.0);}
inline float rotor(float t,int i,int j);
#include "coup.inc"
#include "ray.inc"
inline float rotor(float t,int i,int j){
    float brake=.037+.083*s(t,1,9.3)+.047*bell(t,10.48,2.21);
    float side=j%2?1:-1;
    return brake+(j>=2?.023:-.039)+side*.011*sinf(.8*t+i*.8);
}
#include "fragPel.inc"
#include "airframe.inc"
inline void pelican(Battle& a,Pose h,int i,float t,float throttle){
    if(i==0){
        for(int j=0;j<3;j++){
            a.obj(D77_STERN+j,section(t,j),{s(t,focus,focus+.173),throttle,0,-709});
            a.sortie(j==1?820:825+j);
        }
    }else{
        float blast=i==1?port:starboard;
        a.obj(PELICAN,h,{s(t,blast,blast+.27),throttle,float(i),-709});
        a.sortie(820+i);
    }
    for(int j=0;j<4;j++){
        Pose g=nozzlePose(t,i,j);
        float flow=throttle*(j<2?1.f:.89f)*vaneFlow(i,j,t);
        a.obj(D77_PORT+j,g,{1.f-vaneFlow(i,j,t),flow,float(i),-709});
        a.sortie(842+i*4+j);
        for(int n=0;n<2;n++){
            V p=D77::exhaust(j,n);
            a.plume(g,p,j<2?.508f:.463f,j<2?4.07f:3.41f,flow*.429f,v(1.416,.843,.426));
        }
        if(j<2&&flow>.19f){
            V tip=g*v(-1.968,1.45,j?12.65:-12.65);
            a.glow(tip,.586,(j?v(.117,1.3,.652):v(1.51,.029,.008))*.87);
        }
    }
    if(!i&&t>focus)return;
    float pulse=powf(sat(.47+.57*sinf((t+i*.183)*5.677f)),11);
    a.glow(h*v(-6.95,4.113,0),1.391,v(1.84,.043,.012)*pulse);
}
inline void air(Battle& a,float t){
    for(int i=0;i<3;i++){
        auto h=carried(t,i);
        pelican(a,h,i,t,.837+.083*sinf(i+t*.57));
    }
}
inline void survey(Battle& a,float t){
    using namespace Strand;
    a.earth=Z;a.north=Y;a.radius=.01;
    a.sun=norm3(v(.807,.477,.579));a.power=5.84f;
    a.atm=3;a.haze=1;a.stars=0;a.skyLight=1;
    a.blue=.6;a.black=.003;a.exposure=.526;a.bloom=.48;
    a.weave=.0022;
    for(int i=TIDAL;i<=CAUSEWAY;i++)a.obj(i,{}, {},{},{},i>=HARBOUR);
    Rng trees(687123);
    for(float k:{-1.f,1.f})for(int j=0;j<129;j++){
        float x=j*18-1128+trees.sym(3.96);
        if(fabs(x)<122||fabs(x+761)<44||fabs(x+345)<42||fabs(x-387)<41)continue;
        bool palm=(x<-796||j%7<4);
        float height=trees.f(.691,1.273);
        V p=v(x,0,k*(palm?26.73:37.71)+trees.sym(1.61));
        a.obj(palm?PALMTREE:ACACIA,{p,ry(trees.f(-PI,PI)).scale(height*W)});
    }
    Pose shipPose={anchor,face(v(.158,-.011,-.997),Y)};
    // This is a later scene on Earth. It is the same flagship at anchor.
    a.obj(SYFON,shipPose,{0,.273,.0,-1},{},{},false,1);
    a.placements.back().registry=Cast::Penance;
    V ray=shipPose*v(147,-374,21);
    V toe=v(ray.x,38,ray.z);
    a.line(ray,toe,74,v(1.9,.22,3.57));
    a.line(ray,toe,31,v(6.9,1.47,6.39));
    a.glow(ray,373,v(1.751,.38,2.393));
    a.glow(toe,294,v(1.752,.37,2.601));
    for(int i=0;i<6;i++){
        float k=(i+.5f)*.16667;
        a.glow(toe+(ray-toe)*k,311,LILAC*.441);
    }
}
inline void overWater(Battle& a,float t){
    auto lead=wing(t,0);
    const LensMark m[]={
        {-.35,{-183,74,1},{-3,1,-8},52,.038},
        {.97,{-177,44,3},{31,4,-5},54,.019},
        {2.13,{-162,20,6},{51,7,-2},58,-.006},
        {3.32,{-156,10,10},{76,11,2},61,-.027},
        {5.18,{-142,3.4,16},{78,12,3},62,-.045},
        {6.9,{-93,6,26},{42,5,7},63,-.052},
        {8.89,{-82,19,42},{13,-2,4},61,-.121},
        {10.72,{-61,27,52},{4,-7,-4},59,-.143},
        {12.61,{-36,25,59},{0,-8,-6},56,-.166}};
    auto w=moveLens(m,t);
    V body=lead.p;
    body.y=height(t);
    a.frame(body+w.eye,body+w.point,w.fov,w.roll);
    a.sc=body;a.span=601;
    a.iris=.013;a.focus=length(lead.p-a.eye);
}
#include "street.inc"
#include "eyrie.inc"
#include "runaway.inc"
#include "soot.inc"
#include "crash.inc"
inline void crossing(Battle& a,float guide){
    float t=guide-beach;
    a.time=t;
    survey(a,t);
    if(t<11.04f)overWater(a,t);
    else if(t<13.48f)onRoad(a,t);
    else if(t<16.36f)witness(a,t);
    else if(t<20.04f)stakeout(a,t);
    else if(t<22.19f)enfilade(a,t);
    else crossingFire(a,t);
    walker(a,t);
    if(t>21.3f)turretFire(a,t);
    air(a,t);
    focusBeam(a,t);
    motorPool(a,t);
    freight(a,t);
    fireball(a,t);
    collision(a,t);
}
inline void append(vector<Mesh>& geo){
    for(int i=TIDAL;i<=RETAINING;i++)for(int level=0;level<3;level++){
        if(i>=D77_STERN&&i<=D77_BOW){geo.push_back(divide(i-D77_STERN,level));continue;}
        if(i>=BEETLE&&i<=MANDIBLE){
            Protos::Engine bug("Protos",level);
            if(level<2){
                if(i==BEETLE)bug.carapace();
                if(i==LEG)bug.upper();
                if(i==FOOT)bug.foot();
                if(i==TURRET)bug.antiAir();
                if(i==MANDIBLE)bug.focus();
            }
            geo.push_back(std::move(bug));continue;
        }
        if(i==LORRY||i==LORRY_BODY){
            Freight::Hauler h("Haulier",level);
            if(!level){if(i==LORRY)h.tractor();else h.container();}
            geo.push_back(std::move(h));continue;
        }
        if(i>=ELAND&&i<=RUNNER){
            FleetFoot::Motor m("Highway",level);
            if(!level){
                if(i==ELAND)m.recon();else m.tread();
            }
            geo.push_back(std::move(m));continue;
        }
        if(i>=D77_PORT&&i<=D77_AFT_R){D77::Dropship pod("D77 Pod",level);pod.pod(i-D77_PORT);geo.push_back(std::move(pod));continue;}
        Strand::Builder b("Coast "+std::to_string(i),level);
        if(!level){
            switch(i){
                case TIDAL:b.ocean();break;
                case ISLAND:b.island();break;
                case GANTRY:b.elevator();break;
                case HARBOUR:b.seawall();break;
                case DISTRICT:b.district();break;
                case CORNICHE:b.corniche();b.depot();break;
                case QUAY_STORE:b.lintel();break;
                case RETAINING:b.bollard();break;
                case CAUSEWAY:b.road();break;
                case MASONRY:b.slab(O,v(1,.54,.817),DARK,.39,1.13);break;
                case PALMTREE:b.coconut();break;
                case ACACIA:b.acacia();break;
                default:break;
            }
        }
        geo.push_back(std::move(b));
    }
}
}


