#include "shots.hpp"
#include "sightlines.hpp"
using namespace Sight;
int launchTest(){
    int errors=0;
    Aux body("Tick"),jaw("Fingers",1),rail("Bay");
    body.tick();jaw.brake();rail.bay(true);
    Query hull(body),rack(rail);
    int clashes[3]={},steps=0;
    for(int i=-56;i<=115;i++){
        float t=embark(0)+.01f*i;
        Pose pod=tick(t,0);
        V centre=nest(t)*dock(0);
        V rel=nest(t).b.inv(pod.p-centre);
        float age=t-embark(0);
        if(age<=driveCatch&&length(pod.b.x+X)>.0001f)errors++;
        V pos;
        if(i<=29&&rack.contacts(body,{rel,ID},pos)>0)clashes[2]++;
        if(i>72)continue;
        auto scene=direct(lead+54.32f+(t-124.88f)*2.84f/2.88f);
        int found=0;
        for(auto &p:scene.placements){
            if(p.mesh/3!=CLASP)continue;
            auto vec=[](Q a){return v(a.x,a.y,a.z);};
            V base=vec(p.obj.origin);
            if(length(base-centre)>58)continue;
            found++;
            Pose local={pod.b.inv(base-pod.p),{pod.b.inv(vec(p.obj.x)),pod.b.inv(vec(p.obj.y)),pod.b.inv(vec(p.obj.z))}};
            int cuts=hull.contacts(jaw,local,pos);
            if(cuts>0)clashes[base.x>centre.x]++;
        }
        if(found!=4)errors++;
        steps++;
    }
    printf("Clasp checks over %d steps. Intersections fore %d, aft %d, transfer bay %d\n",steps,clashes[0],clashes[1],clashes[2]);
    errors+=clashes[0]+clashes[1]+clashes[2];
    float separation=1.e5f;
    for(int i=0;i<2600;i++){
        float t=74.f+i*.01f;
        Pose positions[nTicks];
        for(int j=0;j<nTicks;j++)if(survived(j)){
            positions[j]=releasePose(j,t);
            for(int k=0;k<j;k++)if(survived(k))
                separation=std::min(separation,length(positions[k].p-positions[j].p));
        }
    }
    printf("Nearest clearance between retreating craft centres %.1f m\n",separation);
    return errors+(separation<85);
}
int batteryTest(){
    using namespace Counterfire;
    Aux ship("Battlecruiser");
    ship.ket();Query q(ship);
    int errors=0;
    for(int j=0;j<3;j++){
        V origin=port(j);
        V dir=attacker(ignition(j)).b.inv(bearing(ignition(j),j));
        dir=norm3(dir);
        if(length(dir-Plasma::throat(j,-1).b.x)>.0001f)errors++;
        float t=5000;
        int h=q.first(origin,dir,t);
        printf("K12 array %d local heading %.3f %.3f %.3f. ",j,dir.x,dir.y,dir.z);
        if(h<0)printf("Clear\n");
        else{
            printf("Intercepts material %.0f after %.2f m\n",ship.verts[h].attrib.z,t);
            errors++;
        }
    }
    for(int j=0;j<3;j++){
        // Test the actual curved path and its neighbourhood in the
        // moving cruiser's local frame through the first 2 km of flight.
        int crossings=0;
        for(int k=-1;k<12;k++){
            float radius=k<0?0:(j==0?7.1f:5.84f);
            V prev=O;
            for(int i=0;i<=420;i++){
                float t=ignition(j)+i*.0005f;
                auto h=attacker(t);
                V direction=h.b.inv(bearing(t,j));
                V tip=h.b.inv(packet(t,j)-h.p)+face(direction)*rx(k*tau/12)*Y*(radius*s(i,0,6));
                if(i){
                    float limit=1;
                    if(q.first(prev,tip-prev,limit)>=0)crossings++;
                }
                prev=tip;
            }
        }
        printf("K12 curve and hot core %d, %d intersections\n",j,crossings);
        errors+=crossings;
    }
    return errors;
}
int vls(){
    int errors=0;
    for(bool heavy:{true,false}){
        HomeFleet ship("Lids");
        if(heavy){
            ship.cruiser();Refit extra("Armour");extra.fit();
            ship.verts.insert(ship.verts.end(),extra.verts.begin(),extra.verts.end());
        }else ship.frigate();
        int n=heavy?32:28;
        int panels[32]={};
        for(auto &v:ship.verts)if(v.attrib.z>=1000){
            int u=int((v.attrib.z-1000)/100);
            panels[u]++;
            V hinge={v.p.x,v.attrib.x,v.attrib.y};
            v.p=hinge+rx(-1.602)*(v.p-hinge);
        }
        Query deck(ship);
        for(int i=0;i<n;i++){
            if(!panels[i])errors++;
            V p=Deck::launch(heavy,i);
            for(int k=0;k<16;k++){
                float t=500.f;
                int hit=deck.first(p+ry(k*tau/16)*X*1.07,Y,t);
                if(hit>=0){
                    printf("Obstruction at %d in %s after %.2f m\n",i,heavy?"Marathon":"Stalwart",t);errors++;break;
                }
            }
        }
    }
    printf("Tested all 60 firing cells with the lids open.\n");
    return errors;
}
int exchange(){
    using namespace Riposte;
    int errors=0,checks=0;
    Aux enemy("Ket");enemy.ket();Query ribs(enemy);
    V d=target(send).b.inv(norm3(plasma(send+.01f)-origin()));
    float t=1830;
    int hit=ribs.first({-123,-131,0},d,t);
    if(hit>=0){
        printf("Torpedo intersects material %.0f after %.2f m\n",enemy.verts[hit].attrib.z,t);
        errors++;
    }
    for(bool heavy:{true,false}){
        HomeFleet ship("Flight path");
        if(heavy){
            ship.cruiser();Refit extra("Armour");extra.fit();
            ship.verts.insert(ship.verts.end(),extra.verts.begin(),extra.verts.end());
        }else ship.frigate();
        for(auto &v:ship.verts)if(v.attrib.z>=1000){
            V hinge={v.p.x,v.attrib.x,v.attrib.y};
            v.p=hinge+rx(-1.602)*(v.p-hinge);
        }
        Query q(ship);
        for(int id: {F(33),F(13),F(1),0}){
            if((id==0)!=heavy)continue;
            bool rip=id==F(33)||id==F(13);
            int total=id==F(33)?24:id==F(13)?11:id==F(1)?18:32;
            float start=rip?release(id):archerAt(id);
            int blocked=0;
            for(int i=0;i<100+total*12;i++){
                float at=start+i*.01f;
                Pose host=rip?frigate(id,at):deployed(id,at);
                Battle a(at);a.eye=host.p;
                if(rip)rockets(a,id);else archers(a,id);
                for(auto &item:a.placements){
                    if(item.mesh/3!=ARCHER||item.obj.state.x<0)continue;
                    auto atLocal=[&](Q v){return host.b.inv(V{v.x,v.y,v.z});};
                    auto o=item.obj;
                    V p=atLocal(o.origin-::q(host.p));
                    V front=atLocal(o.x),up=atLocal(o.y),side=atLocal(o.z);
                    if(p.y>(heavy?205:102))continue;
                    checks++;
                    for(int l=0;l<9;l++){
                        float angle=l*PI*.25;
                        V rim=l==8?O:.68f*(up*cosf(angle)+side*sinf(angle));
                        V root=p-.33f*front+rim;
                        float limit=9.29f;
                        int index=q.first(root,front,limit);
                        if(index<0)continue;
                        V point=root+limit*front;
                        if(!blocked++)printf("%d fouls deck %.4f at %.2f %.2f %.2f\n",id,at,point.x,point.y,point.z);
                        break;
                    }
                }
            }
            if(blocked)errors++;
        }
    }
    printf("%d near-deck flight samples checked\n",checks);
    return errors;
}
int main(){
    int errors=launchTest()+batteryTest()+vls()+exchange();
    printf("%d issues\n",errors);
    return errors>0;
}
