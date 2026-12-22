#define VIEWFINDER
#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>
#include "render.mm"
#include <memory>
using Pane=NSRect;
using Pt=NSPoint;
using Color=NSColor*;
using Text=NSString*;
static Pane R(double x,double y,double w,double h){return NSMakeRect(x,y,w,h);}
static Pt P(double x,double y){return NSMakePoint(x,y);}
static Color rgb(int v,double alpha=1){return [NSColor colorWithSRGBRed:((v>>16)&255)/255. green:((v>>8)&255)/255. blue:(v&255)/255. alpha:alpha];}
static constexpr int ink=0x0b0e12,panel=0x12161b,rail=0x191e25,rule=0x293039,dim=0x8895a4,base=0xc4ced8,pale=0xf2f5f9,cyan=0x75d9ef,amber=0xf6bb66,mauve=0xca9af8;
static void fill(Pane r,int c,double a=1){[rgb(c,a) setFill];NSRectFillUsingOperation(r,NSCompositingOperationSourceOver);}
static void box(Pane r,int c,double a=1,double rad=5){[rgb(c,a) setFill];[[NSBezierPath bezierPathWithRoundedRect:r xRadius:rad yRadius:rad] fill];}
static void line(double x,double y,double u,double v,int c=rule,double a=1,double w=1){
    auto p=[NSBezierPath bezierPath];[p moveToPoint:P(x,y)];[p lineToPoint:P(u,v)];
    [rgb(c,a) setStroke];p.lineWidth=w;[p stroke];
}
static void circle(Pt p,float r,int c,float a=1,bool solid=true){
    NSBezierPath *q=[NSBezierPath bezierPathWithOvalInRect:R(p.x-r,p.y-r,r*2,r*2)];
    [rgb(c,a) set];if(solid)[q fill];else [q stroke];
}
static void shape(std::initializer_list<Pt> points,int c,float a=1,bool solid=true){
    NSBezierPath *q=[NSBezierPath bezierPath];bool start=true;
    for(Pt p:points){if(start)[q moveToPoint:p];else [q lineToPoint:p];start=false;}
    [q closePath];[rgb(c,a) set];if(solid)[q fill];else [q stroke];
}
static void diamond(double x,double y,float d,int c){shape({P(x,y-d),P(x+d,y),P(x,y+d),P(x-d,y)},c);}
static void saveG(){[NSGraphicsContext saveGraphicsState];}
static void loadG(){[NSGraphicsContext restoreGraphicsState];}
static void crop(Pane r){saveG();[NSBezierPath clipRect:r];}
static void label(Text t, double x,double y,double size,int c=base,bool bold=false,bool mono=false, double tracking=0,int align=0){
    auto weight=bold?NSFontWeightSemibold:NSFontWeightRegular;
    NSFont *font=mono?[NSFont monospacedSystemFontOfSize:size weight:weight]:[NSFont systemFontOfSize:size weight:weight];
    auto attrs=@{NSFontAttributeName:font,NSForegroundColorAttributeName:rgb(c),NSKernAttributeName:@(tracking)};
    NSSize n=[t sizeWithAttributes:attrs];
    [t drawAtPoint:P(round(x-n.width*align*.5),round(y-n.height*.5)) withAttributes:attrs];
}
static void small(Text t,double x,double y,int c=dim){label(t,x,y,10,c,true,false,1.2);}
static Text stamp(int fi){
    // NTSC drop-frame timecode.
    int rem=fi%17982;
    int f=fi+18*(fi/17982)+2*std::max(0,(rem-2)/1798);
    return [NSString stringWithFormat:@"%02d:%02d;%02d",f/1800,(f/30)%60,f%30];
}
static int sceneAtGuide(float cue){return int(std::floor(when(cue)*cadence));}
static Text titleFor(int idx){return [NSString stringWithUTF8String:reel[idx].slug];}
static Text metres(float length){
    if(fabsf(length)>=1000)return [NSString stringWithFormat:@"%.2f km",length*.001];
    if(fabsf(length)<20)return [NSString stringWithFormat:@"%.2f m",length];
    return [NSString stringWithFormat:@"%.0f m",length];
}
static NSImage *pixels(const void* data,int w,int h,int stride){
    if(!data)return nil;
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CFDataRef raw=CFDataCreate(nullptr,(const UInt8*)data,(size_t)stride*h);
    CGDataProviderRef provider=CGDataProviderCreateWithCFData(raw);
    CGImageRef img=CGImageCreate(w,h,8,32,stride,cs,kCGImageAlphaNoneSkipLast,provider,NULL,true,kCGRenderingIntentDefault);
    NSImage *result=[[NSImage alloc] initWithCGImage:img size:NSMakeSize(w,h)];
    CGImageRelease(img);CGColorSpaceRelease(cs);CGDataProviderRelease(provider);CFRelease(raw);
    return result;
}
static void picture(NSImage* image,Pane r){
    [image drawInRect:r fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
}
struct Hit{Pane area;int control;};
struct Mark{Pt point;V place;int hull;};
enum Button{PLAY=1,MUTE,LOOP,PREVIOUS,NEXT,BACK,ADVANCE,PROTECT,SHOW,CLEAN,UNDO,REDO,KEY,REMOVE,PREVKEY,NEXTKEY,RESET,WRITE,OUTPUT,OVERVIEW,SCRUB,SHOTS,TOP,SIDE,FIT,MAP,LENSVIEW,MODE,GUIDES,STILL,INFO,ISOLATE,EDITSHOT=100,FIRST_SLIDER=500};
@interface Viewfinder : NSView <NSWindowDelegate>{
    @public
    std::unique_ptr<Renderer> render;
    AVAudioPlayer *mix;
    bool previewing;
    NSImage *still, *thumb[ncuts];
    float peaks[exposures];
    vector<Hit> hits;
    vector<Mark> marks;
    vector<Track> undo,redo;
    Track saved;
    Adjustment before;
    int fi,shot,dragID,over,lensMode;
    bool isPlaying,isLoop,muted,thirds,solo,side,loaded,dragging,slate,paths,testing;
    double firstTime,firstFrame,lastDraw,flashTime;
    float scrollTop,zoom,prevZoom;
    Pt pan,mouseBase,lastPan;
    Pane railRect,viewer,scope,ribbon,bar,sliderArea;
    Text flash;
    NSTimer *timer;
    NSTask *job;
    NSData *preview;
    uint64_t frames[exposures+1];
}
-(void)setFrameIndex:(int)index;
-(void)prepare:(BOOL)check;
-(void)tick:(NSTimer*)sender;
-(void)dispatch:(int)action;
-(void)handleMenu:(NSMenuItem*)sender;
-(void)change:(Adjustment)value;
-(void)saveWork;
-(void)notify:(Text)message;
-(void)pause;
-(void)visibleShot;
-(void)startExport:(BOOL)all ultra:(BOOL)ultra;
-(void)quality:(int)samples;
-(BOOL)saveBeforeExit;
@end
@implementation Viewfinder
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)event{return YES;}
-(void)prepare:(BOOL)check{
    testing=check;paths=true;zoom=1;isLoop=false;lensMode=0;
    if(std::filesystem::exists(Edit::file())&&!edit.load()){
        [self notify:@"Could not read cameras.tsv. Check the file before saving."];
    }
    saved=edit.track;
    auto wav=[NSURL fileURLWithPath:@"build/mix.wav"];
    mix=[[AVAudioPlayer alloc] initWithContentsOfURL:wav error:nil];[mix prepareToPlay];
    std::ifstream("build/wave.f32",std::ios::binary).read((char*)peaks,sizeof(peaks));
    std::ifstream thumbs("build/shots.rgba",std::ios::binary);
    vector<unsigned char> atlas(256*108*4);
    for(int i=0;i<ncuts;i++)if(thumbs.read((char*)atlas.data(),atlas.size()))thumb[i]=pixels(atlas.data(),256,108,256*4);
    // Native-time JPEGs are used only on shots without active camera keys.
    std::ifstream idx("build/playback.idx",std::ios::binary);
    if(idx.read((char*)frames,sizeof frames)){
        preview=[NSData dataWithContentsOfFile:@"build/playback.mjpg" options:NSDataReadingMappedIfSafe error:nil];
        if(frames[0]||frames[exposures]!=preview.length)preview=nil;
    }
    render=std::make_unique<Renderer>(1280,536,2048);
    fi=sceneAtGuide(105.34f);shot=shotOf(fi);
    loaded=true;[self visibleShot];
    [self quality:8];
    if(!testing){
        timer=[NSTimer timerWithTimeInterval:1./60 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
        [[NSRunLoop currentRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
    }
}
-(void)notify:(Text)message{
    flash=message;flashTime=NSProcessInfo.processInfo.systemUptime+3.4;[self setNeedsDisplay:YES];
}
-(void)quality:(int)n{
    if(!loaded)return;
    previewing=false;
    auto next=edit.track.lower_bound(firstExposure(shot));
    bool live=adjustable(shot)&&!edit.bypass&&next!=edit.track.end()&&next->first<firstExposure(shot+1);
    if(preview&&!live&&frames[fi+1]>frames[fi]&&frames[fi+1]<=preview.length){
        NSData *page=[preview subdataWithRange:NSMakeRange(frames[fi],frames[fi+1]-frames[fi])];
        still=[[NSImage alloc]initWithData:page];
        previewing=(still!=nil);
    }
    if(!previewing){
        render->render(fi,n,0,.47,nullptr,true);
        still=pixels(render->readback.contents,render->w,render->h,render->pitch);
    }
    lastDraw=NSProcessInfo.processInfo.systemUptime;
    [self setNeedsDisplay:YES];
}
-(void)visibleShot{
    double h=self.bounds.size.height-54-140-36;
    float y=shot*61;
    if(y-scrollTop<h*.21||y-scrollTop>h*.79)scrollTop=std::clamp((float)(y-.43*h),0.f,std::max(0.f,float(61*ncuts-h)));
}
-(void)setFrameIndex:(int)index{
    fi=std::clamp(index,0,(exposures-1));
    if(shotOf(fi)!=shot){shot=shotOf(fi);[self visibleShot];zoom=1;pan=NSZeroPoint;}
    [self quality:isPlaying||dragging?2:8];
}
-(void)pause{
    [mix pause];isPlaying=false;
    [self setNeedsDisplay:YES];
}
-(void)play{
    if(fi==(exposures-1)) [self setFrameIndex:isLoop?firstExposure(shot):0];
    firstFrame=fi;firstTime=NSProcessInfo.processInfo.systemUptime;
    mix.currentTime=fi/cadence;mix.volume=muted?0:1;[mix play];isPlaying=true;
}
-(void)tick:(NSTimer*)unused{
    double now=NSProcessInfo.processInfo.systemUptime;
    if(flash&&now>flashTime){flash=nil;[self setNeedsDisplay:YES];}
    if(!isPlaying)return;
    int at=mix.playing?int(mix.currentTime*cadence):int(firstFrame+(now-firstTime)*cadence);
    if(isLoop&&at>=firstExposure(shot+1)){
        int begin=firstExposure(shot);
        [self setFrameIndex:begin];[self play];return;
    }
    if(at>=exposures){[self pause];[self setFrameIndex:(exposures-1)];return;}
    if(at!=fi)[self setFrameIndex:at];
}
-(void)add:(int)control rect:(Pane)rect{hits.push_back({rect,control});}
-(int)hitAt:(Pt)p{
    for(auto it=hits.rbegin();it!=hits.rend();it++)if(NSPointInRect(p,it->area))return it->control;
    return 0;
}
-(void)button:(int)c rect:(Pane)r text:(Text)t active:(BOOL)enabled{
    [self add:c rect:r];
    int bg=enabled?0x253844:over==c?0x2d3742:rail;
    int fg=enabled?cyan:over==c?pale:base;
    if(c==OUTPUT){bg=over==c?0xbbeef7:cyan;fg=0x0e232c;}
    if(c==KEY&&edit.track.count(fi)){bg=0x382d20;fg=amber;}
    box(r,bg);label(t,NSMidX(r),NSMidY(r),11.5,fg,true,false,0,1);
}
-(void)rail:(Pane)r{
    fill(r,panel);railRect=R(r.origin.x,r.origin.y+36,r.size.width,r.size.height-36);
    small(@"SHOT LIST",16,r.origin.y+18);
    label([NSString stringWithFormat:@"%02d",ncuts],NSMaxX(r)-15,r.origin.y+18,11,dim,false,true,0,2);
    crop(railRect);
    [self add:SHOTS rect:railRect];
    for(int i=0;i<ncuts;i++){
        double y=railRect.origin.y+61*i-scrollTop;
        if(y<railRect.origin.y-61||y>NSMaxY(railRect))continue;
        Pane row=R(0,y,r.size.width,61);
        [self add:EDITSHOT+i rect:NSIntersectionRect(row,railRect)];
        if(i==shot){fill(row,0x1e2d37);fill(R(0,y,3,61),cyan);}
        else if(over==EDITSHOT+i)fill(row,0x1b222a);
        Pane item=R(13,y+13,86,36);fill(item,ink);
        if(thumb[i])picture(thumb[i],item);
        crop(R(109,y,NSMaxX(r)-115,61));
        label(titleFor(i),109,y+22,11.5,i==shot?pale:base,true);
        label(stamp(firstExposure(i)),109,y+40,10,i==shot?cyan:dim,false,true);
        loadG();
        auto k=edit.track.lower_bound(firstExposure(i));
        if(k!=edit.track.end()&&k->first<firstExposure(i+1))diamond(194,y+40,4,amber);
        line(13,y+60.5,NSMaxX(r)-12,y+60.5,rule,.65);
    }
    float h=railRect.size.height;
    box(R(NSMaxX(r)-3,railRect.origin.y+scrollTop*h/(ncuts*61),2,h*h/(ncuts*61)),dim,.48,1);
    loadG();
}
-(void)drawPlan:(Pane)r scene:(const Stage&)a{
    fill(r,panel);
    double x=r.origin.x,y=r.origin.y,w=r.size.width;
    small(@"BATTLE PLAN",x+15,y+19);
    circle(P(x+135,y+18),3,cyan);label(@"UNSC",x+143,y+19,10,base);
    circle(P(x+192,y+18),3,mauve);label(@"Covenant",x+200,y+19,10,base);
    if(w>575){line(x+271,y+18,x+286,y+18,amber,1,1.8);label(@"Super MAC",x+292,y+19,10,base);}
    double z=NSMaxX(r);
    [self button:TOP rect:R(z-221,y+7,44,23) text:@"Top" active:!side];
    [self button:SIDE rect:R(z-174,y+7,44,23) text:@"Side" active:side];
    [self button:MODE rect:R(z-122,y+7,57,23) text:@"Paths" active:paths];
    [self button:FIT rect:R(z-58,y+7,45,23) text:@"Fit" active:NO];
    scope=R(x,y+37,w,r.size.height-37);
    [self add:MAP rect:scope];
    fill(scope,ink);crop(scope);
    if(!adjustable(shot)){
        label(reel[shot].media?@"Opening cinematic":@"End title",NSMidX(scope),NSMidY(scope)-9,14,pale,true,false,0,1);
        label(@"Fixed picture",NSMidX(scope),NSMidY(scope)+15,11,dim,false,false,0,1);
        loadG();return;
    }
    V low=a.eye,high=a.eye;
    auto add=[&](V pos){low=simd::min(low,pos);high=simd::max(high,pos);};
    add(a.aim);
    const bool coast=reel[shot].unit==COAST;
    auto member=[&](const Placement& entry){
        int model=entry.mesh/3;
        if(coast){
            bool relevant=model==PELICAN||model==D77_CENTRE||model==BEETLE||model==ELAND||model==LORRY;
            return relevant&&length(entry.obj.origin.xyz-a.eye)<std::max(280.f,1.68f*length(a.aim-a.eye));
        }
        if(model>=RELIC&&model<RELIC+10)return model==RELIC+2;
        if(model>=MK_HELM)return model==MK_HELM;
        return model==KET||model==SERAPH||model==SYFON||model==CAIRO||model==MALTA||
            model==LONGSWORD||model==STALWART||model==MARATHON||model==BOARDER||model==BOMB;
    };
    for(auto &p:a.placements)if(member(p))add(p.obj.origin.xyz);
    for(auto &path:a.paths)if(!path.kind){add(path.start);add(path.stop);}
    V center=(low+high)*.5f,extent=high-low;
    float scale=zoom*std::min((w-98)/(extent.x+.01),(scope.size.height-66)/((side?extent.y:extent.z)+.01));
    scale=std::max(scale,.00002f);
    auto plot=[&](V pos){
        V d=(pos-center)*scale;
        return P(NSMidX(scope)+d.x+pan.x,NSMidY(scope)+(side?-d.y:d.z)+pan.y);
    };
    float grid=powf(10,floorf(log10f(88/scale)));
    if(grid*scale<18)grid*=5;else if(grid*scale<38)grid*=2;
    float cell=grid*scale;
    Pt zero=plot(O);
    for(double u=x+fmod(zero.x-x,cell);u<z;u+=cell)line(u,NSMinY(scope),u,NSMaxY(scope),0x1a252e,.88);
    for(double v=scope.origin.y+fmod(zero.y-scope.origin.y,cell);v<NSMaxY(scope);v+=cell)line(x,v,z,v,0x1a252e,.88);
    if(!coast&&length(a.earth)>.5f){
        V dir=a.earth;float dx=dir.x,dy=side?-dir.y:dir.z;
        double len=hypot(dx,dy);
        if(len>.08){
            dx/=len;dy/=len;
            Pt p=P(x+33,NSMidY(scope));
            circle(p,17,0x255473,.39);circle(p,17,0x427b9a,1,false);
            line(p.x-11*dx,p.y-11*dy,p.x+9*dx,p.y+9*dy,0x88bedc,1,1.6);
            shape({P(p.x+12*dx,p.y+12*dy),P(p.x+3*dx+5*dy,p.y+3*dy-5*dx),P(p.x+3*dx-5*dy,p.y+3*dy+5*dx)},0x88bedc);
            label(@"EARTH",p.x,p.y+30,9,0x88bedc,true,false,.7,1);
        }
    }
    // Draw the convex projection of the four corners of the actual image plane.
    V f=norm3(a.aim-a.eye);
    Pt cam=plot(a.eye),centerAim=plot(a.aim);
    const float width=length(extent)*.33f;
    for(int i:{-1,1}){
        Pt u=plot(a.eye+a.dir(-1,.419*i)*width),v=plot(a.eye+a.dir(1,.419*i)*width);
        shape({cam,u,v},0x69d8fc,.066);
        line(cam.x,cam.y,u.x,u.y,cyan,.24);line(cam.x,cam.y,v.x,v.y,cyan,.24);
    }
    line(cam.x,cam.y,centerAim.x,centerAim.y,cyan,.69);
    if(paths)for(int k=1;k>=0;k--)for(auto &path:a.paths){
        if((path.kind>0)!=k||(k&&!path.active))continue;
        Pt b=plot(path.start),e=plot(path.stop),q=plot(path.head);
        int col=k?(path.kind==2?0xe7965c:path.start.x<path.stop.x?cyan:mauve):amber;
        line(b.x,b.y,e.x,e.y,col,k?.25:.83,k?.7:1.5);
        if(path.active){circle(q,k?1.3f:3.6f,col);if(!k){circle(q,7,amber,.64,false);label(metres(length(path.stop-path.head)),q.x,q.y-19,10,amber,true,true,0,1);}}
    }
    marks.clear();
    for(auto &p:a.placements){
        int hull=p.mesh/3;
        if(!member(p)||hull==ROUND)continue;
        V world=p.obj.origin.xyz,body=hull==CAIRO?p.obj.y.xyz:p.obj.x.xyz;
        Pt pos=plot(world);
        if(!NSPointInRect(pos,scope))continue;
        int c=(hull==KET||hull==SYFON||hull==SERAPH||hull==BOARDER||hull==BOMB||hull==BEETLE||hull==RELIC+2)?mauve:cyan;
        marks.push_back({pos,world,hull});
        if(hull==CAIRO){
            circle(pos,7,c,.33,false);
            Pane gun=R(pos.x-2.8,pos.y-2.8,5.6,5.6);
            fill(gun,cyan);
            if(p.obj.state.w>0)label([NSString stringWithFormat:@"%.0f",p.obj.state.w],pos.x,pos.y-15,9,cyan,false,true,0,1);
        }else{
            float d=hull==SYFON?10:hull==KET?6:hull==MARATHON?6:hull==STALWART?4.5:3;
            V direction=v(body.x,side?-body.y:body.z,0);
            V h=(length_squared(direction)>.000001?norm3(direction):X)*d;
            shape({P(pos.x+h.x,pos.y+h.y),P(pos.x-h.x*.79+h.y*.46,pos.y-h.y*.79-h.x*.46),P(pos.x-h.x*.46,pos.y-h.y*.46),P(pos.x-h.x*.79-h.y*.46,pos.y-h.y*.79+h.x*.46)},c,.96);
        }
    }
    circle(cam,6,ink);circle(cam,6,pale,1,false);circle(cam,2.7,pale);
    label(@"CAM",cam.x,cam.y+16,9,pale,true,true,.7,1);
    if(length(a.aim-a.eye)*scale>11)circle(centerAim,3,pale,.8,false);
    double baseY=NSMaxY(scope)-16;
    line(x+14,baseY,x+14+cell,baseY,dim);line(x+14,baseY-3,x+14,baseY+3,dim);line(x+14+cell,baseY-3,x+14+cell,baseY+3,dim);
    label(metres(grid),x+23+cell,baseY,10,dim,false,true);
    label(@"Scroll to zoom    ·    Drag to pan    ·    Double-click a ship to aim",z-14,baseY,10,dim,false,false,0,2);
    loadG();
}
-(void)details:(Pane)r scene:(const Stage&)a{
    fill(r,panel);
    double x=NSMinX(r)+16,y=NSMinY(r),w=NSWidth(r)-32;
    small(@"CAMERA",x,y+19);
    label([NSString stringWithFormat:@"%02d   /   %02d",shot+1,ncuts],x+w,y+19,10,dim,false,true,0,2);
    line(x,y+36,x+w,y+36);
    label(titleFor(shot),x,y+57,17,pale,true);
    label([NSString stringWithFormat:@"%@   –   %@",stamp(firstExposure(shot)),stamp(firstExposure(shot+1)-1)],x,y+80,11,dim,false,true);
    if(!adjustable(shot)){
        small(@"FIXED PICTURE",x,y+128);
        label(reel[shot].media?@"Opening cinematic":@"End title",x,y+154,13,pale,true);
        label(@"Camera controls are available on",x,y+182,11,base);
        label(@"the 3D shots in this sequence.",x,y+200,11,base);
        int next=shot+1;
        while(next<ncuts&&!adjustable(next))next++;
        if(next>=ncuts){next=shot-1;while(next>0&&!adjustable(next))next--;}
        [self button:EDITSHOT+next rect:R(x,y+224,w,32) text:next>shot?@"Go to first camera  ›":@"‹  Last camera" active:NO];
        return;
    }
    double cutY=NSMaxY(r)-105;
    double step=std::min(36.,(cutY-y-159)/channels);
    double origin=y+123;
    sliderArea=R(x+87,origin,std::max(44.,w-167),step);
    Adjustment delta=edit.at(frameTime(fi));
    for(int j=0;j<channels;j++){
        if(!j||j==ORBIT||j==LENS){
            if(j)origin+=15;
            small(j==0?@"POSITION":j==ORBIT?@"ROTATION":@"OPTICS",x,origin-12);
        }
        double mid=origin+step*.45;
        auto lim=limits[j];
        double lx=sliderArea.origin.x,s=sliderArea.size.width;
        double home=lx+s*(0-lim.lo)/(lim.hi-lim.lo),point=lx+s*(delta[j]-lim.lo)/(lim.hi-lim.lo);
        [self add:FIRST_SLIDER+j rect:R(x,origin,w,step)];
        bool focus=over==FIRST_SLIDER+j||dragID==FIRST_SLIDER+j;
        bool hot=abs(delta[j])>.0001;
        label([NSString stringWithUTF8String:lim.name],x,mid,11.5,focus?pale:base);
        box(R(lx,mid-1,s,2),0x323d48,1,1);
        line(home,mid-3,home,mid+3,dim,.7);
        if(hot)line(home,mid,point,mid,amber,.8,2);
        circle(P(point,mid),focus?5:3.9,hot?amber:focus?pale:0x8ba4b6);
        Text number;
        if(j==LENS||j==BANK||j==ELEV||j==ORBIT||j==PAN||j==TILT)
            number=[NSString stringWithFormat:@"%.1f°",j==LENS?a.fov:j==BANK?a.roll*180/PI:delta[j]];
        else if(j==TRUCK||j==LIFT)number=metres(delta[j]*length(a.aim-a.eye)/exp2f(delta[DOLLY]));
        else if(j==DOLLY)number=metres(length(a.aim-a.eye));
        else if(j==FOCUS)number=metres(a.focus>0?a.focus:length(a.aim-a.eye));
        else if(j==EXPOSURE)number=[NSString stringWithFormat:@"%+.2f EV",delta[j]];
        else number=[NSString stringWithFormat:@"%.0f%%",100.+delta[j]*100.];
        label(number,x+w,mid,10.5,hot?amber:dim,false,true,0,2);
        origin+=step;
    }
    double k=cutY;
    line(x,k,x+w,k);
    auto lo=edit.track.lower_bound(firstExposure(shot)),hi=edit.track.lower_bound(firstExposure(shot+1));
    int count=int(std::distance(lo,hi));
    small(@"KEYFRAMES",x,k+17);
    label([NSString stringWithFormat:@"%d",count],x+w,k+17,11,count?amber:dim,true,true,0,2);
    [self button:PREVKEY rect:R(x,k+32,30,26) text:@"‹" active:NO];
    [self button:KEY rect:R(x+35,k+32,w-70,26) text:edit.track.count(fi)?@"◆   Remove key":@"◇   Add key" active:NO];
    [self button:NEXTKEY rect:R(x+w-30,k+32,30,26) text:@"›" active:NO];
    [self button:RESET rect:R(x,k+64,w*.45,26) text:@"Reset shot" active:NO];
    [self button:SHOW rect:R(x+w*.45+5,k+64,w*.55-5,26) text:edit.bypass?@"Show edits":@"Show original" active:edit.bypass];
}
-(void)transport:(Pane)r{
    double x=r.origin.x+17,y=r.origin.y,z=NSMaxX(r)-18,width=z-x;
    fill(r,panel);line(0,y,z+18,y);
    auto button=[&](int idd,float offset,int w,Text t,bool state=false){[self button:idd rect:R(x+offset,y+10,w,27) text:t active:state];};
    button(PREVIOUS,0,32,@"|‹");button(BACK,36,32,@"‹");button(PLAY,72,61,isPlaying?@"Pause":@"▶  Play",isPlaying);
    button(ADVANCE,137,32,@"›");button(NEXT,173,32,@"›|");button(LOOP,216,80,@"Loop shot",isLoop);button(MUTE,300,67,muted?@"Muted":@"Audio",!muted);
    label(stamp(fi),(z+x)*.5-39,y+23,17,pale,true,true,0,1);label([NSString stringWithFormat:@"/  %@",stamp(exposures)],(z+x)*.5+58,y+23,13,dim,false,true,0,1);
    label(@"SHOT",z-298,y+23,10,dim,true,false,1.);
    double l=z-251;
    bar=R(l,y+6,z-l,35);
    [self add:SCRUB rect:bar];
    line(l,y+23,z,y+23,0x47525d,1,2);
    int first=firstExposure(shot),end=firstExposure(shot+1);
    auto mx=[&](int frame){return l+(z-l)*(frame-first)/(end-first-1);};
    for(auto &it:edit.track)if(it.first>=first&&it.first<end)diamond(mx(it.first),y+23,6,amber);
    circle(P(mx(fi),y+23),4,pale);circle(P(mx(fi),y+23),7,pale,.72,false);
    ribbon=R(x,y+44,width,81);
    [self add:OVERVIEW rect:ribbon];
    auto mark=[&](int frame){return x+width*frame/double(exposures);};
    for(int j=0;j*cadence<exposures;j+=5){
        float left=mark(int(std::lround(j*cadence)));
        if(!(j%15))label([NSString stringWithFormat:@"%02d:%02d",j/60,j%60],left,y+53,9.5,dim,false,true);
        else line(left,y+54,left,y+59,dim,.67);
    }
    fill(R(x,y+84,width,41),ink);
    for(int i=0;i<ncuts;i++){
        float start=mark(firstExposure(i)),finish=mark(firstExposure(i+1));
        double w=finish-start;
        fill(R(start+.5,y+64,w-1,19),i==shot?cyan:(i%2?0x263644:0x304455));
        if(w>24)label([NSString stringWithFormat:@"%02d",i+1],start+w*.5,y+73,9,i==shot?ink:base,true,true,0,1);
        if(i==shot)fill(R(start,y+84,w,41),cyan,.085);
    }
    for(int i=0;i<width;i++){
        int a=i*exposures/width,b=std::min(exposures,int((i+1)*exposures/width));
        float peak=0;
        for(int j=a;j<b;j++)peak=std::max(peak,peaks[j]);
        float h=std::min(20.,18.*peak);
        line(x+i,y+105-h,x+i,y+105+h,i<mark(fi)-x?0x5097aa:0x577080,.95,1);
    }
    int pos=mark(fi);
    line(pos,y+59,pos,y+127,amber,1,1.3);
    shape({P(pos-5,y+58),P(pos+5,y+58),P(pos,y+65)},amber);
}
-(void)drawRect:(NSRect)dirty{
    hits.clear();marks.clear();
    double w=self.bounds.size.width,h=self.bounds.size.height;
    fill(self.bounds,ink);
    if(!loaded)return;
    Stage stage=edit.scene(frameTime(fi));
    double left=218,right=276,top=53,bottom=139;
    if(!solo){
        [self rail:R(0,top,left,h-top-bottom)];
        [self details:R(w-right,top,right,h-top-bottom) scene:stage];
        [self transport:R(0,h-bottom,w,bottom)];
        fill(R(0,0,w,52),0x101419);line(0,52,w,52);
        circle(P(31,26),12,cyan,.85,false);
        circle(P(31,26),5,cyan,.36,false);
        line(15,34,47,18,cyan,1,1.5);circle(P(39,22),2.8,cyan);
        label(@"HALO",57,26,14,pale,true,false,3.3);
        label(@"SPACE BATTLE",116,26,12,base,true,false,1.3);
        line(246,16,246,36,rule);
        label(@"Camera editor",264,26,13,dim,true);
        if(saved!=edit.track)circle(P(367,26),3,amber);
        [self button:INFO rect:R(w-380,12,66,28) text:@"Controls" active:NO];
        [self button:UNDO rect:R(w-304,12,56,28) text:@"Undo" active:NO];
        [self button:REDO rect:R(w-244,12,56,28) text:@"Redo" active:NO];
        [self button:WRITE rect:R(w-178,12,68,28) text:@"Save" active:NO];
        [self button:OUTPUT rect:R(w-100,12,84,28) text:job.running?@"Rendering":@"Export  ↗" active:NO];
        double wide=w-left-right,room=h-top-bottom;
        double height=std::min(wide*804./1920.,room-230.);
        double vx=left+(wide-height*1920./804)*.5;
        viewer=R(vx,top+35,height*1920./804,height);
        Pane map=R(left,NSMaxY(viewer)+1,wide,room-36-height);
        [self drawPlan:map scene:stage];
        line(left+.5,top,left+.5,h-bottom);line(w-right-.5,top,w-right-.5,h-bottom);
        small(edit.bypass?@"ORIGINAL":previewing?@"PREVIEW":@"LIVE VIEW",left+15,top+18,edit.bypass?amber:cyan);
        label([NSString stringWithFormat:@"F%04d    29.97 DF    2.39∶1",fi],left+114,top+18,10,dim,false,true);
        double a=w-right-13;
        [self button:GUIDES rect:R(a-148,top+6,69,23) text:@"Thirds" active:thirds];
        [self button:ISOLATE rect:R(a-73,top+6,73,23) text:@"Expand" active:NO];
    }else{
        double height=std::min(w*804./1920.,h);double width=height*1920./804;
        viewer=R((w-width)*.5,(h-height)*.5,width,height);
    }
    [self add:LENSVIEW rect:viewer];
    if(still)picture(still,viewer);
    if(thirds)for(int i=1;i<=2;i++){
        float x=viewer.origin.x+viewer.size.width*i/3,y=viewer.origin.y+viewer.size.height*i/3;
        line(x,NSMinY(viewer),x,NSMaxY(viewer),pale,.32);
        line(NSMinX(viewer),y,NSMaxX(viewer),y,pale,.32);
    }
    if(flash){
        double size=std::min(viewer.size.width-30,double(flash.length*7+37));
        box(R(NSMidX(viewer)-size*.5,NSMaxY(viewer)-46,size,31),0x11171e,.93);
        label(flash,NSMidX(viewer),NSMaxY(viewer)-31,12,pale,true,false,0,1);
    }
    if(!testing)[self.window invalidateCursorRectsForView:self];
}
-(void)resetCursorRects{
    for(auto &h:hits){
        NSCursor *pointer=NSCursor.pointingHandCursor;
        if(h.control==LENSVIEW||h.control==MAP)pointer=NSCursor.openHandCursor;
        else if(h.control>=FIRST_SLIDER||h.control==OVERVIEW||h.control==SCRUB)pointer=NSCursor.resizeLeftRightCursor;
        else if(h.control==SHOTS)continue;
        [self addCursorRect:h.area cursor:pointer];
    }
}
-(void)remember{
    if(undo.size()>200)undo.erase(undo.begin());
    undo.push_back(edit.track);redo.clear();edit.bypass=false;
}
-(void)change:(Adjustment)value{
    edit.bypass=false;
    for(int i=0;i<channels;i++)value[i]=std::clamp(value[i],limits[i].lo,limits[i].hi);
    edit.track[fi]=value;
    [self quality:dragging?2:8];
}
-(void)removeKey{
    if(edit.track.count(fi)){[self remember];edit.track.erase(fi);[self quality:8];}
}
-(void)saveWork{
    if(edit.save()){
        saved=edit.track;[self notify:@"Saved to edit/cameras.tsv"];
    }else [self notify:@"Could not write edit/cameras.tsv"];
}
-(BOOL)saveBeforeExit{
    if(saved==edit.track)return YES;
    auto a=[NSAlert new];a.messageText=@"Save your camera changes?";
    [a addButtonWithTitle:@"Save"];[a addButtonWithTitle:@"Cancel"];[a addButtonWithTitle:@"Discard Changes"];
    NSModalResponse result=[a runModal];
    if(result==NSAlertFirstButtonReturn){[self saveWork];return saved==edit.track;}
    return result==NSAlertThirdButtonReturn;
}
-(BOOL)windowShouldClose:(NSWindow*)sender{
    [self pause];if(![self saveBeforeExit])return NO;
    saved=edit.track;[NSApp terminate:nil];return YES;
}
-(void)startExport:(BOOL)all ultra:(BOOL)ultra{
    [self pause];
    if(job.running){[self notify:@"An export is already running"];return;}
    NSSavePanel *dest=[NSSavePanel savePanel];
    dest.directoryURL=[NSURL fileURLWithPath:@"film" isDirectory:YES];
    dest.nameFieldStringValue=[NSString stringWithFormat:@"%@ – %@.mp4",all?@"Space Battle":titleFor(shot),ultra?@"4K":@"HD"];
    if([dest runModal]!=NSModalResponseOK)return;
    Text path=dest.URL.path;
    if(![path.pathExtension.lowercaseString isEqualToString:@"mp4"]){[self notify:@"Choose a filename ending in .mp4"];return;}
    int start=all?0:firstExposure(shot),finish=all?exposures:firstExposure(shot+1);
    Text snapshot=[@"build/" stringByAppendingFormat:@"export-%@.tsv",NSUUID.UUID.UUIDString];
    if(!edit.save(snapshot.fileSystemRepresentation)){[self notify:@"Could not save a camera snapshot"];return;}
    auto task=[NSTask new];
    task.executableURL=[NSURL fileURLWithPath:@"production/export.sh"];
    task.arguments=@[@(start).stringValue,@(finish).stringValue,path,ultra?@"UHD":@"HD"];
    NSMutableDictionary *env=[NSProcessInfo.processInfo.environment mutableCopy];
    env[@"CAMERA_FILE"]=snapshot;task.environment=env;
    Text log=@"build/editor-export.log";
    [[NSFileManager defaultManager] createFileAtPath:log contents:nil attributes:nil];
    NSFileHandle *handle=[NSFileHandle fileHandleForWritingAtPath:log];
    task.standardError=handle;task.standardOutput=handle;
    __weak Viewfinder *owner=self;
    task.terminationHandler=^(NSTask *done){
        dispatch_async(dispatch_get_main_queue(),^{
            BOOL ok=done.terminationStatus==0;
            [owner notify:ok?@"Export complete":@"Export failed. See build/editor-export.log"];
            if(ok)[[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[[NSURL fileURLWithPath:path]]];
        });
    };
    NSError *err=nil;
    if([task launchAndReturnError:&err]){job=task;[self notify:@"Rendering in the background"];}
    else [self notify:err.localizedDescription];
}
-(void)dispatch:(int)action{
    if(!adjustable(shot)&&(action==KEY||action==RESET||action==REMOVE)){[self notify:@"This shot has a fixed camera"];return;}
    if(action>=EDITSHOT&&action<EDITSHOT+ncuts){[self pause];[self setFrameIndex:firstExposure(action-EDITSHOT)];return;}
    if(action!=PLAY&&action!=LOOP&&action!=MUTE&&action!=GUIDES&&action!=ISOLATE&&action!=MODE&&action!=SIDE&&action!=TOP&&action!=FIT)[self pause];
    switch(action){
        case PLAY: if(isPlaying){[self pause];[self quality:8];}else [self play];break;
        case MUTE:muted=!muted;mix.volume=muted?0:1;break;
        case LOOP:isLoop=!isLoop;break;
        case PREVIOUS:[self setFrameIndex:firstExposure(shot-1)];break;
        case NEXT:[self setFrameIndex:firstExposure(shot+1)];break;
        case ADVANCE:[self setFrameIndex:fi+1];break;
        case BACK:[self setFrameIndex:fi-1];break;
        case GUIDES:thirds=!thirds;break;
        case ISOLATE:solo=!solo;[self quality:isPlaying?2:12];break;
        case FIT:pan=NSZeroPoint;zoom=1;break;
        case TOP:case SIDE:side=action==SIDE;pan=NSZeroPoint;zoom=1;break;
        case MODE:paths=!paths;break;
        case SHOW:edit.bypass=!edit.bypass;[self quality:8];break;
        case WRITE:[self saveWork];break;
        case UNDO:case REDO:{
            auto &from=action==UNDO?undo:redo,&to=action==UNDO?redo:undo;
            if(from.empty()){[self notify:action==UNDO?@"Nothing to undo":@"Nothing to redo"];break;}
            to.push_back(edit.track);edit.track=from.back();from.pop_back();edit.bypass=false;[self quality:8];break;
        }
        case KEY:{
            if(edit.track.count(fi)){[self removeKey];break;}
            [self remember];[self change:edit.at(frameTime(fi))];break;
        }
        case PREVKEY:case NEXTKEY:{
            auto p=edit.track.lower_bound(fi);
            if(action==PREVKEY){
                if(p==edit.track.begin())break;
                p--;
            }else p=edit.track.upper_bound(fi);
            if(p!=edit.track.end())[self setFrameIndex:p->first];break;
        }
        case REMOVE:[self removeKey];break;
        case RESET:{
            [self remember];edit.track.erase(edit.track.lower_bound(firstExposure(shot)),edit.track.lower_bound(firstExposure(shot+1)));
            [self quality:8];break;
        }
        case OUTPUT:{
            auto menu=[[NSMenu alloc]initWithTitle:@"Export"];
            for(int i=0;i<4;i++){
                auto item=[menu addItemWithTitle:@[@"Current shot   ·   HD",@"Current shot   ·   4K",@"Full film   ·   HD",@"Full film   ·   4K"][i] action:@selector(handleMenu:) keyEquivalent:@""];
                item.target=self;item.tag=900+i;
            }
            [menu popUpMenuPositioningItem:nil atLocation:P(self.bounds.size.width-175,42) inView:self];break;
        }
        case INFO:{
            NSAlert *a=[NSAlert new];a.messageText=@"Camera controls";
            a.informativeText=@"Space plays or pauses. ← and → move one frame. Hold Shift for one second. ↑ and ↓ jump between shots. L loops the shot. M mutes the mix.\n\nDrag the picture to orbit. Shift-drag moves the camera. Option-drag pans and tilts. Scroll to dolly. Double-click the picture to expand it or return.\n\nDrag a slider to set a key, or double-click its label to reset it. K toggles a key. The brackets jump between keys. A single key affects the whole shot. Add a starting key before moving the camera to animate a change.\n\nDrag the map to pan. Scroll to zoom. Double-click a ship to aim at it on this frame. Press V to compare with the original camera. ⌘S saves your edits.\n\nExport renders your edits with sound, including unsaved changes.";
            [a runModal];break;
        }
    }
    [self setNeedsDisplay:YES];
}
-(void)handleMenu:(NSMenuItem*)sender{
    if(sender.tag>=900){[self startExport:sender.tag>=902 ultra:(sender.tag&1)];return;}
    [self dispatch:(int)sender.tag];
}
-(void)keyDown:(NSEvent*)e{
    BOOL shift=e.modifierFlags&NSEventModifierFlagShift,cmd=e.modifierFlags&NSEventModifierFlagCommand;
    Text chars=e.charactersIgnoringModifiers.lowercaseString;
    if(!chars.length)return;
    unichar c=[chars characterAtIndex:0];
    switch(c){
        case ' ':[self dispatch:PLAY];break;
        case NSLeftArrowFunctionKey:case NSRightArrowFunctionKey:
            [self pause];[self setFrameIndex:fi+(c==NSLeftArrowFunctionKey?-1:1)*(shift?30:1)];break;
        case NSUpArrowFunctionKey:[self dispatch:PREVIOUS];break;
        case NSDownArrowFunctionKey:[self dispatch:NEXT];break;
        case NSHomeFunctionKey:[self pause];[self setFrameIndex:0];break;
        case NSEndFunctionKey:[self pause];[self setFrameIndex:(exposures-1)];break;
        case 'k':[self dispatch:KEY];break;
        case '[':[self dispatch:PREVKEY];break;
        case ']':[self dispatch:NEXTKEY];break;
        case 'v':[self dispatch:SHOW];break;
        case 'm':[self dispatch:MUTE];break;
        case 'l':[self dispatch:LOOP];break;
        case 'g':[self dispatch:GUIDES];break;
        case 's':if(cmd)[self dispatch:WRITE];break;
        case 'z':if(cmd)[self dispatch:shift?REDO:UNDO];break;
        case 27:if(solo)[self dispatch:ISOLATE];break;
        case 'f':[self dispatch:ISOLATE];break;
        case '?':[self dispatch:INFO];break;
        case 127:[self dispatch:REMOVE];break;
        default:[super keyDown:e];
    }
}
-(Pt)local:(NSEvent*)e{return [self convertPoint:e.locationInWindow fromView:nil];}
-(void)mouseMoved:(NSEvent*)e{
    int control=[self hitAt:[self local:e]];
    if(control!=over){over=control;[self setNeedsDisplay:YES];}
}
-(void)aimAt:(Pt)cursor{
    float nearest=16;V target=O;bool found=false;
    for(auto &p:marks){
        float d=hypot(p.point.x-cursor.x,p.point.y-cursor.y);
        if(d<nearest){nearest=d;target=p.place;found=true;}
    }
    if(!found){[self notify:@"Double-click a ship on the map to aim"];return;}
    [self remember];auto b=edit.at(frameTime(fi));
    b[PAN]=b[TILT]=b[FOCUS]=0;
    Stage scene=locked(frameTime(fi));Edit::apply(scene,b);
    V f=norm3(scene.aim-scene.eye),r=norm3(cross(f,scene.top)),u=cross(r,f);
    V ray=norm3(target-scene.eye);
    float turn=atan2f(dot(ray,r),dot(ray,f))*180/PI;
    if(fabs(turn)>limits[PAN].hi){
        b[ORBIT]+=turn>0?90:-90;
        b[ORBIT]=remainderf(b[ORBIT],360);
        scene=locked(frameTime(fi));Edit::apply(scene,b);
        f=norm3(scene.aim-scene.eye);r=norm3(cross(f,scene.top));u=cross(r,f);ray=norm3(target-scene.eye);
        turn=atan2f(dot(ray,r),dot(ray,f))*180/PI;
    }
    b[PAN]=turn;b[TILT]=asinf(std::clamp(dot(ray,u),-1.f,1.f))*180/PI;
    b[FOCUS]=log2f(std::max(.001f,length(target-scene.eye)/scene.focus));
    [self change:b];
}
-(void)mouseDown:(NSEvent*)e{
    Pt p=[self local:e];mouseBase=p;lastPan=pan;prevZoom=zoom;
    int control=[self hitAt:p];dragID=0;dragging=false;
    if(control==MAP&&e.clickCount==2){[self pause];[self aimAt:p];return;}
    if(control==LENSVIEW&&e.clickCount==2){[self dispatch:ISOLATE];return;}
    if(!adjustable(shot)&&(control==LENSVIEW||control==MAP||control>=FIRST_SLIDER))return;
    if(control==SCRUB||control==OVERVIEW||control==MAP||control==LENSVIEW||control>=FIRST_SLIDER){
        if(control!=MAP)[self pause];
        if(control==LENSVIEW||control>=FIRST_SLIDER){
            edit.bypass=false;before=edit.at(frameTime(fi));
            if(control>=FIRST_SLIDER&&e.clickCount==2){[self remember];before[control-FIRST_SLIDER]=0;[self change:before];return;}
        }
        dragID=control;
        if(control!=LENSVIEW&&control!=MAP)[self mouseDragged:e];
    }else if(control)[self dispatch:control];
}
-(void)mouseDragged:(NSEvent*)e{
    if(!dragID)return;
    Pt p=[self local:e];float dx=p.x-mouseBase.x,dy=p.y-mouseBase.y;
    if(!dragging&&(dragID>=FIRST_SLIDER||dragID==LENSVIEW))[self remember];
    dragging=true;
    if(dragID==OVERVIEW){
        float u=sat((p.x-ribbon.origin.x)/ribbon.size.width);[self setFrameIndex:(int)(exposures*u)];return;
    }
    if(dragID==SCRUB){
        float u=sat((p.x-bar.origin.x)/bar.size.width);
        [self setFrameIndex:firstExposure(shot)+int(round((firstExposure(shot+1)-firstExposure(shot)-1)*u))];return;
    }
    if(dragID==MAP){pan=P(lastPan.x+dx,lastPan.y+dy);[self setNeedsDisplay:YES];return;}
    Adjustment b=before;
    if(dragID>=FIRST_SLIDER){
        int i=dragID-FIRST_SLIDER;
        float u=sat((p.x-sliderArea.origin.x)/sliderArea.size.width);
        auto lim=limits[i];
        float value=lim.lo+u*(lim.hi-lim.lo);
        if(e.modifierFlags&NSEventModifierFlagShift)value=before[i]+dx*.00063*(lim.hi-lim.lo);
        else if(fabsf(value)<(lim.hi-lim.lo)*.014)value=0;
        b[i]=value;
    }else{
        if(e.modifierFlags&NSEventModifierFlagShift){
            b[TRUCK]-=dx/viewer.size.width;b[LIFT]+=dy/viewer.size.width;
        }else if(e.modifierFlags&NSEventModifierFlagOption){
            b[PAN]-=dx*.077f;b[TILT]+=dy*.077f;
        }else{b[ORBIT]-=dx*.217f;b[ELEV]+=dy*.217f;}
    }
    [self change:b];
}
-(void)mouseUp:(NSEvent*)e{
    bool polish=dragging&&dragID!=MAP;
    dragging=false;dragID=0;
    if(polish)[self quality:10];
    [self setNeedsDisplay:YES];
}
-(void)scrollWheel:(NSEvent*)e{
    Pt p=[self local:e];
    double motion=e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?1:12);
    if(!solo&&NSPointInRect(p,railRect)){
        scrollTop=std::clamp(float(scrollTop-motion),0.f,float(std::max(0.,ncuts*61-NSHeight(railRect))));
    }else if(!solo&&NSPointInRect(p,scope)){
        float nz=std::clamp(float(zoom*exp(motion*.009)),.23f,70.f);
        float r=nz/zoom;
        pan=P(pan.x*r+(p.x-NSMidX(scope))*(1-r),pan.y*r+(p.y-NSMidY(scope))*(1-r));zoom=nz;
    }else if(adjustable(shot)&&NSPointInRect(p,viewer)&&motion!=0){
        [self pause];[self remember];
        auto b=edit.at(frameTime(fi));
        b[DOLLY]-=motion*.0045f;[self change:b];
    }
    [self setNeedsDisplay:YES];
}
@end
@interface ScreenDelegate : NSObject <NSApplicationDelegate>
@property(strong) NSWindow *window;
@property(strong) Viewfinder *view;
@end
@implementation ScreenDelegate
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender{
    return [self.view saveBeforeExit]?NSTerminateNow:NSTerminateCancel;
}
@end
void buildMenu(Viewfinder* view){
    NSMenu* main=[NSMenu new];
    auto group=[&](Text name){
        auto item=[main addItemWithTitle:name action:nil keyEquivalent:@""];
        NSMenu* menu=[[NSMenu alloc] initWithTitle:name];item.submenu=menu;
        return menu;
    };
    auto action=[&](NSMenu *menu,Text title,Text key,int flag){
        auto a=[menu addItemWithTitle:title action:@selector(handleMenu:) keyEquivalent:key];
        a.target=view;a.tag=flag;
    };
    NSMenu *app=group(@"Space Battle");
    [app addItemWithTitle:@"Hide Camera Editor" action:@selector(hide:) keyEquivalent:@"h"];
    [app addItemWithTitle:@"Quit Camera Editor" action:@selector(terminate:) keyEquivalent:@"q"];
    NSMenu *file=group(@"File");
    action(file,@"Save Camera Track",@"s",WRITE);
    [file addItem:NSMenuItem.separatorItem];
    action(file,@"Export Shot in HD…",@"e",900);
    action(file,@"Export Shot in 4K…",@"",901);
    action(file,@"Export Film in HD…",@"",902);
    action(file,@"Export Film in 4K…",@"",903);
    NSMenu *m=group(@"Edit");
    action(m,@"Undo",@"z",UNDO);action(m,@"Redo",@"Z",REDO);
    action(m,@"Toggle Keyframe",@"k",KEY);action(m,@"Reset Current Shot",@"",RESET);
    NSMenu *v=group(@"View");
    action(v,@"Toggle Full Picture",@"",ISOLATE);action(v,@"Show Thirds",@"",GUIDES);action(v,@"Compare to Original",@"",SHOW);
    NSMenu *help=group(@"Help");action(help,@"Controls",@"/",INFO);
    NSApp.mainMenu=main;
}
static void screenshot(Viewfinder* v,Text name){
    Pane frame=v.bounds;
    auto b=[v bitmapImageRepForCachingDisplayInRect:frame];
    [v cacheDisplayInRect:frame toBitmapImageRep:b];
    [[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:name atomically:YES];
}
int main(int argc,char**argv){@autoreleasepool{
    NSString *root=NSBundle.mainBundle.bundlePath.stringByDeletingLastPathComponent;
    if(![[NSFileManager defaultManager] changeCurrentDirectoryPath:root])return 1;
    bool test=argc>1&&string(argv[1])=="--check";
    [NSApplication sharedApplication];
    NSApp.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    [NSApp setActivationPolicy:test?NSApplicationActivationPolicyAccessory:NSApplicationActivationPolicyRegular];
    auto delegate=[ScreenDelegate new];NSApp.delegate=delegate;
    double w=test?1460:std::clamp(NSScreen.mainScreen.visibleFrame.size.width-70,1140.,1710.);
    double h=test?890:std::clamp(NSScreen.mainScreen.visibleFrame.size.height-75,695.,1040.);
    Pane frame=R(0,0,w,h);
    auto style=NSWindowStyleMaskTitled|NSWindowStyleMaskResizable|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable;
    NSWindow *win=[[NSWindow alloc]initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
    win.title=@"Halo Space Battle  —  Camera Editor";win.minSize=NSMakeSize(1140,724);
    win.acceptsMouseMovedEvents=YES;win.releasedWhenClosed=NO;
    Viewfinder *v=[[Viewfinder alloc]initWithFrame:frame];
    delegate.view=v;delegate.window=win;
    win.contentView=v;win.delegate=v;[win makeFirstResponder:v];
    buildMenu(v);[v prepare:test];
    [win center];
    if(test){
        if(!v->mix||!v->thumb[ncuts-1])return 3;
        screenshot(v,@"build/editor.png");
        [v dispatch:KEY];
        int example=sceneAtGuide(106.25f);
        [v setFrameIndex:example];
        [v remember];Adjustment key={};key[LENS]=-9;key[BANK]=12;[v change:key];
        if(!edit.save("build/camera-test.tsv"))return 5;
        Edit check;if(!check.load("build/camera-test.tsv")||check.track!=edit.track)return 6;
        auto s1=edit.scene(frameTime(example)),s2=locked(frameTime(example));
        if(fabs(s1.fov-s2.fov+9)>.001||fabs(s1.roll-s2.roll-rad(12))>.001)return 7;
        if(check.at(when(107.06))[LENS]!=0)return 8;
        [v dispatch:UNDO];[v dispatch:REDO];if(edit.track!=check.track)return 9;
        [v dispatch:SIDE];[win setContentSize:NSMakeSize(1180,704)];
        screenshot(v,@"build/editor-compact.png");
        [v dispatch:UNDO];[v dispatch:UNDO];
        if(edit.track!=v->saved)return 10;
        for(int n=0;n<ncuts;n++)if(shotOf(firstExposure(n))!=n||shotOf(firstExposure(n+1)-1)!=n)return 11;
        [v setFrameIndex:sceneAtGuide(266.16f)];
        screenshot(v,@"build/editor-coast.png");
        [v setFrameIndex:exposures-1];
        if(v->shot!=ncuts-1||fabs(v->mix.duration-exposures/cadence)>.0334)return 12;
        [v setFrameIndex:0];
        [v dispatch:KEY];if(edit.track!=v->saved)return 13;
        printf("Checked %d shots, %.3f s audio, camera edits, persistence, undo and cut isolation.\n",ncuts,v->mix.duration);
        return 0;
    }
    [win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];[NSApp run];
}}

