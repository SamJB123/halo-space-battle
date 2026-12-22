// For the Downrange source snapshot. Build with -Iproduction.
#include "shots.hpp"
int main(){for(float ct:{150.70f,157.56f,158.78f,160.94f,163.44f}){
 auto a=direct(lead+ct-.002f),b=direct(lead+ct+.002f);
 std::map<int,Placement> x,y;
 for(auto k:a.placements)if(k.registry>=0)x[k.registry]=k;
 for(auto k:b.placements)if(k.registry>=0)y[k.registry]=k;
 float maxD=0,maxMove=0;
 int moved=0,added=0,removed=0,lod=0,idx=-1;
 auto field=[&](Battle& a,V point){
  V d=norm3(a.aim-a.eye),r=axis(d,a.roll)*norm3(cross(d,a.top));V p=point-a.eye;
  float depth=dot(d,p),aperture=tanf(rad(a.fov*.5));
  return depth>0?std::max(abs(dot(r,p)),abs(dot(cross(r,d),p))/.41875f)/(aperture*depth):1000.f;
 };
 for(auto [k,p]:x){
  if(!y.count(k)){removed++;continue;}
  auto other=y[k];
  float d=length(other.obj.origin.xyz-p.obj.origin.xyz);
  if(d>20){moved++;if(maxD<d){maxD=d;idx=k;}}
  if(p.mesh!=other.mesh)lod++;
 }
 float nearest=1e10; int close=0;
 for(auto [k,p]:y)if(!x.count(k)){added++;float dist=field(b,p.obj.origin.xyz);nearest=std::min(nearest,dist);if(dist<1.1)close++;}
 printf("t %.3f changes %d lost %d added %d (centres onscreen %d, nearestedge %.3f) lod %d max %.1f m id=%d clock %.3f %.3f\n",ct,moved,removed,added,close,nearest,lod,maxD,idx,a.time,b.time);
 if(moved)for(auto [k,p]:x)if(y.count(k)&&length(y[k].obj.origin.xyz-p.obj.origin.xyz)>20)printf("  %d moved %.0f c1 %.2f c2 %.2f\n",k,length(y[k].obj.origin.xyz-p.obj.origin.xyz),field(a,p.obj.origin.xyz),field(b,y[k].obj.origin.xyz));
}
}
