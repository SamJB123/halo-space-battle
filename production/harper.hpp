#pragma once
#include "fifth.hpp"

// The camera finds a fleet that was already there. Close views of the forward
// armour, then a raking angle down the line as the ships fire in sequence.
constexpr float harperVolley=189.229f, collapseAt=209.391f;

constexpr float luckyAt=Closing::impactClock;
inline V screenPosition(int id,float t){
    if(Theatre::isGuard(id)||Theatre::isScout(id)||Theatre::inshore(id))
        return Theatre::defence(id,t-17.28f).p;
    V p=v(-13680,182,3127)+Cast::station(id);
    // Two frigates climb above the forward elements before taking a second shot.
    if(id==F(22)||id==F(18))p.y+=208*s(t,190,201);
    // Maintain clear lines of fire for the division on the distant wing.
    if(id==Cast::SayMyName||(id>=8&&id%8==2))p+=v(0,3380,-112);
    if(id==F(48))p.y-=590;
    if(id==F(9))p.y+=467*s(t,209,215);
    if(id==F(16))p.y-=583;
    // Once the second salvo is clear, Canberra and the nearest two
    // frigates climb together to keep Day below their weapons plane.
    if(id==Cast::Canberra||id==F(0)||id==F(8))p.y+=2341*s(t,216.41,242.24);
    if(id==F(59))p.y+=672*s(t,212.73,231.39);
    if(id==F(9))p.y+=483*s(t,219.21,240.47);
    if(id==F(49))p.y-=517*s(t,225.19,243.6);
    if(id==F(28))p.z-=1032*s(t,241.21,262.31);
    if(id==F(62))p.y-=273*s(t,216.7,235.44);
    if(id==F(61))p.y+=561*s(t,213.2,231.4);
    if(id==F(9))p.y+=244*s(t,161.1,177.9)*s(t,202,191.1);
    float k=t-harperVolley;
    V velocity=v(111, -7, -8);
    if(id>=8)velocity+=v(26+14*sinf(id),4*cosf(id),2*sinf(id*.42f));
    if(id==Cast::Lucky){
        // Her captain tries to slip under the carrier. The ventral projector tracks her.
        V end=flagship(luckyAt)*v(-427,-2074,-278);
        velocity=(end-p)/(luckyAt-harperVolley);
        V line=p;
        p.z-=787*s(t,189.11f,196.21f)*s(t,213.45f,198.9f);
        p.y-=2912*s(t,192,214)*s(t,239.62f,225.28f);
        // Once clear of the line she banks under Day. Match velocity at both
        // ends, then coast through the shot when the engines fail.
        constexpr float divert=220.1f;
        if(t>divert){
            float span=luckyAt-divert;
            V start=line+velocity*(divert-harperVolley)-Y*2912;
            Pose day=flagship(luckyAt);
            V close=day*v(-524,-1374,-172);
            V coast=day.b*v(-238,-27,27)+v(-72,22,8);
            if(t>=luckyAt)return close+coast*(t-luckyAt);
            float u=(t-divert)/span;
            return start+(close-start)*smooth(u)+
                 span*u*(1-u)*((1-u)*velocity-u*coast);
        }

    }
    if(id==Cast::SayMyName)velocity*=.53f;
    return p+velocity*k;
}
// Three divisions and their screens keep Day occupied. Four
// divisions concentrate fire on individual cruisers. Regret is gone.
// Zero means Day. Positive values are screenCruiser slots plus one.
inline int quarryOf(int id){
    constexpr int aims[8]={0,0,0,3,2,6,5,0};
    return aims[id%8];
}
inline V fieldOrigin(int n){return n?Riposte::fieldCenter:carCenter;}
inline Pose objective(float t,int n){return n?screenCruiser(t,n-1):flagship(t);}
inline float firingTime(int id,int salvo=0){
    if(id==0)return salvo?206.506f:harperVolley;
    Rng r(id*619+41+salvo*62154);
    if(!salvo)return 189.266f+r.f(.08,6.29);
    return 201.23f+r.f(.28f,4.16f);
}
inline Pose firingLine(int id,float t){
    int n=quarryOf(id);
    float flight=length(screenPosition(id,t)-objective(t,n).p)/(n?(id<8?6117:5103):6370);
    Rng r(1331+id*881);
    V spread=r.box(n?v(237,87,163):v(851,285,627));
    if(id==Cast::Lucky||id==F(50))spread*=.33f;
    V aim=objective(t+flight,n)*(fieldOrigin(n)+spread);
    V p=screenPosition(id,t);
    V out=norm3(aim-p);
    float outOfLine=s(t,201,210);
    if(id==Cast::Lucky){
        V end=flagship(luckyAt).b*norm3(v(-.75,.304,.53));
        out=norm3(out*(1-outOfLine)+norm3(v(1,.043,.084))*outOfLine);
        float turn=s(t,209,238);out=norm3(out*(1-turn)+end*turn);
    }
    V up=id==F(52)?norm3(v(-.38,.818,.441)):Y;
    return {p,face(out,up)*rx(.117f*cosf(id*2.413)+.069f*sinf(t*.337f+id*2.69f))};
}
inline Pose deployed(int id,float t){
    return Theatre::shipAt(id,t-17.28f);
}
// Find the first contact in the moving hull frame. The pre-collapse
// velocities and headings here are constant over the flight.
struct Contact {float dt;V local;};
inline Contact hitShield(V p,V velocity,float start,int n){
    Pose car=objective(start,n);
    V u=car.b.inv(p-car.p);
    V d=car.b.inv(velocity-(objective(start+1,n).p-car.p));
    auto& grid=Veil::field(n?Veil::Ket:Veil::Syfon);
    float s=grid.contact(u,norm3(d),length(d)*9.5f);
    if(s<0)return {-1,{}};
    float dt=s/length(d);
    return {dt,u+dt*d};
}
// Angular reach of unresolved firing cores in the long view. Integrate
// the bright trail across the gate without extending a path in time or
// changing its endpoints. The result is resolution-independent.
inline float fleetLens(const Battle& a,V at){
    float distance=length(at-a.eye)*tanf(.5f*rad(a.fov));
    return s(a.time,193.51f,197.23f)*s(a.time,209.08f,205.91f)*s(distance,761.f,11811.f);
}
inline V muzzleAt(int id,int j=0){return id<8?v(584,33+48*j,0):v(231,-15,0);}
void broadside(Battle &a,int id,int salvo){
    int n=quarryOf(id);
    float t=a.time,go=firingTime(id,salvo);
    if(t<go-2.5||t>go+7)return;
    if(id==Cast::Lucky&&salvo)return;
    bool cruiser=id<8;
    for(int j=0;j<(cruiser?2:1);j++){
        float start=go+j*(id==0?.32f:.157f);
        float b=t-start;
        Pose h=deployed(id,start);
        V p=h*muzzleAt(id,j),dir=h.b.x;
        float speed=cruiser?6117.f:5103.f;
        auto strike=hitShield(p,dir*speed,start,n);
        if(strike.dt<=0)continue;
        float when=start+strike.dt;
        if(!n&&when>collapseAt+.036f)continue;
        V hit=p+dir*strike.dt*speed;
        float scale=cruiser?1.f:.56f;
        V tube=deployed(id,t)*muzzleAt(id,j);
        float wind=s(b,-2.31,-.17)*s(b,.113,-.012);
        if(wind>.002){
            a.glow(tube,108*scale,ARC*wind*wind*.28,3);
            a.fx(5,tube,{},452*scale,ICE*wind*.18,0,0,0,.009);
            if(id==0)a.light(tube+dir*17,ARC*.41*wind,96);
        }
        if(b<-.05)continue;
        float spill=fleetLens(a,p+dir*std::clamp(b*speed,0.f,strike.dt*speed));
        a.shot(p,hit,start,speed,4.6*scale*(1+.82*spill),619*scale,ICE,3.9*(1+.36*spill));
        auto& trace=a.paths.back();
        trace.gun=id;trace.mark=n?K(n==7?10:n):Cast::Day;trace.trace=410000000+id*10+j+salvo*4;
        a.light(tube+dir*17,ICE*9*pulse(b,0,.034,.119),205*scale);
        a.flare(tube+dir*4,132*scale,b,.112,ICE,2.5);
        if(b>0&&b<1.04){
            V end=dir*std::min(631.f*scale,b*speed);
            a.wake(p,end,35*scale,ARC*expf(-b*5.41f),b);
            a.fire(tube+dir*(34+107*b),61*scale,b,.63,474,ICE,1,.59);
            if(id==0)a.eject(p,dir,.736,4.1,517,b,76,772,ICE,0);
        }
        float arc=t-when;
        if(arc<0||arc>1.49)continue;
        Pose car=objective(t,n);
        V point=car*strike.local;
        float shield=n?1:s(t,collapseAt+.19,collapseAt);
        a.flare(point,(n?139:264+124*salvo)*scale,arc,.104,LILAC,1.4*shield);
        if(shield>.01&&(cruiser||id%4==0||salvo))
            a.shield(car,n?Veil::Ket:Veil::Syfon,strike.local,arc,.41f+.33f*scale,scale*shield*.82f);
    }
}

