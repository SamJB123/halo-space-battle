#pragma once
#include "timeline.hpp"
#include <sstream>
#include <iomanip>
#include <filesystem>

// Every offset lives in the authored camera's local basis. Identical values work on
// the 4 metre monitor and a 50 km exterior. Keys never interpolate across a cut.
constexpr int channels=12;
enum CameraVar {TRUCK,LIFT,DOLLY,ORBIT,ELEV,PAN,TILT,BANK,LENS,FOCUS,EXPOSURE,SHAKE};
struct Limit {const char* name;float lo,hi;};
constexpr Limit limits[channels]={
    {"Truck",-2,2},{"Lift",-2,2},{"Distance",-4,4},
    {"Orbit",-180,180},{"Elevation",-85,85},{"Pan",-125,125},{"Tilt",-85,85},
    {"Roll",-180,180},{"Field of view",-60,75},{"Focus",-5,5},{"Exposure",-3,3},{"Shake",-1,2}
};
using Adjustment=array<float,channels>;
using Track=std::map<int,Adjustment>;
constexpr int ncuts=std::size(reel)-1;
inline int inFrame(int cut){return lround(reel[std::clamp(cut,0,ncuts)].time*25);}
// The 25 Hz list is retained for existing edit decisions and script spans.
// The viewfinder, review exports and camera tracks use native exposures.
constexpr double cadence=30000./1001.;
constexpr int exposures=int((originalEnd+tail)*cadence+.5);
inline double frameTime(int frame){return (frame+.5)/cadence;}
inline int shotOf(int frame){return cutIndex(float(frameTime(frame)));}
inline int firstExposure(int cut){
    auto t=reel[std::clamp(cut,0,ncuts)].time;
    int n=std::clamp(int(std::lround(t*cadence)),0,exposures);
    while(n>0&&float(frameTime(n-1))>=t)n--;
    while(n<exposures&&float(frameTime(n))<t)n++;
    return n;
}
inline bool adjustable(int shot){return !reel[shot].media&&reel[shot].unit!=ENDCARD;}
#include "residency.hpp"
struct Edit {
    Track track;
    bool bypass=false;
    static const char* file(){return "edit/cameras.tsv";}
    bool load(const char* path=file()){
        std::ifstream f(path);
        if(!f)return false;
        Track t;bool legacy=true;
        string line;
        while(std::getline(f,line)){
            if(line.starts_with("# Frame at 30000/1001"))legacy=false;
            if(line.empty()||line[0]=='#')continue;
            std::istringstream row(line);
            int frame;
            Adjustment a={};
            if(!(row>>frame)||frame<0||frame>=(legacy?inFrame(ncuts):exposures))return false;
            if(legacy)frame=std::clamp(int(std::floor((frame+.5)*cadence/25.)),0,exposures-1);
            for(int j=0;j<channels;j++){
                if(!(row>>a[j])||!std::isfinite(a[j]))return false;
                a[j]=std::clamp(a[j],limits[j].lo,limits[j].hi);
            }
            t[frame]=a;
        }
        track.swap(t);return true;
    }
    bool save(const char *path=file()){
        string temp=string(path)+".writing";
        std::ofstream f(temp);
        if(!f)return false;
        f<<"# Frame at 30000/1001 fps";
        for(auto v:limits)f<<"\t"<<v.name;
        f<<"\n"<<std::setprecision(9);
        for(auto &entry:track){
            f<<entry.first;for(auto x:entry.second)f<<"\t"<<x;
            f<<"\n";
        }
        f.close();
        return f.good()&&rename(temp.c_str(),path)==0;
    }
    Adjustment at(float time)const{
        Adjustment val={};
        if(track.empty()||bypass)return val;
        int shot=cutIndex(time);
        float cursor=std::clamp(float(time*cadence-.5),float(firstExposure(shot)),float(firstExposure(shot+1)-1));
        auto right=track.lower_bound(int(ceilf(cursor)));
        auto boundary=track.lower_bound(firstExposure(shot));
        bool hasNext=right!=track.end()&&right->first<firstExposure(shot+1);
        if(right==boundary)return hasNext?right->second:val;
        auto left=prev(right);
        if(!hasNext)return left->second;
        float u=s(cursor,left->first,right->first);
        for(int j=0;j<channels;j++)
            val[j]=left->second[j]*(1-u)+right->second[j]*u;
        return val;
    }
    static void apply(Stage &a,Adjustment b){
        V forward=norm3(a.aim-a.eye),right=norm3(cross(forward,a.top)),up=cross(right,forward);
        float d=length(a.eye-a.aim);
        float base=a.focus>0?a.focus:d;
        float zoom=exp2f(b[DOLLY]);
        V shift=(right*b[TRUCK]+up*b[LIFT])*d;
        Basis look=axis(up,-rad(b[ORBIT]))*axis(right,rad(b[ELEV]));
        a.eye=a.aim+shift-look*forward*d*zoom;
        Basis pan=axis(up,-rad(b[PAN]))*axis(right,rad(b[TILT]));
        a.aim=a.eye+look*(pan*forward)*d*zoom;
        a.top=look*(pan*up);
        a.roll+=rad(b[BANK]);
        a.fov=std::clamp(a.fov+b[LENS],5.f,145.f);
        a.focus=base*zoom*exp2f(b[FOCUS]);
        a.exposure*=exp2f(b[EXPOSURE]);
        a.weave*=1+b[SHAKE];a.shake*=1+b[SHAKE];
    }
    Stage layout(float time)const{
        Stage a=locked(time);
        if(!bypass&&!track.empty()&&adjustable(cutIndex(time))){
            auto b=at(time);
            if(b!=Adjustment{})apply(a,b);
        }
        return a;
    }
    Stage scene(float time)const{
        auto a=layout(time);
        if(adjustable(cutIndex(time))){
            static thread_local Visibility::Plan plan;
            plan.preflight(*this,time);
            plan.apply(a,time);
        }
        return a;
    }
} edit;

