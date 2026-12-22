// Finite volume aligned with the Super MAC bore. Trace each shutter sample
// from its own position, stopping at the first depth hit, including the slug.
float3 discharge(float3 scene,float2 uv,float z,constant Globals &g,texture3d<float> vol,float phase){
    float age=g.wakeVolume.w;
    float t=saturate(age/.8);
    float advance=1.-exp(-3.13*age);
    float width=46.+537.*advance;
    float reach=92.+891.*advance;
    float3 origin=g.wakeVolume.xyz+float3(24.+426.*advance,0.,0.);
    float3 radii=float3(reach,width,width);
    float3 eye=(g.eye.xyz-origin)/radii;
    float3 d=ray(uv,g);
    float3 v=d/radii;
    float len=length(v);
    v/=len;
    float b=dot(eye,v),h=b*b+1.-dot(eye,eye);
    if(h<=0.)return scene;
    float nearT=max(0.,-b-sqrt(h)),farT=-b+sqrt(h);
    if(z>0.)farT=min(farT,.24*len/(z*dot(d,g.forward.xyz)));
    if(farT<=nearT)return scene;
    float dt=(farT-nearT)/29.;
    float3 light=0.;
    float transmission=1.;
    float3 plasma=float3(.22,.55,1.25),iceLight=float3(1.03,1.3,1.6);
    float ageScale=(1.-smoothstep(.151,.824,age))*smoothstep(0.,.048,age);
    float jitter=fract(phase*.618034+hash33(float3(floor(uv/float2(g.iw,g.ih)),g.env.w)).r);
    for(int k=0;k<29;k++){
        float3 p=eye+(nearT+dt*(float(k)+jitter))*v;
        float r=length(p);
        if(r>.982)continue;
        float a=ignite(vol,p*1.14-float3(.28*t,0.,0.),.3+age*.78,258.);
        float filament=fbm(vol,p*13.1+float3(-age*9.,8.2,19.3));
        float local=r+(a-.5)*.62+(filament-.5)*.164;
        float waist=length(p.yz)+.19*(filament-.5);
        float front=exp(-sq(7.1*(local-.71)));
        float core=exp(-sq(waist*5.46))*(1.-smoothstep(.27,.96,p.x));
        float mist=(1.-smoothstep(.1,.57,local))*saturate((a-.23)*2.33);
        float outer=1.-smoothstep(.8,.981,r);
        float density=outer*ageScale*(4.91*front+2.4*mist+2.17*core);
        float alpha=1.-exp(-density*dt);
        float hot=saturate((a*.74+filament*.43+front*.13+core*.16)-.33-t*.59);
        float3 layer=mix(plasma*.37,iceLight,smoothstep(.04,.71,hot));
        float energy=(.27+hot*hot*(2.81+4.17*front)+2.51*core)*(.51+filament);
        light+=transmission*layer*energy*alpha;
        transmission*=1.-alpha;
    }
    return scene*transmission+light;
}
