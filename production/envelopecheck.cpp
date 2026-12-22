#include "shots.hpp"
#include "envelope.hpp"
#include "sightlines.hpp"
// Validate the actual drawing mesh and each available model tier. Using
// a reference cage alone can miss fittings present on individual variants.
int main(){
    int fails=0;
    for(auto k:{Veil::Ket,Veil::Syfon,Veil::Seraph}){
        const auto &s=Veil::field(k);
        Mesh field("field");s.skin(field,2);
        float err=0;
        for(auto &v:field.verts)err=std::max(err,fabsf(s.sample(v.p)));
        Sight::Query q(field);
        for(int level=0;level<3;level++){
            Aux hull(Veil::stem(k),level);
            if(k==Veil::Ket)hull.ket();
            if(k==Veil::Syfon)hull.syfon();
            if(k==Veil::Seraph)hull.seraph();
            float minGap=1e8f;int pts=0;
            V lo=1e8f*W,hi=-lo;
            for(auto &v:hull.verts){
                float d=s.sample(v.p);
                minGap=std::min(minGap,-d);
                if(d>=0||!std::isfinite(d)){pts++;lo=simd::min(lo,v.p);hi=simd::max(hi,v.p);}
            }
            V pos;int cut=q.contacts(hull,{},pos);
            printf("%s L%d, %zu field and %zu hull triangles, clearance %.4f m, vertices outside %d, intersections %d, field deviation %.5f m\n",
                    Veil::stem(k),level,field.verts.size()/3,hull.verts.size()/3,minGap,pts,cut,err);
            if(pts)printf("Bounds %.2f:%.2f, %.2f:%.2f, %.2f:%.2f\n",lo.x,hi.x,lo.y,hi.y,lo.z,hi.z);
            fails+=pts+cut+(field.verts.empty()||hull.verts.empty());
        }
    }
    return int(fails>0);
}
