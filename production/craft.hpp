#pragma once
#include "homefleet.hpp"
#include "covenant.hpp"
#include "grapple.hpp"
struct Flight:HomeFleet {
    using HomeFleet::HomeFleet;
#include "breakwater.inc"
#include "cutter.inc"
    void collar(){
        if(lod!=2){cutter();return;}
        // The carrier's fixed rack pivot uses the short drum only.
        rod(-X*10,O,5.64,GILL,28);
        for(int j=0;j<7;j++)ring(X*(-9+j*1.5),rz(PI*.5),5.7,.54,.87,24,j==6?PLASMA:VANE);
        for(int j=0;j<12;j++){
            Basis b=rx(PI*j/6);
            rod(b*v(-7,6,0),b*v(0,8,0),.45,VANE,8,.21);
            ell(b*v(0,7.4,0),v(1.64,1.71,1.9),SHELL,8,.7,b);
            ell(b*v(.65,7.4,0),v(.51,.94,1.2),PLASMA,8,1,b);
        }
    }
    void monitor(){
        // Screen is 4 x 2.25f m. Surround and light catches are physical geometry.
        slab({0,0,-.34},{4.64f,2.77f,.57},DARK,.24);
        box({0,0,-.092},{4.23f,2.43f,.17},BLACK);
        quad({-2,1.125f,0},{2,1.125f,0},{2,-1.125f,0},{-2,-1.125f,0},FEED);
        for(int k:{-1,1}){
            slab(v(2.13f*k,0,-.01),{.17,2.6f,.1},STEEL,.25);
            box(v(0,1.19f*k,-.01),{4.22f,.117,.11},BLACK);
            slab(v(2.36f*k,0,-.22),{.29,2.95f,.52},PLATE,.22);
            for(int j=-5;j<=5;j++){
                box(v(2.32f*k,j*.214,.05),{.22,.067,.03},BLACK);
                if(r.i(3)==0)box(v(2.34f*k,j*.214,.072),{.109,.021,.02},j<2?AMBER:PORT);
            }
            box(v(2.083f*k,0,.06),{.017,1.1f,.017},PORT);
            for(int j=-6;j<=6;j++)
                rod(v(2.13f*k,j*.198,.038),v(2.13f*k,j*.198,.047),.019,BLACK,6);
            for(int j=-15;j<=15;j++)box(v(j*.126,k*1.31f,-.021),{.102,.064,.085},DARK);
        }
        for(int j=0;j<3;j++)box(v(-1.91f+j*.088,1.196f,.054),{.06,.024,.016},j?PORT:AMBER);
        label({1.6f,-1.193f,.054},X*.56,Y*-.081,0);
        label({.0,1.196f,.061},X*.42,Y*-.078,2);
    }
};
struct Aux:Covenant{
    using Covenant::Covenant;
#include "press.inc"
    void bay(bool detailed=false){
        // All variants share an open bore. The middle pair of magazines
        // curves around the pressure gallery rather than through it.
        bool bend=lod==2;
        auto p=[&](float y){return TransferBay::centre(y,bend);};
        int sides=detailed?144:lod?44:64;
        auto skin=[&](float y0,float r0,float y1,float r1,int mat,float val){
            for(int i=0;i<sides;i++){
                V d=ry(tau*i/sides)*X,e=ry(tau*(i+1)/sides)*X;
                quad(p(y0)+r0*d,p(y0)+r0*e,p(y1)+r1*e,p(y1)+r1*d,mat,val);
            }
        };
        skin(-17,73,-12,82,GILL,.957);
        skin(-12,82,4,92,SKIN,.81);
        skin(4,92,204,86,VANE,.847);
        skin(204,86,426,88,SKIN,.81);
        skin(-17,73,4,72,GILL,.52);
        skin(4,72,204,72,GILL,.57);
        skin(204,72,421,72,GILL,.59);
        rod(p(421),p(426),87,GILL,sides,88,.67);
        ring(p(418),ID,59,9.4,11,26,VANE,.04,.71);
        ring(p(416),ID,44,1.32,1.61,31,PLASMA,.071,.247);
        for(int j=0;j<10;j++){
            V h=p(11+43*j);
            ring(h,ID,73.94,4.8,3.44,24,j%2?VANE:GILL,.023,.63);
            ring(h,ID,71.36,1.23,1.47,24,PLASMA,.34,detailed?.053:(j%2?.137:.233));
        }
        for(int i=0;i<18;i++){
            Basis d=ry(tau*i/18);
            for(auto ends:{UV{4,204},UV{204,418}}){
                V a=p(ends.x)+d.x*72.27f,b=p(ends.y)+d.x*72.27f;
                bar(a,b,3.92,3.194,i%3?VANE:SHELL,.57,d.x);
                if(i%3==1)rod(a-d.x*1.833f,b-d.x*1.833f,.626,BLUE,6,.626,.217);
            }
        }
        // Radial load paths stay outboard of the descending pairs.
        for(int i=0;i<8;i++){
            Basis b=ry(i*tau/8);
            V rim=b.x*92;
            bar(p(-2)+rim,p(106)+rim,21,18,i%2?COV:VANE,.77,b.x);
            ell(p(-4)+rim,{22,39,31},i%2?COV:SHELL,lod?12:18,.88,b);
            ell(p(-19)+rim,{9,5,16},PLASMA,12,.584,b);
            rod(p(16)+rim,p(149)+rim,6.9,SHELL,10,4.38,.87);
            rod(p(11)+rim*1.085f,p(107)+rim*1.085f,1.09,PLASMA,6,.63,.28);
        }
        for(int j=0;j<3;j++){
            ring(p(14+j*23),ID,93+j*1.5,5.8,6.3,44,j%2?GILL:COV,.012);
            ring(p(13+j*23),ID,96+j*1.5,1.44,2.8,44,j%2?SKIN:VANE,.073);
        }
        ring(-Y*9,ID,82,6,10,48,SHELL,.034);
        ring(-Y*15,ID,77,1.92,2,48,PLASMA,.133,.45);
        ring(-Y*17,ID,73,4.1,5,48,GILL,.021);
        if(detailed)wellLip();
        else ring(-Y*19.7,ID,73,1.11,1.27,48,BLUE,.062,.73);
    }
    void brake(){
        Profile arm={{-6,1,0,.5,.5},{-4,0,0,3,3},{-1,-1,0,4.1f,6.5f},{4,-4,0,4.4f,5.8f},
            {11,-12,0,3.61f,4.2f},{17,-13,0,2.46f,3.2f},{23,-11,0,.55f,.46f}};
        if(lod==1){releaseJaw(arm);return;}
        loft(arm,VANE,20);
        seam(arm,SKIN,.14,.91,1.4,2.1,.61,.37);
        seam(arm,BLUE,.15,.86,1.6,2.24,.075,.415);
        seam(arm,PLASMA,.17,.8,-1.4,-2.1,.091,.31);
        rod(-Z*6,Z*6,4.2,STEEL,12);
        for(int k:{-1,1}){
            rod(Z*(6*k),Z*(6.24*k),3.51,GILL,18);
            rod(Z*(6.31*k),Z*(6.47*k),1.93,PLASMA,20);
            bar(v(3,-7,k*3),v(15,-13,k*3),1.1,1.28,COV);
        }
    }
#include "tick.inc"
    void seraph(){
        Profile disc={{-9,0,0,.01,.01},{-6,0,0,2.6f,.33},{-2,0,0,6.2f,.58},{3,0,0,7.94f,.74},
        {7,0,0,6.71f,.65},{10,0,0,4.36f,.54},{11.95f,0,0,.01,.01}};
        loft(disc,COV,32);
        ell({4,.32,0},{14,.99,6.7f},GILL,20);
        ell({4,.39,0},{13,1,6.1f},SHELL,20);
        for(float k:{-1.f,1.f}){
            Profile taper={{-11.95f,0,3*k,.014,.014},{-9,0,3.7f*k,1.48f,.56},{-6,0,4*k,1.68f,.72},{-.4,0,5*k,1.18f,.62},{5,0,6*k,.01,.01}};
            loft(taper,VANE,18);
            seam(disc,PLASMA,.26,.84,k*1.45f,k*.98,.16,.045);
            seam(disc,GILL,.31,.96,k*.29,k*.43,.06,.054);
            ell(v(-8.8f,0,3.6f*k),{1.71f,1.46f,2.4f},PLASMA,12);
        }
    }
};
