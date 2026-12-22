#pragma once
#include "moncton.hpp"
#include "magazine.hpp"
inline V swordPort(int j){return v(24.21,-1.21,j%2?3.62:-3.62);}
struct HomeFleet:Yard {
    using Yard::Yard;
    void turbine(V p,float r,int count=12,float val=1){
        group({p,ID.scale(W*r)},[&](){
            int sides=lod==2?10:lod==1?16:28;
            rod(X*.26f,X*1.27f,1.07f,BLACK,sides,1.23);
            rod(X*.11f,X*.34f,1.06,STEEL,sides,1.09);
            rod(O,X*.14f,1,DARK,sides,1.03);
            rod(-X*.01f,X*.24f,.887,BLACK,sides,.81);
            rod(-X*.023f,O,.77f,ENGINE,sides,.765,val);
            if(lod<2)for(int j=0;j<count;j++){
                Basis b=rx(j*tau/count);
                box(b*v(.45,.988,0),v(1.07,.14,.29),STEEL,.71,b);
                box(b*v(-.023,.83,0),v(.1,.093,.069),BLUE,.8,b);
            }
        });
    }
    void missileBank(V p,Basis rot,float scale,int nx,int nz){
        group({p,rot},[&](){
            float step=4.6f*scale;
            box(O,v(nx*step+2,1.8,nz*step+2),BLACK);
            if(lod>=2)return;
            for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
                V a=v((i-(nx-1)*.5f)*step,1.3,(j-(nz-1)*.5f)*step);
                box(a,v(step*.85,.9,step*.87),DARK);
                if(!lod){
                    box(a+Y*.47f,v(step*.52,.12,step*.62),BLACK);
                    box(a+Y*.56f,v(step*.36,.1,step*.38),STEEL);
                    box(a+Y*.61f-X*step*.31f,v(.17,.1,step*.45),r.i(12)?STRIPE:AMBER,.45);
                }
            }
        });
    }
    void launcher(Deck::Bank bank,bool heavy){
        const auto [p,step,nx,nz]=bank;
        float depth=heavy?10:6.9;
        slab(p-Y*depth*.51f,v(nx*step+2.4,depth,nz*step+2.4),STEEL,.14);
        box(p,v(nx*step+.3f,1.85,nz*step+.3f),BLACK);
        if(lod>=2)return;
        for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
            V cap=bank.hatch(i,j);
            int slot=-1;
            for(int h=0;h<(heavy?32:28);h++)if(length_squared(Deck::launch(heavy,h)-cap)<.012){slot=h;break;}
            V at=cap-Y*.64;
            box(at-Y*.201,v(step*.89,.32,step*.92),DARK,.86);
            box(at-Y*.087,v(step*.724,.142,step*.727),BLACK,.32);
            if(!lod&&slot>=0){
                rod(at,at+Y*.06,step*.34,BLACK,14);
                ring(at+Y*.085,ID,step*.345,.085,.079,12,STEEL,.133,.7);
                rod(at,at+Y*.127,.612,PLATE,12,.138,.71);
            }
            size_t start=verts.size();
            box(at+Y*.309f,v(step*.862,.42,step*.85),PLATE,.66);
            if(!lod){
                box(at+Y*.531f,v(step*.766,.096,step*.743),STEEL,.86);
                box(at+Y*.591f-X*step*.24,v(step*.073,.06,step*.702),STRIPE,.73);
                box(at+Y*.588f+X*step*.28,v(step*.16,.07,step*.36),BLACK,.63);
            }
            // The same hinge transform is evaluated for the shadow camera.
            if(slot>=0)for(auto n=start;n<verts.size();n++){
                auto &uv=verts[n].attrib;
                uv.x=at.y+.16f;uv.y=at.z-step*.432f;
                uv.z+=1000.f+100.f*slot;
            }
        }
    }
    #include "foundry.inc"
    #include "marathon.inc"
    #include "stalwart.inc"
#include "fighter.inc"
};
