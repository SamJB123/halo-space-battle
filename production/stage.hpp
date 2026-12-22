#pragma once
#include "moncton.hpp"
#include "envelope.hpp"
enum Model {CAIRO, KET, SYFON, STALWART, MARATHON, LONGSWORD, BOARDER, DEBRIS, SHIELD, BOMB, CITYSCAPE, PELICAN, MONITOR, SERAPH, ROUND, KET_FRAME, FRIGATE_FRAME, CRUISER_FRAME, GOALKEEPER, MALTA, SALLY, COLLAR, SPINDLE, LOCKER, OUTFIT, ARCHER, CLASP, CRADLE, BARREL, SCAR, WRECK, SYFON_FRAME=WRECK+9, NAMEPLATE, AIRLOCK, LDOOR, RDOOR, MK_HELM, MK_BODY, MK_HIP, MK_BICEPS, MK_ELBOW, MK_HAND, MK_OPEN, MK_THIGH, MK_SHIN, MK_BOOT, GALLERY, POWER_HALL, PINCH, MK_NECK, RELIC, TIDAL=RELIC+10, ISLAND, GANTRY, HARBOUR, DISTRICT, CORNICHE, CAUSEWAY, ACACIA, PALMTREE, ELAND, RUNNER, LORRY, LORRY_BODY, BEETLE, LEG, FOOT, TURRET, MANDIBLE, D77_PORT, D77_STAR, D77_AFT, D77_AFT_R, MASONRY, D77_STERN, D77_CENTRE, D77_BOW, QUAY_STORE, RETAINING, STING, BELLOWS, BELLOWS_FLAT, BELLOWS_PORT, PORT_GLASS, STARBOARD_GLASS, TRANSFER_WELL, COUNT};
struct Placement {int mesh;Object obj;bool shadow;int registry=-1,flight=-1;};
struct FlightLine {V start,stop,head; int kind; bool active; int gun=-1,mark=-1,trace=0;};
struct Stage {
    float time;
    float cameraTime=-1;
    int plate=-1,sourceReel=0;
    V eye={1800,450,1280},aim=O,top=Y;
    float roll=-.18f,fov=51,focus=0,iris=0,weave=0,shake=0;
    UV off={0,0};
    Q wakeVolume={},furnace={},cargo={},orbitSun={},gate={};
    V sun=norm3(V{.28,.61,-.76});
    float power=4.2,exposure=1,bloom=1,blue=1,black=0,flash=0,haze=1,stars=.43;
    V earth=O,north=Y;float radius=.15f,longitude=.6,latitude=0;
    float atm=0,horizon=0,skyLight=1,fade=1;
    V sc=O;float span=1150;
    vector<FlightLine> paths;
    struct Port {V vessel,local;float aperture;};
    vector<Port> windows;
    // Every order drives only the lid which belongs to that round.
    // Apply after the cast is populated, including background activity.
    struct Hatch {int ship,slot;float age;};
    vector<Hatch> launches;
    void cell(int ship,int slot,float age){
        if(age<-.389f||age>.74f)return;
        assert(slot>=0&&slot<32);
        launches.push_back({ship,slot,age});
    }
    void port(Pose vessel,V local,float radius){
        if(radius>.001f)windows.push_back({vessel.p,local,radius});
    }
    void fields(){
        for(const auto& h:launches)for(auto& p:placements){
            if(p.registry!=h.ship)continue;
            if(p.mesh/3!=MARATHON&&p.mesh/3!=STALWART)continue;
            float open=s(h.age,-.389f,-.162f)*s(h.age,.74f,.21f);
            auto& o=p.obj;
            o.lids[h.slot]=std::max(o.lids[h.slot],(unsigned short)std::lround(65535.f*open));
            if(o.lids[h.slot])o.z.w=1;
        }
        if(windows.empty())return;
        for(auto& p:placements)if(p.mesh/3==SHIELD){
            auto& o=p.obj;
            int n=0;
            for(auto& w:windows){
                if(length_squared(w.vessel-o.origin.xyz)>1.f)continue;
                int i=0;
                for(;i<n;i++)if(length_squared(w.local-o.seams[i].xyz)<1.f)break;
                if(i>=3)continue;
                if(i==n||w.aperture>o.seams[i].w)o.seams[i]=q(w.local,w.aperture);
                if(i==n)n++;
            }
        }
    }
    void trajectory(V src,V dst,V shot,int kind,bool active=true,int gun=-1,int mark=-1,int trace=0){paths.push_back({src,dst,shot,kind,active,gun,mark,trace});}
    // Change the survey origin and axes together, including world-space
    // particles and the point at which a shield is struck. Mesh-local
    // fracture and charge data stay attached to their original parts.
    void rebase(Pose p){
        eye=p*eye;aim=p*aim;sc=p*sc;top=p.b*top;
        sun=p.b*sun;earth=p.b*earth;north=p.b*north;
        auto point=[&](Q t){return q(p*t.xyz,t.w);};
        auto axis=[&](Q t){return q(p.b*t.xyz,t.w);};
        if(orbitSun.w>0)orbitSun=axis(orbitSun);
        for(auto &h:placements){
            auto &o=h.obj;
            o.origin=point(o.origin);o.x=axis(o.x);o.y=axis(o.y);o.z=axis(o.z);

        }
        for(auto &w:windows)w.vessel=p*w.vessel;
        for(auto &l:lights)l.pos=point(l.pos);
        for(auto &e:effects){e.a=point(e.a);e.b=point(e.b);}
        for(auto &h:paths){h.start=p*h.start;h.stop=p*h.stop;h.head=p*h.head;}
    }
    // Translate a local shot back into the common tactical coordinate frame.
    void translate(V offset){
        eye+=offset;aim+=offset;sc+=offset;
        for(auto &item:placements){
            auto &o=item.obj;
            o.origin+=q(offset);

        }
        for(auto &w:windows)w.vessel+=offset;
        for(auto &light:lights)light.pos+=q(offset);
        for(auto &e:effects){e.a+=q(offset);e.b+=q(offset);}
        for(auto &p:paths){p.start+=offset;p.stop+=offset;p.head+=offset;}
    }
    vector<Placement> placements;
    vector<Fx> effects;
    vector<Light> lights;
    Stage(float t):time(t){}
    // Called after both scenes share a local frame. The foreground
    // retains the camera, the exposure and first choice of local lights.
    void background(const Stage& b){
        placements.insert(placements.end(),b.placements.begin(),b.placements.end());
        windows.insert(windows.end(),b.windows.begin(),b.windows.end());
        launches.insert(launches.end(),b.launches.begin(),b.launches.end());
        paths.insert(paths.end(),b.paths.begin(),b.paths.end());
        effects.insert(effects.end(),b.effects.begin(),b.effects.end());
        lights.insert(lights.end(),b.lights.begin(),b.lights.end());
    }
    void light(V p,V color,float reach,float physical=1){
        if(length(color)>.0001f)lights.push_back({q(p,reach),q(color,physical)});
    }
    void sortie(int key){placements.back().flight=key;}
    void obj(int id,Pose p=Pose{},Q st={0,1,0,0},Q hit={},Q path={},bool shadow=true,int lod=0){
        placements.push_back({id*3+lod,{q(p.b.x,id),q(p.b.y),q(p.b.z),q(p.p),st,hit,path},shadow});
    }
    void fx(int type,V a,V b,float w,V c,float age=0,float seed=0,float aux=0,float other=0){
        if(w>0&&length_squared(c)>1e-9f)effects.push_back({q(a,w),q(b,age),q(c,aux),{float(type),seed,other,0}});
    }
    void glow(V a,float r,V c,float shape=0){fx(0,a,a,r,c,0,0,shape);}
    void line(V a,V b,float w,V c,float tail=0){fx(1,a,b,w,c,0,0,tail);}
    void frame(V e,V a,float degrees,float bank=0,V up=Y){eye=e;aim=a;fov=degrees;roll=bank;top=up;}
    // Pin the limb in normalized screen coordinates on the reference frame for a shot.
    V dir(float u,float v)const{
        V f=norm3(aim-eye),r=axis(f,roll)*norm3(cross(f,top));
        return norm3(f+(r*u+cross(r,f)*v)*tanf(rad(fov*.5f)));
    }
    void world(float u,float v,float apparent,float lon=.6f,float tilt=0){
        earth=dir(u,v);radius=apparent;longitude=lon;north=axis(earth,tilt)*top;
    }
    Globals globals(int w,int h,float dx,float dy,UV aperture,int index) const {
        Globals g={};
        float t=time;
        // Operate on the film clock. Local simulation clocks may be
        // retimed or reset while following the very same camera.
        float c=cameraTime<0?t:cameraTime;
        // Short lens travel and a sprung return. These harmonics are
        // below the sampling limit at both proxy and delivery cadences.
        // The envelope comes from the authored impact, not from a cut.
        float kick=shake/(1.f+8.f*shake);
        float phase=14.764f*c+.61f*sinf(c*2.17f)+.309f*cosf(c*3.89f);
        float bank=kick*(.108f*sinf(phase+.27f)+.033f*cosf(c*25.71f));
        V f=norm3(aim-eye);V r=axis(f,roll+bank)*norm3(cross(f,top)),u=cross(r,f);
        float k=tanf(rad(fov*.5));
        float offsetX=weave*(sinf(c*2)+sinf(5.2*c)*.33f+sinf(11.7*c)*.12f)
                       +kick*(.558f*sinf(phase)+.143f*sinf(c*23.47f)+.043f*sinf(c*33.37f));
        float offsetY=weave*(sinf(c*3.16)+sinf(6.8*c)*.25f+sinf(14.3*c)*.09f)
                       +kick*(.681f*cosf(phase+.149f)+.145f*sinf(c*26.81f)+.047f*sinf(c*39.9f));
        V o=eye+(r*aperture.x+u*aperture.y)*iris;
        float dist=focus>0?focus:length(eye-aim);
        g.eye=q(o,k);g.right=q(r,off.x+2*dx/w+offsetX+iris*aperture.x/(dist*k));g.up=q(u,off.y+2*dy/w+offsetY+iris*aperture.y/(dist*k));g.forward=q(f,t);
        g.sun=q(norm3(sun),power);g.planet=q(earth,radius);
        V e=norm3(cross(north,earth));g.pole=q(norm3(cross(earth,e)),longitude);g.east=q(-e,latitude);
        g.env={haze,stars,exposure,float(index%1000)};g.grade={bloom,blue,black,flash};
        g.furnace=furnace;g.wakeVolume=wakeVolume;g.charge=cargo;
        g.sky={atm,horizon,skyLight,fade};
        g.orbitSun=orbitSun;g.gate=gate;
        V a=tangent(norm3(sun));g.sr=q(a/span,span);g.su=q(cross(a,norm3(sun))/span);g.so=q(sc,1/(span*6));
        g.nlights=int(lights.size());
        g.aspect=float(w)/h;g.iw=1.f/w;g.ih=1.f/h;
        return g;
    }
};
