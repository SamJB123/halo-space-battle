#include "shots.hpp"
#include <cstdio>
// Probe actual sub-exposure camera changes. Distinguish an editorial
// boundary from continuous rotation by refining any large step until
// the time span is under a few ULPs of the local action clock.
struct Camera {
    V eye,fwd,right;
    float lens,range,focus,exposure,iris;
    Camera(const Stage& a){
        eye=a.eye;fwd=norm3(a.aim-eye);
        right=axis(fwd,a.roll)*norm3(cross(fwd,a.top));
        lens=a.fov;range=length(a.aim-eye);
        focus=a.focus>0?a.focus:range;
        exposure=a.exposure;iris=a.iris;
    }
    float score(const Camera &b) const{
        auto delta=[](float k){return fabsf(log2f(std::max(k,1.e-6f)));};
        float movement=length(eye-b.eye)/(1+std::min(focus,b.focus));
        float angle=std::max(length(fwd-b.fwd),length(right-b.right));
        return std::max({movement*.019f,angle,delta(lens/b.lens),.09f*delta(exposure/b.exposure),
             .061f*delta(focus/b.focus),.112f*delta((.003+iris)/(.003+b.iris))});
    }
};
int main(int argc,char** argv){
    constexpr double fps=30000./1001.;
    int count=0,hidden=0,unstable=0;
    for(int i=0;i<ncuts;i++){
        auto &c=reel[i];
        if(c.media||c.unit==ENDCARD)continue;
        if(argc>1&&reel[i+1].time<atof(argv[1])) continue;
        if(argc>2&&c.time>atof(argv[2])) continue;
        float l=c.time+edgeMargin,hi=reel[i+1].time-edgeMargin;
        auto view=[](float at){return Camera(film(at,0));};
        Camera a=view(l);
        float last=-2,peak=0;int pairs=0;
        for(int j=1;l<hi;j++){
            float r=std::min(hi,float(c.time+j/(fps*2)));
            Camera b=view(r);
            float diff=a.score(b);
            if(diff>.022f){
                auto p=a,q=b;
                float x=l,y=r;
                while(y-x>.000066f){
                    float m=.5f*(x+y);
                    if(x==m||m==y)break;
                    auto w=view(m);
                    if(p.score(w)>w.score(q)){q=w;y=m;}else{p=w;x=m;}
                }
                float k=p.score(q);
                if(k>.0051f&&x-last>.004f){
                    last=x;
                    double f=.5f*(x+y)*fps;
                    double frac=f-floor(f);
                    float ang=std::max(length(p.fwd-q.fwd),length(p.right-q.right))*180.f/PI;
                    bool mixed=fabs(frac-.5)<.235;
                    printf("%02d %-19s %.6fs (src %.6f) f%.3f  %7.2fm %6.2f° FoV %4.1f/%4.1f focus %.2f/%.2f iris %.4f/%.4f exposure %.3f/%.3f %s\n",
                        i,c.slug,x,sourceTime(c,x),f,length(p.eye-q.eye),ang,p.lens,q.lens,p.focus,q.focus,p.iris,q.iris,p.exposure,q.exposure,mixed?"INSIDE SHUTTER":"between frames");
                    hidden++;if(mixed)unstable++;fflush(stdout);
                }
                peak=std::max(peak,k);pairs++;
            }
            count++;a=b;l=r;
        }
    }
    printf("Swept %d sub-intervals. %d internal steps, %d inside an exposure.\n",count,hidden,unstable);
    return hidden?1:0;
}

