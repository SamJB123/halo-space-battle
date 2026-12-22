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
    Query thigh(armor[MK_THIGH-MK_HELM]), shin(armor[MK_SHIN-MK_HELM]), boot(armor[MK_BOOT-MK_HELM]);
    Query belt(armor[MK_HIP-MK_HELM]),arm(armor[MK_ELBOW-MK_HELM]);
    const Query* limbs[]={&thigh,&shin,&boot};
    int errors=0,tests=0;
    for(int step=0;step<=(end-begin)*sub;step++){
        float f=begin+step/(float)sub;
        float t=Closing::pilot((f-Closing::shift)*1001.f/30000.f);
        auto z=launchMan(t);
        Battle b(t);draw(b,{},z);
        auto move=[&](int j){
            auto &o=b.placements[j].obj;
            return Pose{o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
        };
        for(int j:{4,5,10,11,6,7,8}){
            auto w=move(j);auto item=b.placements[j];int id=item.mesh/3,k=id-MK_HELM;
            int grip=int(.5f+item.obj.y.w*8.f);
            if(id==MK_HAND&&grip)k=grip==8?MK_OPEN-MK_HELM:9+grip;
            const auto& m=armor[k];
            auto test=[&](int p,const Query &q){
                V touch;
                tests++;
                int n=q.contacts(m,relative(move(p),w),touch);
                if(n){
                    if(errors++<160)printf("%.3f %s on %s %d\n",f,piece[j],piece[p],n);
                }
            };
            for(int i=0;i<3;i++){
                if(j<6||j>8)test(6+i,*limbs[i]);
                test(12+i,*limbs[i]);
            }
            if(j>=6&&j<=8)continue;
            test(1,belt);
            if(j==5)test(10,arm);
            if(j==11)test(4,arm);
        }
    }
    printf("%.1f to %.1f x%d. %d limb pairs, %d contacts\n",begin,end,sub,tests,errors);return errors!=0;
}
