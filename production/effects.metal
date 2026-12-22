// All emitters are depth-tested at scene scale before lens integration.
// Type 2 and 4 integrate through an evolving turbulent volume in the billboard's local frame.
struct Spot {float4 pos [[position]];float2 uv;float4 color,pr;float age;};
vertex Spot sprite(device const Fx *a[[buffer(0)]],constant Globals &g[[buffer(1)]],uint i[[vertex_id]],uint k[[instance_id]]){
    Fx f=a[k];
    float2 uv=float2((i==0||i==3||i==5)?-1:1,(i<2||i==3)?-1:1);
    float3 x=g.right.xyz,y=g.up.xyz;
    float3 p=f.a.xyz+(x*uv.x+y*uv.y)*f.a.w;
    int type=int(f.params.x);
    if(type>=13)return {float4(2.,2.,0.,1.),uv,0.,0.,0.};
    if(type==1||type==3||type==6||type==11){
        float3 delta=f.b.xyz-f.a.xyz;
        p=mix(f.a.xyz,f.b.xyz,uv.x*.5+.5)+normalize(cross(delta,f.a.xyz-g.eye.xyz))*uv.y*f.a.w;
    }
    if(type==5)p=f.a.xyz+(x*uv.x+y*uv.y*f.params.z)*f.a.w;
    // When entering the carrier we raymarch through the burning
    // volume. Large remote lobes are only valid in the distance.
    // Roll over to the 3-D field well before a lobe crosses the lens.
    float4 energy=f.color;
    if(g.furnace.x>0.&&f.a.w>2.&&(type==0||type==2||type==4||type==10)){
        float plane=dot(f.a.xyz-g.eye.xyz,g.forward.xyz);
        float near=1.-smoothstep(.116,.862,plane/f.a.w);
        float k=1.-near*smoothstep(2.,12.,f.a.w)*g.furnace.x;
        if(type==0)energy.xyz*=k;
        else energy.w*=k;
    }
    return {project(p,g),uv,energy,f.params,f.b.w};
}
float ignite(texture3d<float> vol,float3 p,float age,float seed){
    float3 q=p*(3.1+age*2.)+float3(seed*1.247,seed*3.227,seed*2.317);
    float3 r=q+age*1.73;
    float3 warp=float3(n3(vol,r),n3(vol,r+21.7),n3(vol,r.yzx-23.6))-.5;
    float3 flow=q+.78*warp;
    float v=n3(vol,flow)*.51;
    flow=flow.yzx*2.23-age*1.84;
    v+=n3(vol,flow)*.27;
    flow=flow.zxy*2.13+age*1.79;
    v+=n3(vol,flow)*.145+n3(vol,flow*2.4)*.075;
    return v;
}
fragment float4 scatter(Spot a[[stage_in]],constant Globals &g[[buffer(1)]],texture3d<float> nz[[texture(0)]]){
    int mode=int(a.pr.x);
    float2 uv=a.uv;
    float d=length(uv),t=uv.x*.5+.5,q=abs(uv.y),aux=a.color.a,age=a.age,seed=a.pr.y;
    float3 c=a.color.rgb;
    if(mode==0){
        float light=max(0.,exp(-d*d*6.8)-.00112);
        return float4(c*(light+aux*exp(-d*d*85.)),0.);
    }
    if(mode==1){
        float bright=mix(1.,1.-t,aux);
        return float4(c*max(0.,exp(-uv.y*uv.y*7.)-.001)*bright,0.);
    }
    if(mode==11){
        float u=t*aux-age*31.;
        float turbulence=fbm(nz,float3(u,uv.y*2.47,age*6.01));
        float curl=uv.y+.065*sin(u*2.)*(turbulence-.3)+.148*(turbulence-.46);
        float w=abs(curl)/(.42+.923*turbulence);
        float filaments=exp(-18.*w*w)*(.65+turbulence*.91);
        float hot=exp(-69.*w*w);
        float outside=exp(-7.*q*q);
        return float4(c*(.461*outside+1.47*filaments)+float3(.91,.94,.91)*c.g*.721*hot,0.);
    }
    if(mode==5){
        float ray=(.82*exp(-q*q*14.)+.18*exp(-q*q*3.5))*pow(1.-abs(uv.x),2.);
        return float4(c*ray,0.);
    }
    if(mode==3||mode==6){
        float u=t*aux-age*3.;
        float n=fbm(nz,float3(u,uv.y*2.,seed));
        float scale=mode==6?1.-t*.92:.19+t*.81;
        float side=q/(scale+.02);
        float amp=exp(-3.*side*side);
        float w=mix(.6,1.37,n);
        float decay=pow(1.-t,mode==6?2.:1.37);
        float power=mode==6?1.+.43*pow(max(0.f,cos(16.*sqrt(t))),3.):1.;
        float v=smoothstep(.18,.64,n+.17-side*.38)*amp*decay;
        return float4(c*(v*.81+amp*w*.45*decay)*power,0.);
    }
    if(d>1.)discard_fragment();
    if(mode==9){
        // Edge and veils of the confinement field between the vanes.
        float3 p=float3(uv*4.61,age*.661);
        float flow=fbm(nz,p+float3(0.,age*.33,0.));
        float filaments=fbm(nz,p.zxy*2.14+flow*.71);
        float v=d+.47*(flow-.5)+.14*(filaments-.5);
        float core=1.-smoothstep(.29,.71,v),corona=1.-smoothstep(.06,.971,d);
        float strands=pow(saturate(filaments*1.37),4.);
        float3 t=mix(float3(.298,.347,1.26),float3(.77,.82,1.3),core);
        float3 puff=t*(core*(14.+31.*strands)+corona*strands*3.5);
        return float4(c*puff,0.);
    }
    if(mode==7){
        float swell=fbm(nz,float3(uv*4.3,age*.51+seed));
        float fine=fbm(nz,float3(uv*18,age*.86+seed));
        float distort=(swell-.5)*.47+(fine-.5)*.21;
        float radius=d+distort;
        float rim=exp(-sq((radius-.63)*32.));
        float turn=exp(-sq((radius-.53)*8.));
        float col=smoothstep(.17,.76,fine);
        float3 foam=mix(float3(.098,.24,.67),float3(.49,.74,1.24),col);
        float3 x=(foam*(.54*rim+turn*.32)+pow(saturate(col),4.)*turn)*saturate((1.-d)*7.);
        return float4(c*x,0.);
    }
    float z=sqrt(max(0.,1.-d*d));
    float3 glow=0.;
    float transmit=1.;
    float jitter=hash33(float3(floor(a.pos.xy),g.env.w)).r;
    int steps=mode==4?11:mode==12?14:22;
    float dt=2.*z/float(steps);
    for(int j=0;j<steps;j++){
        float3 p=float3(uv,z-(float(j)+jitter)*dt);
        float r=length(p);
        if(r>.97)continue;
        float f=ignite(nz,p,age,seed);
        float shell=1.-r;
        float den=smoothstep(.13,.61,shell+(f-.55)*1.53);
        float alpha=1.-exp(-den*dt*(mode==4?2.1:7.8));
        if(mode==12){
            // Street dust and dirty exhaust, with the lit edge following
            // the same sun as the hard shadows on the buildings.
            float3 dir=float3(dot(g.right.xyz,g.sun.xyz),dot(g.up.xyz,g.sun.xyz),-dot(g.forward.xyz,g.sun.xyz));
            float roll=.519+.467*dot(p,dir)+.68*(f-.43);
            float scattering=.29+.78*smoothstep(.01,1.074,roll);
            float3 light=mix(float3(.781,.867,.946),float3(1.079,.928,.737),saturate(roll))*scattering;
            float tau=saturate(1.-exp(-den*dt*3.81*aux));
            float rim=1.34*sq(saturate(f+.38*roll))*sq(saturate(r));
            glow+=transmit*tau*c*(light+rim*float3(.771,.681,.54));
            transmit*=1.-tau;
        }else if(mode==10){
            // Superheated armour. Preserve small cold gaps between
            // incandescent folds as the same gas expands and cools.
            float temp=saturate(shell*.33+f*1.73-.396-age*.376);
            float edge=4.*saturate(den)*(1.-saturate(den));
            float3 rim=mix(float3(.073,.019,.012),float3(1.,.359,.087),smoothstep(.071,.46,temp));
            rim=mix(rim,float3(1.021,.974,.903),smoothstep(.33,.73,temp));
            float glare=.035+pow(temp,4.)*21.+max(0.,edge)*temp*1.18;
            float opacity=alpha*smoothstep(.032,.42,f)*(1.-smoothstep(.61,1.47,age));
            glow+=transmit*opacity*c*glare*rim*aux;
            transmit*=1.-opacity*min(1.,aux);
        }else if(mode==4){
            glow+=c*transmit*alpha*(.08+1.3*f)*aux;
            transmit*=1.-alpha*min(1.,aux);
        }else{
            float temp=saturate(shell*.62+f*1.26-age*.86-.22);
            float3 light;
            if(a.pr.z<.5){
                float3 hot=mix(float3(.065,.006,.001),float3(1.,.13,.008),smoothstep(.04,.39,temp));
                hot=mix(hot,float3(1.,.63,.13),smoothstep(.37,.72,temp));
                hot=mix(hot,float3(1.,.94,.77),smoothstep(.71,1.,temp));
                light=hot*(.037+temp*temp*10.)*c;
            }else light=mix(c,c+float3(.96,.8,1.)*1.2*temp*temp,temp)*(.04+temp*temp*7.);
            glow+=transmit*alpha*(light+.02*float3(.82,.82,.94)*f)*aux;
            transmit*=1.-alpha*min(1.,aux);
        }
        if(transmit<.012)break;
    }
    return float4(glow,1.-transmit);
}


