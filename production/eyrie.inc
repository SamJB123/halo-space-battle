// The viewer comes up beside the port D77. The flight stays in a single
// frame of reference even where the formation separates.
inline void witness(Battle& a,float t){
    auto left=course(t,1);
    const LensMark cam[]={
        {12.78,{-41,-11,5},{52,5,12},72,.17},
        {13.45,{-33,-8,8},{54,6,15},67,.139},
        {14.12,{-24,-4,13.6},{66,3,19},58,.085},
        {15.03,{-11,1,19.6},{87,0,22},43,.013},
        {15.78,{1,2.61,19.2},{116,.897,22},29,-.02},
        {16.52,{12,3.5,18},{160,1.51,26},21,-.023},
        {17.33,{23,4,17},{219,1.23,32},19,-.013}};
    auto m=moveLens(cam,t);
    a.frame(left+m.eye,left+m.point,m.fov,m.roll);
    a.sc=left+X*164;a.span=643;
    a.weave=.0031;a.shake=.0013;
    a.iris=.009;a.focus=40+360*s(t,13.46,16.25);
}
inline void stakeout(Battle& a,float t){
    const LensMark cam[]={
        {15.907,{-65.2,1.06,7.79},{-36,3.46,-15.96},38,-.113},
        {16.42,{-63.7,1.29,6.34},{-30.8,4.5,-15.29},35,-.093},
        {16.936,{-60.4,1.81,5.07},{-25.44,3.93,-14.62},33,-.071},
        {17.34,{-58.79,2.516,4.11},{-22.17,5.43,-14.26},34,-.042},
        {17.98,{-57.69,3.721,3.67},{-18.69,15.68,-11.14},41,.02},
        {18.811,{-56.63,6.122,4.23},{-14.51,29.606,-4.05},48,.063},
        {19.542,{-55.58,7.828,4.86},{-12.939,35.587,1.176},46,.079},
        {20.322,{-54.16,9.926,5.847},{-14.676,35.231,2.2},42,.081}};
    auto q=moveLens(cam,t);
    // Set the operator's head, independent of perspective change at the knee.
    // The shutter catches a tiny upward reaction just after the point lands.
    float follow=s(t,15.811,17.298);
    float upward=s(t,17.038,19.793),pan=s(t,17.112,19.909);
    float yaw=rad(-38.77+10.89*follow+20.27*pan-.9*s(t,19.614,20.48));
    float pitch=rad(4.55-1.62*follow+33.602*upward-1.08*s(t,19.238,20.46));
    V direction=v(cosf(pitch)*cosf(yaw),sinf(pitch),cosf(pitch)*sinf(yaw));
    a.frame(q.eye,q.eye+direction*42,q.fov,q.roll);
    a.focus=41.3+1.2*upward;a.iris=.039;
    a.sc=stake+v(9,14,6);a.span=116;
    a.shake=.00141+.009*pulse(t,17.033,.063,.224);
    a.weave=.00318;
}
// One broadside for both ends of the weapon. Incoming from the left,
 // weapon on the right, fire across the same city and into the lead aircraft.
inline void enfilade(Battle& a,float t){
    const LensMark cam[]={
        {19.56,{-75.92,51.2,88},{-35.1,35,0},50,.047},
        {20.24,{-83.8,52.9,94.3},{-47.7,34,0},59,.037},
        {20.91,{-92.6,55.9,99.4},{-66.3,33.8,0},65,.013},
        {21.46,{-101.2,57.5,104},{-76.4,32.4,1.7},66,-.019},
        {22.23,{-112.4,58.43,108.39},{-85.6,27.6,8.4},64,-.066},
        {23.078,{-125.6,59.79,112.1},{-88.4,23.7,15.4},63,-.09}};
    auto m=moveLens(cam,t);
    a.frame(m.eye,m.point,m.fov,m.roll);
    a.sc=v(-63,24,18);a.span=351;
    a.weave=.00231;a.shake=.00141+.007*pulse(t,focus+.024,.08,.156);
    a.iris=.014;a.focus=111;
}
// Stay on the same side of the flight as the camera crosses the roof edge.
// Pan across the gun, then settle on the aircraft as its lost wing rolls under.
// The operator looks down at the Scarab, then up at the pilot and finally over
// the concrete wall. Damped angles prevent a lens correction at the impact.
inline void crossingFire(Battle& a,float t){
    const LensMark cam[]={
        {21.149,{117,86,-11},{11.23,-16.614,0},62,.093},
        {22.19,{122,77,-27},{14.11,-13,0},60,0.063},
        {22.55,{123.7,72.34,-32.52},{14.19,-11.31,0},59,0.048},
        {22.93,{125.57,67,-38.5},{12.43,-9.22,0},59,0.026},
        {23.41,{128.69,59,-46.81},{8.18,-6.14,0},61,-0.007},
        {23.93,{133.99,49.3,-56.75},{2.34,-1.213,0},62,-0.038},
        {24.37,{139.12,40.4,-65.31},{-3.484,3.087,0},59,-0.067},
        {24.81,{145.87,32.67,-73.04},{-10.4,6.74,0},49,-0.087},
        {25.36,{155.81,24.6,-79.22},{-19.982,8.892,0},40,-0.094},
        {25.92,{168.37,18.87,-81.17},{-28.623,6.809,0},39,-0.047},
        {26.33,{179.29,15.81,-81.17},{-34.146,2.167,0},42,0.014},
        {26.91,{192.61,12.13,-80.77},{-40.642,-3.768,0},46,0.058},
        {27.4,{200.65,9.82,-80.35},{-43.41,-3.673,0},47,0.078},
        {27.82,{205.94,8.34,-80.91},{-44.238,-2.96,0},47,0.054},
        {28.1,{208.41,7.71,-81.44},{-44.53,-2.76,0},47,0.027},
        {28.937,{215,6.26,-84.47},{-45.4,-3.1,0},48,.002}};
    V eye=O,angle=O;float lens=0,bank=0,total=0;
    for(int i=-9;i<=9;i++){
        float offset=i*.034f;
        float w=expf(-sq(offset/.171f));
        auto q=moveLens(cam,t+offset);
        eye+=q.eye*w;angle+=q.point*w;lens+=w*q.fov;bank+=w*q.roll;total+=w;
    }
    eye/=total;angle/=total;
    float yaw=rad(angle.x),pitch=rad(angle.y);
    V dir=v(-cosf(yaw)*cosf(pitch),sinf(pitch),sinf(yaw)*cosf(pitch));
    a.frame(eye,eye+dir*100,lens/total,bank/total);
    float u=s(t,23.87,27.183);
    a.sc=mix(v(-8,25,-11),v(143,17,-123),s(t,23.65,26.381));
    a.span=336-139*u;
    a.focus=162-103*s(t,23.381,27.703);a.iris=.027;
    a.weave=.00227+.00137*u;
    a.shake=.00073+.00271*pulse(t,starboard+.034,.021,.194)+.00408*pulse(t,port+.04,.029,.139)
        +.005*pulse(t,wingwall+.037,.032,.186)+.0071*pulse(t,asphalt+.037,.034,.144)+.0111*pulse(t,block+.051,.037,.181);
}

