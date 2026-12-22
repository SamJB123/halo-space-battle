#pragma once
#include "harper.hpp"
// Fire plans for the wings which the camera isn't following. Early and
// middle action use the same Malta datum as Pursuit and counterpass.
// Times here refer to the battle clock in each sequence.
namespace Flank {
using namespace Cast;
inline Pose origin(){return Theatre::gunToOrbit();}
enum Phase {Outer,Screen,Harper};
struct Course {
    int id;
    V centre,drift;
    V bow;
    float roll;
};
constexpr Course scouts[]={
    {F(42),{20091,4321,-4012},{113,17,-41},{.931,.11,-.54},.287},
    {F(55),{15876,3831,-4578},{98,8,-39},{.94,.06,-.32},-.239},
    {F(60),{14411,2553,-5452},{126,18,-62},{.97,.16,-.21},-.091},
    {F(63),{16968,4742,-3330},{119,-6,-58},{.89,-.14,-.62},.154}
};
constexpr Course guard[]={
    {F(52),{-6431,-894,-1672},{132,5,-12},{.88,.17,.13},-.209},
    {F(35),{-7414,-3681,-6151},{86,2,-12},{1,.06,.09},.239},
    {F(36),{-5476,-1391,-3691},{146,3,11},{.93,.17,.25},-.092},
    {F(37),{-1946,3141,1974},{98,3,-15},{.96,-.05,-.25},.078},
    {F(45),{-321,3323,675},{127,14,-7},{.93,-.08,-.16},-.212},
    {F(39),{943,-214,1871},{103,17,-14},{1,-.01,.04},.21}
};
inline Pose path(const Course& k,float b){
    float crippled=k.id==F(42)?s(b,-1.6,-.04):k.id==F(39)?s(b,-13,-1):0;
    Basis b0=face(k.bow)*rx(k.roll+crippled*.29f+.034f*sinf(.51*b+.91f*k.id));
    return {k.centre+b*k.drift-Y*(crippled*46.7f),b0*rz(-.104f*crippled)};
}
inline Pose where(Phase area,int id,float t){
    return Theatre::shipAt(id,t-(area==Harper?17.28f:0));
}
inline void stage(Battle& a,Phase area,float t){
    if(area!=Harper){
        for(auto &k:scouts)if(present(k.id,t))ship(a,k.id,where(area,k.id,t),2,.854);
    }
    if(area==Screen){
        ship(a,K(11),where(area,K(11),t),2,.46);
        for(auto &k:guard)ship(a,k.id,where(area,k.id,t),2,k.id==F(39)?.79-.58*s(t,139,146):.97);
        if(t>=137.42f)ship(a,K(12),where(area,K(12),t),2,.94);
    }
    if(area==Harper){
        for(int i=0;i<8;i++){
            int id=K(i==6?10:i+1);
            if(present(id,t-31.68f))ship(a,id,screenCruiser(t,i),2,.87f);
        }
        for(int id:{K(11),K(12)})ship(a,id,where(area,id,t),2,id==K(11)?.54:.91);
    }
}
// Every range is measured between a firing aperture on the ship at
// release and a hit fixed on the moving target at the instant of contact.
enum Arm{Archer, Pulse, Torpedo, Rail};
struct Order {
    int gun,mark;
    Arm weapon;
    float fire;
    int count;
    float span;
    float strength=1;
    int port=0;
    bool strike=false;
};
struct Wound {
    int id;
    float time;
    V anchor,normal;
    float scale;
    int seed;
};
constexpr Wound scars[]={
    {F(42),121.567,{-101,32,39},{-.09,.82,.43},60,819},
    {F(42),123.954,{-43,14,9},{-.71,.61,.18},104,531},
    {K(11),125.876,{43,63,145},{.07,.66,.8},117,1057},
    {F(55),126.343,{-89,29,31},{-.18,.65,.54},52,216},
    {K(4),134.52,{127,65,122},{.1,.57,.8},151,874},
    {K(4),141.232,{-161,7,82},{-.13,.33,1},229,485},
    {F(39),138.367,{-96,29,34},{-.21,.86,.41},59,1059},
    {F(16),135.133,{-78,28,32},{.17,.77,.53},48,921},
    {F(21),146.503,{-34,14,39},{-.51,.53,.61},56,228},
    {F(52),154.67,{-112,23,38},{-.02,.82,.55},58,353},
    {C(4),145.542,{61,81,90},{.23,.18,.92},91,963}
};
inline int woundAt(int id,float at){
    for(int k=0;k<std::size(scars);k++)if(scars[k].id==id&&fabs(at-scars[k].time)<.012)return k;
    return -1;
}
inline void damage(Battle& a,Phase phase,float t,const Wound& g){
    if(phase==Harper){
        // Every surviving ship retains the original heat scar. Its plume
        // has cooled by the time we return to it in the second echelon.
        if(lost(g.id)<167.48f)return;
        for(auto& h:a.placements)if(h.registry==g.id){
            h.obj.hit=q(g.anchor,-1.47f*g.scale);
            h.obj.state.z=t-17.28f-g.time;
            return;
        }
        return;
    }
    float b=t-g.time;
    if(b<0||g.time>130.64f&&phase==Outer)return;

    const float last=lost(g.id);
    if(g.time<last&&t>=last)return;
    if(phase==Screen&&g.time<130.64&&g.id!=K(11)&&g.id!=F(55))return;
    // Keep the same damaged plate on each survivor after the inshore pass.
    Pose p=where(phase,g.id,t);V h=p*g.anchor,n=norm3(p.b*g.normal);
    bool lethal=last==g.time;
    float r=g.scale;
    if(lethal){
        auto index=a.placements.size();
        int kind=model(g.id);
        a.split(kind,p,g.anchor,p.b.inv(n),b,r*.487,r*.29,kind==KET?1:2);
        identify(a,g.id,index);
    }else{
        for(auto &h:a.placements)if(h.registry==g.id){
            h.obj.hit=q(g.anchor,-1.47f*g.scale);
            h.obj.state.z=b;
            break;
        }
    }
    V vel=where(phase,g.id,t+.5).p-p.p;
    if(b<4.21){
        a.blast(h-vel*2*b,n,r*.82,b,g.seed,lethal?1.88:.87,lethal?6:4,27,vel*2);
        a.eject(h,n,1.67,r*.043,r*1.41,b,41,g.seed+8,EMBERS,.47);
    }
    if(lethal){
        for(int j:{-1,1}){
            V pt=h+p.b.x*(r*.84f*j)+vel*s(b,0,1);
            a.blast(pt,n,r*(j>0?.69:.48),b-.621-.241*j,g.seed+29+j,1.77,4,26);
        }
    }
    // Leaking hot gas expands from a moving vent. Clouds leave the vent
    // with its orbital velocity and individual ejecta velocities.
    constexpr float dt=.211f;
    int lastCloud=int(b/dt);
    float scale=lethal?1:.56;
    for(int i=std::max(0,lastCloud-13);i<=lastCloud;i++){
        Rng r0(g.seed+7517*i);
        float seedAge=i*dt,u=b-seedAge;
        float end=lethal?4.f:18.f;
        float light=s(seedAge,end,end*.11);
        if(light<=0)continue;
        V d=n+r0.dir()*.69-p.b.x*.73f;
        V offset=p.b.x*(lethal?52*r0.sym()*seedAge:r0.sym(8));
        V pos=h+d*u*r*r0.f(.31,.69)+offset;
        float scale0=scale*r*r0.f(.32,.68);
        a.fire(pos,scale0,u,1.23,g.seed+i,W,0,.91*light);
        if(u<2.64f){
            a.fx(4,pos,{},scale0*(1+1.67*u),v(.179,.164,.184),u*.41,g.seed+i,
                 .56*s(u,.0,.62)*s(u,2.61,1.11)*light);
        }
    }
    float hot=(.86+.14*cosf(b*22.4+g.seed))*s(b,lethal?5:17,.7);
    a.glow(h+n*r*.18,1.54*r,EMBERS*.42*hot,2.61);
}


inline V port(Pose h,Pose tgt,int id,Arm arm,int index){
    int side=dot(tgt.p-h.p,h.b.z)<0?-1:1;
    if(id==Day||id==Penance)return Plasma::bore(2,side);
    if(id>=FirstKet)return arm==Pulse?Plasma::pointDefense(index%3,side):Plasma::throat(0,side).p;
    if(arm==Archer)return Deck::launch(id<8,index%(id<8?32:28));
    return muzzleAt(id,index%2);
}
// Burning blue packets steer once in the plane of the engagement. The
// straighter, much quicker laser bursts are visibly shorter and violet.
inline void volley(Battle& a,Phase phase,float t,const Order& o){
    const bool archer=o.weapon==Archer,fast=o.weapon==Pulse,navy=o.gun<Fifth;
    const float gap=archer?.091f:fast?.118f:.221f;
    // A miss can spend several more seconds passing the target.
    // Its visible end is measured from the extended flight below.
    if(t<o.fire-.59||t>o.fire+o.span+o.count*gap+(fast?12.f:1.68f))return;
    const int key=woundAt(o.mark,o.fire+o.span);
    for(int j=0;j<o.count;j++){
        int round=o.port+j,seed=o.mark*64109+o.gun*1207+3511*round+int(o.fire*947);
        Rng r(seed);
        float start=o.fire+gap*j,age=t-start;
        float span=o.span,reach=start+span,late=t-reach;
        if(age<-.55||(!fast&&late>1.62))continue;
        if(phase!=Harper&&(!present(o.gun,start)||reach>lost(o.mark)+.001))continue;
        bool punch=j==0&&key>=0;
        Pose h=where(phase,o.gun,start),c=where(phase,o.mark,reach);
        V local=port(h,c,o.gun,o.weapon,round);
        bool aft=o.gun>=FirstKet&&dot(norm3(c.p-h.p),h.b.x)<-.28;
        if(aft)local=Plasma::sternPort(fast?1+round%3:0,local.z>0?1:-1).p;
        V src=h*local;
        bool carrier=o.mark==Day||o.mark==Penance;
        auto kind=carrier?Veil::Syfon:Veil::Ket;
        V v0=navy?r.box(carrier?v(1152,138,231):v(326,36,62)):
            o.mark<8?v(-174+r.sym(221),46+r.sym(41),r.sym(88)):v(r.sym(137),11+r.sym(15),r.sym(31));
        bool hit=punch||navy||!fast||j%4==1;
        if(navy&&!punch)v0=Veil::field(kind).first(c.b.inv(src-c.p),v0);
        if(punch)v0=scars[key].anchor;
        if(!hit){
            // Keep a clear margin in the plane perpendicular to the pulse.
            V f=norm3(c.p-src),right=norm3(cross(f,Y)),up=cross(right,f);
            V escape=up*(j%2?1.f:-1.f)+right*r.sym(.66f);
            float miss=o.mark<8?673:366;
            switch(seed){
                case 3915870:case 3936936:case 1614073:case 1628117:case 457080:case 464102:case 471124:
                    escape=2.13*up+1.4*right;break;
                case 998920:escape=-.61f*up-1.92f*right;break;
                case 2011353:case 1319053:case 1326075:case 4419548:
                    escape=-escape;break;
            }
            v0=c.b.inv(escape*(miss+r.f(29,329))+right*r.sym(231));
        }
        V target=c*v0,dir=norm3(target-src);
        // A miss continues away from the target instead of stopping beside it.
        if(!hit){target+=dir*3137;span*=length(target-src)/length(target-dir*3137-src);late=age-span;}
        if(late>1.62)continue;
        float range=length(target-src);
        V vent=where(phase,o.gun,t)*local;
        float dist=length(a.eye-vent);
        float power=o.strength;
        float scale=.37+.87*s(dist,1050,13600);
        if(age<.56f){
            if(!navy)a.port(where(phase,o.gun,t),local,(o.gun<FirstKet?128:54)*s(age,-.14,-.03)*s(age,.24,.11));
            float pre=pulse(age,0,archer?.046:fast?.097:.43,archer?.074:.129);
            V tint=archer?EMBERS:navy?ICE:fast?LILAC:ARC;
            float diam=archer?23:fast?64:108;
            a.flare(vent,diam*scale,age,.077,tint,power);
            a.glow(vent,diam*1.61*scale,tint*pre*.32*power);
            if(dist<5600&&pre>.04)a.light(vent+dir*37,tint*pre*1.37*power,diam*1.39);
        }
        if(archer)a.cell(o.gun,round%(o.gun<8?32:28),age);
        if(age<0&&(!archer||age<-.148f))continue;
        if(late<.65){
            if(archer){
                V vel=(where(phase,o.gun,start+.1f)*local-src)*10;
                // The outboard launch looks over the scout's bridge. Give all
            // cells in this rack the same high, cold ejection before turnover.
            float clear=o.gun==F(55)&&o.mark==K(10)?496.f:o.gun==C(2)&&o.mark==K(1)&&o.fire>280.f?626.f:0.f;
            V rise=h.b.y*(clear+r.f(231,637));
                V fan=h.b.z*(j%2?1:-1)*r.f(117,369);
                Deck::Flight route{src,target,vel,rise,fan,span};
                if(age<0){a.ejectArcher(vent,where(phase,o.gun,t).b,age,length(rise));continue;}
                V p=route.at(age);
                float k=.42+.64*s(length(a.eye-p),2021,11222);
                float glow=s(age,0,.083)*power;
                if(late<0){
                    a.archerBody(route,h.b,age,s(age,.005,.053),power);
                    a.spark(p,6.73f*k,EMBERS*glow);
                    a.line(p,route.at(age-.078f),3.51*k,EMBERS*glow*2.1,.73);
                    a.trajectory(src,target,p,2,true,o.gun,o.mark,seed);
                }
                for(int i=0;i<12;i++){
                    float u=age-i*.081f;
                    if(u<=.01f||u>span+.081f)continue;
                    float tail=glow*expf(-i*.277)*s(late,.62,-.1);
                    a.line(route.at(u),route.at(u-.082f),k*(5.21+i*.73),SUN*tail*.53);
                }
            }else{
                float u=age/span;
                V bend=norm3(cross(dir,Y))*(j%2?-1:1)+Y*.61;
                auto at=[&](float x){
                    x=sat(x);
                    V aim=src+(target-src)*x+(o.weapon==Torpedo?bend*(range*.116f*x*(1.f-x)):O);
                    if(o.gun>=FirstKet&&o.weapon==Torpedo){
                        // Use the axis of the projector to clear the leading
                        // lip before pitching across to the target ship.
                        float meters=range*x;
                        V d=h.b*(aft?Plasma::sternPort(0,local.z>0?1:-1):Plasma::throat(0,local.z>0?1:-1)).b.x;
                        float guide=s(meters,39,268);
                        return src+(aim-src)*guide+d*(1-guide)*meters;
                    }
                    return aim;
                };
                int n=o.weapon==Torpedo?5:1;
                float tail=std::min(.28f,(fast?373.f:navy?694.f:782.f)/range);
                V head=at(u);
                V tint=navy?ICE:fast?LILAC:ARC;
                float w=(fast?3.41:navy?5.91:9.36)*(.43+.61*s(length(head-a.eye),996,9996));
                float strength=(fast?1.12:1.94)*power*(hit?1.f:s(u,1,.71));
                if(u<1){
                    a.glow(head,w*8.21,tint*strength*.42,2);
                    a.glow(head,w*2.16,W*strength*2,3.1);
                    if(!fast)a.fx(5,head,{},w*28,tint*strength*.12,0,0,0,.019);
                    a.trajectory(src,target,head,1,true,o.gun,hit?o.mark:-1,seed);
                }
                for(int i=0;i<n;i++){
                    float v0=u-tail*float(i)/n,v1=v0-tail/n;
                    if(v0<0||v1>1)continue;
                    V x=at(v0),y=at(v1);
                    if(length_squared(x-y)<.0001f)continue;
                    float f=strength*expf(-2.71*i/n)*s(late,tail*span,0);
                    a.line(x,y,w*3.21f,tint*f*.44,n==1?.61:0);
                    a.line(x,y,w,(tint+.22*W)*f*4.11,n==1?.68:0);
                }
            }
        }
        if(late<0||!hit||punch||late>1.37)continue;
        Pose other=where(phase,o.mark,t);
        V contact=other*v0;
        float k=.49+.54*s(length(a.eye-contact),1201,7441);
        if(navy){
            if(phase==Harper&&o.mark==Day&&t>collapseAt){
                // Day has lost its shield. Sparks run down the plating.
                // Keep this appreciably smaller than the paired attack.
                V on=contact+dir*31;
                a.flare(on,78*k,late,.092,EMBERS,power);
                a.fire(on,23*k,late,.631,seed,EMBERS,0,power*.48f);
                a.eject(on,-dir,1.28,1.1,149,late,15,seed,SUN,0);
                continue;
            }
            if(j%3==0)a.shield(other,kind,v0,late,archer?.52:.72,(archer?.34:.63)*power);
            a.flare(contact,k*(archer?101:172),late,.108,LILAC,power*1.31);
            a.glow(contact,k*(archer?103:243),ICE*3.43*power*pulse(late,.026,.02,.094));
            if(!archer||j%3==1)a.eject(contact,-dir,1.6,1.8,179,late,17,seed,SUN,0);
        }else{
            float r=(o.mark>=F(0)?1:1.56)*(fast?27.6:52.4);
            a.flare(contact,r*2.18,late,.087,fast?ARC:SUN,power*1.22);
            a.fire(contact,r,late,fast?.51:.91,seed,W,0,power);
            a.eject(contact,-dir,1.47,2.63,133,late,fast?9:27,seed,EMBERS,0);
        }
    }
}


// The outer two frigates try to bracket K11. One gets a salvo off
// before the first hit. Her escort fires again through the debris.
constexpr Order outerFight[]={
    {C(5),K(7),Archer,106.83,6,5.81,.64,14},
    {K(7),F(14),Torpedo,108.32,2,3.26,.69},
    {K(3),F(11),Pulse,109.13,4,2.54,.73},
    {F(14),K(3),Archer,109.87,6,6.78,.77,8},
    {K(8),C(5),Pulse,110.71,6,3.08,.72},
    {K(5),F(9),Torpedo,111.24,2,4.14,.66},
    {C(6),K(1),Archer,110.28,8,4.53,.76,14},
    {K(3),F(20),Pulse,112.31,5,2.37,.73},
    {K(7),C(5),Pulse,113.72,5,2.24,.78},
    {K(11),F(55),Pulse,113.8,4,2.23,.74},
    {F(42),K(11),Archer,114.91,7,4.92,.82},
    {K(12),C(6),Torpedo,115.221,2,4.297,.73},
    {F(60),K(12),Archer,116.33,5,5.93,.66},
    {K(1),F(55),Pulse,116.66,4,1.76,.79},
    {F(55),K(11),Archer,117.493,6,5.082,.87},
    {F(42),K(11),Archer,118.833,5,5.111,.79,7},
    {K(11),F(42),Pulse,118.71,4,1.04,.71},
    {K(12),F(55),Pulse,119.173,4,1.627,.93},
    {K(11),F(42),Torpedo,120.144,1,1.423,.92},
    {F(63),K(11),Archer,120.69,4,5.186,.89},
    {K(7),F(35),Pulse,120.21,6,1.684,.81},
    {K(11),F(42),Torpedo,122.518,1,1.436,.97,1},
    {K(11),F(55),Torpedo,123.059,1,3.284,.69},
    {F(60),K(12),Archer,122.779,7,5.341,.72,5},
    {K(11),F(60),Pulse,124.28,5,1.938,.82},
    {K(1),C(3),Torpedo,124.43,2,3.22,.86},
    {K(11),F(63),Pulse,127.23,4,1.082,.71},
    {F(55),K(10),Archer,126.91,5,6.42,.64,0}
};
// While CA-08 is taking the three torpedoes, her consorts concentrate
// on the Ket beyond her. First volleys strip its shield. The wounded
// cruiser returns fire until the second wave reaches its port saddle.
constexpr Order inshore[]={
    {F(45),K(4),Archer,125.74,7,7.401,.81},
    {F(37),K(4),Archer,126.457,5,8.063,.89},
    {K(1),F(39),Pulse,129.31,6,2.297,.79},
    {K(3),F(37),Torpedo,129.477,2,4.35,.66},
    {K(4),F(16),Torpedo,129.892,1,5.241,.83},
    {K(5),F(52),Pulse,130.47,6,4.92,.77},
    {K(11),F(63),Torpedo,130.682,2,1.886,.86},
    {F(63),K(12),Archer,130.711,6,3.93,.91,4},
    {K(1),F(45),Pulse,131.07,4,2.411,.88},
    {K(2),F(35),Pulse,131.38,4,4.689,.94},
    {F(39),K(1),Archer,131.54,7,6.193,.78},
    {C(5),K(4),Archer,132.038,11,9.194,.89},
    {F(21),K(2),Archer,132.49,6,7.501,.67,10},
    {K(1),F(39),Torpedo,133.571,2,4.796,.86},
    {K(2),C(4),Pulse,134.914,5,4.26,.71},
    {K(5),F(16),Pulse,135.62,7,4.41,.71},
    {K(4),F(36),Pulse,135.318,5,3.713,.74},
    {F(16),K(1),Archer,136.67,6,7.981,.88},
    {F(38),K(7),Archer,137.053,4,6.17,.62},
    {K(4),F(37),Torpedo,137.31,2,6.19,.84},
    {K(7),C(4),Pulse,137.68,3,2.441,.6},
    {K(2),F(36),Pulse,138.23,4,3.91,.82},
    {K(6),F(37),Pulse,138.731,5,5.672,.84},
    {F(39),K(5),Archer,139.245,4,7.294,.71,7},
    {K(1),C(4),Torpedo,139.51,2,6.032,.91},
    {K(3),F(21),Torpedo,139.955,2,6.548,.78},
    {K(5),F(45),Pulse,140.521,5,4.443,.71},
    {F(37),K(3),Archer,140.714,7,7.645,.71,5},
    {F(36),K(2),Archer,141.42,5,7.478,.73},
    {C(4),K(1),Archer,142.183,7,7.419,.72,11},
    {K(2),F(38),Pulse,142.81,5,4.07,.78},
    {F(52),Penance,Archer,143.4,6,7.398,.84},
    {F(35),Penance,Archer,144.705,5,7.523,.91},
    {K(5),F(36),Torpedo,145.291,2,6.581,.72},
    {K(1),C(5),Pulse,145.927,6,3.843,.91},
    {K(2),F(52),Pulse,146.51,4,4.693,.91},
    {Day,F(16),Pulse,147.25,5,2.563,.88},
    {K(5),F(35),Pulse,148.409,6,4.942,.89},
    {K(3),F(37),Torpedo,146.105,2,4.71,.82},
    {Penance,F(52),Torpedo,150.462,1,4.208,.98},
    {F(36),Penance,Archer,148.56,6,5.302,.96,5},
    {F(52),Penance,Archer,149.69,5,4.131,.81,6},
    {K(1),F(35),Pulse,150.421,7,3.262,.77},
    {K(2),F(36),Torpedo,150.871,2,5.687,.79},
    {K(5),F(39),Pulse,151.191,5,3.886,.84},
    {Day,F(16),Pulse,152.343,5,2.611,.92},
    {Penance,F(36),Pulse,152.22,4,2.197,.76,2},
    {F(35),K(2),Archer,153.347,7,6.802,.92,5},
    {K(6),F(35),Torpedo,153.92,2,5.65,.91},
    {F(36),K(1),Archer,155.411,5,7.312,.92,11}
};


// The first echelon closes on opposing Kets. The other engages Day.
// Pulse batteries continue to provide a screen during the boarding action.
constexpr Order reinforce[]={
    {K(1),F(9),Pulse,182.483,5,4.111,.73},
    {K(2),C(3),Pulse,183.621,5,4.287,.89},
    {K(5),C(5),Torpedo,184.862,2,6.908,.91},
    {K(6),F(21),Pulse,185.417,7,4.712,.87},
    {K(3),F(11),Pulse,186.05,5,4.348,.96},
    {K(2),F(40),Torpedo,186.211,2,6.66,.83},
    {K(1),F(8),Torpedo,187.266,2,5.39,.97},
    {Day,F(25),Pulse,187.383,5,3.17,1.2},
    {K(10),F(36),Pulse,188.72,6,5.411,1.09},
    {K(8),F(57),Pulse,189.376,4,5.321,.86},
    {K(1),F(9),Pulse,190.41,7,4.323,.84},
    {K(2),F(4),Torpedo,190.71,2,6.12,.88},
    {K(3),F(11),Torpedo,191.462,1,4.791,.87},
    {K(6),F(13),Pulse,191.93,5,5.16,.84},
    {Day,F(9),Pulse,192.457,6,2.719,.86},
    {K(5),F(37),Pulse,192.62,4,3.44,.78},
    {K(8),C(2),Torpedo,193.672,2,7.374,.77},
    {K(3),F(19),Pulse,194.14,5,3.34,.91},
    {K(2),F(7),Pulse,194.66,5,3.71,.78},
    {K(5),C(6),Torpedo,195.27,2,3.566,.94},
    {K(10),F(36),Torpedo,195.377,2,6.71,.84},
    {K(1),F(2),Torpedo,196.12,2,4.961,.91},
    {Day,F(8),Pulse,197.21,5,3.19,.81},
    {K(3),F(34),Pulse,197.675,6,3.813,.79},
    {K(8),C(3),Pulse,198.69,7,3.61,.79},
    {K(5),F(53),Pulse,199.05,5,4.13,.98},
    {K(2),F(21),Pulse,200.031,5,2.821,.92},
    {K(6),C(5),Torpedo,200.629,2,5.13,.86},
    {Day,F(16),Pulse,201.825,6,2.616,.91},
    {K(3),F(0),Torpedo,202.734,1,5.419,.82},
    {K(1),F(3),Pulse,203.33,7,2.171,.96},
    {K(6),F(12),Pulse,204.147,5,3.117,.86},
    {K(8),F(49),Torpedo,205.14,2,5.264,.94},
    {K(1),F(17),Torpedo,206.51,2,3.06,.79},
    {K(3),C(3),Pulse,207.19,6,2.69,.76},
    {K(2),F(4),Pulse,208.572,4,2.739,.97},
    {K(5),F(40),Pulse,209.392,5,3.71,.96},
    {F(19),K(3),Archer,209.412,6,5.418,.92,6},
    {F(29),K(6),Archer,210.13,6,5.608,.88,6},
    {K(1),F(8),Pulse,210.31,4,1.915,.91},
    {K(6),F(5),Torpedo,211.814,2,3.7,.91},
    {F(41),K(1),Archer,211.89,5,3.816,.9,6},
    {K(3),F(1),Pulse,213.421,5,2.535,.86},
    {K(8),F(56),Pulse,214.83,5,3.97,.78},
    {K(2),F(49),Pulse,215.58,5,2.91,.89},
    {F(0),K(2),Archer,215.781,6,4.754,.81,6},
    {F(16),K(3),Archer,216.096,5,4.817,.93,6},
    {K(8),F(41),Pulse,217.91,5,2.634,.78},
    {K(3),F(24),Pulse,219.81,6,3.216,.93},
    // The scattered cruisers continue to engage the second echelon as 
    // the isolated carrier turns its projector on Feeling Lucky.
    {K(1),F(38),Pulse,234.838,6,4.617,.81},
    {F(31),K(1),Archer,235.669,9,5.191,.86,3},
    {K(5),F(11),Pulse,235.94,8,4.103,.98},
    {K(1),F(60),Torpedo,236.13,2,4.188,.89},
    {K(2),F(15),Pulse,236.773,8,4.16,1.29},
    {F(44),K(1),Archer,236.82,7,4.62,1.08,5},
    {K(8),F(26),Torpedo,237.41,1,4.188,.96},
    {F(24),K(1),Archer,238.07,6,5.171,.92,7},
    {K(3),F(9),Pulse,237.631,7,3.673,1.03},
    {K(2),F(48),Torpedo,237.83,2,4.389,1.1},
    {F(60),K(2),Archer,238.29,7,3.889,1.04,8},
    {K(5),F(12),Pulse,238.54,9,3.913,1.07},
    {K(6),F(20),Pulse,238.91,6,2.93,1.1},
    {F(15),K(10),Archer,239.039,5,3.824,.95,9},
    {K(1),F(4),Pulse,239.037,6,3.83,1.17},
    {K(2),C(4),Pulse,239.61,7,3.69,1.15},
    {K(5),F(23),Torpedo,240.21,2,3.61,.89},
    {K(1),F(47),Pulse,240.618,9,3.14,.94},
    {F(43),K(1),Archer,241.09,6,4.66,.92,7},
    {K(2),F(12),Pulse,241.76,7,2.103,1.11},
    {K(8),F(65),Torpedo,242.16,2,4.19,1.21},
    {K(5),C(4),Torpedo,242.426,2,3.619,.87},
    {F(24),K(3),Archer,242.84,7,4.217,.98,13},
    {K(2),F(48),Pulse,243.309,9,3.56,1.29},
    {K(3),F(26),Pulse,243.734,9,2.697,1.03},
    {F(56),K(1),Archer,244.231,6,4.93,1.1,7},
    {F(0),K(3),Archer,244.432,6,4.39,1.14,8},
    {K(2),F(56),Torpedo,244.634,2,3.183,1.24},
    {K(1),F(34),Pulse,244.976,7,3.52,.94},
    {K(3),C(2),Pulse,245.304,6,2.941,1.31},
    {K(2),F(12),Pulse,245.381,7,3.179,1.1},
    {F(4),K(1),Archer,245.77,7,4.13,1.04,4},
    {K(5),F(26),Pulse,246.036,7,3.134,1.12},
    {K(6),F(61),Torpedo,246.432,1,3.57,1.02},
    {K(1),F(44),Pulse,247.026,9,3.61,1.27},
    {F(21),K(2),Archer,247.427,9,5.175,1.21,7},
    {K(8),F(26),Torpedo,247.651,2,3.317,.98},
    {K(6),F(18),Pulse,247.831,9,3.512,1.09},
    {K(3),F(26),Pulse,248.41,7,3.179,1.04},
    #include "engagement.inc"
};
inline void populate(Battle& a,Phase area,float t){
    stage(a,area,t);
    if(area!=Harper)for(auto& o:outerFight)volley(a,area,t,o);
    if(area!=Harper)for(auto& o:inshore)volley(a,area,t,o);
    // The first shots in Harper's engagement have already left the
    // guns before the focus move. Evaluate them in either camera phase.
    float u=area==Harper?t:t+17.28f;
    if(u>reinforce[0].fire-.6f)for(auto& o:reinforce)volley(a,Harper,u,o);
    for(auto& g:scars)damage(a,area,t,g);
}
inline void fold(Battle& a,float t){
    populate(a,t<130.64f?Outer:Screen,t);
}
inline void corridor(Battle& a,float t){
    Battle b(t);auto tr=origin();b.eye=tr*a.eye;b.aim=tr*a.aim;
    populate(b,Outer,t);
    Basis inv={tr.b.inv(X),tr.b.inv(Y),tr.b.inv(Z)};
    b.rebase({inv*(-tr.p),inv});
    a.background(b);
}
inline void net(Battle& a,float t){populate(a,Harper,t);}
}

