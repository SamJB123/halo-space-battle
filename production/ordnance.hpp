#pragma once
#include "stage.hpp"
#include "magazine.hpp"
constexpr V ARC={.22,1.24,3.2},EMBERS={3.2,.82,.12},FIRE={1,.43,.09},LILAC={1.34,.28,3.1},ICE={.52,.79,1},SUN={1.,.91,.72};
struct Battle : Stage {
    using Stage::Stage;
    void spark(V a,float size,V color,float scale=1){
        glow(a,size*2.7f,color*.23f,2);
        glow(a,size,color*1.87f,5);
        fx(5,a,a,size*8.2f,color*.21f,0,0,0,.017*scale);
    }
    void beacon(V a,float size,V color){
        glow(a,size,color*.066f,7.f);
        fx(5,a,a,size*3,color*.028,0,0,0,.017);
    }
    void portExhaust(V p,V flow,V bright,float tap,float slot){
        // Injection starts at the inner throat. Shortening the gas
        // column as pressure drops keeps the last misfire inside the rim.
        V exit=p+flow*(11.f+tap*42.f);
        fx(14,p,exit,6.1,bright*1.39,time,73+3.79*slot,1);
        glow(p+flow*2.43,16.1,bright*.77,2.56);
        glow(p+flow*8.49,39.1,bright*.213,3.14);
        glow(p+flow*11.37,81.37,bright*.055,2.71);
        fx(5,p,p,173,bright*.092,0,0,0,.012);
        light(p+flow*7.26,bright*1.73,16.17);
    }
    void plume(Pose pose,V origin,float width,float reach,float throttle,V color){
        V p=pose*origin,dir=-pose.b.x;
        float amp=throttle*(1+.063*sinf(time*54+p.y*.0007));
        if(width>4.7){
            // Propulsion plumes are volumes clipped on the moving steel.
            // The lens component is deliberately much less concentrated.
            glow(p,width*3.55,color*amp*.081,3.1);
            fx(5,p,p,width*11.7,color*.044*amp,0,0,0,.018);
            fx(14,p,p+dir*reach*(.54+amp*.46),width*1.243,color*amp*.93,time,51+width,1);
            return;
        }
        glow(p,width*3.85,color*amp*.117,5);
        fx(5,p,p,width*13,color*.068*amp,0,0,0,.021);
        fx(6,p,p+dir*reach*(.51+amp*.49),width*1.5,color*amp*.86,time,51+width,5.1);
    }
    // A missile and its fading luminous wake coexist. The camera may
    // resolve the motor, then only the trail, and later the motor again.
    void ejectArcher(V socket,Basis axes,float age,float loft){
        if(age<-.148f||age>=0)return;
        float ram=Deck::ram(age,loft);
        obj(ARCHER,{socket+axes.y*ram,face(axes.y,axes.z)},{ram,0,0,-709});
    }
    void archerBody(const Deck::Flight& f,Basis basis,float age,float power,float strength=1.f){
        V p=f.at(age),dir=f.course(age);
        Pose rocket={p,face(dir,basis.z)*rx(1.29f*age)};
        obj(ARCHER,rocket,{0,power,0,-709});
        float plumeKey=s(length(eye-p),1400,521);
        if(plumeKey>0){
            plume(rocket,-X*.33,.711,12,power,EMBERS*(1.37*plumeKey*strength));
            light(p-dir*1.6,EMBERS*(power*.81*plumeKey*strength),5.97);
        }
    }
    void craft(int id,Pose pose,int lod=0,float throttle=1,float code=-1,Q hit={},Q path={},float damage=0,float charge=0){
        if(id==MARATHON)obj(OUTFIT,pose,{0,throttle,damage,0},hit,path,true,lod);
        obj(id,pose,Q{charge,throttle,damage,(id==LONGSWORD||id==PELICAN||id==SERAPH||id==BOARDER)?-709:code},hit,path,true,lod);
        if(path.w>0||throttle<=0)return;
        for(float k:{-1.f,1.f}){
            if(id==STALWART){
                plume(pose,v(-238,17,55*k),8.91,123,throttle,EMBERS);
                plume(pose,v(-209,14,19*k),5.38,71,throttle,EMBERS);
                beacon(pose*v(218,45,11*k),5,k<0?FIRE:ARC);
            }
            if(id==MARATHON){
                bool survivor=code==71&&path.w<0;
                float frame=survivor?luckyExposure(damage):0.f;
                float change=s(frame,3307,3354);
                V center=v(-578,23+k*66,0);
                float core=1.f-s(frame,3307,3376);
                V cold=v(.679,1.327,2.758);
                if(core>0)plume(pose,center+X*7,41,344,throttle*core,cold);
                if(change>0&&frame<3424){
                    for(int i=0;i<20;i++){
                        float feed=returnPressure(frame,i,k>0);
                        if(feed<=0)continue;
                        float tap=change*feed*(.87+.071*sinf(.769f*frame+13*i)+.097*cosf(frame*.49f+7*i));
                        V aperture=center+60.75f*(X*.246f+(rx((i+.5f)*tau/20)*Y)*.826f);
                        V p=pose*aperture;
                        V bright=v(.628,1.386,2.919)*tap;
                        V flow=-pose.b.x;
                        portExhaust(p,flow,bright,tap,float(i));
                    }
                }
                for(int j:{-1,1}){
                    float aux=throttle;
                    if(survivor){
                        float bias=j<0?1.f-s(frame,3406,3427):1.f-s(frame,3340,3381);
                        aux=aux*(1-change)+bias*change*(.84f+.085f*sinf(frame*.336f+2.3f*k));
                    }
                    if(aux>0)plume(pose,v(-503,23+k*38,88*j),14.1,148,aux,v(.577,1.24,2.581));
                }
            }
            if(id==KET){
                plume(pose,v(-862,-30,136*k),36,126,throttle,LILAC*.52+ARC*.47);
                plume(pose,v(-885,-30,47*k),19,119,throttle,ARC*.71);
            }
            if(id==SYFON){
                plume(pose,v(-2650,36,204*k),101,460,throttle,ARC);
                plume(pose,v(-2553,18,346*k),46,301,throttle,LILAC);
            }
            if(id==LONGSWORD)plume(pose,v(-28.92,-.42,8.06*k),2.05,22.6,throttle,EMBERS);
            if(id==BOARDER)plume(pose,v(-30,0,5*k),3.7,24,throttle,LILAC);
            if(id==PELICAN)plume(pose,v(-15.66,1,5.8*k),.74,7,throttle,ARC);
            if(id==SERAPH)plume(pose,v(-9,0,4*k),1.24,24,throttle,LILAC);
        }
    }
    void platform(Pose p,int station=142,int lod=0,float charge=0,Q hit={},float damage=0,bool liveDock=false){
        obj(CAIRO,p,{charge,1,damage,(float)station},hit,{0,1,0,0},true,lod);
        for(int i=0;i<2;i++)for(int k:{-1,1}){
            if(liveDock&&i==1&&k==-1)continue;
            auto bay=p*Berth::chamber(i,k);
            obj(AIRLOCK,bay,{.09,0,0,(float)station},{},{},true,2);
        }
        for(int i=0;i<4;i++){
            auto b=ry(PI*.5*i);
            beacon(p*(b*v(49,706,19)),15,v(4,.13,.08)*(.47+.39*sinf(time*5)));
            beacon(p*(b*v(264,2,31)),12,v(3,.17,.075));
        }
        if(charge>.001){
            V a=p*(Y*std::min(712.f,charge*853));
            glow(a,155,ARC*charge*.096f);
            V b=p*(Y*721);glow(b,104,ARC*(.032+charge*charge*.42f),.7);
            light(b,ARC*sq(charge)*.68,53);
        }
    }
    void wake(V p,V dir,float size,V c,float seconds){
        fx(3,p,p+dir,size,c,seconds,41,length(dir)/size*.46);
    }
    // Debris keeps travelling after the light has gone. Ballistic in vacuum with no drag.
    void eject(V p,V axis,float spread,float radius,float speed,float age,int n,int seed,V color=FIRE,float hull=1){
        if(age<-.25||age>14)return;
        Rng r(seed+271);
        for(int i=0;i<n;i++){
            float a=age-r.f(0,.26);
            V dir=norm3(axis+r.dir()*spread);
            float velocity=speed*r.f(.12,1.1),metal=r.f(),size=radius*powf(r.f(),2.8f);
            float duration=r.f(.28,1.79);
            V rot=r.dir(),offset=r.dir()*radius*2;
            V pt=p+offset+dir*velocity*a;
            if(a<=0)continue;
            if(metal>.78f&&size>.64&&hull>0){
                Basis b=::axis(rot,i*17+a*(.4+3*metal));
                obj(DEBRIS,{pt,b.scale(W*size*hull)},{0,0,0,-2},{},{},false);
            }
            float u=std::max(0.f,1.f-a/duration);
            if(!u)continue;
            V heat=color*(.3f+u*5.8f);
            float w=(radius<.2f?radius*1.17f:.32f+radius*.019f)*(1+metal);
            if(metal<.79f){
                line(pt,pt-dir*velocity*std::min(.132f*metal+.009f,a),w,heat*1.1,1);
                glow(pt,w*3,heat*.47,2);
            }else glow(pt,w*5,heat*.26,2);
        }
    }
    void fire(V p,float r,float age,float span,int seed,V tint=W,int plasma=0,float power=1){
        float a=age/span;
        if(a<=0||a>=1.56)return;
        float radius=r*powf(sat(a),.42f)*1.5;
        float opacity=s(a,1.5,.58)*s(a,0,.05);
        fx(2,p,p,radius,tint*power,a,seed,opacity,plasma);
        glow(p,radius*1.5,(plasma?tint:FIRE*tint)*opacity*(.22f+1.9f*expf(-a*5))*power);
    }
    void flare(V p,float extent,float age,float dur,V c=SUN,float intensity=1){
        float f=pulse(age,0,.026,dur);
        if(f<.001)return;
        spark(p,extent*.51,c*f*intensity*2);
        glow(p,extent*2.6,c*f*.33f*intensity);
        fx(5,p,p,extent*7,c*f*intensity*.29,0,0,0,.008);
    }
    void blast(V p,V normal,float radius,float age,int seed=1,float dur=2.5,int n=9,int chips=132,V drift=O){
        if(age<-.06||age>dur*3+4)return;
        Rng r(seed+883);
        V center=p+normal*radius*.12+drift*age;
        float kick=pulse(age,0,.042,dur*.121f);
        float burn=s(age,0,dur*.14)*s(age,dur*1.5,dur*.15);
        V a=center+normal*radius*.33;
        light(a,EMBERS*(kick*3.9f+burn*.67f),radius*2.21);
        flare(center,radius*2.37f,age,dur*.072f,SUN,1.54f);
        glow(center,radius*3.62f,EMBERS*burn*.063f);
        for(int i=0;i<n;i++){
            float t=age-r.f(.01f,dur*.31f);
            V offset=r.dir(),to=p+(offset+normal*.64f)*radius*.22+drift*age;
            V speed=(normal*.33f+offset)*radius*r.f(.29,.94)/dur;
            V current=to+speed*t;
            float rad=radius*r.f(.16,.51);
            float life=dur*r.f(.45f,1.38f);
            fire(current,rad,t,life,r.i(143),W,0,r.f(.56,1.37));
            if(i%2==0&&t>.12&&t<life*2.2){
                float hide=s(t,0,life*.5f)*s(t,life*2.2,life*.58);
                fx(4,current,{},rad*(1.31+t/life),V{.097,.071,.051},t/life,seed+i*39,hide*.44);
            }
        }
        fire(center+normal*radius*age/dur*.31,radius*.81,age,dur,seed);
        eject(p+drift*age,normal,.99,radius*.099,radius*3.3/dur,age,chips,seed);
    }
    void slug(V p,V dir,float radius,float len,float intensity,V c=SUN){
        dir=norm3(dir);
        V e=p-dir*len;
        line(p,e,radius*2.6f,c*intensity*1.2f,.97);
        line(p,e,radius*.56f,c*intensity*19,.84);
        wake(p,e-p,radius*5,c*.37f*intensity,time);
        spark(p,radius*3,c*intensity*3.1,1.3);
    }
    void shot(V a,V b,float start,float speed,float width,float len,V col,float intensity=1){
        V d=norm3(b-a);
        float t=(time-start)*speed;
        trajectory(a,b,a+d*std::clamp(t,0.f,length(b-a)),1,t>0&&t<length(b-a));
        if(t<=0||t>length(b-a)+len)return;
        V p=a+d*std::min(length(b-a),t),end=a+d*std::max(0.f,t-len);
        line(p,end,width*3,col*intensity,.53);line(p,end,width,col*intensity*5,.57);
        glow(p,width*5,col*intensity*.39,3);
    }
    void mac(Pose gun,float start,float length=14500,float velocity=18900,float scale=1,float distance=-1){
        float t=time-start;V p=gun*(Y*722),d=gun.b.y;
        float charge=s(t,-1.67,-.05)*s(t,.13,.0);
        float flash0=pulse(t,0,.035,.135);
        if(t<-.9||t>3.5)return;
        glow(p,157,ARC*(.18*charge+flash0*2.3),3);
        light(p+d*39,(ARC+SUN*1.85)*flash0*6,410);
        flare(p,311*scale,t,distance<0?.121:.063,ICE,3.7);
        if(t<0)return;
        float dist=distance<0?velocity*t:distance;
        V a=p+d*std::min(length,dist);
        if(distance<0&&t<length/velocity)slug(a,d,11*scale,std::min(dist,1391.f),3.2,ICE);
        V b=p+d*std::min(dist,distance<0?15340.f:1385.f);
        if(distance<0){
            line(p,b,23*scale*sqrtf(.5+t*10),ICE*expf(-t*7.3f)*1.95);
            wake(p,b-p,(32+t*124)*scale,ICE*(flash0*3+.14*expf(-t*1.8)),t);
        }
        for(int j=0;j<3;j++){
            float k=t-j*.038;
            if(k<=0||k>1.43)continue;
            if(distance<0)fire(p+d*(56+j*74+k*180),107*scale,k,1.4-j*.17,47+j,ICE,1,.71f);
        }
        eject(p,d,.69,7,710,t,146,71,ICE,0);
    }
    // A localized wave on a three-dimensional energy shield
    void shield(Pose ship,Veil::Class kind,V contact,float age,float life,float brightness=1,bool failing=false){
        float t=age/life;if(t<0||t>1)return;
        V local=Veil::field(kind).nearest(contact);
        float span=kind==Veil::Syfon?2733:kind==Veil::Ket?941:12;
        obj(SHIELD,ship,{t,brightness,float(kind),failing?1.f:0.f},q(local,span),{},false,int(kind));
        light(ship*local,LILAC*pulse(t,0,.1,.18)*2,span*.19f);
    }
    // Incomplete bays, buckled armour and severed pipes. Direction here is
    // the side of the break to which each remnant is attached.
    void splinters(Pose part,V point,int id,float k,float age){
        float u=id==STALWART?.356f:1.f;
        Rng r(id*1772+(k<0?1:2));
        for(int i=0;i<187;i++){
            float a=r.f(0,tau);
            float d=r.f(45,108);
            V rim=v(0,sinf(a),cosf(a));
            V p=point+u*(rim*d+X*k*r.f(13,76));
            if(id==STALWART){
                p.y-=1.7f;
                p.z-=18;
                if(p.y>20||p.y< -36||fabs(p.z)>37)continue;
            }
            float length0=r.f(7,42),w=1.16+powf(r.f(),2.2f)*13.3f;
            float release=r.f(.13,.87);
            float bend=s(age,release,release+.58f);
            V dir=norm3((-k*X)+rim*r.sym(.56f)+r.dir()*.53f*bend);
            V tip=p+dir*(length0*.52f*u);
            Basis b=face(dir,rim)*rx(r.sym(.61f));
            obj(DEBRIS,part*Pose{p,b.scale(v(length0,w*.28f,w)*u)},{0,0,age,-1},{},{},true);
            if(i%6==0)line(part*p,part*tip,u*r.f(.33,1.12),EMBERS*r.f(.07,.89));
            if(i%11==2){
                V c=tip;
                for(int j=1;j<=4;j++){
                    V next=c+dir*u*4.3f+rim*(j-1)*bend*.76f*u;
                    line(part*c,part*next,.96f*u,EMBERS*(.091f+.107f*sin(j*.9f)));
                    c=next;
                }
            }
            if(i%43==11){
                // Secondary fires travel with the rotating hull.
                float b0=age-.49f-r.f(0,1.5);
                V w0=part*tip;
                fire(w0,23*u,b0,1.63f,355+i,W,0,.78);
                if(b0>0){
                    glow(w0,u*49,SUN*(.61*expf(-b0*2)),3);
                    eject(w0,part.b*rim,.86,.83*u,146*u,b0,36,443+i,SUN,0);
                }
            }
        }
    }
    // Slice the same model twice about a rough fracture plane. Translation and tumble are around the wound.
    void split(int id,Pose ship,V point,V axis,float age,float size,float speed,int lod=0){
        if(age<0){craft(id,ship,lod,.91);return;}
        float t=std::max(0.f,age-.29f);
        float hole=size*(.23+.72*s(age,0,.21)+.28*s(age,.26,1.4));
        for(float k:{-1.f,1.f}){
            Basis b=ship.b*rx(t*k*.092f)*rz(t*k*.032f)*ry(t*k*.044f);
            V move=ship.b*(v(.32,.61,.28)*k+v(.7,.19,0))*t*speed;
            V pos=ship*point+move-b*point;
            float feed=s(age,1.84,.16);
            if(id==STALWART||id==MARATHON){
                float surge=.54f+.46f*sinf(age*77+sin(age*33)*3.01f);
                feed=s(age,1.81,.57)*(.31f+.68f*surge)*s(age,1.76,1.44);
            }
            if(id==STALWART||id==MARATHON)splinters({pos,b},point,id,k,age);
            craft(id,{pos,b},lod,feed,-1,q(point,hole),q(norm3(axis),k),age);
            if(lod<2&&(id==STALWART||id==MARATHON||id==KET))obj(id==KET?KET_FRAME:id==STALWART?FRIGATE_FRAME:CRUISER_FRAME,{pos,b},{0,0,age,-8},q(point,id==KET?hole:hole*.394f),q(norm3(axis),k),false,lod);
        }
    }
};

