// Interception by a ship crossing a missile's path. Work in the
// moving frame of each deflector, tracing chords of the real guided
// trajectory. The first contact is used by the burst, shield and trail.
// The firing solution remains unchanged up to that instant.
namespace Ballistics {
struct Stop {int id;float age;V local;};
inline Veil::Class field(int id){
    return id==Cast::Penance||id==Cast::Day?Veil::Syfon:Veil::Ket;
}
template<class Flight,class Route>
Stop sweep(float start,int mark,float life,V contact,const Flight& missile,const Route& ship){
    Stop result{mark,life,contact};
    for(int id=Cast::Day;id<Cast::Amber;id++){
        float end=std::min(result.age,Cast::lost(id)-start);
        if(end<=0)continue;
        auto& veil=Veil::field(field(id));
        auto local=[&](float t){
            Pose h=ship(id,start+t);
            return h.b.inv(missile(t)-h.p);
        };
        auto test=[&](V p,V q){
            V d=q-p;
            float n=length(d);
            return n>1.e-5f&&veil.contact(p,d/n,n)>=0;
        };
        int N=std::max(1,(int)ceilf(end*26));
        V a=local(0);
        for(int k=0;k<N;k++){
            float lo=k*(end/N),hi=(k+1)*(end/N);
            V b=local(hi);
            if(test(a,b)){
                for(int l=0;l<12;l++){
                    float mid=.5f*(lo+hi);
                    V m=local(mid);
                    if(test(a,m)){b=m;hi=mid;}
                    else{a=m;lo=mid;}
                }
                if(std::abs(veil.sample(b))<.9f){
                    result={id,hi,veil.nearest(b)};
                    break;
                }
            }
            a=b;
        }
    }
    return result;
}
inline Stop opening(int id,int n,int mark,float start,const Deck::Flight& round,V goal){
    static thread_local Stop memo[Cast::Fifth][32]={};
    auto& q=memo[id][n];
    if(!q.age)q=sweep(start,mark,round.life,goal,
        [&](float t){return round.at(t);},
        [](int id,float t){return Theatre::intoGun(Theatre::shipAt(id,t));});
    return q;
}
}

