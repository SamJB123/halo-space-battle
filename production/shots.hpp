#include "refit.hpp"
#include "markvi.hpp"
#include "interior.hpp"
#include "foundry.hpp"
#include "payload.hpp"
#include "timeline.hpp"
#include "prologue.hpp"
#include "craft.hpp"
#include "mac.hpp"
#include "ordnance.hpp"
#include "homefleet.hpp"
#include "covenant.hpp"
#pragma once
#include "stage.hpp"
#include "riven.hpp"
vector<Mesh> geometry(){
    vector<Mesh> list;
    for(int i=0;i<RELIC;i++)for(int lod=0;lod<3;lod++){
        if((i>=MK_HELM&&i<=MK_BOOT)||i==MK_NECK){
            MarkVI::Armor cast("Mark VI",lod);cast.build(i);list.push_back(std::move(cast));continue;
        }
        if(i==AIRLOCK||i==LDOOR||i==RDOOR){
            Ventral::Loading hatch("Airlock",lod);
            if(i==AIRLOCK)hatch.lock();else hatch.leaf(i==LDOOR?-1:1);
            list.push_back(std::move(hatch));continue;
        }
        if(i==OUTFIT){
            Refit layer("Marathon equipment",lod);layer.fit();list.push_back(std::move(layer));continue;
        }
        if(i==GALLERY||i==POWER_HALL||i==PINCH){
            Foundry a("Power galleries",lod);
            if(i==GALLERY)a.gallery();if(i==POWER_HALL)a.chamber();if(i==PINCH)a.bank();
            list.push_back(std::move(a));continue;
        }
        if(i==SYFON_FRAME){
            Section decks("Carrier decks",lod);decks.core();list.push_back(std::move(decks));continue;
        }
        if(i>=WRECK&&i<SYFON_FRAME){
            Mesh shard("Moncton section",lod);
            segregate(shard,list[CAIRO*3+lod],i-WRECK);
            list.push_back(std::move(shard));continue;
        }
        if(i==BOMB||i==SPINDLE||i==LOCKER){
            // The otherwise unused second casting keeps full subdivision
            // on the close departing bomb, including the exposed stern grips.
            bool launch=i==BOMB&&lod==1;
            Payload c("Bay",launch?0:lod);
            c.launchCasting=launch;
            if(i==BOMB)c.core();if(i==SPINDLE)c.spindle();if(i==LOCKER)c.locker();
            list.push_back(std::move(c));continue;
        }
        if(i>=KET_FRAME&&i<=CRUISER_FRAME){
            Section inner("Bulkheads",lod);
            if(lod<2){if(i==KET_FRAME){
                inner.ket();Aux backing("liner",lod);backing.ket(true);
                inner.verts.insert(inner.verts.end(),backing.verts.begin(),backing.verts.end());
            }else inner.human(i==FRIGATE_FRAME);}
            list.push_back(std::move(inner));continue;
        }
        if(i==CLASP||i==SALLY||i==KET||i==SYFON||i==BOARDER||i==SERAPH){
            Aux c(i==KET?"Ket":"Syfon",lod);
            if(i==SALLY)c.bay();if(i==CLASP)c.brake();if(i==KET)c.ket();if(i==SYFON)c.syfon();if(i==BOARDER)c.tick();if(i==SERAPH)c.seraph();
            list.push_back(std::move(c));continue;
        }
        if(i==PELICAN){D77::Dropship hull("Pelican",lod);hull.build();list.push_back(std::move(hull));continue;}
        Flight a("model"+std::to_string(i),lod);
        if(i==MONITOR)a.monitor();
        if(i==SHIELD)Veil::field(Veil::Class(lod)).skin(a,2);
        if(i==COLLAR)a.collar();
        if(i==ARCHER){
            a.rod(O,X*6.7,.58,PLATE,24,.64);
            a.rod(X*6.7,X*8.71,.63,LIGHT,24,.23);
            a.rod(X*8.71,X*8.96,.23,BLACK,16,.094);
            for(float x:{1.23f,5.91f,6.34f}){
                a.rod(X*x,X*(x+.172),.675,x<6.3?BLACK:STRIPE,24);
            }
            a.rod(-X*.33,X*.59,.51,STEEL,16,.44);
            a.rod(-X*.35,-X*.31,.411,HOT,16);
            for(int i=0;i<4;i++){
                Basis b=rx(i*PI*.5);
                a.slab(b*v(1.71,.69,0),{1.91,.27,.12},DARK,.33,1,b*rz(-.061));
                a.box(b*v(4.52,.61,0),{2.51,.062,.17},STEEL,1,b);
            }
        }
        if(i==ROUND){
            // Forged penetrator. The four narrow induction seams remain hot
            // for the first instants out of the barrel. There is no rocket motor.
            auto turn=[&](float x,float x1,float r,float r1,int material,float power=1.f){
                a.rod(X*x,X*x1,r,material,72,r1,power);
            };
            turn(-17.41,-17.03,1.88,2.165,DARK);
            turn(-17.03,-3.71,2.166,2.128,STEEL);
            turn(-3.73,-3.62,2.146,2.19,BLACK);
            turn(-3.62,-3.36,2.191,2.184,DARK);
            turn(-3.36,-2.9,2.18,2.098,STEEL,1.23);
            turn(-2.91,-.42,2.098,1.416,STEEL,1.59);
            turn(-.422,-.154,1.417,1.293,LIGHT,.61);
            turn(-.154,0,1.293,1.066,STEEL,.937);
            for(int j=0;j<4;j++){
                float x=-16.483+j*3.268f;
                turn(x,x+.116,2.169,2.23,DARK);
                turn(x+.116,x+.172,2.231,2.232,STEEL);
                turn(x+.172,x+.301,2.223,2.223,BLUE,.569f);
                turn(x+.301,x+.472,2.231,2.234,STEEL);
                turn(x+.472,x+.595,2.224,2.173,DARK);
                for(int k=0;k<12;k++){
                    Basis b=rx(k*PI/6+.027);
                    a.box(b*v(x+.222,2.23,0),{.424,.043,.276},STEEL,.683,b);
                    a.box(b*v(x+.38,2.25,0),{.096,.023,.129},BLACK,.57,b);
                }
            }
            for(int k=0;k<12;k++){
                Basis b=rx(k*tau/12);
                for(int j=0;j<4;j++){
                    float r=2.151f-.007*j;
                    a.slab(b*v(-14.61f+j*3.268f,r,0),{2.346,.076,.56},DARK,.25,.81,b);
                    a.box(b*v(-14.71f+j*3.268f,r+.039,0),{1.769,.011,.078},BLACK,.57,b);
                }
            }
            turn(-17.49,-17.412,1.698,1.714,STEEL);
            turn(-17.52,-17.49,1.194,1.231,DARK);
            a.ring(-X*17.49,rz(1.571),1.707,.052,.051,48,BLUE,.118,.2);
        }
        if(i==NAMEPLATE)a.tornBelt();
        if(i==DEBRIS){a.beam({{-.62f,.11,0,.21,.17},{.05,0,0,.5,.78},{.62,-.13,0,.19,.38}},DARK);a.box({0,.19,0},{.6,.14,.63},STEEL);a.box({.22,-.13,0},{.35,.2,.8},PLATE);}
        if(i==MALTA)a.station(true);if(i==GOALKEEPER)a.turntable();
        if(i==CRADLE)a.cradle();if(i==BARREL)a.recoilBarrel();if(i==SCAR&&lod<1)a.puncture([](V p){return Grapple::depth(0,O)-Grapple::depth(0,v(0,p.y,-p.z));});
        if(i==CAIRO)a.station();if(i==STALWART)a.frigate();if(i==MARATHON)a.cruiser();if(i==LONGSWORD)a.sword();
        list.push_back(std::move(a));
    }
    Riven::make(list);
    Sea::append(list);
    for(int id=STING;id<PORT_GLASS;id++)for(int lod=0;lod<3;lod++){
        Flight f("Grapple",lod);
        if(id==STING)f.sting();else f.bellows(id==BELLOWS_FLAT?12:id==BELLOWS_PORT?15:0);
        list.push_back(std::move(f));
    }
    for(int id=PORT_GLASS;id<TRANSFER_WELL;id++)for(int lod=0;lod<3;lod++){
        Ventral::Loading pane("Pressure laminate",lod);
        pane.glazing(id==PORT_GLASS?-1:1);
        list.push_back(std::move(pane));
    }
    for(int lod=0;lod<3;lod++){
        Aux shaft("Transfer well",lod);
        if(!lod)shaft.bay(true);
        list.push_back(std::move(shaft));
    }
    assert(list.size()==COUNT*3);
    return list;
}
#include "tests.hpp"
#include "camera.hpp"
Stage film(float t,int test){
    if(test==-1)return modelTest(0,int(t*25));
    if(!test)return edit.scene(t);
    return modelTest(t,test);
}
