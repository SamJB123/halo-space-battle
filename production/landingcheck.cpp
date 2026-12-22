#include "shots.hpp"
#include <cstdio>
// In the frigate's frame. Check the fast part of the heel plant at
// a camera sample rate higher than the point of contact itself.
int main(int argc,char**argv){
    using namespace MarkVI;
    using namespace Recovery;
    const int rate=argc>1?std::max(60,atoi(argv[1])):600;
    float step=1.f/rate;
    float high[4]{},when[4]{},shake=0,at=0,miss=0,deck=100,sole=0;
    Armor gauntlet("Gauntlet");gauntlet.hand(0);
    float knuckle=0,below=0;
    V prev=O,drift=O;
    const int a=-rate/2,b=rate/2;
    Basis orient[4];
    for(int i=a;i<=b;i++){
        float t=i*step;
        State z=grounded(t);
        Battle out(t);
        draw(out,{},z);
        Battle view(t);
        rescueView(view,Closing::touchdown+t,{},z);
        V eye=view.eye;
        V vel=(eye-prev)*rate;
        float accel=length(vel-drift)*rate;
        if(i>a+1&&accel>shake)shake=accel,at=t;
        drift=vel;prev=eye;deck=std::min(deck,eye.y-K::deck);
        auto angle=[](Basis a,Basis b){
             float s=length(a.x-b.x),q=length(a.y-b.y),r=length(a.z-b.z);
             return asinf(std::min(1.f,sqrtf((s*s+q*q+r*r)*.125f)))*360/PI;
        };
        float change[4];
        for(int k=0;k<4;k++){
            int j=k/2;
            auto r=out.placements[6+6*j+k%2].obj;
            Basis m={r.x.xyz,r.y.xyz,r.z.xyz};
            if(i>a){
                float da=angle(m,orient[k])*rate;
                if(da>high[k])high[k]=da,when[k]=t;
                change[k]=da;
            }
            orient[k]=m;
            auto leg=solve(z.hip(j),z.ankle[j].p,z.knee[j],thigh,shin);
            miss=std::max(miss,leg.error);
            if(i>=0)sole=std::max(sole,abs(leg.end.y-K::deck-.13481f));
        }
        if(t>.083f&&t<.446f){
            auto& item=out.placements[11].obj;
            Pose hand={item.origin.xyz,{item.x.xyz,item.y.xyz,item.z.xyz}};
            float h=1000;
            for(auto& vertex:gauntlet.verts)h=std::min(h,(hand*vertex.p).y-K::deck);
            if(t>=.156f&&t<=.377f)knuckle=std::max(knuckle,abs(h));
            below=std::min(below,h);
        }
        auto fwd=norm3(view.aim-eye),side=norm3(cross(fwd,view.top)),up=cross(side,fwd);
        auto pixel=[&](V pt){V p=pt-eye;return .5f-dot(up,p)/(2*dot(fwd,p)*tanf(rad(.5f*view.fov)))*2.388f;};
        if(argc>2&&i>=-rate/8&&i<=rate/5&&i%(rate/60)==0)
            printf("%7.4f   %6.3f %7.3f   %6.3f %6.3f    %6.1f %6.1f   %6.1f %6.1f\n",t,eye.y-K::deck,vel.y,pixel(z.helmet().p),pixel(z.ankle[0].p),change[0],change[1],change[2],change[3]);
    }
    for(int k=0;k<4;k++)printf("%s %d peak  %4.0f degrees/s (t=%+.5f)\n",k%2?"Shin ":"Thigh",k/2,high[k],when[k]);
    printf("Camera peak %.1f m/s^2 (t=%+.5f), deck clearance %.4f m, reach residual %.4f mm, soles off deck %.4f mm\n",shake,at,deck,miss*1000,sole*1000);
    printf("Knuckle gap during brace %.4f mm, penetration %.4f mm\n",knuckle*1000,-below*1000);
    return deck<.23f||miss>.0005f||sole>.0001f||!std::isfinite(shake)||shake>600||knuckle>.0001f||below<-.00009f;
}

