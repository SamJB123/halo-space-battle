inline void focusBeam(Battle& a,float t){
    constexpr float light=20.764f;
    float heat=s(t,Protos::flow-.218,light)*s(t,21.862,21.621);
    if(heat<=.00001)return;
    Pose lens=projector(t);
    V from=lens*Protos::crystal;
    V colour=v(.097,2.932,1.896);
    a.spark(from+lens.b.x*.741,9.07*heat,colour*heat*2.93);
    a.light(from+2.7*lens.b.x,colour*heat,14.87);
    V goal=forehead();
    float travel=lin(t,light,focus);
    if(travel<=0)return;
    V to=mix(from,goal,travel);
    float surge=(1+.11*sinf(t*49))*(1+.276*pulse(t,light+.106,.123,.411));
    V d=to-from;
    a.fx(11,from,to,6.1,colour*(heat*surge),t,4.5,length(d)/3.6);
    a.spark(to,5.93,colour*(1.f+.11*sinf(t*47))*heat);
    for(int i=0;i<5;i++)a.light(from+d*((i+.61f)/5.f),colour*heat*.136,23);
    for(int i=0;i<23;i++){
        float z=fmodf(t*1.31+i/23.f,1.f);
        float theta=7.37*z+i*2.41f;
        V p=mix(from,to,z)+lens.b.y*(sinf(theta)*1.01)+lens.b.z*(cosf(theta)*1.01);
        float w=.364*sinf(i*21.)+1.;
        a.fx(2,p,p,3.787*w,colour*.54*heat,z,870+i,.268,1);
    }
}

