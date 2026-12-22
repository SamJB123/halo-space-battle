// Resolve the opening counter-volley against the moving hull meshes.
// A frigate crossing the firing lane can take the hit instead. Store
// the wound relative to its plating so both the heat and the scorch stay.
#include "sightlines.hpp"
#include "refit.hpp"
namespace Ballistics {
struct Response{
    int gun,bank,target;
    V port,origin,hit,local,normal;
    float launch,contact;
};
constexpr float boltSpeed=3857.f;
inline const vector<Response>& responses(){
    static const vector<Response> table=[](){
        HomeFleet cruiser("CA survey"),frigate("FFG survey");
        cruiser.cruiser();frigate.frigate();
        Refit rig("Armour");rig.fit();
        cruiser.verts.insert(cruiser.verts.end(),rig.verts.begin(),rig.verts.end());
        // Do not register a contact on paint above the armour.
        for(auto hull:{&cruiser,&frigate}){
            auto& raw=hull->verts;
            raw.erase(std::remove_if(raw.begin(),raw.end(),[](const auto& v){
                int m=int(v.attrib.z);
                return (m>=STENCIL&&m<=GLYPH)||m==EAGLE||m==ROUNDEL;
            }),raw.end());
        }
        Sight::Query ca(cruiser),ff(frigate);
        vector<Response> answer;
        for(int i:{1,3,4,6,7,9,11,12,13,15}){
            int j=lineShips[i].objective;
            if(outer[j].hull==SYFON)continue;
            for(int k=0;k<2;k++){
                // The steeply oblique shot needs the two starboard tubes.
                int bank=i==12?1-k:0;
                V port=Plasma::throat(bank,(i==12||k)?1:-1).p;
                float fire=98.67f+.211f*i+.186f*k;
                V p=opposition(j,fire)*port;
                float time=4.86f;
                for(int n=0;n<5;n++)time=length(defender(i,fire+time).p-p)/boltSpeed;
                V d=norm3(defender(i,fire+time).p-p);
                Response hit={Corridor::contacts[j],i*2+k,-1,port,p,O,O,O,fire,fire+time+.38f};
                for(int id=0;id<Cast::Fifth;id++){
                    auto local=[&](float t){
                        auto h=Theatre::intoGun(Theatre::shipAt(id,t));
                        return h.b.inv(p+d*((t-fire)*boltSpeed)-h.p);
                    };
                    const auto& shape=id<8?ca:ff;
                    V a=local(fire);
                    for(float t=fire;t<hit.contact;){
                        float u=std::min(hit.contact,t+.037f);
                        V b=local(u);
                        float param=1;
                        int index=shape.first(a,b-a,param);
                        if(index>=0){
                            hit.contact=t+param*(u-t);
                            hit.target=id;
                            hit.hit=p+d*(boltSpeed*(hit.contact-fire));
                            hit.local=a+param*(b-a);
                            V n=shape.mesh[index].n;
                            hit.normal=dot(n,b-a)<0?n:-n;
                            break;
                        }
                        a=b;t=u;
                    }
                }
                assert(hit.target>=0);
                answer.push_back(hit);
            }
        }
        return answer;
    }();
    return table;
}
inline void reply(Battle& a,float t){
    if(t<98.f||t>113.f)return;
    for(auto& r:responses()){
        float age=t-r.launch,b=t-r.contact;
        if(age<-.23f||b>3.3f)continue;
        auto h=Theatre::intoGun(Theatre::shipAt(r.gun,t));
        a.port(h,r.port,51*s(age,-.17f,-.031f)*s(age,.26,.085));
        a.shot(r.origin,r.hit,r.launch,boltSpeed,6.1,806,r.bank%2?LILAC:ARC,2.13);
        auto& shot=a.paths.back();
        shot.gun=r.gun;shot.mark=r.target;shot.trace=8000000+r.bank;
        a.flare(h*r.port,89,age,.09,ARC);
        if(b<=0)continue;
        auto struck=Theatre::intoGun(Theatre::shipAt(r.target,t));
        V p=struck*r.local,n=struck.b*r.normal;
        float size=r.target<8?61.f:41.f;
        if(b<1.61f)a.blast(p,n,size,b,83+r.bank,.99,4,33);
        a.light(p+n*size*.52f,EMBERS*expf(-b*2.56f)*.48,size*.83f);
    }
}
inline void scars(Stage& a,float t){
    if(t<98.f)return;
    for(const auto& r:responses()){
        if(t<r.contact)continue;
        for(auto& p:a.placements){
            if(p.registry!=r.target)continue;
            if(p.mesh/3!=MARATHON&&p.mesh/3!=STALWART)continue;
            for(auto& patch:p.obj.seams)if(!patch.w){
                patch=q(r.local,.0001f+t-r.contact);break;
            }
        }
    }
}
}

