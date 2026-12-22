#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <chrono>
#include <iostream>
#include "shots.hpp"

using namespace std::chrono;
using Texture=id<MTLTexture>;
using Buffer=id<MTLBuffer>;
using Pipeline=id<MTLRenderPipelineState>;
using Compute=id<MTLComputePipelineState>;
using Encoder=id<MTLRenderCommandEncoder>;
using Cmd=id<MTLCommandBuffer>;
constexpr auto hdr=MTLPixelFormatRGBA16Float,dep=MTLPixelFormatDepth32Float;
constexpr int levels=7,streaks=5;
struct Geometry {
    Buffer buffer;
    int count;
    V centre,halfExtent;
    bool cutout=false;
};
static void check(NSError *err){if(err){fprintf(stderr,"%s\n",err.localizedDescription.UTF8String);if(err.code!=MTLLibraryErrorCompileWarning) exit(1);}}
struct Renderer{
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLLibrary> lib;
    id<MTLDepthStencilState> writeZ,testZ;
    Pipeline depthPipe,hullDepthPipe,rupturePipe;
    Pipeline meshPipe,shadowPipe,skyPipe,fxPipe,shieldPipe,glassPipe,ventPipe;
    Compute resolve,down,blur,finish,apertureFill,plates;
    Texture plateTex[3];
    std::map<int,int> plateIndex[4];std::ifstream raw[4];
    Texture feed,frame,z,shadow,planet,armor,alien,type,street,noise,out,sum,scratch,yardAO;
    Texture pyramid[levels],ping[levels],streak[streaks];
    Buffer readback;
    vector<Geometry> geo;
    int w,h,sm;
    int pitch;
    int outputBytes=4;
    Texture tex(int w,int h,MTLPixelFormat format,bool compute=false,bool mips=false,int depth=1,bool data=false){
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:mips];
        if(depth>1){td.textureType=MTLTextureType3D;td.depth=depth;}
        td.storageMode=data?MTLStorageModeShared:MTLStorageModePrivate;
        td.usage=MTLTextureUsageShaderRead|(data?0:(compute?MTLTextureUsageShaderWrite:MTLTextureUsageRenderTarget));
        auto t=[device newTextureWithDescriptor:td]; assert(t);return t;
    }
    Texture load(const char* path,bool mono=false,int dim=0){
        std::ifstream file(path,std::ios::binary);if(!file){fprintf(stderr,"Missing %s. Run textures.py.\n",path);exit(1);}
        int w=dim,h=dim;if(!dim){file.read((char*)&w,4);file.read((char*)&h,4);}
        int pitch=w*(mono?1:4);
        vector<unsigned char> data((size_t)pitch*h*(dim?dim:1));
        if(!file.read((char*)data.data(),data.size()))abort();
        Texture t=tex(w,h,mono?MTLPixelFormatR8Unorm:MTLPixelFormatRGBA8Unorm,false,!dim,dim,true);
        if(dim)[t replaceRegion:MTLRegionMake3D(0,0,0,w,h,dim) mipmapLevel:0 slice:0 withBytes:data.data() bytesPerRow:pitch bytesPerImage:pitch*h];
        else {
            [t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:data.data() bytesPerRow:pitch];
            auto c=[queue commandBuffer];auto bl=[c blitCommandEncoder];[bl generateMipmapsForTexture:t];[bl endEncoding];[c commit];
        }
        return t;
    }
    #include "occlusion.inc"
    #include "suitlight.inc"
    id<MTLFunction> fn(NSString* name){
        auto f=[lib newFunctionWithName:name];if(!f){NSLog(@"Shader missing %@",name);exit(1);}return f;
    }
    Pipeline raster(NSString* vs,NSString* fs,bool blend=false,bool rays=false){
        auto pd=[MTLRenderPipelineDescriptor new];pd.vertexFunction=fn(vs);if(![vs isEqualToString:@"boundGas"])pd.depthAttachmentPixelFormat=dep;
        if(!fs&&([vs isEqualToString:@"geometry"]||[vs isEqualToString:@"hullDepth"])){
            pd.colorAttachments[0].pixelFormat=hdr;
            pd.colorAttachments[0].writeMask=MTLColorWriteMaskNone;
        }
        if(fs){
            if([fs isEqualToString:@"shade"]&&portraitRays){
                auto values=[MTLFunctionConstantValues new];
                [values setConstantValue:&rays type:MTLDataTypeBool atIndex:0];
                NSError *fault=nil;
                pd.fragmentFunction=[lib newFunctionWithName:fs constantValues:values error:&fault];
                check(fault);
            }else pd.fragmentFunction=fn(fs);
            auto a=pd.colorAttachments[0];a.pixelFormat=hdr;
            if([fs isEqualToString:@"ruptureDepth"])a.writeMask=MTLColorWriteMaskNone;
            if(blend){
                a.blendingEnabled=YES;
                a.sourceRGBBlendFactor=MTLBlendFactorOne;a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
                a.sourceAlphaBlendFactor=MTLBlendFactorZero;a.destinationAlphaBlendFactor=MTLBlendFactorOne;
            }
        }
        NSError* err=nil;auto s=[device newRenderPipelineStateWithDescriptor:pd error:&err];check(err);return s;
    }
    Compute kernel(NSString* name){NSError* err=nil;auto s=[device newComputePipelineStateWithFunction:fn(name) error:&err];check(err);return s;}
    Renderer(int width,int height,int mapSize,bool highDepth=false):w(width),h(height),sm(mapSize){
        outputBytes=highDepth?8:4;
        device=MTLCreateSystemDefaultDevice();if(!device){fprintf(stderr,"GPU unavailable. Run with access to Metal.\n");exit(1);}
        queue=[device newCommandQueue];
        portraitRays=device.supportsRaytracingFromRender && !getenv("NO_SUIT_SHADOWS");
        NSMutableString* src=[NSMutableString string];
        if(portraitRays)[src appendString:@"#define SUIT_RAYS 1\n"];
        for(NSString *f in @[@"common.h",@"shoals.metal",@"shade.metal",@"effects.metal",@"discharge.metal",@"finish.metal",@"plates.metal"]){
            NSString *path=[@"production/" stringByAppendingString:f];NSError *err=nil;
            NSString *txt=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:&err];check(err);
            [src appendFormat:@"\n#line 1 \"%@\"\n%@\n",f,txt];
        }
        auto compile=[MTLCompileOptions new];compile.preserveInvariance=YES;
        NSError* err=nil;lib=[device newLibraryWithSource:src options:compile error:&err];check(err);
        auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionGreater;ds.depthWriteEnabled=YES;
        writeZ=[device newDepthStencilStateWithDescriptor:ds];
        ds.depthCompareFunction=MTLCompareFunctionGreaterEqual;ds.depthWriteEnabled=NO;testZ=[device newDepthStencilStateWithDescriptor:ds];
        depthPipe=raster(@"geometry",nil);
        hullDepthPipe=raster(@"hullDepth",nil);
        rupturePipe=raster(@"geometry",@"ruptureDepth");
        meshPipe=raster(@"geometry",@"shade");shadowPipe=raster(@"cast",nil);skyPipe=raster(@"screen",@"sky");fxPipe=raster(@"sprite",@"scatter",true);
        ventPipe=raster(@"boundGas",@"firelight",true);
         glassPipe=raster(@"geometry",@"laminate",true);
         shieldPipe=raster(@"geometry",@"ripple",true);resolve=kernel(@"resolve");down=kernel(@"reduceImage");blur=kernel(@"diffuse");finish=kernel(@"grade");
        plates=kernel(@"plateImage");apertureFill=kernel(@"irisFill");
        if(portraitRays)rayPipe=raster(@"geometry",@"shade",false,true);
        for(int j=0;j<3;j++)plateTex[j]=tex(j?960:1920,j?402:804,MTLPixelFormatR8Unorm,false,false,1,true);
        mirror=cube(mirrorSize);dummy=cube(1);mirrorZ=tex(mirrorSize,mirrorSize,dep);
        frame=tex(w,h,hdr);z=tex(w,h,dep);shadow=tex(sm,sm,dep);
        // Sum the shutter in floating point. At 100+ strata the half-float
        // increment can be smaller than the quantisation step of the
        // running total on a bright edge.
        auto accumulator=device.supports32BitFloatFiltering?MTLPixelFormatRGBA32Float:hdr;
        scratch=tex(w,h,hdr,true);sum=tex(w,h,accumulator,true);out=tex(w,h,highDepth?MTLPixelFormatRGBA16Unorm:MTLPixelFormatRGBA8Unorm,true);
        feed=tex(1440,810,MTLPixelFormatRGBA8Unorm,false,false,1,true);
        planet=load("build/planet.tex");armor=load("build/armor.tex");alien=load("build/alien.tex");type=load("build/type.tex",true);street=load("build/street.tex",true);noise=load("build/noise.vol",true,128);
        for(int i=0;i<levels;i++){
            // Hold the angular extent of the lens response at delivery
            // resolution. The first pass integrates a larger footprint
            // for 4K. All subsequent levels then use the same filters.
            int x=std::max(std::min(w,1920)>>(i+1),1),y=std::max(std::min(h,804)>>(i+1),1);
            pyramid[i]=tex(x,y,hdr,true);ping[i]=tex(x,y,hdr,true);
        }
        for(int i=0;i<streaks;i++){
            int x=std::max(std::min(w,1920)>>(i+2),1),y=std::max(std::min(h,804)>>2,1);
            streak[i]=tex(x,y,hdr,true);
        }
        pitch=(w*outputBytes+255)&~255;
        readback=[device newBufferWithLength:pitch*h options:MTLResourceStorageModeShared];
        auto models=geometry();
        // Each tier carries its own weapon housings. Reject a stale field
        // before it can let a completed fitting pierce a lit shield.
        for(auto type:{Veil::Ket,Veil::Syfon,Veil::Seraph}){
            const int hull=type==Veil::Ket?KET:type==Veil::Syfon?SYFON:SERAPH;
            const auto &field=Veil::field(type);
            for(int tier=0;tier<3;tier++){
                const auto &mesh=models[3*hull+tier];
                for(const auto& vertex:mesh.verts)if(!(field.sample(vertex.p)<0)){
                    fprintf(stderr,"Shield mismatch on %s at L%d. Check the hull with production/envelopecheck.cpp and rebake its field.\n",Veil::stem(type),tier);
                    exit(4);
                }
            }
        }
        yardAO=yardVolume(models);
        static_assert(MK_HAND==49);
        for(auto &m:models){
            int count=m.verts.size();
            int ix=int(&m-models.data());
            // Preserve the articulated phalange lengths between poses. Adjacent
            // positions in this nine-stop bank differ by less than 0.34 radian.
            if(ix/3==MK_HAND){
                for(int grip=1;grip<=8;grip++){
                    MarkVI::Armor glove("gauntlet",ix%3);
                    glove.hand(grip/8.f);
                    assert(count==glove.verts.size());
                    m.verts.insert(m.verts.end(),glove.verts.begin(),glove.verts.end());
                }
            }
            if(count)fprintf(stderr,"%s L%d %d triangles\n",m.name.c_str(),m.lod,count/3);
            V lo=W*1.e30f,hi=-lo;
            bool cutout=false;
            for(const auto& v:m.verts){
                int mat=int(v.attrib.z);
                cutout|=(mat>=30&&mat<=43)||mat==TRANSFERS;
                lo=simd_min(lo,v.p);hi=simd_max(hi,v.p);
            }
            geo.push_back({count?[device newBufferWithBytes:m.verts.data() length:sizeof(Vertex)*m.verts.size() options:MTLResourceStorageModeShared]:nil,count,(hi+lo)*.5f,(hi-lo)*.5001f+W*.0001f,cutout});
        }
    }
    Encoder pass(Cmd cmd,Texture color,Texture depth,int slice=0){
        auto pd=[MTLRenderPassDescriptor renderPassDescriptor];
        if(color){auto a=pd.colorAttachments[0];a.texture=color;a.slice=slice;a.loadAction=MTLLoadActionDontCare;a.storeAction=MTLStoreActionStore;}
        auto d=pd.depthAttachment;d.texture=depth;d.loadAction=MTLLoadActionClear;d.storeAction=MTLStoreActionStore;d.clearDepth=0;
        return [cmd renderCommandEncoderWithDescriptor:pd];
    }
    static bool inPass(const Geometry& m,const Object& o,const Globals& g,bool shadow){
        // This test only eliminates raster work. A culled hull remains in
        // flight, reflects in the visor, and casts shadows from the sun.
        V d=o.origin.xyz-(shadow?g.so.xyz:g.eye.xyz);
        V p=d+o.x.xyz*m.centre.x+o.y.xyz*m.centre.y+o.z.xyz*m.centre.z;
        auto outside=[&](V plane,float dist=0){
            V b=v(dot(plane,o.x.xyz),dot(plane,o.y.xyz),dot(plane,o.z.xyz));
            float limit=dot(simd_abs(b),m.halfExtent);
            float pad=length(plane)*(.009f+.00001f*length(d));
            return dot(plane,p)+limit+dist+pad<0;
        };
        if(shadow){
            if(outside(g.sr.xyz,1)||outside(-g.sr.xyz,1)||
               outside(g.su.xyz,1)||outside(-g.su.xyz,1))return false;
            return !(outside(g.sun.xyz*g.so.w,.5f)||outside(-g.sun.xyz*g.so.w,.5f));
        }
        V f=g.forward.xyz;
        if(outside(f))return false;
        float k=g.eye.w;
        if(outside(g.right.xyz+f*k*(1+g.right.w))||outside(-g.right.xyz+f*k*(1-g.right.w)))return false;
        if(outside(g.up.xyz+f*k*(1.f/g.aspect+g.up.w))||outside(-g.up.xyz+f*k*(1.f/g.aspect-g.up.w)))return false;
        return true;
    }
    bool receivesRays(int hull,const Object& o) const{
        if(coastalRays)return hull>=TIDAL||hull==PELICAN;
        if(orbitalRays&&orbitalObject(hull,o))return true;
        return ((hull>=MK_HELM&&hull<=MK_BOOT)||hull==MK_NECK||hull==BOMB||
                 (hull==STALWART&&o.state.w==142.f));
    }
    void objects(Encoder e,Stage& stage,Globals &g,bool shadows){
        bool rays=suitScene&&!shadows&&(g.probe>0||g.orbitalSample>0);
        bool tracing=false;
        [e setRenderPipelineState:shadows?shadowPipe:meshPipe];
        if(rays){
            [e setFragmentAccelerationStructure:suitScene atBufferIndex:3];
            for(id<MTLAccelerationStructure> p in visibleParts)
                [e useResource:p usage:MTLResourceUsageRead stages:MTLRenderStageFragment];
        }
        [e setDepthStencilState:writeZ];[e setVertexBytes:&g length:sizeof(g) atIndex:1];
        if(!shadows){
            [e setFragmentBytes:&g length:sizeof(g) atIndex:1];[e setFragmentTexture:shadow atIndex:0];
            // Keep every lamp, even in the middle of a broadside. The
            // cruiser, a fighter and the reflections on a suit can occupy
            // different parts of an orbit at the same time.
            Light dark{};
            size_t n=stage.lights.size();
            Buffer lamps=[device newBufferWithBytes:n?stage.lights.data():&dark length:sizeof(Light)*std::max(n,size_t(1)) options:MTLResourceStorageModeShared];
            [e setFragmentBuffer:lamps offset:0 atIndex:4];
            [e setFragmentTexture:armor atIndex:1];[e setFragmentTexture:alien atIndex:2];[e setFragmentTexture:type atIndex:3];[e setFragmentTexture:noise atIndex:4];[e setFragmentTexture:feed atIndex:5];[e setFragmentTexture:yardAO atIndex:6];[e setFragmentTexture:(g.probe>0?mirror:dummy) atIndex:7];[e setFragmentTexture:street atIndex:8];[e setFragmentTexture:planet atIndex:9];
        }
        // Reject hidden layers of the opaque helmet, armour and charge
        // before shading. The bridge has alpha-tested markings and must
        // continue to write its own depth in the normal pass.
        if(rays&&prepass){
            [e setRenderPipelineState:depthPipe];
            // The visible pass uses strict greater-than and writes the
            // exact depth. Leave headroom for ties and derivative quads.
            [e setDepthBias:-1024.f slopeScale:-.0625f clamp:0.f];
            Pipeline current=depthPipe;
            for(auto& a:stage.placements){
                int id=a.mesh/3;
                if(!receivesRays(id,a.obj))continue;
                bool body=orbitalRays&&orbitalObject(id,a.obj);
                bool broken=body&&intactEnd(id,a.obj);
                if(body){
                    // A torn hull is clipped in the fragment shader. Its
                    // complete, uncut mesh must never fill the depth plane
                    // over the opposite half or the open wound.
                    if(!broken&&((id==MALTA&&a.obj.state.z>0)||a.obj.hit.w>0||fabsf(a.obj.path.w)>.5))continue;
                }else if(id==STALWART||(coastalRays&&(geo[a.mesh].cutout||id==LORRY_BODY)))continue;
                Pipeline next=broken?rupturePipe:body?hullDepthPipe:depthPipe;
                if(current!=next){current=next;[e setRenderPipelineState:next];}
                if(broken)[e setFragmentBytes:&a.obj length:sizeof(Object) atIndex:2];
                auto& m=geo[a.mesh];
                if(!m.count||!inPass(m,a.obj,g,false))continue;
                if(id==MK_HAND)a.obj.z.w=m.count;
                [e setVertexBuffer:m.buffer offset:0 atIndex:0];[e setVertexBytes:&a.obj length:sizeof(Object) atIndex:2];
                [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:m.count];
            }
            [e setDepthBias:0.f slopeScale:0.f clamp:0.f];
            [e setRenderPipelineState:meshPipe];
        }
        for(int pass=0;pass<(shadows?1:2);pass++){if(pass){[e setRenderPipelineState:shieldPipe];[e setDepthStencilState:testZ];}
        for(auto &a:stage.placements){
            bool glass=a.mesh/3==PORT_GLASS||a.mesh/3==STARBOARD_GLASS;
            if((a.mesh/3==SHIELD||glass)!=bool(pass))continue;
            if(pass)[e setRenderPipelineState:glass?glassPipe:shieldPipe];
            int idx=a.mesh;
            if(idx<0||idx>=int(geo.size()))abort();
            const auto &m=geo[idx];if(!m.count||(shadows&&!a.shadow))continue;
            // Include the entire bank of articulated finger shapes in the
            // bound. Leave moving hatches, squashed cargo and extending
            // missiles to the GPU, where their deformation is evaluated.
            int hull=idx/3;
            if(hull!=ARCHER&&hull!=LORRY_BODY&&hull!=MARATHON&&hull!=STALWART&&
               hull!=CRUISER_FRAME&&hull!=FRIGATE_FRAME&&!inPass(m,a.obj,g,shadows))continue;
            if(rays&&!pass){
                bool uses=receivesRays(hull,a.obj);
                if(tracing!=uses){tracing=uses;[e setRenderPipelineState:tracing?rayPipe:meshPipe];}
            }
            if(hull==MK_HAND)a.obj.z.w=m.count;
            [e setVertexBuffer:m.buffer offset:0 atIndex:0];[e setVertexBytes:&a.obj length:sizeof(Object) atIndex:2];
            if(!shadows)[e setFragmentBytes:&a.obj length:sizeof(Object) atIndex:2];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:m.count];}
        }
    }
    // A radiance probe rides at the centre of the wearer's visor. The six
    // views use the same depth, shadows, ships and effects as the main lens.
    // Update once per output frame so the reflection is steady over the shutter.
    static constexpr int mirrorSize=384;
    Texture mirror, mirrorZ, dummy;
    Texture cube(int size){
        auto d=[MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:hdr size:size mipmapped:YES];
        d.storageMode=MTLStorageModePrivate;
        d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        Texture t=[device newTextureWithDescriptor:d];assert(t);return t;
    }
    bool lightProbe(Cmd cmd,Stage& a,Globals g){
        for(const Placement& it:a.placements)if(it.mesh/3==MK_HELM){
            V h=it.obj.origin.xyz+it.obj.x.xyz*.123f;
            if(length(h-g.eye.xyz)>144.f)return false;
            Stage scene=a;
            auto& ps=scene.placements;
            ps.erase(std::remove_if(ps.begin(),ps.end(),[&](const Placement& p){
                int i=p.mesh/3;
                return (i>=MK_HELM&&i<=MK_BOOT)||i==MK_NECK||i==SHIELD||i==DEBRIS&&length(h-p.obj.origin.xyz)>780;
            }),ps.end());
            V looks[]={X,-X,Y,-Y,Z,-Z},rights[]={-Z,Z,X,X,X,-X},ups[]={Y,Y,-Z,Z,Y,Y};
            g.eye=q(h,1);g.iw=g.ih=1.f/mirrorSize;g.aspect=1;g.probe=-1;
            for(int i=0;i<6;i++){
                g.right=q(rights[i]);g.up=q(ups[i]);g.forward=q(looks[i],g.forward.w);
                beauty(cmd,scene,g,mirror,mirrorZ,i);
            }
            auto b=[cmd blitCommandEncoder];[b generateMipmapsForTexture:mirror];[b endEncoding];
            return true;
        }
        return false;
    }
    bool hasProbe=false,prepass=true;
    void draw(Cmd cmd,Stage& stage,Globals &g,int sample){
        bool first=sample==0;
        for(auto& part:stage.placements)if(part.mesh==AIRLOCK*3){
            g.hatch=q(part.obj.origin.xyz,1);
            break;
        }
        assembleSuit(cmd,stage);
        auto e=pass(cmd,nil,shadow);objects(e,stage,g,true);[e endEncoding];
        if(first)hasProbe=lightProbe(cmd,stage,g);
        g.probe=hasProbe||coastalRays?sample+1:0;
        g.orbitalSample=orbitalRays&&suitScene?sample+1:0;
        beauty(cmd,stage,g,frame,z);
    }
    void beauty(Cmd cmd,Stage& stage,Globals &g,Texture color,Texture depth,int slice=0){
        auto e=pass(cmd,color,depth,slice);
        [e setRenderPipelineState:skyPipe];[e setDepthStencilState:testZ];[e setFragmentBytes:&g length:sizeof(g) atIndex:1];
        [e setFragmentTexture:planet atIndex:0];[e setFragmentTexture:noise atIndex:1];[e setFragmentTexture:street atIndex:2];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        objects(e,stage,g,false);
        if(!stage.effects.empty()){
            [e setRenderPipelineState:fxPipe];[e setDepthStencilState:testZ];
            Buffer b=[device newBufferWithBytes:stage.effects.data() length:stage.effects.size()*sizeof(Fx) options:MTLResourceStorageModeShared];
            [e setVertexBuffer:b offset:0 atIndex:0];[e setFragmentTexture:noise atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:stage.effects.size()];
        }
        [e endEncoding];
        // A pressure jet can wrap around several decks. Integrate those
        // volumes against the opaque depth from this exact point in the
        // shutter, including when the view is captured for a reflection.
        vector<Fx> vents;
        for(auto &f:stage.effects)if(f.params.x>=13)vents.push_back(f);
        if(vents.empty())return;
        std::stable_sort(vents.begin(),vents.end(),[&](auto &a,auto &b){
            return dot(a.a.xyz+a.b.xyz-b.a.xyz-b.b.xyz,g.forward.xyz)>0;
        });
        auto pd=[MTLRenderPassDescriptor renderPassDescriptor];
        auto c=pd.colorAttachments[0];c.texture=color;c.slice=slice;c.loadAction=MTLLoadActionLoad;c.storeAction=MTLStoreActionStore;
        auto fire=[cmd renderCommandEncoderWithDescriptor:pd];
        [fire setRenderPipelineState:ventPipe];
        Buffer jets=[device newBufferWithBytes:vents.data() length:sizeof(Fx)*vents.size() options:MTLResourceStorageModeShared];
        [fire setVertexBuffer:jets offset:0 atIndex:0];[fire setVertexBytes:&g length:sizeof(g) atIndex:1];
        [fire setFragmentBuffer:jets offset:0 atIndex:0];[fire setFragmentBytes:&g length:sizeof(g) atIndex:1];
        [fire setFragmentTexture:noise atIndex:0];[fire setFragmentTexture:depth atIndex:1];
        [fire drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:vents.size()];
        [fire endEncoding];
    }
    void run(Cmd cmd,Compute ps,Texture dest,Globals &g,Q param,std::initializer_list<Texture> src){
        auto e=[cmd computeCommandEncoder];[e setComputePipelineState:ps];
        [e setBytes:&g length:sizeof(g) atIndex:0];[e setBytes:&param length:sizeof(Q) atIndex:1];
        [e setTexture:dest atIndex:0];int n=1;for(auto t:src)[e setTexture:t atIndex:n++];
        [e dispatchThreads:MTLSizeMake(dest.width,dest.height,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        [e endEncoding];
    }
    void post(Cmd c,Globals& g){
        for(int i=0;i<levels;i++){
            run(c,down,pyramid[i],g,{float(i),float(w)/1920,0,0},{i?pyramid[i-1]:sum});
            run(c,blur,ping[i],g,{1.25f,.0f,float(i),0},{pyramid[i]});
            run(c,blur,pyramid[i],g,{0.f,.93f,float(i),0},{ping[i]});
        }
        // Horizontal line spread from the second level. Integrate
        // before decimating the horizontal dimension. No further
        // diffusion across scanlines and no gaps between source taps.
        for(int i=0;i<streaks;i++)
            run(c,blur,streak[i],g,{1,0,0,0},{i?streak[i-1]:pyramid[1]});
        run(c,finish,out,g,{}, {sum,pyramid[0],pyramid[1],pyramid[2],pyramid[3],pyramid[4],pyramid[5],pyramid[6],
            streak[0],streak[1],streak[2],streak[3],streak[4]});
        copyout(c);
    }
    void copyout(Cmd c){
        auto b=[c blitCommandEncoder];[b copyFromTexture:out sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:readback destinationOffset:0 destinationBytesPerRow:pitch destinationBytesPerImage:pitch*h];[b endEncoding];
    }
    void sourceImage(int reel,int number,Globals &g){
        auto& index=plateIndex[reel];auto& stream=raw[reel];
        if(index.empty()){
            string base="build/plates/"+std::to_string(reel);
            std::ifstream list(base+".txt");
            int f,slot=0;while(list>>f)index[f]=slot++;
            stream.open(base+".yuv",std::ios::binary);
        }
        if(!index.count(number)){
            fprintf(stderr,"Missing reel %d frame %d. Run production/plates.py.\n",reel,number);exit(1);
        }
        stream.seekg(int64_t(index[number])*1920*804*3/2);
        vector<unsigned char> data(1920*804);
        for(int i=0;i<3;i++){
            int width=i?960:1920,height=i?402:804;
            if(!stream.read((char*)data.data(),width*height))abort();
            [plateTex[i] replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:data.data() bytesPerRow:width];
        }
        Cmd c=[queue commandBuffer];
        run(c,plates,out,g,{}, {plateTex[0],plateTex[1],plateTex[2]});copyout(c);
        [c commit];[c waitUntilCompleted];
    }
    void render(int fi,int samples,int test,float shutter,FILE *target,bool native=false){
        // Native delivery samples the camera on the cinematics' clock. Keep all
        // shutter samples in the shot to which the centre of the frame belongs.
        double dt=native ? 1001./30000. : 1./25.;
        float mid=float((fi+.5)*dt);
        int cut=cutIndex(mid);
        if(!test&&reel[cut].media){
            Stage plate=film(mid,0);
            Globals p=plate.globals(w,h,0,0,{},fi);
            sourceImage(plate.sourceReel,plate.plate,p);
            if(!target)return;
            auto ptr=(unsigned char*)readback.contents;
            for(int y=0;y<h;y++)if(fwrite(ptr+y*pitch,outputBytes,w,target)!=w)exit(2);
            return;
        }
        Globals g; Rng r(fi*13803+913);
        float start=r.f(),rot=r.f(0,tau);
        // Stratify on area and distribute sectors with a golden-angle
        // spiral. Traverse the spiral in radical-inverse order so the
        // opening and closing parts of the exposure each see the pupil.
        vector<int> irisOrder;
        unsigned n=1;
        while(n<unsigned(samples))n*=2;
        for(unsigned j=0;j<n;j++){
            unsigned ix=0;
            for(unsigned bit=1;bit<n;bit*=2)ix=ix*2+bool(j&bit);
            if(ix<unsigned(samples))irisOrder.push_back(ix);
        }
        bool fillAperture=false;
        for(int j=0;j<samples;j++)@autoreleasepool{
            float sub=(j+.5f)/samples;
            float t=native?float((fi+.5+shutter*(sub-.5f))*dt):(fi+.5f+shutter*(sub-.5f))/25;
            if(!test)t=std::clamp(t,reel[cut].time+edgeMargin,reel[cut+1].time-edgeMargin);
            Stage a=film(t,test);
            float u=fmodf(.5f+j*.75487766f,1.f),v=fmodf(.5f+j*.56984029f,1.f);
            int point=irisOrder[j];
            float th=rot+point*2.39996323f,dr=sqrtf((point+.38f+.24f*start)/samples);
            UV iris=samples==1?UV{0,0}:UV{dr*cosf(th),dr*sinf(th)};
            g=a.globals(w,h,u-.5f,v-.5f,iris,fi);
            Cmd c=[queue commandBuffer];
            draw(c,a,g,j);
            float radii=samples<2?0:a.iris*w/(2.f*g.eye.w*sqrtf(samples));
            float depth=a.focus>0?a.focus:length(a.eye-a.aim);
            fillAperture|=radii>0;
            run(c,resolve,sum,g,{float(j),1.f/samples,radii,1.f/std::max(depth,.0001f)},{frame,z,noise});
            bool last=j==samples-1;
            if(last){
                if(fillAperture){
                    run(c,apertureFill,scratch,g,{1,0,0,0},{sum});
                    run(c,apertureFill,sum,g,{0,1,0,0},{scratch});
                }
                post(c,g);
            }
            [c commit];if(last||j%6==5){
                [c waitUntilCompleted];if(c.status==MTLCommandBufferStatusError){NSLog(@"GPU failure %@",c.error);exit(1);}
            }
        }
        if(!target)return;
        auto p=(unsigned char*)readback.contents;
        for(int y=0;y<h;y++)if(fwrite(p+y*pitch,outputBytes,w,target)!=w)exit(2);
    }
};
#ifndef VIEWFINDER
int main(int argc,char** argv){@autoreleasepool{
    if(argc==2&&string(argv[1])=="--plates"){
        for(int i=0;i<ncuts;i++)if(reel[i].media){
            auto& c=reel[i];
            printf("%d %d %d %d %d\n",inFrame(i),inFrame(i+1),c.media,plateFrame(c,c.time),plateFrame(c,reel[i+1].time));
        }
        return 0;
    }
    if(argc==2&&string(argv[1])=="--cuts-native"){
        for(int i=0;i<ncuts;i++)printf("%d\t%d\t%s\n",firstExposure(i),firstExposure(i+1),reel[i].slug);
        return 0;
    }
    if(argc==2&&string(argv[1])=="--cuts"){
        for(int i=0;i<ncuts;i++)printf("%d\t%d\t%s\n",inFrame(i),inFrame(i+1),reel[i].slug);
        return 0;
    }
    if(!getenv("AUTHORED_CUT"))edit.load(getenv("CAMERA_FILE")?getenv("CAMERA_FILE"):Edit::file());
    if(argc<7){fprintf(stderr,"render WIDTH HEIGHT SAMPLES TEST START_FRAME END_FRAME [STRIDE] [SHUTTER] [SHADOW] [RATE] [rgba|rgba64le] > output.rgba\n");return 1;}
    int width=atoi(argv[1]),height=atoi(argv[2]),samples=atoi(argv[3]),test=atoi(argv[4]),first=atoi(argv[5]),end=atoi(argv[6]),step=argc>7?atoi(argv[7]):1;
    float shutter=argc>8?atof(argv[8]):.53f;
    int shadow=argc>9?atoi(argv[9]):width>1600?4096:2048;
    if(width<1||height<1||samples<1||step<1||end<=first)return 1;
    bool highDepth=argc>11&&string(argv[11])=="rgba64le";
    Renderer engine(width,height,shadow,highDepth);
    if(test==-7){engine.prepass=false;test=-6;}
    auto st=steady_clock::now();
    int n=0;
    std::ifstream picks;if(test==-4||test==-5||test==-6)picks.open("build/picks.txt");
    for(int i=first;i<end;i+=step)@autoreleasepool{
        if(test==-4){
            int frame;if(!(picks>>frame))return 1;engine.render(frame,samples,0,shutter,stdout);
        }else if(test==-5||test==-6){
            // Model comparisons and exact native exposures in arbitrary order.
            int k;if(!(picks>>k))return 1;
            if(test==-5)engine.render(0,samples,k,shutter,stdout);
            else engine.render(k,samples,0,shutter,stdout,true);
        }else if(test==-2){
            if(i>=ncuts)break;
            int frame=firstExposure(i)+(firstExposure(i+1)-firstExposure(i))*47/100;
            engine.render(frame,samples,0,shutter,stdout,true);
        }else engine.render(i,samples,test,shutter,stdout,argc>10&&string(argv[10])=="30000/1001");
        n++;
        if(n==1||n%25==0||i+step>=end||test==-6){
            float elapsed=duration<double>(steady_clock::now()-st).count();
            fprintf(stderr,"frame %d / %d   %.1fs, %.2f fps\n",i,end-1,elapsed,n/elapsed);
        }
    }
}}

#endif