inline V door(int id,int index){
    return Deck::launch(id<8,index);
}
inline float archerAt(int id){
    Rng rng(913+id*1973);
    if(id==0)return 191.73;
    if(id==F(1))return 200.52;
    return 191.18+rng.f(.06,8.52);
}
inline void archers(Battle& a,int id){
    float fire=archerAt(id);
    if(a.time<fire-.39||a.time>fire+15||id==Cast::Lucky)return;
    Rng r(37+131*id);
    int n=quarryOf(id);
    int qty=id==0?32:id==F(1)?18:id<8?12:6;
    for(int j=0;j<qty;j++){
        float start=fire+j*(id==0?.098f:.078f)+r.sym(.021);
        float age=a.time-start;
        float dur=(id==F(1)?7.51f:r.f(7.08,10.73))+.074f*sinf(j*3.12);
        float strong=id==F(1)||id==0?1:.66;
        float loft=r.f(128,421);
        float fan=r.f(86,319)*(j%2?1:-1);
        if(id==F(7))loft+=296;
        Pose car=objective(start+dur,n);
        V mark=r.box(n?v(341,51,68):v(1112,211,338));
        if(age>dur+1.08||(!n&&start+dur>collapseAt))continue;
        a.cell(id,j,age);if(age<-.15)continue;
        Pose h=deployed(id,start);
        V launch=h*door(id,j);
        auto& grid=Veil::field(n?Veil::Ket:Veil::Syfon);
        V impact=car*grid.first(car.b.inv(launch-car.p),mark);
        V velocity=(deployed(id,start+.05f)*door(id,j)-deployed(id,start-.05f)*door(id,j))*10;
        Deck::Flight route{launch,impact,velocity,h.b.y*loft,h.b.z*fan,dur};
        auto missile=[&](float b){return route.at(b);};
        V p=missile(age);
        float fade=(1-.68*s(age,2.21,4.91))*strong;
        a.trajectory(launch,impact,p,2,age<dur&&age>0,id,n?K(n==7?10:n):Cast::Day,420000000+id*100+j);
        float far=s(length(a.eye-p),461,1077);
        float scatter=fleetLens(a,p);
        auto now=deployed(id,a.time);
        V throat=now*door(id,j);
        float pad=s(length(a.eye-throat),461,1077);
        a.glow(throat,11+13*pad,EMBERS*pulse(age,.057,.046,.061)*.51);
        if(age<0){
            a.ejectArcher(throat,now.b,age,loft);
            continue;
        }
        if(age<dur){
            float ignition=s(age,.004,.043);
            a.archerBody(route,h.b,age,ignition,strong);
            if(pad<1){
                a.flare(throat,11,age-.062,.049,EMBERS,1-pad);
                if(age<.69)a.fire(throat+h.b.y*age*12,4.81,age,.36,71,SUN,0,.41*(1-pad));
            }
            a.spark(p,(3.91+9.31*scatter)*strong,EMBERS*((.89+2.11*scatter)*fade*far*ignition));
            a.line(p,missile(age-.051),(2.13+4.93*scatter)*strong,EMBERS*((3.71+6.3*scatter)*fade*far*ignition),.72);
        }
        for(int m=0;m<12;m++){
            float u=age-m*.095;
            if(u<.005||u>=dur+.1)continue;
            float scale=(.33f+.67f*s(length(a.eye-p),126,812))*s(u,.005,.021);
            a.line(missile(u),missile(u-.097),scale*strong*(3.64f+m*.67f+2.58*scatter),SUN*((.447f+1.079f*scatter)*fade*expf(-.265f*m)));
        }
        float b=age-dur;
        if(b>=0&&b<.65){
            V local=car.b.inv(impact-car.p);
            Pose carrier=objective(a.time,n);
            V p=carrier*local;
            a.flare(p,93,b,.057,EMBERS,.91);
            if(j%6==0)a.shield(carrier,n?Veil::Ket:Veil::Syfon,local,b,.32,.37);
        }
    }
}
inline void net(Battle& a,bool outer=true,bool closeWing=false){
    float t=a.time;
    for(int i=0;i<Cast::Fifth;i++){
        if(closeWing&&i==Cast::Lucky)continue;
        if(!Cast::present(i,t-17.28f))continue;
        Pose p=deployed(i,t);
        int lod=i==Cast::Canberra?0:Cast::detail(length(a.eye-p.p));
        ship(a,i,p,lod,i==1?1.49:.94+.19*s(t,186,191));
        if(!outer)continue;
        broadside(a,i,0);
        if(t>190.8)archers(a,i);
        if(t>198.6)broadside(a,i,1);
    }
}
#include "wideshot.inc"
void fifthFleet(Battle& a,float t){
    localOrbit(a);
    float b=t-harperVolley;
    a.bloom=1.26;a.weave=.0024;a.exposure=.72;
    Pose p=deployed(Cast::Canberra,t);
    a.sc=p.p;
    // Track the launch across the deck and widen to the missile screen.
    // Canberra stays in front until we can read the entire field.
    const LensMark sweep[]={
        {184.76,{1162,1870,2319},{53,33,0},36,0},
        {189.23,{1036,1874,2227},{114,29,0},36,-.019},
        {190.52,{578,1131,1665},{119,62,0},43,-.033},
        {191.64,{211,682,1226},{71,94,-53},51,-.078},
        {192.43,{57,467,961},{7,119,-71},59,-.071},
        {193.04,{-102,386,883},{-15,137,-111},65,-.013},
        {194.13,{-473,394,998},{77,187,-174},71,.061},
        {195.10,{-497,509,1503},{613,191,-530},77,.106},
        {196.19,{486,771,1916},{2106,68,-1054},82,.129},
        {197.13,{2116,924,1241},{3698,-6,-1713},80,.109}};
    auto m=moveLens(sweep,t);
    a.frame(p*m.eye,p*m.point,m.fov,m.roll,p.b.y);
    float go=s(t,190.74,193.11);
    a.exposure=.72-.032*s(t,186,189)-.28*pulse(b,.091,.151,.35)+.031*go;
    a.shake=.021*pulse(b,.07,.109,.28)+.008*pulse(b,.367,.099,.31);
    a.iris=.56+.52*s(t,185,188)+.53*s(t,195,200);
    a.focus=length(m.point-m.eye);
    a.span=931+312*s(t,185,187)+2534*s(t,193,197)-3276*s(t,197.33,200.28);
    a.sc=p*m.point;
    BroadsideLens::compose(a,t);
    net(a);
    ship(a,Cast::Day,flagship(t),2,.89);
    ship(a,Cast::Penance,flagship(t,1),0,1.07+1.12*s(t,167.48,169.36));
}

