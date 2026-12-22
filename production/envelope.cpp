// Rasterise the actual rendered triangles at sub-grid spacing.
// Sampling along the short axis separately keeps long struts affordable.
#include "shots.hpp"
void survey(const Mesh& m,const char *name,float pitch,float margin){
    V lo=W*1e6f,hi=W*-1e6f;
    for(auto& x:m.verts){lo=simd::min(lo,x.p);hi=simd::max(hi,x.p);}
    int pad=12+static_cast<int>(margin*1.5f/pitch);
    V corner=floor(lo/pitch)-W*pad;
    V span=ceil(hi/pitch)-corner+W*pad;
    int dims[]={int(span.x),int(span.y),int(span.z)};
    vector<uint8_t> skin(dims[0]*dims[1]*dims[2]);
    auto sample=[&](V a){
        int x=int(a.x+.5f),y=int(a.y+.5f),z=int(a.z+.5f);
        skin[(z*dims[1]+y)*dims[0]+x]=1;
    };
    for(size_t i=0;i<m.verts.size();i+=3){
        auto at=[&](int n){return m.verts[i+n].p/pitch-corner;};
        V a=at(0),b=at(1),c=at(2);
        float ab=length(a-b),bc=length(b-c),ca=length(c-a);
        if(ab<bc&&ab<ca)std::swap(c,a);
        else if(ca<ab&&ca<bc)std::swap(b,a);
        int n=std::max(1,int(ceilf(2.71*std::max(length(a-b),length(c-a)))));
        for(int j=0;j<=n;j++){
            V l=a+(b-a)*(float(j)/n),r=a+(c-a)*(float(j)/n);
            int count=std::max(1,int(ceilf(2.71*length(l-r))));
            for(int k=0;k<=count;k++)sample(l+(r-l)*(float(k)/count));
        }
    }
    vector<float> data={corner.x*pitch,corner.y*pitch,corner.z*pitch,pitch,margin};
    std::ofstream o(string("build/")+name+".vox",std::ios::binary);
    o.write((char*)dims,sizeof(dims));o.write((char*)data.data(),20);
    o.write((char*)skin.data(),skin.size());
    printf("%s %zu triangles -> %dx%dx%d at %g m\n",name,m.verts.size()/3,dims[0],dims[1],dims[2],pitch);
}
int main(int argc,char** argv){
    std::string tag=argc>1?argv[1]:"all";
    if(argc>2||(tag!="all"&&tag!="ket"&&tag!="syfon"&&tag!="seraph")){
        fprintf(stderr,"Expected all, ket, syfon or seraph\n");
        return 2;
    }
    Aux a("Ket"),b("Syfon"),c("Seraph");
    a.ket(); b.syfon(); c.seraph();
    if(tag=="all"||tag=="ket")survey(a,"ket",5.25f,15.5f);
    if(tag=="all"||tag=="syfon")survey(b,"syfon",14.5f,41.4f);
    if(tag=="all"||tag=="seraph")survey(c,"seraph",.123f,.369f);
}

