// Camera-centre audit through the return fire sequence at the master clock.
// Compile with the earlier and final production includes in turn.
#include "shots.hpp"
#include <cstdio>
int main(){
    puts("frame,clock,action,eyeX,eyeY,eyeZ,lookX,lookY,lookZ,fov,roll,focus,offsetX,offsetY,nominalX,nominalY");
    for(int f=3649;f<4974;f++){
        float t=float((f+.5)*1001./30000.);
        auto a=direct(t);
        auto g=a.globals(3840,1608,0,0,{},f);
        printf("%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            f,t,a.time,a.eye.x,a.eye.y,a.eye.z,a.aim.x,a.aim.y,a.aim.z,a.fov,a.roll,a.focus,
            g.right.w,g.up.w,a.off.x,a.off.y);
    }
}
