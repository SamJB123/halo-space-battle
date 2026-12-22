#pragma once
#include "craft.hpp"
// Chershi charge. The hull, thermal slots, retractable spines and patterned
// surface are registered to the top and underside views in the closing reel.
struct Payload : Aux {
    using Aux::Aux;
    static constexpr float dialX=.967f,level=.714f;
    // In 03, f2972 and f3960, the hands close on opposite spines. The
    // shafts and grip constraints share the same mount and arclength.
    static Pose sideSpine(int i){
        float k=2*i-1;
        return {v(.455,.518,.669*k),face(norm3(v(.306,.918,.251*k)), -X)};
    }
    // The pair immediately aft of the crown carries the one-handed
    // catch at Cairo. All grip points are on the same physical pegs
    // emitted by spineArray, measured along the axis from the socket.
    bool launchCasting=false;
    static Pose rearSpine(int i){
        float k=2*i-1;
        return {v(-.516,.531,.636*k),face(norm3(v(-.127,.971,.228*k)), -X)};
    }
    // The two raised teeth flanking the cold end are the nearest holds
    // as the bomb passes the switch. The next pair lies
    // aft of the crown in the first interior view.
    static Pose tailSpine(int i){
        float k=2*i-1;
        return {v(-1.537,.534,.536*k),face(norm3(v(-.342,.905,.266*k)),-X)};
    }
    static constexpr float grasp=.289f;
    static V rearHold(int i){return rearSpine(i)*(X*grasp);}
    static V hold(int i){return sideSpine(i)*(X*grasp);}
#include "charge.inc"
    void locker(){
        box({0,-.87,0},{30,.35,19},STEEL);
        box({-9,2.1,0},{.53,6,19},DARK);
        box({1,2,-5.5},{20,6,.42},PLATE);
        for(int k=-9;k<=9;k++){
            float x=k*1.12f;
            slab(v(x,-.721,0),{1.11,.089,10},k%4?DARK:STEEL,.1);
            for(int i:{-1,1}){
                box(v(x,-.675,1.63*i),{1.09,.014,.066},STRIPE);
                for(int j=0;j<3;j++){
                    box(v(x+j*.28,-.677,1.812*i),{.123,.021,.23},BLACK,1,ry(-.48));
                }
                if(k%2==0)box(v(x,-.657,2.07*i),{.715,.022,.029},k%4?LAMP:AMBER);
            }
            box(v(x,2,-5.21),v(.93,4.64,.21),k%3?DARK:LIGHT);
            slab(v(x,1.16,-4.97),{.72,2.63,.39},STEEL);
            box(v(x,1.34,-4.73),{.44,1.84,.18},BLACK);
            box(v(x,2.39,-4.62),{.29,.058,.061},RED);
            for(int j=0;j<13;j++)box(v(x,.54+j*.081,-4.624),{.39,.04,.083},STEEL);
            if(k%4==0){
                slab(v(x,2,-4.64),{.57,5.31,.527},PLATE);
                bar(v(x,.91,-4.331),v(x,-.68,-3.79),.31,.22,STEEL);
                label(v(x,1.75,-4.369),X*.39,-Y*.142,6);
                box(v(x,2.86,-4.371),{.37,.084,.054},AMBER);
            }
        }
        for(int i:{-1,1}){
            V center=v(-8.1,1.99,i*2.85);
            slab(center,{1.6,5.72,1.89},PLATE);
            slab(center+X*.89,v(.34,4.8,1.11),DARK);
            box(center+X*1.112,{.24,3.8,.128},LAMP);
            for(int j=0;j<14;j++)box(center+v(1.21,j*.29-1.95,0),{.065,.049,.47},STEEL);
            box(v(-6,-.21,i*2.37),{2,1.07,1.41},DARK);
        }
        for(int k=0;k<17;k++){
            V p=v(-8.69,.3*k-.44,0);
            box(p,{.32,.284,3.99},STEEL);
            box(p+X*.182,{.082,.079,3.97},DARK);
        }
        label({-8.427,1.91,0},Z*-2.06,Y*-.52,12);
        box({-8.32,1.54,0},{.025,.032,1.74},AMBER);
        for(int i=0;i<264;i++){
            V p=v(r.f(-6.8,3.4),-.646,r.sym(3.5));
            // Keep the charge's radiating lower thorns free of the loose
            // fasteners on the magazine deck.
            if(sq(p.x/2.812f)+sq(p.z/1.986f)<1)continue;
            box(p,v(r.f(.036,.23),r.f(.008,.044),r.f(.01,.063)),r.i(2)?BLACK:STEEL,.74,ry(r.f(-PI,PI))*rx(r.sym(.34)));
        }
    }
};
inline int fractureGroup(V p){
    // Each welded assembly keeps its own plates, struts, ribs and fixtures when
    // it tumbles away. No missing caps are exposed on the sealed, modular mast.
    float kink=23*sinf(p.x*.051)+17*cosf(p.z*.072);
    if(p.y>318+kink)return 0;
    if(p.y>104+kink)return 1;
    if(p.y<-274+kink)return 2;
    if(p.y<-96+kink)return 3;
    if(length(p)<134)return 4;
    if(p.z>fabs(p.x))return 5;
    if(p.z<-fabs(p.x))return 6;
    return p.x<0?7:8;
}
inline void segregate(Mesh &result,const Mesh &station,int sector){
    for(size_t i=0;i<station.verts.size();i+=3){
        const Vertex *v=station.verts.data()+i;
        V p=(v[0].p+v[1].p+v[2].p)/3;
        if(fractureGroup(p)==sector)result.verts.insert(result.verts.end(),v,v+3);
    }
}
