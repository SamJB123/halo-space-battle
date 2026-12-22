// Sample the launch in deck space and through the existing tracking lens.
// One row per subframe, including both ends of every IK chain.
#include "shots.hpp"
#include "sightlines.hpp"
#include <cstdio>
using namespace MarkVI;
using namespace Ventral;
int main(int argc,char**argv){
 int sub=argc>1?atoi(argv[1]):4;
 int beg=argc>2?atoi(argv[2]):6020, end=argc>3?atoi(argv[3]):6140;
 bool header=true;
 for(int n=beg*sub;n<=end*sub;n++){
    float f=n/(float)sub;
    float r=(f-Closing::shift)*1001.f/30000.f;
    auto camera=Closing::onArm(r);
    V d=norm3(camera.point-camera.eye), right=norm3(cross(d,Y)), up=cross(right,d);
    float t=Closing::pilot(r);
    auto z=launchMan(t);
    auto load=chargeAt(t);
    auto show=[&](std::string name,V pos){
        V p=pos-camera.eye,adj=load.b.inv(pos-load.p);
        float scale=.5f*3840/(tanf(camera.fov*PI/360.f)*dot(p,d));
        if(header)printf(",%sx,%sy,%sz,%sX,%sY,%sZ,%su,%sv",name.c_str(),name.c_str(),name.c_str(),name.c_str(),name.c_str(),name.c_str(),name.c_str(),name.c_str());
        else printf(",%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.2f,%.2f",pos.x,pos.y,pos.z,adj.x,adj.y,adj.z,1920+dot(p,right)*scale,804-dot(p,up)*scale);
    };
    auto degrees=[](V a,V b){return acosf(std::clamp(dot(norm3(a),norm3(b)),-1.f,1.f))*180.f/PI;};
    if(header)printf("f,t,neck");else printf("%.5f,%.7f,%.4f",f,t,degrees(z.look.x,z.chest.b.x));
    show("bomb",load.p);show("hip",z.pelvis.p);show("head",z.helmet().p);show("center",z.chest*Y*.60f+z.chest.p*.40f);
    for(int i=0;i<2;i++){
        std::string k=i?"r":"l";
        V shoulder=z.shoulder(i);
        auto a=solve(shoulder,z.wrist[i].p,z.elbow[i],upper,lower);
        auto l=solve(z.hip(i),z.ankle[i].p,z.knee[i],thigh,shin);
        V palm=a.end-z.wrist[i].b*v(0,.0975,(2*i-1)*.0578);
        show(k+"sh",shoulder);show(k+"el",a.mid);show(k+"hand",palm);
        show(k+"target",load*(gripPost(i,strokeFrame(t))*(X*Payload::grasp)));
        show(k+"hip",z.hip(i));show(k+"knee",l.mid);show(k+"heel",l.end);
        if(header)for(auto label:{"arm","leg","elbow","bend","wrist","roll","grip","len","pole"})printf(",%s%s",k.c_str(),label);
        else printf(",%.6f,%.6f,%.3f,%.3f,%.3f,%.3f,%.6f,%.5f,%.4f",a.error,l.error,degrees(a.mid-shoulder,a.end-a.mid),degrees(l.mid-z.hip(i),l.end-l.mid),degrees(a.mid-a.end,z.wrist[i].b.y),degrees(l.mid-l.end,z.ankle[i].b.y),length(palm-load*(gripPost(i,strokeFrame(t))*(X*Payload::grasp))),length(shoulder-z.wrist[i].p),length(cross(norm3(a.end-shoulder),norm3(z.elbow[i]))));
    }
    puts("");
    if(header){header=false;n--;}
 }
}

