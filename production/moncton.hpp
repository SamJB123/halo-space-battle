#pragma once
#include "mesh.hpp"
#include "docking.hpp"
// Four umbilicals and a broken annular habitat around an axial 802 m induction train.
// The mounting plane (y=0) is the datum shared by the battle cluster.
struct Yard : Mesh {
    using Mesh::Mesh;
    void aerial(V p,float h,float width=.75f){
        if(lod>1)return;
        rod(p,p+Y*h*.45f,width*2,STEEL,6,width);
        rod(p+Y*h*.45f,p+Y*h,width*.72f,BLACK,5,width*.42f);
        box(p+Y*h,W*(width*2),RED,1);
    }
    void battery(V p,Basis b=ID,float ang=.14f){
        if(lod>=2)return;
        group({p,b},[&](){
            rod(O,5*Y,11,DARK,12,10);
            rod(4*Y,6*Y,9,BLACK,16,9);
            slab(10*Y,{17,10,16},LIGHT,.48);
            for(float k:{-1.f,1.f}){
                V d=v(2,11,k*4);
                box(d,{18,6,4},DARK);
                rod(d,d+X*24+Y*(24*ang),1.35,BLACK,8,.87);
                rod(d+X*19+Y*(19*ang),d+X*24+Y*(24*ang),1.38,STEEL,8,1.26);
            }
            box({1,15.1,0},{6,1,9},BLACK);box({2,15.6,0},{2,.3,7},AMBER);
        });
    }
    // Service trenches, modular machinery, heat exchangers. Oriented by transverse axes.
    void yard(V loc,V along,V across,int count,float scale=1){
        if(lod>1)return;
        V x=norm3(along),z=norm3(across),y=norm3(cross(z,x));Basis b={x,y,z};
        for(int i=0;i<count;i++){
            V p=loc+r.sym(.49)*along+r.sym(.49)*across;
            float w=r.f(1.7,5)*scale,h=r.f(1,3.5)*scale,l=r.f(4,17)*scale;
            float choice=r.f();
            if(lod&&i%3)continue;
            if(choice<.3){
                for(int j=0;j<3;j++)box(p+x*(j-1)*w*.4f,v(w*.29f,h*2,l*.65f),j==1?BLACK:STEEL,r.f(.5,1.2),b);
            }else if(choice<.58){
                box(p,v(l,h,w),BLACK,1,b);
                box(p+y*h*.64f,v(l*.83f,h*.45f,w*.8f),r.i(5),r.f(.4,1.2),b);
            }else{
                box(p,v(l,h,w),r.i(5),r.f(.5,1.2),b);
                if(choice>.935)box(p+y*h*.52f,v(l*.48f,.31f,w*.25f),r.i(2)?LAMP:AMBER,1,b);
            }
        }
    }
    void windows(V c,V step,V height,int count,int rows,float size=1){
        if(lod>1)return;
        Basis b={norm3(step),norm3(height),norm3(cross(step,height))};
        for(int j=0;j<rows;j++)for(int i=0;i<count;i++){
            float d=r.f();
            if(d>.82f)continue;
            box(c+step*(i-(count-1)*.5f)+height*(j-(rows-1)*.5f),v(.55f*length(step),.84f*size,.4),d>.7?AMBER:LAMP,r.f(.25,1.1),b);
        }
    }
    #include "berths.inc"
    #include "apron.inc"
    #include "turret.inc"
    #include "scar.inc"
    void station(bool mobile=false){
        // lower stalk, reactor and the stepped banks of capacitors
        rod(-612*Y,-32*Y,35,BLACK,16,47);
        for(int i=0;i<17;i++){
            float y=-595+32*i,h=(i<3?35:42)+(i%3==0?2:0);
            rod(Y*(y-15),Y*(y+14),h,i%5?DARK:PLATE,12,h+1);
            if(!lod)rod(Y*(y-6),Y*(y+6),h+2,STEEL,12);
            for(int j=0;j<4;j++){
                group({Y*y,ry(j*PI/2)},[&](){
                    box({h,0,0},{9,30,25},i%4?PLATE:LIGHT);
                    box({h+4.6f,-8,0},{.4,1,20},i%3?DARK:AMBER);
                    if(!lod)yard(v(h+4.6f,2,0),16*Z,11*Y,6,.65f);
                });
            }
        }
        for(int j=0;j<4;j++){
            auto b=ry((j+.5f)*PI/2);
            rod(b*v(44,-570,0),b*v(57,-35,0),4,STEEL,8);
            rod(b*v(40,-535,6),b*v(55,-48,6),1.6f,OXIDE,6);
        }
        rod(Y*-616,Y*-589,26,STEEL,16,34);
        rod(Y*-108,Y*-41,60,PLATE,12,75);
        rod(Y*-55,Y*110,81,DARK,12,73);
        rod(Y*-20,Y*84,87,STEEL,12,84);
        rod(Y*84,Y*156,69,DARK,12,57);
        for(int i=0;i<8;i++){
            group({O,ry(PI*i/4)},[&](){
                slab(v(79,47,0),v(33,107,49),i%2?PLATE:LIGHT,.3);
                slab(v(72,108,0),v(33,66,46),PLATE,.22);
                box({95.6,38,0},{1,60,34},BLACK);
                for(int j=-1;j<=1;j++)box(v(96.6,38,j*11),{4,58,7},STEEL);
                windows(v(96,82,0),3*Z,4*Y,11,2);
                if(i%2==0){
                    slab({121,0,0},{94,29,57},PLATE);
                    yard({122,14.5,0},X*72,Z*45,45);
                }
                if(i%2)bar({65,100,0},{171,17,0},20,18,DARK);
                if(!lod)yard(v(89,106,0),Z*32,Y*42,35);
            });
        }
        // The outer hull is an irregular polygon. Split the arms at the two perpendicular berths.
        ring(O,ID,197,76,21,16,DARK,.001);
        ring(Y*-8,ID,200,91,11,16,STEEL,.016);
        ring(Y*6,ID,198,86,10,16,PLATE,.014);
        for(int i=0;i<16;i++){
            group({O,ry(PI*i/8)},[&](){
                float deep=i%4==0?114: i%2==0?95:76;
                if(i%4!=0)slab({200,1,0},v(deep,32,79),i%2?PLATE:LIGHT,.17);
                else slab({205,0,0},v(deep,55,78),PLATE,.31);
                V edge=v(200+deep*.5f,2,0);
                if(i%4==0)edge+=5*X;
                box(edge,{3,13,64},BLACK);
                gallery(edge);
                windows(edge+X*1.6f,2.8f*Z,3.7f*Y,22,3,.93);
                float y=i%4==0?27.6f:17.2f;
                box({200,y,0},{64,3,70},BLACK);
                for(int k=-2;k<=2;k++){
                    box(v(200,y+2,k*14),v(61,2,12.7),i%3?GRID:DARK);
                    if(!lod)for(int j=-2;j<3;j++)box(v(200+j*12,y+3.2,k*14),v(.62,.6,12.8),STEEL);
                }
                yard(v(197,-17,0),-X*74,Z*60,41,1.25);
                yard(v(165,y,0),X*12,Z*68,17,.83);
                if(i%2)aerial(v(229,17,33),r.f(13,35),.6);
                if(i==0||i==8||i==4||i==12)battery(v(204,y+3,0),ry(i*.36));
                for(int k:{-1,1})box(edge+Z*k*31+X*2,{1.4,2.4,1.6},RED);
            });
        }
        for(int i=0;i<2;i++){
            group({O,ry(PI*i)},[&](){
                // bay and a separate glass-fronted command blister
                slab({233,23,0},{64,57,102},PLATE,.46);
                box({265.1,24,0},{1,31,72},BLACK);
                for(int j:{-1,1}){
                    box(v(266,24,31*j),{.6,30,1},AMBER);
                    box(v(266,24,35*j),{.9,25,3},STRIPE);
                }
                box({266,10,0},{1,1.2,58},BLUE);
                slab({226,51,0},{44,16,58},DARK,.33);
                box({248,52,0},{1,7,45},GLASS);
                windows(v(249,52,0),3.2f*Z,3*Y,13,2);
                box({230,60,0},{48,3,62},LIGHT);
                aerial({224,60,13},28);aerial({219,60,18},21);
                if(!lod)label({266.1,45,0},-Z*26,-Y*6,6);
                for(float k:{-1.f,1.f}){
                    // four freestanding docking prongs with aligned umbilicals
                    group({v(k*110,0,188),ID},[&](){
                        slab({0,0,24},{78,47,104},PLATE,.28);
                        slab({0,0,70},{50,31,105},BLACK,.26);
                        for(int j=-1;j<=1;j++)rod(v(j*14,14,42),v(j*14,14,153),4.5,STEEL,8);
                        for(int j=0;j<8;j++){
                            float z=68+j*10.5;
                            box(v(0,0,z),{55,39,6.5},j%4?PLATE:LIGHT);
                            if(!lod)box(v(0,19.6,z),{35,.6,1.4},j%3?DARK:LAMP);
                        }
                        // The arm stops behind the pressure room. Its cast
                        // end cap flares around a real opening in the skin.
                        slab({0,0,143},{69,51,37},LIGHT,.24);
                        cargoEnd();
                        for(int j:{-1,1}){
                            slab(v(28*j,10,162),{21,43,64},PLATE,.2);
                            box(v(28*j,30,184),{3,5,4},RED);
                        }
                        umbilical();
                        if(!lod)label({0,25.66,148},X*35,Z*13,i?11:6);
                        for(int j:{-1,1})windows(v(32*j,-16,164),Z*3.3,Y*4,8,1);
                        yard({0,-26,156},-X*55,Z*48,36);
                        yard({0,24,36},X*67,Z*57,50);
                    });
                }
            });
        }
        // The bare induction stacks are visible through long interruptions in the shroud.
        int seg=lod?16:36;
        rod(Y*123,Y*708,30,BLACK,seg,30,1,false);
        for(int i=0;i<33;i++){
            float y=139+i*17.f;
            rod(Y*(y-8),Y*(y+7),35.8,STEEL,seg,35.8,1,false);
            rod(Y*(y-7),Y*(y-4),36.5,COIL,seg,36.5,1,false);
            if(lod==0)rod(Y*(y-1),Y*(y+4),37,DARK,seg,37,1,false);
        }
        for(int j=0;j<4;j++){
            group({O,ry(j*PI*.5f)},[&](){
                for(int k:{-1,1}){
                    rod(v(30,110,k*30),v(30,696,k*30),5,STEEL,8);
                    box(v(30,418,k*32),v(8,543,7),DARK);
                    if(lod==0)box(v(30,415,k*36),v(2,544,1),OXIDE);
                }
                for(int i=0;i<9;i++){
                    float y=164+i*63;
                    float x=41+(i%4==0?3:0);
                    slab(v(x,y,0),v(13,61,47),i%4?PLATE:LIGHT,.22);
                    box(v(x+6.2,y-19,0),{1,4,41},i%4?DARK:STRIPE);
                    inductionPack(x,y,i);
                    if(lod>1&&(i==4||i==8||i==1)){
                        box(v(x+7,y,0),{2,38,32},BLACK);
                        if(lod==0)for(int t=-4;t<=4;t++)box(v(x+8,t*4+y,0),{2,2.6,31},STEEL);
                    }else if(i==5||i==6){
                        if(!lod){
                            if(j==1)label(v(x+6.61,y,0),-Y*33,Z*13,i==6?2:1);
                            else label(v(x+6.61,y,0),Y*33,-Z*13,i==5?2:1);
                        }
                    }
                    if(i==4&&!lod){
                        float side=j==1?-1:1;
                        paint(v(x+6.61,y,0),Y*(21.7*side),Z*(-30.38*side),EAGLE,.87);
                    }
                    if(i%2==0)box(v(x+7,y-23,0),{1,1,21},COIL);
                }
                if(j!=1){
                    group({v(98,137,0),rz(-PI*.5)},[&](){
                        slab({0,-13.12,0},{31.8,10.7,29.8},PLATE,.34);
                        seat();
                        if(mobile&&j==2)group({O,ry(PI)},[&](){blastStop();});
                        if(!mobile)battery({0,2.43,0},ry(.12));
                    });
                }
                // Parallel exposed rails
                for(int k:{-1,1}){
                    box(v(40,413,k*24),{10,574,4},DARK);
                    box(v(46,413,k*24),{2,574,1.6},STEEL);
                    box(v(48,413,k*24),{.6,574,.62},COIL);
                    if(!lod)for(int i=0;i<24;i++){
                        box(v(45,161+i*22,k*24),{8,3.6,7},i%3?PLATE:STRIPE);
                    }
                }
                slab({39,695,0},{20,37,48},LIGHT,.2);
                box({49,703,0},{.7,8,42},OXIDE);
                box({40,714,0},{17,2,35},DARK);
                box({43,715,0},{1,1,33},COIL);
                for(int k:{-1,1})box(v(49,706,19*k),{2,3,2},RED);
            });
        }
        // Hollow gun. Bore, collar, cooling loops, service hatch and four yaw registers.
        rod(Y*615,Y*720,16,BLACK,seg,16,1,false);
        rod(Y*693,Y*720,36,STEEL,seg,33,1,false);
        for(int i=0;i<seg;i++){
            V p=ry(i*tau/seg)*X,a=ry((i+1)*tau/seg)*X;
            quad(Y*720+16*p,Y*720+16*a,Y*720+33*a,Y*720+33*p,i%4?DARK:STEEL);
        }
        rod(Y*651,Y*719,15.75f,COIL,seg,15.75f,1,false);
        ring(Y*720,ID,21,.9,1,seg,COIL);
        ring(Y*713,ID,36,4,1.6,seg,STEEL);
        rod(Y*615,Y*618,16,COIL,seg);
    }
};
