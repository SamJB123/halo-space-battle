// Keying in charge space ends with a heel roll. From then on the
// Spartan has a trajectory of his own in the gallery's inertial frame.
constexpr float sole=.8392f;
constexpr float contactSpan=.06f, freeAt=push+contactSpan*.5f;
constexpr float impulse=13.943f;
inline float impulseIntegral(float age,float duration){
    float k=sat(age/duration);
    return duration*k*k*k*(1-.5f*k)+std::max(0.f,age-duration);
}
inline State gather(float b){
    if(b<9.04)return arm(b);
    auto z=arm(b);
    float come=s(b,9.53,11.487),loose=s(b,9.04,9.76f);
    float load=s(b,11.411,push-.061);
    float brace=s(b,11.63,12.49);
    V base=arm(9.041).pelvis.p;
    V moving=mix(z.pelvis.p,base,loose);
    // Rock up, fold both knees and plant the trailing foot first. Only
    // the arms and head continue to look forward as the hips rock back.
    V crouch=v(-.639-.287*load,1.448-.173*load,-.048+.047*load);
    V pos=mix(moving,crouch,come);
    pos.y+=.078*sinf(come*PI);
    float k0=impulseIntegral(b-push+contactSpan*.5f,contactSpan);
    pos+=v(-impulse,1.11f,0)*k0;
    // Carry the separation of chest and pelvis through the hand-off.
    // Only centre the chest once the palms have left their holds.
    V sternum=z.chest.p-z.pelvis.p;
    z.pelvis.p=pos;
    z.chest.p=pos+sternum*(1.f-come);
    z.pelvis.b=MarkVI::interpolate(z.pelvis.b,rz(-.38f+.21f*load)*ry(.068f),come);
    z.chest.b=MarkVI::interpolate(z.chest.b,rz(-.742f+.277f*load)*ry(.081f-.232f*load)*rx(-.116f+.178*load),come);
    z.look=MarkVI::interpolate(z.look,rz(-.817f+.726f*load)*ry(-.04f+.282*load),s(b,9.44,11.19));
    for(int i=0;i<2;i++){
        float k=2*i-1;
        // Draw the elbows wide of the spines. The right palm lingers
        // after the relay closes, then opens on the near hold.
        float release=s(b,9.515+.123*i,10.931+.143*i);
        auto at=arm(b);
        State fly=z;
        fly.spread[i]=.406;
        z.spread[i]+=(fly.spread[i]-z.spread[i])*release;
        fly.wrist[i]={fly.shoulder(i)+v(.313f+.209f*brace,-.462f+.308f*brace,k*(.168+.024*load)),rz(.45f+.71f*brace)*ry(.1f*k)};
        fly.elbow[i]=v(-.72f,.068f,.643f*k);
        Ventral::swingArm(z,i,at,fly,release,.147f);
        float peel=s(b,9.355+.126*i,9.882+.113*i)*s(b,10.751+.153*i,10.036+.096*i);
        z.wrist[i].p+=(at.shoulder(i)-z.shoulder(i))*(1.f-s(peel,0,.684f))*(1.f-s(release,.133f,.36f));
        z.wrist[i].p+=v(-.177f,.072f,.245*k)*peel;
        V fore=z.wrist[i].p-z.shoulder(i);
        if(length(fore)>.734f)z.wrist[i].p=z.shoulder(i)+norm3(fore)*.734f;
        z.open[i]=std::max(z.open[i],s(b,9.299+i*.12,9.571+i*.12)*s(b,12.48,11.02));
        Ventral::settleHand(z,i,.607f);
        // Inverse kinematics about the hip. Interpolate the swing in
        // polar coordinates so the shin cannot telescope through the thigh.
        float tuck=s(b,9.51+.246*i,11.376+.253*i);
        const float bend=s(b,push-.17,push+.035);
        Pose peg={v(-.439f-.046f*i,sole,.359*k),ry(-.093*k)};
        V heel=v(-.1246,-.1349,0);
        V support=peg*heel;
        peg.b=peg.b*rz((.793f-.05f*i)*bend);
        peg.p=support-peg.b*heel;
        State start=arm(b);
        V low=start.ankle[i].p-start.hip(i);
        V hi=peg.p-z.hip(i);
        float rise=sin(PI*tuck);
        float a0=atan2f(low.y,low.x);
        if(a0>0)a0-=tau;
        float a1=atan2f(hi.y,hi.x);
        float theta=a0+(a1-a0)*tuck;
        float span=length(low)+(length(hi)-length(low))*tuck-.241f*rise*s(tuck,.081,.366);
        float out=low.z+(hi.z-low.z)*tuck+k*.191f*rise;
        V u=v(cosf(theta),sinf(theta),0);
        V offset=u*sqrtf(std::max(.001f,span*span-out*out))+Z*out;
        z.ankle[i].p=z.hip(i)+offset;
        z.ankle[i].p.y+=rise*(.13f+.209f*s(tuck,.28,.51));
        z.ankle[i].b=MarkVI::interpolate(start.ankle[i].b,peg.b,tuck);
        z.knee[i]=norm3(mix(start.knee[i],v(-u.y,u.x,k*(.371f+1.92f*rise)),s(tuck,0,.211)));
    }
    return z;
}
inline V hipLaunch(){
    static const V h=anchor(freeAt)*gather(freeAt).pelvis.p;
    return h;
}
inline V outbound(float b){
    static const Pose at=anchor(freeAt);
    float t=b-freeAt;
    V velocity=X*7.516f+at.b*v(-impulse,1.11,0);
    // The shock front reaches him in the throat of the bore.
    float wave=impulseIntegral(b-burst-.137f,.663f);
    return hipLaunch()+velocity*t-X*(wave*119.f);
}
inline State tumble(float b){
    static const State from=gather(freeAt);
    auto z=from;
    float dt=std::max(0.f,b-freeAt);
    Pose place=anchor(freeAt);
    float arch=s(dt,0,.461f),fold=s(dt,.54f,2.43f);
    float turn=dt*2.36f-1.443f*impulseIntegral(dt-.18,1.05);
    Basis rot=rz(turn)*rx(.45f*dt)*ry(-.191f*dt);
    z.chest.b=MarkVI::interpolate(from.chest.b,rz(-.02f-.353f*fold)*ry(.087*fold),arch);
    z.pelvis.b=MarkVI::interpolate(from.pelvis.b,rz(-.061f-.229*fold),arch);
    z.look=MarkVI::interpolate(from.look,rz(-.037f-.477f*fold)*ry(.043f*fold),arch);
    for(int i=0;i<2;i++){
        float k=2*i-1;
        State sail=z;
        float sweep=s(dt,.003f,.425f+.171f*i);
        float curl=s(dt,1.03f+.14f*i,2.54f+.56f*i);
        sail.wrist[i]={sail.shoulder(i)+v(.411+.061*curl,.118-.419*curl,k*(.504-.216*curl)),rz(1.14-.4*curl)*rx(-.846*k)};
        sail.elbow[i]=v(-.643f,-.34f,k*.88f);
        Ventral::swingArm(z,i,from,sail,sweep,.025f);
        Ventral::settleHand(z,i,.563);
        z.open[i]=s(dt,.167,.814+.16*i)*(.92-.716*curl);
        V dir=v(.137f+.386f*curl-.132f*i,-.916f+.231*curl,k*.224f);
        float f=s(dt,.006f,.411f+.319f*i);
        V d=from.ankle[i].p-from.hip(i);
        V off=Ventral::swingBetween(d,norm3(dir)*(.959f-.174f*curl),f);
        float ext=s(dt,.002f,.121f)*s(dt,.771f+.161f*i,.328f);
        z.ankle[i].p=z.hip(i)+mix(off,norm3(off)*(.996f-.04f*i),ext);
        z.ankle[i].b=MarkVI::interpolate(from.ankle[i].b,rz(-.187-.723*i+.269*curl)*ry(-.157*k),f);
        z.knee[i]=norm3(mix(from.knee[i],v(1,.159,k*.417),f));
    }
    auto orient=place.b*rot;
    transform(z,{outbound(b)-orient*from.pelvis.p,orient});
    return z;
}
inline State voyager(float b){
    if(b>freeAt)return tumble(b);
    State z=gather(b);
    transform(z,anchor(b));
    return z;
}

