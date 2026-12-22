#pragma once
#include "invasion.hpp"
#include "cues.hpp"
#include "departure.hpp"
void warhead(Battle& a,Pose rig,float phase,float heat,float speed=1,int casting=0){
    a.obj(BOMB,rig,{heat,phase,0,-709},{},{},true,casting);
    auto end=rig*Pose{{.967,.714,0},ry(.3f+phase*speed)};
    a.obj(SPINDLE,end,{heat,phase,0,-709});
    V lens=end*(Y*.157);
    a.glow(lens,.23,v(4,.071,.014)*heat*.037);
    a.fx(5,lens,{},1.17,v(4,.23,.03)*heat*.089,0,0,0,.008);
    a.light(lens+end.b.y*.067,v(3,.17,.014)*heat*.32,.123);
    a.light(rig*v(.23,.839,.19),v(1.92,.74,.111)*heat*.27,.52);
    for(int j:{-1,1}){
        V p=rig*v(-.238,.446,j*.923);
        a.glow(p,.694,ARC*.0138);
        a.light(p+rig.b.z*j*.107,ARC*.374,.171);
    }
}
void countdown(Battle& a,float t){
    a.sun=norm3(v(-.46,.34,-.78));a.power=.043;a.exposure=.89;a.bloom=1.17;a.stars=0;
    a.span=6.37;a.weave=.0014;a.blue=.62;
    float u=lin(t,78.32,82.64);
    float phase=u*1.4f+u*u*u*6.24;
    float heat=.123f+.27f*s(u,.1,.62)+(.12f+.49f*s(u,.41,.81))*sq(.5+.5*cosf(phase*2.29));
    heat=fmaxf(heat,s(u,.71,.92)*.97f);
    Pose rig={v(0,-.004,0),ID};
    // An unbroken move into the firing spindle. The optical axis lands
    // 44.1% across and 51.7% down, matching the exterior reactor centre.
    float push=s(u,.29,.977),rush=s(u,.701,.978);
    V hub=rig*v(.967,.876,0);
    V from=v(-3.83+1.72*u,3.41-.57*u,5.21-1.68*u);
    V high=v(-1.11,2.53,1.31);
    V eye=(from*(1.-push)+high*push)*(1.-rush)+v(.214,1.688,.54)*rush;
    V aim=v(.042,.154,0)*(1-push)+(hub+Y*.034)*push;
    a.frame(eye,aim,62-8*push-15*rush,-.172+.237*push-.224*rush);
    a.off={-.1187f*rush,-.014f*rush};
    a.iris=.046-.029*push;
    a.focus=length(eye-(aim+v(.47,.29,.0)*(1.-push)));
    a.shake=.0032*heat*(1.-rush);
    a.weave=.0021*(1.-rush);
    a.obj(LOCKER,{},Q{0,1,0,-709});
    warhead(a,rig,phase,heat,.52);
    a.light({.64,2.01,-2.77},ICE*2.37,2.37);
    a.light({-2,1.14,-.26},v(.29,.46,.73)*.77,.72);
    a.light({1.56,.174,2.09},v(.51,.62,.88)*1.24,1.68);
    a.light({-2.61,.51,1.81},v(.61,.69,1)*1.84,1.38);
    a.light({-3.1,1.24,1.38},v(3.2,.16,.05)*pulse(fmodf(t,1.f),.4,.18,.27),1.31);
    for(int j=0;j<4;j++){
        V p=v(-2.91+j*2.33,2.69,-4.53);
        float alarm=sq(.5+.5*sinf(8.7*t+.61*j));
        a.glow(p,2.03,v(1,.051,.013)*alarm);
        a.light(p+Z*.21,v(1.81,.2,.05)*alarm,1.32);
    }
    for(int j:{-1,1})a.eject(v(j*2.4,1.18,-2.64),-Y,.76,.004,2.21,fmodf(t+j*.71f,1.93f),38,181+j,EMBERS,0);
    // First a dielectric arc under the switch, then energy floods the
    // compartment. The light strikes the thorns before it reaches the lens.
    float ignition=s(t,82.37,82.569);
    float white=s(t,82.472,82.638);
    float b=t-82.495f;
    const V radiance=ICE*.94+LILAC*.11;
    if(ignition>0){
        a.light(hub+Y*.066,radiance*ignition*3.12,.162+white*.59);
        a.light(hub+Y*.244,ARC*white*2.6,1.73);
        a.glow(hub+Y*.034,.096+white*1.61,radiance*ignition*2.1,2);
        a.fx(5,hub+Y*.045,{},1.18+white*1.74,radiance*ignition*.48,0,0,0,.012);
        for(int j=0;j<9;j++){
            V d=ry(j*tau/9).x;
            V p=hub+.021*d;
            for(int k=0;k<6;k++){
                V q=hub+d*(.021+ignition*(k+1)*.041)+Y*(.018+ignition*.051*cosf(k*2.7+j*.35+t*117));
                a.line(p,q,.0032,ARC*ignition*2.57);
                p=q;
            }
        }
        a.fire(hub+Y*.056,.34,b,.29,381,radiance,1,1.6);
        a.eject(hub,Y,3.1,.0014,2.5,t-82.4,141,783,ICE,0);
        a.flash=.334*white;
        a.exposure*=1.-.47*white;
        a.bloom=1.15+.58*ignition;
    }
    Rng g(4318);
    for(int i=0;i<131;i++){
        V p=g.box(v(4,1.3,2))+v(.37,.46,0)+g.dir()*u*.83;
        a.glow(p,g.f(.003,.014),g.i(4)?SUN*.35:FIRE*.87);
    }
}

