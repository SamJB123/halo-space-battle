#pragma once
#include "reprisal.hpp"
#include "magazine.hpp"
// One three-dimensional exchange across both shots. The silver ship takes
// the salvo on its field, then releases a torpedo beneath the missile stream.
namespace Riposte {
constexpr V flank={-3426,1456,8528};
constexpr V screen={-152,-18,-983};
constexpr V fieldCenter={-38,-27,0};
constexpr V breach={-63,9,31};
constexpr float chargeAt=142.34f,send=145.47f,impactAt=Cast::lost(F(66));
inline Pose frigate(int id,float t){
    float b=t-139.12f;
    switch(id){
        case F(33):return {v(83,3,-7)*b,ry(.04)*rx(-.071)};
        case F(13):return {v(366,111,-711)+v(97,11,-11)*b,ry(.12)};
        default:return {v(1216,-416,792)+v(148,6,-14)*(t-impactAt),ry(-.061)*rx(.09)};
    }
}
inline Pose target(float t){
    return {v(5417,985,-647)+v(-102,-13,19)*(t-145),ry(PI+.03)*rx(-.058)};
}
inline V lens(Pose h){return h*v(-123,-131,0);}
inline V point(){return frigate(F(66),impactAt)*breach;}
inline V origin(){return lens(target(send));}
inline V axis(){return norm3(point()-origin());}
inline V plasma(float t){
    float u=lin(t,send,impactAt);
    u*=.634f+.366f*u;
    return origin()+(point()-origin())*u+v(-15,-64,74)*(4*u*(1-u));
}
constexpr float interval=.112f;
inline float release(int id,int index=0){return (id==F(33)?138.906f:139.92f)+interval*index;}
inline void rockets(Battle &a,int id){
    float t=a.time;
    Pose current=Theatre::defence(id,t);current.p-=Riposte::flank;
    int n=id==F(33)?24:11;
    bool close=t<142.16f;
    ship(a,id,current,(close&&id==F(33))?0:1,.96);
    for(int i=0;i<n;i++){
        float start=release(id,i),age=t-start;
        int slot=i+1>=n&&i%2==0?i:(i^1);
        a.cell(id,slot,age);
        if(age<-.149f)continue;
        Rng r(217*i+77*id);
        float hit=144.39f+(start-138.906f)*.411f+r.sym(.087f);
        float duration=hit-start,b=t-hit;
        if(b>1.143f)continue;
        Pose from=frigate(id,start);
        V socket=Deck::launch(false,slot);
        V launch=from*socket;
        Pose carrier=target(hit);
        V aim=v(318+r.sym(272),-19+r.sym(24),r.sym(57));
        V mark=Veil::field(Veil::Ket).first(carrier.b.inv(launch-carrier.p),aim);
        V contact=target(hit)*mark;
        V rise=from.b.y*r.f(161,377),offset=from.b.z*(i%2?1:-1)*r.f(28,154);
        Deck::Flight f{launch,contact,frigate(id,start+1).p-from.p,rise,offset,duration};
        V p=f.at(age),dir=f.course(age);
        V cap=current*socket;
        a.trajectory(launch,contact,p,2,age>=0&&b<0,id,K(7),8100000+id*100+i);
        if(age<0){
            a.ejectArcher(cap,current.b,age,length(rise));
            continue;
        }
        if(age<.374){
            float kick=pulse(age,.056,.05,.074);
            a.flare(cap,7.31,age-.073,.043,EMBERS,1.08);
            a.light(cap+current.b.y*3,EMBERS*kick*1.4,13);
            a.fire(cap+current.b.y*(1.61+17*age),3.26,age,.24,i+81,SUN,0,.71);
            a.fx(4,cap+current.b.y*(1.1+27*age),{},3+21*age,ICE,.13+age*1.25,i*31,.24*s(age,.379,.18));
            if(id==F(33))a.eject(cap+current.b.y,current.b.y,1.33,.034,54,age*2.1,9,311+i,EMBERS,0);
        }
        if(b<0){
            float power=s(age,.027,.101);
            float far=s(length(a.eye-p),476,1068);
            a.archerBody(f,from.b,age,power);
            a.glow(p,12,EMBERS*(power*.21*(1-far)),3);
            a.spark(p,2.28,EMBERS*(.81*far*power));
            a.line(p,f.at(age-.047),1.25,EMBERS*(2.1*far*power),1);
        }
        for(int j=0;j<19;j++){
            float u=age-.064f*j;
            if(u<.015||u>duration+.063)continue;
            V head=f.at(u),tail=f.at(u-.065);
            float power=expf(-j*.169)*s(u,0,.152)*s(b,.637,-.02);
            float w=.97f+.27*j;
            if(length_squared(head-tail)>.01)a.line(head,tail,w,SUN*(power*.26));
            if(j%2&&!close)a.glow(head,w*1.7,SUN*power*.077,2);
        }
        if(b>=0){
            Pose enemy=target(t);
            V pt=enemy*mark;
            a.flare(pt,54,b,.039,EMBERS,.76);
            if(i%4==0){
                a.shield(enemy,Veil::Ket,mark,b,.532,.234);
                a.eject(pt,-dir,1.16,.49,254,b*1.7,31,i+61,SUN,0);
            }
        }
    }
}
inline LensMark shift(LensMark k,V x){
    k.eye+=x;k.point+=x;return k;
}
inline LensMark track(LensMark x,LensMark y,float u){
    if(u<=0)return x;
    if(u>=1)return y;
    V eye=x.eye*(1-u)+y.eye*u;
    V p=x.point-x.eye,q=y.point-y.eye;
    V f=norm3(norm3(p)*(1-u)+norm3(q)*u);
    return {x.t,eye,eye+f*(length(p)*(1-u)+length(q)*u),x.fov*(1-u)+y.fov*u,x.roll*(1-u)+y.roll*u};
}
// Origin of the engagement relative to the two ruined batteries. The
// frigate drifts across the line of sight to the incoming carrier.
inline void rail(Battle& a,float t){
    Pose lead=frigate(F(33),t),victim=frigate(F(66),t),enemy=target(t);
    float b=t-impactAt,c=t-Counterfire::strike;
    const LensMark volley[]={
        {130.17,{19940,2734,-4704},{19501,2368,-8491},61,0.061},
        {130.64,{17804.06,2651.95,-3159.45},{17702.48,2398.14,-7514.67},58.903,0.031},
        {131.14,{14565,2694,-1848},{15947,2121,-6753},54,0.063},
        {131.77,{9972,2580,-292},{13439,1768,-5704},48,0.086},
        {132.32,{6510,2360,1241},{11371,1425,-4687},46,0.108},
        {133.09,{2369,1710,2930},{8051,1331,-3610},47,0.105},
        {133.78,{-682,1287,3696},{4896,721,-2122},54,0.105},
        {134.41,{-1547,732,2652},{1543,235,-550},61,0.113},
        {134.92,{-1633,481,1791},{367,3,-38},64,0.118},
        {135.35,{-1583,391,1529},{159,-45,0},63,0.134},
        {135.87,{-1511,336,1509},{47,-111,0},48,0.145},
        {136.3,{-1406,343,1572},{51,-94,26},50,0.16},
        {136.8,{-1135,373,1614},{78,-84,154},57,0.156},
        {137.51,{-687,310,1530},{113,-55,351},62,0.093}};
    const LensMark rack[]={
        {136.47,{-1244,398,625},{97,-68,-654},54,0.124},
        {137.05,{-920,357,631},{31,-37,-341},60,0.061},
        {137.61,{-531,238,447},{-2,5,-79},67,0.047},
        {138.13,{-128,114,211},{24,31,22},63,-0.042},
        {138.63,{14,67,106},{41,28,26},62,-0.079},
        {138.92,{27,61,94},{39,29,18},61,-0.064},
        {139.41,{-21,72,127},{24,44,6},65,0.071},
        {140.12,{-119,99,205},{-16,66,-16},71,0.161},
        {140.85,{-227,114,267},{-6,97,5},68,0.117},
        {141.49,{-218,135,281},{117,164,39},65,0.011},
        {142.16,{32,197,317},{517,235,16},62,-0.048}};
    const LensMark riding[]={
        {140.94,{-156,126,304},{181,108,-21},69,0.082},
        {141.45,{123,166,374},{611,235,-55},68,0.017},
        {141.94,{573,235,351},{1331,342,-132},65,-0.062},
        {142.41,{1181,342,227},{1888,425,-194},61,-0.095},
        {142.91,{2067,406,322},{2536,478,-263},63,-0.135},
        {143.39,{3381,453,397},{3739,564,-325},68,-0.132},
        {143.91,{4724,487,342},{4913,729,-454},69,-0.104},
        {144.44,{5551,507,113},{5344,816,-643},67,-0.13},
        {145,{5661,453,55},{5353,804,-647},68,-0.092}};
    const LensMark chase[]={
        {143.91,{-918,-351,977},{-755,-94,166},68,-0.127},
        {144.43,{-87,-375,840},{-274,-43,48},67,-0.13},
        {145.47,{84,-421,833},{-283,-66,54},67.4,-0.06},
        {145.91,{221,-332,1147},{-114,-24,-32},69,0.068},
        {146.36,{592,-614,2041},{-236,-21,-71},68,0.052},
        {146.87,{716,-226,1575},{-507,119,111},63,0.029},
        {147.31,{182,-59,981},{-11,-19,-26},53,0.135},
        {147.88,{-211,163,793},{14,-11,-36},62,0.121},
        {148.63,{-242,173,735},{39,-7,11},67,0.067},
        {149.84,{-283,217,684},{181,2,-31},70,0.033}};
    const LensMark reveal[]={
        {147.9,{-2392,1215,10184},{-2149,1068,9300},62,0.121},
        {148.36,{-2190,1173,10230},{-1821,1056,9365},68,0.095},
        {148.93,{-1904,1111,10247},{-1280,1128,9389},71,0.043},
        {149.5,{-1729,1050,10260},{-943,1183,9458},73,-0.011},
        {149.84,{-1703,1050,10269},{-920,1203,9474},74,-0.028},
        {150.11,{-1707,1053,10281},{-929,1205,9480},73,-0.036}};
    float u=lin(t,send+.016f,impactAt+.014f);
    float position=smooth(u)*(.559f+.441f*u);
    V driver=lens(enemy)*(1-position)+(victim*breach)*position;
    LensMark under=shift(moveLens(chase,t),driver);
    auto m=shift(moveLens(volley,t),screen);
    m=track(m,shift(moveLens(rack,t),lead.p),s(t,136.41,137.27));
    m=track(m,moveLens(riding,t),s(t,140.98,141.85));
    m=track(m,under,s(t,144.01,144.63));
    m=track(m,shift(moveLens(reveal,t),-flank),s(t,147.95,148.74));
    // Pan angles have their own spline. The old look-at shot crossed
    // a very short chord while flying underneath the Ket. This keeps the
    // camera ahead of the turn and carries momentum through the countershot.
    const LensMark pan[]={
        {141.48,{50.1,6.34,0},{0,0,0},0,0},
        {142.05,{58,7.24,0},{0,0,0},0,0},
        {142.47,{56.9,6.4,0},{0,0,0},0,0},
        {142.92,{54.1,6.2,0},{0,0,0},0,0},
        {143.37,{43.2,7.5,0},{0,0,0},0,0},
        {143.84,{22.5,11.3,0},{0,0,0},0,0},
        {144.26,{-0.6000000000000001,15.47,0},{0,0,0},0,0},
        {144.75,{-20.3,18.84,0},{0,0,0},0,0},
        {145.21,{-25,22.16,0},{0,0,0},0,0},
        {145.47,{-23,21.2,0},{0,0,0},0,0},
        {145.87,{-18,15.5,0},{0,0,0},0,0},
        {146.38,{-24,15.4,0},{0,0,0},0,0},
        {146.69,{-22,14.41,0},{0,0,0},0,0},
        {147.06,{-11,7.06,0},{0,0,0},0,0},
        {147.32,{-1,0.41,0},{0,0,0},0,0},
        {147.66,{12,-8.7,0},{0,0,0},0,0},
        {147.99,{16.23,-11.6,0},{0,0,0},0,0}};
    auto lock=moveLens(pan,t);
    float head=rad(lock.eye.x),pitch=rad(lock.eye.y);
    V dir=v(sinf(head)*cosf(pitch),sinf(pitch),-cosf(head)*cosf(pitch));
    float weight=s(t,141.47,142.05)*s(t,148.01,147.73);
    m.point=m.eye+norm3(norm3(m.point-m.eye)*(1-weight)+dir*weight)*length(m.point-m.eye);
    a.frame(m.eye,m.point,m.fov,m.roll);
    float travel=s(t,145.53,146.28)*s(t,147.41,146.83);
    float landing=s(t,132.74,135.11);
    float battery=s(t,136.22,138.39)*s(t,142.42,140.14);
    a.exposure=.792-.47*pulse(c,.07,.12,.39)-.31*pulse(b,.041,.072,.277);
    a.bloom=1.18;a.weave=.0038+.006*travel;
    a.iris=2.62f*(1-landing)+2.f*landing-1.92f*battery-1.37f*s(t,140.39,142.81)+1.08*travel;
    a.iris=std::max(a.iris,.075f);
    a.focus=length(m.eye-m.point)-11*battery;
    a.shake=.037*(pulse(c,.047,.056,.28)+.44*pulse(c,.85,.16,.45))+.007*bell(t,139.85,.83);
    a.shake+=.015*pulse(t,145.521,.11,.28)+.0061*bell(t,144.72,.31)+.029*pulse(b,.11,.104,.322);
    a.span=1544+6999*(1-landing)-1028*battery+1338*travel-521*s(t,142.01,144.58);
    a.span=std::max(a.span,460.f);
    a.sc=m.point;
    a.power=4.2-.4*s(t,140.82,143.12);
    // Carry the pan from the last frigate straight on to the advancing bow.
    float lift=s(t,147.79,149.89);
    a.focus=1/((1-lift)/a.focus+lift/10901.f);
    a.iris+=(1.06-a.iris)*lift;
    a.sc+=lift*(v(6040,3170,2982)-flank-a.sc);
    a.span+=lift*(4873-a.span);
}
inline void firstLine(Battle& a,float t){
    using namespace Counterfire;
    float c=t-Counterfire::strike;
    auto offset=Pose{screen,ID};
    Pose hull=offset*Counterfire::defender(t);
    if(t<137.42){
        for(int j=0;j<3;j++)accelerator(a,j,t,offset);
        ship(a,K(12),offset*attacker(t),2,.94);
    }
    if(c>-.63&&c<2.92){
        for(int i=0;i<6;i++){
            V socket=hull*v(-167+51*i,62,132);
            a.eject(socket,Z,.68,1.37,196,c-.46-.105*i,45,i+42,SUN,0);
        }
    }
    if(c<8.59)loss(a,hull,C(7),impact,223,c,bearing(Counterfire::strike));
    ship(a,F(38),{screen+v(-1477+89*c,-249,303),ry(.18)},1);
    ship(a,C(4),{screen+v(-2267+66*c,426,-3745),ry(.11)*rx(.093)},1);
    ship(a,F(21),{screen+v(-877+89*c,717,-2526),ry(.198)},1);
    auto other=Theatre::defence(F(16),t);other.p-=flank;
    ship(a,F(16),other,1);
}
void duel(Battle &a,float t){
    Pose victim=frigate(F(66),t),enemy=target(t);
    float b=t-impactAt;
    rail(a,t);
    firstLine(a,t);
    V d=norm3(plasma(std::max(send,t)+.01f)-plasma(std::min(impactAt,t)-.01f));
    if(t<=send)d=norm3(plasma(send+.01f)-origin());
    if(t>=impactAt)d=norm3(point()-plasma(impactAt-.01f));
    ship(a,K(7),enemy,t>139.24f?0:1,1);
    if(t>chargeAt-.01&&b<.075f){
        float wind=s(t,chargeAt,send-.21f);
        V at=t<send?lens(enemy)+d*(28*wind):plasma(t)+d*28*(1-s(t,send,send+.32f));
        float power=(.06+.97*wind)*s(b,.075,.024);
        a.port(enemy,v(-123,-157,0),91*s(t,145.07,145.39)*s(t,146.01,145.68));
        torpedo(a,at,d,8+38*wind,power);
        a.flare(lens(enemy)+d*28,137,t-send,.143,LILAC,.74);
        if(t>=send)a.trajectory(origin(),point(),at,1,b<0,K(7),F(66),8200000);
    }
    rockets(a,F(33));rockets(a,F(13));
    if(t<147.26f)ship(a,F(66),victim,t>140.15f?0:1,.91);
    else loss(a,victim,F(66),breach,107,b,d);
    ship(a,C(5),{v(-223,968,-1811)+v(108,0,7)*(t-138),ry(.09)},1,.85);
}
}


