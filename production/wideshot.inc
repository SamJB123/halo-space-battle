#pragma once
// Lift away from the flagship into a view across both waves.
// All positions are in the same orbital frame as the guns and targets.
namespace BroadsideLens {
inline void compose(Battle& a,float t){
    if(t<=193.46f||t>=208.29f)return;
    // Keep both flanks and the carrier legible through the second wave.
    // Pan with the converging fire and give up Canberra only as her
    // outside escorts slide past. Settle onto the existing shield shot.
    const LensMark flight[]={
        {193,{-13228,394,4034},{-13264,308,3013},64.7,-0.013},
        {193.85,{-13475,439,4167},{-13054,328,3020},70,0.05},
        {194.66,{-13798,556,4530},{-12892,251,2857},73,0.078},
        {195.57,{-14265,715,4995},{-12499,174,2530},75.6,0.081},
        {196.69,{-14814,883,5372},{-11994,171,2397},76.4,0.067},
        {197.88,{-15238,1044,5650},{-11125,199,2364},75.1,0.049},
        {199.19,{-15535,1187,6040},{-9903,196,2179},72.6,0.031},
        {200.41,{-15532,1241,6501},{-8854,147,1718},70.5,0.021},
        {201.72,{-15107,1145,6985},{-7686,77,1274},70.5,0.018},
        {202.91,{-13813,987,7481},{-6014,-208,908},72.4,0.022},
        {204.1,{-11142,596,7448},{-3628,-657,824},73.8,0.034},
        {205.16,{-8088,1,6899},{-1491,-1060,1249},73.3,0.054},
        {205.92,{-6281,-417,6361},{-483,-1361,1648},71.6,0.063},
        {206.69,{-5042,-733,6120},{-3,-1589,1948},69,0.071},
        {207.44,{-4239,-825,6421},{-83,-1597,2195},68,0.064},
        {208.04,{-3727,-851,7043},{-170,-1591,2187},68,0.051}};
    float on=s(t,193.46,195.42)*s(t,208.29,206.38);
    auto m=moveLens(flight,t);
    auto blend=[&](float x,float y){return (1-on)*x+on*y;};
    auto mix3=[&](V x,V y){return x*(1-on)+y*on;};
    V eye=mix3(a.eye,m.eye);
    V direction=on<1?norm3(a.aim-a.eye):norm3(m.point-m.eye);
    V dir=norm3(mix3(direction,norm3(m.point-m.eye)));
    V up=norm3(mix3(a.top,Y));
    float width=blend(length(a.aim-a.eye),length(m.point-m.eye));
    a.frame(eye,eye+dir*width,blend(a.fov,m.fov),blend(a.roll,m.roll),up);
    float open=s(t,193.9,199.1);
    float approach=s(t,202.7,206.93);
    Pose lead=deployed(Cast::Canberra,t);Pose goal=flagship(t);
    V behind=lead.p+(goal.p-lead.p)*(.16f*open+.84f*approach);
    a.sc=mix3(a.sc,behind);
    a.span=blend(a.span,1654+7638*open-3102*approach);
    a.focus=blend(a.focus,length(eye-behind));
    a.iris=blend(a.iris,1.2f+.35f*open);
    a.shake=blend(a.shake,0);
    a.weave=blend(a.weave,.0017f);
    a.exposure=blend(a.exposure,.724f+.142f*open*(1-approach));
    a.bloom=blend(a.bloom,1.255f+.116f*open*(1-approach));
}
}

