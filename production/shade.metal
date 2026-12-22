constant float PI_=3.14159265359;
constant float3 cold=float3(.55,.79,1.0),sol=float3(1.0,.894,.731);
constexpr sampler repeatTex(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
constexpr sampler linTex(coord::normalized,address::clamp_to_edge,filter::linear);
constexpr sampler linNoise(coord::normalized,address::repeat,filter::linear);
float sq(float x){return x*x;}
float sphere(float2 x){return dot(x,x);}
float3 hash33(float3 p){
    p=fract(p*float3(.1031,.11369,.13787));
    p+=dot(p,p.yxz+19.19);
    return fract((p.xxy+p.yxx)*p.zyx);
}
float n3(texture3d<float> volume,float3 p){return volume.sample(linNoise,p*.0078125f).r;}
float fbm(texture3d<float> vol,float3 p){
    float f=n3(vol,p)*.56;p=p*2.13+17.39;
    f+=n3(vol,p)*.255;p=p*2.02+16.73;
    f+=n3(vol,p)*.13;p=p*2.05+7.73;
    return f+n3(vol,p)*.055;
}
float3 fromLocal(constant Object &o,float3 p){return o.x.xyz*p.x+o.y.xyz*p.y+o.z.xyz*p.z;}
float4 project(float3 p,constant Globals &g){
    float3 d=p-g.eye.xyz;
    float z=dot(d,g.forward.xyz);
    return float4(dot(d,g.right.xyz)/g.eye.w+g.right.w*z,(dot(d,g.up.xyz)/g.eye.w+g.up.w*z)*g.aspect,.24,z);
}
float3 ray(float2 uv,constant Globals &g){
    float2 ab=uv*2-1;
    return normalize(g.forward.xyz+g.eye.w*((ab.x-g.right.w)*g.right.xyz+(-ab.y/g.aspect-g.up.w)*g.up.xyz));
}
vertex float4 screen(uint i[[vertex_id]]){
    return float4(i==1?3.0:-1.0,i==2?3.0:-1.0,0.,1.);
}
float3 stars(float3 d,float k,float bright,float density){
    float3 p=d*k;
    float3 h=hash33(floor(p));
    float3 f=fract(p)-.2-.6*h;
    float l=length(f)*density;
    float m=exp(-l*l*3.)+.03*exp(-l*l*.28);
    float level=pow(h.y,10.f)*bright;
    return mix(float3(.37,.55,1.),float3(1.,.84,.61),h.z)*m*level;
}
// A continuous volume along the path strewn with ejecta. The same radiance
// is sampled by the six views of the visor probe and by the camera.
float3 furnace(float3 bg,float3 d,float maxZ,constant Globals &g,texture3d<float> nz){
    if(g.furnace.x<=0.||maxZ<=.08)return bg;
    float age=g.furnace.y;
    float3 eye=g.eye.xyz;
    float t=min(66.,maxZ);
    float jitter=fract(hash33(floor(d*2018.)+float3(g.env.w*.91)).x+g.probe*.6143);
    // Resolve the backlit fuel rolling into the wound. Fine, torn sheets
    // take the colour of a hot edge while their body absorbs the far fire.
    // Concentrate the early part of the integral close to the pilot.
    constexpr int samples=42;
    int count=maxZ<2.?9:maxZ<8.?19:samples;
    float dv=1./float(count);
    float trans=1.;
    float3 sum=0.;
    float wallHeat=smoothstep(-1.96,-1.18,age)*(1.-smoothstep(1.46,3.06,age));
    for(int j=0;j<count;j++){
        float vj=(j+jitter)*dv;
        float u=t*vj*(.191+.809*vj);
        float dt=t*dv*(.191+1.618*vj);
        float3 at=eye+u*d;
        float3 p=at*float3(.017,.074,.074);
        p.x-=age*.221;
        float3 curl=float3(n3(nz,p+51.+age*.17),n3(nz,p.yzx+32.-age*.21),n3(nz,p.zxy+age*.18))-.5;
        float3 mark=p+curl*.93;
        float f=.53*n3(nz,mark)+.273*n3(nz,mark.zxy*2.43-age*.413)+
                  .123*n3(nz,mark.yzx*5.17+age*.613)+.074*n3(nz,mark*12.-age*.581);
        float dist=length(at.yz);
        float wall=smoothstep(1.33,18.,dist+curl.x*11.);
        float cell=n3(nz,p*float3(.61,1.6,1.6)+curl*.53+13.);
        float v=f+.153*wall+.122*(cell-.5);
        float den=smoothstep(.398,.772,v)*smoothstep(.49,9.6,u);
        float smoke=smoothstep(.38,.64,cell+.36*curl.z);
        float heat=smoothstep(.486,.834,v-.121*smoke);
        float3 col=mix(float3(.022,.007,.003),float3(.484,.027,.001),smoothstep(.018,.23,heat));
        col=mix(col,float3(1.,.162,.009),smoothstep(.238,.704,heat));
        col=mix(col,float3(1.,.717,.375),smoothstep(.704,.993,heat));
        float extinction=(.159+.083*smoke)*den;
        float3 radiance=extinction*col*(.079+heat*.37+sq(heat)*heat*16.1);
        if(dist<11.8&&wallHeat>0.){
            // The charge clears a sheath around the axis. The wake meets
            // fuel moving out of the carrier, curling in from all sides.
            float3 q=at*float3(.019,.648,.825);
            q+=float3(.19*age,.138*age,-.309*age)+curl.yzx*1.816;
            float billow=n3(nz,q+.96*f);
            float lace=n3(nz,q.zxy*1.964+billow*1.226-age*.21);
            float frost=n3(nz,3.16*q.yzx+lace*1.44+age*.38);
            float ribbon=(billow-.5)*.73+(lace-.5)*.38+(frost-.5)*.158;
            float boundary=dist+1.879*ribbon+4.87*(f-.5)+1.87*curl.x;
            float local=wallHeat*smoothstep(1.27,3.37,boundary)*(1.-smoothstep(4.91,11.74,dist));
            local*=.048+.952*smoothstep(.19,2.51,u);
            float threshold=.107*(cell-.39)+.078*curl.z;
            float fire=exp(-sq((ribbon-threshold-.084)*17.7));
            float base=smoothstep(threshold-.131,threshold+.129,ribbon);
            float dark=smoothstep(.39,.711,cell+.31*curl.z-.267*ribbon);
            float core=smoothstep(.362,.781,.58*lace+.42*frost+.287*ribbon);
            float3 hue=mix(float3(1.23,.117,.007),float3(1.,.64,.21),core*core);
            float dose=(1.-.953*dark)*(.16+1.15*max(0.,.56-curl.z)+.261*cell);
            extinction+=local*(.042+.446*base+.759*dark);
            radiance+=local*dose*(hue*(fire*(.522+core*8.74)+.021)+float3(.34,.019,.002)*base);
        }
        float absorb=exp(-dt*extinction);
        sum+=trans*radiance*(1.-absorb)/max(.0001,extinction);
        trans*=absorb;
        if(trans<.011)break;
    }
    float3 scene=sum+trans*bg;
    // A thin, unsteady mixing surface wraps around the axis of the jet.
    // Intersect the far wall of each cylinder analytically. A regular
    // volume step can miss these centimetre-scale flames entirely.
    float A=dot(d.yz,d.yz);
    float B=dot(eye.yz,d.yz);
    if(wallHeat>0.&&A>.00001){
        for(int j=2;j>=0;j--){
            float R=3.49+2.88*float(j);
            float radical=B*B-A*(dot(eye.yz,eye.yz)-R*R);
            if(radical<=0.)continue;
            float L=(sqrt(radical)-B)/A;
            if(L<=.22||L>maxZ)continue;
            float k=smoothstep(.22,1.45,L)*(1.-smoothstep(17.,31.,L))*smoothstep(0.,.43,sqrt(radical)/R);
            float3 at=eye+d*L;
            float3 p=at;
            // A skin of ablated fuel is swept along by the charge. The
            // wall farther out is still travelling towards the opening.
            p.x+=13.8*age-(j==0?(.717*g.charge.x):0.);
            p.yz+=float2(1.3,-.87)*age;
            float scale=j==0?1.44:j==1?.751:.499;
            float3 q=p*float3(scale,1.84,2.02)+float(j)*15.63;
            float3 w=float3(n3(nz,.43*q+age*.57),n3(nz,.319*q.zxy-1.7*age+33.),n3(nz,.54*q.yzx+72.7))-.5;
            q+=w*2.57;
            float billow=n3(nz,q);
            float curl=n3(nz,q.zxy*2.06+4.34*billow-age*1.7);
            float edge=n3(nz,q.yzx*4.1+2.81*curl+age*1.4);
            float f=.47*billow+.23*curl+.097*edge+.204*w.y+.128*w.x;
            float shadow=smoothstep(.351,.573,f);
            float fire=exp(-sq((f-.436)*20.));
            float strength=wallHeat*(1.-smoothstep(.947,2.44,age))*k*smoothstep(.07,.39,.811*w.z+.21+.14*curl);
            float3 glow=mix(float3(1.,.105,.003),float3(1.,.66,.18),smoothstep(.34,.77,billow+.4*w.y));
            scene=scene*(1.-.863*strength*shadow)+strength*(glow*fire*(.081+1.93*edge)+float3(.052,.009,.001)*shadow);
        }
    }
    return mix(bg,scene,g.furnace.x);
}
fragment float4 sky(float4 p [[position]],constant Globals &g[[buffer(1)]],texture2d<float> earth[[texture(0)]],texture3d<float> nz[[texture(1)]],texture2d<float> titles[[texture(2)]]){
    float2 uv=p.xy*float2(g.iw,g.ih);
    float3 d=ray(uv,g);
    if(g.sky.x< -2.){
        constexpr sampler sx(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
        float2 st=(uv-.5)*float2(1.,1./g.aspect);
        float2 t=st/float2(.421,.0297)+float2(.5,.818);
        float2 s=st/float2(.163,.0153)+float2(.5,-.813);
        float a=(all(t>0.)&&all(t<1.))?titles.sample(sx,(t+float2(0.,15.))/float2(2,16),level(0)).x:0.;
        float b=(all(s>0.)&&all(s<1.))?titles.sample(sx,(s+float2(1.,15.))/float2(2,16),level(0)).x:0.;
        float3 silver=float3(.537,.616,.697);
        float3 c=silver*(.976+.134*uv.y)*a+float3(.239,.32,.458)*b;
        return float4(c,0.);
    }
    if(g.sky.x>2.)return float4(monsoon(d,g,nz),0.);
    float3 l=g.sun.xyz,center=g.planet.xyz;
    if(g.orbitSun.w>0.)l=normalize(mix(l,g.orbitSun.xyz,g.orbitSun.w));
    float sa=length(cross(l,d)),cs=dot(l,d);
    float dust=fbm(nz,d*3.2);
    float neb=exp(-4.*abs(d.x*.98+d.y*.68-d.z*.59-.42+dust*.6));
    float3 c=float3(.00029,.00049,.00081)+float3(.002,.003,.006)*neb*sq(dust+.042);
    float k=clamp(g.eye.w*1.7,.095f,1.4f);
    c+=g.env.y*(stars(d,88,2.55,10./sqrt(k))+stars(d,218,.64,8./sqrt(k))+stars(d,423,.168,6./sqrt(k)));
    if(cs>0){
        float3 sunTint=float3(1.,.84,.64);
        c+=sunTint*smoothstep(0.,.25,cs)*(14.*exp(-55.*sa)+.0024/(.001+sa*sa)+90.*smoothstep(.0055,.0044,sa));
    }
    if(dot(d,center)>0.0&&g.planet.w>0.){
        float a=sin(g.planet.w);
        // Stable ray-to-sphere intersection with distant light. Compress the outer gas layers.
        float3 closest=(d*dot(d,center)-center)/a;
        float dist=length(closest),alt=dist-1;
        if(alt<.11){
            float3 n=normalize(closest-d*sqrt(max(0.f,1.-dist*dist)));
            float sun=dot(n,l),raking=dot(normalize(closest+.00001),l);
            float dusk=smoothstep(-.18,.21,raking);
            float3 limb=mix(float3(.14,.041,.012),float3(.056,.391,1.49),dusk);
            float lite=smoothstep(-.14,.13,sun);
            float horizon=pow(dist,9.f);
            float3 air=limb*(1.33*exp(-abs(alt)*227.)+.09*exp(-abs(alt)*69.))*g.env.x*(.017+.983*smoothstep(-.39,.12,raking));
            air+=float3(.51,.86,1.2)*(exp(-abs(alt+.0027)*553.)*1.45+exp(-abs(alt+.005)*124.)*.34)*dusk;
            if(alt<=0){
                float3 north=g.pole.xyz,east=g.east.xyz;
                float lc=cos(g.east.w),ls=sin(g.east.w);
                float3 zero=-center*lc-north*ls,ax=north*lc-center*ls;
                float lon=atan2(dot(n,east),dot(n,zero))+g.pole.w;
                float lat=asin(clamp(dot(n,ax),-1.f,1.f));
                float2 u=float2(.5+lon/(2.*PI_),.5-lat/PI_);
                float3 ex=normalize(cross(ax,n));
                if(dot(cross(ax,zero),east)<0)ex=-ex;
                float3 ey=normalize(ax-n*dot(n,ax));
                float2 metric=float2(.15915/max(.2,cos(lat)),-.31831);
                // Shells at two altitudes. Intersect the viewing ray and solar
                // ray separately so the clouds move and cast offset shadows.
                float mu=saturate(-dot(d,n));
                float2 viewStep=-float2(dot(d,ex),dot(d,ey))*metric*(sqrt(mu*mu+.0042)-mu);
                float2 shadowStep=float2(dot(l,ex),dot(l,ey))*metric*.0021/max(.15,sun);
                float4 albedo=earth.sample(repeatTex,u,bias(-.46f));
                float4 scatterMap=earth.sample(repeatTex,u,bias(2.36f));
                float water=smoothstep(.051,.151,albedo.b-albedo.r);
                float3 stable=float3(cos(lon)*cos(lat),sin(lat),sin(lon)*cos(lat));
                float broad=fbm(nz,stable*118.);
                float field=fbm(nz,stable*963.);
                float speck=n3(nz,stable*3241.)-.5;
                float2 extra=float2(u.x*3.7+.216,u.y*2.84-.196);
                float stratus=earth.sample(repeatTex,u+viewStep,bias(-.6f)).a;
                float cirrus=earth.sample(repeatTex,extra+viewStep*5.8,bias(-.34f)).a;
                float shadowMap=earth.sample(repeatTex,u+shadowStep,bias(.19f)).a;
                float smallShadow=earth.sample(repeatTex,extra+shadowStep*5.8,bias(.37f)).a;
                float gust=fbm(nz,stable*393.);
                float cumulus=smoothstep(.482,.81,field+(gust-.45)*.81+(broad-.54)*.57+speck*.076);
                float coverage=.085+.88*smoothstep(.20,.78,broad);
                float small=cumulus*coverage*mix(.41,.83,water);
                float clouds=stratus*(1.05+(field-.48)*1.21+speck*.52)+cirrus*.71+small;
                float opacity=smoothstep(.08,.91,clouds);
                float shade=saturate(shadowMap*1.14+smallShadow*.65+.39*small);
                float depth=1.-.76*smoothstep(.03,.86,shade);
                float3 terrain=albedo.rgb+clamp(albedo.rgb-scatterMap.rgb,-.115,.115)*.87;
                float3 base=pow(saturate(terrain),float3(2.23));
                // The warm Sahel, the Rift Valley and the ocean have different
                // reflectance. Keep the coast distinct in the atmosphere.
                float sand=smoothstep(.32,.83,albedo.r);
                base*=mix(float3(.56,.93,.88),float3(.51,.48,.43),sand);
                base+=float3(.003,.024,.026)*(1.-sand);
                float3 sea=float3(.00063,.0081,.038)+float3(.0015,.023,.092)*pow(saturate(albedo.g*2.29-.34),2.4);
                base=mix(base,sea,water)*(.8+field*.39+speck*.095);
                float specular=saturate(dot(n,normalize(l-d)));
                float spec=pow(specular,227.)*.88+pow(specular,24.)*.056;
                float3 diffuse=base*(pow(saturate(sun*.96+.036),.79)*float3(1.39,1.55,1.83)+.008*cold);
                float theta=pow(1.-mu,2.24);
                float3 atmosphere=mix(float3(.003,.027,.078),float3(.238,.69,1.51),saturate(theta*1.34+.068*horizon));
                float3 scatter=atmosphere*(.011+lite*(.15+.85*pow(saturate(sun),.41)));
                float sunset=exp(-abs(sun+.02)*23);
                float3 night=float3(.001,.0025,.005)*(.16+.65*horizon);
                float city=(1.-water)*smoothstep(.72,.98,broad+speck*.13)*pow(saturate(n3(nz,stable*4300.)),9.)*(1.-lite)*(1.-opacity);
                float3 surface=(diffuse+float3(.79,.91,1.)*water*spec*lite)*depth;
                float silver=pow(saturate(1.-shadowMap+stratus),3.);
                float3 white=float3(.81,.974,1.19)*(.32+1.69*saturate(clouds))*(.18+.55*field+.66*silver);
                white*=(.003+pow(saturate(sun+.087),.59)*1.17);
                c=mix(surface,white,opacity)*(1.-theta*.76)+scatter*(1.-shade*.17)+night;
                c+=float3(1.,.4,.09)*(.045*sunset*(horizon+.1)+city*.45);
                // The moving air column in the release lens. Use the same
                // meridians, coastlines and cloud layers as in the wide.
                // Blue skylight lifts the mountains out of the terminator
                // while the thin sunlit edge clips almost to white.
                if(g.orbitSun.w>0.){
                    float haze=saturate(.19+theta*2.16+.14*horizon);
                    float rock=dot(base,float3(.27,.66,.07));
                    float relief=clamp(dot(terrain-scatterMap.rgb,float3(.27,.66,.07)),-.23,.23);
                    float sunward=saturate(.61+.52*sun);
                    float variation=clamp(.327+1.37*rock+3.96*relief+1.12*(field-.47)+.173*speck,.08,2.17);
                    float3 ray=mix(float3(.008,.091,.289),float3(.004,.033,.17),water);
                    float3 ground=ray*variation*(.29+.92*sunward)*(.4+.6*depth);
                    ground+=float3(.002,.018,.058)*(.43+.57*sunward);
                    float plumes=clamp(clouds+.263*cumulus+.13*(gust-.43)+.16*(broad-.526)+.05*speck,0.,1.6);
                    float cloudSun=(.29+.92*sunward)*(.46+.83*silver+.72*(field-.46)+.21*speck);
                    float3 foam=float3(.83,1.39,1.9)*cloudSun*(.23+plumes*plumes*.96);
                    float ridge=saturate(3.1*rock+relief+1.41*(broad-.49));
                    ground+=float3(.019,.042,.052)*ridge*ridge;
                    float3 daylight=mix(ground,foam,smoothstep(.19,1.03,plumes));
                    daylight+=float3(.02,.12,.32)*haze*saturate(.12+2.*theta);
                    daylight+=float3(2.6,3.2,3.73)*smoothstep(.863,1.,dist)*(.41+.69*sunward);
                    c=mix(c,daylight,g.orbitSun.w);
                }
            }
            c+=air*(1.-smoothstep(.075,.11,alt));
        }
    }
    return float4(g.probe<0?furnace(c*g.sky.z,d,80.,g,nz):c*g.sky.z,0.);
}
float3 shadowCoord(float3 p,constant Globals &g){
    float3 d=p-g.so.xyz;
    return float3(dot(d,g.sr.xyz),dot(d,g.su.xyz),.5+dot(d,g.sun.xyz)*g.so.w);
}
struct Interp {float4 pos [[position, invariant]];float3 p,n,local;float4 attr;};
Vertex hatch(Vertex v,constant Object &o){
    if(o.x.w==25.&&o.state.x<0.)v.p.x=max(v.p.x,-o.state.x-.53);
    if(v.attrib.z<1000.)return v;
    float slot=floor((v.attrib.z-1000.)*.01+.001);
    v.attrib.z-=1000.+100.*slot;
    ushort open=o.lids[int(slot)];
    if(open==0)return v;
    float a=1.602*(float(open)/65535.);
    float c=cos(a),s=sin(a);
    float2 point=v.p.yz-v.attrib.xy;
    float2x2 rot=float2x2(float2(c,-s),float2(s,c));
    v.p.yz=rot*point+v.attrib.xy;
    v.n.yz=rot*v.n.yz;
    return v;
}
Vertex jointVertex(device const Vertex *src,uint i,constant Object &o){
    if(o.x.w==49.&&o.z.w>=1.){
        float bend=saturate(o.y.w)*8.;
        uint index=min(uint(bend),7u),stride=uint(o.z.w);
        Vertex a=src[i+index*stride],b=src[i+(index+1)*stride];
        a.p=mix(a.p,b.p,bend-index);
        a.n=normalize(mix(a.n,b.n,bend-index));
        return a;
    }
    if(o.x.w==80.&&o.state.x>0.){
        Vertex a=src[i];
        float fold=o.state.x;
        float dx=a.p.x+.795;
        float region=smoothstep(3.721,.531,abs(dx));
        float strain=fold*region;
        float side=sign(a.p.z);
        float wave=.16+.303*cos(7.*dx+side*1.435);
        float split=smoothstep(1.46,.22,abs(dx));
        a.p.y=max(.013,a.p.y*(1.-strain*.813)+strain*wave*.468);
        a.p.x-=strain*sign(dx)*.327;
        a.p.z+=strain*(.696+wave+split*.73)*side;
        a.n=normalize(a.n+strain*float3(wave*sign(dx),-.336,.19*side));
        return a;
    }
    return hatch(src[i],o);
}
vertex float4 cast(device const Vertex *src[[buffer(0)]],constant Globals &g[[buffer(1)]],constant Object &o[[buffer(2)]],uint i[[vertex_id]]){
    // Stencils are pigment, with no depth of their own. Never cast an opaque
    // rectangular shadow from the transparent part of the decal surface.
    float m=src[i].attrib.z;
    if((m>=30.&&m<=32.)||m==42.||m==43.||m==67.)return float4(2.,2.,2.,1.);
    float3 p=fromLocal(o,jointVertex(src,i,o).p)+o.origin.xyz;
    return float4(shadowCoord(p,g),1.);
}
// Hidden decks can be discarded before doing any ray work. The
// footprint here must never include an alpha-tested decal.
struct OpaqueDepth {float4 pos [[position,invariant]];};
vertex OpaqueDepth hullDepth(device const Vertex *src[[buffer(0)]],constant Globals &g[[buffer(1)]],constant Object &o[[buffer(2)]],uint i[[vertex_id]]) {
    float m=src[i].attrib.z;
    if((m>=30.&&m<=32.)||m==42.||m==43.||m==67.)return {float4(2.,2.,2.,1.)};
    float3 p=fromLocal(o,jointVertex(src,i,o).p)+o.origin.xyz;
    return {project(p,g)};
}
vertex Interp geometry(device const Vertex *src[[buffer(0)]],constant Globals &g[[buffer(1)]],constant Object &o[[buffer(2)]],uint i[[vertex_id]]){
    Vertex a=jointVertex(src,i,o);
    float3 p=fromLocal(o,a.p)+o.origin.xyz;
    return {project(p,g),p,fromLocal(o,a.n),a.p,a.attrib};
}
float shadowing(depth2d<float> sm,float3 p,float3 n,constant Globals &g){
    constexpr sampler samp(coord::normalized, address::clamp_to_edge,filter::linear,compare_func::greater_equal);
    float t=1.f/float(sm.get_width());
    float3 a=shadowCoord(p+n*(t*g.sr.w*2.3),g);float2 uv=a.xy*float2(.5,-.5)+.5;
    float bias=t*.086;
    float shadow=0.;
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)shadow+=sm.sample_compare(samp,uv+float2(i,j)*.59*t,a.z+bias);
    return mix(.25*shadow,1.f,smoothstep(.965,1.f,max(abs(a.x),abs(a.y))));
}
float4 triPlanar(texture2d<float> t,float3 p,float3 w){
    return t.sample(repeatTex,p.zy)*w.x+t.sample(repeatTex,p.xz)*w.y+t.sample(repeatTex,p.xy)*w.z;
}
float3 brdf(float3 n,float3 v,float3 l,float3 al,float3 f0,float r){
    float3 h=normalize(l+v);
    float nl=saturate(dot(n,l)),nv=max(.01,dot(n,v)),nh=saturate(dot(n,h));
    float a2=sq(r*r),k=r*r*.5;
    float D=a2/(PI_*sq((nh*nh)*(a2-1.)+1.));
    float3 F=f0+(1.-f0)*pow(1.-saturate(dot(h,v)),5.);
    float G=.25/((nv*(1.-k)+k)*(nl*(1.-k)+k));
    return (al*.31831+min(float3(8.),D*G*F))*nl;
}
// A cone above a real flight deck or engine picks up both the inner walls
// of the recess and the large cast shadows of the projecting armour.
float blocked(texture3d<float> atlas,float3 p,float3 normal,bool frigate){
    constexpr sampler s(coord::normalized,address::clamp_to_zero,filter::linear,mip_filter::linear);
    float3 dims=float3(704.,256.,448.);
    float3 loc=float3(.5,.5,frigate?.75:.25)+p*(frigate?1.25:.50)/dims;
    float3 u=normalize(cross(normal,abs(normal.y)<.88?float3(0,1,0):float3(1,0,0)));
    float3 v=cross(normal,u);
    float sum=0;
    for(int i=0;i<4;i++){
        float r=1.95*exp2(float(i)*1.18);
        float3 q=loc+normal*(r*.757+.73)/dims;
        float3 t=(i&1?u+v:u)*(i&1?.707:1.)*r/dims;
        float3 b=(i&1?u-v:v)*(i&1?.707:1.)*r/dims;
        float lod=float(i)*1.18+.76;
        float vis=atlas.sample(s,q+t,level(lod)).r+atlas.sample(s,q-t,level(lod)).r;
        vis+=atlas.sample(s,q+b,level(lod)).r+atlas.sample(s,q-b,level(lod)).r;
        sum+=max(0.,vis-.097)*(.52+.187*float(i));
    }
    return clamp(exp2(-sum*1.69),.18,1.);
}

#ifdef SUIT_RAYS
#include <metal_raytracing>
constant bool portrait [[function_constant(0)]];
// Return transmittance along a ray from the actual shading point. All
// acceleration structures are in the shot's local frame (not Earth space).
float visibility(raytracing::instance_acceleration_structure parts,float3 p,float3 dir,float limit,uint mask){
    using namespace raytracing;
    intersector<triangle_data,instancing> q;
    q.assume_geometry_type(geometry_type::triangle);
    q.accept_any_intersection(true);
    auto hit=q.intersect(raytracing::ray(p,dir,.00021f,limit),parts,mask);
    return hit.type==intersection_type::none?1.:0.;
}
float3 diskLight(float3 d,float cone,float2 xi){
    float3 x=normalize(cross(d,abs(d.y)<.855?float3(0,1,0):float3(1,0,0)));
    float3 y=cross(d,x);
    float phi=6.2831853*xi.x;
    return normalize(d+cone*sqrt(xi.y)*(x*cos(phi)+y*sin(phi)));
}
// Rays are evaluated in the port survey. The sun's angular radius
// gives the long shadow of an aircraft a softer edge than a parapet.
float3 seaAccess(raytracing::instance_acceleration_structure parts, float3 p, float3 n,
                 float3 v, int material, constant Globals &g, texture3d<float> nz, float2 pos){
    float2 xi=fract(hash33(float3(floor(pos),31.70)).xy+float(g.probe)*float2(.75487766,.56984029));
    float3 origin=p+n*max(.0038,length(p)*.0000013);
    float3 sun=diskLight(g.sun.xyz,.00521,xi);
    float key=dot(n,g.sun.xyz)>-.006?visibility(parts,origin,sun,16840.,4u):0.;
    float sky=1.;
    if(material!=51){
        float2 q=fract(xi+float2(.736,.232));
        float phi=2.*PI_*q.x;
        float r=2.*sqrt(q.y*(1.-q.y));
        float3 bounce=normalize(n+float3(cos(phi)*r,1.-2.*q.y,sin(phi)*r));
        float falloff=mix(6.7,89.,fract(xi.y*8.+.413));
        float access=visibility(parts,origin,bounce,falloff,4u);
        sky=.167+.833*access;
    }
    float mirror=1.;
    if(material==51||material==54||material==56||material==62||material==7){
        if(material==51){
            float pixel=2.*g.iw*g.eye.w*distance(g.eye.xyz,p);
            n=waves(p,g.forward.w,pixel,nz);
        }
        float3 vec=reflect(-v,n);
        vec=diskLight(vec,material==51?.016:.032,fract(xi+float2(.198,.771)));
        mirror=vec.y<-.03?0.:visibility(parts,origin,vec,2817.,4u);
    }
    return float3(key,sky,mirror);
}
#endif
// Use exactly the same wound to reject hidden fragments and to shade
// the visible metal. A depth-only draw of an uncut half would cover the
// real fracture line with an invisible wall.
inline float2 fracture(Interp a,constant Object &o,texture3d<float> nz){
    float3 p=a.local-o.hit.xyz;
    float3 axis=o.path.xyz;
    float3 along=p-dot(p,axis)*axis;
    float dist=length(along);
    float n=fbm(nz,a.local*.0681);
    float split=p.x+.12*p.z+(fbm(nz,a.local*.019)-.5)*143.;
    float edge=dist-o.hit.w*(.88+n*.36)+(n-.5)*43.;
    if(o.x.w==16.||o.x.w==17.){
        // The internal compartments fail to different depths. Seal any
        // geometry outside the fracture, beyond the damaged outer skin.
        float width=o.x.w==16.?59.:143.;
        if(abs(p.x)>width*1.21)discard_fragment();
        float coarse=fbm(nz,a.local*float3(.041,.094,.036)+17.32);
        float deck=fbm(nz,float3(a.local.x*.053,floor(a.local.y*.23)*6.1,a.local.z*.039));
        edge=dist-o.hit.w*(.37+.87*n)+(n-.5)*width*.27+(coarse-.5)*width*.36;
        edge+=(deck-.46)*width*.72;
        if(dist<.68*width && deck<.296)discard_fragment();
        split+=(deck-.46)*width*.58;
    }
    if(abs(o.path.w)>.5){
        if(split*o.path.w<0.)discard_fragment();
        edge=min(edge,abs(split)+n*6.);
    }
    if(edge<0.)discard_fragment();
    return float2(edge,n);
}
fragment void ruptureDepth(Interp a[[stage_in]],constant Object &o[[buffer(2)]],texture3d<float> nz[[texture(4)]]){
    float m=a.attr.z;
    if((m>=30.&&m<=32.)||m==42.||m==43.||m==67.)discard_fragment();
    fracture(a,o,nz);
}
fragment float4 shade(Interp a[[stage_in]],constant Globals &g[[buffer(1)]],constant Object &o[[buffer(2)]],depth2d<float> sm[[texture(0)]],texture2d<float> arm[[texture(1)]],texture2d<float> organic[[texture(2)]],texture2d<float> letters[[texture(3)]],texture3d<float> nz[[texture(4)]],texture2d<float> feed[[texture(5)]],texture3d<float> hulls[[texture(6)]],texturecube<float> panorama[[texture(7)]],texture2d<float> signs[[texture(8)]],device const Light *lamps[[buffer(4)]]
#ifdef SUIT_RAYS
    ,raytracing::instance_acceleration_structure parts [[buffer(3),function_constant(portrait)]]
#endif
){
    float3 coast=float3(-1.,1.,1.);
#ifdef SUIT_RAYS
    if(portrait&&g.sky.x>2.&&g.probe>0){
        float3 incident=normalize(g.eye.xyz-a.p);
        float3 N=normalize(a.n);
        if(dot(N,incident)<0.)N=-N;
        coast=seaAccess(parts,a.p,N,incident,int(a.attr.z+.5),g,nz,a.pos.xy);
    }
#endif
    if(a.attr.z>=51.&&a.attr.z<68.)return float4(waterfront(a.p,a.local,a.n,a.attr,g,sm,nz,signs,coast,lamps),1.);
    float3 damageGlow=0.;
    float burn=0.;
    if(o.x.w==19.&&o.state.z>0.&&a.local.y>7.){
        float2 loc=a.local.xz-float2(-110.,350.);
        if(dot(loc,loc)<440.){
            float age=o.state.z;
            // Same angular feed as Grapple::angle. Loc is station XZ,
            // opposite the travelling head's YZ on the approach to Malta.
            float u=saturate((age-.196)/(2.635-.196));
            float travel=1.024*(.81*u+.19*u*u*(3.-2.*u));
            float unroll=fract((atan2(-loc.y,-loc.x)-.247)*(3./(2.*PI_)));
            float elapsed=travel-unroll;
            float hotArc=smoothstep(-.022,.006,elapsed)*smoothstep(.146,.242,age);
            float grain=fbm(nz,a.local*2.59);
            float edge=length(loc)-5.16+(grain-.5)*.531;
            float heat=exp(-abs(edge)*3.19);
            float part=age-2.635;
            // Brief incandescent spall at breakthrough, followed by a
            // retreating, ragged lip. Keep the cup lit through contact.
            float eaten=part*(32.+9.*grain)-min(-edge,5.5);
            if(edge<0.&&part>0.&&eaten>0.)discard_fragment();
            float fresh=exp(-max(0.,elapsed)*6.31);
            float quenched=exp(-max(0.,age-2.635)*.386);
            float splatter=fbm(nz,a.local*.951+grain*.316);
            burn=hotArc*(1.-smoothstep(.047,2.1+splatter*5.3,edge));
            float amber=pow(1.86*grain,3.)*heat*hotArc;
            if(age>.146 && age<2.84){
                // Shortest distance to any part of the three tracks cut so far.
                // Include the round end of the preceding electrode's travel.
                // Only the lip heats. Leave the metal in the middle untouched.
                float ahead=10.80708*min(max(0.,-elapsed),1.-unroll);
                float d=length(float2(edge,ahead));
                float initial=smoothstep(.146,.242,age);
                float haze=1.-smoothstep(.09,1.26+splatter*1.41,d);
                float scorch=haze*initial*(.66+.34*smoothstep(.21,.72,grain));
                // Discolouration spreads in from the line of the cut.
                // The remaining web darkens as it loses its temper.
                float halo=(1.-smoothstep(.25,4.93+splatter*1.48,d))*initial;
                float transfer=smoothstep(.26,2.52,age);
                float oxide=saturate(.79*halo+.57*transfer*(1.-smoothstep(-.77,1.72,edge)));
                scorch=max(scorch,oxide*(.81+grain*.29));
                float oldRim=smoothstep(2.52,2.84,age);
                burn=mix(scorch,burn,oldRim);
                float lip=initial*exp(-d*3.19);
                amber=mix(pow(1.86*grain,3.)*lip,amber,oldRim);
                // Avoid a radial brightness step at each electrode's start point.
                float pastEnd=1.-unroll;
                float startWeight=(1.-smoothstep(.0,.063,pastEnd))*(1.-oldRim)*(1.-smoothstep(.91,1.024,travel));
                fresh=mix(fresh,exp(-travel*6.31),startWeight);
            }
            damageGlow=(float3(5.76,.71,.043)*(.052+quenched*(.81+fresh*2.031))+
                     float3(4.91,3.24,1.87)*fresh*fresh*quenched)*amber;
            damageGlow+=float3(.94,.119,.011)*burn*quenched*pow(max(0.,splatter*1.19),6.);
            if(edge<0.&&part>-.086)damageGlow+=float3(6.4,1.819,.332)*exp(-abs(eaten)*1.84)*(.32+grain*1.35);
        }
    }
    // Localized penetrating damage on a ship that can still manoeuvre.
    // The blackened scar stays locked to the moving panel after the hot edge fades.
    if(o.hit.w<0. && o.state.z>=0.){
        float3 ripple=(a.local-o.hit.xyz)/(-o.hit.w);
        float d=dot(ripple,ripple);
        if(d<3.){
            float spall=fbm(nz,a.local*.124);
            float edge=sqrt(d)+.57*(spall-.5);
            float fresh=smoothstep(0.,.33,o.state.z);
            float hot=exp(-o.state.z*.188)*(.76+.24*sin(17.*o.state.z+spall*23.));
            burn=fresh*(1.-smoothstep(.34,1.43,edge));
            damageGlow=float3(3.61,.52,.052)*hot*burn*(.14+.86*smoothstep(.42,.73,spall))*
                  (.16+1.4*exp(-abs(edge-.459)*9.1));
        }
    }
    if((o.x.w==2.||o.x.w==39.)&&o.seams[0].w>0.){
        float3 p=a.local-o.hit.xyz;
        float u=dot(p,o.path.xyz);
        float distance=length(p-u*o.path.xyz);
        if(o.x.w==39.&&(u>462.||distance>248.))discard_fragment();
        // Reserve the drive chamber before cutting the approach channel.
        // Its bulkhead sits 399 m into the hull, with a 128 m radius and
        // 113 m half height. Nothing in the structural frame may cross it.
        if(o.hit.w>0.&&sq(u-399.)+sq(distance)<sq(176.))discard_fragment();
        if(distance<272.&&u<527.&&u> -233.){
            float n=fbm(nz,a.local*.034);
            float splinters=fbm(nz,a.local*.229+float3(19.,2.,0.));
            float edge=1e3;
            for(int i=0;i<4;i++){
                float4 site=o.seams[i];
                if(site.w>0.)edge=min(edge,length(a.local-site.xyz)-site.w*(.76+.43*splinters));
            }
            float radius=o.hit.w;
            if(radius>0.){
                float joints=fbm(nz,float3(floor(a.local.x/8.),floor(a.local.y*.169),a.local.z*.044));
                float r=radius*(1.08+.46*(n-.5)+.19*(joints-.5)+.13*(splinters-.5));
                r*=1.-.43*smoothstep(0.,425.,u);
                if(o.x.w==39.)r*=.86+.27*(joints-.5);
                edge=min(edge,max(distance-r,u-461.));
            }
            if(edge<0.)discard_fragment();
            float heat=exp(-edge*.19)*exp(-max(0.,o.state.z)*.46);
            burn=exp(-edge*.033);
            damageGlow=float3(6.8,1.46,.127)*heat*pow(max(.01,1.82*splinters),3.);
            damageGlow+=float3(.87,.098,.013)*burn*pow(max(.01,n*1.91),6.)*exp(-max(0.,o.state.z)*.28);
        }
    }else if(o.hit.w>0.){
        float2 field=fracture(a,o,nz);
        float edge=field.x,n=field.y;
        float heat=exp(-edge/(3.+o.hit.w*.038));
        if(o.x.w==3.||o.x.w==4.||o.x.w==24.)heat*=.29+.91*smoothstep(.4,.78,n);
        burn=exp(-edge/(15.+o.hit.w*.14));
        damageGlow=float3(5.,.86,.035)*heat*pow(n*1.8,3.)*exp(-o.state.z*.76);
        damageGlow+=float3(.98,.069,.012)*burn*pow(n*1.7,6.)*exp(-o.state.z*.36);
    }
    if((o.x.w==3.||o.x.w==4.||o.x.w==24.)&&o.seams[0].w>0.){
        // Scattered tungsten burns orange only briefly. Blisters and
        // scorched paint stay on the same plate as the hull rolls away.
        for(int i=0;i<4;i++){
            float4 scar=o.seams[i];
            if(scar.w<=0.)break;
            float scale=o.x.w==3.?14.7:24.6;
            float dist=distance(a.local,scar.xyz)/scale;
            if(dist>2.2)continue;
            float slag=fbm(nz,a.local*.292),blister=fbm(nz,a.local*.918);
            float edge=dist+.79*(slag-.5)+.22*(blister-.5);
            float heat=exp(-.412*scar.w);
            float depth=(1.-smoothstep(.12,1.58,edge))*smoothstep(0.,.283,scar.w);
            float core=1.37*exp(-abs(edge-.43)*9.63)+pow(1.64*slag,5.)*.311;
            burn=max(burn,depth*.883);
            damageGlow+=float3(2.77,.336,.051)*heat*depth*core;
        }
    }
    if(o.x.w==2. && o.state.w== -714.){
        // The hull geometry actually parts at these webs. Let the light
        // leak out through thinner panels before each one tears away.
        float age=o.state.x;
        float3 p=a.local;
        float x=p.x+.105*p.z-.073*p.y+42.*sin(.0121*p.z+.014*p.y)+26.*cos(.0411*p.y-.008*p.z);
        float y=p.y-34.+26.7*sin(.0131*p.z-.017*p.x);
        float z=p.z-28.*cos(.0164*p.x+.021*p.y);
        float edge=min(min(abs(x+1414.),abs(x+804.)),abs(x+217.));
        if(x> -1414. && x< -217.)edge=min(edge,min(abs(y),abs(z)));
        if(edge<321.){
            float cells=fbm(nz,float3(p.x*.012,floor(p.y*.12)*1.813,p.z*.022));
            float grain=fbm(nz,p*.104+cells*.674);
            float spread=age-.354*length((p+float3(627,318,-158))*float3(.00116,.0031,.00163));
            float wire=max(.001,edge+62.*(cells-.43)+16.*(grain-.416));
            float heat=smoothstep(.13,2.171,spread)*exp(-.193*max(0.,age-3.19));
            float rim=exp(-wire*.142)*smoothstep(.39,.78,grain)*smoothstep(.25,.559,cells);
            float melt=exp(-wire*.02)*pow(max(.002,cells*1.47),7.)*pow(max(.001,grain),2.2);
            float r=clamp((heat-.11)*1.81,0.,1.);
            damageGlow+=heat*float3(2.32,.81,.312)*rim+float3(3.61,.883,.313)*melt*heat;
            burn=max(burn,saturate(r*(.38*rim+exp(-wire*.00481))));
        }
    }
    if(o.x.w>=30.&&o.x.w<39.){
        int piece=int(o.x.w-30.);
        float3 local=a.local;
        float u=local.y-23.*sin(local.x*.051)-17.*cos(local.z*.072);
        float split=piece==0?u-318.:piece==1?min(318.-u,u-104.):piece==2?-274.-u:piece==3?min(u+274.,-96.-u):length(local)-134.;
        float age=o.state.z;
        float grain=fbm(nz,local*.116+float3(0.,age*.034,0.));
        float cut=abs(split)*(.61+.9*grain);
        float heat=exp(-cut*.048);
        damageGlow+=float3(2.6,.374,.026)*heat*pow(max(.01,grain*1.78),5.)*exp(-.121*age);
        burn=max(burn,.91*exp(-cut*.019));
    }
    if(o.state.w==-8){
        float L=fbm(nz,a.local*.46);
        float tiers=step(.78,fract(a.local.y*.2+L*.17));
        damageGlow*=.16+.26*L+.37*tiers;
        damageGlow+=float3(1.,.24,.038)*(.021+.26*tiers)*pow(L*1.9,4.)*burn*exp(-.1*o.state.z);
        if(o.x.w==16.||o.x.w==17.){
            float3 tint=mix(float3(.51,.046,.009),float3(1.97,.66,.17),smoothstep(.42,.69,L));
            float lit=fbm(nz,a.local*.041+float3(0.,0.,g.forward.w*.27));
            float hot=smoothstep(.409,.64,lit);
            float wire=smoothstep(.53,.75,L);
            damageGlow*=.097+.43*hot;
            damageGlow+=tint*(.005+.45*tiers)*(.16+1.23*wire)*hot;
            damageGlow+=float3(.036,.049,.066)*(.25+.72*L);
        }
        burn*=.41;
    }
    int m=int(a.attr.z+.5);
    bool casing=m==73;
    if(casing)m=0;
    if(m==33){
        float2 uv=a.attr.xy;
        float time=g.forward.w,t=floor(time*25.);
        if(o.state.w>170.){
            float2 ab=uv-float2(.52,.49);
            float2 q=ab*float2(1.7778,1);
            float r=length(q);
            float x=step(fract(r*8.),.023)+step(abs(q.y),.0009)+step(abs(q.x),.001);
            x+=.11*step(fract(atan2(q.x,q.y)*8.),.056);
            x+=.21*step(fract((uv.x-uv.y*.04)*79.),.05);
            x+=.91*step(fract(uv.y*54.),.044)*step(.83,uv.x);
            return float4((.028+.18*x)*float3(.18,.59,1.),1.);
        }
        float flicker=hash33(float3(113.2,t,81.)).y;
        float h=fract(uv.y+.53-time*.14);
        float sweep=exp(-sq((h-.49)*29.));
        float sync=hash33(float3(t,41.,floor(uv.y*87.))).x;
        uv.x+=(sync-.5)*(.00054+.005*sweep);
        float3 col=feed.sample(linTex,uv).rgb;
        float texel=length(float2(dfdx(uv.y),dfdy(uv.y)));
        float scan=.84+.16*cos(uv.y*1369.73)*saturate(1.-texel*307.);
        float3 rgb=pow(col,float3(1.95))*(1.11+.041*flicker+.16*sweep)*scan;
        float3 edge=normalize(a.p-g.eye.xyz);
        rgb+=float3(.12,.31,.56)*(.017+.048*sweep+.07*pow(1.-abs(dot(edge,a.n)),1.5));
        float staticNoise=hash33(float3(floor(uv*float2(720,405)),t)).x;
        rgb+=float3(.51,.9,1.13)*(staticNoise-.5)*(.018+sweep*.042);
        return float4(max(0.,rgb),1.);
    }
    if(o.state.w<0 && m>=30 && m<=31 && a.attr.y>.0625)discard_fragment();
    float value=a.attr.w;
    float3 v=normalize(g.eye.xyz-a.p),l=g.sun.xyz;
    float3 n=normalize(a.n);if(dot(n,v)<0)n=-n;
    float3 p=a.local*(o.state.w==-709.f?.24f:1.f);
    float3 weights=pow(abs(normalize(cross(dfdx(p),dfdy(p)))),float3(6.f));
    weights/=max(.0001,weights.x+weights.y+weights.z);
    bool covenant=m>=10&&m<20;
    int hull=int(o.x.w+.5);
    // The pressure room has a collimated key coming through the slit.
    // Cairo's exterior stays in the same sunlight as Earth. Rotating
    // its shadow rays with the interior key sweeps a hard umbra across
    // the fairing and the next wing as the lens clears the sill.
    if(hull==0&&g.orbitSun.w>0.)
        l=normalize(mix(l,g.orbitSun.xyz,g.orbitSun.w));
    bool suit=(hull>=44&&hull<=53)||hull==57;
    float3 actual=normalize(cross(dfdx(a.p),dfdy(a.p)));
    if(dot(actual,v)<0.)actual=-actual;
    float3 origin=a.p+actual*.00041+n*.00018;
    float reflectionAccess=1.,roomAccess=1.;
#ifdef SUIT_RAYS
    bool bridge=hull==3&&o.state.w==142.&&distance(a.local,float3(24.,48.36,1.56))<6.33;
    bool castHere=portrait&&g.probe>0&&(suit||hull==9||bridge);
    // The launch unit has a real opening, so cast the same moving door
    // shadows across the figures and their reflected light as the deck.
    float clearance=g.hatch.w>0.?length(a.p-g.hatch.xyz):1e5;
    float portWeight=g.hatch.w*(1.-smoothstep(15.,24.,clearance));
    bool release=castHere&&(suit||hull==9)&&portWeight>.0001;
    float2 xi=fract(hash33(float3(floor(a.pos.xy),19.78)).xy+float(g.probe)*float2(.75487766,.56984029));
    if(castHere){
        float3 bounce=normalize(n+float3(cos(2.*PI_*xi.x)*sqrt(1.-sq(1.-2.*xi.y)),1.-2.*xi.y,
            sin(2.*PI_*xi.x)*sqrt(1.-sq(1.-2.*xi.y))));
        roomAccess=(bridge?.114:.23)+(bridge?.886:.77)*visibility(parts,origin,bounce,bridge?.77:.18,3u);
        if(release)roomAccess*=1.-portWeight*.74*(1.-visibility(parts,origin,bounce,2.391,16u));
        float3 glance=diskLight(reflect(-v,n),m==46?.035:.231,fract(xi+float2(.22,.78)));
        if(suit)reflectionAccess=.15+.85*visibility(parts,origin,glance,.75,1u);
    }
#endif
    bool carrier=hull==2||hull==39;
    bool capital=carrier||hull==1||hull==15;
    bool human=hull==0||hull==3||hull==4||hull==19||hull==24||(hull>=27&&hull<=38);
    bool small=o.state.w==-709.f;
    bool d77=hull==11||(hull>=86&&hull<=89)||(hull>=91&&hull<=93);
    bool warship=hull==3||hull==4||hull==24;
    float shelter=1.;
    if(warship && m<20 && o.hit.w<=0.){
        float3 basisNormal=normalize(float3(dot(n,o.x.xyz),dot(n,o.y.xyz),dot(n,o.z.xyz)));
        shelter=blocked(hulls,a.local,basisNormal,hull==3);
    }
    if(hull==5||d77)p=a.local*(hull==5?5.4:10.7);
    if(hull>=81&&hull<=85)p=a.local*8.64;
    if(hull==77||hull==78||hull==79||hull==80)p=a.local*28.;
    if(hull==13)p=a.local*12.;
    if(hull==14)p=a.local*19.74;
    bool boarding=hull==6||(hull==21&&small)||(hull>=96&&hull<=99);
    if(boarding)p=a.local*10.74;
    if(hull==9||hull==22||hull==23)p=a.local*33.;
    if(hull==9&&m>=10&&m<20)p=a.local*82.;
    bool berth=hull>=41&&hull<=43;
    bool closeBay=berth&&g.hatch.w>0.;
    if(berth)p=a.local*5.39;
    float3 base=float3(.21,.225,.205),f0=float3(.09,.091,.093),emit=0.;
    float rough=.49;
    switch(m){
        case 1:base=float3(.52,.53,.485);break;
        case 2:base=float3(.076,.088,.096);break;
        case 3:base=float3(.021,.026,.032);rough=.64;break;
        case 4:base=float3(.134,.136,.131);rough=.33;f0=.18;break;
        case 5:base=float3(.33,.062,.039);break;
        case 6:base=float3(.62,.29,.052);break;
        case 7:base=float3(.008,.037,.056);rough=.14;f0=.23;
            if(hull==85){
                float2 uv=a.local.yz;
                float charge=o.state.x, r=length(uv);
                float a0=atan2(uv.y,uv.x), filaments=13.*a0+r*7.+3.*sin(a0*3.+g.forward.w*3.)-g.forward.w*11.;
                float corona=pow(.5+.5*cos(filaments),7.)*smoothstep(.086,.57,r);
                float alive=fbm(nz,a.local*2.1+float3(0.,g.forward.w*.73,g.forward.w*.41));
                float heat=charge*(.13+pow(saturate(alive),2.)*1.141+(.42+alive)*corona);
                float core=exp(-r*r*(2.427-1.77*charge));
                emit=float3(.038,1.,.796)*(.11+alive*.031+heat*1.7)*(1.+core*2.);
                emit+=float3(.43,1.,.921)*charge*charge*core*(4.+corona*3.);
            }
            break;
        case 8:base=float3(.025,.044,.081);rough=.35;f0=.23;break;
        case 10:case 11:case 12:case 13:case 14:{
            float f=1.-saturate(dot(v,n));
            base=m==10?float3(.108,.061,.174):m==11?float3(.30,.221,.36):m==12?float3(.075,.033,.112):m==13?float3(.016,.012,.032):float3(.224,.167,.31);
            f0=mix(float3(.158,.122,.215),float3(.16,.33,.48),smoothstep(.09,.9,f));
            rough=m==13?.5:.31;
            if(m==13)f0*=.23;
            if(capital){
                // The cast shell reads almost silver in sunlight. The cool start
                // to the Fresnel curve keeps a violet sheen at the limb.
                float3 alloy=m==10?float3(.178,.171,.222):m==11?float3(.312,.311,.349):m==12?float3(.115,.116,.164):m==13?float3(.0091,.0087,.016):float3(.244,.237,.270);
                base=mix(base,alloy,m==13?1.:carrier?.94:.61);
                f0=mix(float3(.148,.158,.195),float3(.212,.276,.41),f*f);
                rough=m==13?.55:.378;
                if(m==13)f0*=.104;
            }
            if(hull>=81&&hull<=85){
                base*=float3(1.143,1.324,1.107);
                base=mix(base,float3(.267,.292,.327),m==11?.731:m==10?.329:.023);
                f0=mix(f0,float3(.112,.157,.167),m==13?.043:.451);
            }
            if(boarding){
                base=m==10?float3(.125,.092,.213):m==11?float3(.262,.226,.367):
                     m==12?float3(.057,.046,.111):m==13?float3(.013,.017,.034):float3(.177,.154,.256);
                float3 faceTint=m==13?float3(.082,.086,.119):float3(.172,.156,.221);
                f0=mix(faceTint,float3(.29,.376,.461),f*f*(m==13?.41:1.));
                rough=m==13?.411:.288;
            }
            break;
        }
        case 36:case 37:case 74:case 75:{
            // All the cells and abrasion live in charge space. The grating
            // cannot jump projections when the camera rolls past the nose.
            float3 pos=a.local;
            float3 localN=abs(normalize(float3(dot(n,o.x.xyz),dot(n,o.y.xyz),dot(n,o.z.xyz))));
            float3 w=pow(localN,float3(6.));
            w/=w.x+w.y+w.z+.00001;
            float fine=fbm(nz,pos*159.);
            float glaze=fbm(nz,pos*8.93+4.);
            float burr=fbm(nz,pos*float3(21.,77.,231.));
            float rim=pow(1.-saturate(dot(n,v)),3.);
            float polish=smoothstep(.43,.719,.71*burr+.29*fine);
            float scrape=fbm(nz,float3((pos.x+pos.z*.13)*17.,(pos.x*.17+pos.y*.71+pos.z)*642.,pos.y*52.));
            float scratches=smoothstep(.652,.776,scrape*.77+.23*fine);
            float relief=.038*fine+.102*glaze-.064*scratches;
            if(m==36){
                float grille=0.,vein=0.,cap=0.;
                for(int i=0;i<3;i++){
                    float2 tile=i==0?pos.zy:i==1?pos.xz:pos.xy;
                    float2 z=tile*(i==0?18.6:20.1);
                    float2 interval=float2(1.732051,1.);
                    float2 h1=fract(z/interval)*interval-.5*interval;
                    float2 h2=fract(z/interval+.5)*interval-.5*interval;
                    float2 h=abs(dot(h1,h1)<dot(h2,h2)?h1:h2);
                    float edge=max(h.y,dot(h,float2(.866,.5)));
                    float coverage=1.-smoothstep(.36,1.04,length(fwidth(z)));
                    grille+=w[i]*mix(.119,smoothstep(.409,.488,edge),coverage);
                    float2 u=abs(tile);
                    float distance=abs(u.x-.362-abs(u.y-.291)*.681);
                    float seam=min(distance,abs(distance-.0471));
                    seam=min(seam,abs(distance-.0214));
                    seam=min(seam,abs(abs(tile.x+.346*sign(tile.y))-.381-abs(u.y-.27)*.75));
                    vein+=w[i]*(1.-smoothstep(.0038,.0139,seam))*(1.-smoothstep(.53,.644,u.y));
                    float2 p=abs(tile-float2(.284,.079));
                    float octagon=max(max(p.x,p.y),dot(p,float2(.728)));
                    cap+=w[i]*((1.-smoothstep(.002,.012,abs(octagon-.176)))+
                           .42*(1.-smoothstep(.002,.005,abs(octagon-.189))));
                }
                float paint=saturate(vein*.961+cap*1.52);
                float cast=.78+.49*fine+.38*(glaze-.5);
                float3 violet=mix(float3(.055,.034,.123),float3(.164,.144,.263),glaze*.719+rim*.28);
                base=violet*cast*(1.-.368*grille);
                base+=float3(.217,.209,.253)*paint*(.412+1.091*polish);
                base+=float3(.048,.041,.066)*polish*grille;
                f0=mix(float3(.166,.138,.237),float3(.311,.342,.414),rim+polish*.083);
                f0*=1.-.463*grille+.421*paint;
                rough=.323+.147*(fine-.5)+.112*grille-.081*polish;
                relief+=.126*paint-.271*grille+.073*scrape;
            }else if(m==37){
                // Cool cast metal, with hotter highlights only on the
                // handled slopes of the switch and the lips of the slits.
                float scuff=pow(saturate((fine+glaze+burr)*.431),5.);
                base=float3(.067,.079,.102)*(.44+.713*fine+.32*burr)+scuff*float3(.129,.132,.16);
                f0=mix(float3(.12,.137,.179),float3(.269,.27,.338),polish*.764+rim*.19);
                rough=.339+.153*(glaze-.54)+.09*(fine-.56)-.072*polish;
                // The upper ring is burnished around the apertures, while
                // the underside and the folded tabs are less reflective.
                float2 sec=float2(max(0.,abs(pos.x)-.967),pos.z);
                float bore=length(sec);
                float bright=smoothstep(.412,.705,pos.y);
                float apron=smoothstep(.547,.613,bore)*(1.-smoothstep(.795,.852,bore));
                float mirror=hull==22?.81:.51*bright+.73*apron;
                base+=mirror*float3(.043,.049,.063)*(.28+1.31*burr);
                f0+=.094*mirror*(.43+scrape);
                rough-=.034*mirror;
                float grooving=fbm(nz,float3(bore*518.,pos.y*17.,7.21));
                float corrosion=.562*glaze+.211*grooving+.227*scrape;
                float edge=1.-smoothstep(.0006,.0039,min(abs(bore-.635),abs(bore-.808)));
                base+=.153*(.086+.713*polish)*edge;
                base*=.67+.739*corrosion;
                relief+=.186*edge+.047*grooving+.071*corrosion;
                if(hull==22){
                    float2 p=pos.xz;
                    float r=length(p);
                    float u=abs(fract(atan2(p.y,p.x)*.4774648+.5)-.5);
                    float path=abs(u-.078-.248*saturate((r-.184)*20.));
                    float fillet=1.-smoothstep(.001,.0037,abs(r-.222));
                    float trim=max(1.-smoothstep(.004,.009,path),fillet*step(u,.214));
                    base+=.055*trim;
                    emit=float3(2.75,.008,.011)*o.state.x*trim;
                }
            }else{
                base=(m==75?float3(.251,.289,.354):float3(.086,.076,.149))*(.64+.687*fine);
                f0=m==75?float3(.631,.658,.716):float3(.291,.282,.39);
                rough=(m==75?.167:.237)+.14*(burr-.49);
                if(m==75)emit=float3(.097,.139,.193)*rim;
            }
            float3 u=fromLocal(o,dfdx(pos)),y=fromLocal(o,dfdy(pos));
            float3 aa=cross(y,n),bb=cross(n,u);
            float det=dot(aa,u);
            float3 slope=(aa*dfdx(relief)+bb*dfdy(relief))*.00129*sign(det)/max(.000000035,abs(det));
            n=normalize(n-clamp(slope,-.104,.104));
            base+=float3(.13,.131,.162)*scratches;
            rough=clamp(rough+.068*(scrape-.56)-.024*scratches,.122,.62);
            break;
        }
        case 77:case 78:case 79:case 80:case 81:{
            // Brushed pressings. The bright rims round the tie-down sockets
            // pick up direct sun while the recesses remain unlit.
            float3 pos=a.local;
            float3 q=pos*float3(71.,79.,51.);
            float d=fbm(nz,pos*float3(1.41,1.97,1.31));
            float patina=fbm(nz,q*.29+.61);
            float stain=fbm(nz,q*.087+8.13);
            float grain=fbm(nz,q*2.019);
            float brush=fbm(nz,q*float3(.13,3.31,.89)+7.39);
            float scratch=n3(nz,float3(7.376*pos.x,536.3*(pos.y+.161*pos.x+.58*pos.z),26.1*pos.z));
            float silver=smoothstep(.737,.873,.71*scratch+.29*patina+.09*(stain-.411));
            float cast=.63+.43*stain+.187*grain+.361*(d-.532)-.069*brush;
            float3 primer=m==78?float3(.107,.139,.146):m==79?float3(.316,.343,.357):
                       m==81?float3(.259,.288,.303):float3(.482,.537,.567);
            base=mix(primer*cast,float3(.584,.629,.611),silver*(m==78?.396:.61));
            f0=(m==79?float3(.325,.354,.377):m==78?float3(.057,.073,.077):float3(.119,.133,.141))*(.704+.681*grain);
            rough=(m==79?.261:m==78?.482:.373)-.111*silver+.121*(patina-.48)+.068*(grain-.49);
            float height=.109*grain+.093*patina-.206*silver+.061*brush;
            if(m==77){
                // Centre to centre with a blank, machined margin. The
                // recess follows the deck, independent of view direction.
                float2 edge=abs((fract((pos.xz-float2(0.,1.12))/float2(2.01,2.036)+.5)-.5)*float2(2.01,2.036));
                float margin=1.-smoothstep(.809,.812,max(edge.x,edge.y));
                float2 socket=fract(edge/float2(.18273,.1851)+.5)-.5;
                float r=length(socket);
                float blur=clamp(length(fwidth(pos.xz))*3.7,.004,.154);
                float dark=(1.-smoothstep(.136-blur,.136+blur,r))*margin;
                float lip=(1.-smoothstep(.028,.042+blur,abs(.153-r)))*margin;
                float vi=1.-smoothstep(.274,.74,blur*3.1);
                float recess=saturate(.6-2.8*socket.y);
                base*=1.-mix(.037,dark*.949,vi);
                f0*=1.-.94*dark*vi;
                f0+=lip*(.17+.418*recess)*vi;
                base+=float3(.31,.379,.45)*lip*recess*vi;
                rough+=.082*dark-.109*lip;
                height+=vi*(lip*.622-dark*3.874);
            }
            if(m==80){
                float cover=.612+.811*grain;
                base=float3(.428,.009,.014)*cover;
                f0=float3(.176,.088,.071);
                rough=.226;
                emit=float3(4.118,.021,.008)*cover*(.676+.31*o.state.x);
            }
            float3 ax=fromLocal(o,dfdx(pos)),ay=fromLocal(o,dfdy(pos));
            float3 a1=cross(ay,n),a2=cross(n,ax);
            float det=dot(a1,ax);
            float3 bevel=(a1*dfdx(height)+a2*dfdy(height))*sign(det)/max(.000000031,abs(det));
            n=normalize(n-clamp(bevel*(m==77?.00272:.00139),-.287,.287));
            break;
        }
        case 76:{
            base=float3(.011,.036,.084);rough=.244;f0=.146;
            float fibre=.81+.19*sin(19.*g.forward.w+103.*a.local.x);
            emit=float3(.89,1.64,3.46)*fibre*(.489+.47*saturate(o.state.x));
            break;
        }
        case 38:{
            // Branches in the smoked glass. Copper bands and the thinner
            // cyan inlays have different ends and independently spaced vias.
            float2 p=a.local.xz;
            float x=abs(p.x),lane=abs(p.y),side=p.y<0.?-1.:1.;
            float2 q=float2(x-.967,p.y);
            float s=p.x+side*.036;
            float d=length(q),r=length(float2(max(0.,q.x),q.y));
            float u=saturate((s+.638)*13.)-saturate((s+.446)*13.)+
                    saturate((s+.333)*17.)-saturate((s+.218)*17.);
            float w=saturate((s+.098)*15.)-saturate((s-.047)*15.)+
                    saturate((s-.193)*12.)-saturate((s-.392)*12.);
            float c=saturate((s-.463)*18.)-saturate((s-.529)*12.);
            float a0=abs(lane-(.111+.059*u+.066*w+.04*c));
            float a1=abs(lane-(.279+.061*u-.041*w+.057*c));
            float a2=abs(lane-(.411-.031*u+.041*c));
            float feeder=abs(lane-(.031+.028*w+.035*u+.031*c));
            float branch=abs(lane-(.207+.057*u-.019*c));
            float gap=abs(lane-(.349+.022*u-.042*w+.037*c));
            float width=clamp(.44*length(fwidth(p)),.0013,.012);
            float angle=atan2(q.y,q.x);
            float fan=fract(angle*1.909859+.064);
            float spokes=abs(fan-.5);

            float endRad=d-.048*abs(2.*fan-1.);
            float track=abs(fract(angle*3.819719+.231)-.5);
            float amber=min(min(a0-.039,a1-.036),a2-.012);
            float blue=min(min(feeder-.008,branch-.011),gap-.008);
            float taper=1.-smoothstep(.833,.991,x);
            float contact=smoothstep(.172,.223,d);
            float bank=smoothstep(.541,.72,x);
            float keyway=smoothstep(.084,.111,fan)*(1.-smoothstep(.72,.766,fan));
            float ports=keyway*(1.-smoothstep(.313,.319,endRad));
            ports=max(ports,(1.-smoothstep(.181,.211,spokes))*(1.-smoothstep(.361,.374,endRad)));
            float tick=(1.-smoothstep(.069,.119,track))*smoothstep(.351,.374,endRad)*(1.-smoothstep(.441,.456,d));
            float wireArc=1.-smoothstep(.005,.011,abs(.421+.017*cos(angle*12.)-d));
            float tracery=step(.134,spokes)*step(.327,d)*wireArc;
            float copper=(1.-smoothstep(-width,width,amber))*taper;
            float seam=(1.-smoothstep(.001,.0032,abs(amber+.007)))*(1.-smoothstep(.002,.004,width));
            float filigree=(1.-smoothstep(.002,.005,abs(amber-.008)))*taper;
            copper=max(copper,ports*bank);
            float wires=(1.-smoothstep(-width,width,blue))*taper;
            float joins=abs(fract((s+.018*side)*4.87+.151*step(.178,lane))-.5);
            float run=(lane>.333?.37:lane<.061?.269:.432);
            wires*=1.-smoothstep(run-.031,run,joins);
            float slash=abs(fract((s+.417*lane)*3.807+.329*side)-.5);
            copper*=1.-(1.-smoothstep(.015,.047,slash))*step(.216,lane);
            wires=max(wires,bank*max(tick,tracery));
            float center=abs(lane-(.023+abs(p.x+.017)*.463));
            wires=max(wires,(1.-smoothstep(.002,.009,center))*step(x,.14));
            float finewire=filigree*smoothstep(.158,.186,joins)*smoothstep(.004,.016,blue);
            copper*=(1.-wires)*(1.-.519*seam);
            wires=max(wires,.657*finewire*step(.46,fract((p.x+.34*lane)*1.33)));
            float2 row=p/.0121;
            row.x+=.5*floor(row.y);
            float holes=1.-smoothstep(.156,.331,length(fract(row)-.5));
            holes=mix(holes,.181,smoothstep(.317,1.,length(fwidth(row))));
            float vignette=(1.-smoothstep(.446,.471,r))*contact;
            float pickup=smoothstep(o.state.y*8.36-.21,o.state.y*8.36+.16,max(0.,.852-p.x));
            float live=.049+.951*(1.-pickup);
            float heat=saturate(o.state.x)*live;
            float travel=1.+.063*cos(p.x*9.61+lane*29.-g.forward.w*7.);
            float patina=fbm(nz,float3(p*14.51,5.944));
            float streak=fbm(nz,float3(p*float2(42.7,211.6),1.337));
            base=float3(.008,.013,.024)+float3(.144,.051,.006)*copper+float3(.009,.051,.064)*wires;
            base*=.63+.59*streak;
            base+=float3(.069,.087,.103)*smoothstep(.637,.769,.73*streak+.27*patina);
            f0=.072+.031*streak;
            rough=.222+.141*patina+.078*streak;
            float3 traces=copper*float3(2.19,.859,.025)+wires*float3(.298,1.57,1.908);
            emit=traces*vignette*travel*(1.-.947*holes)*(.661+.54*patina)*(.023+heat*1.04);
            float pulse=exp(-abs(1.-fract(.61*g.forward.w+.731*p.x+.17*lane))*83.);
            emit+=wires*pulse*vignette*float3(.113,.756,.96)*heat;
            break;
        }
        case 39:emit=float3(3.44,1.09,.009)*(.017+o.state.x);break;
        case 40:emit=float3(3.23,.006,.024)*(.013+o.state.x);break;
        case 41:{
            float2 p=a.local.xz;
            float ang=atan2(p.y,p.x),r=length(p);
            float turn=fract(ang*3./(2.*PI_)+.32);
            float key=abs(turn-.287);
            float ring=1.-smoothstep(.001,.003,abs(r-.082-.014*smoothstep(.23,.29,key)));
            float bezel=1.-smoothstep(.0006,.002,abs(r-.103));
            float gate=1.-smoothstep(.001,.0034,abs(r-.049-.013*step(.168,turn)));
            float marks=max(ring*step(.11,turn),max(bezel,gate*step(.67,turn)));
            float returnPath=1.-smoothstep(.003,.019,abs(key-.19-.154*saturate((r-.071)*55.)));
            marks=max(marks,returnPath*smoothstep(.028,.042,r));
            float core=exp(-dot(p,p)*814.)*(.623+.377*cos(6.*ang+4.*g.forward.w));
            emit=float3(3.92,.021,.053)*(marks*1.31+core*.228)*o.state.x;
            base=float3(.019,.007,.014);rough=.193;f0=.146;
            break;
        }
        case 68:case 69:case 70:case 71:case 72:{
            // Recessed metal and light share a cylindrical frame. The
            // direction of a blind hole never rotates to face the lens.
            float y=p.y-23.;
            bool main=p.x < -547.;
            float2 q=(main?float2(y-sign(y)*66.,p.z):float2(y-sign(y)*38.,p.z-sign(p.z)*88.))
                       /(main?60.75:22.08);
            float r=length(q);
            float theta=atan2(q.x,q.y)*(.5/PI_)+.5;
            float group=theta*(main?20.:16.);
            float tick=fract(group);
            float iron=fbm(nz,p*float3(.236,.153,.153));
            float grain=fbm(nz,p*float3(1.92,1.12,1.33));
            float stripes=fbm(nz,float3(r*261.,theta*44.,p.x*.114));
            float pitting=smoothstep(.639,.816,grain*.48+.52*stripes);
            float polished=m==69?.511:.037+.28*pitting;
            float varnish=saturate(.82*iron+.34*grain);
            float score=1.-smoothstep(.016,.071,abs(tick-.5));
            float weld=1.-smoothstep(.014,.033,abs(tick-.545));
            float band=1.-smoothstep(.002,.01,abs(r-.524));
            base=float3(.092,.109,.136)*(.49+.77*varnish+.16*stripes)+.166*polished;
            base*=m==68?(.51-.23*score+.22*weld-.23*band):m==72?.099:.784;
            f0=mix(float3(.033,.042,.057),float3(.39,.41,.446),polished);
            rough=.49-.323*polished+.128*(.51-iron);
            float pulse=hash33(float3(floor(group*2.),3.71,sign(y))).r;
            float power=max(0.,o.state.y);
            float warm=smoothstep(.011,.159,power);
            float bias=smoothstep(.0,.71,power);
            float feed=pow(min(1.5,power),1.418);
            float linger=0.;
            float frame=o.state.w==71.?luckyExposure(o.state.z):0.;
            float sector=0.;
            if(o.state.w==71.){
                // Arrest the exhaust first. The bars and the outer circuits
                // extinguish in separate banks as pressure falls.
                float last=frame+(main&&y>0.?31.:0.);
                float drop=.062+.938*pressureFall(last,3442.,3411.);
                float banks=pressureFall(last,3441.+2.*pulse,3403.+7.*pulse);
                float stage=smoothstep(3307.,3361.,last);
                linger=drop*stage*(.627+.341*pulse)*(.371+.629*banks);
                warm=mix(warm,drop*(.314+.501*banks),stage);
                feed*=1.-stage*.923;
                int hole=int(floor(20.*atan2(q.y,q.x)*(.5/PI_)+20.))%20;
                if(main)sector=returnPressure(frame,hole,y>0.)*stage;
                else{
                    float pressure=p.z<0.?pressureFall(frame,3427.,3408.):pressureFall(frame,3376.,3341.);
                    feed=mix(feed,.536*pressure,stage);
                    linger*=.78;
                }
            }
            float3 cold=float3(.669,.794,1.);
            float3 plasma=float3(.429,.68,1.);
            float grey=dot(n,v);
            float wash=(.008+.02*iron+.095*warm+1.22*feed);
            if(m==70){
                float light=1.;
                if(r>.55){
                    float slit=1.-smoothstep(.23,.44,abs(fract(group*(main?5.:4.))-.5));
                    slit*=.419+.58*smoothstep(.017,.116,abs(tick-.25));
                    float belt=.35+.61*smoothstep(.21,.77,grain*.33+stripes*.67);
                    light=slit*belt;
                }else if(r>.32&&r<.395){
                    light=.16+.794*smoothstep(.053,.19,abs(fract(group*2.)-.5));
                }else if(r<.31){
                    light=.961-.42*pitting-.18*step(.851,fract(q.y*45.));
                }
                emit=cold*(.018+(.71*warm+1.14*linger+feed*5.48)*light)*(.63+.69*grain);
                emit+=plasma*feed*.764;
                if(main&&r>.388&&r<.418){
                    emit+=cold*(1.19*linger+1.37*feed+.429*warm);
                }
                if(o.state.w==71.&&r>.46)emit*=.617+.383*pressureFall(frame,3432.,3386.);
                base*=.419;
            }else if(m==71){
                float gate=step(.86,fract(q.x*49.))*step(.63,fract(q.y*31.));
                emit=cold*(.013+.24*warm*gate+feed*.77);
                base*=.54;
            }else if(m==72){
                emit=plasma*(.004+.108*feed+2.913*sector);
                rough=.64;
            }else{
                float gap=smoothstep(.349,.43,r)*(1.-smoothstep(.721,.816,r));
                float skyward=smoothstep(-.52,.765,q.x+q.y*.377);
                float litEdge=.43+.691*skyward;
                float jacket=m==69?.776*litEdge:.115+.094*gap;
                float shine=m==69?(.064+.226*pow(saturate(1.-grey),2.))*litEdge:.009;
                float marks=step(.739,fract(group*2.))*(1.-smoothstep(.008,.017,abs(r-.533)));
                emit=cold*(wash*jacket*(.71+.33*iron)+shine*(.43+.57*grain)+marks*.16*warm);
                if(r>.74&&r<.93)emit+=plasma*sector*.617;
            }
            if(o.state.w==71.){
                // Backscatter across the plenum from the still-hot jets.
                float fill=smoothstep(3321.,3376.,frame)*pressureFall(frame,3416.,3396.);
                float plasmaGlow=mix(.14,.59,smoothstep(-.5,.1,-q.x-q.y));
                emit+=cold*(fill*.29*plasmaGlow+(.012+.027*warm)*iron);
            }
            break;
        }
        case 20:emit=float3(.73,.86,1.0)*3.88;break;
        case 21:emit=float3(5.1,1.95,.45);break;
        case 22:emit=float3(9.,.28,.035)*(.21+.79*pow(max(0.,cos(g.forward.w*4.91+p.y*.013)),8.));break;
        case 23:emit=capital?float3(.42,.74,1.31):float3(.17,2.6,7.0);break;
        case 24:emit=capital?float3(.57,.41,.96):float3(1.08,.24,4.5);break;
        case 25:{
            float pulse=smoothstep(0.,.06,o.state.x-p.y/865.)*smoothstep(0.,.07,o.state.x)*(1.-smoothstep(.95,1.05,o.state.x));
            float crest=exp(-sq((p.y/865.-o.state.x+.023)*28.));
            float band=pow(saturate(cos(p.y*.038-g.forward.w*9.6)),8.);
            emit=float3(.29,1.8,4.2)*(.005+pow(o.state.x,3.)*.24+pulse*(1.14+o.state.x*1.8+.84*band+3.2*crest));
            base=float3(.025,.057,.08);
            break;
        }
        case 26:base=float3(.014,.016,.022);f0=.035;emit=float3(2.4,7.,14.)*o.state.y;break;
        case 27:emit=float3(.1,1.5,2.7);break;
        case 28:emit=float3(9.,2.1,.27);break;
        case 29:emit=float3(.18,3.8,2.72);break;
        case 44:case 45:case 47:case 48:case 49:{
            // Worn olive ceramic over silver metal. Directional scratches
            // are attached to the part so the wear travels with each plate.
            float3 mm=a.local*1000.;
            float fine=fbm(nz,mm*.832);
            float dust=fbm(nz,mm*.091);
            float stain=fbm(nz,mm*.026);
            float3 coord=float3(mm.x+.337*mm.y,mm.z-.463*mm.y,.283*mm.y+mm.z);
            float slashes=n3(nz,coord*float3(.94,.066,1.17));
            float scars=fbm(nz,float3(.036*mm.x,1.36*(mm.z+.25*mm.x),.93*mm.y));
            float lines=smoothstep(.712,.804,scars+.32*(fine-.48));
            float3 gn=normalize(cross(dfdx(a.local),dfdy(a.local)));
            float3 ln=normalize(float3(dot(n,o.x.xyz),dot(n,o.y.xyz),dot(n,o.z.xyz)));
            float fillet=saturate(max(a.attr.x-2.,0.)*.91+.92*(1.-abs(dot(gn,ln))));
            if(hull==44&&m==44){
                float crown=smoothstep(60.,79.,mm.y);
                float molar=(1.-smoothstep(-85.,-65.,mm.y))*smoothstep(138.,184.,mm.x);
                float lip=smoothstep(.27,.91,abs(ln.y));
                float ridge=exp(-.26*abs(mm.x-196.+.17*mm.y))*molar;
                fillet=max(fillet, .46*lip*max(crown,molar)+.22*clamp(ridge,0.,1.));
            }
            float chips=smoothstep(.689,.774,.36*dust+.37*fine+.27*slashes+.213*fillet);
            float scoring=fbm(nz,mm*float3(.079,1.66,.27));
            float nail=smoothstep(.737,.82,scoring)*smoothstep(.52,.71,fine);
            chips=max(chips,lines*smoothstep(.39,.67,dust)*.91+.95*nail);
            float skid=n3(nz,float3(mm.x+mm.y*.164,mm.z*.095,mm.y*.051));
            chips=max(chips,.69*smoothstep(.788,.96,skid)*smoothstep(.54,.81,dust));
            // Edges of the ceramic go silver before the paint in the valley
            // is affected. Thrown dirt collects in the bound of the reveal.
            float scrape=n3(nz,mm*float3(.057,.36,.164)+float3(2.6,1.77,15.69));
            float rivulet=n3(nz,mm*float3(.529,.172,.039)+12.);
            float smear=fbm(nz,float3(mm.y*.017,mm.z*.041,mm.x*.024));
            if(m==44){
                float scuff=.5*scrape+.32*rivulet+.18*fine;
                float edge=saturate(fillet*.778);
                if(hull==44){
                    // The chin's two ridges and the rolled edge of the bill.
                    float z=abs(mm.z);
                    float jaw=smoothstep(154.,187.,mm.x)*smoothstep(58.,98.,-mm.y);
                    edge=max(edge,.886*jaw*exp(-sq((z-(39.+.018*(mm.y+117.)))*.49)));
                    edge=max(edge,.934*smoothstep(100.,197.,mm.x)*smoothstep(56.,72.,mm.y)
                        *(1.-smoothstep(117.,134.,mm.y))*exp(-sq((mm.y-82.-.038*(mm.x-261.))*.496)));
                }
                float worn=clamp(.45*scuff+.18*stain+.19*fine+.18*smear+.37*edge,0.,1.);
                chips=max(chips,.797*smoothstep(.698,.775,worn));
            }
            float dents=smoothstep(.697,.86,.44*fine+.56*slashes);
            float3 paint=m==44?float3(.048,.071,.0193):m==47?float3(.041,.049,.063):float3(.021,.024,.032);
            float3 oxide=mix(float3(.38,.55,.43),float3(1.38,1.19,.86),.31*smear+.69*dust);
            base=mix(paint*oxide,float3(.219,.253,.246),chips)*(.086+.79*stain+.741*fine+.306*rivulet-.167*dents);
            f0=mix(float3(.046,.054,.049),float3(.392),chips);
            rough=clamp(.106+.146*fine+.153*dust+.062*smear-.129*chips-.107*lines-.067*fillet,.145,.53);
            float height=.453*stain+.46*dust+.052*fine-.09*chips-.037*lines+.061*rivulet;
            // Screen derivatives and the surface normal must share a basis.
            float3 u=fromLocal(o,dfdx(mm)),h=fromLocal(o,dfdy(mm)),r1=cross(h,n),r2=cross(n,u);
            float det=dot(u,r1);
            float3 bump=(r1*dfdx(height)+r2*dfdy(height))*sign(det)/max(abs(det),.00001);
            n=normalize(n-clamp(bump,-.183,.183));
            if(m==45||m==49){
                float k=mm.y*.87;
                float braid=saturate(sin((k+mm.z+mm.x)*3.13)*cos((mm.z*.57-k+mm.x)*2.91));
                float lines=sin(k*1.071+.84*cos((mm.x+mm.z)*.51));
                base=float3(.01,.013,.016)*(.46+.569*braid+.667*dust)*(m==45?1.:.47);
                rough=m==45?.53+.079*lines:.39;
                f0=m==45?.051:.027;
            }
            if(m==47){
                f0=.089;rough+=.042;
                if(hull==44&&abs(mm.z)<35.&&mm.x>206.&&mm.y< -54.){
                    // Exposed vent blades, peened bright at the rolled edge.
                    base=float3(.171,.194,.216)*(.54+.87*fine);
                    f0=float3(.316,.344,.379);rough=.238+.094*stain;
                }
            }
            if(m==48&&hull==44){
                float low=1.-smoothstep(-73.,-42.,mm.y);
                float intake=low*smoothstep(44.,91.,abs(mm.z));
                base*=1.-.212*low;f0*=1.-.309*low+.521*intake;rough+=.046*low-.074*intake;
            }
            if(hull==57){
                // Bellows are reinforced rubber with fine mould parting rings.
                float line=.67+.33*smoothstep(.05,.26,abs(fract(mm.y*.374)-.5));
                base*=line*.876;rough+=.095*(1.-line);f0*=line;
            }
            if(m==49){f0=.021;rough=.411;}
            if(hull==57&&m==49){
                // Cast elastomer. A satin finish, weathered under the jaw.
                float y=mm.y+sq(saturate(mm.x/107.))*18.;
                float seam=smoothstep(.025,.121,abs(fract((y-10.)/34.8)-.028));
                float sheen=smoothstep(-5.,12.,y)*(1.-smoothstep(21.,137.,y)*.47);
                float scale=(.84+.13*stain)*(.48+.52*seam)*(.68+.32*sheen);
                base*=scale;
                f0*=scale;rough=.497+.056*stain-.054*seam;
            }
            break;
        }
        case 46:{
            // The outer reflection and the coating on the inner laminate
            // have different foci. Lay out the mask in millimetres of arc so
            // the corner below the brow does not wander on the cut-back sides.
            float3 mm=a.local*1000.;
            float2 uv=float2(abs(a.attr.x*2.-1.),a.attr.y);
            float arc=132.*atan2(abs(mm.z)*1.296,max(.1,mm.x-39.));
            float3 swarf=float3(fbm(nz,mm*.037),fbm(nz,mm*.047+70.),fbm(nz,mm*.056+34.));
            float grit=fbm(nz,mm*.391);
            float stain=fbm(nz,mm*.092);
            float x=arc+2.21*(stain-.5)+.738*(swarf.x-.5),y=mm.y+.851*(grit-.5)+.882*(swarf.g-.5);
            float dy=y+3.42*sq(clamp(x/109.,0.,1.))-.77*smoothstep(71.,119.,x);
            float top=45.96-20.84*saturate((x-41.8)/16.03)+14.38*saturate((x-92.5)/17.4);
            float low=-36.89-10.52*saturate((x-43.4)/9.71)+21.86*saturate((x-55.7)/19.8)-1.14*sq(saturate(x/78.));
            float neck=74.9+11.87*saturate((dy+29.)/14.46)-7.72*saturate((dy+9.5)/11.8)
                       +5.58*saturate((dy-2.1)/8.1)-10.57*saturate((dy-14.5)/10.7);
            float shoulder=abs(x-neck);
            float brow=abs(dy-top);
            float edge=abs(y-low)+max(0.,x-78.);
            float jamb=shoulder+max(max(-35.-y,y-top),0.);
            float louver=abs(y+51.2+7.4*saturate((x-34.)/8.))+max(x-45.,0.);
            float upper=abs(dy-top-8.92)+max(0.,70.-x)*.36;
            float outline=min(min(brow,edge),min(louver,jamb));
            outline=min(outline,upper+.25);
            outline=min(outline,abs(x-neck-7.8)+max(max(-15.-y,y-7.),0.)+2.06);
            outline+=.42*(1.+swarf.g-grit)*smoothstep(-28.,-4.,y)*(1.-smoothstep(13.,29.,y));
            float t=smoothstep(.18,5.34,outline);
            float ff=smoothstep(0.,3.1,dy-top);
            float facePanel=smoothstep(-2.,1.,neck-x)*smoothstep(-.4,2.8,top-dy)*smoothstep(-.2,2.6,y-low);
            float dip=1.-smoothstep(.7,3.7,brow);
            float stem=exp(-sq((dy-top-3.46)*.91))*smoothstep(41.,61.,x)*(1.-smoothstep(114.,154.,x));
            float glint=exp(-sq((x-neck-2.36)*.78))*smoothstep(-29.,-.5,y)*(1.-smoothstep(18.,38.,y));
            float edgeLit=exp(-sq((dy-top+3.2)*.51))*(1.-smoothstep(49.,89.,x));
            edgeLit+=exp(-sq((y-low+3.08)*.49))*(1.-smoothstep(42.,67.,x));
            // Slightly rolled outer glass. Reflection rays use the welded
            // helmet's local coordinates so the surface never swims.
            float3 az=normalize(fromLocal(o,float3(0,0,mm.z>0.?1.:-1.)));
            float3 vert=normalize(o.y.xyz);
            float3 wav=fromLocal(o,.081*(swarf-.5)+.033*float3(grit-.5,stain-.5,0.));
            float3 sealed=normalize(n+.74*wav+.019*vert*dip-.033*az*(1.-t));
            float3 ray=reflect(-v,sealed);
            // Refract through the clear outside shell, bounce off the
            // formed gold film and exit through the clear acrylic again.
            // The inner edge changes the reflected direction, even when
            // the outer specular reflection passes over it unbroken.
            float ridge=smoothstep(-.91,2.33,x-neck)*smoothstep(-32.,-14.,y)*(1.-smoothstep(15.,26.,y));
            float3 lamina=normalize(sealed+vert*(.077*ff-.033*facePanel+.027*dip)
                                  +az*(.077*ridge-.031*facePanel+.031*(.5-smoothstep(-6.,18.,y)))+.48*wav);
            float3 returning=reflect(refract(-v,sealed,1./1.492),lamina);
            float3 inner=refract(returning,-sealed,1.492);
            if(dot(inner,inner)<.001)inner=ray;
            float fr=pow(1.-saturate(dot(v,n)),3.);
            float3 live=0.,broad=0.,sky=0.,silver=0.;
            constexpr sampler glass(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
            if(g.probe>0){
                live=panorama.sample(glass,ray,level(1.18)).xyz;
                silver=panorama.sample(glass,inner,level(1.82)).xyz;
                broad=panorama.sample(glass,inner,level(3.36)).xyz;
                sky=panorama.sample(glass,ray,level(5.42)).xyz;
            }
            float3 lum=float3(.274,.606,.120);
            float grey=dot(lum,live);
            float gold=dot(lum,broad);
            float bounce=dot(lum,sky);
            float k=dot(ray,g.sun.xyz);
            float curtain=.507*pow(saturate(k),11.)+pow(saturate(k),109.)*2.1;
            float sparkle=.013, fill=0.;
            for(int i=0;i<g.nlights;i++){
                float3 d=lamps[i].pos.xyz-a.p;
                float radius=lamps[i].pos.w;
                float source=sq(radius)/(dot(d,d)+.117*sq(radius))*dot(lamps[i].energy.rgb,lum);
                float facing=saturate(dot(n,normalize(d)));
                float h=saturate(dot(ray,normalize(d)));
                float strength=source/(1.+source*.28);
                fill+=strength*pow(facing,1.27);
                curtain+=strength*(.54*pow(h,3.91)+.47*pow(h,21.1))*(.1+.9*facing);
                sparkle+=strength*(.54*pow(h,61.)+1.3*pow(h,346.));
            }
            float ink=smoothstep(.54,.741,stain*.57+swarf.g*.31+grit*.12);
            float dust=smoothstep(.634,.753,.621*grit+.379*stain);
            float lens=(.491+.109*grit+.319*stain+.549*swarf.x)*max(.33,1.-.334*ink-.57*dust);
            float pick=smoothstep(.183,.59,uv.x)*(1.-smoothstep(.86,.99,uv.x));
            float shallow=.54+.46*exp(-sq((mm.y-1.)*.019));
            float aperture=smoothstep(-68.,-46.,y)*(1.-smoothstep(34.,76.,dy)*.766);
            float rim=smoothstep(.011,.063,uv.y)*(1.-smoothstep(.826,1.,uv.y))*(1.-smoothstep(.918,1.,uv.x));
            float flank=smoothstep(62.,126.,x);
            float sight=saturate(dot(normalize(o.x.xyz),v));
            float light=.007+.032*pick+.107*curtain+.079*gold+.091*bounce+.035*min(6.,fill);
            light*=.69+.28*flank+.48*(1.-sight)+.22*smoothstep(.11,.88,uv.x);
            float3 tinge=mix(float3(1.26,.372,.018),float3(1.14,.694,.062),saturate(.51+curtain*.697+swarf.x-.49));
            tinge*=mix(float3(1.07,.728,.478),float3(1.),smoothstep(.02,.35,facePanel+.3*swarf.y));
            tinge*=mix(float3(1.),float3(1.26,.727,.84),smoothstep(.73,.98,uv.x));
            float blend=.27+.73*aperture;
            float inward=.794+.206*facePanel;
            float3 glimmer=tinge*(light*lens*inward+.039*live+.031*grey+.114*silver+sparkle*.117)*shallow;
            // Distortion, abrasion and internal shading belong to the lens.
            // Sub-millimetre scuffs are filtered away on the very wide shots.
            float limit=1.-smoothstep(.79,2.37,length(dfdx(mm))+length(dfdy(mm)));
            float blot=.41*n3(nz,mm*.164)+.34*n3(nz,mm*.457)+.25*stain;
            float peel=smoothstep(.572,.707,blot+.084*(grit-.5));
            float veil=1.-smoothstep(.51,3.91,jamb);
            float deposit=smoothstep(.587,.79,blot+.138*veil);
            glimmer*=max(.4,1.-(.141+.077*limit)*peel-.186*deposit);
            float bevel=smoothstep(-27.,-15.,y)*(1.-smoothstep(17.,32.,y));
            float lobe=exp(-sq((x-neck-6.17-.12*y)*.178))*bevel;
            float returnEdge=exp(-sq((x-neck+3.37)*.282))*bevel;
            glimmer*=1.-.26*lobe-.188*returnEdge*smoothstep(.33,.59,swarf.r);
            // Edge of the inner laminate visible through the front dome.
            float curl=dy+.029*x-9.43*smoothstep(79.,111.,x);
            float angled=abs(curl-7.-.45*(x-74.));
            float flash=exp(-sq((curl-19.-.087*(x-141.))*.29))*smoothstep(81.,130.,x);
            glimmer+=float3(1.1,.641,.066)*(.084*flash+.014*(1.-smoothstep(1.2,5.,angled)))
                       *(.38+.62*stain)*(.42+.65*gold);
            float undulate=1.-smoothstep(.04,.38,abs(.466+sin(.031*(mm.y+mm.z))*.143-swarf.b));
            glimmer*=1.-.127*undulate*ink;
            // A second grazing highlight in the gold film, optically behind
            // the outer glass. The insert is darkest underneath the brow.
            float corner=smoothstep(34.,79.,x);
            float recess=(.49+.51*(1.-ff))*mix(.053,1.,corner);
            float3 warm=float3(1.31,.857,.195);
            float aurum=(.084*glint+.274*stem+.127*edgeLit)*recess;
            float bevelRun=smoothstep(57.,81.,x)*(1.-smoothstep(93.,117.,x));
            float lip=exp(-sq((dy-top+2.31)*.59))*(.012+.928*bevelRun);
            glimmer+=warm*(aurum+.346*lip)*(.312+curtain*.498+.39*gold+sparkle);
            glimmer*=mix(.59,1.03,smoothstep(0.,5.34,outline))*(1.-.288*ff);
            glimmer+=float3(1.06,.78,.112)*(stem*.241+glint*.138+edgeLit*.128*recess)*(.039+curtain+.37*gold);
            glimmer*=blend*(.63+.37*t)*(.84+.16*facePanel);
            // Short polished facets along the shoulders of the insert.
            // The reflection sweeps inwards as we come round in profile.
            float collar=x-111.+16.*sight+.128*dy;
            float rect=(1.-smoothstep(6.,8.,abs(collar)))*(1.-smoothstep(3.,6.,abs(dy-top-3.21)));
            float facet=rect*pow(saturate(dot(inner,ray)),5.);
            float3 iridescence=mix(float3(1.29,.649,.038),float3(1.19,1.,.29),saturate(gold+.86*curtain));
            glimmer+=iridescence*(.333+2.71*(1.-sight))*(.196*lip+facet)
                   *(.065+curtain+.85*gold+sparkle+.129*min(3.,fill));
            glimmer*=.66+.34*max(1.-sight,smoothstep(27.,91.,x));
            float3 outer=.029*live+.007*grey+(.027*fr)*float3(.49,.71,1.);
            outer+=float3(1.0,.857,.256)*(.545*sparkle+.041*curtain)*(.061+.73*recess);
            float enamel=smoothstep(72.,111.,x)*smoothstep(7.,27.,dy)*(1.-smoothstep(43.,61.,dy));
            glimmer+=float3(1.13,.628,.079)*(.082*enamel+.07*glint+.063*returnEdge)
                     *(.13+.416*curtain+.257*gold+sparkle)*(.59+.76*grit);
            // In the breach the actual panorama is dominated by escaping
            // plasma, not the planetary bounce. Transmit its red edge
            // through the laminate to both sides of the reflected facet.
            float molten=g.furnace.w;
            glimmer+=molten*(.431*silver+.177*live)*float3(1.178,.783,.213)*(.461+.537*t);
            outer+=molten*(.106*sky+.082*live);
            glimmer*=mix(float3(1.),float3(1.31,.811,.534),molten);
            emit=rim*(glimmer+outer)*(1.-.23*ff)+.0015;
            base=float3(.049,.022,.002)*(.44+.56*t)*rim*blend;
            f0=float3(.013,.012,.004)*rim;rough=.171;
            break;
        }
        case 50:{
            float fres=1.-saturate(dot(n,v));
            float lamp=float(hull==44);
            emit=float3(.414,.564,.698)*mix(.216,.041+.137*pow(1.-fres,5.),lamp);
            base=float3(.083,.128,.159)*mix(1.42,1.49,lamp);f0=mix(.21,.132,lamp);rough=mix(.156,.217,lamp);break;
        }
        case 42:case 43:{
            float2 uv=m==42?float2(12.,4112.)+a.attr.xy*float2(1000.,1400.):
                             float2(8.,5584.)+a.attr.xy*float2(1176.,608.);
            float paint=letters.sample(repeatTex,uv/float2(2048.,8192.)).r;
            float wear=fbm(nz,p*1.611);
            if(paint<.28||wear>.795)discard_fragment();
            base=float3(.77,.78,.712)*(.64+.44*wear);
            if(m==42&&(hull==0||hull==19||(hull>=30&&hull<=38)))base=float3(.018,.026,.035);
            rough=.64;f0=.041;
            break;
        }
        case 30:case 31:case 32:{
            float2 uv=a.attr.xy;
            if(uv.y>.25&&uv.y<.375&&o.state.w>=70.&&o.state.w<=72.){
                if(o.state.w>70.5){
                    if(uv.y>.3125)discard_fragment();
                    uv.y+=(o.state.w<71.5?.625:.6875);
                }
            }
            if(o.state.w>142.5){
                if(uv.y>.0625&&uv.y<.125)uv.y+=(o.state.w<143.5?.5:.5625);
                if(uv.y>.125&&uv.y<.1875)uv.y+=(o.state.w<143.5?.625:.6875);
            }
            uv.y*=.5;
            float alpha=letters.sample(repeatTex,uv).r;
            if(alpha<.36)discard_fragment();
            base=m==30?float3(.83,.87,.79):float3(.014,.019,.024);
            if(m==32)emit=cold*1.8;
            break;
        }
    }
    float ao=1.;
    float3 dpdx=dfdx(a.p),dpdy=dfdy(a.p);
    float4 material=covenant?triPlanar(organic,p/312.,weights):triPlanar(arm,p/96.,weights);
    float4 detail=triPlanar(arm,p/(covenant?81.:23.)+.149,weights);
    float4 shell=triPlanar(arm,p/(covenant?412.:309.)+.379,weights);
    float height=(material.x+.29*detail.x+.33*shell.x);
    float3 r1=cross(dpdy,n),r2=cross(n,dpdx);float det=dot(dpdx,r1);
    float3 perturb=(r1*dfdx(height)+r2*dfdy(height))/max(abs(det),1.e-8)*sign(det);
    if(m<20||(m>=30&&m<=32)||m==42||m==43){
        float tones=material.y*1.55+.25+(.9*detail.y-.45);
        float dirt=fbm(nz,p*.061);
        if(!covenant&&m<8){
            tones=.92+(tones-.95)*.36+(shell.y-.5)*.37;
            float scale=fbm(nz,float3(p.x*.017,p.yz*.078));
            float patch=smoothstep(.5,.87,scale);
            base*=mix(float3(.79,.927,1.03),float3(.73,.69,.684),patch);
            base*=1.-.23*patch;
            rough+=.058*patch;
        }
        float metalgrain=fbm(nz,p*.73);
        if(capital&&covenant){
            float seams=smoothstep(.13,.411,material.x);
            float polish=fbm(nz,p*float3(.0033,.028,.017));
            float scuff=smoothstep(.45,.72,dirt*.57+metalgrain*.43);
            tones=.956+.82*(material.y-.48)+.44*(detail.y-.5)+.31*(shell.y-.5);
            tones*=.42+.58*seams;
            tones*=.78+.22*polish+.17*scuff;
            rough-=.074*scuff;
            f0*=.52+.81*metalgrain;
        }
        if(boarding&&m<20){
            // Longitudinal polishing survives in the clear coat. Rough,
            // nearly black flexures break up the violet reflected light.
            float draw=fbm(nz,p*float3(.012,.326,.339));
            float wear=smoothstep(.49,.81,metalgrain*.53+draw*.47);
            float seam=1.-smoothstep(.116,.341,material.x);
            tones=.954+.371*(material.y-.47)+.23*(shell.y-.51)+.194*(detail.y-.49)+.217*(draw-.5);
            tones*=1.-.26*seam;
            rough+=.056*seam-.091*wear;
            base*=.89+.179*wear;
            if(m==4){
                base=float3(.072,.085,.124)*(.76+draw*.461);
                f0=float3(.122,.135,.175)*(.819+.491*metalgrain);
                rough=.344+.127*(draw-.55);
            }
            if(m==10||m==12)base+=float3(.021,.015,.042)*wear;
        }
        if(human&&m<8){
            float scuff=smoothstep(.54,.89,dirt*.51+metalgrain*.49);
            float smoothPlate=smoothstep(.42,.54,material.x)*smoothstep(.38,.56,shell.x);
            base*=.79+.23*smoothPlate+.18*scuff;
            f0*=.68+.98*scuff;
            rough+=.077*(.5-smoothPlate);
        }

        if(warship&&m<8){
            // Long, graphite-grey slabs with worn titanium edges. The deck
            // pattern is a fine relief under a common finish, not camouflage.
            float seam=1.-smoothstep(.214,.387,material.x);
            float wear=fbm(nz,p*float3(.044,.168,.183)+37.);
            float hard=smoothstep(.34,.62,detail.z);
            float brushed=fbm(nz,p*float3(.038,1.88,.986));
            float dull=smoothstep(.42,.77,wear*.49+metalgrain*.27+brushed*.24);
            tones=.94+.16*(tones-.93)+.095*(hard-.5)+.114*(wear-.49);
            tones*=1.-.264*seam;
            float3 steel=m==0?float3(.173,.161,.151):m==1?float3(.346,.356,.355):
                         m==2?float3(.052,.055,.058):m==3?float3(.013,.015,.019):
                         m==4?float3(.103,.112,.119):base;
            if(m<=4)base=steel*(.89+.19*dull);
            base*=mix(float3(.87,.925,1.),float3(.99,.971,.9),wear);
            rough=clamp(.379+.38*(dull-.45)+.13*(brushed-.5)+.094*seam,.21,.68);
            if(m<=4)f0=mix(float3(.091,.102,.113),float3(.155,.161,.176),dull)*(m==3?.36:1.);
            float buff=1.-smoothstep(.025,.09,abs(material.x-.37));
            base+=float3(.039,.043,.052)*buff*(.37+.57*metalgrain);
            // Outer pressings carry a secondary grid of titanium covers.
            // Address it in metres in hull space, even after fracture.
            // A stamped joint is recessed, with a bright rolled shoulder,
            // a pair of small dogs and a narrow, dirt-filled gutter.
            if(a.attr.x< -3.&&m<=4){
                float scale=hull==3?.64:1.;
                float2 st=p.xy/scale+float2(2.143,.467);
                float2 size=float2(19.84,10.72);
                float line=floor(st.y/size.y);
                st.x+=floor(fract(line*.25)*4.)*4.96;
                float2 bay=floor(st/size),pt=st-size*bay;
                float3 var=hash33(float3(bay,28.61*sign(p.z)));
                float2 d=min(pt,size-pt);
                float pitch=(.55*length(dpdx)+.45*length(dpdy))/scale;
                float aa=clamp(.42*pitch,.027,1.1);
                float whole=1.-smoothstep(1.9,7.4,pitch);
                float fine=1.-smoothstep(.53,2.9,pitch);
                float2 bed=smoothstep(float2(.114-aa),float2(.114+aa),d);
                float joint=1.-bed.x*bed.y;
                float bevel=1.-smoothstep(.041,.113+aa,abs(min(d.x,d.y)-.217));
                // The same fasteners are present on an access panel and
                // a fixed pressing. Longer panels have inspection slots.
                float2 dog=d-float2(.678,.611);
                float bolt=1.-smoothstep(.186-aa,.217+aa,max(abs(dog.x)*.74,abs(dog.y)));
                float2 g0=abs(pt-float2(4.1,1.177));
                float slot=1.-smoothstep(.151-aa,.187+aa,max(g0.y,g0.x-1.85));
                float rivet=1.-smoothstep(.073-aa,.105+aa,length(dog));
                float cover=0.,pad=0.,bar=0.;
                if(var.g>.727){
                    float2 box=abs(pt-float2(14.,5.18));
                    float rim=max(box.x-3.111,box.y-3.331);
                    pad=1.-smoothstep(-aa,aa,rim);
                    cover=1.-smoothstep(.077-aa,.119+aa,abs(rim));
                    if(var.r>.44){
                        float x=st.y*1.45;
                        bar=(1.-smoothstep(-1.01-aa,-1.01+aa,rim))*
                          smoothstep(.02,.28,abs(fract(x)-.5));
                    }
                }
                float cut=(.575*joint+.442*cover+.416*slot+.42*bar+.674*rivet)*whole;
                float bright=(.155*bevel+.26*bolt)*fine;
                float tone=.183*(var.r-.5)+.077*(var.g-.5)+.124*(var.b-.5)*pad;
                base*=max(.19,1.+tone*whole-cut+bright);
                base+=float3(.13,.052,.012)*slot*fine*step(.86,var.b);
                f0*=max(.21,1.+.34*(var.b-.5)*whole-.726*cut+bright);
                rough=clamp(rough+.126*(var.r-.45)*whole+.237*cut-.088*bright,.247,.683);
                float2 slope=sign(size*.5-pt)*(1.-smoothstep(float2(.068),float2(.279+aa),abs(d-.19)));
                float3 crease=slope.x*o.x.xyz+slope.y*o.y.xyz;
                n=normalize(n-.19*fine*(crease-dot(crease,n)*n));
            }
            if(a.attr.x>=3.9&&m<=4){
                float arc=a.attr.y;
                float stripe=fbm(nz,p*float3(.714,1.53,.873)+22.37);
                float scratch=smoothstep(.51,.667,stripe+.113*(metalgrain-.5));
                float rubbed=smoothstep(.05,.486,arc)*(1.-smoothstep(.67,.989,arc));
                float chips=scratch*rubbed;
                float grit=1.-smoothstep(.031,.064,abs(arc-.147));
                base=mix(base,float3(.341,.354,.372)*(.58+.83*brushed),.751*chips);
                base*=.884+.171*wear-.156*grit;
                rough=clamp(.42+.253*(brushed-.33)-.161*chips+.086*grit,.248,.651);
                f0=mix(f0*.731,float3(.23,.225,.207),chips);
            }
        }
        if(casing){
            float2 uv=a.attr.xy;
            float2 size=float2(18.,3.);
            float2 tile=floor(uv*size);
            float2 edge=abs(fract(uv*size)-.5);
            float grit=fbm(nz,p*float3(.142,1.81,1.81));
            float spill=fbm(nz,p*float3(.032,.419,.419));
            float dark=smoothstep(.32,.671,.67*spill+.33*grit);
            float3 batch=hash33(float3(tile,3.));
            float groove=smoothstep(.438,.487,max(edge.x,.934*edge.y));
            float ridges=1.-smoothstep(.0013,.0071,abs(fract(uv.x*3.+.12)-.46)*.333);
            float etched=1.-smoothstep(.007,.032,abs(fract(uv.y*2.)-.53));
            float rub=smoothstep(.39,.78,grit+.26*etched);
            float hot=1.-smoothstep(.135,.949,uv.x);
            float dirt=.42+.731*spill+.379*grit;
            float local=.67+.37*batch.x+.39*rub-.416*groove-.541*ridges-.19*etched;
            float3 temper=mix(float3(.133,.148,.179),float3(.182,.152,.113),dark);
            base=max(.053,dirt*local)*temper*(.731+.32*grit);
            base+=.026*rub;
            f0=(.062+.225*grit+.116*rub)*float3(1.,.923,.873)*(.794+.29*local);
            rough=clamp(.443-.146*grit-.063*rub+.069*groove+.077*(batch.y-.5),.22,.71);
            emit+=float3(.019,.036,.061)*hot*max(0.,o.state.y)*(.19+.77*grit);
        }
        if(berth){
            // A rolled finish across metres of welded plate. Detail varies
            // across the individual pressings without ship-scale windows.
            float grain=fbm(nz,a.local*float3(1.06,134.,36.7));
            float film=fbm(nz,a.local*float3(9.83,1.33,11.61)+float3(0.,27.,6.));
            float scuff=smoothstep(.578,.747,.38*metalgrain+.46*film+.16*grain);
            float mill=fbm(nz,a.local*float3(34.,27.,1.95));
            float seam=1.-smoothstep(.248,.376,material.x);
            tones=.954+.13*(tones-.937)+.19*(film-.48)+.13*(grain-.5)+.12*(mill-.484);
            tones*=1.-.137*seam;
            float3 metal=m==0?float3(.21,.224,.225):m==1?float3(.49,.465,.431):
                m==2?float3(.066,.073,.088):m==3?float3(.012,.015,.019):
                m==4?float3(.138,.155,.16):base;
            if(m<5){
                base=metal+scuff*float3(.058,.051,.047);
                rough=clamp(.338+.213*(film-.44)+.154*(grain-.51)-.126*scuff+.041*seam,.22,.61);
                f0=mix(float3(.061,.067,.077),float3(.174,.177,.189),.43*mill+.56*scuff)*(m==3?.36:1.);
            }
            if(m==6)base=float3(.73,.349,.041);
        }
        if(hull==14){
            float turned=fbm(nz,a.local*float3(83.,.77,.77));
            tones=.954+(tones-1.)*.147+.41*(turned-.48);
            base*=float3(.81,.843,.92)*(.82+.43*metalgrain);
            rough=.22+.137*turned;
            f0*=1.53;
        }
        if(hull==5||d77){
            tones=.969+(tones-1.)*.25;
            base*=float3(.78,.86,.99)*(.83+.31*metalgrain);
            rough-=.041;
            if(m==7){tones=1.;rough=.148;}
        }
        if(hull>=77&&hull<=80&&m<=7){
            float touch=fbm(nz,a.local*float3(5.49,1.19,2.476));
            float sand=fbm(nz,a.local*float3(17.3,4.27,6.1)+7.1);
            float dusty=saturate(touch*.776+sand*.712-.32)*exp(-1.48*max(0.,a.local.y-.46));
            if(m==0)base=mix(float3(.076,.081,.059),float3(.242,.264,.162),touch);
            if(m==2)base=float3(.066,.068,.059);
            if(m==3||hull==78)base=mix(float3(.020,.021,.019),base,.32);
            if(m<7)base+=float3(.171,.134,.072)*dusty;
            if(m==7){base=float3(.009,.025,.025);f0=.091;rough=.183;}
            else rough=.486+.13*sand;
            tones=1.+.153*(material.y-.5)+.111*(detail.y-.5);
        }
        if(d77&&m<=7){
            float patina=fbm(nz,a.local*float3(.676,5.306,2.27)+17.871);
            float rubbed=smoothstep(.644,.84,.41*patina+.41*metalgrain+.18*detail.y);
            float edge=1.-smoothstep(.054,.141,abs(material.x-.433));
            if(m==0)base=mix(float3(.092,.103,.081),float3(.293,.314,.224),patina);
            if(m==2)base=float3(.064,.079,.068);
            if(m==4)base=float3(.119,.137,.123);
            if(m<=4)base+=float3(.124,.119,.115)*(.267*edge+.466*rubbed);
            if(m<=4)rough=.417+.167*(patina-.46)+.109*(detail.y-.5);
            if(m==7){base=float3(.006,.031,.039);rough=.137;f0=.073;}
            if(o.state.x>.0001){
                float centered=hull==11?distance(a.local*float3(.476,1.,.923),float3(.631,1.71,o.state.z==1.?4.317:-4.317)):0.;
                float fracture=saturate((hull>=91?.82:.396)+(patina-.47)*.62)*(1.-smoothstep(.71,5.86,centered));
                float fire=fbm(nz,a.local*1.731+g.forward.w*.341);
                float coal=o.state.x*fracture;
                base*=1.-coal*.804;
                rough+=coal*.281;
                emit+=float3(2.239,.366,.022)*coal*smoothstep(.614,.801,fire);
            }
            tones=.964+.226*(material.y-.5)+.171*(detail.y-.51)-.19*(1.-smoothstep(.16,.43,material.x));
        }
        rough=clamp(rough+(.5-material.z)*(berth?.071:.33)+(.52-dirt)*.17,.145,.78);
        base*=max(.13,tones)*(warship||berth?.882+dirt*.232:.63+dirt*.74);
        ao=saturate(.052+1.93*material.x)*saturate(.54+1.01*detail.x);
        if(warship||berth)ao=.56+.44*ao;
        float strength=boarding?.014:berth?.0033:(hull==5||d77)?.014:warship?.057:small?.039:capital?(m==13?1.4:.68):.14;
        n=normalize(n-clamp(perturb*strength,-.49,.49));
        if(m!=8&&m<20&&!small&&!berth){
            emit+=material.w*(covenant?float3(.42,.59,.903):float3(.83,.73,.55))*.71;
            if(capital&&m==13)emit+=detail.w*float3(.74,.9,1.25)*1.6;
        }
    }
    float sh,skyAccess=1.,rimAccess=1.;
#ifdef SUIT_RAYS
    if(portrait&&g.orbitalSample>0&&!suit&&hull!=9){
        // The same Sun subtends a little over half a degree at every
        // ship. The contact edge of a hatch stays sharp, a distant
        // frigate projects a soft, travelling shadow on a cruiser.
        float2 star=fract(hash33(float3(floor(a.pos.xy),91.79)).xy+float(g.orbitalSample)*float2(.75487766,.56984029));
        float epsilon=clamp(length(a.p)*.00000134,.0031,.182);
        float3 start=a.p+(.81*actual+.24*n)*epsilon;
        float3 key=diskLight(l,.004655,star);
        sh=dot(n,l)>-.005?visibility(parts,start,key,126000.,closeBay?11u:8u):0.;
        // Diffuse occlusion and a separate glossy lobe sample the sky
        // and Earth. Do not re-use the solar shadow for indirect light.
        float2 sky=fract(star.yx+float2(.431,.517));
        float azimuth=sky.x*(2.*PI_);
        float3 scatter=normalize(n+float3(cos(azimuth)*sqrt(4.*sky.y*(1.-sky.y)),2.*sky.y-1.,sin(azimuth)*sqrt(4.*sky.y*(1.-sky.y))));
        float radius=small?8.:(capital?161.:58.);
        skyAccess=visibility(parts,start,scatter,radius*(.31+.82*star.y),8u);
        float3 glossy=diskLight(reflect(-v,n),max(.021,rough*rough),fract(star+float2(.37,.611)));
        rimAccess=visibility(parts,start,glossy,radius*4.,8u);
    }else
#endif
    sh=coast.x>=0.?coast.x:shadowing(sm,a.p,n,g);
#ifdef SUIT_RAYS
    if(release){
        float3 key=diskLight(l,.004655,fract(xi+float2(.299,.818)));
        float access=visibility(parts,origin,key,39.,19u);
        sh=mix(sh,access,portWeight);
    }
#endif
    float3 al=base*value;
    float3 keyColor=mix(sol,float3(.975,.975,1.),capital?.93:.69);
    if(closeBay&&hull==41&&a.local.z<2.231)keyColor*=float3(.943,1.084,1.231);
    float fill=1.;
    if(g.gate.z>0.&&(closeBay||suit||hull==9)){
        float track=g.gate.x;
        float body=abs(dot(n,normalize(o.x.xyz)));
        float deck=closeBay&&hull==41?smoothstep(.43,.925,dot(n,normalize(o.y.xyz))):0.;
        float strength=closeBay?mix(2.34,1.81,deck):suit?1.41:.612;
        keyColor*=mix(float3(1.),float3(.916,1.067,1.15)*strength,track);
        // Polished plates still return a narrow glint at grazing incidence,
        // but the brushed finish scatters the core of the reflection.
        if(deck>0.)rough=mix(rough,max(.614,rough),deck*track);
        if(closeBay)keyColor*=1.+body*track*3.9;
        fill=1.-(suit?.745:hull==9?.981:.866)*g.gate.z;
    }
    float3 lit=brdf(n,v,l,al,f0,rough)*sh*keyColor*g.sun.w;
    if(g.gate.z>0.&&closeBay&&hull==41){
        lit=mix(lit,lit/(1.+.317*lit),g.gate.z);
    }
    bool remnant=(hull==4||hull==24)&&o.path.w<-.5&&o.hit.w>0.&&abs(o.hit.x+72.)<.02;
    float rangeToEye=length(g.eye.xyz-a.p);
    float shadowBay=berth?1.-smoothstep(52.,129.,rangeToEye):0.;
    float shadowBell=remnant?1.-smoothstep(1980.,3330.,rangeToEye):0.;
    for(int i=0;i<g.nlights;i++){
        float3 d=lamps[i].pos.xyz-a.p;float r=lamps[i].pos.w;
        float att=sq(r)/(dot(d,d)+.095*sq(r));
        float influence=max(max(lamps[i].energy.r,lamps[i].energy.g),lamps[i].energy.b)*att;
        if(influence<.000009||dot(n,d)<=0.)continue;
        att*=smoothstep(.000009,.000061,influence);
        float reach=1.;
#ifdef SUIT_RAYS
        if(castHere&&dot(n,d)>0.&&att>.004){
            float lengthToLight=length(d);
            float radius=clamp(r/lengthToLight*.086,.046,.285);
            float3 dir=diskLight(d/lengthToLight,radius,fract(xi+float2(.239,.712)*(float(i)+1.)));
            reach=.055+.945*visibility(parts,origin,dir,max(.001,min(2.55,lengthToLight-.00048)),3u);
            if(release)reach*=1.-.967*portWeight*(1.-visibility(parts,origin,dir,max(.001,min(18.7,lengthToLight-.00048)),16u));
        }else if(portrait&&g.orbitalSample>0&&(shadowBay+shadowBell>0.)&&influence>.003){
            // Let the aperture and moving blast doors cast the incoming
            // light. A flaring fuel line also sees both sides of a baffle.
            float D=length(d);
            float extent=berth?.11:.168;
            float spread=clamp(r*extent/D,.027,.394);
            float2 xi=fract(hash33(float3(floor(a.pos.xy),float(i)*7.11)).xy+
                float(g.orbitalSample)*float2(.75487766,.56984029));
            float3 dir=diskLight(d/D,spread,xi);
            float bias=berth?.00086:.0054;
            float3 start=a.p+actual*bias+.46*n*bias;
            float f=visibility(parts,start,dir,max(.001,D-max(bias,r*.131)),berth?19u:32u);
            reach=1.-(berth?(closeBay?.954:.84)*shadowBay:.748*shadowBell)*(1.-f);
        }
#endif
        lit+=brdf(n,v,normalize(d),al,f0,max(.28,rough))*att*lamps[i].energy.rgb*reach*fill;
    }
    float nl=saturate(dot(n,g.planet.xyz)*.5+.5);
    float3 reflected=reflect(-v,n);
    float fr=pow(saturate(1.-dot(v,n)),4.);
    float earthshine=smoothstep(cos(g.planet.w+rough*1.6),1.,dot(reflected,g.planet.xyz));
    float3 amb=float3(.027,.037,.068)+float3(.106,.227,.409)*nl*nl;
    if(capital)amb*=float3(.97,.81,1.06);
    if(hull==5||d77){
        // Cold light scattered by the Earth's disk catches the ventral armour.
        float3 below=normalize(float3(-.39,-.86,.30));
        amb+=float3(.18,.272,.48)*saturate(dot(n,below))+.043;
        if(m==7){
            float fres=pow(1.-saturate(dot(v,n)),3.);
            al*=.37;
            float limb=dot(reflected,below);
            float ice=fbm(nz,reflected*5.+float3(117.,0.,0.));
            emit+=float3(.035,.088,.188)*(.34+fres*1.72)*(smoothstep(-.63,-.18,limb)*(.47+.82*ice)+.23);
        }
    }
    float re=dot(reflected,g.planet.xyz);
    float ring=exp(-abs(re-cos(g.planet.w))/(.013+.12*rough));
    float shine=earthshine*(.11+.15*nl)+ring*.134*nl;
    float3 spec=mix(f0,float3(.73),fr)*(.012*cold+shine*float3(.47,.7,1.)+keyColor*pow(saturate(dot(reflected,l)),23.)*.364*sh);
    if(m>=44&&m<=49&&m!=46&&g.probe>0){
        constexpr sampler paint(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
        float3 live=panorama.sample(paint,reflected,level(rough*6.11+1.52)).rgb;
        spec+=live*(f0+.51*fr)*(m==49?.29:.653);
        if(g.furnace.w>.0){
            float3 indirect=panorama.sample(paint,n,level(5.8)).rgb;
            spec+=g.furnace.w*live*(f0+.39*fr)*(m==49?.19:.526);
            lit+=g.furnace.w*indirect*al*.714;
        }
        lit*=.83;
    }
    if(o.hit.w>0.&&o.state.w!=-8.&&m>=20&&m<30&&(hull!=2||o.seams[0].w<=0.||burn>.1)){
        float trip=hash33(floor(a.local/49.)).x;
        emit*=1.-smoothstep(trip*3.,trip*3.+.07,o.state.z);
        base*=.16;f0*=.24;
    }
    if((hull==77||hull==78)&&m==20)emit=float3(4.99,4.56,2.51);
    if(d77&&m==26){
        bool front=hull<88;
        float off=front?.841:.656;
        float xz=abs(abs(a.local.z)-(front?6.70:5.43))-off;
        float y=a.local.y-(front?1.619:1.854);
        float radius=length(float2(xz,y))/(front?.518:.431);
        float f=fbm(nz,a.local*4.71+float3(g.forward.w*6.,1.,.131));
        float centre=1.-smoothstep(.184,.94,radius);
        float annulus=exp(-sq((radius-.744)*8.13));
        float vane=cos(17.*atan2(y,xz)+g.forward.w*4.);
        float heat=saturate(centre*.946+f*.349+annulus*(.271+.143*vane));
        emit=mix(float3(2.418,.489,.071),float3(8.931,4.711,1.881),heat)*o.state.y;
    }
    if((hull==16||hull==17)&&m>=20)emit*=.39;
    if(closeBay&&a.local.z<0.){
        float shadow=hull==41?smoothstep(.187,4.97,-a.local.z):0.;
        amb*=.418-.281*shadow;
        spec*=.626-.431*shadow;
    }else if(berth&&a.local.z<0.){amb*=.54;spec*=.683;}
    if(warship&&m==23)emit*=float3(.66,.39,.34);
    if(hull==2&&o.state.w== -714.&&m!=26)emit*=1.-.984*smoothstep(1.,3.7,o.state.x);
    if(hull==4&&m>=68){
        // The flare lights the cheek of the bell, with only scattered
        // light reaching the low-contrast metal deep inside it.
        float back=1.-smoothstep(.09,.79,abs(dot(n,normalize(o.x.xyz))));
        float baffle=(.14+.34*back)*(m==69?1.3:1.);
        lit*=baffle;spec*=.26+.54*back;
    }
    if(hull==4&&m==26)emit*=float3(.36,.53,.71);
    if(hull==3&&m==26)emit=float3(12.4,2.11,.27)*o.state.y;
    if(warship&&m==20)emit*=.61;
    if(warship&&m==21)emit*=float3(.91,.78,.39);
    if(warship&&m<20){
        spec+=float3(.079,.12,.192)*pow(saturate(1.-dot(n,v)),3.)*(.1+.51*nl+.34*sh);
        amb*=1.131;
    }
        if(hull==44&&m>=44){
        float3 mm=a.local*1000.;
        float rim=1.-smoothstep(.13,.91,abs(mm.z)*.00639);
        float shade=1.-.84*smoothstep(39.,83.,mm.y)*smoothstep(31.,108.,mm.x)*(1.-smoothstep(74.,103.,mm.y));
        float lip=(m==46?.41:1.)*shade;
        ao*=lip;
        if(m==46)emit*=.764+.236*shade;
        if(m==47&&mm.y<-48.)spec*=.42;
    }
#ifdef SUIT_RAYS
    if(release){
        float occlusion=(1.-roomAccess)*portWeight;
        spec*=(1.-.763*occlusion);
        amb*=1.-portWeight*.54;
        lit*=1.-.517*occlusion;
        if(m==46)emit*=1.-.612*occlusion;
    }
    if(bridge && castHere){
        float receiver=1.-smoothstep(4.,6.3,distance(a.local,float3(24.,48.36,1.56)));
        lit*=mix(1.,.46+.54*roomAccess,receiver);
        spec*=mix(1.,roomAccess,receiver);
        amb*=mix(1.,roomAccess,receiver);
    }
#endif
    if(suit){
        spec*=reflectionAccess*(.29+.71*roomAccess);
        amb*=roomAccess;
        lit*=.83+.17*roomAccess;
        if(m==46)emit*=.68+.32*reflectionAccess;
    }
    if(g.sky.x>2.){
        float3 upper=equator(reflected,l);
        if(d77&&m==7){
            float air=smoothstep(.019,.29,reflected.y);
            float3 hue=mix(float3(.16,.281,.332),float3(.49,.666,.684),air);
            float cloud=fbm(nz,reflected*12.81);
            emit=hue*(.243+.471*air)*upper*(.736+.451*cloud)*(.367+1.41*fr);
        }
        spec+=upper*f0*(.16+.65*saturate(.65+reflected.y));
        amb+=mix(float3(.268,.203,.129),float3(.54,.643,.72),n.y*.5+.5);
        lit*=float3(1.11,.986,.832);
        amb*=.217+.783*coast.y;
        spec*=.179+.821*coast.y;
        if(m==7)emit*=.231+.769*coast.z;
    }
    if(g.gate.w>0.&&(suit||hull==9||closeBay)){
        // A dark-adapted room. Retain specular edges on the plate
        // and the two pairs of running lights under the visor.
        float room=g.gate.w;
        float3 keep=suit?float3(.497,.576,.637):hull==9?float3(.431,.49,.593):float3(.062,.078,.096);
        float red=smoothstep(.01,.19,lit.r-1.84*lit.g);
        lit*=mix(float3(1.),mix(keep,float3(1.29,.84,.79),red),room);
        spec*=mix(float3(1.),keep,room);
        amb*=mix(float3(1.),keep,room);
        if(hull==44&&m==46)emit*=mix(float3(1.),float3(.886,1.121,.656),room);
        if(hull==44&&m==50)emit*=1.+3.46*room;
        if(hull==44&&m==44)spec+=room*.051*max(0.,-a.local.y*12.)*
            float3(.57,.76,.741)*saturate(dot(n,normalize(o.x.xyz)));
    }
    if(g.gate.z>0.&&(closeBay||suit||hull==9)){
        float shade=g.gate.z;
        float axis=saturate(dot(n,l));
        float rim=pow(1.-saturate(dot(v,n)),3.);
        amb*=1.-(suit?.39:.714)*shade;
        spec*=1.-(suit?.491:hull==9?.954:.829)*shade;
        emit*=1.-(suit?.39:hull==9?.89:.98)*shade;
        // An edge on the plates where the sky peeks around the bay.
        float3 solar=float3(.71,.88,1.)*rim*shade*(.021+axis*.613*sh);
        if(suit||hull==9)spec+=solar*(.33+reflectionAccess*.67);
        if(hull==9){
            spec+=shade*float3(.012,.021,.047)*(.06+.39*saturate(-n.y))
                  *(.23+.91*reflectionAccess)*(.34+.66*roomAccess);
        }
        if(closeBay&&hull==41){
            float post=1.-smoothstep(1.34,1.51,max(abs(a.local.z+2.301),abs(a.local.x+3.594)));
            float shoulder=smoothstep(.31,.87,dot(n,normalize(o.x.xyz)));
            float kick=g.gate.x*post*shoulder*(.31+.69*skyAccess);
            spec+=kick*float3(1.98,2.53,2.88);
        }
    }
    amb*=.31+.69*skyAccess;
    spec*=.23+.77*rimAccess;
    float3 color=(ao*(lit*(.72+.28*shelter)+(al*amb*.62+spec)*shelter)+emit*value)*(1.-.94*burn)+damageGlow;
    if(g.furnace.z>0.){
        float inside=g.furnace.z;
        if(hull==54)color*=1.-inside*float(m<20?.63:.52);
        if(hull==56){
            float front=1.-smoothstep(4.,17.,abs(a.local.y));
            float arc=.47+.53*saturate(dot(n,normalize(float3(399,0,0)-a.p)));
            color+=float3(.196,.284,.912)*sq(front)*arc*3.17;
        }
        if(hull==55)color*=1.-inside*float(m==20?.31:m<20?.937:.76);
        if((hull==9||hull==22)&&m==38)color*=.086+.914*smoothstep(.016,.27,o.state.x);
        else if(hull==9||hull==22)color*=1.-inside*.41;
    }
    if(g.furnace.x>0.&&g.probe<0)color=furnace(color,-v,length(g.eye.xyz-a.p),g,nz);
    return float4(color,1.);
}
// Anti-spall laminate. This is drawn over the room with premultiplied
// transmission. Both faces share the sky's polar coordinates and ephemeris.
fragment float4 laminate(Interp a[[stage_in]],constant Globals &g[[buffer(1)]],
                         constant Object &o[[buffer(2)]],texture3d<float> nz[[texture(4)]],
                         texture2d<float> earth[[texture(9)]]){
    float3 v=normalize(g.eye.xyz-a.p),n=normalize(o.z.xyz);
    if(dot(v,n)<0.)n=-n;
    float3 p=a.local;
    float scuff=fbm(nz,p*float3(83.,46.,1.));
    float dust=fbm(nz,p*float3(4.11,9.38,1.));
    float burr=fbm(nz,float3(64.*p.x,564.*(p.y-.184*p.x),.63));
    float line=smoothstep(.666,.777,.722*burr+.278*scuff);
    float3 d=reflect(-v,normalize(n+o.x.xyz*.005*(scuff-.51)+o.y.xyz*.012*(dust-.49)));
    float angle=pow(saturate(1.-dot(v,n)),4.);
    float3 centre=normalize(g.planet.xyz);
    float3 colour=float3(.015,.037,.067)+float3(.016,.024,.033)*dust;
    float3 ray=(d*dot(d,centre)-centre)/max(.01,sin(g.planet.w));
    float r=length(ray);
    if(dot(d,centre)>0.&&r<1.067&&g.planet.w>.001){
        float3 normal=normalize(ray-d*sqrt(max(0.,1.-dot(ray,ray))));
        float3 north=g.pole.xyz,east=g.east.xyz;
        float lc=cos(g.east.w),ls=sin(g.east.w);
        float3 zero=-centre*lc-north*ls,ax=north*lc-centre*ls;
        float lon=atan2(dot(normal,east),dot(normal,zero))+g.pole.w;
        float lat=asin(clamp(dot(normal,ax),-1.f,1.f));
        float2 uv=float2(.5+lon/(2.*PI_),.5-lat/PI_);
        float4 land=earth.sample(repeatTex,uv,level(4.31));
        float3 bounce=mix(land.xyz*float3(.374,.611,.947),float3(.751,.883,1.08),land.w);
        colour+=bounce*(.321+.655*saturate(dot(normal,g.sun.xyz)))*(1.-smoothstep(.992,1.008,r));
        colour+=float3(.22,.52,1.14)*exp(-abs(1.-r)*92.);
    }
    colour+=float3(.57,.811,1.04)*pow(saturate(dot(d,g.sun.xyz)),191.)*1.31;
    colour*=.77+.29*dust+.13*scuff;
    float reflected=.134+.38*angle+.011*line;
    return float4(colour*reflected+float3(.017,.037,.064)*(.367+.613*line),.816+.14*angle+.036*scuff);
}

fragment float4 ripple(Interp a[[stage_in]],constant Globals &g[[buffer(1)]],constant Object &o[[buffer(2)]],texture3d<float> nz[[texture(4)]]){
    float t=o.state.x;
    float span=o.hit.w;
    float3 p=a.local-o.hit.xyz;
    float d=length(p)/span;
    bool collapse=o.state.w>0.;
    float3 dir=normalize(g.eye.xyz-a.p);
    float grazing=pow(1.-saturate(abs(dot(normalize(a.n),dir))),2.92);
    // Rolling filaments run in hull coordinates. They light the crown
    // and tucked-under fins, including the concave spaces between them.
    float3 uv=a.local/span;
    float x=fbm(nz,uv*31.7+float3(t*.89,0.,-.19*t));
    float y=fbm(nz,uv*111.+x*.41+float3(3.,t*.72,0.));
    float silk=pow(saturate(1.-abs(.76*x+.24*y-.528)*13.8),3.);
    float dist=d+.038*(x-.5)+.014*(y-.5);
    float velocity=collapse?1.62:.947;
    float sweep=dist-t*velocity;
    float wave=exp(-sq(sweep*29.))+.37*exp(-sq((dist-t*velocity*.81-.023)*43.));
    float tail=smoothstep(-.07,.23,t*velocity-dist);
    float corona=exp(-sq(d*5.67));
    float front=exp(-abs(sweep)*6.47);
    float lit=smoothstep(0.,.032,t)*(1.-smoothstep(.26,1.,t));
    float power=wave*(.136+.241*y+.33*silk)+corona*(.76+1.49*silk)+
        front*(.087+.65*silk+.62*grazing)+tail*(.018+.43*grazing+.193*silk);
    if(collapse)power+=.074+.48*grazing+.211*silk;
    float3 c=mix(float3(.073,.208,.91),float3(.11,1.34,2.32),smoothstep(.38,.72,x));
    c+=float3(.31,.037,.28)*smoothstep(.31,1.,t);
    c=mix(c,float3(1.64,1.49,2.13),saturate(corona*.88+.17*wave));
    for(int i=0;i<3;i++){
        if(o.seams[i].w<.0001)continue;
        float r=length(a.local-o.seams[i].xyz)/o.seams[i].w;
        power*=smoothstep(.74,1.,r);
        power+=exp(-sq((r-1.)*17.))*.51;
    }
    float attenuation=collapse?.69:1.;
    if(o.state.z==1.&&!collapse)attenuation=.63;
    if(o.state.z==2.)attenuation=1.47;
    return float4(c*power*lit*o.state.y*attenuation,0.);
}

// Object identifiers used by the offline through-the-lens checks. Full
// occlusion, lens, camera shake and motion evaluation, no light or effects.
fragment float4 visibleID(Interp a[[stage_in]],constant Object &o[[buffer(2)]]){
    return float4(o.y.w,0.,0.,1.);
}
