#include "shots.hpp"
#include "sightlines.hpp"
#include <cmath>
using namespace Sight;
using namespace Ventral;
using namespace MarkVI;
static Pose asPose(const Object&o){return {o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};}
static float degrees(float k){return acosf(std::clamp(k,-1.f,1.f))*180/PI;}
static float diff(Basis a,Basis b){return degrees((dot(a.x,b.x)+dot(a.y,b.y)+dot(a.z,b.z)-1)*.5);}
int main(int argc,char**argv){
{using namespace Ventral;using namespace MarkVI;
auto diff=[](Basis a,Basis b){return acosf(std::clamp((dot(a.x,b.x)+dot(a.y,b.y)+dot(a.z,b.z)-1.)*.5,-1.,1.))*180/PI;};
auto diffv=[](V a,V b){return 180/PI*acosf(std::clamp(dot(a,b),-1.f,1.f));};
int steps=argc>1?atoi(argv[1]):1;
for(int i=-2*steps;i<14*steps;i++){
float t=Closing::sec(2590)+float(i+.5)/steps*1001.f/30000.f;
float now=Closing::pilot(t);float old=Closing::pilot(t-1001.f/(steps*30000));
auto a=launchMan(old),b=launchMan(now);auto h=b.helmet();
printf("%.0f %.3f %.2f %.2f %.2f v%.1f c%.1f h%.1f g%.1f n%.1f\n",i/(double)steps,(now-235.762f)/1.018f,b.pelvis.p.x,b.pelvis.p.y,b.pelvis.p.z,length(b.pelvis.p-a.pelvis.p)*29.97*steps,
diff(a.chest.b,b.chest.b)*steps,diff(a.helmet().b,h.b)*steps,diff(a.wrist[0].b,b.wrist[0].b)*steps,diffv(b.chest.b.x,b.look.x));}
}

 bool quick=argc>1&&string(argv[1])=="fast";
 int samples=1;
 Payload shell("Charge");shell.core();Query payload(shell);
 Payload switchPart("Trigger");switchPart.spindle();Query spindle(switchPart);
 vector<Mesh> armor;
 for(int i=MK_HELM;i<=MK_BOOT;i++){
     MarkVI::Armor suit("Chief");suit.build(i);armor.push_back(std::move(suit));
 }
 for(int grip=1;grip<8;grip++){
    MarkVI::Armor glove("grip",0);
    glove.hand(grip*.125f);armor.push_back(std::move(glove));
 }
 Query helmet(armor[0]);
 auto name=[](int id)->const char*{
  const char* names[]={"helmet","chest","belt","shoulder","forearm","fist","hand","thigh","shin","boot"};
  return names[id-MK_HELM];
 };
 std::ofstream log("build/dive-bones.csv");
 log<<"phase,t,limb,reach,flexion,wrist,handerror,neck,swing,ankle\n";
 std::ofstream clash("build/dive-surface.csv");
 clash<<"phase,t,item,limb,index,target,x,y,z,intersections\n";
 for(int phase=argc>1&&string(argv[1])=="jump"?3:argc>1&&string(argv[1])=="catch"?4:0;phase<1;phase++){
  Battle last(0);
  float start[]={235.661f,236.78f,211.91f,0.f,-5.93f};
  float end[]={236.91f,Ventral::entry,Crucible::zero,17.96f,10.26f};
  float worst[8]={},where[8]={};
  int hits[16]={};
  for(int f=0;f<=int(.497f*960);f++){
   float t=Closing::pilot(Closing::leap-.065f+f/960.f);
   State z=phase==0?launchMan(t):phase==1?ride(t):phase==2?Crucible::passenger(t):phase==3?Crucible::voyager(t):Recovery::approach(Closing::touchdown+t);
   if(phase==3)transform(z,Crucible::inverseFrame(Crucible::anchor(t)));
   Pose shellAt=phase==0?chargeAt(t):Pose{};
   Pose cap=shellAt*Pose{v(.967,.714,0),ry(.3f+(phase==3?(t-Crucible::click)*.491*s(t,Crucible::click+.018,Crucible::click+.113):0))};
   Battle b(t);draw(b,{},z);
   auto pose=z.helmet();
   float neck=degrees(dot(z.look.x,z.chest.b.x));
   for(int i=0;i<2;i++){
    float k=2*i-1;
    V shoulder=z.shoulder(i);
    auto arm=solve(shoulder,z.wrist[i].p,z.elbow[i],upper,lower);
    auto leg=solve(z.hip(i),z.ankle[i].p,z.knee[i],thigh,shin);
    float elbow=degrees(dot(norm3(arm.mid-shoulder),norm3(arm.end-arm.mid)));
    float wrist=degrees(dot(norm3(arm.mid-arm.end),z.wrist[i].b.y));
    float grip=length(arm.end-z.wrist[i].b*v(0,.0975,k*.0578)-shellAt*Payload::hold(i));
    float swing=0;
    if(f>0)for(int j=0;j+1<b.placements.size();j++)
        {float d=diff(asPose(last.placements[j].obj).b,asPose(b.placements[j].obj).b);
       if(false)printf("quick %.3f %d %s %.2f\n",t,j,name(b.placements[j].mesh/3),d);
       swing=std::max(swing,d);}
    float r[]={arm.error*1000,elbow,wrist,grip*1000,neck,swing,leg.error*1000};
    log<<phase<<","<<t<<","<<i;
    for(int j=0;j<7;j++){if(r[j]>worst[j]){worst[j]=r[j];where[j]=t;}log<<","<<r[j];}
    log<<"\n";
   }
   last=b;
   if(quick||f%samples||(argc>3&&((phase==0&&t<236.11)||(phase>0&&phase<3)||(phase==3&&(t<5.05||t>9.41)))))continue;
   for(int j=0;j+1<b.placements.size();j++){
    auto item=b.placements[j];
    int id=item.mesh/3;int ix=id-MK_HELM;
    if(argc>4&&id!=MK_HAND&&id!=MK_OPEN&&id!=MK_ELBOW)continue;
    int limb=j<3?-1:(j-3)/6;
    if(id==MK_HAND){
     int grip=int(.5f+item.obj.y.w*8);
     if(grip>0)ix=grip==8?MK_OPEN-MK_HELM:9+grip;
    }
    auto& m=armor[ix];
    Pose piece=asPose(item.obj);
    auto test=[&](Query& q,Pose o,const char* target){
     V p;int n=q.contacts(m,relative(o,piece),p);
     if(n){
        ++hits[id-MK_HELM];
        clash<<phase<<","<<t<<","<<name(id)<<","<<limb<<","<<j<<","<<target<<","<<p.x<<","<<p.y<<","<<p.z<<","<<n<<"\n";
     }
    };
    if(id==MK_BODY||id==MK_BICEPS||id==MK_ELBOW||id==MK_HAND||id==MK_OPEN)test(helmet,pose,"helmet");
    if(phase==4){
         float low=1.e7;
         for(auto &v:m.verts)low=std::min(low,(piece*v.p).y-Theatre::Keyes::deck);
         if(low<-.00009f)clash<<phase<<","<<t<<","<<name(id)<<","<<limb<<","<<j<<",bridge,"<<low<<",0,0,1\n";
     }else if(argc<2||string(argv[1])!="neck"){test(payload,shellAt,"bomb");test(spindle,cap,"dial");}
   }
  }
  printf("%d",phase);
  for(int j:{0,1,2,4,5,6})printf(" %7.2f@%6.2f",worst[j],where[j]);
  for(int j=0;j<10;j++)if(hits[j])printf(" %s:%d",name(MK_HELM+j),hits[j]);
  puts("");fflush(stdout);
 }
}

