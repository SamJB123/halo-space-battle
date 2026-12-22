// Native-frame motion of the operator, relative to the authored camera.
#include "shots.hpp"
int main(){
  double step=1001./30000.;
  FILE *file=fopen("build/rig.csv","w");
  fprintf(file,"frame,shot,time,script,shake,weave,left,up,kick,angular,velocity\n");
  for(int i=0;i<9527;i++){
    float t=(i+.5)*step;
    if(!adjustable(cutIndex(t)))continue;
    auto a=edit.layout(t);
    auto g=a.globals(1920,804,0,0,{},i);
    float u=g.right.w-a.off.x,v=g.up.w-a.off.y,w=a.weave,b=a.shake;
    Q z={u,v,0,0};
    static Q p={},delta={};static int f=-1;
    float k=f+1==i?length(z-p):0,h=f+1==i?length(z-p-delta):0;
    delta=f+1==i?z-p:Q{};p=z;f=i;
    fprintf(file,"%d,%d,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f\n",i,cutIndex(t),t,a.time,b,w,u,v,50*h,50*length(z),50*k);
  }
  fclose(file);
  return 0;
}
