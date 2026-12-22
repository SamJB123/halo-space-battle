// Sample actual lead craft, camera and optical centre on the release timeline.
// Points and projected coordinates use the engine's own placed axes and optical offsets.
#include "shots.hpp"
int main(int argc,char** argv){
    int sub=argc>1?atoi(argv[1]):1;
    puts("f,sec,cut,t,x,y,z,yaw,pitch,bank,ex,ey,ez,dyaw,dpitch,roll,fov,iris,focus,dx,dy,u,v,nx,ny,tx,ty,ox,oy,sx,sy");
    for(int i=1870*sub;i<=2448*sub;i++){
        float f=i/float(sub),s=(f+.5)*1001./30000.;
        auto k=cutIndex(s);float t=sourceTime(reel[k],s);
        if(reel[k].unit!=ASSAULT_WAVE)continue;
        auto a=locked(s);
        auto g=a.globals(3840,1608,0,0,{},int(f));
        Pose p=tick(t,0);
        auto ray=[&](V h){
            V d=h-g.eye.xyz;
            float scale=1/(g.eye.w*dot(d,g.forward.xyz));
            float cx=1920.f*(1+dot(d,g.right.xyz)*scale-g.right.w);
            float cy=804.f-1920.f*(dot(d,g.up.xyz)*scale-g.up.w);
            printf(",%.4f,%.4f",cx,cy);
        };
        auto put=[&](V q){printf(",%.5f,%.5f,%.5f",q.x,q.y,q.z);};
        auto aim=[&](V d){printf(",%.5f,%.5f",atan2f(d.z,-d.x)*180/PI,asinf(d.y)*180/PI);};
        printf("%.3f,%.6f,%d,%.6f",f,s,k,t);
        put(p.p);aim(p.b.x);printf(",%.6f",atan2f(p.b.z.y,p.b.y.y)*180/PI);
        put(a.eye);aim(g.forward.xyz);
        printf(",%.6f,%.5f,%.5f,%.4f,%.5f,%.5f",a.roll*180/PI,a.fov,a.iris,a.focus,g.right.w*1920,g.up.w*1920);
        ray(p.p);ray(p*(X*28));ray(p*(X*-30));ray(p*(Y*9));ray(Grapple::wall(0));
        puts("");
    }
}
