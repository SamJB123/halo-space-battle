// Inspect the concealed side of the release station as well as the face
// seen from outside. Test the meshes with the same hand indices as Metal.
#include "shots.hpp"
#include "sightlines.hpp"
using namespace Ventral;
using namespace Sight;
using namespace MarkVI;
int main(){
    Loading column("Release"),floor("Deck");
    column.releaseStation();floor.cargoDeck();
    Query hold(column),deck(floor);
    vector<Mesh> armor;
    for(int i=MK_HELM;i<=MK_BOOT;i++){
        MarkVI::Armor cast("Suit");cast.build(i);armor.push_back(std::move(cast));
    }
    for(int i=1;i<8;i++){
        MarkVI::Armor m("Hand");m.hand(i*.125f);armor.push_back(std::move(m));
    }
    int grips=0,free=0,housing=0,unintended=0,missed=0,soles=0;
    float worst=0,low=10,proud=0;
    V pt=O;
    int untilRelease=0;
    float deviation=0;
    for(int i=0;i<=907;i++){
        // Sample the full hold, including the change in clavicle
        // height. Inspect the wrist and unhook at 300 film samples/s.
        float t=i<560?225.51f+i*.0144f:strokeClock(-62.f+(i-560)*.1f);
        if(i>834)t=strokeClock(-34.5f+(i-835)*.5f);
        if(strokeFrame(t)<=-56.f)untilRelease++;
        State z=launchMan(t);
        Battle b(t);draw(b,{},z);
        for(int j=0;j<b.placements.size();j++){
            auto& a=b.placements[j];auto& o=a.obj;
            int id=a.mesh/3,index=id-MK_HELM;
            if(id==MK_NECK)continue;
            int open=int(sat(o.y.w)*8.f+.5f);
            if(id==MK_HAND&&open>0)index=open==8?MK_OPEN-MK_HELM:9+open;
            auto& mesh=armor[index];
            Pose h={o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
            if(id==MK_BOOT){
                float d=100;
                for(auto& w:mesh.verts)d=std::min(d,(h*w.p).y);
                low=std::min(low,d);
                if(t<=235.762f)proud=std::max(proud,d);
                if((i==0||i==538)&&deck.contacts(mesh,h,pt)>0){
                    printf("Foot %d on deck furniture at %.4f %.4f %.4f\n",j,pt.x,pt.y,pt.z);
                    soles++;
                }
            }
            if(j==5){
                int n=hold.contacts(mesh,h,pt);
                if(!open&&id==MK_HAND){
                    // Palm-space grip axis, before the fingers uncurl.
                    float error=length(h*v(0,-.0975,-.0578)-grab);
                    V elbow=solve(z.shoulder(0),h.p,z.elbow[0],upper,lower).mid;
                    float bend=acosf(std::clamp(dot(norm3(elbow-h.p),h.b.y),-1.f,1.f));
                    deviation=std::max(deviation,bend*180.f/PI);
                    if(dot(h.b.x,X)<.9999f)housing++;
                    worst=std::max(worst,error);
                    if(!n||error>.0005f)missed++;
                    if(n&&length((pt-grab)*v(0,1,1))>.022f)housing++;
                    grips++;
                }else{
                    if(n&&unintended++==0)printf("Unexpected finger contact %.5f at %.3f %.3f %.3f\n",t,pt.x,pt.y,pt.z);
                    free++;
                }
            }else if(i%11==0&&hold.contacts(mesh,h,pt)>0){
                if(housing++==0)printf("Armour %d on column %.5f at %.3f %.3f %.3f\n",j,t,pt.x,pt.y,pt.z);
            }
        }
    }
    Pose home=chargeAt(Closing::pilot(Closing::sec(2522)));
    Payload body("Casing");body.launchCasting=true;body.core();
    float minY=100;
    for(auto& v:body.verts)minY=std::min(minY,(home*v.p).y);
    float ray=.10f;
    if(deck.first(v(home.p.x+.207,.10,home.p.z),-Y,ray)<0)return 1;
    float gap=minY-(.10f-ray);
    printf("%d closed, %d releasing. Max slip %.4f mm. Missed %d, panel contacts %d, recontacts %d.\n",grips,free,worst*1000,missed,housing,unintended);
    printf("Load pad gap %.4f mm. Boot level %.4f to %.4f mm. Deck furniture contacts %d.\n",gap*1000,low*1000,proud*1000,soles);
    printf("Held through %d samples before opening. Max wrist deviation %.2f degrees.\n",untilRelease,deviation);
    return missed||unintended||housing||soles||grips<untilRelease||untilRelease<480||deviation>15||free<10||low<-.0001||proud>.001||gap<0||gap>.00025;
}
