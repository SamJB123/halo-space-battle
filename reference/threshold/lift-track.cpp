// Compare onset, ascent and the launch slide against the supplied reel.
#include "shots.hpp"
#include <cstdio>
using namespace Ventral;
int main(){
    V prev={},home=chargeCenter(Closing::pilot(Closing::sec(2522)));
    float minDy=100,minDz=100,maxDy=-100;
    int first=0;
    puts("frame,source,elevation_mm,travel_mm");
    for(int j=0;j<60*20;j++){
        float f=2518.f+j*.05f;
        V v=chargeCenter(Closing::pilot(f*(1001.f/30000.f)))-home;
        if(j%20==10)printf("%d,%d,%.4f,%.4f\n",int(f)+3480,int(f),v.y*1000,v.z*1000);
        if(length(v)>.0001&&!first)first=int(f)+3480;
        if(f>2523.3&&f<2558){
            minDy=std::min(v.y-prev.y,minDy);minDz=std::min(v.z-prev.z,minDz);
            maxDy=std::max(v.y-prev.y,maxDy);
        }
        prev=v;
    }
    fprintf(stderr,"First motion over .1 mm at %d, vertical velocity %.5f..%.5f m/s, smallest axial velocity %.6f m/s\n",first,minDy*600,maxDy*600,minDz*600);
}
