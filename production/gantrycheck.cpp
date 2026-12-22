#include "shots.hpp"
#include "sightlines.hpp"
using namespace Ventral;
using namespace Sight;
int main(){
    auto port=Berth::chamber();
    Yard frame("Cairo");
    frame.group(relative(port,Pose{}),[&]{frame.station();});
    Query outer(frame);
    Loading lock("Pressure room");
    lock.lock();
    Query inner(lock);
    Payload shell("Charge");
    shell.launchCasting=true;shell.core();Query payload(shell);
    auto pose=[](Object o)->Pose{return {o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};};
    std::vector<Mesh> armor;
    for(int i=MK_HELM;i<=MK_BOOT;i++){
        MarkVI::Armor suit("Chief");suit.build(i);armor.push_back(std::move(suit));
    }
    V pt;
    int hits[6]={};
    for(int k:{-1,1}){
        Loading leaf("Door");leaf.leaf(k);
        for(int i=0;i<=59;i++){
            float t=231.81f+i*.05f;
            Pose h={X*(Ventral::travel(t)*(k<0?-.917f:1.231f)),ID};
            if(outer.contacts(leaf,h,pt)>0&&hits[0]++==0)printf("Door on external frame %.2f @ %.2f %.2f %.2f\n",t,pt.x,pt.y,pt.z);
            if(inner.contacts(leaf,h,pt)>0&&hits[1]++==0)printf("Door on room %.2f @ %.2f %.2f %.2f\n",t,pt.x,pt.y,pt.z);
        }
    }
    for(int i=0;i<=157;i++){
        float t=233.33f+i*.04;
        Pose h=chargeAt(t);
        if(outer.contacts(shell,h,pt)>0&&hits[2]++==0)printf("Charge on frame %.2f @ %.2f %.2f %.2f\n",t,pt.x,pt.y,pt.z);
        if(inner.contacts(shell,h,pt)>0&&hits[3]++==0)printf("Charge on room %.2f @ %.2f %.2f %.2f\n",t,pt.x,pt.y,pt.z);
        if(t<235.52f)continue;
        Battle b(t);MarkVI::draw(b,Pose{},launchMan(t));
        for(auto &placement:b.placements){
            if(placement.mesh/3==MK_NECK)continue;
            auto p=pose(placement.obj);
            auto& m=armor[placement.mesh/3-MK_HELM];
            if(outer.contacts(m,p,pt)>0&&hits[4]++==0)
                printf("Chief on frame %.2f part %d @ %.2f %.2f %.2f\n",t,placement.mesh/3,pt.x,pt.y,pt.z);
        }
    }
    Loading left("Port"),right("Stbd");
    left.leaf(-1);right.leaf(1);
    Query l(left),r(right);
    // The shut doors and the pedestal shelter the operator. His
    // helmet should be in uninterrupted view after the single reveal.
    bool revealed=false;
    int visible=0;
    for(int f=0;f<=587;f++){
        float time=79.53f+f/60.f;
        V eye=Closing::onArm(time).eye;
        V head=launchMan(Closing::pilot(time)).helmet().p;
        float len=1;
        float open=Ventral::travel(Closing::leaves(time));
        bool blocked=outer.first(eye,head-eye,len)!=-1||inner.first(eye,head-eye,len)!=-1||
            l.first(eye+X*(open*.917f),head-eye,len)!=-1||r.first(eye-X*(open*1.231f),head-eye,len)!=-1;
        if(!blocked&&!revealed)printf("First clear view of helmet at %.3f\n",time);
        if(!blocked){revealed=true;visible++;}
        if(blocked&&(revealed||time>=Closing::sec(2431))&&hits[5]++==0)
            printf("Obscured view of Chief %.3f along %.3f\n",time,len);
    }
    printf("%d clear after reveal. ",visible);
    printf("120 sliding leaf positions, 158 payload positions and the jump, 588 sightlines. Contacts");
    int total=0;
    for(auto n:hits){total+=n;printf(" %d",n);}
    puts("");
    return total!=0;
}
