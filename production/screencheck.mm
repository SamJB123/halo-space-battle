#define VIEWFINDER
#include "render.mm"
#include <set>
static V get(Q a){return {a.x,a.y,a.z};}
static bool intersects(V from,V d,const Vertex *tri){
    V a=tri->p;
    V e1=tri[1].p-a,e2=tri[2].p-a,h=cross(d,e2);
    float det=dot(e1,h);
    if(fabsf(det)<1e-6f)return false;
    V s=from-a;
    float u=dot(s,h)/det;if(u<0||u>1)return false;
    V q=cross(s,e1);
    float v=dot(d,q)/det;if(v<0||u+v>1)return false;
    float t=dot(e2,q)/det;
    return t>0&&t<1;
}
static int checkGuns(Renderer& renderer){
    // Compare each tracer with the station's actual triangles, and measure
    // the bottom of the moving parts above the mount, including full recoil.
    int errors=0;
    auto& station=renderer.geo[MALTA*3];
    auto tri=(Vertex*)station.buffer.contents;
    for(int i=0;i<3;i++){
        float minClear=999,block=999;
        auto base=pointDefence(i);
        for(int j=0;j<36+(i==2?secondaryShots:0);j++){
            auto shot=j<36?intercept(i,j):covering(j-36);
            V s=malta.b.inv(shot.source-malta.p),d=malta.b.inv(shot.target-shot.source);
            for(int k=0;k<station.count;k+=3)if(intersects(s,d,tri+k)){
                if(errors<10)printf("Foul shot gun %d round %d triangle %d\n",i,j,k/3);
                errors++;break;
            }
        }
        for(int sample=0;sample<=(i==2?1452:596);sample++){
            float t=134.42f+sample*.01f;
            Train h=follow(t,i);
            if(i==2&&dot(h.mount.b.x,X)<.6){if(!errors)printf("Gun crossed stop at %.3f\n",t);errors++;}
            for(int side:{-1,0,1}){
                auto& mesh=renderer.geo[(side?BARREL:CRADLE)*3];
                auto p=(Vertex*)mesh.buffer.contents;
                V pos=h.mount.p+(side?h.mount.b*v(-recoil(i,side,t),0,4*side):O);
                V local=h.mount.b.inv(base.b.y);
                float height=dot(pos-base.p,base.b.y)-2.43f;
                for(int k=0;k<mesh.count;k++) {
                    auto& z=side?minClear:block;
                    z=std::min(z,height+dot(local,p[k].p));
                }
            }
        }
        printf("Mount %d clearance above turntable seat, barrel %.2f m, cradle %.2f m\n",i,minClear,block);
        if(minClear<0||block<0)errors++;
    }
    return errors;
}
struct Viewer {
    int w=800,h=336;
    Renderer gpu{w,h,256};
    Pipeline tags=gpu.raster(@"geometry",@"visibleID");
    Buffer ids=[gpu.device newBufferWithLength:w*h*8 options:MTLResourceStorageModeShared];
    std::ofstream file{"build/visibility.csv"};
    std::set<string> errors;
    Viewer(){file<<"time,shot,left,right,boarding_craft,tube,scar,charge,spindle,anchor_x,anchor_y,Malta,Athens,Cairo,battery1,battery2,gun1_x,gun1_y,gun2_x,gun2_y,Tick1,Tick7,Tick13,Tick16,slug,target\n";}
    void verify(float time){
        auto a=edit.scene(time);
        auto &shot=reel[cutIndex(time)];
        float t=a.time;
        bool defiance=shot.unit==THE_GUN&&t<110.48f;
        bool gun=shot.unit==ASSAULT_WAVE&&t<140.24f,contact=shot.unit==ASSAULT_WAVE&&!gun;
        bool pulling=shot.unit==RETREAT,bomb=shot.unit==BOMB_BAY;
        Pose pod=pulling?releasePose(0,t):tick(t,0);
        Train tur=follow(t,2);
        V wall=Grapple::wall(0);
        V anchor=contact?Grapple::tool(0,pod,t-capture(0),-2.f).p:wall;
        if(gun)anchor=tur.muzzle(1);
        if(bomb)anchor=v(.967,.872,0);
        V tubes[2]={};int battery=0;
        int survivors=0;
        V greek[4]={};
        if(defiance){
            int k=0;
            for(int j=1;j<nTicks;j+=3)if(survived(j))greek[k++]=rollDeck*(releasePose(j,t).p-cairo.p);
            assert(k==4);
        }
        for(auto& p:a.placements){
            auto id=p.mesh/3;
            V point=get(p.obj.origin);
            int tag=0;
            if(id==BARREL&&length(point-tur.mount.p)<8)tag=dot(point-tur.mount.p,tur.mount.b.z)>0?1:2;
            if(id==BOARDER&&length(point-pod.p)<.1)tag=3;
            if(id==COLLAR&&length(point-pod.p)<42)tag=4;
            if(id==SCAR)tag=5;
            if(id==BOMB)tag=6;
            if(id==SPINDLE)tag=7;
            if(defiance){
                tag=0;
                if(id==BOARDER){
                    survivors++;
                    for(int j=0;j<4;j++)if(length(point-greek[j])<.14)tag=13+j;
                }
                if(id==CAIRO&&p.obj.state.w==142)tag=10;
                if(id==ROUND)tag=17;
                if(p.registry==K(0))tag=18;
                if(id==MALTA||(id>=WRECK&&p.obj.state.w==143))tag=8;
                if((id==CAIRO||id>=WRECK)&&p.obj.state.w==144)tag=9;
                if(id==CAIRO&&p.obj.state.w<0){
                    assert(battery<2);
                    int j=1-battery++;
                    tag=11+j;
                    tubes[j]=point+get(p.obj.y)*722.f;
                }
            }
            p.obj.y.w=float(tag);
        }
        auto g=a.globals(w,h,0,0,{},0);
        if(defiance){
            assert(battery==2);
            anchor=t<85.68?rollDeck*(malta.p-cairo.p):t<88.43?rollDeck*(athens.p-cairo.p):
                t<92.69?O:t<96.52?a.aim:t<muzzle?bore:t<penetration?penetrator(t):strike;
        }
        V d=anchor-a.eye;
        float depth=dot(d,get(g.forward));
        float x=.5+.5*(dot(d,get(g.right))/(depth*g.eye.w)+g.right.w);
        float y=.5-.5*g.aspect*(dot(d,get(g.up))/(depth*g.eye.w)+g.up.w);
        Cmd cmd=[gpu.queue commandBuffer];
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        auto c=pass.colorAttachments[0];c.texture=gpu.frame;c.loadAction=MTLLoadActionClear;c.storeAction=MTLStoreActionStore;
        auto z=pass.depthAttachment;z.texture=gpu.z;z.loadAction=MTLLoadActionClear;z.storeAction=MTLStoreActionDontCare;z.clearDepth=0;
        auto e=[cmd renderCommandEncoderWithDescriptor:pass];
        [e setDepthStencilState:gpu.writeZ];[e setRenderPipelineState:tags];
        [e setVertexBytes:&g length:sizeof(g) atIndex:1];
        for(auto& p:a.placements){
            auto m=gpu.geo[p.mesh];
            if(!m.count||p.mesh/3==SHIELD||p.mesh/3==PORT_GLASS||p.mesh/3==STARBOARD_GLASS)continue;
            [e setVertexBuffer:m.buffer offset:0 atIndex:0];
            [e setVertexBytes:&p.obj length:sizeof(Object) atIndex:2];
            [e setFragmentBytes:&p.obj length:sizeof(Object) atIndex:2];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:m.count];
        }
        [e endEncoding];auto blit=[cmd blitCommandEncoder];
        [blit copyFromTexture:gpu.frame sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:ids destinationOffset:0 destinationBytesPerRow:w*8 destinationBytesPerImage:w*h*8];
        [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];
        if(cmd.status==MTLCommandBufferStatusError)abort();
        int pixels[19]={};
        auto p=(const __fp16*)ids.contents;
        for(int k=0;k<w*h;k++){int id=p[4*k];if(id>=0&&id<19)pixels[id]++;}
        file<<std::fixed<<std::setprecision(5)<<time<<","<<shot.slug;
        for(int j=1;j<8;j++)file<<","<<pixels[j];
        file<<","<<x<<","<<y;
        for(int j=8;j<13;j++)file<<","<<pixels[j];
        float xx[2]={},yy[2]={};
        for(int j:{0,1}){
            V off=tubes[j]-a.eye;
            float range=dot(off,get(g.forward));
            if(fabsf(range)>.01){
                xx[j]=.5+.5*(dot(off,get(g.right))/(range*g.eye.w)+g.right.w);
                yy[j]=.5-.5*g.aspect*(dot(off,get(g.up))/(range*g.eye.w)+g.up.w);
            }
            file<<","<<xx[j]<<","<<yy[j];
        }
        for(int j=13;j<19;j++)file<<","<<pixels[j];
        file<<"\n";
        auto require=[&](bool good,string message){
            if(!good&&errors.insert(message).second)printf("At %.4f  %s\n",time,message.c_str());
        };
        if(gun)require(pixels[1]>700&&pixels[2]>700,"One or both recoil tubes are hidden");
        if(contact)require(pixels[3]>12000,"Landing craft too small or unframed");
        if(contact&&t>=capture(0)-.235f)require(pixels[4]>500,"Boarding collar obscured during contact");
        if(pulling&&t<77.4)require(pixels[3]>8200,"Lander out of view before separation");
        if(pulling&&t>76.04)require(pixels[5]>440,"Scars not revealed");
        if(bomb)require(pixels[6]>10500&&pixels[7]>140,"Firing switch not legible");
        if(defiance){
            if(t<100.97f)require(survivors==14,"A boarding craft was lost in the change to debris geometry");
            if(t>85.79&&t<87.79)for(int j=13;j<17;j++)require(pixels[j]>1,"An escaping Athens craft is out of view");
            if(t>muzzle+.112f&&t<106.34f)require(pixels[17]>1,"Round hidden during tracking");
            if(t>106.286&&t<108.36)require(pixels[18]>87,"Cruiser obscured before impact");
            if(std::abs(t-107.04f)<.041f){
                require(x>.226f&&x<.29f&&y>.618f&&y<.71f,"Round missed the visual match at the cut");
                if(t>=107.04f)require(acosf(dot(a.earth,norm3(d)))>a.radius+.032f,"Round lost on the sunlit limb");
            }
            if(t<84)require(pixels[8]>5100,"Malta too small during loss");
            if(t>86.38&&t<87.97)require(pixels[9]>550,"Athens obscured during loss");
            if(t>=88.93&&t<muzzle+.043f)require(pixels[10]>8800,"Cairo out of frame");
            if(t>87.61&&t<muzzle){
                require(pixels[8]>80,"Malta debris out of view before firing");
                require(pixels[9]>80,"Athens debris out of view before firing");
            }
            for(int j:{0,1}){
                float dt=t-supportAt[j];
                if(dt>-.61&&dt<.114){
                    require(pixels[11+j]>69,"Supporting battery obscured at firing");
                    require(xx[j]>.041&&xx[j]<.966&&yy[j]>.061&&yy[j]<.92,"Supporting muzzle out of bounds");
                }
            }
        }
        require(x>.06&&x<.94&&y>.07&&y<.93&&depth>.24,"Action outside safe area");
    }
};
int main(int argc,char**argv){@autoreleasepool{
    if(argc>1&&string(argv[1])=="--edit")edit.load();
    Viewer check;
    int issues=checkGuns(check.gpu);
    int count=0;
    for(float rate:{25.f,30000.f/1001.f})for(int i=int(75.68*rate)-1;i<ceil(118.88*rate);i++)@autoreleasepool{
        float t=(i+.5f)/rate;
        if(t<75.68||t>=118.88)continue;
        check.verify(t);count++;
    }
    issues+=check.errors.size();
    printf("%d frames at the editing and release cadences. 156 tracers. %d issue(s).\n",count,issues);
    return issues>0;
}}


