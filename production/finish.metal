// Shutter accumulation and a multiscale, slightly anamorphic diffusion filter.
kernel void resolve(texture2d<float,access::read_write> dest[[texture(0)]],texture2d<float,access::read> src[[texture(1)]],
                    depth2d<float,access::read> depth[[texture(2)]],texture3d<float> cloud[[texture(3)]],constant Globals &g[[buffer(0)]],constant float4 &arg[[buffer(1)]],uint2 p[[thread_position_in_grid]]){
    float4 c=src.read(p);
    if(c.a>0.){
        // Reconstruct the local tangent plane from the least discontinuous
        // neighbours. Measure occlusion in camera space, in metres.
        float d=depth.read(p);
        int2 corner=int2(src.get_width()-1,src.get_height()-1);
        if(d>0.&&p.x>0&&p.y>0&&p.x<corner.x&&p.y<corner.y){
            float2 st=(float2(p)+.5)*float2(g.iw,g.ih)*2.-1.;
            float3 center=float3((st.x-g.right.w)*g.eye.w,(-st.y/g.aspect-g.up.w)*g.eye.w,1.);
            float pixel=2.*g.eye.w*g.iw;
            float right=depth.read(p+uint2(1,0)),left=depth.read(p-uint2(1,0));
            float bottom=depth.read(p+uint2(0,1)),top=depth.read(p-uint2(0,1));
            float x=(abs(right-d)<abs(left-d)?d-right:left-d)/d;
            float y=(abs(bottom-d)<abs(top-d)?d-bottom:top-d)/d;
            float3 N=normalize(cross(float3(pixel,0.,0.)+center*x,float3(0.,-pixel,0.)+center*y));
            float occ=0.;
            float r=clamp(.043/pixel,7.,min(97.,.041/g.iw+4.));
            float angle=6.28318*fract(52.982*fract(dot(float2(p),float2(.06711,.00583)))+arg.x*.4192);
            float2 dir=float2(cos(angle),sin(angle));
            float f=fract(arg.x*.614);
            for(int j=0;j<12;j++){
                float scale=1.35+r*sq((j+f)/12.);
                int2 delta=int2(round(dir*scale));
                dir=float2(dir.x*-.737368-dir.y*.67549,dir.x*.67549-dir.y*.737368);
                int2 point=clamp(int2(p)+delta,int2(0),corner);
                float sample=depth.read(uint2(point));
                if(sample<d*.37)continue;
                float3 v=center*(d/sample-1.)+float3(float2(delta)*float2(pixel,-pixel),0.)*d/sample;
                float len=length(v);
                float proj=dot(N,v)/max(len,.00001);
                occ+=max(.0,proj-.068)*(1.-smoothstep(.018,.122,len));
            }
            float amount=saturate(1.-.22*occ);
            c.rgb*=mix(.36+.64*amount*amount,1.,smoothstep(.12,1.1,max(c.r,max(c.g,c.b))));
        }
    }
    // Integrate the gas in front of every source, including distant
    // glowing ejecta. A flare behind the silhouette cannot mask the
    // sheets of fuel on the near side of the camera.
    if(g.furnace.x>0.){
        float3 axis=ray((float2(p)+.5)*float2(g.iw,g.ih),g);
        float metres=.24/max(.00001,depth.read(p)*dot(axis,g.forward.xyz));
        c.rgb=furnace(c.rgb,axis,metres,g,cloud);
    }
    if(g.wakeVolume.w>0.)c.rgb=discharge(c.rgb,(float2(p)+.5)*float2(g.iw,g.ih),depth.read(p),g,cloud,arg.x);
    if(g.sky.x>2.)c.rgb=coastAir(c.rgb,(float2(p)+.5)*float2(g.iw,g.ih),depth.read(p),g,cloud,arg.x);
    float4 prior=arg.x>0.?dest.read(p):float4(0.);
    // Store the projected diameter of one lens sample in the unused
    // channel. The actual defocus is already in the shutter integral.
    // Average logarithmically so a single sky tap never blooms a thin
    // foreground wire or an edge into a halo.
    float radius=arg.z*abs(depth.read(p)/.24-arg.w);
    c.a=log2(1.+min(radius,73.));
    dest.write(prior+clamp(c,0.,128.)*arg.y,p);
}
// Reconstruct the support of each sample rather than leaving discrete
// repetitions of bright lamps in the disc of confusion. Reject neighbours
// whose aperture footprints diverge across a silhouette.
kernel void irisFill(texture2d<float,access::write> dest[[texture(0)]],texture2d<float> src[[texture(1)]],
                 constant Globals &g[[buffer(0)]],constant float4 &arg[[buffer(1)]],uint2 p[[thread_position_in_grid]]){
    float2 uv=(float2(p)+.5)*float2(g.iw,g.ih);
    float4 film=src.sample(linTex,uv,level(0.));
    float stepRadius=exp2(film.a)-1.;
    if(stepRadius<.41){dest.write(film,p);return;}
    float sigma=clamp(stepRadius*.667,.24,10.);
    float2 dir=float2(g.iw,g.ih)*arg.xy;
    float3 total=film.rgb;
    float sum=1.;
    int count=min(26,int(ceil(2.7*sigma)));
    float k=-.5/(sigma*sigma);
    for(int i=1;i<=count;i++){
        float weight=exp(float(i*i)*k);
        for(int q=-1;q<=1;q+=2){
            float4 c=src.sample(linTex,uv+dir*float(q*i),level(0.));
            float fit=exp(-5.4*sq(c.a-film.a));
            float w=fit*weight;
            sum+=w;total+=w*c.rgb;
        }
    }
    dest.write(float4(mix(film.rgb,total/sum,smoothstep(.41,1.02,stepRadius)),film.a),p);
}
kernel void reduceImage(texture2d<float,access::write> dest[[texture(0)]],texture2d<float> src[[texture(1)]],constant float4 &arg[[buffer(1)]],uint2 p[[thread_position_in_grid]]){
    float2 uv=(float2(p)+.5)/float2(dest.get_width(),dest.get_height());
    float3 c;
    if(arg.x==0.&&arg.y>1.01){
        float2 ds=.25/float2(dest.get_width(),dest.get_height());
        c=.25*(src.sample(linTex,uv-ds).rgb+src.sample(linTex,uv+ds).rgb+
               src.sample(linTex,uv+ds*float2(1.,-1.)).rgb+src.sample(linTex,uv+ds*float2(-1.,1.)).rgb);
    }else c=src.sample(linTex,uv).rgb;
    if(arg.x==0){
        float v=max(c.x,max(c.y,c.z));
        c*=mix(.117,1.,smoothstep(.29,1.9,v));
    }
    dest.write(float4(c,1.),p);
}
kernel void diffuse(texture2d<float,access::write> dest[[texture(0)]],texture2d<float> src[[texture(1)]],constant float4 &arg[[buffer(1)]],uint2 p[[thread_position_in_grid]]){
    float2 d=1./float2(dest.get_width(),dest.get_height());
    float2 uv=(float2(p)+.5)*d;
    float3 sum=src.sample(linTex,uv).rgb*.227027;
    for(int i=-1;i<=1;i+=2){
        sum+=src.sample(linTex,uv+d*arg.xy*(1.384615*i)).rgb*.316216;
        sum+=src.sample(linTex,uv+d*arg.xy*(3.230769*i)).rgb*.070270;
    }
    dest.write(float4(sum,1.),p);
}
float3 display(float3 x){
    // neutral toe, bright mid-grey and a soft shoulder
    float3 y=x*(2.51*x+.03)/(x*(2.43*x+.59)+.14);
    return pow(saturate(y),float3(.454545));
}
kernel void grade(texture2d<float,access::write> dest[[texture(0)]],texture2d<float> src[[texture(1)]],
    texture2d<float> a[[texture(2)]],texture2d<float> b[[texture(3)]],texture2d<float> c[[texture(4)]],texture2d<float> d[[texture(5)]],texture2d<float> e[[texture(6)]],texture2d<float> f[[texture(7)]],texture2d<float> h[[texture(8)]],
    texture2d<float> s0[[texture(9)]],texture2d<float> s1[[texture(10)]],texture2d<float> s2[[texture(11)]],
    texture2d<float> s3[[texture(12)]],texture2d<float> s4[[texture(13)]],
    constant Globals &g[[buffer(0)]],uint2 p[[thread_position_in_grid]]){
    float2 uv=(float2(p)+.5)*float2(g.iw,g.ih);
    float2 dc=(uv-.5)*2.;
    float r=dot(dc,dc);
    float2 fringe=dc*r*.00038;
    float3 base=float3(src.sample(linTex,uv+fringe).r,src.read(p).g,src.sample(linTex,uv-fringe).b);
    float3 bloom=.041*a.sample(linTex,uv).rgb+.039*b.sample(linTex,uv).rgb+.041*c.sample(linTex,uv).rgb+.033*d.sample(linTex,uv).rgb+
        .034*e.sample(linTex,uv).rgb+.029*f.sample(linTex,uv).rgb+.026*h.sample(linTex,uv).rgb;
    // The two-sided falloff is a scale mixture of Gaussians. The
    // integrated gain matches the original blue line, including a
    // slightly cooler tail in the more distant elements.
    float3 flare=.00131*s0.sample(linTex,uv).rgb+.00157*s1.sample(linTex,uv).rgb+
        .00342*s2.sample(linTex,uv).rgb+.00569*s3.sample(linTex,uv).rgb+
        float3(.00313,.00354,.00369)*s4.sample(linTex,uv).rgb;
    // A little front-element diffusion, unsharp micro-contrast at the
    // emulsion and long, blue horizontal flare from positive highlights.
    float2 texel=float2(g.iw,g.ih);
    float2 shift=texel*float2(.72,1.);
    float3 close=(src.sample(linTex,uv-shift).rgb+src.sample(linTex,uv+shift).rgb+
        src.sample(linTex,uv+shift*float2(-1.,1.)).rgb+src.sample(linTex,uv-shift*float2(-1.,1.)).rgb)*.25;
    float3 softness=mix(base,close,.048+.112*smoothstep(.32,1.66,r));
    float3 roll=src.sample(linTex,uv+texel*float2(-2.1,1.35)).rgb+src.sample(linTex,uv-texel*float2(-2.1,1.35)).rgb;
    roll+=src.sample(linTex,uv+texel*float2(2.1,1.35)).rgb+src.sample(linTex,uv-texel*float2(2.1,1.35)).rgb;
    float3 detail=clamp(close-.25*roll,-base*.36,base*.27);
    float3 image=(softness+detail*.19+g.grade.x*(bloom+float3(.59,.81,1.64)*flare))*(1.-.197*r)*g.env.z;
    if(g.gate.z>0.){
        // Two slightly displaced ghosts of the sunlit edge through
        // the cylindrical front element as we drop to the hoist.
        float2 q=uv-float2(.284,.236);
        float ghost=exp(-sq(q.y*25.)-sq(q.x*5.8));
        ghost+=.53*exp(-sq((q.y-.194)*23.)-sq((q.x-.013)*6.));
        ghost+=.29*exp(-sq(q.y*6.)-sq(q.x*3.7));
        float3 wash=float3(.001,.015,.102)*ghost*g.gate.y;
        wash+=g.gate.y*float3(.001,.007,.014)*exp(-sq((uv.y-.398)*4.3)-sq((uv.x-.704)*3.4));
        float plate=g.gate.z;
        image+=plate*(.031*bloom+float3(.1,.37,.71)*flare)*g.env.z+wash;
        image=mix(image,max(image*float3(1.03,1.07,1.096)-.0027,0.),plate);
    }
    image+=g.grade.w*float3(.86,.94,1.2);
    float3 color=display(max(float3(0.),image-.00138));
    float y=dot(color,float3(.2126,.7152,.0722));
    color=mix(float3(y),color,1.071);
    color*=.832+.218*smoothstep(0.,.79,y);
    color+=(float3(.0019,.005,.012)*g.grade.y+g.grade.z)*(1.-y);
    float3 noise=hash33(float3(float2(p),g.env.w));
    color+=((noise.y+noise.x-1.)*(.005+.016*sqrt(saturate(y))))+.001*(noise-.5);
    dest.write(float4(saturate(color)*g.sky.w,1.),p);
}
