    // The rear lift, service runners and release column all use the
    // launch datum. Looking from outside, the switch is on the left.
    static constexpr float liftX=.791f;
    // Milled returns with clipped corners. The trim, dark joint, exposed
    // bevel and flat face have independent normal fields.
    void inset(V c,V right,V up,V n,float w,float h,float cut,float depth,int m,float value=1.f){
        float u=std::min(std::min(w,h)*.31f,cut);
        auto pt=[&](int i,float trim,float raise){
            float a=w*.5f-trim,b=h*.5f-trim,d=u-.43f*trim;
            switch(i&7){
                case 0:return c-right*(a-d)-up*b+n*raise;
                case 1:return c+right*(a-d)-up*b+n*raise;
                case 2:return c+right*a-up*(b-d)+n*raise;
                case 3:return c+right*a+up*(b-d)+n*raise;
                case 4:return c+right*(a-d)+up*b+n*raise;
                case 5:return c-right*(a-d)+up*b+n*raise;
                case 6:return c-right*a+up*(b-d)+n*raise;
                default:return c-right*a-up*(b-d)+n*raise;
            }
        };
        float b=std::min({.028f,u*.57f,.095f*h,.095f*w});
        for(int j=0;j<8;j++){
            auto rim=[&](float a,float z,float d,float q,int mm,float r=1){
                quad(pt(j,a,z),pt(j+1,a,z),pt(j+1,d,q),pt(j,d,q),mm,r);
            };
            rim(0,0,.28*b,depth*.31f,BLACK,.644);
            rim(.28*b,depth*.31f,b*.631f,depth*.823f,m==BLACK?DARK:STEEL,.837);
            rim(.631*b,depth*.823f,b,depth,m==BLACK?STEEL:BURNISHED,.746);
            tri(c+n*depth,pt(j,b,depth),pt(j+1,b,depth),m,value);
        }
    }
    void lead(float x,float y,float z,float w,float h,float d,int m,float val=1){
        inset(v(x,y,z),X,Y,Z,w,h,.098f*std::min(w,h)+.018f,d,m,val);
    }
    void fastener(V c,V axis,float radius=.019f){
        rod(c,c+axis*.004,radius*1.33,BLACK,10);
        rod(c+axis*.004,c+axis*.009,radius,BURNISHED,8,radius*.884,.671);
        rod(c+axis*.009,c+axis*.0107,radius*.52,BLACK,6);
    }
    void safetyMark(V c,V right,V up,V normal,float w,float h,float pitch,float tilt=1){
        auto p=[&](float x,float y,float z){
            return c+right*(std::clamp(x,0.f,1.f)-.5f)*w+up*(std::clamp(y,0.f,h)-.5f*h)+normal*z;
        };
        quad(p(0,0,0),p(1,0,0),p(1,h,0),p(0,h,0),BLACK,.714);
        for(float y=-w-pitch;y<h+w;y+=pitch){
            float dy=tilt*w*.697f;
            float hi=y+pitch*.466f;
            // Cut off the paint at the edges of the reveal.
            for(int i=0;i<8;i++){
                float u=i/8.f,t=(i+1)/8.f;
                if(std::min(y+dy*u,y+dy*t)>=h||std::max(hi+dy*u,hi+dy*t)<=0)continue;
                quad(p(u,y+dy*u,.0017),p(t,y+dy*t,.0017),p(t,hi+dy*t,.0017),p(u,hi+dy*u,.0017),STRIPE,.693);
            }
        }
    }
    void innerSeal(){
        // Closing reel 1646. Wide horizontal steel recesses, dark dog
        // slots, studded guides and a short track on each side of the lift.
        // The platform is offset from the centreline, under the charge.
        group({X*liftX,ID},[&]{
            box(v(0,3.68,-14.61),{10.33,7.69,1.28},BLACK,.746);
            box(v(0,3.41,-13.76),{6.17,6.56,.418},INSET,.883);
            lead(0,3.458,-13.552,5.89,6.392,.061,INSET,.744);
            for(int j=0;j<7;j++){
                float y=.974+j*.801;
                lead(0,y,-13.495,5.531,.575,.033,BLACK);
                lead(0,y,-13.46,5.472,.518,.032,INSET,1.12f-.061f*j);
                for(float k:{-1.f,1.f}){
                    float x=k*(j%2?1.771f:1.464f);
                    for(float a:{.51f,1.85f}){
                        float w=a>1?.159f:.621f;
                        box(v(a*k,y+.378,-13.477),v(w,.059,.057),BLACK,.71);
                        box(v(a*k,y+.414,-13.458),v(w,.007,.024),BURNISHED);
                    }
                    if(j==0||j==6)for(int i=0;i<3;i++)fastener(v(x+k*.117*i,y,-13.425),Z);
                }
            }
            for(float k:{-1.f,1.f}){
                float x=3.172f*k;
                box(v(x,3.49,-13.619),{.363,7.12,.326},BLACK);
                box(v(x-k*.128,3.54,-13.425),{.052,7.09,.177},BURNISHED,.687);
                box(v(x+k*.117,3.54,-13.393),{.077,7.09,.246},STEEL);
                for(int i=0;i<28;i++){
                    V a=v(x, .17+i*.242,-13.448);
                    rod(a,a+Z*.016,.046,BURNISHED,11,.043,.714);
                    rod(a+Z*.016,a+Z*.02,.03,BLACK,9);
                }
                box(v(3.873*k,3.76,-13.88),{1.06,7.48,.921},DARK);
                lead(3.88*k,3.73,-13.436,.911,7.23,.244,STEEL,.79);
                safetyMark(v(3.67*k,1.318,-13.177),X,Y,Z,.294,2.01,.499,k);
                lead(3.79*k,4.386,-13.18,.529,3.86,.049,INSET,.61);
                for(int i=0;i<4;i++)trench(v(3.79*k,2.934+i*.896,-13.091),7,.375);
                // Shallow tracks set into the deck of the hoist. The low
                // lens sees plates, paired chains of studs and a safety lip.
                float rail=k*2.389f;
                box(v(rail,.003,-10.48),{.57,.027,6.63},BLACK);
                for(int i=0;i<3;i++){
                    float z=-8.238-i*2.178;
                    slab(v(rail,.024,z),{.505,.026,2.152},ANTISLIP,.01,.913);
                    for(float u:{-1.f,1.f}){
                        box(v(rail+u*.264,.016,z),{.019,.015,2.102},BURNISHED);
                        for(int row=0;row<10;row++)
                            fastener(v(rail+u*.187,.037,z-.95+row*.211),Y);
                    }
                    for(int j=0;j<6;j++)
                        box(v(rail,.037,z-.271+.108*j),{.142,.003,.041},BLACK);
                }
                lead(rail,.025,-7.138,.53,.048,.082,BLACK);
                safetyMark(v(rail,.043,-7.37),X,Z,-Y,.431,.319,.118,k);
            }
            box(v(0,6.994,-13.75),{8.81,.726,.618},DARK);
            lead(0,6.918,-13.41,6.71,.412,.041,BLACK);
            for(int j=-2;j<=2;j++){
                float u=j*1.199;
                box(v(u,6.923,-13.367),{1.063,.108,.089},STEEL);
                box(v(u,6.848,-13.34),{1.009,.021,.067},LAMP,.042);
            }
            box(v(0,.192,-13.427),{5.821,.382,.221},DARK);
            lead(0,.199,-13.309,5.64,.231,.034,STEEL);
        });
        // Fixed hydraulic return on the long side of the offset elevator.
        for(int j:{-1,1}){
            float x=j>0?6.037f:-4.969f;
            box(v(x,3.74,-14.297),{j>0?1.73f:3.673f,7.51,1.347},INSET,.624);
            if(j>0)continue;
            group({-X*9.786f,ID},[&]{
            box(v(3.426,3.781,-13.421),{.724,7.44,.56},BLACK);
            for(int i=0;i<4;i++){
                float x=3.191+i*.146;
                rod(v(x,.31,-13.154),v(x,7.091,-13.154),.059,i==0?OXIDE:STEEL,12);
                for(int m=0;m<6;m++)
                    box(v(x,.419+1.18*m,-13.137),{.143,.113,.167},BURNISHED,.68);
            }
            lead(5.171,3.75,-13.628,2.591,6.954,.407,STEEL,.71);
            for(int i=0;i<3;i++){
                float y=1.543f+2.136f*i;
                lead(5.136,y,-13.226,2.381,2.04,.131,BLACK);
                lead(5.136,y,-13.093,2.212,1.926,.063,INSET,.714);
                lead(5.14,y-.279,-13.028,1.75,.863,.044,BLACK);
                trench(v(5.148,y-.277,-12.968),8,1.638);
                box(v(4.929,y+.412,-13.029),{1.316,.136,.024},STEEL);
                box(v(4.912,y+.409,-13.009),{1.206,.056,.036},BLACK);
            }
            });
        }
    }
    void cargoDeck(){
        // All the tread surfaces stay at the original floor datum. The
        // relief of the sockets is shaded in launch coordinates, so it
        // carries from the patterned lift to the brighter blast-door sill.
        box(v(0,-.119,-6.41),{14.08,.182,17.09},BLACK);
        for(int i=-3;i<=3;i++){
            float x=i*2.01f;
            for(int j=0;j<8;j++){
                float z=1.12-2.036*j;
                int mat=(j>=4&&i>=-1&&i<=1)||(j<=2&&i!=-2&&i<2)?DECK_PLATE:ANTISLIP;
                box(v(x,-.04,z),{1.986,.080,2.012},mat,.96-.08*((i+3*j+15)%3));
                // Recess the strip at the post. The sill is flush under
                // both boots, including the toe's last point of support.
                bool tread=(i==-2||i==-1)&&(j==2||j==3);
                for(float k:{-1.f,1.f}){
                    box(v(x+.941*k,tread?-.00494:-.0031,z),{.013,.010,1.958},BURNISHED,.713);
                    box(v(x,tread?-.00194:-.0019,z+.961*k),{1.794,.004,.021},DARK);
                    if(!lod)for(float a:{-1.f,1.f})
                        fastener(v(x+.884*a,tread?-.01066:-.001,z+.894*k),Y,.023);
                }
            }
        }
        for(float k:{-1.f,1.f}){
            for(int j=0;j<6;j++){
                float x=liftX+k*2.246f,z=.884f-j*2.019f;
                // The approach to the switch has flush treads across the
                // port runner. Continue the inlay underneath the boots.
                bool flush=k<0&&(j==1||j==2);
                box(v(x,flush?-.005955:.002,z),{.11,.012,1.96},DARK);
                for(int a:{-1,1})box(v(x+.056*a,flush?-.004881:.005,z),{.013,.01,1.99},BURNISHED);
                box(v(x+.116*k,flush?-.005406:.003,z),{.038,.011,1.871},j==4?STRIPE:STEEL);
                if(j>0&&j<4&&!(k<0&&j==1))for(int a:{-1,1}){
                    V p=v(x+.299*k,.003,z+.714*a);
                    box(p,{.16,.011,.231},BLACK);
                    box(p+Y*.006,{.108,.009,.148},INSET);
                }
            }
        }
        // Load pad on the lift. Its upper face is the resting height of
        // the 24 steel feet before decompression draws the charge out.
        rod(v(liftX,-.028,-10.098),v(liftX,.011,-10.098),.761,DARK,48,.717);
        rod(v(liftX,.009,-10.098),v(liftX,.012,-10.098),.466,STEEL,48,.458);
        // Door rails in a continuous bed, far enough below the two leaves.
        for(float z:{-.347f,.349f}){
            box(v(0,.004,z),{13.949,.011,.096},BLACK);
            box(v(0,.009,z+.034),{13.978,.01,.018},BURNISHED);
        }
        for(int i=-3;i<=3;i++){
            box(v(i*1.988,.006,1.85),{1.959,.017,.129},STEEL);
            box(v(i*1.988,.009,1.856),{1.935,.018,.077},BLACK);
            for(int j=-3;j<=3;j++)box(v(i*1.988+.263*j,.013,1.849),{.181,.019,.024},BURNISHED);
        }
    }
    void corner(float k){
        // Thick angled side castings break the rectangular outline of the
        // lift. The two low service doors are visible just past the sill.
        float x=6.792f*k;
        box(v(6.946*k,3.74,-7.385),{.438,7.49,13.98},BLACK);
        for(int j=0;j<3;j++){
            float z=-3.132f-j*4.177f;
            box(v(x,3.724,z),{.353,7.281,4.163},DARK);
            auto cover=[&](float y,float z0,float h,float w,float shift,int m,float val=1){
                inset(v(k*(6.639-shift),y,z0),Z*k,Y,-X*k,w,h,.127,.077,m,val);
            };
            cover(1.263,z,2.428,4.091,.012,INSET,.891);
            cover(1.207,z,1.828,3.343,.092,BLACK);
            cover(1.214,z-.492,1.601,2.164,.177,ANTISLIP,.861);
            cover(1.226,z+.981,1.61,.708,.177,INSET,.81);
            for(int i=0;i<6;i++)box(v(k*6.366,.735+i*.108,z+.947),{.066,.041,.391},DARK);
            cover(4.262,z,3.13,4.106,.063,INSET,.748);
            cover(4.344,z,2.669,3.715,.143,DARK,.741);
            cover(4.336,z,2.551,3.657,.224,INSET,.681);
            box(v(k*6.33,3.45,z-.563),{.042,.148,1.664},BLACK);
            box(v(k*6.309,3.413,z-.563),{.051,.021,1.573},STEEL);
            box(v(k*6.526,2.587,z),{.318,.182,4.15},BLACK);
            rod(v(k*6.409,2.597,z-2.04),v(k*6.409,2.597,z+2.04),.039,STEEL,12);
            box(v(k*6.437,.221,z),{.39,.436,4.154},STEEL);
            box(v(k*6.175,.095,z),{.321,.183,4.088},ANTISLIP);
            box(v(k*6.435,4.43,z-1.927),{.463,5.348,.243},DARK);
            for(float a:{-1.f,1.f}){
                V low=v(k*6.141,5.09,z+a*1.69),high=v(k*4.281,7.284,z+a*1.69);
                bar(low,high,.398,.468,DARK);
                bar(low-X*k*.151f,high-X*k*.151f,.083,.336,INSET);
            }
            // Narrow cool returns beneath a deep, dark soffit.
            box(v(k*5.78,6.969,z),{1.753,.834,4.148},BLACK);
            box(v(k*4.66,7.131,z),{.751,.568,4.163},INSET,.657);
            box(v(k*4.456,6.836,z),{.143,.077,3.739},BLACK);
            if(j==2)box(v(k*4.492,6.791,z),{.031,.024,2.777},LAMP,.129);
            for(int i=0;i<2;i++){
                rod(v(k*(5.871+i*.23),6.261,z-2.08),v(k*(5.871+i*.23),6.261,z+2.08),.089,i?STEEL:BLACK,12);
            }
        }
        if(k<0)return;
        // The fixed starboard jamb is narrower than the launch pedestal.
        box(v(6.046,3.752,-1.812),{1.347,7.474,1.371},DARK);
        lead(6.018,3.72,-1.145,1.271,7.074,.179,INSET,.881);
        for(int j=0;j<2;j++){
            float y=1.976+j*3.42;
            lead(6.021,y,-.961,1.16,3.289,.051,BLACK);
            lead(6.023,y,-.91,1.04,3.167,.07,STEEL);
            lead(6.024,y-.238,-.839,.829,2.234,.037,INSET,.847);
        }
        bar({5.387,.08,-1.234},{5.387,7.37,-1.234},.119,.129,BURNISHED);
        box({5.388,5.519,-1.144},{.026,2.133,.046},LAMP,.39);
        trench({6.018,.826,-.79},8,.737);
    }
    void releaseStation(){
        // In 03, 2051-2097 and 2578-2604 the release is a dark pedestal
        // wrapped around a tall, narrower upright. The guarded red control
        // faces inboard, beside Chief. No strip of red across the blank back.
        float x=postX,z=postZ;
        box(v(x,3.737,z),{1.207,7.469,1.411},BLACK);
        for(float k:{-1.f,1.f}){
            float xx=x+.651*k;
            box(v(xx,4.534,z),{.223,5.838,1.512},STEEL,.739);
            box(v(xx+.014*k,4.495,z+.729),{.093,5.46,.098},INSET,.746);
            box(v(xx+.041*k,4.723,z+.781),{.029,4.991,.017},BURNISHED,.874);
            if(k>0)box(v(xx+.113,4.28,z+.59),{.023,4.56,.043},BURNISHED);
        }
        lead(x,4.512,z+.707,1.09,5.439,.127,INSET,.702);
        for(int i=0;i<2;i++){
            float y=3.037+i*2.36;
            lead(x,y,z+.838,.943,2.044,.042,BLACK);
            lead(x,y,z+.879,.817,1.938,.041,STEEL,.84);
            lead(x,y,z+.921,.651,1.709,.034,INSET,.814);
            lead(x-.012,y+.492,z+.958,.469,.47,.039,BLACK);
            lead(x-.012,y+.492,z+.996,.371,.393,.022,INSET,.936);
            for(int j:{-1,1})lead(x+j*.179,y-.326,z+.957,.111,.985,.019,DARK);
        }
        slab(v(x,6.826,z),{2.086,1.361,1.598},DARK,.146,.84);
        lead(x,6.957,z+.805,1.656,.82,.055,BLACK);
        trench(v(x,6.986,z+.876),7,1.52);
        for(int i:{-1,1}){
            bar(v(x+i*.724,5.923,z),v(x+i*1.251,7.348,z),.271,.611,STEEL,.746);
        }
        // Reinforced housing. A white return runs down each corner.
        slab(v(x,.983,z),{2.316,1.966,2.138},INSET,.117,.933);
        box(v(x,.053,z),{2.402,.106,2.211},BLACK);
        slab(v(x,1.911,z),{2.364,.127,2.174},STEEL,.029,.834);
        box(v(x,1.007,z),{2.349,.046,2.176},BLACK);
        {float k=1.f;
            V axis=Z*k;
            // The side facing the camera echoes the low twin vents in
            // the reverse angle. The upper panel is a removable cover.
            auto cap=[&](float u,float y,float w,float h,float offset,int m,float d,float val=1){
                inset(v(x+u,y,z+(1.071+offset)*k),X*k,Y,axis,w,h,.069,d,m,val);
            };
            cap(0,1.471,2.247,.779,.0,DARK,.047);
            cap(0,1.454,2.141,.662,.047,INSET,.036,.926);
            cap(.239,1.442,1.403,.429,.085,STEEL,.019,.82);
            cap(.243,1.446,1.281,.326,.104,INSET,.021,.925);
            cap(-.719,1.435,.335,.353,.083,BLACK,.014);
            cap(-.719,1.436,.241,.262,.096,STEEL,.012);
            cap(0,.538,1.307,.83,0,BLACK,.036);
            cap(0,.529,1.196,.716,.035,INSET,.028,.773);
            for(float d:{-1.f,1.f}){
                cap(.875*d,.49,.382,.731,.008,BLACK,.021);
                for(int j=0;j<9;j++)box(v(x+d*.875,.19+j*.071,z+1.12*k),{.321,.029,.049},STEEL,.79,rx(.174*k));
                box(v(x+d*1.107,.618,z+1.062*k),{.055,1.026,.107},BURNISHED,.961);
                for(float y:{1.166f,1.747f,.269f,.79f})fastener(v(x+d*(y<1?.54:1.01),y,z+1.154*k),axis,.013);
            }
        }
        // The inboard release occupies the rear face. Return the low
        // ventilation panels and machinery around the other three sides.
        for(int j:{-1,1}){
            float k=float(j);
            V n=X*k;
            auto cheek=[&](float u,float y,float w,float h,float offset,int m,float d){
                inset(v(x+k*(1.155+offset),y,z+u),-Z*k,Y,n,w,h,.05,d,m,.871f);
            };
            cheek(0,1.475,2.04,.751,0,DARK,.036);
            cheek(0,1.458,1.84,.584,.036,INSET,.039);
            cheek(.286,1.473,.949,.327,.075,STEEL,.016);
            cheek(0,.52,1.137,.774,0,BLACK,.046);
            cheek(0,.52,1.061,.706,.046,INSET,.024);
            for(int m:{-1,1}){
                cheek(.787*m,.502,.332,.757,.003,BLACK,.024);
                for(int i=0;i<9;i++)box(v(x+1.195*k,.233+.068*i,z+.788*m),{.033,.032,.276},STEEL,.72,rz(k*.231));
                for(float y:{.194f,.837f,1.18f,1.732f})fastener(v(x+1.194*k,y,z+.951*m),n,.012f);
            }
        }
        // The red plunger sits between two black/yellow striped guards.
        auto dock=[&](float h,float w,float y,float r,int m,float dep,float d=.038f){
            inset(v(x+r-z,y,z-1.066-dep),-X,Y,-Z,w,h,.039,d,m);
        };
        dock(.811,1.946,1.462,z,DARK,0,.043);
        dock(.694,1.779,1.474,z,INSET,.043,.039);
        dock(.433,.457,1.624,z-.175,BLACK,.079,.035);
        dock(.332,.314,1.624,z-.175,BURNISHED,.117,.016);
        dock(.26,.241,1.624,z-.175,GUARD,.134,.026);
        for(float k:{-1.f,1.f}){
            safetyMark(v(x-.175+.279*k,1.625,z-1.188),-X,Y,-Z,.103,.352,.105);
            dock(.847,.369,.523,z+.792*k,BLACK,.014);
            for(int i=0;i<9;i++)box(v(x+.791*k,.216+.077*i,z-1.14),{.297,.027,.084},STEEL,.87,rx(.26));
        }
        dock(.769,1.108,.522,z,INSET,.008);
        // 03, frames 2137–2166. A pair of cheeks carries the ribbed
        // crossbar above the left shoulder, out from the post. The red
        // switch is down on the panel, on the operator's other side.
        const float arm=.175f;
        V mount=grab+v(0,.178,.778);
        slab(mount,{.553,.436,.24},BLACK,.048,.816);
        slab(mount-Z*.116,{.511,.363,.112},INSET,.026,.846);
        slab(mount-Z*.175,{.424,.254,.057},DARK,.019,.737);
        for(float k:{-1.f,1.f}){
            V c=grab+X*(arm*k);
            V root=c+Y*.174f+Z*.641f;
            V ear=c+Z*.216f;
            slab(root,{.098,.269,.143},STEEL,.022,.782);
            bar(c,ear,.061,.055,STEEL,.82);
            bar(ear,root,.066,.06,BURNISHED,.672);
            bar(ear+Y*.028f,root+Y*.026f,.016,.048,INSET,.68);
            bar(root-Y*.072f,c+Z*.364f,.034,.044,DARK,.71);
            for(V h:{c,ear,root}){
                float d=h.y>grab.y+.11f?.065f:.042f;
                rod(h-X*d,h+X*d,.041,STEEL,24,.041,.84);
                rod(h+X*(d*k),h+X*((d+.009f)*k),.024,OXIDE,16,.021,.78);
                fastener(h+X*((d+.01f)*k),X*k,.013);
            }
            rod(c-k*X*.032,c-k*X*.063,.0285,BURNISHED,24,.0261,.737);
        }
        rod(grab-X*.161f,grab+X*.161f,.0213,OXIDE,32);
        for(int i=-8;i<=8;i++){
            V t=grab+X*(i*.0126f);
            rod(t-X*.0049f,t+X*.0049f,.0218,DARK,24,.0218,.78);
        }
    }
