// Aft trunk, forebody, then paired side sections on either side of
// each reactor transverse. Transform about each compartment's own inertia.
struct Leaf { V centre,drift,spin; };
inline Leaf motion(int i){
    if(i==0)return {{-2017,59,0},{-136,-4,-17},{-.041,-.012,.009}};
    if(i==1)return {{1083,57,-21},{89,8,17},{.018,.007,-.013}};
    float x=i<6?-1:1,y=i&2?-1:1,z=i&1?1:-1;
    return {v(-805+305*x,14+161*y,(x<0?472:327)*z),
            v(x*(42+8*y),y*(98+15*z)+13,z*(107-21*x)),
            v(.094*y-.013*x,.066*z,.091*x*y)};
}
inline Pose arc(int i,float age){
    Leaf k=motion(i);
    float travel=Crucible::impulseIntegral(age+.057,1.489f);
    float turn=Crucible::impulseIntegral(age-.241,2.28f);
    Basis r=axis(norm3(k.spin),length(k.spin)*turn);
    return {k.centre+k.drift*travel-r*k.centre,r};
}
inline void body(Battle& a,float r,Pose d){
    float age=r-collapse;
    float pressure=r-venting;
    float drive=(1.08f-.58f*s(pressure,.06f,.61f)+.344f*s(pressure,.73f,1.27f))*(1.f-s(age,-.11f,1.487f));
    if(pressure<0){
        Daylight::breachedShip(a,holes(r),d,0,drive);
        return;
    }
    for(int i=0;i<10;i++){
        auto part=d*arc(i,age);
        Q hole=q(Daylight::wound,117);
        Q axis=q(Daylight::cutAxis(),i+1);
        a.obj(RELIC+i,part,{pressure,drive,holes(r)-Daylight::detonation(),-714},hole,axis,true,0);
        auto &o=a.placements.back().obj;
        o.x.w=SYFON;
        for(int n=0;n<4;n++)o.seams[n]=q(Daylight::bull(n/2,n%2),9.4f);
        if(!i&&drive>.001)for(float k:{-1.f,1.f}){
            a.plume(part,v(-2650,36,204*k),101,460,drive,ARC);
            a.plume(part,v(-2553,18,346*k),46,301,drive,LILAC);
        }
    }
}

