#pragma once
#include "mesh.hpp"
// Damage-only section. These volumes are fitted inside the curved pressure hull.
// Inside the ship a separate vacuum runs between the bulkheads and the outer armour.
struct Section:Mesh {
    using Mesh::Mesh;
    // Half-height of a transverse section of the Ket's internal envelope.
    float hc(float x,float z){
        float a=fabs(z),w=x< -110?383:377-.52*(x+110);
        if(a>=w)return 0;
        float k=46*sqrtf(1-sq(z/w));
        float b=138-.169f*(x+101);
        if(a<b)k+=57*sqrtf(1-sq(a/b));
        return k;
    }
    void rib(float x,float width,float dx,bool human){
        auto color=[&](int i){return human?(i?STEEL:DARK):(i?VANE:GILL);};
        V center=v(x,-5,0);
        float h=human?(width>85?89:17):42;
        float step=human?15:26;
        for(int j=-int(width/step)+1;j<=int(width/step)-1;j++){
            float z=j*step;
            float a=human?h*sqrtf(1-.49*sq(z/width)):.84f*hc(x,z);
            if(a<7)continue;
            V p=center+Z*z;
            box(p,{dx,a*2,step*.97f},color(0),.61);
            box(p+Z*(step*.49),{dx+2.8f,a*2+1,1.55f},color(1),.59);
            for(float face:{-1.f,1.f}){
                V q=p+X*face*(dx*.5f+.73f);
                for(int k=-int(a/11);k<=int(a/11);k++){
                    V origin=q+Y*(10*k);
                    box(origin,v(1.78,1.24,step),color(1),.53);
                    if(lod)continue;
                    box(origin+Y*4.3f,v(1.98,5,step*r.f(.37,.94)),r.i(2)?BLACK:color(0));
                    if(r.i(5)<2)box(origin+Y*6.6f,v(2.37,.98,step*r.f(.17,.51)),r.i(3)?AMBER:HOT,r.f(.19,1.6));
                }
                if(!lod&&r.i(3)==0)bar(q-Y*(a*.8f)+Z*step*.5f,q+Y*(a*.8f)-Z*step*.5f,2.2,2,STEEL);
            }
        }
    }
    void ket(){
        // Continuous spine, three armoured trunks, layered void decks and boarding bays.
        for(int i=0;i<10;i++){
            float x=-286+i*41;
            rib(x,std::min(361.f,366-.54f*(x+110)),r.f(6,14),false);
        }
        for(int i=-14;i<=14;i++){
            float z=i*24;
            float start=-310,end=std::min(159.f,(370-abs(z))/.52f-110);
            for(float k:{-1.f,1.f}){
                float h=hc(end,z);
                if(h<9)continue;
                box(v((start+end)/2,-6+k*h*.63f,z),v(end-start,1.7,22),SKIN);
                rod(v(start,-7+k*h*.59,z),v(end,-7+k*h*.59,z),2.65,STEEL,6);
                for(int j=0;j<8;j++){
                    float x=start+(end-start)*(j+.5f)/8;
                    V p=v(x,-7+k*h*.48,z);
                    box(p,v((end-start)*.105,h*.24,17),GILL);
                    if(!lod)box(p+Y*h*.11*k,v((end-start)*.094,2,7),r.i(4)?COV:HOT,.47);
                }
            }
        }
        for(int j=-3;j<=3;j++){
            V p=v(0,2,j*34);
            rod(p-X*354,p+X*153,9,GILL,10);
            if(!lod)for(int i=0;i<13;i++){
                V a=p+X*(i*33-306);rod(a,a+X*3,11,STEEL,10);
                rod(a+X*4,a+X*5,10,PLASMA,10);
            }
        }
        for(int i=0;i<(lod?146:748);i++){
            float x=r.f(-235,53),z=r.sym(309),a=hc(x,z);
            V p=v(x,r.sym(a*.6)-5,z);
            box(p,v(r.f(8,38),r.f(1.7,7.4),r.f(1,14)),r.i(3)?SKIN:STEEL,.76,ry(r.sym(.26)));
        }
    }
    #include "core.inc"
    // Exposed deck faces are actual structure. The nearer transverse frames
    // tear first, the longitudinal trunks survive deeper into the opening.
    // Decks and catwalks share scale with the rest of the model.
    void human(bool small){
        float h=small?14.f:85.f,w=small?24.f:86.f;
        float y0=small?5.f:18.f;
        float start=small?-129.f:-252.f,end=small?18.f:91.f;
        int count=small?17:29;
        float pitch=(end-start)/count;
        int floors=small?4:17;
        float dy=small?3.32f:4.91f;
        float wall=small?.33f:.67f;
        Rng bays(small?177:8839);
        for(int i=0;i<=count;i++){
            float x=start+pitch*i;
            for(float side:{-1.f,1.f}){
                float width=w*(.87f+.084f*cosf(float(i)));
                V foot=v(x,y0-h*.84f,side*width);
                V top=v(x,y0+h*.89f,side*width);
                box((foot+top)*.5f,{pitch*.27f,1.75f*h,wall*2.86f},STEEL,.78);
                for(float a:{-1.f,1.f}){
                    V q=foot+X*pitch*.148f*a;
                    bar(q,q+Y*h*1.73,wall,wall*4.83f,DARK);
                    q+=Z*wall*1.59f*side;
                    if(i%4!=2){
                        bar(q,q+Y*h*1.73,wall*1.34f,wall*1.35f,STEEL);
                        bar(q,q+Y*h*1.73+X*pitch*.82f,wall*1.14f,wall*1.24f,STEEL);
                    }
                }
                for(float sign:{-1.f,1.f}){
                    V corner={x,y0+sign*h*.84f,side*w*.71f};
                    box(corner,{pitch*.46f,wall*3.4f,w*.56f},DARK);
                    if(!lod)bar(corner,corner-side*Z*width*.72f-sign*Y*h*.46f,wall*1.87f,wall*1.3f,STEEL);
                }
            }
            // Individual pressure compartments in offset groups, with solid,
            // deep fire stops so a normal view cannot see through the wreck.
            for(int k=-floors;k<floors;k++){
                float y=y0+k*dy;
                float span=w*(.98f-.269f*sq(k/float(floors)));
                float z=bays.sym(span*.31f);
                int kind=bays.i(7);
                float t=bays.f(.24,.86);
                V deck=v(x-pitch*.5f,y,z*.08f);
                box(deck,{pitch+.31f,wall,span*2},kind%3?STEEL:DARK,.84);
                bool open=kind==1;
                if(!open||i%3==0){
                    float height=dy*(kind==5?.67f:.92f);
                    V a=deck+v(pitch*.06f,height*.5f,0);
                    box(a,{pitch*t,height,span*(i%3==0?1.926f:1.1f)},BLACK,.84);
                    if(i%2||k%3==2)box(a+v(pitch*t*.5f,dy*.04f,0),{wall*.77f,height*.69f,span*1.31f},STEEL,bays.f(.51,.92));
                }
                if(lod)continue;
                for(float sign:{-1.f,1.f}){
                    V edge=deck+v(pitch*sign*.498f,dy*.39f,z);
                    box(edge,{wall*.69f,dy*.73f,wall*1.48f},DARK,.85);
                    V jamb=deck+v(pitch*sign*.414f,dy*.49f,w*.673f*sign);
                    if(kind%2==0)box(jamb,{pitch*.66f,dy*.91f,wall*1.22f},STEEL,.81);
                    if(bays.i(5)==1){
                        V emergency=deck+v(pitch*.412*sign,dy*.748,bays.sym(span*.54));
                        box(emergency,{wall*1.69f,.54f,bays.f(1.83f,6.39f)},bays.i(4)?AMBER:HOT,bays.f(.11f,.84f));
                    }
                    if(bays.i(4)==1){
                        V lit=deck+v(0,.72,span*sign);
                        box(lit,{pitch*.59f,.53f,wall*1.2f},bays.i(3)?HOT:LAMP,bays.f(.071f,.57f));
                    }
                }
            }
        }
        // Bundles of fuel lines, power buses and armoured MAC tunnels. The
        // open ends show the inner wall and short stretches of glowing wire.
        for(int j=-3;j<=3;j++)for(float k:{-1.f,1.f}){
            float z=j*w*.226f;
            float y=y0+h*(.78f-.021f*j*j)*k;
            V a=v(start,y,z),b=v(end,y,z);
            float rad=small?1.19f:4.57f;
            rod(a,b,rad,STEEL,9);
            rod(a-Y*rad*1.21f,b-Y*rad*1.21f,rad*.47f,OXIDE,7);
            for(int l=0;l<14;l++){
                V c=a+(b-a)*(l*.067f);
                rod(c,c+X*rad*.52f,rad*1.27f,DARK,9);
                if(!lod&&j%2==0)rod(c,c+X*.17f*rad,rad*1.33f,l%4?STEEL:HOT,9,-1,.27);
            }
        }
        // Reinforced bridge of the dorsal hangar and the deeper keel spaces.
        if(small){
            for(float k:{-1.f,1.f}){
                for(int i=0;i<16;i++){
                    V keel={-98.f+3.41f*i,-25,k*15};
                    box(keel,{3.11f,36,4},DARK,.93);
                    box(keel+v(0,4,k*2.4),{1.47f,32,1.4f},STEEL);
                    if(i%3==2)box(keel+v(0,-3,k*3.3),{1.34f,14,.8f},HOT,.396);
                }
                for(int i=0;i<6;i++){
                    V deck={-28.f,i*3.61f+.17f,32*k};
                    box(deck,{68,.69f,18},STEEL);
                    for(int j=0;j<7;j++)box(deck+v(-31+9*j,1.8,2*k),{1.22f,3.26f,14},DARK);
                }
            }
        }else for(int j=-3;j<=3;j++){
            V top=v(-78,114,j*17);
            box(top,{272,8,13},STEEL,.81);
            box(top+Y*6,{285,5,8},BLACK,.74);
            if(!lod)for(int i=0;i<15;i++){
                V a=top+X*(i*16-120);
                box(a,{6,16,16},DARK,.83);
                box(a+v(0,8.2,1),{3,1,10},i%3?STEEL:AMBER,.21);
            }
        }
    }

};
