constexpr V masonry={104.379f,12.173f,-134.593f};
constexpr float breakWall=27.742f;
constexpr V barrier={170.014f,4.374f,-122.981f};
inline Pose segment(float t,int i){
    // The middle crushes in, the end blocks tip more slowly in its wake.
    float a=abs(i);
    float u=std::max(0.f,t-breakWall-.0074f*std::max(0.f,a-1));
    float hit=s(a,6.9,1.18);
    float kick=brakeRun(u,.367f)*hit;
    float fling=sinf(i*.739f);
    Basis spin=ry(fling*kick)*rz(-kick*(2.271+.367*fling));
    V base=v(barrier.x+kick*(24.235+1.352*fling),u*hit*(.431f+.329f*fling),barrier.z+1.104*i+fling*kick*.213);
    return {base+Y*(1.87f*fabsf(spin.x.y)),spin};
}
inline void collision(Battle& a,float t){
    float age=t-wingwall;
    V ledge=masonry-X*1.819f+Z*.028f;
    float release=s(age,0,.48);
    V q=ledge+v(.531*release,-17.74*sq(lin(age,0,1.61)),-.251f*release);
    a.obj(QUAY_STORE,{q,rx(-.843*release)*rz(-.783*release)});
    for(int j=-30;j<=20;j++){
        Pose h=segment(t,j);
        if(j>5)h.b=h.b.scale(v(1,.296f+.73f*s(float(j),11,5),1));
        a.obj(RETAINING,h);
    }
    if(age<=0)return;
    fragments(a,age,v(104.09,12.31,-134.57),2.473,1.619,7126,188);
    float end=t-breakWall;
    if(end>0){
        fragments(a,end,barrier,2.637,1.382,67319,178);
        a.spark(barrier+Y*.981,6.411,v(3.413,1.276,.362)*pulse(end,.073,.061,.173));
        a.light(barrier+Y*1.193,v(3.249,1.046,.162)*pulse(end,.091,.089,.156),10.413);
    }
    if(age>.17){
        V hot=carried(t,1)*v(-4.71,.172,2.61);
        float strength=s(age,.237,.671);
        a.light(hot+Y*2.63,v(5.194,2.114,.351)*strength,6.924);
        for(int j=0;j<8;j++){
            float u=fmodf(t*1.752f+.125f*j,1.f);
            V p=hot+v(-u*9,1.273+u*4.841,.93*sinf(j*13.41f));
            a.fx(2,p,p,2.411+u*2.617,v(2.111,.914,.229),u,j*41+346,strength*s(u,0,.146)*s(u,1,.667));
        }
    }
    for(int j=0;j<2;j++){
        float dt=j==0?age:end;
        if(dt<=0)continue;
        V where=j==0?masonry:barrier;
        Rng dust(6533+j);
        for(int n=0;n<19;n++){
            V d=dust.box(v(.867,.578,1.316));
            float age=dt-dust.f(0,.17);
            if(age<=0)continue;
            V p=where+d*(1.117+age*9.34)+v(5.83*age,age*(3.27-2.74*age),0);
            p.y=std::max(p.y,.476f);
            a.fx(12,p,p,1.417f+4.173f*sqrtf(age),v(.479,.436,.397),age*.317,761+n,
                 s(age,0,.119)*s(age,1.784,.411)*.831);
        }
    }
    float scrape=t-asphalt;
    for(int i=0;i<23;i++){
        float instant=asphalt+.0484*i;
        float z=t-instant;if(z<0)continue;
        Pose h=carried(instant,1);
        V p=h*v(1.4+4.91*sinf(i*9.381f),3.776f,1.743f*cosf(6.3*i));
        p.y=.268f;
        fragments(a,z,p,.961f,1.089,173124+i,21);
        V m=p+v(3.2*z,z*1.921,1.339f*sinf(i*.641f));
        a.fx(12,m,m,3.9f+z*5.812,v(.438,.346,.271),z*.271,3130+i,s(z,0,.144)*s(z,1.573,.21)*.629);
        if(z<.271)a.fx(2,m,m,2.11f+2.131*z,v(2.447,1.275,.427),z*3.67,371+i,1);
    }
    if(scrape>0){
        Pose h=carried(t,1);
        V p=h.p+X*3;p.y=.682;
        a.light(p,v(5.192,1.927,.156),7.118);
    }
}

