// Follow the changed interior (pressure post, lift and both small work
// lamps) through the film. Pad both the volume and the lens for defocus.
// Shadow from the closed seal keeps the direct sun out of the antechamber.
#include "shots.hpp"
#include <cstdio>
int main(int argc,char **argv){
    int samples=argc>1?atoi(argv[1]):1;
    printf("frame,seen,near,front,wide,distance,diameter,open\n");
    for(int i=5400;i<8490;i++){
        constexpr double dt=1001./30000.;
        int cut=cutIndex(float((i+.5)*dt));
        if(reel[cut].media)continue;
        float maxArea=0,minDist=1e10,widest=0,front=-1.e6f,opened=0;
        int seen=0,near=0;
        for(int j=0;j<samples;j++){
            float t=float((i+.5+.47f*((j+.5f)/samples-.5f))*dt);
            t=std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin);
            auto a=film(t,0);
            auto g=a.globals(3840,1608,0,0,{},i);
            for(auto &p:a.placements)if(p.mesh==AIRLOCK*3){
                auto&h=p.obj;
                auto n=h.z.xyz;
                V c=h.origin.xyz+n*-7.f+h.y.xyz*3.7f;
                V v=c-g.eye.xyz;
                float dist=length(v);
                float d=dot(v,g.forward.xyz);
                float m=dot(g.eye.xyz-h.origin.xyz,n);
                float rad=17.5f+std::abs(a.iris);
                float focus=a.focus>0?a.focus:length(a.aim-a.eye);
                float spread=fabsf(a.iris)/std::max(.001f,focus);
                float k=g.eye.w;
                float x=dot(v,g.right.xyz),y=dot(v,g.up.xyz);
                auto check=[&](float x,float y){return x+d*y+rad*sqrtf(1+y*y)>0;};
                bool visible=d+rad>0&&check(x,k*(1+g.right.w)+spread)&&check(-x,k*(1-g.right.w)+spread)
                    &&check(y,k*(1.f/g.aspect+g.up.w)+spread)&&check(-y,k*(1.f/g.aspect-g.up.w)+spread);
                minDist=std::min(minDist,dist);
                if(!visible)continue;
                seen++;
                float unit=1920.f/(k*std::max(1.f,d-rad));
                widest=std::max(widest,unit);
                maxArea=std::max(maxArea,unit*35);
                front=std::max(front,m);
                if(m>0)near++;
                for(auto&door:a.placements)if(door.mesh==LDOOR*3)opened=std::max(opened,length(door.obj.origin.xyz-h.origin.xyz));
            }
        }
        if(minDist<1e9)printf("%d,%d,%d,%.3f,%.5f,%.3f,%.4f,%.3f\n",i,seen,near,front,widest,minDist,maxArea,opened);
    }
}
