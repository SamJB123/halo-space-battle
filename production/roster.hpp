#pragma once
#include "ordnance.hpp"
#include "reelclock.hpp"
// Physical positions are in metres with Malta at zero. Only the flight
// camera and the interior cameras need smaller working coordinate systems.
namespace Theatre {
    inline Pose shipAt(int id,float seconds);
    inline bool isGuard(int);
    inline bool isScout(int);
    inline bool inshore(int);
    inline Pose defence(int,float);
    inline Pose gunToOrbit();
    inline Pose intoGun(Pose p);
    inline V salvoCentre();
    inline Pose approachFleet(int id);
    inline float boardingClock(float score);
}
// Production slots, never fictional UNSC pennants. Only named ships get hull lettering.
// The ship with Keyes at Cairo is tracked separately (Home Fleet, Battle Group Medii).
namespace Cast {
constexpr int Canberra=0, Lucky=1, SayMyName=2;
constexpr int Cruisers=8, Frigates=67, Fifth=Cruisers+Frigates;
constexpr int Day=Fifth,Penance=Day+1, FirstKet=Penance+1, Regret=2+13, Amber=Fifth+Regret, Total=Amber+1;
constexpr int C(int ordinal){return ordinal;}
constexpr int F(int ordinal){return Cruisers+ordinal;}
constexpr int K(int ordinal){return FirstKet+ordinal;}
constexpr int model(int id){
    return id<Cruisers?MARATHON:id<Fifth||id==Amber?STALWART:id<FirstKet?SYFON:KET;
}
constexpr const char* name(int id){
    switch(id){
        case Canberra: return "UNSC Canberra";
        case Lucky: return "UNSC Feeling Lucky";
        case SayMyName: return "UNSC Say My Name";
        case Day: return "Day of Jubilation";
        case Penance: return "Solemn Penance";
        case Amber: return "UNSC In Amber Clad";
        default:return "";
    }
}
constexpr float lost(int id){
    switch(id){
        case F(42):return 123.954f;
        case C(7):return 135.474f;
        case K(4):return 141.232f;
        case F(66):return 147.260f;
        case K(0):return 107.676f;
        case Lucky:return Closing::impactClock-17.28f;
        case Day:return Closing::lostDay;
        default:return 1e6f;
    }
}
constexpr bool present(int id,float t){return t<lost(id);}
inline void ship(Battle &a,int id,Pose p,int lod=0,float throttle=1,bool marks=true,Q hit={},Q path={},float age=0){
    assert(id>=0&&id<Total);
    int code=!marks?-1:id==Amber?142:id==Canberra?70:id==Lucky?71:id==SayMyName?72:-1;
    a.craft(model(id),p,lod,throttle,code,hit,path,age);
    a.placements.back().registry=id;
}
inline void identify(Battle &a,int id,size_t from){
    for(size_t i=from;i<a.placements.size();i++)if(a.placements[i].mesh/3==model(id))
        a.placements[i].registry=id;
}
// The same eight divisions hold the line in the establishing shot and at Harper's order.
// Deliberate gaps leave each cruiser a clear forward arc. The seven rearmost frigates
// cover the far edge of the formation. Distances are metres, local +X is out-system.
inline V station(int id){
    constexpr V centers[]={{0,0,0},{5953,-496,-4287},{-3254,1753,-4970},{3129,783,-2523},
                         {-5432,-1647,-7761},{821,969,-9376},{8037,1117,-11721},{-7477,-1155,-12823}};
    if(id<Cruisers)return centers[id];
    int k=id-Cruisers;
    constexpr V near[]={{-1026,-304,737},{1101,377,-643},{-738,352,-791},{796,-349,-1307},
                        {-1468,21,-1825},{1613,4,-2022},{-532,671,-2130},{317,-659,-2371},
                        {238,225,-3412}};
    int division=k%8;
    Rng r(742+29*id);
    V p=centers[division]+near[k/8];
    if(division)p+=r.box({232,204,349});
    if(id==F(17))p+=v(545,1350,97);
    if(id==F(49))p+=v(-238,-481,382);
    if(id==F(65))p+=v(-14247,-4215,-8651);
    return p;
}
inline int detail(float d){return d<1940?0:d<4760?1:2;}
}
using Cast::ship;
using Cast::C;
using Cast::F;
using Cast::K;

