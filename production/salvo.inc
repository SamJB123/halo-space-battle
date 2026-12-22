// Keep the launch, the outward bend and the strike in one optical move.
// Work in the right/up/back frame so the camera follows the middle of
// the salvo without a roll discontinuity when passing under the formation.
inline Basis finder(const Battle& a){
    V d=norm3(a.aim-a.eye),r=axis(d,a.roll)*norm3(cross(d,a.top));
    return {r,cross(r,d),-d};
}
inline Basis finder(V forward,V upwards){
    V z=-norm3(forward),x=norm3(cross(upwards,z));
    return {x,cross(z,x),z};
}
inline void flightHead(Battle& a,float t){
    if(t<128.81f||t>=135.33f)return;
    using Counterfire::packet;
    // Ease into tracking. The director follows a pursuit point at the
    // mean velocity of the salvo. The rounds themselves fly independently.
    float b=t-129.241f,r=.247f;
    float clock=129.241f+(b>r?b:b<-r?0:sq(b+r)/(4*r));
    V focus=salvoCentre()+packet(clock,1);
    V hit=salvoCentre()+Counterfire::entry(1);
    float land=s(t,133.81f,135.25f);
    const LensMark marks[]={
        // horizontal and vertical composition, optical distance, angle
        {128.81,{.728,.507,915},{},63,0},
        {129.05,{.718,.503,1206},{},67,0},
        {129.26,{.622,.52,3019},{},70,0},
        {129.64,{.495,.539,4344},{},68,0},
        {130.56,{.431,.547,5477},{},59,0},
        {131.61,{.451,.482,6450},{},54,0},
        {132.46,{.542,.478,7581},{},51,0},
        {133.21,{.583,.461,7282},{},53,0},
        {133.82,{.625,.494,5971},{},56,0},
        {134.31,{.634,.509,5340},{},60,0},
        {134.82,{.562,.497,4350},{},63,0},
        {135.33,{.506,.486,2280},{},63,0}};
    auto mark=moveLens(marks,t);
    Basis entry=finder(v(-.049f,.74f,.672f),v(-.107,-.67,.738));
    Basis exit=finder(v(.733,-.165,-.66),v(.211,.977,-.035));
    float spin=lin(t,129.04,135.12);
    Basis camera=MarkVI::interpolate(entry,exit,spin*.267f+smooth(spin)*.733f);
    float begin=s(t,128.81,129.29);
    float alpha=begin*s(t,135.33,134.367);
    V ray=-camera.z+tanf(rad(mark.fov*.5f))*((mark.eye.x*2-1)*camera.x+((1-mark.eye.y*2)*.41875f)*camera.y);
    V eye=focus-ray*mark.eye.z;
    Basis orientation=MarkVI::interpolate(finder(a),camera,alpha);
    auto interp=[&](float from,float to){return from+(to-from)*alpha;};
    eye=a.eye+(eye-a.eye)*alpha;
    float depth=interp(length(a.aim-a.eye),mark.eye.z);
    a.frame(eye,eye-orientation.z*depth,interp(a.fov,mark.fov),0,orientation.y);
    a.sc+=alpha*(focus-a.sc);
    a.focus=interp(a.focus,mark.eye.z);a.span=interp(a.span,mark.eye.z+750);
    a.exposure=interp(a.exposure,.806);a.bloom=interp(a.bloom,1.178);
    a.weave=interp(a.weave,.0028);a.iris=interp(a.iris,1.06);
    a.shake=interp(a.shake,.011*pulse(b,.082,.097,.277));
}

