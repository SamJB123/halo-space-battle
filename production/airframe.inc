// Support distances use the rendered vertices. The separation uses a
// hinge fixed on the outgoing part, so its first pose matches the attached
// part at every point, including the exhaust.
struct Bearing{
    vector<V> pts;
    void sample(const Mesh& m){
        for(auto& a:m.verts)pts.push_back(a.p);
        std::sort(pts.begin(),pts.end(),[](V a,V b){
            return a.x!=b.x?a.x<b.x:a.y!=b.y?a.y<b.y:a.z<b.z;});
        auto end=std::unique(pts.begin(),pts.end(),[](V a,V b){return length_squared(a-b)<1.e-9;});
        pts.erase(end,pts.end());
    }
    float minimum(Pose h,V n=Y,V *near=nullptr)const{
        V d=h.b.inv(n);
        float best=1.e6;
        V where=O;
        for(V p:pts){float z=dot(p,d); if(z<best){best=z;where=p;}}
        if(near)*near=h*where;
        return best+dot(h.p,n);
    }
};
struct Parts{
    Bearing pod[4],hull[3],main;
    Parts(){
        for(int i=0;i<4;i++){
            D77::Dropship m("Nozzle");m.pod(i);
            pod[i].sample(m);
        }
        for(int i=0;i<3;i++)hull[i].sample(divide(i,0));
        D77::Dropship m("Body");m.build();main.sample(m);
    }
};
inline const Parts& bearings(){static const Parts p;return p;}
inline Pose carried(float t,int i){
    Pose h=wing(t,i);
    if((i==1&&t>26.11f)||(i==2&&t>24.49f)){
        auto& p=bearings();
        float level=p.main.minimum(h);
        for(int j=0;j<4;j++){
            if(t>separation(i,j))continue;
            level=std::min(level,p.pod[j].minimum(h*D77::pan(j,rotor(t,i,j))));
        }
        if(level<.007f)h.p+=Y*(.007f-level);
        if(i==1&&t>block){
            float bounce=pulse(t,block+.081f,.081f,.069f);
            h.p+=Y*(.246f*bounce);
        }
    }
    return h;
}
inline Pose castOff(Pose at,V pivot,V speed,V axis0,float inertia,
                    float time,float coast,const Bearing& edge){
    V origin=at*pivot;
    float swing=brakeRun(time,coast*1.163f);
    float travel=brakeRun(time,coast);
    float drop=std::min(4.f,time);
    V c=origin+speed*travel;
    c.y=origin.y+speed.y*drop-4.903f*drop*drop;
    Basis b=axis(axis0,swing*inertia)*at.b;
    Pose out={c-b*pivot,b};
    if(c.y<17.f){
        float dy=edge.minimum(out);
        if(dy<.008f)out.p.y+=.008f-dy;
    }
    return out;
}
inline Pose section(float t,int j){
    float when=focus+(j==0?.132f:j==1?.104f:.061f);
    if(t<=when)return wing(t,0);
    Pose at=wing(when,0);
    V pivot[]={v(-11.63,1.81,0),v(.836,-.16,0),v(12.406,-.717,0)};
    V kick[]={v(14.32,8.86,-6.774),v(26.83,-4.139,2.518),v(31.36,-11.76,6.563)};
    V spin[]={v(1,.477,-.28),v(-.586,.141,1),v(.161,-.521,1)};
    float rev[]={1.829f,-1.677f,2.371f};
    return castOff(at,pivot[j],kick[j],spin[j],rev[j],t-when,2.976f,bearings().hull[j]);
}
inline Pose nozzlePose(float t,int i,int j){
    float start=separation(i,j);
    float k=std::min(t,start);
    Pose p=carried(k,i)*D77::pan(j,rotor(k,i,j));
    if(t<=start)return p;
    float side=j%2?1.f:-1.f;
    V prop[]={v(28,3.31,-17.4),v(33.7,4.397,18.07),v(18.64,-6.6,-10.72),v(18.72,6.72,11.26)};
    V speed=i==0?prop[j]:i==1?v(23.137,-16.71,1.406):v(19.94,-5.386,14.53);
    if(i==1)speed.z=9.361;
    auto& edge=bearings().pod[j];
    V c=D77::shaft(j);
    c.z+=.736f*side;
    return castOff(p,c,speed,v(.81f,side*.47f,.742f),side*(i==1?3.817f:2.621f+.67f*j),
                   t-start,i==1?1.384f:3.24f,edge);
}
inline float vaneFlow(int i,int j,float t){
    float out=separation(i,j);
    float drive=s(t,out+.21,out+.041f);
    if(i==1){
        if(j==1||j==3){
            float a=t-port-.116f*(j==3);
            drive*=s(a,.428,0)*(.573+.427*cosf(119.f*std::max(0.f,a)));
        }
        drive*=s(t,asphalt+.21,asphalt-.07);
    }
    if(i==2)drive*=s(t,starboard+.89,starboard+.056);
    return drive;
}

