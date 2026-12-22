constexpr float starboard=22.715f,port=24.337f,wingwall=26.269f,asphalt=26.917f,block=27.773f;
inline float brakeRun(float d,float up){
    return d<=0?d:d>up?.5f*up:d*(1.f-.5f*d/up);
}
struct State {float time; V p,v;};
template<size_t N>inline V arc(float t,const State (&mark)[N]){
    if(t<=mark[0].time)return mark[0].p;
    if(t>=mark[N-1].time)return mark[N-1].p;
    int i=0;while(t>mark[i+1].time)i++;
    State a=mark[i],b=mark[i+1];
    float dt=b.time-a.time;
    float u=(t-a.time)/dt;
    return mix(a.p,b.p,smooth(u))+(a.v*(1.f-u)-b.v*u)*(dt*u*(1.f-u));
}
inline V course(float t,int i){
    constexpr float breakoff=20.708f;
    if(i==0||t<=breakoff)return inbound(t,i);
    State ready={breakoff,inbound(breakoff,i),(inbound(breakoff+.04,i)-inbound(breakoff-.04,i))*12.5f};
    if(i==2){
        const State right[]={ready,
            {21.491,{-142.75,36.7,38.61},{61.76,3.01,9.7}},
            {starboard,{-76.628,42.102,61.728},{44.715,4.073,27.406}},
            {23.358,{-51.762,41.991,81.575},{32.177,-6.104,33.374}},
            {24.322,{-28.762,29.764,111.356},{15.613,-18.936,27.813}},
            {25.341,{-18.597,2.764,134.091},{6.413,-30.297,17.512}},
            {25.63,{-17.399,3.149,138.393},{3.12,1.091,11.254}},
            {27.01,{-15.457,2.908,145.418},O}};
        return arc(t,right);
    }
    const State left[]={ready,
        {21.511,{-147.931,35.931,-38.445},{62.163,3.986,-8.841}},
        {22.782,{-73.628,41.933,-60.92},{54.146,5.831,-23.316}},
        {port,{9.3,48.6,-95.412},{53.146,3.179,-21.755}},
        {25.427,{66.234,40.42,-115.711},{50.447,-17.169,-15.268}},
        {wingwall,{107.492,21.965,-126.911},{47.327,-26.296,-10.111}},
        {asphalt,{134.6,4.816,-128.444},{37.841,-24.387,2.111}},
        {27.173,{143.41,5.948,-127.561},{31.291,1.012,4.229}},
        {block,{158.581,4.614,-124.683},{20.641,-1.227,5.211}},
        {block+.163f,{160.283,4.882,-124.156},O}};
    return arc(t,left);
}
inline Basis heading(float t,int i){
    V d=course(t+.057,i)-course(t-.057,i);
    if(length_squared(d)<.00001)return ID;
    return face(d)*rz(.019f)*rx(.073f*sinf(t*.89f+.53f*i));
}
inline Basis attitude(float t,int i){
    if(!i||t<20.33f)return heading(t,i);
    float dead=i==1?port:starboard;
    float deflect=bell(t,21.992f,.927f)*s(t,20.33,21.051);
    float sign=i==1?-1:1;
    float u=s(t,dead-.41f,dead);
    Basis before=heading(std::min(t,dead),i)*rx(sign*.467f*deflect);
    if(u<=0)return before;
    float dt=t-dead;
    float yaw,pitch,roll;
    if(i==1){
        float corner=s(t,wingwall-.09f,wingwall+.613f);
        float skid=s(t,asphalt-.139f,asphalt+.281f);
        float shock=pulse(t,block+.052f,.068,.12);
        yaw=.392f-.186*s(dt,.024,2.018)-.313*corner-.186*skid+.041*shock;
        pitch=.072f-.452*s(dt,0,1.722)+.328*s(t,wingwall-.123,asphalt+.019)+.133*skid-.054*shock;
        roll=-.037f+3.069*s(dt,-.031,2.769)+.176*bell(t,asphalt+.043,.13)+.091*skid-.113*shock;
    }else{
        float flat=s(t,24.89,25.704);
        yaw=-.55-.822*s(dt,.061,2.655);
        pitch=.097-.761*s(dt,.01,2.54)+.693*flat;
        roll=.271-3.696*s(dt,0,2.277)+.252*s(dt,2.42,3.534);
    }
    Basis after=ry(yaw)*rz(pitch)*rx(roll);
    return u>=1.f?after:face(mix(before.x,after.x,u),mix(before.y,after.y,u));
}
inline Pose wing(float t,int i){return {course(t,i),attitude(t,i)};}
inline float separation(int i,int j){
    if(!i)return focus+.083f+.047f*(j>=2)+.032f*(j==1||j==2);
    if(i==1&&j==1)return wingwall;
    if(i==2&&j==0)return starboard+.094f;
    return 99;
}

