// The vehicles are moving long before the formation crosses the road.
// The centre lines and the metre scale are shared with Strand::road.
inline Pose convoy(float t,int j){
    float dt=t-12.161;
    // Leave the depot as a column, accelerating over six seconds.
    float u=sat(t/6.38f);
    float from=6.38f*(u*u*u*(1-.5f*u)-.5f)+std::max(0.f,t-6.38f);
    float x=-813.3f+28.76f*(from-12.161f+6.38f)-17.28f*j;
    float z=-6.07f-(j%3==0?0.f:j%3==1?8.1f:4.16f);
    float track=x+28.3f*j;
    float bounce=.023f*sinf(track*.754)+.019f*sinf(track*.4934);
    return {v(x,bounce,z+.211*sinf(.1*dt+.3*j)),rz(.013*sinf(.617*track))*rx(.024*sinf(track*.43))};
}
inline void motorPool(Battle& a,float t){
    for(int i=0;i<7;i++){
        Pose p=convoy(t,i);
        a.obj(ELAND,p,{0,1,0,-709});a.sortie(910+i);
        for(int k:{-1,1})for(int j:{-1,1}){
            float r=FleetFoot::radius;
            float x=p.p.x+FleetFoot::wheelbase*.5f*j;
            V pos=v(x,r,p.p.z+k*FleetFoot::gauge*.5f);
            Basis turn=rz(-p.p.x/r)*ry(k>0?0:PI);
            a.obj(RUNNER,{pos,turn},{0,1,0,-709});
        }
        for(float k:{-1.f,1.f}){
            V lamp=p*v(2.97,1.193,k*.672);
            a.glow(lamp,.939,v(1.84,1.715,1.234)*.494);
            for(int j=0;j<9;j++){
                float b=j/8.f;
                float age=fmodf(.412f*t+b,1.f);
                V trail=p.p+v(-2.47-age*31,.237+2.12*age,k*(1.023+3*age));
                V ahead=trail+v(.392,.291,-.212*k);
                V gold=v(.418,.287,.153);
                a.fx(4,trail,ahead,.62f+4*age,gold,age,213+817*i+j,.041*(1-age));
            }
        }
    }
}
inline void onRoad(Battle& a,float t){
    auto h=convoy(t,0);
    const LensMark cam[]={
        {10.86,{24,.798,3.27},{1,3.517,-2.82},78,-.057},
        {11.36,{19.164,.797,3.866},{0,3.82,-2.16},72,-.061},
        {12.13,{15.36,.95,4.423},{-.4,4.241,-1.83},71,-.042},
        {12.991,{12.91,1.286,4.159},{-1.06,3.394,-1.44},74,-.007},
        {13.883,{11.12,1.467,3.764},{-1.04,2.664,-.921},76,.023},
        {14.37,{10.55,1.517,3.51},{-1.41,2.338,-.803},79,.048}};
    auto m=moveLens(cam,t);
    V origin=h.p*v(1,0,1);
    a.frame(origin+m.eye,origin+m.point,m.fov,m.roll);
    a.sc=h.p;a.span=157;
    a.shake=.0021;a.weave=.0034;
    a.iris=.0063f;a.focus=length(a.eye-(h.p+X*1.51f));
}