void reactor(Battle& a,V center,V axis,float size,float b,int seed){
    if(b<-.34||b>11)return;
    float rise=s(b,-.27,.041),glare=pulse(b,.03,.048,.151);
    V radiation=ARC*.54+LILAC*.67;
    a.glow(center,size*(.13+rise),radiation*(rise*expf(-std::max(0.f,b)*3.2f)));
    a.flare(center,size*2.28,b,.16,ICE,2.8);
    a.light(center+axis*size*.14,radiation*(glare*4+rise*.83)*s(b,2.1,.33),size*2.5);
    if(b<0)return;
    a.fire(center,size,b,1.57,seed,ICE*.82+LILAC*.45,1,1.4);
    a.fx(7,center,{},size*(.19+2.78*powf(sat(b),.49f)),radiation*2.1*expf(-b*4.4),b,seed);
    // Light, ionised gas and solid ejecta arrive at different times.
    a.blast(center,axis,size*.63,b-.24,seed+13,2.56,12,116);
    a.blast(center-axis*size*.33,-axis,size*.48,b-.61,seed+98,2.77,8,91);
    a.eject(center,axis,5.2,12,size*4.11,b,334,seed+517,ICE);
    a.eject(center,axis,4.6,23,size*1.62,b-.17,181,seed+146,EMBERS);
    a.eject(center,-axis,5.4,15,size*2.33,b-.33,234,seed+15,EMBERS);
    Rng r(seed);
    for(int j=0;j<35;j++){
        V d=r.dir();
        float u=b-r.f(0,.31),v=r.f(.34,1.2);
        float radius=size*r.f(.06,.18);
        if(u>0&&u<3.9){
            V end=center+d*size*v*(.11+.66*u);
            float alpha=s(u,3.9,.64)*s(u,0,.13);
            a.fx(4,end,{},radius*(.54f+u),V{.112,.094,.085},u*.57,seed+j,alpha*.57);
            if(j%4==0)a.fire(end,radius,u,1.43,seed+j);
        }
    }
}
void sundered(Battle& a,Pose station,int num,float b,int lod){
    if(b<0){
        if(num==143){
            float fail=1-s(b,-.87,-.19);
            a.obj(MALTA,station,{.36f*fail,1,0,143},{},{},true,lod);
            for(int j=0;j<3;j++)pointRig(a,j,140.24f);
        }else{
            a.platform(station,num,lod,.056);
        }
        return;
    }
    V centers[]={{0,513,0},{0,199,0},{0,-435,0},{0,-177,0},{0,0,0},{0,0,218},{0,0,-218},{-201,0,0},{201,0,0}};
    Rng rng(571+num);
    for(int i=0;i<9;i++){
        float m=std::max(0.f,b-rng.f(.012,.16));
        V local=centers[i],center=station*local;
        V normal=norm3(station.b*local+88*rng.dir());
        V velocity=normal*rng.f(48,94)+rng.dir()*32;
        if(i==0)velocity*=.77;
        float aRot=rng.f(.117,.392)*m*(i==0?.55:i==2?.77:1.);
        Basis basis=axis(rng.dir(),aRot)*station.b;
        Pose piece={center+velocity*m-basis*local,basis};
        a.obj(WRECK+i,piece,{0,0,b,(float)num},q(O,44*s(b,0,.42)),q(X),true,lod);
        // Leave ragged strips of white-hot structure in the frame long after
        // the flash. Each ember inherits the tangential velocity of its parent.
        if(b>.46){
            Rng cinders(2613*num+i*3161);
            float brightness=s(b,.46,1.37)*(.12+.73*expf(-b*.167));
            V severance=i==0?Y*313:i==1?Y*146:i==2?-Y*288:i==3?-Y*127:local*.71;
            V cut=piece*severance;
            float flash=.44+.16*sinf(b*6.71+i*31)+.111*sinf(7.14*b+i*7.314);
            float energy=brightness*(flash+.62*pulse(b,4.87+.933*i,.074,.65));
            a.glow(cut,167,EMBERS*(energy*.61),2);
            a.light(cut+piece.b.z*22,EMBERS*energy*.46,77);
            if(i<4||i==6)for(int j=0;j<(i%2?1:3);j++){
                V edge=severance+v(cinders.sym(27),cinders.sym(9),cinders.sym(38));
                V jet=norm3(cinders.dir()-norm3(local)*.44);
                V point=piece*edge;
                V now=piece.b*jet;
                float speed=cinders.f(.59,1.27);
                float u=b*speed+cinders.f(0,2);
                float k=u-floorf(u);
                float r=cinders.f(9,34);
                a.fire(point+now*r*(.71*k+.56),r*1.42,k,1.02,i*110+j,SUN,0,energy*1.49);
                a.glow(point+now*r*.94,r*2.17,EMBERS*(.47*energy),4);
                for(int h=0;h<5;h++){
                    float p=fractureGroup(local)+b*cinders.f(.46,.81)+cinders.f();
                    float age=(p-floorf(p))*2.1;
                    V scatter=now*cinders.f(44,167)+cinders.dir()*38;
                    V at=point+scatter*age;
                    V col=(h==1?SUN:EMBERS)*brightness*s(age,0,.21)*s(age,2.09,.89);
                    a.line(at,at-scatter*.068,2.09,col*1.27,1);
                    a.glow(at,6.07,col*.74,1.64);
                }
            }
        }
        V root=piece*(local*.79f);
        float age=b-.14-.163*(i%4)-(num==144?(.16f*sin(i*2.1f)+.07f):0);
        if(i<4||i==7){
            a.blast(root,normal,num==144?92:79,age,441+i+num,1.87,4,41);
            if(b<2.3)a.eject(root,-normal,2,2.1,106,b,38,i,EMBERS);
        }
        if(num==143&&(i==0||i==6))
            a.blast(piece*local,station.b.z,107,b-1.93+.067*i,113+i,2.17,7,81);
        if(num==144&&(i==2||i==5||i==8))
            a.blast(piece*local,normal,108+8*i,b-.806-.168*i,673+i,1.83,6,67);
    }
}
// The local scene is exactly the approach view translated to the Cairo datum
// and transformed by the same rigid rotation as the camera, Sun and planet.
void fallenBatteries(Battle &shot,float t){
    Battle a(t);
    float b=t-maltaBeat,d=t-athensBeat;
    float pan=s(t,84.61,86.87),reveal=s(t,87.04,89.33);
    V center=malta.p*(1-pan)+athens.p*pan;
    auto raw=[&](V p){return rollDeck*(p-cairo.p);};
    V subject=raw(center);
    shot.sc=subject*(1-reveal)+shot.sc*reveal;
    shot.iris=(1.63+pan*.61)*(1-reveal)+shot.iris*reveal;
    shot.focus=length(shot.eye-subject)*(1-reveal)+shot.focus*reveal;
    shot.span=(1317+895*pan)*(1-reveal)+shot.span*reveal;
    shot.shake+=.028*pulse(b,.108,.104,.36)+.006*pulse(b,.56,.37,.64)+.021*pulse(d,.122,.12,.38);
    float peak=pulse(b,.079,.093,.38)+pulse(d,.069,.085,.36);
    shot.exposure*=1-.73*peak;
    shot.flash+=pulse(b,.012,.036,.054)*.49f+pulse(d,.036,.038,.084)*.59;
    reactor(a,malta.p,Y,402,b,18);
    reactor(a,athens.p+athens.b*v(29,-71,14),Z,389,d,482);
    if(d>0){
        // The rear capacitors fail in succession. The second barrel carries
        // on tumbling in silhouette against its own salvo of ejecta.
        for(int j=0;j<4;j++){
            V point=athens*v(0,-121-91*j,7.77*j);
            a.blast(point,athens.b.z,66+12*j,d-.15-.092*j,344+j,1.41,3,48);
            a.eject(point,-X,.67,3.4,472,d-.09-.091*j,49,54+j,SUN);
        }
    }
    sundered(a,malta,143,b,t<99.21?0:1);
    sundered(a,athens,144,d,t<99.21?0:1);
    // Survivors travel independently through both detonations.
    wings(a,t+70.56f,false);
    for(int j=0;j<nTicks;j++)vacate(a,j,t,1);
    auto rotate=[&](Q point,bool relative=false){
        V p=v(point.x,point.y,point.z);
        return q(relative?rollDeck*p:raw(p),point.w);
    };
    for(auto &p:a.placements){
        Object &o=p.obj;
        o.x=rotate(o.x,true);o.y=rotate(o.y,true);o.z=rotate(o.z,true);
        o.origin=rotate(o.origin);
        shot.placements.push_back(p);
    }
    for(auto &light:a.lights){
        light.pos=rotate(light.pos);
        shot.lights.push_back(light);
    }
    for(auto &e:a.effects){
        e.a=rotate(e.a);e.b=rotate(e.b);
        shot.effects.push_back(e);
    }

}
