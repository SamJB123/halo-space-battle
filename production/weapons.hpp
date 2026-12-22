#pragma once
#include "roster.hpp"
void torpedo(Battle &a,V p,V dir,float r,float strength=1,V tint=LILAC){
    float t=a.time;
    V d=norm3(dir),up=tangent(d),right=cross(d,up);
    a.glow(p,r*3.8,tint*.31*strength,2.);
    a.fx(2,p,{},r*1.59,tint*strength,.25+.044*sinf(12*t),1,.94,1);
    a.light(p,tint*strength*3.71,r*7.3);
    a.wake(p,-d*8*r,r*1.66,tint*strength*2.3,t*2);
    a.fx(5,p,{},r*19,tint*.21*strength,0,0,0,.015);
    Rng rng(518);
    for(int j=0;j<47;j++){
        float ph=t*rng.f(1.3,2.2)+rng.f(0,5);
        float k=ph-floorf(ph);
        float angle=rng.f(0,tau)+t*1.3;
        V offs=(up*cosf(angle)+right*sinf(angle))*rng.f(.13,1.2);
        V start=p+r*(offs*(1+k*.81)-d*(k*6));
        a.line(start,start-d*r*rng.f(.26,1.86),r*.054,tint*(1-k)*strength,1);
    }
}
void lance(Battle &a,V p,V target,float start,float length,float w,V color=ARC){
    float t=a.time-start;
    if(t<-.81||t>length+.11)return;
    float h=pulse(t,0,.78,.126);
    a.spark(p,w*8,color*h*1.3);
    a.light(p,color*h*4,w*63);
    float f=s(t,0,.04)*s(t,length+.1,length-.021);
    if(f<=0)return;
    f*=.96+.04*sinf(t*134.2);
    V b=p+(target-p)*s(t,0,.17);
    a.line(p,b,w*1.55,color*2.1*f);a.line(p,b,w*.44,W*f*21);
    a.line(p,b,w*7,color*.241*f);
    a.glow(b,w*21,color*f*.68,2.7);
    a.light(b,color*4*f,w*27);
    a.glow(p,w*19,color*.61*f,4);
}
void salvo(Battle &a,V from,V target,float start,float duration,float space,int count,int seed,int impacts=0){
    Rng rng(seed);
    V line=norm3(target-from),b=tangent(line),u=cross(b,line);
    for(int i=0;i<count;i++){
        float k=i*.051f+.049f*rng.f();
        float flight=rng.f(.9,1.19)*duration;
        float ph=(a.time-start-k)/flight;
        V src=from+(b*rng.sym()+u*rng.sym())*space*.1;
        V dst=target+(b*rng.sym()+u*rng.sym())*space*.33;
        V bow=(b*rng.sym()+u*rng.sym())*space*.55;
        float w=rng.f(.004,.008)*space;
        auto at=[&](float x){
            float t=sat(x);
            float r=t*(.52+.48*t);
            return src+(dst-src)*r+bow*sinf(powf(t,.76)*PI);
        };
        if(ph<-.04||ph>2.4)continue;
        if(impacts&&i%3==0&&ph>1){
            float age=(ph-1)*flight;
            a.blast(dst,-line,space*.13,age,seed+i,1,3,23);
        }
        if(ph<0||ph>1.42)continue;
        a.glow(src,w*18,EMBERS*pulse(ph,.012,.02,.09));
        V p=at(ph);
        if(ph<1){
            a.spark(p,w*1.96,EMBERS*.89);
            a.line(p,at(ph-.034),w*1.9,EMBERS*2.91,.89);
        }
        for(int j=0;j<13;j++){
            float t=ph-j*.03;
            if(t<=0||t>1.03)continue;
            V x=at(t),y=at(t-.031f);
            if(length_squared(x-y)<.04)continue;
            a.line(x,y,w*(2.67f+.41*j),SUN*(.34f*expf(-j*.254f)));
        }
    }
}
void loss(Battle &a,Pose ship,int member,V strike,float size,float b,V dir){
    size_t base=a.placements.size();int model=Cast::model(member);
    float life=size/239;
    V impact=ship*strike;
    a.split(model,ship,strike,ship.b.inv(dir),b,.336*size,58*life);
    Cast::identify(a,member,base);
    a.blast(impact-dir*size*.55,-dir,size*.83,b,21,1.53,13,151);
    a.blast(impact+dir*size*.65,dir,size*.71,b-.087,411,1.67,9,161);
    a.blast(impact+ship.b*v(-.65,-.12,.31)*size,ship.b.z,size*.43,b-.47,3124,1.41,8,81);
    if(b>.7){
        a.blast(impact+ship.b*v(-.99,.46,.1)*size,ship.b.y,size*.56,b-.88,144,1.51,11,119);
        a.blast(impact+ship.b*v(.87,-.4,.02)*size,-ship.b.y,size*.46,b-1.34,1408,1.27,8,107);
    }
}
