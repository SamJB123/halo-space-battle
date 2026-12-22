#include "survey.hpp"
#include "sightlines.hpp"
#include <set>
#include <map>
using namespace Sight;
int main(int argc,char**argv){
    Flight jet("Longsword");jet.sword();
    Aux ser("Seraph"),tick("Tick");ser.seraph();tick.tick();
    Query c(jet),d(ser),e(tick);
    auto geo=[&](int name)->const Query&{return name==LONGSWORD?c:name==SERAPH?d:e;};
    auto mesh=[&](int name)->const Mesh&{if(name==LONGSWORD)return jet;if(name==SERAPH)return ser;return tick;};
    std::set<std::pair<int,int>> hits;
    auto head=[](const Placement& p){const auto& o=p.obj;return Pose{o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};};
    float hz=argc>1?atof(argv[1]):120.f;
    for(auto [t,end]:{std::pair{112.26f,115.38f},std::pair{125.73f,130.3f},std::pair{183.04f,200.38f},std::pair{200.38f,283.28f}}){
      for(int i=0;i<(end-t)*hz;i++){
        float z=t+i/hz;
        auto a=survey(z);
        for(auto& p:a.placements){
            if(p.flight<0)continue;
            for(auto& q:a.placements){
                if(q.flight<=p.flight||hits.count({p.flight,q.flight}))continue;
                Pose h=head(p),g=head(q);
                float r=length(h.p-g.p);
                if(r>58)continue;
                V raw=norm3(h.p-g.p);
                auto size=[](int k){return k==LONGSWORD?v(34,8,37):k==SERAPH?v(18,6,13):v(32,16,18);};
                if(r>length(h.b.inv(raw)*size(p.mesh/3))+length(g.b.inv(raw)*size(q.mesh/3))+2)continue;
                auto m=Ventral::relative(h,g);
                V at;
                if(geo(p.mesh/3).contacts(mesh(q.mesh/3),m,at)){
                    printf("contact %d %d at %.4f distance %.2f\n",p.flight,q.flight,z,r);hits.emplace(p.flight,q.flight);
                }
            }
        }
      }
    }
    printf("Interceptions at %.0f Hz. %zu surface intersections.\n",hz,hits.size());
    return hits.size()>0;
}

