#pragma once
#include "mesh.hpp"
// Independent coordinates at the launch threshold. +Z goes out of Cairo.
// The two leaves translate on parallel runners. In the camera outside the
// station the upper end of the dog-leg goes left (closing reel, 01:18).
namespace Ventral {
constexpr float ceiling=7.48;
// Coordinates at the pressure post. The red release and the grab rail
// face the inside of the room. The open doors are in +Z.
constexpr float postX=-3.594f,postZ=-2.301f;
constexpr float railX=postX+.236f;
constexpr V grab={railX,2.066f,postZ-1.872f};
inline float joint(float y){return -.445f*std::max(y-2.344f,0.f);}
inline float travel(float t){
    float b=t-231.90f;
    float ram=.175f*s(b,-.104,.122);
    auto accel=[](float x){float v=std::clamp(x,0.f,1.f);return v*v*v*(1.f-.5f*v)+std::max(0.f,x-1);};
    return ram+3.368f*(accel(b/.411f)-accel((b-2.241f)/.411f))*.411f;
}
struct Loading:Mesh{
    using Mesh::Mesh;
    void trench(V p,int n,float width,Basis b=ID){
        group({p,b},[&]{
            box(O,v(width,.087*n,.047),BLACK);
            for(int j=0;j<n;j++)box(v(0,.087f*(j-.5f*(n-1)),.023),v(width*.941,.037,.035),STEEL,.61,rx(.34));
        });
    }
    // Distant matching closed assemblies. The casting and aperture live in
    // the arm mesh at every detail level, including the station wrecks.
    void shut(){
        box({0,3.74,-2.9},{34.3,13.74,5},BLACK);
        box({0,3.74,-.21},{14.4,7.61,.92},DARK,.8);
        for(float k:{-1.f,1.f}){
            slab(v(k*12.33,3.63,1.23),{10.43,12.29,1.24},DARK,.2);
            for(int j=0;j<4;j++){
                float y=-.49+2.82*j;
                box(v(k*12.26,y,1.68),{9.81,2.747,.78},PLATE,.84);
                if(j==0||j==3)box(v(k*12.41,y,2.08),{6.62,1.47,.18},BLACK);
            }
            box(v(k*15.33,3.71,2.21),{.147,7.62,.09},AMBER,.71);
            box(v(k*7.18,3.71,1.435),{.096,6.83,.053},LAMP,.76);
            box(v(k*6.61,8.96,2.33),{1.28,.347,.24},LATCH);
            box(v(k*3.26,3.74,.34),{6.54,7.4,.11},PLATE,.59);
        }
        box({0,8.51,.87},{14.3,1.98,1.98},STEEL,.73);
        box({0,-1.26,.85},{14.3,2.51,2.31},STEEL);
        box({0,-.47,2.31},{13.5,.137,.22},STRIPE,.84);
        for(int j=0;j<2;j++){
            float lo=j?2.344:0,hi=j?7.48:2.344;
            auto p=[&](float u,float y,float z){return v(joint(y)+u,y,z);};
            quad(p(-1.11,lo,.45),p(1.11,lo,.45),p(1.11,hi,.45),p(-1.11,hi,.45),STRIPE,.91);
            quad(p(-.16,lo,.47),p(.16,lo,.47),p(.16,hi,.47),p(-.16,hi,.47),BLACK);
        }
    }
    // Two pressure leaves, recessed tracks, dogs and the compressor
    // returns at the inner end. A second seal backs the open gantry.
#include "chamber.inc"
    void lock(){
        if(lod==2){shut();return;}
        // Pressure shell and structural junction to the boarding arm.
        box({0,-1.31,-12.7},{33.4,2.48,29.8},DARK);
        box({0,8.62,-12.6},{32.3,2.19,28},STEEL);
        box({0,3.85,-16.49},{32.3,10.62,2},DARK);
        // Load-bearing beams bridge the angle to the square end of the berth.
        box({0,3.84,-27.4},{28.8,10.77,21.77},DARK);
        for(int j:{-1,1}){
            bar(v(j*13.5,-1.9,-1.94),v(j*13.9,-11.2,-39.8),1.96,2.7,STEEL);
            bar(v(j*13.5,9.1,-1.94),v(j*13.9,14.3,-39.8),1.96,2.7,STEEL);
            for(int i=0;i<7;i++){
                float z=-5.7-4.37*i;
                float y=-2.7-1.06*i;
                slab(v(j*12.56,y,z),{3.3,1.91,4.21},i%3?PLATE:STEEL);
                bar(v(j*13.41,y,z),v(j*14.73,-1,z-4.3),.78,.8,STEEL);
                bar(v(j*13.42,9.22,z),v(j*13.41,9.77+i*.63,z-4.3),.87,.79,DARK);
            }
        }
        for(int k:{-1,1}){
            box(v(k*11.84,3.81,-9),{9.32,7.83,16.4},BLACK);
            box(v(15.2*k,3.92,-14.6),{1.76,10.97,27.1},DARK);
            for(int j=0;j<5;j++){
                float z=-2.99-j*5;
                slab(v(k*16.13,3.5,z),{1.06,10.76,4.82},j%2?PLATE:STEEL,.18);
                for(int d:{-1,1})rod(v(k*16.72,3.73+d*4.36,z-2.5),v(k*16.72,3.73+d*4.36,z+2.5),.096,STEEL,8);
            }
            for(int j=0;j<8;j++){
                float z=.34-3.04*j;
                slab(v(k*8.1,9.68,z),{15.9,.9,2.823},j%2?DARK:PLATE);
                slab(v(k*9.81,-2.48,z),{13.7,.78,2.86},PLATE,.17);
                if(!lod)for(int i=0;i<5;i++)box(v(k*(4.2+2.73*i),-2.91,z),{.079,.121,2.26},STEEL);
            }
            // Angled cheek and light bars. No surface overlaps the blade paths.
            slab(v(k*12.33,3.63,1.23),{10.43,12.29,1.24},DARK,.2);
            for(int j=0;j<4;j++){
                float y=-.49+2.82*j;
                slab(v(k*12.26,y,1.68),{9.81,2.747,.78},PLATE,.16,.841);
                if(j==0||j==3)trench(v(k*12.41,y,2.08),14,6.62);
                if(!lod)for(int a=0;a<12;a++){
                    V p=v((8.33+.72*a)*k,y-1.042,2.079);
                    rod(p,p+Z*.048,.046,BLACK,7);
                }
            }
            box(v(k*10.03,3.71,2.12),{.31,5.43,.122},STRIPE);
            box(v(k*15.33,3.71,2.14),{.29,10.68,.17},DARK);
            box(v(k*15.33,3.71,2.27),{.11,7.62,.09},AMBER,.71);
            if(k<0)paint({-12.49,3.7,2.11},X*2.28,-Y*3.192,EAGLE,.76);
            else{
                label({12.63,4.72,2.11},X*3.84,-Y*1.32,2,STENCIL,.84);
                label({12.63,2.71,2.11},X*2.67,-Y*1.32,1,STENCIL,.81);
            }
            // Front frame and sliding buffers.
            for(int j=0;j<3;j++){
                float y=1.197+2.52*j;
                slab(v(k*7.28,y,.913),{.67,2.453,.812},STEEL,.1);
                box(v(k*7.18,y,1.36),{.27,2.37,.114},BLACK);
                box(v(k*7.18,y,1.435),{.076,2.14,.053},LAMP,.89);
                if(!lod)for(int i=0;i<8;i++)
                    box(v(k*7.667,y+.277*i-.96,1.95),{.622,.166,.51},STEEL,.77,rz(k*.19));
            }
            corner(k);
        }
        innerSeal();
        cargoDeck();
        releaseStation();
        for(int i=-3;i<=3;i++){
            float x=2.0*i;
            slab(v(x,8.31,1.02),{1.932,1.52,1.63},i%3?PLATE:DARK,.19,.71);
            trench(v(x,8.472,1.853),7,1.56);
            box(v(x,7.841,1.94),{1.71,.123,.143},BLACK);
            box(v(x,7.841,2.019),{1.13,.069,.057},i%2?AMBER:LAMP,.58);
            if(!lod)for(int j=0;j<9;j++)box(v(x+.17*j-.662,9.37,1.068),{.072,.94,.894},STEEL,.68);
        }
        for(int k:{-1,1}){
            slab(v(k*6.61,8.88,1.91),{1.65,.88,.74},BLACK,.112);
            box(v(k*6.61,8.96,2.33),{1.28,.347,.24},LATCH);
            for(int j=0;j<5;j++)box(v(k*6.61+.21*j-.431,8.96,2.511),{.026,.39,.17},BLACK);
            for(int i=0;i<6;i++){
                float x=(.63+i*1.14)*k;
                box(v(x,-.53,1.39),{1.06,.878,1.77},STEEL);
                box(v(x,-.417,2.31),{.99,.114,.11},STRIPE);
                box(v(x,-1.735,2.1),{1.08,.963,.493},DARK);
                box(v(x,-1.79,2.378),{.61,.062,.093},LAMP,.38);
            }
        }
    }
#include "sliders.inc"
};
}
