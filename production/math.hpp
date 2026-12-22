#pragma once
#include "common.h"
#include <cstdlib>
#include <cstdio>
#include <cassert>
#include <cmath>
#include <vector>
#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <fstream>
#include <random>
#include <functional>
using V=float3;
using Q=float4;
using UV=float2;
using std::vector;
using std::string;
using std::array;
constexpr float PI=M_PI,tau=M_PI*2;
constexpr V X={1,0,0},Y={0,1,0},Z={0,0,1},O={0,0,0},W={1,1,1};
inline float rad(float a){return a*PI/180.f;}
inline V v(float x,float y,float z){return {x,y,z};}
inline Q q(V a,float w=0){return {a.x,a.y,a.z,w};}
inline float sq(float a){return a*a;}
inline float sat(float a){return std::clamp(a,0.f,1.f);}
inline float lin(float t,float a,float b){return sat((t-a)/(b-a));}
inline float smooth(float a){return a*a*(3-2*a);}
inline float s(float t,float a,float b){return smooth(lin(t,a,b));}
inline float bell(float t,float c,float spread){return expf(-sq((t-c)/spread));}
inline float pulse(float t,float start,float rise,float decay){return s(t,start-rise,start)*expf(-std::max(0.f,t-start)/decay);}
inline V norm3(V a){return length_squared(a)>1e-14f?normalize(a):X;}
inline V tangent(V d){return normalize(cross(d,abs(d.y)>.95f?Z:Y));}
struct Rng {
    unsigned r;
    Rng(unsigned seed=1):r(seed){}
    unsigned next(){r=r*747796405u+2891336453u; unsigned a=((r>>((r>>28u)+4u))^r)*277803737u;return (a>>22u)^a;}
    float f(float lo=0,float hi=1){return lo+(hi-lo)*(next()>>8)*(1.f/16777216.f);}
    float sym(float a=1){return f(-a,a);}
    V dir(){float a=f(0,tau),b=sym(),c=sqrtf(1-b*b);return {c*cosf(a),b,c*sinf(a)};}
    V box(V e=W){return e*v(sym(),sym(),sym());}
    int i(int n){return (int)(next()%n);}
};
struct Basis {
    V x=X,y=Y,z=Z;
    V operator*(V a)const{return x*a.x+y*a.y+z*a.z;}
    Basis operator*(Basis b)const{return {(*this)*b.x,(*this)*b.y,(*this)*b.z};}
    Basis scale(V a)const{return {x*a.x,y*a.y,z*a.z};}
    V inv(V a)const{return {dot(a,x),dot(a,y),dot(a,z)};}
};
const Basis ID={};
inline Basis rx(float a){float b=sinf(a),c=cosf(a);return {X,c*Y+b*Z,-b*Y+c*Z};}
inline Basis ry(float a){float b=sinf(a),c=cosf(a);return {c*X-b*Z,Y,b*X+c*Z};}
inline Basis rz(float a){float b=sinf(a),c=cosf(a);return {c*X+b*Y,-b*X+c*Y,Z};}
inline Basis axis(V d,float a){d=norm3(d);auto rot=[&](V p){return p*cosf(a)+cross(d,p)*sinf(a)+d*dot(d,p)*(1-cosf(a));};return {rot(X),rot(Y),rot(Z)};}
inline Basis face(V d,V top=Y){d=norm3(d);V z=norm3(cross(d,abs(dot(d,top))>.999f?Z:top));return {d,cross(z,d),z};}
struct Pose {
    V p=O;
    Basis b=ID;
    V operator*(V a)const{return p+b*a;}
    Pose operator*(Pose a)const{return {p+b*a.p,b*a.b};}
};

// Time-aware cubic interpolation. A zero slope at a change of direction avoids
// overshooting a crane mark or unintentionally crossing through a hull.
struct LensMark{float t;V eye,point;float fov,roll;};
template<size_t N> inline LensMark moveLens(const LensMark(&m)[N],float t){
    if(t<=m[0].t)return m[0];
    if(t>=m[N-1].t)return m[N-1];
    int i=0;while(m[i+1].t<t)i++;
    float dt=m[i+1].t-m[i].t;
    float u=(t-m[i].t)/dt;
    auto interp=[&](auto value){
        auto vel=[&](int j){return (value(m[j+1])-value(m[j]))/(m[j+1].t-m[j].t);};
        auto slope=[&](int j){
            if(j==0)return vel(0);
            if(j==N-1)return vel(j-1);
            float a=vel(j-1),b=vel(j);
            return a*b>0?2*a*b/(a+b):0.f;
        };
        float x=value(m[i]),y=value(m[i+1]);
        return x+(y-x)*smooth(u)+dt*u*(1-u)*((1-u)*slope(i)-u*slope(i+1));
    };
    LensMark out={t};
    for(int j=0;j<3;j++){
        out.eye[j]=interp([&](const LensMark& a){return a.eye[j];});
        out.point[j]=interp([&](const LensMark& a){return a.point[j];});
    }
    out.fov=interp([](auto a){return a.fov;});out.roll=interp([](auto a){return a.roll;});
    return out;
}
