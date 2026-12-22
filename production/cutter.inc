    // The rotating end of the R'sisho proboscis.  X=0 is the
    // physical lip of the three arc cups. The centre is a real bore.
    void cutter(){
        using namespace Grapple;
        int n=lod?24:60;
        auto skin=[&](float l,float a,float h,float b,int m,float val=1){
            grid(1,n,m,[&](float t,float q){
                return X*(l+(h-l)*t)+rx(tau*q)*Y*(a+(b-a)*t);
            },val);
        };
        skin(-10.11,3.56,-.82,3.56,GILL,.62);
        skin(-10.11,4.02,-2.73,4.05,STEEL,.84);
        skin(-2.73,4.05,-1.55,4.76,SKIN);
        skin(-1.55,4.76,-.64,4.91,GILL);
        skin(-.64,4.91,-.46,4.74,VANE);
        skin(-.46,4.74,-.46,3.97,SKIN);
        skin(-.46,3.97,-.82,3.56,STEEL);
        // Rolled lip around the fluted skirt. A slotted socket holds
        // the compressed folds behind the tips of the electrodes.
        skin(-1.99,4.54,-1.19,5.849,GILL);
        skin(-1.19,5.849,-.66,5.86,STEEL);
        skin(-.66,5.86,-.32,5.94,SKIN);
        skin(-.32,5.94,-.16,5.84,VANE);
        skin(-.16,5.84,-.043,5.609,GILL);
        skin(-.043,5.609,-.187,4.66,GILL);
        ring(-X*.731,rz(.5f*PI),5.87,.153,.397,lod?21:45,SKIN,.081,.93);
        for(int j=0;j<18;j++){
            float a=(j+.5f)*tau/18;
            Basis b=rx(a);
            box(b*v(-.665,5.971,0),{.268,.128,.46},VANE,.861,b);
            box(b*v(-.633,6.039,0),{.107,.042,.33},j%3?STEEL:PORT,.76,b);
        }
        for(int i=0;i<3;i++){
            float a=i*tau/3;
            shell(*this,-8.9,-2.65,a,1.869,3.98,4.277,COV,.87,-.51);
            shell(*this,-2.3,-.86,a+.17,1.62,4.19,4.89,COV,.93,.28);
            group({{},rx(a)},[&]{
                float h=throat;
                beam({{-3.36,4.01,0,.56,1.18},{-1.77,4.86,0,1.27,1.81,.41},
                      {-.74,5,0,1.27,1.57,.47},{-.327,5.12,0,.976,1.29,.51}},GILL);
                rod(v(-.86,h,0),v(-.08,h,0),.57,VANE,n/2,.486,1,false);
                rod(v(-.082,h,0),v(-.009,h,0),.491,STEEL,n/2,.443,.9,false);
                rod(v(-.26,h,0),v(-.008,h,0),.343,GILL,n/2,.366);
                rod(v(-.023,h,0),v(0,h,0),.234,BLUE,n/2,.212,.711);
                for(float side:{-1.f,1.f}){
                    V socket=v(-1.83,5.369,side*.251);
                    bar(socket,socket+v(.96,.214,0),.084,.087,PORT,.67);
                    bar(v(-3.13,4.17,.469*side),v(-1.68,5.09,.925*side),.173,.217,VANE);
                }
            });
        }
        for(int i=0;i<4;i++){
            float x=-8.62+1.507*i;
            ring(X*x,rz(PI*.5),4.26,.226,.261,n,GILL,.017,.71);
            if(!lod)ring(X*(x+.147),rz(PI*.5),4.277,.089,.083,n,STEEL,.028);
        }
        if(!lod)for(int i=0;i<48;i++){
            Basis b=rx(i*tau/48);
            box(b*v(-.63,4.263,0),{.46,.651,.114},i%4?VANE:LAMP,.59,b);
            box(b*v(-1.881,3.586,0),{2.33,.23,.221},i%6?STEEL:BLUE,.47,b);
            if(i%2==0)box(b*v(-.71,4.91,0),{.282,.104,.214},i%6?STEEL:PORT,.643,b);
        }
    }

    // A sliding lancet inside each of the three fixed vanes. Its root
    // never clears the guide, even across the deeper edge of a hatch.
    void sting(){
        beam({{-16.72,0,0,.77,1.02,.61},{-9,0,0,.794,1.048,.61},{-3.24,0,0,.69,.849,.62},
              {-.79,0,0,.51,.632,.73},{-.043,0,0,.36,.433,.74},{0,0,0,.21,.27,.77}},GILL);
        beam({{-12.5,.362,0,.174,.783},{-4.6,.336,0,.171,.693},{-1.57,.271,0,.129,.41},{-.28,.201,0,.061,.111}},STEEL,.78);
        for(float k:{-1.f,1.f}){
            bar(v(-11.1,.007,.535*k),v(-3.29,.007,.424*k),.08,.043,VANE,.91);
            bar(v(-3.31,.009,.43*k),v(-.628,.009,.29*k),.078,.047,LAMP,.89);
            bar(v(-11.8,-.351,.172*k),v(-1.28,-.302,.158*k),.068,.063,PORT,.683);
        }
        for(int i=0;i<4;i++){
            float x=-.19-.169*i;
            rod(v(x-.166,0,0),v(x,0,0),.367f+.025*i,STEEL,10,.28f+.028*i);
        }
        if(lod)return;
        for(int i=0;i<8;i++){
            float x=-2.18-1.147*i;
            float h=.344+.046*s(-x,2.3,6);
            slab(v(x,h,0),{.21,.21,.664},i%4?SKIN:VANE,.38);
            box(v(x+.024,h+.111,0),{.06,.037,.49},i%4?DARK:BLUE,.61);
        }
    }
    // The concertina expands only once the three cutters extinguish.
    // Its inboard edge follows the recess in the casting all the way round.
    void bellows(int berth){
        using namespace Grapple;
        int n=lod?64:240;
        auto R=[](float t){return 5.018f+.633f*s(t,0.f,.246f)+.059f*s(t,.89f,.95f);};
        auto pt=[&](float t,float a,float rad){
            V rim=rx(a*tau)*Y*rad;
            float extent=depth(berth,rim)-head+.113f;
            return rim+X*(extent*t);
        };
        grid(lod?10:54,n,GILL,[&](float t,float v){
            return pt(t,v,R(t)+.089f*cosf(t*tau*8.f));
        },.91);
        for(int i=0;i<8;i++){
            float f=(i+1)*.12f;
            grid(2,n,i==7?VANE:STEEL,[&](float u,float a){
                float t=f-.04f+.045f*u;
                return pt(t,a,R(t)+.098f+.049f*sinf(PI*u));
            },.67);
        }
        grid(2,n,SKIN,[&](float u,float a){return pt(.949f+.051f*u,a,5.97f);});
        grid(1,n,BLACK,[&](float u,float a){return pt(.957f,a,5.669f+.316f*u);});
        if(!lod)for(int i=0;i<15;i++){
            float c=(i+.5f)/15;
            for(float k:{-.001f,.001f})grid(17,1,i%5==1?VANE:GILL,[&](float t,float v){
                float u=t*.794f+.157f;
                return pt(u,c+k+(v-.5f)*.0023f,R(u)+.136f);
            },.74);
        }
    }

