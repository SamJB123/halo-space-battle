// Follow the second bomber from the release bank, including the flight
// out of sight on the far side of the carrier. Metres in ship coordinates.
inline Pose homeLeg(float r){
    constexpr float start=120.3f;
    if(r<start)return Daylight::cockpit(holes(r),1);
    constexpr float roll=PI+.21f-.044f+1.24f;
    static const Pose out=Daylight::cockpit(holes(start),1);
    struct Key{float at;V p,d;float roll;};
    const Key marks[]={
        {start,out.p,v(460.16,-91.2,349.04),roll},
        {126.7,{2588,-1529,3833},{107,-49,509},4.778},
        {132.3,{2197,-1803,6221},{-262,-43,249},4.366},
        {137.8,{714,-1923,5734},{-274,-9,-408},4.116},
        {142.2,{-665,-1914,3557},{-401,-61,-536},5.617},
        {145.29,{-2023,-2185,2063},{-511,-107,-362},6.988},
        {148.7,{-3722,-2545,1314},{-446,-49,-109},5.679},
        {155.68,{-6703,-2171,794},{-414,111,-69},6.318}};
    int i=1;
    while(i<int(std::size(marks))-1&&r>marks[i].at)i++;
    const auto p=marks[i-1],q=marks[i];
    if(r>q.at)return {q.p+q.d*(r-q.at),face(q.d)*rx(q.roll)};
    float h=q.at-p.at,u=sat((r-p.at)/h),w=1-u;
    V delta=q.p-p.p;
    V pos=p.p+delta*smooth(u)+h*u*w*(p.d*w-q.d*u);
    V d=delta*(6*u*w/h)+p.d*w*(1-3*u)+q.d*u*(3*u-2);
    return {pos,face(d)*rx(p.roll+(q.roll-p.roll)*smooth(u))};
}
inline Pose runningHome(float r,int index){
    auto d=flagship(orbit(r));
    if(index==0){
        if(r<120.2f)return Daylight::wingman(holes(r),0);
        static const auto start=Daylight::wingman(holes(120.2f),0);
        static const V cruise=(Daylight::wingman(holes(120.7f),0).p-start.p)*2;
        return {start.p+cruise*(r-120.2f),start.b};
    }
    if(index==1)return d*homeLeg(r);
    float u=r-.597f;
    auto tail=[&](float q){
        float j=std::max(0.f,q-144.68f);
        float slot=std::min(1.67f,j);
        return homeLeg(q).p+v(57,-66,-53)+v(66,-179,-126)*slot*(j-.5f*slot);
    };
    V velocity=tail(u+.02f)-tail(u-.02f);
    float bank=2.47f+.477*sinf(.766f*u)-.937f*s(u,144.3,145.72);
    return d*Pose{tail(u),face(velocity)*rx(bank)};
}
inline void gunnery(Battle& a,float r){
    // Both bombers, their weapons and the pursuing Seraph are on the
    // same route during the approach, gallery crossing and return to
    // the surface of the hull. The interior camera owns no flight plan.
    const float t=holes(r);
    std::array<Pose,2> formation={runningHome(r,0),runningHome(r,1)};
    for(int i=0;i<3;i++){
        Pose h=i<2?formation[i]:runningHome(r,i);
        float distance=length(h.p-a.eye);
        float power=i==2?1.54f:1.28f+.53f*s(t,210.89,211.32)-.27f*s(r,120.3,122.21);
        a.craft(i==2?SERAPH:LONGSWORD,h,(i<2&&t<208)||distance>=3432?1:0,power);
        a.sortie(i<2?620+i:653);
        if(distance<1830&&r>122.21f){
            float level=s(distance,1830,1496)*s(r,122.21,124.13);
            auto hull=flagship(orbit(r));
            a.light(h.p+hull.b*v(-46,-71,82),v(.863,.971,1.41)*(level*5.38),136);
            a.light(h.p+hull.b*v(33,77,-57),v(.471,.541,1.417)*(level*2.84),124);
        }
    }
    if(t<Daylight::impact+14.5f)Daylight::strikeStores(a,t,flagship(orbit(r)),formation);
    if(r<145.137||r>148.42)return;
    for(int i=0;i<8;i++){
        float start=145.39f+.083f*i;
        float age=r-start;
        if(age<-.091||age>1.11)continue;
        int k=(i%2)?1:-1;
        V port=v(9.68f,-1.6f,4.23*k);
        V p=runningHome(start,2)*port;
        V miss=v(0,17*k,35*sinf(2.071*i));
        float hit=start;
        for(int j=0;j<8;j++)hit=start+length(runningHome(hit,1)*miss-p)/2673;
        V end=runningHome(hit,1)*miss;
        V dir=norm3(end-p);
        a.flare(runningHome(r,2)*port,8.1,age,.073,LILAC,1.79);
        a.shot(p,end+dir*1300,orbit(start),2673,.916,42,LILAC,1.92);
    }
}

