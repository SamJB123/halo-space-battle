#include "shots.hpp"
// Track every shot in local space of the moving airframes, all engine
// housings, the three liberated sections of the lead, and the Scarab.
using namespace Sea;
using namespace Sight;
static Pose mount(int slot,float t){
    if(slot<0)return aa(t);
    if(slot<3)return section(t,slot);
    if(slot<5)return carried(t,slot-2);
    if(slot<17)return nozzlePose(t,(slot-5)/4,(slot-5)%4);
    Pose p=bull(t);
    if(slot==17)return p;
    if(slot==18)return projector(t);
    auto h=plant(p,(slot-19)%4,t);
    return slot<23?h.upper:h.tibia;
}
static int mesh(int slot){
    if(slot<0)return TURRET;
    if(slot<3)return D77_STERN+slot;
    if(slot<5)return PELICAN;
    if(slot<17)return D77_PORT+(slot-5)%4;
    if(slot==17)return BEETLE;
    if(slot==18)return MANDIBLE;
    return slot<23?LEG:FOOT;
}
int main(){
    vector<Mesh> atlas;
    Sea::append(atlas);
    D77::Dropship pelican("D77");pelican.build();
    std::map<int,Query> geometry;
    for(int slot=-1;slot<27;slot++){
       int m=mesh(slot);if(geometry.count(m))continue;
       geometry.emplace(m,Query(m==PELICAN?static_cast<Mesh&>(pelican):atlas[(m-TIDAL)*3]));
    }
    int hits=0,errors=0;
    for(int i:{2,1}){
        float den=aaFlight(i);
        for(int j=5;j>=0;j--){
            float launch=hitMoment(i)-den-j*(i==1?.114f:.129f);
            Pose gun=aa(launch);
            V source=gun*aaMuzzle(j);
            V target=j?fireControl(i,launch):aaContact(i);
            int first=-9;
            float flight=j?1.52f:den+.001f;
            for(int slot=-1;slot<27;slot++){
                auto &q=geometry.at(mesh(slot));
                auto local=[&](float dt){
                    Pose at=mount(slot,launch+dt);
                    return at.b.inv(mix(source,target,dt/den)-at.p);
                };
                V p=local(0);
                float then=0;
                for(int n=1;then<flight;n++){
                    float dt=std::min(n/660.f,flight);
                    V z=local(dt);
                    float hit=1;
                    if(q.first(p,z-p,hit)>=0){
                        first=slot;flight=then+(dt-then)*hit;break;
                    }
                    p=z;then=dt;
                }
            }
            float remaining=(flight-den)*1000;
            int expected=j?-9:5+i*4+(i==1);
            bool ok=first==expected&&(j||fabsf(remaining)<.25f);
            if(first>=0)hits++;
            if(!ok)errors++;
            printf("Wing %d  burst %d  %.5fs  %s",i,j,launch,ok?"OK":"ERROR");
            if(first!=-9)printf("  contact %d, %.4f ms from key",first,remaining);
            else printf("  clear");
            puts("");
        }
    }
    printf("12 turret shots, %d contacts, %d deviations\n",hits,errors);
    return hits!=2||errors;
}