// A jet occupies an ellipsoid between two sockets on the wreck. A bound
// supplies coverage only. The surface of the emitter and its plume are
// integrated in space along each ray, right up to the opaque hull.
struct GasFace {float4 pos [[position]];uint index [[flat]];};
vertex GasFace boundGas(device const Fx *a[[buffer(0)]],constant Globals &g[[buffer(1)]],
                        uint i[[vertex_id]],uint k[[instance_id]]){
    Fx f=a[k];
    float2 lo=float2(1.),hi=-lo;
    float w=f.a.w;
    for(int j=0;j<2;j++){
        float4 c=project(j==0?f.a.xyz:f.b.xyz,g);
        if(c.w+w<.24)continue;
        if(c.w<w+.24){lo=-1.;hi=1.;break;}
        float2 d=w*float2(1.,g.aspect)/g.eye.w;
        float2 a0=c.xy-d,b0=c.xy+d;
        lo=min(lo,min(a0/(c.w-w),a0/(c.w+w)));
        hi=max(hi,max(b0/(c.w-w),b0/(c.w+w)));
    }
    bool x=i==0||i==3||i==5,y=i<2||i==3;
    if(any(hi<lo))return {float4(2.,2.,0.,1.),k};
    return {float4(clamp(float2(x?lo.x:hi.x,y?lo.y:hi.y),-1.,1.),0.,1.),k};
}
// Integrate the exhaust between its near cap and the final expansion fan.
// The core stays round on a beam view, and foreshortens continuously all
// the way to looking into the engine. No facing cards cross the aperture.
float4 exhaust(Fx jet,float3 v,float3 axis,float L,float wall,float3 eye,float jitter,texture3d<float> nz){
    float3 q=eye-jet.a.xyz;
    float along=dot(q,axis),slope=dot(v,axis);
    float3 from=q-axis*along,u=v-axis*slope;
    float R=jet.a.w;
    float aa=dot(u,u),bb=dot(from,u),cc=dot(from,from)-R*R;
    float h=bb*bb-aa*cc;
    if(aa<1.e-9&&cc>=0.)return 0.;
    if(h<=0.&&aa>=1.e-9)return 0.;
    float s=sqrt(max(0.,h));
    float enter=max(.24,(-bb-s)/max(aa,1.e-10));
    float leave=min(wall,(-bb+s)/max(aa,1.e-10));
    if(aa<1.e-9){enter=.24;leave=wall;}
    if(abs(slope)>.000001){
        float x=-along/slope,y=(L-along)/slope;
        enter=max(enter,min(x,y));
        leave=min(leave,max(x,y));
    }else if(along<0.||along>L)return 0.;
    if(leave<=enter)return 0.;
    float stretch=.68+.86*slope*slope;
    float phase=jet.b.w*2.783;
    float seed=jet.params.y;
    float dt=(leave-enter)/17.;
    float brightness=0.;
    for(int j=0;j<17;j++){
        float d=enter+(float(j)+jitter)*dt;
        float t=(along+slope*d)/L;
        float3 side=(from+d*u)/R;
        float r=length(side);
        float alongJet=t*8.6-phase;
        float g=n3(nz,float3(side.xy*3.3,alongJet+17.)+side.zxy*3.81+seed);
        float n=g*.7+n3(nz,side*13.31+axis*alongJet*5.9+seed)*.3;
        float cone=.744-.557*t+.104*sin(t*21.)*exp(-4.31*t);
        float turbulent=n-.5;
        float col=r/(cone*(1.+.261*turbulent));
        float central=exp(-2.21*sq(col));
        float hollow=exp(-18.7*sq(col-.716));
        float ion=1.-smoothstep(.28,.979,r);
        float pressure=pow(saturate(.5+.5*cos(31.*sqrt(max(.0,t))+.79*turbulent)),6.);
        float power=.738*central+.087*hollow+.181*ion;
        float density=power*sq(1.-t)*(1.+.57*pressure)*(.843+.57*n);
        brightness+=density*ion;
    }
    float3 light=brightness*(dt/R)*jet.color.xyz/stretch;
    return float4(light,0.);
}
fragment float4 firelight(GasFace s[[stage_in]],device const Fx *jets[[buffer(0)]],
         constant Globals &g[[buffer(1)]],texture3d<float> nz[[texture(0)]],depth2d<float> scene[[texture(1)]]){
    Fx jet=jets[s.index];
    float3 a=jet.a.xyz,b=jet.b.xyz;
    float radius=jet.a.w,age=jet.b.w;
    float3 c=(a+b)*.5;
    float L=length(b-a);
    float3 axis=L>.001?(b-a)/L:float3(0.,0.,1.);
    float3 e=g.eye.xyz-c;
    float3 v=ray(s.pos.xy*float2(g.iw,g.ih),g);
    float wall=.24/max(scene.read(uint2(s.pos.xy)),.00000001)/dot(v,g.forward.xyz);
    float jitter=fract(hash33(float3(floor(s.pos.xy),jet.params.y*.38)).r+.75487766*g.orbitalSample);
    if(int(jet.params.x)==14)return exhaust(jet,v,axis,L,wall,g.eye.xyz,jitter,nz);
    float3 q=e/radius+axis*(dot(e,axis)*(1./(.5*L+radius)-1./radius));
    float3 u=v/radius+axis*(dot(v,axis)*(1./(.5*L+radius)-1./radius));
    float uu=dot(u,u);
    float t=-dot(q,u)/uu;
    float3 mid=q+t*u;
    float h2=1.-dot(mid,mid);
    if(h2<=0.)discard_fragment();
    float h=sqrt(h2/uu);
    float near=max(.24,t-h),far=min(t+h,wall);
    if(near>=far)discard_fragment();
    float seed=jet.params.y;
    float head=jet.color.w;
    float phase=jet.params.z;
    int n=clamp(int(33.*saturate((far-near)*sqrt(uu)*.5)),9,33);
    float dt=(far-near)/float(n);
    float3 sum=0.;
    float transmit=1.;
    for(int i=0;i<n;i++){
        float dist=near+dt*(float(i)+jitter);
        float3 p=q+dist*u;
        float r=length(p),z=dot(p,axis);
        float3 position=p-axis*(phase*.93);
        float f=ignite(nz,position*1.86,phase*.37,seed);
        float g0=n3(nz,position*44.+12.1*f+seed*.39);
        float detail=.19*(g0-.5);
        float foam=1.-r+1.713*(f-.5)+detail;
        float envelope=(1.-smoothstep(.73,.995,r));
        float density=smoothstep(.089,.53,foam)*envelope;
        float roll=f*.93+.07*g0;
        float heat=saturate(.26+.567*foam+.693*(roll-.5)-.141*z-.477*age);
        float edge=4.*density*(1.-density);
        float3 tint=mix(float3(.155,.024,.013),float3(1.,.238,.044),smoothstep(.04,.34,heat));
        tint=mix(tint,float3(1.,.672,.348),smoothstep(.31,.53,heat));
        tint=mix(tint,float3(1.,.944,.869),smoothstep(.469,.734,heat));
        float watts=.032+heat*(.73+edge*1.73)+17.7*pow(heat,3.71);
        float opacity=1.-exp(-density*dt*sqrt(uu)*head*7.81);
        sum+=transmit*opacity*jet.color.rgb*tint*watts;
        transmit*=1.-opacity;
        if(transmit<.006)break;
    }
    return float4(sum,1.-transmit);
}

