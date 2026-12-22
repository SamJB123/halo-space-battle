#pragma once
// The visibility plan is built from the actual trajectory, lens and framing.
// It can only increase mesh detail. It has no control over a pose, light,
// damage state, presence in the scene, release time or flight direction.
namespace Visibility {
constexpr int slots=1024;
struct Range {int first,last,quality;};
struct Plan {
    std::array<vector<Range>,slots> spans;
    // Last requested fine/medium mesh within the edge guard, including
    // craft which were entirely outside the previous field of view.
    std::array<std::array<int,2>,slots> recent{};
    Track reference;
    bool empty=true, bypass=false;
    // The two halves of a broken ship inherit its intact resolution. Both
    // unnamed guns and all pieces of the suit should also resolve together.
    static int subject(const Placement& p){
        if(p.registry>=0&&p.registry<Cast::Total)return p.registry;
        int id=p.mesh/3;
        if(id==CAIRO||id==MALTA){
            int code=std::lround(p.obj.state.w);
            return code>=142&&code<=144?code-42:105;
        }
        if((id>=MK_HELM&&id<=MK_BOOT)||id==MK_NECK)return 104;
        if(id==LONGSWORD||id==SERAPH||id==BOARDER||id==PELICAN)
            return p.flight>=0&&p.flight<slots-200?200+p.flight:-1;
        return -1;
    }
    // Generous local extents include the edges of the engine shrouds,
    // aerials and flight surfaces. No occlusion assumption in this test.
    static V halfSize(int m){
        switch(m){
            case SYFON:return v(2772,704,1362);
            case KET:return v(956,314,474);
            case MARATHON:return v(618,209,179);
            case STALWART:return v(254,88,96);
            case LONGSWORD:return v(41,13,42);
            case PELICAN:return v(23,9,15);
            case SERAPH:return v(21,9,14);
            case BOARDER:return v(36,18,19);
            case CAIRO:case MALTA:return v(767,813,767);
            default:return W*.87f;
        }
    }
    void see(const Stage& scene,int frame){
        V forward=norm3(scene.aim-scene.eye);
        V right=axis(forward,scene.roll)*norm3(cross(forward,scene.top));
        V up=cross(right,forward);
        float lens=tanf(rad(scene.fov*.5f));
        float wide=1.083f*lens,high=.472f*lens;
        for(auto& p:scene.placements){
            int id=subject(p);
            if(id<0)continue;
            auto& track=spans[id];
            int initial=p.mesh%3;
            for(int n=initial;n<2;n++)recent[id][n]=frame+8;
            if(!track.empty()&&frame<=track.back().last)
                track.back().quality=std::min(track.back().quality,initial);
            const auto& o=p.obj;
            V d=o.origin.xyz-scene.eye;
            V box=halfSize(p.mesh/3);
            auto outside=[&](V plane){
                V local=v(dot(plane,o.x.xyz),dot(plane,o.y.xyz),dot(plane,o.z.xyz));
                return dot(d,plane)<-dot(simd_abs(local),box);
            };
            if(outside(forward)||outside(forward*wide+right)||outside(forward*wide-right)
              ||outside(forward*high+up)||outside(forward*high-up))continue;
            float fraction=std::max({box.x,box.y,box.z})*length(o.x.xyz)/(lens*std::max(.001f,dot(d,forward)));
            int desired=std::min(p.mesh%3,fraction>.125f?0:fraction>.044f?1:2);
            for(int n=1;n>=0;n--)if(recent[id][n]>frame)desired=std::min(n,desired);
            // Seven exposures of headroom for shutter, shake, fast pans
            // and a brief disappearance behind a foreground object.
            if(track.empty()||frame>track.back().last+7)track.push_back({frame-7,frame+7,desired});
            else{
                auto &run=track.back();
                run.last=frame+7;
                run.quality=std::min(run.quality,desired);
            }
        }
    }
    template<class E> void preflight(const E& edit,float t){
        if(!empty&&reference==edit.track&&bypass==edit.bypass)return;
        // Film output and QA always run the entire native clock, even for
        // a single requested frame. A resumed chunk gets the same geometry.
        int lo=0,hi=exposures;
#ifdef VIEWFINDER
        // During an interactive drag, rebuild only the current shot.
        if(!empty&&bypass==edit.bypass){
            int s=cutIndex(t);
            int left=firstExposure(s),right=firstExposure(s+1);
            if(std::equal(reference.begin(),reference.lower_bound(left),edit.track.begin(),edit.track.lower_bound(left))
               &&std::equal(reference.lower_bound(right),reference.end(),edit.track.lower_bound(right),edit.track.end())){
                lo=left;hi=right;
            }
        }
#endif
        reference=edit.track;bypass=edit.bypass;empty=false;recent={};
        if(lo==0&&hi==exposures)for(auto& v:spans)v.clear();
        else for(auto& v:spans){
            vector<Range> old;
            for(auto r:v){
                if(r.first<lo)old.push_back({r.first,std::min(r.last,lo-1),r.quality});
                if(r.last>=hi)old.push_back({std::max(r.first,hi),r.last,r.quality});
            }
            v.swap(old);
        }
        if(lo==0&&hi==exposures){
            for(int i=0;i<hi;i++)if(adjustable(shotOf(i)))see(edit.layout(frameTime(i)),i);
        }else{
            Plan local;
            for(int i=std::max(0,lo-7);i<std::min(exposures,hi+7);i++)if(adjustable(shotOf(i)))local.see(edit.layout(frameTime(i)),i);
            for(int i=0;i<slots;i++)for(auto r:local.spans[i])spans[i].push_back({std::max(r.first,lo),std::min(r.last,hi-1),r.quality});
        }
    }
    void apply(Stage& a,float t)const{
        int frame=int(double(t)*cadence);
        for(size_t i=0;i<a.placements.size();i++){
            auto& p=a.placements[i];
            int slot=subject(p);if(slot<0)continue;
            int id=p.mesh/3,lod=p.mesh%3;
            for(auto& r:spans[slot])if(frame>=r.first&&frame<=r.last)lod=std::min(lod,r.quality);
            p.mesh=3*id+lod;
            if(id==MARATHON&&i&&a.placements[i-1].mesh/3==OUTFIT)
                a.placements[i-1].mesh=OUTFIT*3+lod;
            if(i+1<a.placements.size()){
                auto& next=a.placements[i+1];
                int frameMesh=next.mesh/3;
                if((id==KET&&frameMesh==KET_FRAME)||(id==STALWART&&frameMesh==FRIGATE_FRAME)
                  ||(id==MARATHON&&frameMesh==CRUISER_FRAME)||(id==SYFON&&frameMesh==SYFON_FRAME))
                    next.mesh=3*frameMesh+std::min(next.mesh%3,lod);
            }
        }
    }
};
}

