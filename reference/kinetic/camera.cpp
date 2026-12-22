// Lens checks in the pressure room with the modeled pillar, leaves,
// rails and both castings. All numbers are at the native reel cadence.
#include "shots.hpp"
#include "sightlines.hpp"
using namespace Ventral;
using namespace Sight;

inline LensMark unitCamera(float t){
    auto c=Closing::onArm(t);
    if(t<87.57f)return c;
    auto u=Closing::orbit(t);
    Pose h=Ventral::chargeWorld(Closing::pilot(t));
    auto b=launchBay();
    Battle a(t);
    Closing::follow(a,t,h,flagship(u),deployed(Cast::Lucky,u));
    c.eye=b.b.inv(a.eye-b.p);c.point=b.b.inv(a.aim-b.p);c.fov=a.fov;c.roll=a.roll;
    return c;
}
int main(int argc,char** argv){
    int hz=argc<2?4:atoi(argv[1]);
    auto port=Berth::chamber();
    Yard frame("Cairo");
    frame.group(relative(port,Pose{}),[&]{frame.station();});
    Query outer(frame);
    Loading lock("Room"),a("Port"),b("Starboard");
    lock.lock();a.leaf(-1);b.leaf(1);
    Payload casting("Charge");casting.launchCasting=true;casting.core();
    Query room(lock),l(a),r(b),q(casting);
    V last{},prev{}; float near=9999;
    puts("f,ex,ey,ez,yaw,tilt,fov,roll,rate,accel,travel,shelter,casing,hand,insight,clearance,cu,cv,scale");
    for(int j=5816*hz;j<6183*hz;j++){
        float f=j/float(hz),t=(f-3480)*1001.f/30000.f;
        float clock=Closing::pilot(t);
        auto c=unitCamera(t);auto m=launchMan(clock);
        auto bomb=chargeAt(clock);auto eye=c.eye;auto gaze=norm3(c.point-eye);
        V head=m.helmet().p;
        float open=Ventral::travel(Closing::leaves(t));
        auto ray=[&](V p,V d,float len){
            V e=bomb.b.inv(p-bomb.p);
            int hit=0;
            if(outer.first(p,d,len)!=-1)hit=5;
            if(room.first(p,d,len)!=-1)hit=1;
            if(l.first(p+X*(open*.917f),d,len)!=-1)hit=2;
            if(r.first(p-X*(open*1.231f),d,len)!=-1)hit=3;
            if(q.first(e,bomb.b.inv(d),len)!=-1)hit=4;
            return std::make_pair(hit,len);
        };
        float h=1;
        int blocked=ray(eye,head-eye,h).first;
        int payload=ray(eye,bomb.p-eye,1).first;
        int hand=ray(eye,grab-eye,.99).first;
        float gap=1.51;
        for(int i=-1;i<2;i++)for(int k=-1;k<2;k++)for(int y=-1;y<2;y++){
            if(!i&&!y&&!k)continue;
            gap=ray(eye,norm3(v(i,y,k)),gap).second;
        }
        float to=dot(gaze,norm3(head-eye));near=std::min(near,gap);
        auto motion=(gaze-last)*float(hz);
        auto accel=(motion-prev)*float(hz);
        auto right=axis(gaze,c.roll)*norm3(cross(gaze,Y));V up=cross(right,gaze);
        auto rel=bomb.p-eye;
        float size=1920.f/(tanf(c.fov*PI/360.f)*dot(rel,gaze));
        printf("%.4f,%.5f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.5f,%.6f,%.4f,%d,%d,%d,%.5f,%.5f,%.2f,%.2f,%.4f\n",
              f,eye.x,eye.y,eye.z,atan2f(gaze.x,gaze.z)*180/PI,asinf(gaze.y)*180/PI,c.fov,c.roll,
              length(motion)*180/PI,length(accel)*180/PI,length(head-eye),blocked,payload,hand,to,gap,1920+size*dot(rel,right),804-size*dot(rel,up),size);
        last=gaze;prev=motion;
    }
}
