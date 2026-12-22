#include "shots.hpp"
#include "sightlines.hpp"
#include <set>
// Verify the measured meshes of out-of-frame traffic as well as the shot.
// Transform only a node's bounds until both trees reach adjacent leaves.
namespace TestStreet {
using namespace Sight;
using namespace Sea;
inline bool both(const Query& x,int i,const Query& y,int j,Pose h,V& point){
    const Node &n=x.tree[i],&m=y.tree[j];
    V centre=(n.box.hi+n.box.lo)*.5f,d=(n.box.hi-n.box.lo)*.5f;
    V r=simd_abs(h.b.x)*d.x+simd_abs(h.b.y)*d.y+simd_abs(h.b.z)*d.z;
    V q=h*centre;
    if(simd::any(q-r>m.box.hi)||simd::any(q+r<m.box.lo))return false;
    if(n.left!=-1&&(m.left==-1||n.end-n.begin>m.end-m.begin)){
        return both(x,n.left,y,j,h,point)||both(x,n.right,y,j,h,point);
    }
    if(m.left!=-1)return both(x,i,y,m.left,h,point)||both(x,i,y,m.right,h,point);
    for(int k=n.begin;k<n.end;k++){
        int index=x.indices[k];V p[3];
        for(int b=0;b<3;b++)p[b]=h*x.mesh[index+b].p;
        for(int b=0;b<3;b++){
            float end=1;V d=p[(b+1)%3]-p[b];
            if(y.first(p[b],d,end,j)!=-1){point=p[b]+d*end;return true;}
        }
    }
    return false;
}
struct Check {
    std::map<int,Mesh> data;
    std::map<int,Query> qs;
    std::map<int,std::pair<float,float>> broken;
    std::map<int,Pose> past;
    struct Contact {int count=0;V center=O;float start=0,end=0;};
    std::map<std::pair<int,int>,Contact> entry;
    int samples=0,actors=0,tests=0,unexpected=0;
    float reach=0,maximum=0,when=0,near=1.e8f;
    int quickest=-1;
    Check(){
        Mesh city("City");
        vector<Mesh> atlas;
        Sea::append(atlas);
        D77::Dropship pelican("D77");pelican.build();
        data.emplace(PELICAN,std::move(pelican));
        Battle a(0);Sea::survey(a,0);
        for(auto &instance:a.placements){
            int idx=instance.mesh/3;
            if(idx<HARBOUR||idx>PALMTREE)continue;
            auto &shape=atlas[(idx-TIDAL)*3].verts;
            auto &o=instance.obj;
            Pose p={o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
            for(int k=0;k<shape.size();k+=3){
                V u=p*shape[k].p,w=p*shape[k+1].p,z=p*shape[k+2].p;
                if(std::max({u.y,w.y,z.y})<.383f||
                  std::min({u.x,w.x,z.x})>273||std::max({u.x,w.x,z.x})<-1312||
                  std::min({u.z,w.z,z.z})>192||std::max({u.z,w.z,z.z})<-195)continue;
                for(int n=0;n<3;n++){auto v=shape[k+n];v.p=p*v.p;city.verts.push_back(v);}
            }
        }
        data.emplace(DISTRICT,std::move(city));
        // The city atlas stops before the orbital mechanisms.
        for(int i=ELAND;i<TIDAL+int(atlas.size()/3);i++){
            if(i==MASONRY||i==RUNNER)continue;
            data.emplace(i,std::move(atlas[(i-TIDAL)*3]));
        }
        for(auto& item:data)qs.emplace(item.first,Query(item.second));
    }
    void frame(float t,float hz){
        ++samples;
        Battle a(t);
        Sea::crossing(a,t+Sea::beach);
        struct Entry {int label,id; Pose from;};
        vector<Entry> active;
        std::set<int> keys;
        for(auto &u:a.placements){
            int m=u.mesh/3,slot=u.flight;
            auto &o=u.obj;
            if(slot<0&&m!=QUAY_STORE&&m!=RETAINING)continue;
            Pose h={o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
            if(slot<0)slot=m;
            if(slot>99){
                actors++;
                if(!keys.insert(slot).second)unexpected++;
                if(past.contains(slot)){
                    auto old=past[slot];
                    auto& bounds=qs.at(m).tree[0].box;
                    V pivot=(bounds.lo+bounds.hi)*.5f;
                    float speed=length(old*pivot-h*pivot)*hz;
                    float rot=std::max({length(old.b.x-h.b.x),length(old.b.y-h.b.y),length(old.b.z-h.b.z)})*hz;
                    if(!std::isfinite(speed)||!std::isfinite(rot)||speed>212.f||rot>9.2f){
                        auto &k=broken[slot];if(k.first==0)k.first=t;k.second=t;
                    }
                    if(speed>maximum){maximum=speed;when=t;quickest=slot;}
                }
                past[slot]=h;
            }
            active.push_back({slot,m,h});
        }
        if(samples>1)for(const auto& item:past)if(!keys.contains(item.first))unexpected++;
        Pose insect=Sea::bull(t);
        for(int i=0;i<4;i++)reach=std::max(reach,plant(insect,i,t).error);
        auto& city=qs.at(DISTRICT);
        V impact;
        auto test=[&](Entry x,Entry y){
            ++tests;
            const auto& a=qs.at(x.id);const auto& b=qs.at(y.id);
            V where;Pose frame=Ventral::relative(y.from,x.from);
            if(!both(a,0,b,0,frame,where)){
                if(y.id==DISTRICT)return;
                if(!both(b,0,a,0,Ventral::relative(x.from,y.from),where))return;
                where=frame*where;
            }
            V p=y.from*where;
            auto& c=entry[{x.label,y.label}];
            if(!c.count){c.start=t;c.center=p;}c.end=t;c.count++;
        };
        for(auto x:active){
            int i=x.label;
            if(i<=99)continue;
            bool jet=i>=820&&i<860,limb=i>=880&&i<=890,truck=i>=920;
            test(x,{DISTRICT,DISTRICT,{}});
            for(auto y:active){
                int j=y.label;
                if(i==j&&i!=RETAINING)continue;
                if(j==QUAY_STORE||j==RETAINING){
                    if(!jet||t<24.9f||i==820)continue;
                    if(j==RETAINING&&fabsf(y.from.p.z-x.from.p.z)>42)continue;
                }else if(j>99){
                    if(j<i)continue;
                    if(jet&&j<860){
                        auto flight=[](int s){return s>=842?(s-842)/4:s==821?1:s==822?2:0;};
                        if(flight(i)==flight(j))continue;
                        if(t<20.7)continue;
                    }
                    if(limb&&j<900)continue;
                    if((i>=910&&i<920)&&j>=910)continue;
                    if(truck&&j>=920)continue;
                }
                test(x,y);
            }
        }
        // Camera obstruction on both sides of the approach. The pivot avoids
        // the intended disappearance of the left Pelican behind the camera.
        V eye=a.eye;
        if(t<16.33||t>22.18f){
            V goal=t<11.04?wing(t,0).p:t<13.48?convoy(t,0).p+Y*1.38f:t<16.33?bull(t).p:
              (t<22.94f?carried(t,2):carried(t,1)).p;
            float s=1;
            if(city.first(eye,goal-eye,s)!=-1){
                auto &c=entry[{ -1,DISTRICT}];
                if(!c.count){c.start=t;c.center=eye+(goal-eye)*s;}c.end=t;c.count++;
            }
        }
    }
    int report(){
        printf("%d exposures, %d moving poses, %d pairs, %zu meshes. Fastest %.2f m/s (%d @%.3f). Reach residual %.5f. ID gaps %d\n",samples,actors,tests,qs.size(),maximum,quickest,when,reach,unexpected);
        for(auto& [key,values]:broken)printf("Motion %d %.3f..%.3f\n",key,values.first,values.second);
        for(auto& [key,c]:entry)printf("Contact %4d %4d %5d %.3f..%.3f at %.2f %.2f %.2f\n",key.first,key.second,c.count,c.start,c.end,c.center.x,c.center.y,c.center.z);
        return unexpected||!broken.empty()||reach>.002f;
    }
};
}
int main(int argc,char** argv){
    TestStreet::Check c;
    float fps=argc>1?atof(argv[1]):60;
    float l=argc>2?atof(argv[2]):0,r=argc>3?atof(argv[3]):28.04f;
    for(int i=0;i<int((r-l)*fps+.5f);i++)c.frame(l+(i+.5f)/fps,fps);
    return c.report();
}
