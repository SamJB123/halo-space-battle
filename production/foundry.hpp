#pragma once
#include "mesh.hpp"
// The blast cut follows a diagonal through multiple pressure decks. Fixed
// broken ribs here stay visible looking back out from inside the chamber.
struct Foundry : Mesh {
    using Mesh::Mesh;
    void gallery(){
        if(lod>0)return;
        Basis transverse=rz(-PI*.5);
        Rng gen(78345);
        for(int i=0;i<26;i++){
            float x=42+9.46*i;
            float radius=71-47*s(x,52,248)+gen.sym(4);
            float scorched=s(x,264,127);
            float h=gen.f(1.62,4.71);
            int jmax=44;
            for(int j=0;j<jmax;j++){
                float phi=tau*j/jmax;
                Basis b=rx(phi+.017*i);
                V normal=b.y,tan=b.z;
                float u=gen.f();
                float inset=gen.f(.1,11);
                float reach=gen.f(.72,6.2)*scorched;
                V centre=X*x+normal*radius;
                float w=radius*tau/jmax;
                box(centre+normal*13,v(14,13,w*1.59),gen.i(4)?GILL:SKIN,.47,b);
                if(u<.077*scorched)continue;
                V edge=centre+normal*(inset-5);
                int mat=gen.i(4)?SKIN:VANE;
                box(edge+normal*8,v(h,16,w*1.07),mat,gen.f(.23,.67),b*rz(gen.sym(.11)));
                if(gen.i(6)){
                    V aft=edge-X*.1;
                    box(aft,v(h*.63,.39,w*.93),gen.i(4)?BLACK:STEEL,.91,b);
                    box(aft+X*h*.33,v(.18,.42,w*.887),gen.i(5)?STEEL:LAMP,gen.f(.073,.36),b);
                }
                bool broke=gen.f()<.74*scorched;
                if(broke){
                    V p=edge+tan*gen.sym(w*.38);
                    V q=p+v(reach*gen.sym(1),0,0)-normal*reach+tan*gen.sym(1.6);
                    bar(p,q,gen.f(.39,1.51),gen.f(.31,2),gen.i(4)?GILL:STEEL,.48,tan);
                    V d=norm3(q-p);
                    if(gen.i(2))rod(q-d*.6,q+d*.07,.274,HOT,5,.06,gen.f(.07,1.07));
                    if(gen.i(4)==0){
                        V a=p+X*1.62;
                        for(int k=1;k<=5;k++){
                            V dst=a+(d*.517+X*.256+tan*gen.sym(.24));
                            rod(a,dst,.083,k==5?HOT:VANE,5);a=dst;
                        }
                    }
                }else if(!gen.i(4)){
                    box(edge+v(h*.61,0,0),{.21,.31,w*.833f},gen.i(4)?PORT:LAMP,gen.f(.12,.53),b);
                }
                if(!gen.i(5)){
                    box(edge+X*4+normal*2.7,v(8,3,w*.66),gen.i(3)?GILL:VANE,.842,b);
                    for(int k=0;k<4;k++)
                        box(edge+normal*1.13+X*(2.41+k*1.14),v(.71,.173,w*.56),k==2?PORT:STEEL,.29,b);
                }
            }
        }
        // Split protective bell and bundles of coolant lines. None crosses
        // the clear channel occupied by the payload.
        for(int i=0;i<64;i++){
            Basis b=rx(i*tau/64.);
            V c=b*v(259,32,0);
            slab(c,v(54,5,2.27),i%3?SKIN:VANE,.38,.69,b*rz(-.21));
            if(i%5==1){
                V a=c-v(11,0,0)-b.y*2;
                rod(a-X*111+b.y*21,a,2.98,GILL,14);
                rod(a,a+X*16,2.11,STEEL,16);
                rod(a-X*.241,a+X*.1,2.93,BLUE,18,-1,.47);
            }
        }
        for(int i=0;i<5;i++){
            V c=X*(256+6.38*i);
            ring(c,transverse,24-i,3,2.09,64,i==4?VANE:SKIN,.073,.73);
            ring(c-X*1.73,transverse,26-i,4,.71,64,i==3?PORT:STEEL,.047,.423);
        }
    }
    // Chamber origin is the centre of the white focus. Opposed banks
    // use identical dies but the lower bank is clocked half a pitch.
    void bank(){
        if(lod>0)return;
        rod(17*Y,24*Y,16.4,GILL,72,18.51,.71);
        rod(16*Y,18*Y,13.77,STEEL,72,15.91,.93);
        rod(14*Y,16*Y,12.91,SKIN,72,13.7,.67);
        rod(13.7*Y,14.68*Y,11.7,BLUE,72,12.52,1.37);
        rod(13.53*Y,14*Y,9.71,PLASMA,64,11.24,1.36);
        rod(12.85*Y,13.78*Y,6.31,LAMP,54,9.71,2.2);
        ring(14.12*Y,ID,11.87,1.11,1.77,26,STEEL,.142,.8);
        ring(17.63*Y,ID,16.11,1.03,1.09,48,BLACK,.098);
        ring(18.76*Y,ID,16.69,1.1,1.37,64,VANE,.076,.78);
        rod(22*Y,88*Y,14,GILL,64,21.47,.87);
        for(int i=0;i<15;i++){
            Pose p={O,ry(tau*(i+.183)/15)};
            group(p,[&]{
                // Swept tapered prongs. The emitter is inset in the
                // inner face so that each tooth cuts a dark silhouette.
                rod({15.1,6.08,0},{15.94,15.88,0},.233,SKIN,16,2.59);
                rod({15.94,15.87,0},{16.84,19.88,0},2.59,GILL,16,2.33);
                rod({14.83,6.7,0},{13.13,15.66,0},.12,LAMP,9,.81,5.92);
                ell({15.9,17.7,0},{6.7,8.31,6.3},VANE,16,.424);
                box({17.11,13.76,0},{.42,4.43,.211},STEEL,.92,rz(-.12));
                for(int k:{-1,1})rod({14.76,8.69,.41f*k},{15.34,15.93,2.17f*k},.17,STEEL,8,.43);
                bar({16.8,19.3,0},{19.2,28,0},4.78,5.83,SKIN,.44);
                ell({17,28.66,0},{10.33,19.4,6.93},SHELL,18,.72);
                slab({21.03,29.13,0},{2.81,8.34,4.43},GILL,.39,.71);
                rod({20,35.71,0},{18.97,52.17,0},1.71,VANE,13,1.1);
                for(float y:{22.1f,26.76f,32.1f,36.3f}){
                    V p={y<=23?19.97f:y>34?20.9f:22.4f,y,0};
                    box(p,{.32,.82,3.11},STEEL,.74);
                    box(p+X*.21,{.113,.16,1.43},y<=23?PORT:PLASMA,.37);
                }
                for(int k=0;k<4;k++)
                    rod({17,33,-2.4f+1.16f*k},{20,68,-3+1.87f*k},.411,k==1?VANE:SKIN,8,.61);
            });
        }
        for(int i=0;i<22;i++){
            V c=Y*(43+i*2.18f);
            float r=19.8+.63*i+2.8*cosf(.75*i);
            ring(c,ID,r,5,1.93,34,i%6==0?VANE:GILL,.061,.62);
            if(i%5==1)ring(c-Y*1.061,ID,r+1.84,1.22,.43,48,BLUE,.26,.24);
        }
    }
    void chamber(){
        if(lod>0)return;
        // A gap is left through the plating at local -X. The interior lip
        // of the pressure decks just overlaps the mouth of this aperture.
        Rng r(19353);
        int ribs=93;
        for(int i=0;i<ribs;i++){
            float theta=(i+.5)*tau/ribs;
            Basis b=ry(theta);
            auto wall=[&](V p,V size,int mat,float value=.72f){
                box(b*p,size,mat,value,b);
            };
            bool breach=fabsf(theta-PI)<.256;
            for(int k:{-1,1}){
                float lo=breach?23:0;
                float span=113-lo;
                wall(v(124,(lo+span*.5f)*k,0),v(7.21,span,8.91),i%4==1?SKIN:GILL,.481);
                wall(v(119,(lo+span*.5f)*k,0),v(4.71,span,6.95),VANE,.26);
                for(int j=0;j<8;j++){
                    float h=j*13.7+4.91;
                    if(h<lo+1&&breach)continue;
                    float value=r.f(.19,.71);
                    bool glow=(i+j)%5==2||!r.i(4);
                    wall(v(116.26,h*k,.29),v(3.07,12.49,6.99),i%3?GILL:SKIN,value);
                    wall(v(114.41,(h+3.7f)*k,.67),v(.67,.96,4.96),VANE,.47);
                    if(glow){
                        wall(v(114.41,(h+2.97f)*k,.93),v(.43,.27,r.f(.93,3.55)),i%4?PORT:LAMP,r.f(.16,.81));
                        if(!r.i(4))for(int c=0;c<6;c++){
                            wall(v(114.43,(h-3.81f+c*.68f)*k,1.17),v(.69,.17,.87),c==2?PLASMA:PORT,.423);
                        }
                    }
                    if(i%4==0){
                        wall(v(111.4,h*k,1.23),v(6.8,12.53,2.8),STEEL,.37);
                        wall(v(107.87,(h-.631f)*k,1.36),v(.47,1.69,1.51),BLACK,.49);
                        ell(b*v(107.53,(h-.623f)*k,1.36),v(.341,1.04,1.04),LAMP,10,r.f(.61,1.98),b);
                    }
                }
                if(!breach&&i%5==0){
                    V s=b*v(114,29*k,0),e=b*v(78,88*k,0);
                    rod(s,e,4.83,GILL,12,2.4);
                    rod(s-b.x*3.9,e-b.x*3.1,.75,VANE,9,.33);
                    rod(e,b*v(34,61*k,0),3.74,SKIN,10,1.78);
                    rod(e+b.z*1.8,b*v(27,68*k,2),.817,STEEL,10,.499);
                }
            }
        }
        for(int k:{-1,1}){
            rod(Y*(111*k),Y*(119*k),130,GILL,96,130,.416);
            for(int j=0;j<4;j++){
                float y=k*(30+19*j);
                ring(Y*y,ID,114.9-1.31*j,6.01,2.6,91,GILL,.011);
                ring(Y*(y+.84),ID,110.9-1.31*j,1.4,.31,97,VANE,.049);
                ring(Y*(y+1.096),ID,111-1.31*j,1.37,.236,151,PLASMA,.48,.154);
            }
        }
        Basis normal=rz(-PI*.5);
        for(int j=0;j<8;j++){
            float x=-119+j*2.291;
            ring(X*x,normal,28+.83*j,11.3,1.9,54,j%2?SKIN:GILL,.111,.72);
            ring(X*(x+1.065),normal,25+.83*j,4.3,.28,71,j%3?STEEL:PORT,.21,.323);
        }
    }
};
