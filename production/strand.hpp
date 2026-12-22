#pragma once
#include "stage.hpp"
namespace Strand {
// One continuous coastal survey, metres. +X is the incoming flight line,
// +Z is its starboard side. Zero is the intersection in the old town.
constexpr V tether={6397,0,2353};
constexpr V anchor={7046,1704,-1586};
constexpr V hoist={6938,0,-1397};
constexpr float quay=-1284.f,wharf=1259.f;
struct Builder: Mesh {
    using Mesh::Mesh;
    void number(V c,V across,V down,int line,int mat=HIGHWAY,float val=1){
        UV uv={(line%2)*.5f,(line/2)/16.f};V p=c-(across+down)*.5f;
        quad(p,p+across,p+across+down,p+down,mat,val,uv+UV{.001f,.00045f},uv+UV{.499,.06205});
    }
    void ocean(){
        quad(v(-42000,-7,-54000),v(50100,-7,-54000),v(50100,-7,54000),v(-42000,-7,54000),OCEAN);
    }
    void four(V centre,V size,int m,int top=STONE,float tone=1){
        for(float k:{-1.f,1.f}){
            V p=centre+Z*k*.5*size.z;
            V a=X*.5*size.x,b=Y*.5*size.y;
            quad(p-a-b,p+a-b,p+a+b,p-a+b,m,tone);
            p=centre+X*k*.5*size.x;
            a=Z*.5*size.z;
            quad(p-a-b,p+a-b,p+a+b,p-a+b,m,tone);
        }
        V p=centre+Y*.5*size.y;
        V a=Z*.5*size.z,b=X*.5*size.x;
        quad(p-a-b,p+a-b,p+a+b,p-a+b,top,tone*.83);
    }
    void needle(V origin,float h,float breadth,int j){
        // Maritime towers. Setbacks on the windward side, fins standing
        // above the mechanical floors and open crowns, not solid blocks.
        group({origin,ry((j%4)*PI*.5)},[&](){
            float k=breadth,h1=h*r.f(.74,.91);
            int skin=j%5?OFFICE:BANDGLASS;
            float tone=r.f(.586f,1.062f);
            four(v(0,h1*.5,0),v(k*.787,h1,k*.826),skin,STONE,tone);
            four(v(k*.095,(h+h1)*.5,0),v(k*.581,h-h1,k*.597),skin,STONE,tone*.73);
            for(int s:{1,-1}){
                V p=v(k*.081+(.171*k)*(j%2),h*.478,s*k*.393);
                float fl=h*.923;
                if(j%3)bar(p-Y*(fl*.5),p+Y*(fl*.5)+X*(k*.136),k*.289,k*.131,RENDERED,tone,X);
                else bar(p-Y*(fl*.5),p+Y*(fl*.5)+Z*(s*k*.184),k*.43,k*.099,DARK,.93,X);
                if(j%2)box(v(-.362*k,h*.587,s*k*.317),v(k*.124,h*.724,k*.174),RENDERED,tone);
            }
            if(j%3==0){
                box(v(-.011*k,h+.011*h,0),v(.13*k,h*.111,.19*k),DARK);
                rod(Y*h,Y*(h+47),.967,STEEL,5,.387);
            }else{
                bar(v(-.4*k,h1,-.22*k),v(.211*k,h,.003*k),.123*k,.214*k,STONE,tone);
                for(int i:{-1,1})box(v(.331*k,h*.892,i*.18*k),v(.085*k,h*.24,.068*k),STEEL);
            }
            for(int i=0;i<5;i++){
                float y=.08*h+h*i*.153;
                box(v(0,y,0),v(k*.845,h*.012,k*.846),STONE,.75);
            }
        });
    }
    void island(){
        Rng r(11711);
        // Downtown on the island, where the lift is still in use.
        box(v(9765,-16,510),v(11141,32,16650),DARK);
        for(int ix=0;ix<19;ix++)for(int iz=-23;iz<=23;iz++){
            float x=4324+ix*272+r.sym(41);
            float z=iz*258+r.sym(54);
            float reach=sqrtf(sq(x-7000)*.79+sq(z));
            float factor=std::max(.0f,1-reach*.000253f);
            if(x<6710&&fabs(z-2196)<271)continue;
            if(x>6201&&x<8080&&fabs(z+1397)<447)continue;
            if(length(tether-v(x,0,z))<492)continue;
            float h=r.f(88,412)*(1+.62*factor)+233*factor;
            if(ix==0)h*=.49;
            if(ix<2&&fabs(z-1357)<142)continue;
            if(ix>0&&r.i(5)==1&&fabs(z)<3472)needle(v(x,0,z),h+r.f(51,348),r.f(132,208),iz+ix*781);
            else{
                float w=r.f(104,197),d=r.f(101,179);
                four(v(x,h*.5,z),v(w,h,d),r.i(4)?OFFICE:BANDGLASS,STONE,r.f(.53,1.1));
                four(v(x,h*1.042,z),v(w*.718,h*.084,d*.724),STEEL);
            }
        }
        // The arcology wall, cut by the freight canal.
        for(int i=-28;i<29;i++){
            if(abs(i-9)<=1)continue;
            float z=i*229;
            box(v(4425,66,z),v(106,132,228),RENDERED,.72);
            for(float y:{54.f,113.f})box(v(4366,y,z),v(24,21,228),BANDGLASS,.78);
            box(v(4362,77,z-91),v(33,153,27),STONE,.791);
            if(i%4==0)bar(v(4291,8,z),v(4481,298,z),49,161,RENDERED,.81);
        }
        // Port lights, the low eastern suburbs and the bluff on the far coast.
        for(float s:{-1.f,1.f})for(int j=0;j<580;j++){
            float x=r.f(-1630,11638),z=s*r.f(4112,11647);
            float H=r.f(73,390),w=r.f(241,511);
            box(v(x,H*.43,z),v(w,H,331),OFFICE,r.f(.57,1.03));
        }
    }
    void elevator(){
        group({tether,ID},[&](){
            for(int k=0;k<10;k++){
                Basis q=ry(tau*k/10);
                V n=q.x;
                V a=n*416,b=n*113+Y*524,c=n*61+Y*941;
                bar(a,b,79,87,RENDERED,.82);
                bar(b,c,47,63,STEEL);
                bar(a+Y*81,n*115+Y*80,65,63,STEEL);
                bar(n*244,n*92+Y*294,44,57,STEEL);
                box(n*318+Y*87,{136,159,123},BANDGLASS,.78,q);
                bar(n*57+Y*891,n*32+Y*1501,21,21,DARK);
                if(k%2==0){
                    rod(n*60+Y*716,n*54+Y*4436,6.4,STEEL,6,3);
                    bar(n*53+Y*4419,n*89+Y*9112,5,5,DARK);
                }
            }
            rod(O,Y*846,114,DARK,32,59);
            rod(Y*826,Y*1567,56,BANDGLASS,24,38);
            rod(Y*1561,Y*4691,32,DARK,28,19);
            rod(Y*4681,Y*23900,14,STEEL,18,13);
            for(int i=0;i<21;i++){
                float y=94+63*i;
                float r=9+97*fmaxf(.37,1-y/1060);
                ring(Y*y,ID,r,23,i%4==2?54:11,24,i%4==1?RENDERED:STEEL,.014);
            }
            for(int i=0;i<6;i++){
                float y=948+i*324.f;
                rod(Y*y,Y*(y+46),i<2?88:64,STEEL,16);
                rod(Y*(y+46),Y*(y+57),i<2?85:59,LAMP,16,-1,.61);
            }
            ring(Y*647,ID,116,59,98,26,OFFICE,.06);
        });
        // The suspension bridge across Kilindini. Twin concrete arches and
        // lateral bracing carry the deck back to the outlying neighbourhoods.
        group({v(wharf,0,1261),ID},[&](){
            for(float s:{-1.f,1.f}){
                for(int j=0;j<3;j++){
                    float x=406+1071*j;
                    V a=v(x,0,89*s),b=v(x,326,51*s);
                    bar(a-Y*23,b,61,53,RENDERED,.881,X);
                    bar(a,b+Y*31,27,66,STEEL,.81,X);
                    for(int i=0;i<25;i++){
                        V end=v(x-515+42*i,48,67*s);
                        bar(b,end,2.19,2.19,DARK);
                    }
                    box(v(x,283,0),v(61,22,111),STEEL);
                    box(v(x,319,s*51),v(77,32,41),OFFICE);
                }
            }
            bar(v(0,44,0),v(3428,44,0),37,153,STONE);
        });
    }
    void dock(V o,int k){
        Rng rr(6791+k*1073);
        group({o,ID},[&](){
            box({-51,-2,0},{132,4,115},STONE);
            for(float s:{-1.f,1.f})for(float x:{-61.f,-14.f}){
                bar(v(x,0,s*26),v(x-5,52,s*15),4.62,4.54,STRIPE);
                bar(v(-21,61,s*11),v(-143,61,s*11),5,5,STRIPE);
                bar(v(-19,110,s*16),v(-131,63,s*11),.68,.68,STEEL);
                bar(v(-28,21,s*14),v(-19,110,s*16),3.86,3.12,STRIPE);
                bar(v(-14,52,19),v(-63,52,-16),3.16,3.11,STEEL);
            }
            box({-29,56,0},{84,12,36},RENDERED,.86);
            box({-33,66,0},{44,12,21},OFFICE,.77);
            box({-104,34,0},{3,59,2},STEEL);
            box({-104,6,0},{19,1,9},STRIPE);
            for(int i=0;i<119;i++){
                float x=9+(i%13)*16,z=((i/13)%10-5)*6;
                if((i%13)==7)continue;
                int m[]={STEEL,OXIDE,STONE,STRIPE,DARK};
                for(int j=0;j<(1+i%4);j++)box(v(x,j*3.26+1.63,z),v(13,3.25,4.93),m[rr.i(5)],rr.f(.57,1.1));
            }
        });
    }
    #include "quayside.inc"
    void seawall(){
        box(v(-18,-9,0),v(2543,17.53,6516),STONE);
        for(int k=-14;k<15;k++){
            V c=v(-1284,-2,k*217);
            box(c,v(29,12,216),STONE);
            box(c+v(-12,3,0),v(9,7,216),RENDERED);
            for(int n=-6;n<7;n++){
                V p=c+v(-19,0,n*16);
                box(p,v(4,11,4),DARK);
                if(n%3==0)box(p+Y*6,v(4,1,4),STRIPE);
            }
            if(abs(k)>=2&&(k%2==0||k==3))dock(c+Y*2,k+18);
        }
        port();
    }
#include "town.inc"
#include "road.inc"
#include "warehouse.inc"
};
} // Strand

