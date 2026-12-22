#include "shots.hpp"
#include <vector>
#include <cstdio>
struct Pilot{V p,bow;float burn;};
struct Cross{V diff;float boost,length2;};
int main(int argc,char **argv){
  constexpr int N=otherWings*wingSize,H=50;
  float hz=argc>1?atof(argv[1]):60;
  int n=int(45*hz);
  std::vector<Pilot> air(n*(N+H));
  for(int i=0;i<n;i++){
     auto row=&air[i*(N+H)];
     float t=123.25f+i/hz;
     Battle a(t);
     wings(a,t,false);
     for(auto& p:a.placements)if(p.flight>=H){
         int j=p.flight-H;
         row[p.flight]={p.obj.origin.xyz,p.obj.x.xyz,spread(t-sail(j))};
     }
     for(int j=0;j<nTicks;j++)if(
           (t<145.52f?t<shotDown(j)&&(j!=6||t<137.4f):survived(j))){
        auto h=t<145.52f&&t<unlatch(j)+70.56f?tick(t,j):releasePose(j,t-70.56f);
        row[j]={h.p,h.b.x,0};
     }
  }
  int changed=0,fails=0;
  for(int j=H;j<H+N;j++){
    std::vector<Cross> checks;
    for(int i=0;i<n;i++){
        auto row=&air[i*(N+H)];
        if(length_squared(row[j].bow)<.1f)continue;
        for(int h=0;h<j;h++){
          V d=row[j].p-row[h].p;if(length_squared(d)>sq(648.f)||length_squared(row[h].bow)<.01f)continue;
          checks.push_back({d,row[j].burn,0});
        }
    }
    auto test=[&](V r){
        for(auto& c:checks){
           V d=c.diff+c.boost*r;
           // Air space for both tubes. Allow staggered rails and clear
           // the extended dorsal claws as well as the motors.
           if(length_squared(d)<sq(69.f)&&fabsf(d.x)<66.5f&&length_squared(v(d.x*.683f,d.y,d.z))<sq(46.71f))return false;
        }
        return true;
    };
    if(test(O))continue;
    int k=1; V pos;
    for(;k<=2304;k++){
       float a=k*2.399963f;pos=v(0,cosf(a),sinf(a))*(11.19f*sqrtf(k));
       if(test(pos))break;
    }
    if(k>2304){fprintf(stderr,"no separation for slot %d\n",j-H);fails++;continue;}
    changed++;
    for(int i=0;i<n;i++){
       auto& q=air[i*(N+H)+j];q.p+=pos*q.burn;
    }
    printf("    case %d:return v(0,%.5f,%.5f);\n",j-H,pos.y,pos.z);
  }
  fprintf(stderr,"%.0f Hz. %d offsets and %d unresolved flights.\n",hz,changed,fails);
  return fails>0;
}

