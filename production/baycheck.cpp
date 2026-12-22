#include "survey.hpp"
#include "sightlines.hpp"
#include <memory>
#include <set>
// Check the *added* transfer bays, including the launch racks on
// Penance and the six remaining sockets at the breach in Day.
int main(int argc,char** argv){
    float rate=argc>1?std::atof(argv[1]):120.f;
    auto pose=[](const Object& p)->Pose{return {p.origin.xyz,{p.x.xyz,p.y.xyz,p.z.xyz}};};
    Aux m("Doors"),m1("Doors",1),m2("Doors",2),well("Transfer well");
    m.bay();m1.bay();m2.bay();well.bay(true);
    Sight::Query ports(m),ports1(m1),ports2(m2),wellQuery(well);
    Flight fighter("Longsword");fighter.sword();
    Aux enemy("Seraph"),pick("Tick");enemy.seraph();pick.tick();
    Payload shell("Charge"),trigger("Key");shell.core();trigger.spindle();
    Mesh lens("Camera");
    lens.ell(O,W*.56,STEEL,12);
    std::map<int,const Mesh*> meshes{{-1,&lens},{BOMB,&shell},{SPINDLE,&trigger},{SERAPH,&enemy},{LONGSWORD,&fighter},{BOARDER,&pick}};
    vector<Mesh> kit;
    for(int i=MK_HELM;i<=MK_BOOT;i++){MarkVI::Armor man("Armour");man.build(i);kit.emplace_back(std::move(man));}
    for(int i=MK_HELM;i<=MK_BOOT;i++)meshes[i]=&kit[i-MK_HELM];
    std::map<int,float> radii;
    for(auto [id,body]:meshes){
        float r=0;for(auto& p:body->verts)r=std::max(r,length(p.p));radii[id]=r;
    }
    // Maximum swept radius of a stowed flight, including both rows,
    // under the full slope of the inboard trunk. Maxima of each convex
    // norm occur at vertices. Include both proxy hulls as well.
    float core=0,height=0;
    for(int detail=0;detail<3;detail++){
        Aux model("Transfer",detail);model.tick();
        for(auto &v0:model.verts){
            auto pt=v0.p;
            core=std::max(core,length(v(pt.x,0,31+fabsf(pt.z)+.813f*fabsf(pt.y))));
            height=std::max(height,fabsf(pt.y));
            radii[BOARDER]=std::max(radii[BOARDER],length(pt));
        }
    }
    int count=0,close=0,tests=0,inside=0;
    std::set<std::pair<int,int>> found;
    std::map<int,float> minimum;
    float start=argc>2?atof(argv[2]):57.73f,end=argc>3?atof(argv[3]):283.27f;
    for(int i=0;i<(end-start)*rate;i++){
        float t=start+i/rate;
        auto unit=reel[cutIndex(t)].unit;
        if(unit==CORE||unit==BOMB_BAY)continue;
        auto a=survey(t);
        vector<const Placement*> nearby;
        for(auto& p:a.placements)if(p.mesh/3==SALLY||p.mesh/3==TRANSFER_WELL)nearby.push_back(&p);
        if(nearby.empty())continue;
        count++;
        auto scan=[&](int id,Pose h,int code){
            for(auto &p:nearby){
                tests++;
                auto local=Ventral::relative(pose(p->obj),h);
                auto &query=p->mesh/3==TRANSFER_WELL?wellQuery:p->mesh%3==2?ports2:p->mesh%3?ports1:ports;
                auto bounds=query.tree.front().box;
                float distance=length(local.p-simd::min(bounds.hi,simd::max(bounds.lo,local.p)));
                float R=radii[id]*std::max({length(local.b.x),length(local.b.y),length(local.b.z)});
                if(t>=Closing::offset+Closing::black&&t<=Closing::offset+Closing::hull&&id<=MK_HELM){
                    if(!minimum.count(id)||distance-R<minimum[id])minimum[id]=distance-R;
                }
                if(distance>R)continue;
                // Conservative sphere against the free bore. Near the
                // narrowest rings, escalate to an actual surface check.
                auto path=local.p-TransferBay::centre(local.p.y,p->mesh%3==2);
                if(local.p.y+R<414.f&&length(v(path.x,0,path.z))+1.34*R<66.f)continue;
                float low=std::max(-26.f,local.p.y-R),high=std::min(428.f,local.p.y+R);
                float z0=TransferBay::centre(low,p->mesh%3==2).z,z1=TransferBay::centre(high,p->mesh%3==2).z;
                float dz=local.p.z-std::clamp(local.p.z,z0,z1);
                if(length(v(local.p.x,0,dz))>R+124)continue;
                if(id==BOARDER){
                    auto dev=[](V a,V e){return std::min(length_squared(a-e),length_squared(a+e));};
                    float error=sqrtf(dev(local.b.x,X)+dev(local.b.y,Y)+dev(local.b.z,Z))*radii[id];
                    float radial=core+1.29f*error+length(v(path.x,0,std::max(0.f,fabsf(path.z)-31.f)));
                    if(local.p.y+height+error<414.f&&radial<66.f){inside++;continue;}
                }
                close++;
                V where;
                if(query.contacts(*meshes[id],local,where)>0&&found.insert({id,code}).second)
                    printf("Contact t %.4f mesh %d flight %d port-local %.3f %.3f %.3f\n",t,id,code,where.x,where.y,where.z);
            }
        };
        scan(-1,{a.eye,ID},-1);
        for(auto& p:a.placements)if(meshes.count(p.mesh/3))scan(p.mesh/3,pose(p.obj),p.flight);
    }
    printf("%.3f m worst loaded radius on the incline. %d swept bodies clear by bounds.\n",core,inside);
    printf("%d exterior samples at %.1f Hz. %d broad phase pairs, %d detailed overlap tests, %zu strikes.\n",count,rate,tests,close,found.size());
    for(auto [id,r]:minimum)printf("Bombing run and breach, mesh %d conservative clearance %.2f m\n",id,r);
    return !found.empty();
}
