#include "shots.hpp"
#include "sightlines.hpp"
using namespace Sight;
int main(){
    int errors=0;
    Payload room("Magazine");room.locker();
    Query floor(room);
    for(int model=0;model<4;model++){
        int lod=model==3?0:model;
        Payload body("Casting",lod);
        body.core(false);
        Query structure(body);
        Payload bomb("Assembled",lod);
        if(model==3){bomb.launchCasting=true;printf("Cairo release ");}
        int barbs=0,caps=0;
        float gap=0,buried=0;
        bomb.onMount=[&](Pose p,float extent,float radius){
            // Restrict the ray to the actual length of the fitting. A tangent
            // can miss at centre, so also test a narrow circle inside the base.
            if(extent>0)barbs++;else caps++;
            float lip=extent>0?.063f:.091f;
            float depth=extent>0?.059f:.044f;
            float contact=2;
            for(int i=0;i<=8;i++){
                V local= i?rx(tau*(i-1)/8)*Y*radius*.64f:O;
                float d=lip+depth;
                if(structure.first(p*(X*lip+local),-p.b.x,d)>=0)contact=std::min(contact,d);
            }
            if(contact>1){
                printf("Missed %s at %.4f %.4f %.4f\n",extent?"thorn":"tooth",p.p.x,p.p.y,p.p.z);
                errors++;
            }else gap=std::max(gap,contact-lip);
            if(extent>0){
                float d=extent+.044f;
                if(structure.first(p*(X*extent),-p.b.x,d)>=0)buried=std::max(buried,extent-d);
            }
        };
        bomb.core();
        V pt;
        // The 24 pads must meet the floor. Cast again 10 microns up
        // to distinguish those shared edges from actual penetrations.
        int feet=floor.contacts(bomb,{{0,-.004,0},ID},pt);
        int collisions=floor.contacts(bomb,{{0,-.00399,0},ID},pt);
        if(feet==0)errors++;
        float low=100;
        for(auto &a:bomb.verts)low=std::min(low,a.p.y-.004f);
        if(collisions||fabs(low+.6765f)>.00005f||barbs!=46||caps!=30)errors++;
        if(collisions)printf("Collision at %.5f %.5f %.5f\n",pt.x,pt.y,pt.z);
        printf("LOD %d / %lu faces, %d spines, %d retracted teeth. Max free root %.3f mm, deepest root %.2f mm. Deck clearance %.4f mm, incidental intersections %d\n",
            lod,bomb.verts.size()/3,barbs,caps,gap*1000,buried*1000,(low+.6765f)*1000,collisions);
    }
    printf("Failures %d\n",errors);
    return errors?1:0;
}
