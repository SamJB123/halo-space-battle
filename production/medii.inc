// Internal references are in the same inertial coordinates as the Fifth
// Fleet. FFG-142 is a separate Home Fleet command throughout the action.
namespace Keyes {
constexpr float strike=Closing::touchdown-Closing::core;
constexpr float touchdown=Closing::impactClock+(Closing::touchdown-Closing::victim)-17.28f;
constexpr float deck=48.382f;
constexpr V roof={24.61f,deck+1.096f,1.627f};
inline V star(float b){
    return Crucible::outer(Crucible::zero+b)*Crucible::outbound(b);
}
inline V coast(){
    static const V speed=star(strike)-star(strike-1);
    return speed;
}
inline Basis heading(){return face(v(-.985,-.164,.083),v(-.193,-.319,-.883));}
inline V relativeSpeed(){return v(-5.87f,-18.731f,.586f);}
inline V guide(float dt){
    // The ship decelerates into the meeting point. Both routes are
    // tangent to the measured velocities at the leading edge of impact.
    float k=std::min(0.f,dt);
    float u=-k;
    float roll=u*u/(1.f+.168f*u);
    return roof+relativeSpeed()*dt+v(37.7f*roll,23.1f*roll,-3.51f*roll);
}
inline Pose flight(float seconds){
    float dt=seconds-touchdown;
    Basis bow=heading();
    static const V at=star(strike);
    V hull=at+coast()*dt-bow*guide(dt);
    if(dt>0){
        // Bring the nose down to the sub-solar limb and put the drives
        // back in after taking John aboard.
        float turn=s(dt,.53,7.96),twist=s(dt,1.07,8.61);
        Basis dive=face(descent,bow.y)*rx(.914);
        V before=coast()-bow*relativeSpeed();
        auto integral=[](float q,float span){
            float r=sat(q/span);return span*r*r*r*(1-.5f*r)+std::max(0.f,q-span);
        };
        hull+=(descent*324-before)*integral(dt-.867f,5.71f)
             +descent*691*integral(dt-5.913f,4.21f);
        bow=MarkVI::interpolate(bow,dive,turn)*rx(-.227f*sinf(twist*PI));
    }
    return {hull,bow};
}
inline Pose station(float t){
    float u=std::max(0.f,t-36.f);
    return {cairo*v(-.066f*u*u,-8.1f-u*.571f,449.f+.195f*u*u),cairo.b*ry(-.018*u)};
}
inline Pose guard(float t){
    return {v(-968,1241,6178)+v(-39,8,-17)*(t-192.64f),face(v(-.639,-.39,-.71),v(.421,.696,-.183))};
}
inline Pose rescue(float t){
    constexpr float first=47.55f,tee=192.64f,last=touchdown-4.491f;
    if(t<first)return station(t);
    if(t<tee){
        static const Transfer dep(first,tee,station,guard,v(-1298,973,1397));
        return dep(t);
    }
    if(t<last){
        static const Transfer path(tee,last,guard,flight,v(-6203,1817,566));
        return path(t);
    }
    return flight(t);
}
} // Keyes

