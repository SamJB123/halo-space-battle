#include "shots.hpp"
#include "sightlines.hpp"
int main(){
  int blocked=0,paths=0;
  for(int lod=0;lod<3;lod++)for(bool ca:{false,true}){
    HomeFleet m("propulsion",lod);
    if(ca){
        m.cruiser();
        Refit kit("dress",lod);kit.fit();m.verts.insert(m.verts.end(),kit.verts.begin(),kit.verts.end());
    }else m.frigate();
    Sight::Query rays(m);
    auto check=[&](V origin,float radius){
        int count=0;float nearest=radius;V hit=O;
        for(int j=0;j<36;j++)for(int i=0;i<240;i++){
            float d=radius*(j+.42)/36.f;
            V start=origin+rx(tau*i/240)*Y*d;
            float end=1001;paths++;
            if(rays.first(start,-X,end)<0)continue;
            ++count;++blocked;
            if(d<nearest){nearest=d;hit=start-X*end;}
        }
        if(count)printf("%s lod %d centre %.2f %.2f %.2f radius %.2f  blocks %d start r=%.3f xyz %.2f %.2f %.2f\n",ca?"Marathon":"Stalwart",lod,origin.x,origin.y,origin.z,radius,count,nearest,hit.x,hit.y,hit.z);
    };
    for(float k:{-1.f,1.f}){
        if(ca){
            check(v(-578,23+66*k,0),60.75*.898);
            for(float h:{-1.f,1.f})check(v(-506,23+38*k,88*h),22.08*.898);
        }else{
            check(v(-239,17,55*k),10.52*.86);
            check(v(-210,14,19*k),6.64*.86);
        }
    }
  }
  printf("%d rays down the exhaust axes of six Marathon and four Stalwart outlets at three detail levels. %d obstructions.\n",paths,blocked);
  return blocked>0;
}
