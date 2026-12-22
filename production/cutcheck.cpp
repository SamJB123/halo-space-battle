#include "shots.hpp"
#include "sightlines.hpp"
#include <memory>
// Measure the *submitted* beam geometry, not a reference trajectory.
// This BVH uses the unmodified draw meshes and has no dependency on
// Grapple::Skin's height query. It also checks the three separate cups.
static Pose mat(const Object& o){return {o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};}
int main(int argc,char **argv){
    float rate=argc>1?atof(argv[1]):240;
    Yard maltaMesh("Malta"),stationMesh("Station");
    maltaMesh.station(true);stationMesh.station(false);
    // Floating paint and stencils can sit proud of the metal by up to
    // 16 cm. Ignore their texture quads when testing load-bearing contact.
    for(auto m:{&maltaMesh,&stationMesh}){
        auto &v=m->verts;
        v.erase(std::remove_if(v.begin(),v.end(),[](const Vertex& a){
            int mat=int(a.attrib.z);
            return (mat>=STENCIL&&mat<=GLYPH)||mat==EAGLE||mat==ROUNDEL;
        }),v.end());
    }
    Sight::Query skin(maltaMesh),hull(stationMesh);
    Flight head0("Rotor"),head1("Rotor",1);head0.collar();head1.collar();
    Sight::Query rotor0(head0),rotor1(head1);
    int rays=0,tees=0,sleeves=0,tools=0,bad=0;
    float wallError=0,startError=0,minRun=99,maxRun=0,shortest=99,slip=0;
    for(int j=0;j<nTicks;j++){
        if(!survived(j))continue;
        auto station=stationFor(j);
        const auto& query=j%3?hull:skin;
        float free=unlatch(j)+70.56f;
        int live=0;
        for(int sample=-int(rate*.75f);sample<(free+.42f-capture(j))*rate;sample++){
            float t=capture(j)+sample/rate;
            float b=t-capture(j);
            Pose pod=t<free-.14f?tick(t,j):releasePose(j,t-70.56f);
            Battle a(t);a.eye=j?malta.p:pod.p+Z*140;
            Grapple::engage(a,j,pod,b,j?1:0);
            Pose head;int detail=-1,talons=0;
            for(auto& p:a.placements){
                auto pose=mat(p.obj);int id=p.mesh/3;
                if(id==COLLAR){head=pose;detail=p.mesh%3;}
                if(id==STING){
                    talons++;
                    if(t<capture(j)||t>=free-.096f)continue;
                    V tip=station.b.inv(pose.p-station.p);
                    float u=.611f;
                    int hit=query.first(tip+Y*.5f,-Y,u);
                    float miss=fabsf(u-.41f);
                    if(hit==-1||miss>.004f){
                        if(bad<8)printf("Tine %d/%d age %.4f error %.4f\n",j,talons,b,miss);
                        bad++;
                    }
                    slip=std::max(slip,miss);tees++;
                }
                if(id>=BELLOWS&&id<=BELLOWS_PORT)sleeves++;
            }
            int count=0;
            for(auto& e:a.effects){
                if(int(e.params.x)!=11)continue;
                V p=e.a.xyz,q=e.b.xyz;
                float length0=length(q-p);
                V d=(q-p)/length0;
                float dist=length0+3.f;
                int hit=query.first(station.b.inv(p-station.p),station.b.inv(d),dist);
                float err=fabsf(dist-length0);
                wallError=std::max(wallError,err);
                V inlet=head.b.inv(p-head.p),out=head.b.inv(d);
                float back=.16f;
                int source=(detail?rotor1:rotor0).first(inlet+out*.094f,-out,back);
                float gap=fabsf(back-.094f);
                startError=std::max(startError,gap);
                if(hit<0||source<0||err>.001f||gap>.001f||talons!=3||detail<0||t>free-.14f){
                    if(bad<8)printf("Contact %d at %.4f, hit %d cup %d error %.6f / %.6f\n",j,b,hit,source,err,gap);
                    bad++;
                }
                count++;rays++;
                minRun=std::min(length0,minRun);maxRun=std::max(length0,maxRun);
            }
            if(count){
                live++;
                if(count!=3)bad++;
                if(length(pod.b.x+X)>.0001f)bad++;
            }
        }
        shortest=std::min(shortest,live/rate);
        if(live<rate*.56)bad++;
        tools++;
    }
    printf("%d craft, %.1f Hz, %d arc paths, %.4f-%.4f m, minimum cut %.3f s.\n",tools,rate,rays,minRun,maxRun,shortest);
    printf("Peak error at cup %.4f mm, station %.4f mm. %d talon checks, peak slip %.4f mm. %d sleeve samples. %d violations.\n",
           startError*1000,wallError*1000,tees,slip*1000,sleeves,bad);
    return bad||tools!=14||!rays||!sleeves||!tees;
}
