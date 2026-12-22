// Check actual triangles against the payload, helmet, column and deck.
// Time here is continuous exposure number on the release movie, not local rig time.
#include "shots.hpp"
#include "sightlines.hpp"
using namespace Sight;
using namespace Ventral;
using namespace MarkVI;
int main(int argc,char **argv){
    float begin=argc>1?atof(argv[1]):6062,end=argc>2?atof(argv[2]):6108;
    int sub=argc>3?atoi(argv[3]):2;
    Payload core("Charge");core.launchCasting=true;core.core();Query shell(core);
    Payload switchPart("Trigger");switchPart.spindle();Query spindle(switchPart);
    Loading frame("Rail");frame.releaseStation();Query rail(frame);
    vector<Mesh> armor;
    for(int i=MK_HELM;i<=MK_BOOT;i++){
        MarkVI::Armor suit("Chief");suit.build(i);armor.push_back(std::move(suit));
    }
    for(int i=1;i<8;i++){MarkVI::Armor g("Grip");g.hand(i*.125f);armor.push_back(std::move(g));}
    Query helmet(armor[0]);
    Query chest(armor[1]);
    const char *piece[]={"chest","belt","helmet","L_shoulder","L_forearm","L_hand","L_thigh","L_shin","L_boot","R_shoulder","R_forearm","R_hand","R_thigh","R_shin","R_boot"};
    float slip=0,ik=0,ground=1,lift=0,worst[15]={},when[15]={};
    int errors=0,holds=0,misses=0;
    Basis last[15];
    for(int step=0;step<=(end-begin)*sub;step++){
        float f=begin+step/(float)sub;
        float t=Closing::pilot((f-Closing::shift)*1001.f/30000.f);
        auto z=launchMan(t);
        auto d=chargeAt(t);
        auto cap=d*Pose{v(.967,.714,0),ry(.30f)};
        for(int i=0;i<2;i++){
            auto a=solve(z.shoulder(i),z.wrist[i].p,z.elbow[i],upper,lower);
            auto b=solve(z.hip(i),z.ankle[i].p,z.knee[i],thigh,shin);
            ik=std::max({ik,a.error,b.error});
            if(fixedGrip(i,strokeFrame(t)))slip=std::max(slip,length(a.end-z.wrist[i].b*v(0,.0975,(2*i-1)*.0578)-d*(gripPost(i,strokeFrame(t))*(X*Payload::grasp))));
        }
        Battle b(t);draw(b,{},z);
        for(int j=0;j<15;j++){
            auto item=b.placements[j];auto &o=item.obj;
            int id=item.mesh/3,k=id-MK_HELM;
            int grip=int(.5f+o.y.w*8.f);
            if(id==MK_HAND&&grip)k=grip==8?MK_OPEN-MK_HELM:9+grip;
            const auto& m=armor[k];
            Pose part={o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
            auto basis=part.b;
            if(step){
                float c=dot(last[j].x,basis.x)+dot(last[j].y,basis.y)+dot(last[j].z,basis.z);
                float angle=acosf(std::clamp((c-1)*.5f,-1.f,1.f))*180.f/PI*sub;
                if(angle>worst[j]){worst[j]=angle;when[j]=f;}
            }
            last[j]=basis;
            auto test=[&](const Query &q,Pose h,const char *other,bool allowed=false){
                V pt;int n=q.contacts(m,relative(h,part),pt);
                bool fingers=j==5||j==11;
                // A partially curled glove touches the shaft just before the
                // wrist settles. Classify the contact by position on the rail.
                if(n&&fingers&&f>6076&&other==std::string("shell")){
                    auto spine=gripPost(j==11,strokeFrame(t));
                    V local=spine.b.inv(pt-spine.p);
                    allowed=local.x>.179f&&local.x<.424f&&length(v(0,local.y,local.z))<.025f&&grip<8;
                }
                if(n&&!allowed){
                    errors++;
                    printf("contact %.4f %s %s %d @ %.3f %.3f %.3f\n",f,piece[j],other,n,pt.x,pt.y,pt.z);
                }
                return n;
            };
            if(id==MK_BOOT&&f<6073){
                float low=100;
                for(auto &pt:m.verts)low=std::min(low,(part*pt.p).y);
                ground=std::min(ground,low);
                if(f<=6070)lift=std::max(lift,low);
            }
            if(f<6081)test(rail,{},"rail",j==5&&grip==0);
            if(id==MK_BODY||id==MK_BICEPS||id==MK_ELBOW||id==MK_HAND||id==MK_OPEN)test(helmet,z.helmet(),"helmet");
            if(id==MK_HAND||id==MK_OPEN)test(chest,z.chest,"breastplate");
            if(f<6060)continue;
            bool fixed=(j==5||j==11)&&fixedGrip(j==11,strokeFrame(t));
            int n=test(shell,d,"shell",fixed);
            if(fixed){holds++;if(!n)misses++;}
            test(spindle,cap,"dial");
        }
        if(step%(3*sub)==0)fflush(stdout);
    }
    for(int i=0;i<15;i++)printf("max deg/frame %-12s %6.2f @ %.3f\n",piece[i],worst[i],when[i]);
    printf("%.2f to %.2f x%d, boot height min %.4f mm, push clearance %.4f mm, IK %.4f mm, grip slip %.4f mm, %d contacts tested, %d missed, %d unexpected\n",begin,end,sub,1000*ground,1000*lift,1000*ik,1000*slip,holds,misses,errors);
    return (errors||misses||ik>.00001f||slip>.00001f||ground<-.0001f||lift>.001f)?1:0;
}

