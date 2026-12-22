#include "survey.hpp"
#include "sightlines.hpp"
#include <set>
// The outer skin, including all detail variants, has to be clear all
// the way through the casing. Trace the three spans on either side of
// the shoulder and on a dense grid from the centre out to both rows.
int main(int argc,char **argv){
    int paths=0,blocked=0,pairs=0;
    float rate=argc>1?std::atof(argv[1]):120;
    std::set<std::pair<int,int>> contacts;
    for(int detail=0;detail<3;detail++){
        Aux hull("Carrier",detail),casework("Shaft",detail);
        hull.syfon();casework.bay();
        Sight::Query skin(hull),sleeve(casework);
        int before=blocked;
        auto check=[&](const Sight::Query &q,V a,V b,int rack,float rad){
            float end=1;
            if(q.first(a,b-a,end)>=0){
                V p=a+end*(b-a);
                if(blocked-before<4)printf("%s %d at r %.2f [%.3f %.3f %.3f]\n",
                    &q==&skin?"Hull":"Lining",rack,rad,p.x,p.y,p.z);
                ++blocked;
            }
            paths++;
        };
        // Includes the rounded transfer guide inside the bend, the
        // lateral spacing and the bounding surfaces of both crafts.
        float spans[]={-83.f,4.f,204.f,410.7f};
        for(int j=0;j<12;j++)for(int s=0;s<3;s++){
            auto a=TransferBay::tube(j,spans[s]),b=TransferBay::tube(j,spans[s+1]);
            auto c=TransferBay::centre(spans[s],detail==2),d=TransferBay::centre(spans[s+1],detail==2);
            for(int k=0;k<=21;k++)for(int m=0;m<(k?114:1);m++){
                float r=k*3;
                V shift=ry(tau*m/114)*X*r;
                check(skin,a+shift,b+shift,j,r);
                if(!j)check(sleeve,c+shift,d+shift,j,r);
            }
        }
        printf("Detail %d, %d blocked segments.\n",detail,blocked-before);
    }
    // Sample the moving hardware from the same placements as the film.
    // The six shafts share one mechanism. Test all three consecutive
    // cycles on both straight and sloped columns.
    auto pose=[](const Object& o)->Pose{return {o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};};
    Aux arm("Clamp"),nearArm("Release jaw",1);arm.brake();nearArm.brake();Flight base("Collar",2);base.collar();
    for(int detail=0;detail<3;detail++){
        Aux pod("Tick",detail);pod.tick();
        Sight::Query q(pod);
        for(int f=0;f<rate*4.66f;f++){
            float t=124.88f+f/rate;
            Battle a(t);
            ship(a,Cast::Penance,nest(t),0);
            gantries(a,ASSAULT_WAVE,t);
            for(int j:{0,1,6,7,12,13}){
                auto h=tick(t,j);
                for(auto &p:a.placements){
                    auto id=p.mesh/3;
                    if(id!=CLASP&&id!=COLLAR)continue;
                    if(length_squared(h.p-p.obj.origin.xyz)>sq(id==CLASP?64.f:44.f))continue;
                    Pose hand=Ventral::relative(h,pose(p.obj));
                    V hit;
                    pairs++;
                    if(q.contacts(id==CLASP?(Mesh&)(p.mesh%3==1?nearArm:arm):(Mesh&)base,hand,hit)&&contacts.insert({detail,j}).second)
                        printf("Detail %d craft %d hit on %s at %.4f s from release, %.3f %.3f %.3f\n",detail,j,id==CLASP?"jaw":"mount",t-embark(j),hit.x,hit.y,hit.z);
                }
            }
        }
    }
    printf("%d segments, %d obstructions. %d moving hardware tests at %.1f Hz, %zu craft contacts.\n",paths,blocked,pairs,rate,contacts.size());
    return blocked||!contacts.empty();
}
