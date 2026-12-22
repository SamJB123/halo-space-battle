#include "survey.hpp"
#include <map>
#include <cstdio>
struct Route {
    int kind,gun,target;
    V src,dst,pos;
    float step,first,largest,entry;
    int end,samples;
};
int main(int argc,char** argv){
    std::map<int,Route> routes;
    const int hz=argc>1?atoi(argv[1]):90;
    FILE *fd=fopen("build/traces.csv","w");
    fprintf(fd,"trace,gun,target,kind,start,end,samples,range,speed,start_offset,end_offset\n");
    int issues=0,duplicates=0,missing=0,fast=0;
    for(int f=96*hz;f<283.28*hz;f++){
        float t=f/float(hz);
        auto scene=survey(t);
        for(auto& p:scene.paths)if(p.active&&p.gun>=0){
            float from=length(p.start-p.head);
            auto [r,fresh]=routes.try_emplace(p.trace,Route{p.kind,p.gun,p.mark,p.start,p.stop,p.start,0,t,0,from,f-1,0});
            auto& line=r->second;
            float ds=length(line.src-p.start),dd=length(line.dst-p.stop);
            if(line.gun!=p.gun||line.target!=p.mark||line.kind!=p.kind||ds>.95||dd>.95){
                if(issues++<9)printf("Changed endpoints %d at %.4f. %.3f %.3f m\n",p.trace,t,ds,dd);
            }
            if(line.end==f){
                if(duplicates++<6)printf("Duplicate %d at %.5f\n",p.trace,t);
            }else if(line.end<f-1){
                if(missing++<9)printf("Interrupted %d at %.5f to %.5f\n",p.trace,line.end/float(hz),t);
            }
            line.step=length(p.head-line.pos);
            if(!fresh)line.largest=std::max(line.largest,line.step);
            line.end=f;line.pos=p.head;line.samples++;
        }
    }
    int early=0,incoming=0;
    for(auto &[key,r]:routes){
        float speed=r.largest*hz,start=r.first,stop=r.end/float(hz),end=length(r.dst-r.pos);
        // Flag isolated steps out of proportion to the route. The
        // fastest lasers maintain over 41 km/s across their entire run.
        if(speed*std::max(stop-start,1.f/hz)>3.3f*length(r.src-r.dst)){
            if(fast++<6)printf("Fast %d at %.4f, %.0f m/s\n",key,r.first,speed);
        }
        if(end>r.largest*1.33+.5f&&stop<283.2f){
            if(early++<12)printf("Ends early %d at %.3f, %.1f m from target (%d to %d)\n",key,stop,end,r.gun,r.target);
        }
        if(r.entry>r.largest*1.33f+.5f){
            if(incoming++<5)printf("Late start %d, %.3f after %.1f m (%d to %d)\n",key,r.first,r.entry,r.gun,r.target);
        }
        fprintf(fd,"%d,%d,%d,%d,%.4f,%.4f,%d,%.4f,%.4f,%.3f,%.3f\n",key,r.gun,r.target,r.kind,start,stop,r.samples,
              length(r.src-r.dst),speed,r.entry,end);
    }
    fclose(fd);
    printf("%zu paths at %d Hz. Changes %d, duplicates %d, gaps %d, fast %d, late %d, truncated %d\n",
      routes.size(),hz,issues,duplicates,missing,fast,incoming,early);
    return issues||duplicates||missing||fast||early||incoming;
}
