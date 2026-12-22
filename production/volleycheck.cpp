// Compare the action recorded through two lenses. Build against each version
// of the renderer. Positions, firing points, orientations and in-flight
// heads are serialized in one order, independently of the chosen lens.
#include "shots.hpp"
#include <cstdio>
#include <set>
using namespace Cast;
int main(int argc,char** argv) {
    if(argc!=2)return 1;
    std::string folder=argv[1];
    FILE *log=fopen((folder+"/camera.csv").c_str(),"w");
    FILE *raw=fopen((folder+"/staging.bin").c_str(),"wb");
    if(!log||!raw)return 2;
    fprintf(log,"frame,seconds,action,ex,ey,ez,yaw,elevation,roll,fov,focus,lead_x,lead_y,goal_x,goal_y,visible_fleet,rounds,archers,all_rounds,all_archers\n");
    int draws=0,poses=0,arcs=0;
    std::set<int> tagged,bores;
    // Start before the first MAC. Finish beyond shield failure.
    for(int f=5000;f<5588;f++){
        float t=(f+.5)*1001./30000.;
        auto a=direct(t);
        auto g=a.globals(3840,1608,0,0,{},f);
        V d=norm3(a.aim-a.eye),right=norm3(cross(d,a.top));
        float yaw=atan2f(d.z,d.x)*180/PI,elev=asinf(d.y)*180/PI;
        float roll=atan2f(dot(cross(d,right),g.right.xyz),dot(right,g.right.xyz))*180/PI;
        auto pos=[&](V p){
            V u=p-a.eye;
            float depth=dot(u,d);
            return v(.5+.5*(dot(u,g.right.xyz)/(depth*g.eye.w)+g.right.w),
                     .5-.5*g.aspect*(dot(u,g.up.xyz)/(depth*g.eye.w)+g.up.w),depth);
        };
        auto in=[&](V point){
            V s=pos(point);return s.z>.24&&s.x>=0&&s.x<1&&s.y>=0&&s.y<1;
        };
        auto save=[&](auto k){fwrite(&k,sizeof(k),1,raw);};
        auto write=[&](V p){save(p.x);save(p.y);save(p.z);};
        save(f);save(a.time);
        int seen=0,vis[3]={},all[3]={};
        V lead=O,goal=O;
        for(auto& p:a.placements){
            auto& o=p.obj;
            int m=p.mesh/3;
            if(p.registry>=0||p.flight>=0||m==ARCHER||m==CAIRO||m==MALTA||m==RELIC){
                save(p.registry);save(p.flight);save(m);
                write(o.origin.xyz);write(o.x.xyz);write(o.y.xyz);write(o.z.xyz);
                if(p.registry>=0&&p.registry<Fifth&&in(o.origin.xyz))seen++;
                if(p.registry==Canberra)lead=pos(o.origin.xyz);
                if(p.registry==Day)goal=pos(o.origin.xyz);
                poses++;
            }
        }
        save(-97);
        for(auto& path:a.paths)if(path.active){
            save(path.gun);save(path.mark);save(path.kind);save(path.trace);
            write(path.start);write(path.stop);write(path.head);arcs++;
            if(path.gun>=0&&path.gun<Fifth){
                if(path.trace>0)tagged.insert(path.trace);
                if(path.gun>=0)bores.insert(path.gun);
                if(path.kind>=1&&path.kind<=2){
                    all[path.kind]++;
                    if(in(path.head))vis[path.kind]++;
                }
            }
        }
        save(-98);
        fprintf(log,"%d,%.7f,%.7f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.6f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d\n",f,t,a.time,a.eye.x,a.eye.y,a.eye.z,yaw,elev,roll,a.fov,a.focus,
             lead.x,lead.y,goal.x,goal.y,seen,vis[1],vis[2],all[1],all[2]);
        draws++;
    }
    if(fclose(raw)||fclose(log))return 3;
    printf("%d exposures, %d placements, %d active shot samples. %zu distinct Fifth Fleet traces from %zu ships.\n",draws,poses,arcs,tagged.size(),bores.size());
}

