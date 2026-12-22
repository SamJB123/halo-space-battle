#include "shots.hpp"
using namespace MarkVI;
using namespace Ventral;
int main(){
 for(float f:{4.5f,5.14f,6.58f,7.2f,7.54f,7.89f,8.23f,8.64f,9.f,47.5f,49.3f,50.2f,50.8f,51.4f,52.34f,52.87f}){
    float t=strokeClock(f);
    State z=launchMan(t);
    Pose frame=f<firstHold?chargeAt(strokeClock(firstHold)):chargeAt(t);
    transform(z,relative(frame,Pose{}));
    int i=f<11;
    auto a=z.shoulder(i);auto w=z.wrist[i];
    auto print=[](V v){printf(" {%.3f,%.3f,%.3f}",v.x,v.y,v.z);};
    V d=w.p-a;
    printf("%.2f",f);print(d);print(face(d,z.elbow[i]).y);print(w.b.y);print(w.b.z);puts("");
 }
}

