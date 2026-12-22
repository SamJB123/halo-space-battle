    template<class F> void puncture(F front){
        // Origin lies on the hatch skin. Positive X points into space.
        // A torn insulation layer and the pressure casing sit behind the hole.
        Rng random(340735);
        rod(-16.1*X,-15.97*X,5.83,BLACK,43,-1,.18);
        grid(1,138,STEEL,[&](float t,float u){
            V p=rx(tau*u)*Y*(5.424f-.176f*t);
            return p+X*((front(p)-.093f)*t-16.f*(1.f-t));
        },.21);
        for(int i=0;i<6;i++){
            V c=X*(-2.1-2.18*i);
            ring(c,rz(PI*.5),4.84,.73,.53,26,i%2?BLACK:DARK,.047,.57);
            if(i%2)ring(c-X*.41,rz(PI*.5),4.741,.73,.138,32,i==3?RED:STEEL,.221,.55);
        }
        for(int i=0;i<12;i++){
            V c=rx(i*tau/12)*Y;
            box(-X*8+c*4.735,v(13,.71,.72),DARK,.64,rx(i*tau/12));
        }
        for(int i=0;i<4;i++){
            V c=X*(-6.44-i*1.64);
            Basis b=rx(-.17+.137*i);
            bar(c-b.z*4.91+b.y*(1+i*.71),c+b.z*4.91+b.y*(1+i*.71),.33,.42,STEEL);
        }
        for(int i=0;i<109;i++){
            Basis b=rx(i*tau/109);
            float width=random.f(.23,.68);
            V p=b.y*random.f(4.88,5.27);
            p+=X*(front(p)+random.f(-.089,.093));
            V out=b.y*random.f(-1.163,.209)+b.z*random.sym(.77)+X*random.f(-1.63,.79);
            bar(p+b.y*.81,p+out,width*.61,width,i%7==0?STEEL:BLACK,random.f(.18,.63),X);
            if(random.i(4)==0)rod(p+out*.45,p+out,width*.072,random.i(3)?HOT:RED,5,.021,random.f(.31,.59));
            if(random.i(9)==0)bar(p+out,p+out*2.2+X*random.sym(.73),.11,.14,BLACK,.26,X);
        }
    }

