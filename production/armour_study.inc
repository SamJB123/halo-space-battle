    if(test==180){
        // A continuous inspection in each of three poses. No retiming of
        // the limbs for the camera, with the dial seen from the charge.
        Battle a(t);
        a.weave=0;a.bloom=1.06;a.exposure=1.177;a.stars=.716;
        a.sun=norm3(v(.586,.829,-.728));a.power=1.419;
        a.earth=norm3(v(-.171,-.775,.112));a.radius=.63;
        if(t<7.007f){
            float k=t/7.007f;
            float u=.61f*k+.39f*s(k,0,1);
            MarkVI::State suit;
            float breath=sinf(1.296*t-.63);
            suit.chest.b=ry(.045f+.019f*s(k,.1,.84))*rz(-.037f+.0091f*breath);
            suit.chest.p+=Y*.0036f*breath;
            suit.look=suit.chest.b*ry(.12f-.148f*s(k,.192,.51)+.09*s(k,.81,1.13))
                     *rz(-.128f+.166f*s(k,.18,.61)-.013f*breath)*rx(.021f+.032*s(k,.51,.89));
            for(int j:{0,1}){
                float s=2*j-1;
                suit.wrist[j].p=suit.shoulder(j)+suit.chest.b*v(.087f-.0091*breath,-.701f,.116f*s);
                suit.wrist[j].b=suit.chest.b*rz(.311)*ry(s*.27);
                suit.elbow[j]=suit.chest.b*v(-.94,-.28,.19*s);
                suit.open[j]=.578;
            }
            auto h=suit.helmet();
            V center=v(.067f,1.903f+.086f*s(k,0,.71),0);
            float theta=-1.11f+u*1.672f;
            float dist=2.35f-.69f*u+.116*s(k,.76,1.19);
            V eye=center+norm3(v(cosf(theta),-.191+.262*u,sinf(theta)))*dist;
            a.frame(eye,center,37.96f-6.16f*s(k,.17,.81),.012f-.034f*u);
            a.focus=length(eye-h*v(.179,.027,.031));
            a.iris=.0082;a.span=1.59;a.sc=h.p-Y*.22;
            a.obj(AIRLOCK,{v(3.74,-.422,0),ry(PI*.5f+.134f)},{.23,0,0,142});
            a.sun=norm3(v(-.241,.725,.605));a.power=1.41;
            a.light(v(.857,2.166,1.293),v(.844,.95,1.23),1.94);
            a.light(v(.57,1.783,-1.426),v(1.09,.797,.523),1.32);
            a.light(v(1.94,2.773,.736),v(1.053,.911,.821),1.889);
            a.light(v(.184,2.81,-.771),ICE,1.561);
            a.light(v(-.652,2.03,1.699),ICE*1.71,2.776);
            a.light(v(-.816,2.35,-1.521),ICE*1.31,1.79);
            a.light(v(-.442,1.14,.78),v(2.01,.257,.069),1.31);
            a.light(v(-2.14,3.49,1.13),ICE*1.41,5.38);
            a.light(v(-3.41,1.46,-1.69),ICE*1.79,7.07);
            MarkVI::draw(a,{},suit);
        }else if(t<14.014f){
            float k=(t-7.007f)/7.007f;
            float u=.49*k+.51*s(k,0,1);
            auto suit=Ventral::ride(Ventral::meet+1.21f+k*7.007f);
            float theta=.513f+1.09f*u;
            V center=v(.428-.711f*s(k,.045,.92),1.344-.322f*u,0);
            V eye=center+v(cosf(theta),.142+.193*sin(PI*k-.11),sinf(theta))*(1.556+2.093f*u);
            a.frame(eye,center,49.31+3.13*u,.034-.081*u);
            a.sc=center;a.span=3.21;a.iris=.008;
            a.focus=length(eye-suit.helmet()*v(.139,.027,.076));
            a.sun=norm3(v(.12,.687,-.897));a.power=2.22;
            a.earth=norm3(v(-.463,-1.19,-.941));a.radius=.791;
            a.light(v(1.84,2.234,1.972),v(.764,.881,1.032),4.31);
            a.light(v(.61,2.21,2.761),v(.524,.757,1.081),3.482);
            a.light(v(1.24,1.63,-1.07),v(1.097,.873,.677),2.657);
            a.light(v(-2.197,1.75,-.71),ICE*1.784,4.863);
            warhead(a,{},0,.004,0);
            MarkVI::draw(a,{},suit);
        }else{
            float b=3.021f+t-14.014f;
            float k=(b-3.021f)/6.507f;
            float u=.42*k+.58*s(k,0,1);
            auto suit=Crucible::arm(b);
            float th=1.079f-.831f*u;
            V center=v(.331f+.305f*s(k,.051,.594),1.095f+.053*u,.222f-.12f*s(k,.06,.63));
            V eye=center+v(cosf(th),.516f-.204f*u,sinf(th))*(1.955f-.173*u);
            a.frame(eye,center,63.41-1.84*u,-.119+.058*u);
            a.sc=center;a.span=2.46;a.iris=.006;
            float shift=s(b,4.63,6.18)*s(b,8.93,7.8);
            a.focus=length(eye-MarkVI::mix(suit.helmet()*v(.149,.037,.078),v(.929,.92,.124),shift));
            a.sun=norm3(v(-.39,.587,-.53));a.power=1.619;
            a.exposure=.992;a.earth=-Y;a.stars=.083;a.radius=.21;
            a.light(v(1.91,2.74,1.16),v(.606,.774,1.151),3.34);
            a.light(v(-1.291,1.84,1.942),v(.496,.773,1.28),3.793);
            a.light(v(1.76,1.512,-1.261),v(.841,.924,1.38),3.38);
            a.light(v(.241,1.601,-3.61),v(.438,.626,1.391),5.1);
            float ignition=s(b,6.428f,6.523f);
            float wind=ignition*(b-6.41)*.491;
            float energy=.003+ignition*(.83+.13*cosf(wind*18.71)+pulse(b,6.548,.063,.193)*.413);
            warhead(a,{},wind,energy,1);
            MarkVI::draw(a,{},suit);
        }
        return a;
    }

