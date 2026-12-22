#include "survey.hpp"
#include "sightlines.hpp"
#include <set>
#include <memory>
#include <unordered_map>
using namespace Cast;
static V point(Q p){return v(p.x,p.y,p.z);}
int main(int argc,char** argv){
   HomeFleet m("Cruiser"),f("FFG");Aux k("Ket"),d("CAS");
   m.cruiser();f.frigate();k.ket();d.syfon();
   Refit eq("Armour");eq.fit();m.verts.insert(m.verts.end(),eq.verts.begin(),eq.verts.end());
   Sight::Query ca(m),ff(f),cc(k),cas(d);
   std::map<int,const Sight::Query*> meshes={{MARATHON,&ca},{STALWART,&ff},{KET,&cc},{SYFON,&cas}};
   std::unordered_map<int,V> previous;
   std::unordered_map<int,Pose> oldCraft;
   int tagged=0,clash=0,vis=0;
   std::set<std::pair<int,int>> seen;
   FILE* out=fopen("build/screenfire.csv","w");
   fprintf(out,"time,rounds,visible,volume\n");
   float start=argc>1?atof(argv[1]):115.48f,end=argc>2?atof(argv[2]):194.01f;
   float step=1.f/60;
   for(int i=0;i<int((end-start)/step);i++){
       float now=start+step*i;
       auto a=survey(now);
       std::unordered_map<int,Pose> craft;
       for(auto& p:a.placements)if(p.registry>=0&&p.obj.path.w==0)
           craft[p.registry]={point(p.obj.origin),{point(p.obj.x),point(p.obj.y),point(p.obj.z)}};
       for(auto& p:a.placements)if(p.mesh/3>=RELIC&&p.mesh/3<RELIC+10)
           craft[Day]=flagship(a.time);
       int live=0,visible=0,blocks=0;
       V f=norm3(a.aim-a.eye),r=axis(f,a.roll)*norm3(cross(f,a.top)),u=cross(r,f);
       float aperture=tanf(rad(a.fov*.5));
       for(auto& q:a.paths){
           if(!q.active||q.gun<0)continue;
           live++;
           bool first=!previous.count(q.trace);
           if(first)tagged++;
           V p0=first?q.start:previous[q.trace],p1=q.head;
           previous[q.trace]=p1;
           V delta=p1-a.eye;
           float depth=dot(f,delta);
           bool film=depth>0&&abs(dot(r,delta))<aperture*depth&&abs(dot(u,delta))<aperture*depth*804/1920;
           visible+=film;
           for(auto& [id,h]:craft){
               if(q.mark==id)continue;
               V y=h.b.inv(p1-h.p);
               auto &mesh=*meshes[model(id)];
               Pose prev=oldCraft.count(id)?oldCraft.at(id):h;
               V x=prev.b.inv(p0-prev.p);
               // The first segment starts at a sub-frame time. Test from the
               // physical port in that instant's local axes.
               if(first&&id==q.gun&&length(p1-p0)<250){
                   float along=length(p1-p0)/std::max(1.f,length(q.stop-q.start));
                   if(along<.07f){
                       if(id==Penance||id==Day){
                           V port=Plasma::bore(2,y.z>0?1:-1);
                           x=port;
                       }
                   }
               }
               if(!mesh.tree[0].box.ray(x,y-x,1))continue;
               if(id==q.gun&&q.kind==2&&length(p1-q.start)<53)continue;
               float run=1;
               if(mesh.first(x,y-x,run)<0)continue;
               if(id==q.gun&&length(p0+run*(p1-p0)-q.start)<14)continue;
               if(seen.emplace(q.trace,id).second){
                   printf("  %6.2f   %d -> %d past %d   %s   %d %.0f m\n",now,q.gun,q.mark,id,film?"on":"off",q.trace,length(p0+run*(p1-p0)-q.start));clash++;
                   int m=mesh.first(x,y-x,run=1.f);
                   auto msg=[](V x){printf(" [%.2f %.2f %.2f]",x.x,x.y,x.z);};
                   printf("sim %.4f time %.4f mat %.0f",a.time,now,(m<0?-1:mesh.mesh[m].attrib.z));msg(x);msg(y);msg(x+run*(y-x));msg(h.b.inv(q.start-h.p));puts("");
               }
               blocks++;
           }
       }
       oldCraft=std::move(craft);
       fprintf(out,"%.4f,%d,%d,%d\n",now,live,visible,blocks);vis+=visible>0;
   }
   fclose(out);
   printf("Tested %d flight paths. %d through other hulls. New shots in frame for %.1f s of %.1f s.\n",tagged,clash,vis*step,end-start);
   return clash>0;
}

