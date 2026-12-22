    // The oblique sill and its two laminate panes share the same outline on
    // both sides of the door. Offsets here are measured from the dog-leg.
    static constexpr float sillY=1.08f,lintelY=5.97f,bendY=2.344f;
    static V slide(float k,float x,float y,float z){
        return v(joint(y)+x*k,y,z);
    }
    static float aperture(float k,float y,bool out){
        float f=std::clamp((y-sillY)/(lintelY-sillY),0.f,1.f);
        float trim=std::max({0.f,sillY+.178f-y,y-lintelY+.239f});
        // Keep a wide web at the lower end of the centre seal. Outer
        // stanchions incline in the same direction as the sloping lock.
        return out?6.417f-.33f*joint(y)*k-trim:2.012f+.08f*(1-f)+trim;
    }
    static constexpr float seams[]={sillY,sillY+.178f,bendY,lintelY-.239f,lintelY};
    void glazing(float k){
        for(int j=0;j<4;j++){
            float lo=seams[j],hi=seams[j+1];
            auto p=[&](float y,bool outer){return slide(k,aperture(k,y,outer),y,.037);};
            quad(p(lo,false),p(lo,true),p(hi,true),p(hi,false),GLASS);
        }
    }
    void leaf(float k){
        auto p=[&](float x,float y,float z){return slide(k,x,y,z);};
        auto span=[&](float x0,float x1,float x2,float x3,float a,float b,float z,int m,float val=1){
            quad(p(x0,a,z),p(x1,a,z),p(x2,b,z),p(x3,b,z),m,val);
        };
        auto facePlate=[&](float l,float r,float a,float b,float z,int mat,float val=1){
            span(l,r,r,l,a,b,z,mat,val);
        };
        // Finish the tunnel through the two leaves. Depth is visible from
        // the oblique shoulder at the start of the tracking shot.
        for(float side:{-1.f,1.f}){
            float z=side*.268f;
            facePlate(0,10.41,.021,sillY,z,STEEL,.84);
            facePlate(0,10.41,lintelY,7.459,z,STEEL,.84);
            for(int j=0;j<4;j++){
                float a=seams[j],b=seams[j+1];
                float u=aperture(k,a,0),v=aperture(k,b,0),w=aperture(k,a,1),x=aperture(k,b,1);
                span(0,u,v,0,a,b,z,STEEL,.84);
                span(w,10.41,10.41,x,a,b,z,STEEL,.84);
                span(1.31,u-.177,v-.177,1.31,a,b,.282*side,DARK,.71);
                span(w+.22,9.4,9.4,x+.22,a,b,.282*side,DARK,.71);
                for(bool outer:{false,true}){
                    float e=outer?1:-1,aa=outer?w:u,bb=outer?x:v;
                    auto rim=[&](float d,float h,float l,float t,int m,float val=1){
                        quad(p(aa+e*d,a,h*side),p(bb+e*d,b,h*side),
                             p(bb+e*l,b,t*side),p(aa+e*l,a,t*side),m,val);
                    };
                    rim(.22,.269,.198,.299,DARK);
                    rim(.198,.299,.139,.302,BLACK,.83);
                    rim(.139,.302,.074,.309,STEEL);
                    rim(.074,.309,.045,.298,LIGHT,.859);
                    rim(.045,.298,.0,.258,BURNISHED);
                    rim(.0,.258,.0,.133,DARK,.682);
                    rim(.0,.133,-.014,.094,STEEL);
                    rim(-.014,.094,-.014,.065,BLACK,.66);
                    rim(-.014,.065,-.009,.001,BURNISHED,.59);
                }
            }
            for(int top=0;top<2;top++){
                float y=top?lintelY:sillY,d=top?1:-1;
                float l=aperture(k,y,0),r=aperture(k,y,1);
                auto jamb=[&](float a,float b,float u,float w,int m,float val=1){
                    quad(p(l-a,y+a*d,b*side),p(r+a,y+a*d,b*side),
                         p(r+u,y+u*d,w*side),p(l-u,y+u*d,w*side),m,val);
                };
                jamb(.189,.272,.156,.302,BLACK);
                jamb(.156,.302,.052,.317,STEEL);
                jamb(.052,.317,.017,.301,BURNISHED);
                jamb(.017,.301,0,.259,DARK);
                jamb(0,.259,0,.139,BLACK);
                jamb(0,.139,-.009,.098,STEEL);
                jamb(-.009,.098,-.009,.042,BLACK);
                jamb(-.009,.042,-.007,.0,BURNISHED,.671);
                float y0=top?6.2f:.047f,y1=top?7.43f:.862f;
                facePlate(1.36,9.86,y0,y1,.281*side,BLACK);
                facePlate(1.398,9.82,y0+.038,y1-.038,.29*side,DARK);
                facePlate(1.472,9.66,y0+.078,y1-.079,.3*side,INSET,.881);
                for(int i=0;i<12;i++){
                    float x=1.61+.505*i;
                    facePlate(x,x+.128,y1-.216,y1-.168,.304*side,BLACK);
                    facePlate(x,x+.128,y1-.176,y1-.162,.305*side,BURNISHED,.887);
                    if(!top)span(x,x+.233,x+.139,x-.094,.124,.328,.304*side,i%4==3?BLACK:STRIPE,.623);
                }
                for(int i=0;i<7;i++){
                    float x=l+.128+i*(r-l-.256)/6;
                    V a=p(x,y+.109*d,.305*side);
                    rod(a,a+Z*(side*.026),.027,BLACK,9,.024);
                }
            }
            for(int j=0;j<2;j++){
                float lo=j==0?.021f:bendY,hi=j==0?bendY:7.46f;
                facePlate(.128,1.283,lo,hi,.277*side,DARK);
                facePlate(.172,1.146,lo,hi,.287*side,BLACK,.632);
                for(int i=0;i<22;i++){
                    float y=.578*i-1.217;
                    if(y+.93<lo||y-.42>hi)continue;
                    auto cut=[&](float x,float v){return p(x,std::clamp(v,lo,hi),.292*side);};
                    quad(cut(.193,y),cut(1.117,y+.416*k),cut(1.117,y+.284+.416*k),cut(.193,y+.284),STRIPE,.817);
                }
                facePlate(.014,.064,lo,hi,.313*side,BURNISHED);
                facePlate(.087,.12,lo,hi,.317*side,STEEL);
                facePlate(1.197,1.219,lo,hi,.298*side,STEEL);
                facePlate(1.22,1.286,lo,hi,.298*side,INSET);
                if(side>0)quad(p(0,lo,-.279),p(0,lo,.279),p(0,hi,.279),p(0,hi,-.279),BLACK);
            }
        }
        for(int i=0;i<26;i++){
            float y=.21+.281*i;
            Basis r=rz(y>bendY?.419:0);
            V a=p(.122,y,0);
            box(a,{.127,.23,.618},STEEL,.84,r);
            box(a+Z*.311,{.061,.169,.027},BLACK,.81,r);
            if(i%3==0)box(a+Z*.328,{.029,.109,.014},LAMP,.546,r);
        }
    }
