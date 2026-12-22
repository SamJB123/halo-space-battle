#pragma once
#include "lockshot.hpp"
#include "freefall.hpp"
namespace Closing {
inline LensMark onArm(float r){
    // In metres from the release sill. Fall away from Day under the
    // crossfire. Keep a section of truss in frame as we descend the boom.
    // Polar distance changes exponentially so the last forty metres
    // never have to be caught up by a pan or a snap zoom.
    const LensMark arm[]={
      {70.35,{8.265,-.146,1.658},{-1461,-227,3904},74,.026},
      {71.22,{8.257,-.165,1.655},{-1360,-122,2940},78,.00},
      {72.08,{8.202,-.177,1.532},{-636,-92,1891},79,-.043},
      {72.83,{8.002,-.193,1.323},{-184,-86,911},76,-.077},
      {73.71,{7.503,-.214,1.048},{44,-43,263},69,-.094},
      {74.26,{7.052,-.213,.86},{58,-27,102},65,-.093},
      {75.42,{5.942,-.163,.479},{26,-7,13},61,-.046},
      {76.56,{4.834,-.094,.194},{3.66,2.4,1.21},55,.029},
      {77.65,{3.841,-.049,-.037},{-.99,3.61,-.42},52,.048},
      {78.37,{3.366,-.035,-.129},{-1.11,3.72,-.89},52,.051},
      {79.86,{2.955,-.047,-.174},{-1.39,3.17,-1.491},54,.048},
      {81.58,{2.659,-.092,-.207},{-1.77,2.367,-2.554},58,.026},
      {83.47,{2.317,-.141,-.268},{-2.19,1.721,-4.117},61,.003},
      {84.61,{2.103,-.153,-.407},{-2.16,1.431,-5.164},62,-.019},
      {85.49,{2.039,-.146,-.667},{-1.97,1.502,-4.319},62,-.033},
      {86.23,{2.084,-.105,-.927},{-1.43,1.563,-2.508},62,-.039},
      {86.81,{2.196,-.042,-1.087},{-.331,1.419,-.081},62,-.04},
      {87.42,{2.368,.013,-1.118},{1.418,1.679,3.316},61,-.038},
      {88.18,{2.619,.062,-1.098},{3.224,1.979,8.688},60,-.027},
      {89.26,{3.062,.102,-1.032},{8.556,2.135,17.433},61,-.018}};
    LensMark a=moveLens(arm,r);
    float radius=expf(a.eye.x),pitch=a.eye.y,yaw=a.eye.z;
    a.eye=v(0,3.37,0)+v(sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch))*radius;
    // Drift through the wider passage beside the release post, around
    // to the sheltered face. Stay clear of the lift as the bomb comes by.
    if(r<=sec(2341)||r>=sec(2680))return a;
    float f=r*(30000.f/1001.f)+shift;
    const LensMark side[]={
        {5821,{-2.98,1.71,33.68},{-1.113,3.666,-.78},52,.05},
        {5855,{-.409,2.637,20.98},{-.842,3.087,-1.25},55,.04},
        {5887,{3.43,3.087,12.83},{-.81,2.59,-3.54},58,.019},
        {5917,{4.267,2.83,6.43},{-1.185,2.02,-4.561},61,.004},
        {5943,{3.509,2.306,.692},{-2.196,1.696,-4.814},59,-.014},
        {5969,{1.824,1.971,-3.771},{-2.536,1.484,-4.449},55,-.02},
        {5995,{.289,1.909,-6.412},{-2.662,1.462,-4.129},54,-.016},
        {6010,{-.771,1.832,-8.429},{-2.494,1.421,-4.248},56,.001},
        {6024,{-1.371,1.146,-11.61},{-2.505,1.119,-4.263},68,.01}
    };
    // Smooth the velocity through the curve into the exit.
    auto drift=[f](const auto &marks,float width){
        LensMark p{};
        float total=0.f;
        for(int j=-12;j<=12;j++){
            float wt=bell(j,0,width);
            auto q=moveLens(marks,f+j);
            p.eye+=q.eye*wt;p.point+=q.point*wt;
            p.fov+=q.fov*wt;p.roll+=q.roll*wt;
            total+=wt;
        }
        p.eye/=total;p.point/=total;p.fov/=total;p.roll/=total;
        return p;
    };
    auto p=drift(side,6.42f);
    float blend=s(f,5821,5855);
    a.eye+=blend*(p.eye-a.eye);a.point+=blend*(p.point-a.point);
    a.fov+=blend*(p.fov-a.fov);a.roll+=blend*(p.roll-a.roll);
    // Round the post and hold the visor in the gate for the warning
    // sweep. Ease through to the wide end before the bomb passes.
    auto portrait=[f](LensMark p){
        float amount=s(f,5908,5965)*s(f,6019,5987);
        p.fov*=1.-.537f*amount;
        V mark=v(-2.568f,1.716f,-4.165f);
        p.point+=amount*(mark-p.point);
        return p;
    };
    if(f<=5983)return portrait(a);
    // Fit marks on 03 at the level of the lift. This time the point is
    // azimuth and elevation in degrees, then focus distance in metres.
    // All bends and the turn through the opening are on the same track.
    const LensMark dolly[]={
        {5975,{1.394,1.957,-4.374},{-89.7,-6.49,4.32},54.7,-.02},
        {5984,{1.01,1.936,-5.236},{-74.1,-6.68,3.89},54.1,-.02},
        {5995,{.287,1.91,-6.43},{-55.9,-6.69,3.74},54.2,-.016},
        {6006,{-.549,1.893,-7.962},{-31.21,-5.76,4.51},55,-.011},
        {6015,{-1.22,1.61,-9.761},{-16.78,-3.18,5.77},59,.004},
        {6024,{-1.452,1.04,-11.621},{-7.14,-1.149,7.416},68,.006},
        {6030,{-.864,.674,-12.517},{-2.37,-.91,7.62},74,-.011},
        {6036,{-0.46,0.441,-12.585},{0.923,-1.826,9.231},75.576,-0.0157},
        {6040,{-0.458,0.524,-12.335},{0.936,-1.362,8.989},75.783,-0.0091},
        {6044,{-0.452,0.618,-12.047},{1.045,-0.974,8.712},75.937,-0.0001},
        {6048,{-0.445,0.725,-11.717},{1.185,-0.701,8.396},76.029,0.0121},
        {6052,{-0.448,0.847,-11.348},{1.126,-0.562,8.04},76.049,0.028},
        {6056,{-0.469,0.982,-10.942},{0.752,-0.594,7.644},75.977,0.0479},
        {6060,{-0.498,1.123,-10.488},{0.459,-0.836,7.203},75.756,0.0707},
        {6066,{-0.514,1.315,-9.747},{1.411,-1.727,6.496},75.036,0.1056},
        {6070,{-0.566,1.418,-9.174},{2.516,-2.294,5.94},74.285,0.1244},
        {6074,{-0.673,1.514,-8.605},{3.709,-2.327,5.372},73.435,0.137},
        {6078,{-0.831,1.582,-8.105},{4.981,-2.128,4.85},72.587,0.1418},
        {6082,{-1.009,1.595,-7.704},{6.643,-2.143,4.411},71.811,0.1366},
        {6086,{-1.15,1.557,-7.426},{9.055,-2.37,4.1},71.179,0.1208},
        {6090,{-1.253,1.498,-7.273},{11.799,-2.144,3.92},70.733,0.0965},
        {6094,{-1.34,1.434,-7.204},{14.258,-1.375,3.824},70.437,0.0678},
        {6099,{-1.291,1.489,-6.864},{16.63,-.55,7.041},69.37,.039},
        {6105,{-1.367,1.446,-5.81},{19.83,.131,8.11},68.63,.019},
        {6111,{-1.463,1.57,-3.808},{24.36,-.773,10.21},68.09,-.004},
        {6117,{-1.752,1.994,-1.427},{31.69,-2.401,10.58},67.12,-.023},
        {6123,{-3.724,2.938,.852},{42.855,-5.233,12.58},65.34,-.035},
        {6128,{-6.841,3.91,2.817},{53.491,-6.715,15.45},63.81,-.033},
        {6136,{-11.241,4.731,5.37},{64.27,-7.259,20.89},61.722,-.026},
        {6144,{-14.56,5.135,8.107},{69.73,-6.729,24.92},61.05,-.021},
        {6152,{-14.84,5.41,10.3},{68.89,-6.4,26.31},61,-.02},
        {6160,{-13.257,5.716,13.131},{66.16,-6.29,27.26},60.81,-.021},
        {6173,{-8.163,6.23,25.413},{61.06,-6.28,28.31},60.2,-.023}
    };
    auto m=drift(dolly,3.92f);
    float u=rad(m.point.x),h=rad(m.point.y);
    V direction=v(sinf(u)*cosf(h),sinf(h),cosf(u)*cosf(h));
    float ride=s(f,5983,5999);
    a.eye+=ride*(m.eye-a.eye);
    a.point+=ride*(m.eye+direction*m.point.z-a.point);
    a.fov+=ride*(m.fov-a.fov);a.roll+=ride*(m.roll-a.roll);
    a=portrait(a);    return a;
}
inline void armApproach(Battle& a,float r){
    auto h=Ventral::launchBay();
    float t=orbit(r);
    float take=s(r,70.9,72.98);
    if(take>0){
        auto m=onArm(r);
        auto to=h*m.point,from=h*m.eye;
        V eye=a.eye+take*(from-a.eye);
        V at=a.aim+take*(to-a.aim);
        V top=norm3(Y+(h.b.y-Y)*s(r,72.67,77.23));
        a.frame(eye,at,a.fov+(m.fov-a.fov)*take,a.roll+(m.roll-a.roll)*take,top);
        float range=length(eye-at);
        float near=s(r,74.81,78.69);
        float focus=range;
        if(r>80.8){
            auto man=Ventral::launchMan(pilot(r));
            V helmet=h*man.helmet().p;
            focus+=(length(eye-helmet)-focus)*s(r,80.8,83.88);
        }
        a.sc+=(at-a.sc)*take;
        a.span+=(std::clamp(range*1.56f+6.f,12.f,5137.f)-a.span)*take;
        a.iris+=(std::clamp(range*.0038f,.041f,.87f)-a.iris)*take;
        a.iris+=.006*s(r,81.39,84.47)*s(r,87.7,86.64);
        a.focus+=(focus-a.focus)*take;
        a.exposure=.71+.16*s(r,71.91,74.43)-.162*s(r,78,81.4);
        a.weave=.0034-.0024*near;
        a.shake+=.0024*pulse(r,door,.08,.18)+.0031*pulse(r,leap,.091,.14);
        // At the corner the orbiting key stays on Earth. Through the
        // doors a collimated strip grazes the plates and is cut by the
        // fixed post. The pressure lamps lose the exposure battle here.
        const float f=r*(30000.f/1001.f)+shift;
        const float window=s(f,5876,5999)*s(f,6163,6106);
        const float track=s(f,5966,6033)*s(f,6159,6112);
        const float iris=s(f,5990,6041)*s(f,6158,6112);
        a.iris+=(.011f-a.iris)*iris;
        V outside=rollDeck.inv(keySun);
        V blue=h.b*norm3(v(-.679,.657,.934));
        V slit=h.b*norm3(v(-.151,.218,1));
        float change=s(r,74.74,76.947)*s(r,89.17,86.07);
        a.sun=norm3(outside*(1-change)+blue*change);
        float reveal=s(r,door-.041,door+2.36);
        float beam=s(r,86.33,88.843);
        a.power=4.2*(1-s(r,74.81,76.79))+s(r,75.71,77.68)*(1.93+5.29*reveal-3.02*beam);
        if(f>5821 && f<6163){
            float gate=s(f,5886,6019);
            float glare=s(f,6010,6037)*s(f,6069,6045);
            float veil=s(f,5933,6032)*s(f,6163,6123);
            a.orbitSun=q(outside,gate);
            float interior=s(f,5846,5929)*s(f,6025,5987);
            a.gate={track,glare,veil,interior};
            a.iris*=1.f-.331f*interior;
            a.sun=norm3(a.sun+(slit-a.sun)*window);
        }
        float chamber=s(r,75.32,77.31)*s(r,88.419,86.531);
        a.light(cairo.p+norm3(a.earth)*884,ICE*(.39+.32*change)*(1-.815*chamber),984);
        a.light(cairo.p+v(62,-787,882),v(.24,.41,.74)*(1-.837*chamber),887);
    }
    if(r>74.46)Ventral::release(a,pilot(r));
    if(r>75.8){
        float practical=s(r,75.8,77.36);
        float day=s(r,door,door+1.974);
        float f=r*(30000.f/1001.f)+shift;
        // The red lock beacon sweeps the helmet, then goes out as he
        // brings up the visor. Timed to the two red exposures in 03.
        float lamp=(.236f*bell(f,5899.f,3.61f)+.653f*bell(f,5921.f,3.03f)
                   +1.31f*bell(f,5941.81f,2.922f)+.593f*bell(f,5966.27f,2.87f)
                   +.568f*bell(f,5987.12f,2.7f))*s(f,5845,5900)*s(f,6005,5996);
        if(lamp>0){
            a.light(h*v(-2.474,3.307,-4.62),v(5.7,.047,.013)*lamp,1.817);
            a.light(h*v(-1.88,2.94,-4.103),v(3.469,.067,.021)*lamp,2.343);
            a.light(h*v(-2.259,2.135,-3.631),v(2.81,.038,.027)*lamp,.757);
        }
        // A narrow cool bounce beneath the visor. It falls off just
        // before the passing weapon catches the key from the hatch.
        float rim=s(f,5920,5959)*s(f,6011,5987);
        if(rim>0)a.light(h*v(-1.806,1.424,-4.367),v(.227,.381,.339)*rim,.946);
        // Thin silver edges trace the support and the spine array. Keep
        // the machinery between these lights down in the blacks.
        a.light(h*v(-3.97,3.587,-5.646),v(.517,.731,1.1)*(.612+3.31*day)*practical,2.985);
        a.light(h*v(-.964,3.385,-3.281),v(.413,.759,1.092)*day*1.74,3.217);
        a.light(h*v(2.183,2.781,-2.119),v(.677,.792,1.27)*day*.91,2.771);
        a.light(h*v(-.911,2.069,-5.549),v(.738,.836,1.31)*(.311+1.91*day)*practical,2.817);
        a.light(h*v(-3.719,1.63,-3.782),v(1.62,.043,.02)*practical,.712);
        a.light(h*v(1.721,2.873,-11.991),v(.561,.793,.994)*.31*practical,1.667);
        a.light(h*v(-.484,.689,-11.713),v(.52,.79,1.17)*2.17*practical,1.721);
        a.light(h*v(1.947,2.437,-8.114),v(.584,.791,1.21)*(1.209+1.391*day)*practical,1.78);
        a.light(h*v(-.31,6.13,-4.62),v(.392,.681,.927)*.089*practical,3.117);
        a.light(h*v(3.146,3.187,.519),v(.64,.854,1.241)*(.019+.837*day)*practical,3.526);
    }
    Ventral::bay(a,leaves(r));
}
}
