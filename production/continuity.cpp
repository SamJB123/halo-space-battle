#include "shots.hpp"
#include <set>
#include <memory>
#include "sightlines.hpp"
using namespace Cast;
static V xyz(Q t){return {t.x,t.y,t.z};}
const char *klass(int m){
    switch(m){
        case MARATHON:return "Marathon";
        case STALWART:return "Stalwart";
        case KET:return "Ket";
        case SYFON:return "Syfon";
    }
    return "";
}
static string number(int k){char n[9];snprintf(n,sizeof(n),"%02d",k);return n;}
string code(int id){
    if(id==Amber)return "Medii";
    if(id==Penance||id==Day)return "CAS-"+number(id-Day+1);
    if(id>=FirstKet)return "CCS-"+number(id-FirstKet+1);
    return id<8?"CA-"+number(id+1):"FFG-"+number(id-7);
}
struct Screen {
    V f,r,u;
    float lens;
    V eye;
    Screen(const Stage &a){
        f=norm3(a.aim-a.eye);r=axis(f,a.roll)*norm3(cross(f,a.top));u=cross(r,f);
        lens=tanf(rad(a.fov*.5f));eye=a.eye;
    }
    V project(V p)const{
        V d=p-eye;float depth=dot(f,d);return v(dot(r,d)/depth/lens,dot(u,d)/depth/lens,depth);
    }
};
V halfBox(int model){
    switch(model){
        case MARATHON:return {600,191,154};
        case STALWART:return {242,72,78};
        case KET:return {895,164,449};
        case SYFON:return {2673,535,1140};
        default:return {};
    }
}
inline Basis matrix(Object o){return {xyz(o.x),xyz(o.y),xyz(o.z)};}
float extent(Object o,V r,V axis){
    return dot(abs(matrix(o).inv(axis)),r);
}
bool overlaps(const Placement &p,const Placement &q,float distance=0){
    V a=halfBox(p.mesh/3),b=halfBox(q.mesh/3);
    Basis pa=matrix(p.obj),pb=matrix(q.obj);
    V off=xyz(q.obj.origin-p.obj.origin);
    auto separated=[&](V axis){
        if(length_squared(axis)<1e-7)return false;
        return fabsf(dot(off,axis))>extent(p.obj,a,axis)+extent(q.obj,b,axis)+distance*length(axis);
    };
    for(V ax:{pa.x,pa.y,pa.z})if(separated(ax))return false;
    for(V ax:{pb.x,pb.y,pb.z})if(separated(ax))return false;
    for(V ax:{pa.x,pa.y,pa.z})for(V bx:{pb.x,pb.y,pb.z})if(separated(cross(ax,bx)))return false;
    return true;
}
bool crosses(const Placement &p,V start,V end,float pad=0){
    auto o=p.obj;
    V h=halfBox(p.mesh/3)+W*pad;
    V x=matrix(o).inv(start-xyz(o.origin));
    V d=matrix(o).inv(end-start);
    float a=0,b=1;
    for(int j=0;j<3;j++){
        if(fabs(d[j])<.0001f){
            if(fabs(x[j])>h[j])return false;
        }else{
            float l=(-h[j]-x[j])/d[j],r=(h[j]-x[j])/d[j];if(r<l)std::swap(l,r);
            a=std::max(a,l);b=std::min(b,r);
        }
    }
    return a<=b;
}
// Confirm overlapping bounds against the rendered exterior. Keep the
// moving collision candidates in their own local coordinates to avoid
// testing against the ships' (much larger) swept paths.
struct ExactHull {
    Mesh shape;
    Sight::Query test;
    static Mesh assemble(int model){
        if(model==MARATHON||model==STALWART){
            Flight hull("Navy");
            if(model==MARATHON){
                hull.cruiser();
                Refit layer("Armour");layer.fit();
                hull.verts.insert(hull.verts.end(),layer.verts.begin(),layer.verts.end());
            }else hull.frigate();
            return hull;
        }
        Aux hull("Regret");
        if(model==KET)hull.ket();else hull.syfon();
        return hull;
    }
    explicit ExactHull(int model):shape(assemble(model)),test(shape){}
    static const ExactHull& of(const Placement& p){
        static std::map<int,std::unique_ptr<ExactHull>> shapes;
        int model=p.mesh/3;
        auto &entry=shapes[model];
        if(!entry)entry=std::make_unique<ExactHull>(model);
        return *entry;
    }
    static bool touch(const Placement& p,const Placement& q){
        Pose a{xyz(p.obj.origin),matrix(p.obj)},b{xyz(q.obj.origin),matrix(q.obj)};
        V where{};
        return of(p).test.contacts(of(q).shape,Ventral::relative(a,b),where)>0||
               of(q).test.contacts(of(p).shape,Ventral::relative(b,a),where)>0;
    }
    static bool ray(const Placement& p,V start,V delta){
        V root=matrix(p.obj).inv(start-xyz(p.obj.origin));
        V travel=matrix(p.obj).inv(delta);
        float t=1;
        return of(p).test.first(root,travel,t)>=0;
    }
    static bool clearSight(const Placement& p,V eye){
        // A clear ray out of the bounding box is a certificate for an
        // exterior viewpoint, including a low camera above a frigate.
        Basis axes=matrix(p.obj);
        for(V axis:{axes.y,axes.z,-axes.z,axes.x,-axes.x,-axes.y})
            if(!ray(p,eye,axis*8192.f))return true;
        return false;
    }
    static bool insideBreach(const Placement& p,V eye){
        // A conservative lower bound on the radius of the ragged cut
        // in shade.metal, including the tapered inner pressure decks.
        if(p.mesh/3!=SYFON||!p.obj.seams[0].w)return false;
        V q=matrix(p.obj).inv(eye-xyz(p.obj.origin))-xyz(p.obj.hit);
        V dir=xyz(p.obj.path);
        float u=dot(q,dir);
        return u> -233&&u<457&&length(q-dir*u)<p.obj.hit.w*.595f*(1-.43f*s(u,0,425));
    }
};
void inspect(float t){
    Stage a=edit.scene(t);Screen screen(a);
    if(reel[cutIndex(t)].unit==HARPER||reel[cutIndex(t)].unit==RAIN){
        V tube=screen.project(deployed(0,a.time)*muzzleAt(0));
        printf("Tube at %+.3f %+.3f\n",tube.x,tube.y);
    }
    for(const auto& p:a.placements){
        if(p.registry<0)continue;
        V pt=screen.project(xyz(p.obj.origin));
        if(pt.z>0&&fabs(pt.x)<=1.32f&&fabs(pt.y)<.69){
            float w=halfBox(p.mesh/3).x/(pt.z*screen.lens);
            printf("%s %d   %+.3f %+.3f  %.1f m    radius %.3f\n",code(p.registry).c_str(),p.registry,pt.x,pt.y,pt.z,w);
        }
    }
}
int main(int argc,char** argv){
    if(argc>2&&string(argv[1])=="--at"){inspect(atof(argv[2]));return 0;}
    if(argc>2&&string(argv[1])=="--edit")edit.load(argv[2]);
    int end=argc==2?std::min(atoi(argv[1]),exposures):exposures;
    int errors=0;
    struct Appearance {int first=10000,last=-1,frames=0;};
    std::array<Appearance,Total> log={};
    std::ofstream continuity("build/continuity.csv");
    continuity<<"frame,seconds,shot,Marathon,Stalwart,Medii,Syfon,Ket,Cairo,Malta,Athens,Longsword,Seraph,Tick,Pelican,MAC,ordnance,missile_flights\n";
    std::set<string> seen;
    auto mark=[&](string key,float t,bool fail=false){
        if(seen.insert(key).second){printf("%7.3f  %s %s\n",t,fail?"ERROR":"review",key.c_str());errors+=fail;}
    };
    for(int fi=0;fi<end;fi++){
        float t=frameTime(fi);
        Stage a=edit.scene(t);
        std::array<int,Total> members={};
        std::array<int,COUNT> count={};
        std::array<int,3> stations={},weapons={};
        vector<Placement> ships;
        if(!(a.fov>3&&a.fov<149&&length(a.eye-a.aim)>.01&&length(a.eye)<1e8))mark("Camera",t,true);
        for(auto& p:a.placements){
            int m=p.mesh/3;
            int id=p.registry;
            if(m==CAIRO||m==MALTA){
                int slot=int(p.obj.state.w)-142;
                if(slot>=0&&slot<3){
                    if(++stations[slot]>1)mark("Repeated platform",t,true);
                    if((slot==1&&scoreTime(t)>maltaBeat)||(slot==2&&scoreTime(t)>athensBeat))mark("Platform after loss",t,true);
                }
            }
            if(*klass(m)){
                if(id<0||id>=Total||model(id)!=m){mark("Unassigned "+string(klass(m))+" in "+reel[cutIndex(t)].slug,t,true);continue;}
                if(id==Amber&&p.obj.state.w!=142)mark("FFG-142 marking",t,true);
                if(m==STALWART&&id!=Amber&&p.obj.state.w==142)mark("Duplicate FFG-142",t,true);
                if(fabs(p.obj.path.w)>.5)continue;
                if(!present(id,scoreTime(t)))mark("Post-loss "+code(id),t,true);
                if(++members[id]>1)mark("Clone "+code(id),t,true);
                auto& z=log[id];z.first=std::min(fi,z.first);z.last=std::max(fi,z.last);z.frames++;
                for(const auto &other:ships){
                    if(overlaps(other,p)&&ExactHull::touch(other,p))mark(string(reel[cutIndex(t)].slug)+" volume "+code(other.registry)+" / "+code(p.registry),t);
                }
                if(crosses(p,a.eye,a.eye+.05*X)&&!ExactHull::insideBreach(p,a.eye)&&!ExactHull::clearSight(p,a.eye)&&!(id==Penance&&reel[cutIndex(t)].unit==ASSAULT_WAVE&&a.time<127.76))mark(string(reel[cutIndex(t)].slug)+" camera inside bounds "+code(id),t);
                ships.push_back(p);
            }
            count[m]++;
        }
        if(reel[cutIndex(t)].unit==LINE&&(count[MARATHON]!=8||count[STALWART]-members[Amber]!=67))mark("Fifth Fleet count",t,true);
        if(reel[cutIndex(t)].unit==HOLD&&(count[SYFON]!=2||count[KET]!=13))mark("Regret count",t,true);
        for(auto& p:a.paths)if(p.active){
            weapons[p.kind]++;
            if(p.kind==0||((t>=when(157.56f)&&t<shieldTime)&&p.kind==1)){
                for(auto &h:ships){
                    if(h.registry>=Day||h.registry==p.mark||h.registry==p.gun)continue;
                    if(crosses(h,p.start,p.start+.01f*X,5))continue;
                    V delta=norm3(p.stop-p.start)*250;
                    if(crosses(h,p.head,p.head+delta)&&ExactHull::ray(h,p.head,delta))
                        mark("Shot crosses "+code(h.registry)+" in "+reel[cutIndex(t)].slug,t);
                }
            }
        }
        continuity<<fi<<","<<std::fixed<<std::setprecision(5)<<t<<","<<reel[cutIndex(t)].slug;
        for(int k:{count[MARATHON],count[STALWART]-members[Amber],members[Amber],count[SYFON],count[KET],stations[0],stations[1],stations[2],count[LONGSWORD],count[SERAPH],count[BOARDER],count[PELICAN],weapons[0],weapons[1],weapons[2]})continuity<<","<<k;
        continuity<<"\n";
    }
    std::ofstream registry("build/registry.csv");
    registry<<"production_slot,command,class,name,first_frame,last_frame,frames_staged,loss_in_film_seconds\n";
    for(int id=0;id<Total;id++){
        auto &z=log[id];
        if(z.frames==0&&(id!=Amber||end>firstExposure(ncuts-4)))mark("Absent "+code(id),0,true);
        registry<<code(id)<<","<<(id==Amber?"Medii":id<Fifth?"Fifth Fleet":"Sacred Consecration")<<","<<klass(model(id))<<","<<name(id)<<","<<z.first<<","<<z.last<<","<<z.frames<<",";
        if(lost(id)<1e5)registry<<when(lost(id));
        registry<<"\n";
    }
    printf("%d frames. %d registry errors. %zu geometry alerts.\n",end,errors,seen.size()-errors);
    return errors!=0;
}


