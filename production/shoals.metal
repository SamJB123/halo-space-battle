// Day over the Indian Ocean. Work in the same metre scale as the fleet.
float sq(float);
float3 hash33(float3);
float n3(texture3d<float>,float3);
float fbm(texture3d<float>,float3);
float3 brdf(float3,float3,float3,float3,float3,float);
float3 ray(float2,constant Globals&);
float shadowing(depth2d<float>,float3,float3,constant Globals&);
constexpr sampler coastalWrap(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
float3 equator(float3 d,float3 sun){
    float y=saturate(d.y),cosine=saturate(dot(d,sun));
    float3 blue=mix(float3(.622,.847,.99),float3(.093,.31,.617),sqrt(y));
    float3 aerosol=float3(1.077,.912,.74)*(.48+.59*cosine);
    return mix(blue,aerosol,exp(-6.8*y))+
           float3(1.76,.903,.463)*(.348*pow(cosine,14.)+.264*pow(cosine,114.));
}
float3 monsoon(float3 d,constant Globals &g,texture3d<float> nz){
    float3 l=g.sun.xyz;
    float3 base=equator(d,l);
    float sun=saturate(dot(l,d));
    float t=g.forward.w;
    float3 hot=float3(1.5,1.161,.799);
    if(d.y>-.031){
        float h=max(.043,d.y+.088);
        float3 p=g.eye.xyz+d*((3711.-g.eye.y)/h);
        float3 high=p*float3(.00043,.00218,.00123)+float3(.004*t,0.,.031*t);
        float streak=smoothstep(.44,.74,fbm(nz,high))*smoothstep(.09,.42,h);
        base=mix(base,float3(1.24,1.287,1.36)*(.84+.32*sun),.59*streak);
        // Broken cloud banks with an eroded trailing edge. The second
        // sample looks into the sun from the underside of the same bank.
        float3 q=(g.eye.xyz+d*((1983.-g.eye.y)/h))*float3(.00073,.00113,.00098)
                   +float3(-.0121*t,6.87,.0087*t);
        float seed=n3(nz,q*.358+17.);
        float bank=fbm(nz,q+seed*.437);
        float wool=fbm(nz,q*6.11);
        float edge=.585*bank+.325*seed+.157*wool+.046*n3(nz,q*58.2);
        float dens=smoothstep(.511,.689,edge);
        float alpha=smoothstep(.033,.183,h)*smoothstep(.5,.578,edge);
        float halo=saturate((edge-fbm(nz,q+l*.161))*5.25-.21);
        float3 low=mix(float3(.867,.946,1.057),float3(.208,.253,.356),dens);
        float3 rim=hot*(1.1+1.19*sun)*(1.-.74*dens)*(.41+.751*wool+.51*halo);
        float glow=pow(sun,6.)*4.38*exp(-42.*abs(edge-.543));
        base=mix(base,low*.731+rim+hot*glow,alpha);
        base+=hot*(183.*smoothstep(.99988,.99996,sun)+8.7*pow(sun,671.))*(1.-.97*alpha);
    }
    return base*g.sky.z;
}
// Smouldering districts remain in world space throughout the approach,
// across the counter-angle at the walker and through the descent. March in
// a wind-sheared local cylinder. Test the near and far intersections against
// the depth buffer so smoke remains behind foreground vehicles and rooftops.
float3 citySmoke(float3 c,float3 o,float3 d,float depth,float3 l,float3 air,constant Globals &g,
                 texture3d<float> nz,float jitter){
    constexpr float4 plumes[]={
        float4(5048.,41.,-341.,491.),float4(3892.,31.,2010.,471.),
        float4(1477.,4.,-886.,304.),float4(611.,7.,525.,238.),
        float4(105.,0.,-587.,174.),float4(-359.,8.,-253.,117.),
        float4(-632.,0.,208.,138.),float4(-904.,0.,-401.,152.)};
    float t=g.forward.w;
    float3 advection=float3(.421,0.,.186);
    float3 v=d-advection*d.y;
    float A=dot(v.xz,v.xz);
    for(int k=0;k<8;k++){
        float3 src=plumes[k].xyz;
        float height=plumes[k].w;
        float3 a=o-src;
        a-=a.y*advection;
        float B=dot(v.xz,a.xz),C=dot(a.xz,a.xz)-sq(height*.417);
        float disc=B*B-A*C;
        if(disc<=0.||A<.0001||B>=0.)continue;
        float radius=sqrt(disc);
        float near=max(0.,(-B-radius)/A),far=min(depth,(-B+radius)/A);
        if(near>=far)continue;
        float y0=a.y+near*d.y,y1=a.y+far*d.y;
        if(min(y0,y1)>height||max(y0,y1)<0.)continue;
        float haze=exp(-near*.000272);
        float3 fog=mix(air,float3(.099,.102,.112),haze);
        float3 silver=float3(.541,.513,.464)*(.149+.56*saturate(dot(d,l)));
        float seed=float(k)*1.791;
        float dt=(far-near)/17.;
        float sum=0.;
        float3 energy=0.;
        for(int i=0;i<17;i++){
            float3 p=(a+v*(near+dt*(float(i)+jitter)))/height;
            if(p.y<0.||p.y>1.)continue;
            float2 drift=.037*float2(sin(p.y*11.+seed+t*.153),cos(p.y*7.6+seed+t*.124))*(1.421*p.y);
            float width=.063+p.y*.255;
            float radial=length(p.xz+drift)/width;
            if(radial>1.26)continue;
            float3 pt=p*8.476+float3(seed,-t*(.312+seed*.006),seed*1.736);
            float roll=fbm(nz,pt+1.16*n3(nz,pt*.386+seed));
            float shape=.581-.42*radial+.842*(roll-.433);
            float mass=smoothstep(.19,.63,shape)*smoothstep(1.,.34,p.y);
            if(mass<.001)continue;
            float tau=1.-exp(-mass*dt/height*19.);
            float top=saturate(.42+.33*dot(l.xz,p.xz/width)+1.37*(roll-.467));
            float glow=pow(saturate(1.-p.y*4.),3.)*smoothstep(.37,.717,roll);
            float3 scattering=fog+(silver*top+float3(1.617,.417,.074)*glow)*haze;
            energy+=(1.-sum)*tau*scattering;
            sum+=(1.-sum)*tau;
        }
        c=c*(1.-sum)+energy;
    }
    return c;
}
float3 coastAir(float3 c,float2 uv,float depth,constant Globals& g,texture3d<float> nz,float jitter){
    float3 d=ray(uv,g),eye=g.eye.xyz;
    float dist=depth>0.?min(37900.,.24/(depth*max(.01,dot(d,g.forward.xyz)))):39500.;
    float3 l=g.sun.xyz;
    float sun=saturate(dot(l,d)),alt=max(0.,eye.y);
    float h=dist*d.y/468.;
    float mass=dist*exp(-alt/468.)*(abs(h)<.001?1.:(1.-exp(-max(-5.,h)))/h);
    float dust=.000128*mass+.000023*dist*(1.-smoothstep(.047,.364,d.y));
    if(depth==0.)dust*=1.-smoothstep(.015,.28,d.y);
    float3 q=eye+d*min(dist*.77,2700.);
    float thickness=fbm(nz,q*float3(.00091,.00456,.00141)+float3(.0019*g.forward.w,0.,-.0081*g.forward.w));
    dust*=.694+.431*thickness;
    float3 air=mix(float3(.382,.501,.637),float3(.9,.754,.561),.851*sun);
    air+=float3(1.71,1.11,.54)*.493*pow(sun,6.1);
    float3 ext=exp(-dust*float3(.936,1.,1.117));
    // Mist over water and a layer of chalk dust in the streets.
    float smog=1.-smoothstep(16.,142.,max(0.,q.y));
    float plume=smoothstep(.375,.766,thickness)*smog;
    air+=float3(.372,.278,.193)*plume;
    ext*=exp(-plume*min(dist,1650.)*.000406);
    c=c*ext+air*(1.-ext);
    return citySmoke(c,eye,d,dist,l,air,g,nz,jitter);
}
// Long swell and a crossing wind sea. Use the slope of each travelling
// wave, with deep water dispersion. Unresolved slopes go into roughness.
constant float4 swell[12]={
    { .815, .579,34.13,.0301},{ .968, .251,25.94,.0262},
    { .433, .901,18.78,.0287},{ .932,-.364,12.68,.0173},
    { .966, .259, 8.62,.0310},{ .694, .720, 6.47,.0241},
    { .792, .611, 5.19,.0196},{ .489,-.872, 4.36,.0182},
    { .973, .230, 3.19,.0271},{ .874, .485, 2.41,.0234},
    { .184, .983, 1.53,.0196},{ .842, .539, 1.18,.0176}};
float3 waves(float3 p,float t,float footprint,texture3d<float> nz){
    float2 x=p.xz,dir=float2(.841,.541);
    float2 wind=float2(dot(x,dir),dot(x,float2(-dir.y,dir.x)));
    float2 plane=wind*float2(.079,.043)-t*float2(.114,.017);
    float2 bend=float2(n3(nz,float3(plane*.65,1.76)),n3(nz,float3(plane*.51,8.43)))-.5;
    float2 slope=0.;
    for(int i=0;i<12;++i){
        float4 w=swell[i];
        float k=6.2831853/w.z;
        float phi=dot(w.xy,x+1.82*bend)*k-t*sqrt(9.81*k)+i*1.741;
        float c;
        float h=sincos(phi,c);
        float vis=1.-smoothstep(.14,.61,footprint/w.z);
        slope+=1.23*vis*w.xy*(w.w*c/(1.-.246*h));
    }
    float2 chop=(wind-t*float2(.791,.212))*float2(1.031,.421)+bend*3.37;
    float2 rip=float2(n3(nz,float3(chop,1.4)),n3(nz,float3(chop*.701,2.41)))-.5;
    rip+=.72*(float2(n3(nz,float3(chop*3.81-t*.13,8.11)),n3(nz,float3(chop*4.91,6.7)))-.5)*(1.-smoothstep(.071,.52,footprint));
    slope+=.207*float2(dot(rip,float2(.841,-.362)),dot(rip,float2(.541,.54)))*(1.-smoothstep(.29,2.61,footprint));
    return normalize(float3(-slope.x,1.,-slope.y));
}
float mortar(float2 cell,float2 size,float2 bias){
    float2 d=(.5-abs(fract(cell)-.5))*size;
    return smoothstep(.0,bias.x,d.x)*smoothstep(.0,bias.y,d.y);
}
float3 waterfront(float3 p,float3 localP,float3 normal,float4 attr,constant Globals &g,
                   depth2d<float> sm,texture3d<float> nz,texture2d<float> signs,float3 coast,device const Light *lamps){
    int m=int(attr.z+.5); float value=attr.w;
    float3 n=normalize(normal),v=normalize(g.eye.xyz-p),l=g.sun.xyz;
    if(dot(n,v)<0.)n=-n;
    float3 refl=reflect(-v,n);
    float dist=distance(g.eye.xyz,p),t=g.forward.w;
    float pixel=2.*g.iw*g.eye.w*dist;
    float sh=coast.x<0.?shadowing(sm,p,n,g):coast.x;
    float3 sun=float3(1.,.846,.644);
    float3 al=float3(.34,.325,.297),f0=.038,emit=0.;
    float gloss=.77,ao=1.,contact=1.;
    float3 a=abs(n);
    bool side=a.x>a.z;
    float2 uv=a.y>.64?localP.xz:float2(side?localP.z:localP.x,localP.y);
    float3 strat=hash33(float3(floor(value*118.),127.,17.));
    float weather=fbm(nz,p*.139+16.);
    float grit=n3(nz,p*11.);
    float speck=fbm(nz,p*1.18);
    float day=.86+.173*smoothstep(.36,.67,n3(nz,p*.00097+9.));
    float horizon=1.-smoothstep(.009,.43,abs(refl.y));
    if(m==51){
        n=waves(p,t,pixel,nz);
        float r=saturate(dot(v,n));
        refl=reflect(-v,n);
        float2 dir=float2(.841,.541),q=float2(dot(p.xz,dir),dot(p.xz,float2(-dir.y,dir.x)));
        float2 current=q*float2(.0081,.027)-t*float2(.009,.005);
        float bank=fbm(nz,float3(current,2.97));
        float shallows=n3(nz,float3(p.xz*.0069+t*.002,11.17));
        float shelf=smoothstep(.179,.817,bank*.589+.411*shallows);
        float3 ocean=mix(float3(.008,.046,.084),float3(.018,.211,.234),shelf);
        ocean*=.742+.321*bank+.621*(speck-.5);
        float3 glint=brdf(n,v,l,float3(0.),float3(.031),.119+.058*shelf+.104*smoothstep(.51,3.41,pixel))*g.sun.w;
        float3 bounce=equator(refl,l)*(.027+.781*pow(1.-r,4.7));
        bounce=mix(float3(.034,.058,.061),bounce,.019+.981*coast.z);
        float d=abs(p.x+1299.);
        float wet=sin(.631*d-1.629*t+6.271*bank);
        float foam=(1.-smoothstep(.34,12.36,d+wet*1.77))*smoothstep(.428,.797,speck+wet*.122+.111*shelf);
        ocean=mix(ocean,float3(.667,.864,.812),foam);
        return ocean*(.332+sh*.658)+glint*sun*sh+bounce*(.729+.296*sh);
    }else if(m==52){
        al=float3(.129,.127,.119)*(.731+weather*.563);
        float cracks=mortar((uv+speck*.11)/float2(4.87,3.436),float2(4.87,3.436),float2(.061,.053));
        float tracks=1.-smoothstep(.18,.671,abs(abs(fract(p.z*.235)*4.255-2.12)-1.05));
        float activeLane=1.-smoothstep(18.9,21.3,abs(p.z));
        float dirt=fbm(nz,p*float3(.069,.147,.127));
        float yard=(1.-activeLane)*smoothstep(1043.,1072.,-p.x);
        al*=mix(1.,(.78+.22*cracks)*(1.-.154*tracks*activeLane),1.-smoothstep(.12,.93,pixel));
        al*=mix(1.,.829+.479*dirt,1.-activeLane);
        al=mix(al,al*float3(1.187,1.139,1.079),yard);
        al*=.711+.39*grit+.175*speck;
        gloss=.57+.156*weather;
    }else if(m==53||m==55||m==57){
        al=mix(float3(.371,.317,.231),float3(.721,.687,.617),strat.b);
        if(m==57)al=float3(.39,.357,.293);
        if(m==55)al*=float3(1.24,.62,.318);
        float2 size=m==55?float2(.436,.194):float2(3.06,1.93);
        float2 coord=uv/size;
        if(m==55)coord.x+=.5*floor(coord.y);
        float seam=mortar(coord,size,float2(.024));
        float fade=1.-smoothstep(.039,.396,pixel);
        al*=.66+.384*weather+.105*speck+.116*grit;
        al*=mix(1.,(.815+.185*seam)*(.919+.153*hash33(float3(floor(coord),1.4)).y),fade);
        float rain=n3(nz,float3(uv*float2(2.31,.123),27.81));
        al*=1.-.38*smoothstep(.483,.821,rain)*smoothstep(.52,.787,speck);
    }else if(m==54||m==56||m==62){
        // Glazed office towers, plaster walk-ups and long ribbon glazing.
        bool vertical=a.y<.638;
        bool home=m==56;
        float2 cell=float2(home?2.872+1.071*strat.y:2.36+.771*strat.g,home?3.28:4.19);
        float2 units=uv/cell+float2(0.,.176);
        float2 w=abs(fract(units)-.5)*2.;
        float2 radius=home?float2(.389+.318*strat.x,.437+.162*strat.y):m==62?float2(.948,.477):float2(.946,.851);
        float2 blur=clamp(fwidth(units),.003,.76);
        float2 edge=1.-smoothstep(radius-blur,radius+blur,w);
        float cut=vertical?mix(edge.x*edge.y,radius.x*radius.y,smoothstep(.161,.608,max(blur.x,blur.y))):0.;
        float3 tint=hash33(float3(floor(units),floor(value*153.)));
        float curtain=smoothstep(.179,.771,tint.z);
        float glass=.716+.393*tint.x;
        float3 facing=mix(float3(.213,.216,.223),float3(.512,.571,.601),strat.z);
        if(home)facing=mix(float3(.63,.473,.31),float3(.78,.721,.621),strat.g);
        al=mix(facing*(.81+.189*speck),float3(.016,.046,.061)*glass,cut);
        f0=float3(.038+.067*cut);gloss=.662-.46*cut;
        float near=1.-smoothstep(.061,.331,pixel);
        ao*=1.-.274*cut*near*smoothstep(.271,.85,w.x);
        float row=hash33(float3(floor(units.y),7.,8.)).x;
        float3 mirror=equator(refl,l)*(.153+.68*smoothstep(-.13,.122,refl.y));
        mirror*=.69+.294*weather+.214*glass;
        float skyline=step(refl.y,.116*tint.z);
        emit=mirror*(.176+pow(1.-saturate(dot(n,v)),5.))*(.41+.59*curtain)*cut;
        emit*=coast.x<0.?1.-skyline*.64:.128+.872*coast.z;
        float warm=(1.-smoothstep(.89,.984,saturate(row*.213+.787*tint.g)));
        emit+=float3(1.17,.77,.371)*cut*(1.-warm)*(.326+.17*near);
        if(home){
            float3 plaster=mix(float3(.459,.548,.519),float3(.829,.751,.564),smoothstep(.157,.864,strat.x));
            if(strat.x>.812)plaster=mix(float3(.622,.327,.166),float3(.778,.441,.234),strat.y);
            if(strat.y<.241)plaster=mix(float3(.438,.291,.247),float3(.813,.691,.551),strat.x);
            float panel=smoothstep(.15,.38,abs(fract(units.x*.31)-.51));
            float stucco=n3(nz,float3(uv.x*.574,uv.y*.133,value));
            float proximity=(1.-smoothstep(.119,.461,pixel));
            float age=.874+.21*stucco+.181*weather+.204*speck+.153*grit;
            float wet=fbm(nz,float3(uv.x*3.811,uv.y*.248,158.));
            float drip=smoothstep(.517,.783,wet)*smoothstep(.417,.971,stucco+.227*weather);
            float band=smoothstep(.811,.904,w.y);
            float3 wash=mix(plaster,plaster*float3(.736,.692,.657),panel*.437+band*.35)*age*(.837-.388*drip);
            float3 inset=float3(.021,.041,.047)*(.417+.914*glass);
            float2 trim=1.-smoothstep(radius+.027-blur,radius+.099+blur,w);
            float ledge=max(trim.x*trim.y-cut,0.);
            float2 frame=1.-smoothstep(.014-blur,.038+blur,w);
            float panes=max(frame.x,frame.y*.527)*proximity;
            float open=smoothstep(.06,.24,tint.g);
            float shutter=1.-smoothstep(.177,.81,abs(fract(uv.y*6.19)-.5)*2.);
            float3 louver=mix(float3(.073,.138,.131),float3(.218,.236,.224),strat.y)*(.39+.614*shutter*proximity);
            float shade=smoothstep(.09,.871,abs(fract(units.y)-.433)*2.);
            float3 pane=mix(louver,mix(inset,float3(.328,.323,.289),panes*.764),open);
            al=mix(wash,pane,cut);
            if(vertical)al*=1.-.374*ledge*proximity;
            ao*=1.-.382*shade*cut*proximity;
            emit*=.467*open+.087;
            if(vertical&&strat.z<.377&&p.y>7.03){
                float fluted=1.-smoothstep(.044,.094,abs(fract(units.x*.5)-.502));
                al=mix(al,float3(.159,.201,.181),fluted*.72*(1.-cut));
            }
        }
    }else if(m==59||m==60){
        al=m==59?float3(.103,.19,.047):float3(.245,.126,.057);
        al*=.614+.611*weather+.287*grit;
        emit=al*(.038+.138*saturate(dot(v,-l)));
        f0=.017;gloss=.691;
    }else if(m==61||m==63){
        al=m==61?float3(.811,.78,.623):float3(.901,.416,.054);
        al*=mix(float3(.119,.119,.101),float3(1.),smoothstep(.207,.414,speck+.19*grit));
        ao=.93;
    }else if(m==64||m==65||m==66||m==67){
        constexpr sampler sx(coord::normalized,address::clamp_to_edge,filter::linear,mip_filter::linear);
        float ink=signs.sample(sx,attr.xy).x;
        if(m==67&&ink<.337)discard_fragment();
        float3 enamel=m==65?float3(.511,.069,.033):m==66?float3(.672,.438,.023):float3(.012,.139,.131);
        al=mix(enamel,float3(.895,.894,.842),ink)*(.87+.219*grit);
        emit=.097*al;
    }
    float3 scatter=float3(.459,.558,.699)*(.533+.47*n.y);
    scatter+=float3(.233,.184,.127)*(.71-.31*n.y);
    float base=saturate((p.y+.09)/9.);
    ao*=.592+.408*base;
    if(m==52||m==57||m==61||m==63)ao=.91;
    float3 light=brdf(n,v,l,al,f0,gloss)*g.sun.w*sun*sh*day;
    for(int i=0;i<g.nlights;i++){
        float3 delta=lamps[i].pos.xyz-p;
        float att=sq(lamps[i].pos.w)/(dot(delta,delta)+.159*sq(lamps[i].pos.w));
        light+=brdf(n,v,normalize(delta),al,f0,gloss)*lamps[i].energy.xyz*att;
    }
    return value*((light+scatter*al*.76*coast.y)*ao+emit);
}


