#include "shots.hpp"
#include <cstdio>
using namespace Cast;
// Dump the production scene at native shutter centres. All axes are
// included so translation, roll, scale and change of origin can be
// distinguished from movement under a changing lens.
int main(int argc,char** argv){
    double fps=argc>1?atof(argv[1]):30000./1001.;
    double lo=argc>2?atof(argv[2]):0.,hi=argc>3?atof(argv[3]):reel[ncuts].time;
    // Measure the union of all detail variants in local space instead
    // of assuming only the centre of a wing, bridge or engine matters.
    std::array<V,COUNT> ext{};
    {
        auto library=geometry();
        for(size_t k=0;k<library.size();k++)for(auto &v:library[k].verts)
            ext[k/3]=simd_max(ext[k/3],simd_abs(v.p));
        ext[MARATHON]=simd_max(ext[MARATHON],ext[OUTFIT]);
        ext[MARATHON].y+=7.f;ext[STALWART].y+=5.f; // travel of a VLS door
    }
    auto file=fopen(argc>4?argv[4]:"build/actors.f32","wb");
    if(!file)return 2;
    auto row=[&](int f,int q,int slot,int model,V p,Basis rot,float sx,float sy,float depth,float radius,float visible,float detail){
        float vals[]={float(f),float((f+.5)/fps),float(q),float(slot),float(model),p.x,p.y,p.z,
         rot.x.x,rot.x.y,rot.x.z,rot.y.x,rot.y.y,rot.y.z,rot.z.x,rot.z.y,rot.z.z,
         sx,sy,depth,radius,visible,detail};
        fwrite(vals,sizeof(float),std::size(vals),file);
    };
    for(int i=int(lo*fps);i<int(hi*fps+.5);i++){
        float t=(i+.5)/fps;
        int q=cutIndex(t);
        auto a=film(t,0);
        if(reel[q].media)continue;
        if(reel[q].unit==ESCAPE&&sourceTime(reel[q],t)>=Recovery::change)a.translate(Theatre::Keyes::rescue(a.time-17.28f).p);
        if(reel[q].unit==THE_GUN)a.rebase(Theatre::gunToOrbit());
        if(reel[q].unit==BREACH||reel[q].unit==CORE)
            a.rebase(Crucible::outer(a.time));
        Globals g=a.globals(3840,1608,0,0,{},i);
        V d=g.forward.xyz,right=g.right.xyz,up=g.up.xyz;
        float lens=g.eye.w;
        row(i,q,-1,-1,a.eye,{right,up,-d},a.fov,a.roll,a.focus,a.iris,a.time,a.shake);
        row(i,q,-2,-2,a.earth,{a.north,O,O},a.longitude,a.latitude,a.radius,0,a.exposure,0);
        for(auto &p:a.placements){
            int id=p.registry,m=p.mesh/3;
            auto &o=p.obj;
            if((m==CAIRO||m==MALTA)&&o.state.w>=142)id=100+(int)o.state.w-142;
            if(m==CAIRO&&o.state.w<0.f)id=length(o.origin.xyz-cairo.p)>16100?105:106;
            if(m>=RELIC&&m<RELIC+10)id=110+m-RELIC;
            if(m==BOMB)id=103;
            if(m==MK_HELM)id=104;
            if(reel[q].unit==COAST&&p.flight>=0)id=1000+p.flight;
            if(id<0&&(m==LONGSWORD||m==BOARDER||m==SERAPH||m==PELICAN))id=p.flight>=0?1000+p.flight:200+m;
            if(id<0)continue;
            if(id<Total&&fabsf(o.path.w)>.5)id+=o.path.w>0?300:400;
            V origin=o.origin.xyz,z=origin-a.eye;
            float depth=dot(z,d),u=dot(z,right),v=dot(z,up);
            V bounds=ext[m];
            if(m==KET||m==SYFON||m==MARATHON||m==STALWART||m==LONGSWORD||m==SERAPH||
              m==BOARDER||m==CAIRO||m==MALTA||m==PELICAN)
                bounds=simd_max(bounds,Visibility::Plan::halfSize(m));
            Basis b={o.x.xyz,o.y.xyz,o.z.xyz};
            auto limit=[&](V n){return dot(simd_abs(b.inv(n)),bounds);};
            bool visible=true;
            // Use the actual rolled, shaken frame. Inflate the visible
            // region by two pixels and the full pupil to cover defocus.
            const float margin=2.f/1920;
            for(auto plane:{d,d*lens*(1+margin+g.right.w)+right,d*lens*(1+margin-g.right.w)-right,
                 d*lens*(1.f/g.aspect+margin+g.up.w)+up,d*lens*(1.f/g.aspect+margin-g.up.w)-up}){
                float focus=a.focus>0?a.focus:length(a.eye-a.aim);
                float aperture=a.iris*(1.f+(fabsf(depth)+limit(d))/std::max(focus,.0001f));
                if(dot(z,plane)<-limit(plane)-length(plane)*aperture)visible=false;
            }
            float semimajor=std::max({bounds.x*length(b.x),bounds.y*length(b.y),bounds.z*length(b.z)});
            row(i,q,id,m,origin,b,u/(depth*lens)+g.right.w,(v/(depth*lens)+g.up.w)*g.aspect,depth,semimajor/(depth*lens),visible,p.mesh%3);
        }
    }
    if(ferror(file)||fclose(file)!=0)return 3;
}


