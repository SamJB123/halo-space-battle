    // The tungsten ends and middle ferrules must stay bright even
    // when the handle is in shadow. The two handholds retain the wrist
    // and finger datums of the boarding rig.
    // Optional observer for the frame-independent mounting inspection.
    std::function<void(Pose,float,float)> onMount;
    void barb(Pose pose,float len,float w,bool handle=false){
        if(onMount)onMount(pose,len,w);
        group(pose,[&]{
            auto turn=[&](float x0,float r0,float x1,float r1,int m,float val=1){
                rod(X*x0,X*x1,r0,m,lod?8:16,r1,val,false);
            };
            turn(-.059,w*1.471,.008,w*1.331,GILL);
            turn(.008,w*1.331,.021,w*1.207,FPANEL);
            turn(.021,w*1.207,.025,w*1.03,QUILL);
            turn(.021,w*1.03,.036,w*.937,GILL);
            rod(X*.024,X*.053,w*1.06,FPANEL,12,w*.989);
            float a=handle?.198f:.487f*len,b=handle?.397f:.619f*len;
            float ra=handle?.0216f:w*.664f,rb=handle?.0207f:w*.53f;
            auto facets=[&](float x,float radius,float y,float end){
                int n=8;
                for(int j=0;j<n;j++){
                    V r0=rx((j+.13)*tau/n)*Y,r1=rx((j+1.13)*tau/n)*Y;
                    V p=X*x+r0*radius,q=X*y+r0*end,s=X*y+r1*end,t=X*x+r1*radius;
                    quad(p,q,s,t,QUILL,j%2?.97:1.117);
                    if(lod||end<.005)continue;
                    V outward=norm3(r0+r1)*.00053f;
                    auto u=[&](float f,float h){return p+(q-p)*f+((t-p)*(1-f)+(s-q)*f)*h+outward;};
                    quad(u(.02,.076),u(.984,.076),u(.984,.219),u(.02,.219),GILL,.811);
                    quad(u(.08,.26),u(.91,.26),u(.91,.301),u(.08,.301),STEEL,.893);
                }
            };
            facets(.038,w,a,ra);
            if(handle)turn(a,ra,b,rb,FPANEL);
            else facets(a,ra,b,rb);
            float r1=rb*1.108;
            turn(b-.006,r1,b+.004,r1,FPANEL);
            turn(b+.004,r1,b+.009,r1*.903,TIP);
            turn(b+.009,r1*.903,b+.016,r1*.94,GILL);
            turn(b+.016,r1*.94,b+.021,rb,TIP,.88);
            float distal=len*.786f;
            if(handle)distal=.469f;
            facets(b+.019f,rb,distal,rb*.734f);
            facets(distal-.001f,rb*.736f,len,.00127f);
            turn(distal-.0045f,rb*.766f,distal+.005f,rb*.734f,TIP);
            turn(len-(len-distal)*.62,rb*.476,len,.00134,TIP,1.037);
            if(!lod)for(int j=0;j<4;j++){
                Basis b0=rx((j+.313)*PI*.5);
                V p=b0*v(b+.011,r1*.919,0);
                box(p,{.007,.004,.007},LAMP,.39,b0);
            }
        });
    }
    void gripSpine(int i){barb(sideSpine(i),.638f,.061f,true);}
    void caplet(V origin,V axis,float radius){
        if(onMount)onMount({origin,face(axis)},0,radius);
        group({origin,face(axis)},[&]{
            float w=radius;
            beam({{-.044,0,0,w*2.56f,w*2.63f,.63},{.009,0,0,w*2.43f,w*2.551f,.68},
                  {.018,0,0,w*2.21f,w*2.27f,.651}},GILL);
            beam({{.008,0,0,w*1.97f,w*2.27f,.619},{.078,0,0,w*1.621f,w*1.74f,.61},
                  {.095,0,0,w*1.23f,w*1.421f,.61}},QUILL);
            for(float k:{-1.f,1.f}){
                beam({{.079,0,k*w*.381f,w*1.491f,w*.766f,.35},{.094,0,k*w*.334f,w*1.343f,w*.647f,.43},
                      {.099,0,k*w*.282f,w*.75f,w*.46f,.41}},FPANEL,1.134);
                box(v(.095,.004,k*w*.329),v(.004,w*.21,w*.29),TIP,.86);
            }
        });
    }
    void spineArray(const Profile& shell){
        for(float k:{-1.f,1.f}){
            // Unfolding fan at either end. The lower rank lies up
            // along the curve of the casting with the deck underneath.
            for(float u:{.171f,.269f,.394f,.537f,.708f,.831f}){
                V p=sample(shell,u,k*1.49f,-.019,.931);
                V dir=norm3(p*v(.468,0,.893)-Y*.012);
                barb({p,face(dir)},.679f+.064f*cosf(u*4*PI),.0545f);
            }
            for(float u:{.106f,.217f,.348f,.477f,.647f,.783f,.894f}){
                V p=sample(shell,u,k*2.186f,-.027,.931);
                V dir=norm3(v(p.x*.411f,-.46f,p.z));
                float h=(p.y+.655f)/(-dir.y);
                barb({p,face(dir)},std::min(h,.687f-.033f*sinf(PI*u)),.053f);
            }
            for(float u:{.123f,.23f,.339f,.476f,.693f,.792f,.877f}){
                if(launchCasting&&u==.23f){
                    barb(tailSpine(k>0),.534f,.061f,true);
                    continue;
                }
                if(launchCasting&&u==.476f){
                    barb(rearSpine(k>0),.638f,.061f,true);
                    continue;
                }
                if(launchCasting&&u==.339f){
                    V p=sample(shell,u,k*.955f,-.006,.931);
                    barb({p,face(norm3(v(-.208f,.301f,k*.965f)))},.613f,.057f);
                    continue;
                }
                float angle=(u==.123f||u==.877f)?.961f:(u<.244f||u>.702f)?.86f:.723f;
                V p=sample(shell,u,k*angle,-.006,.931);
                V dir=norm3(p*v(.325,1.417,1.264));
                barb({p,face(dir)},.671f,.057f);
            }
            // Stowed teeth have twin metallic shoulders beside each
            // active lance. Their sockets follow the broad flat face.
            for(float end:{-1.f,1.f}){
                for(int j=0;j<4;j++){
                    float t=j/3.f,u=.5f+end*(.396f-.046f*t*t);
                    float a=1.622+1.281*t;
                    V p=sample(shell,u,k*a,-.003,.931);
                    V dir=norm3(v(end*.743f,p.y*1.071,p.z*.663));
                    caplet(p,dir,.048f-.006f*t);
                }
                for(float a:{.22f,1.251f,2.196f}){
                    V p=sample(shell,.5f+end*.423f,k*a,.002,.931);
                    caplet(p,norm3(v(end,p.y,p.z*.837)),.033);
                }
            }
        }
        for(float k:{-1.f,1.f}){
            V p=sample(shell,.5f+.394f*k,k*.147f,-.002,.931);
            // The dorsal tip at the stern is stowed between its collar
            // and the cap during the launch. It must clear the diver.
            if(launchCasting&&k<0)barb({p,face(norm3(v(-.95,.318,-.081)))},.138,.052f);
            else barb({p,face(norm3(v(k*.753,.72,k*.107)))},.661,.056f);
            V q=sample(shell,.5f+.379f*k,PI-k*.453f,-.006,.931);
            barb({q,face(norm3(v(k*.954,-.347,k*.337)))},.62,.058f);
        }
        for(int id=0;id<2;id++)gripSpine(id);
    }
    // Curved service rings embedded in the violet end caps. These
    // slits go down through the rim into individual charcoal wells.
    void shroud(int sign){
        auto p=[&](float a,float r,float height){
            V v=ry(a)*X*r;
            float f=s(r,.514,.869f);
            float y=.653f-.194f*f+.056f*sinf(a)*sinf(a)*f+.016f*sinf(a)*sinf(a);
            return ::v(sign*(dialX+v.x),y+height,v.z);
        };
        auto strip=[&](float lo,float hi,float r0,float h0,float r1,float h1,int m,float val=1){
            int n=std::max(2,int((hi-lo)*(lod?13:41)));
            grid(n,lod?2:6,m,[&](float t,float u){
                return p(lo+(hi-lo)*t,r0+(r1-r0)*u,h0+(h1-h0)*u);
            },val);
        };
        float l=PI*.5f;
        strip(-l,l,.469,.053,.49,.063,FPANEL);
        strip(-l,l,.49,.063,.501,.053,TIP,.57);
        strip(-l,l,.501,.053,.522,.034,FPANEL);
        strip(-l,l,.522,.034,.548,-.074,GILL);
        strip(-l,l,.548,-.074,.592,-.081,GILL,.49);
        strip(-l,l,.552,-.068,.558,-.068,TIP,.63);
        strip(-l,l,.592,-.081,.601,-.021,FPANEL);
        strip(-l,l,.601,-.021,.612,.018,FPANEL);
        strip(-l,l,.612,.018,.645,.014,FPANEL);
        strip(-l,l,.639,.015,.649,.012,TIP,.613);
        strip(-l,l,.808,.018,.819,.016,FPANEL);
        strip(-l,l,.819,.016,.831,.018,TIP,.713);
        strip(-l,l,.831,.018,.841,-.012,FPANEL);
        strip(-l,l,.841,-.012,.849,-.106,GILL);
        constexpr int slots=13;
        for(int j=0;j<slots;j++){
            float a=-l+(j+.5f)*PI/slots;
            float left=a-.5f*PI/slots,right=a+.5f*PI/slots,w=(j%2?.036f:.03f);
            strip(left,a-w,.644,.012,.814,.018,FPANEL);
            strip(a+w,right,.644,.012,.814,.018,FPANEL);
            strip(a-w,a+w,.644,.012,.662,.013,FPANEL);
            strip(a-w,a+w,.658,.014,.662,.013,TIP,.91);
            strip(a-w,a+w,.796,.018,.814,.018,FPANEL);
            strip(a-w,a+w,.796,.018,.801,.019,TIP,.771);
            strip(a-w,a+w,.662,.013,.668,-.018,STEEL,.67);
            strip(a-w,a+w,.792,-.031,.796,.018,STEEL,.71);
            strip(a-w,a+w,.666,-.027,.795,-.032,GILL,.28);
            for(float k:{-1.f,1.f}){
                float front=a+w*k,back=front-k*.011;
                // Specular rollover where the bit left the casting.
                strip(std::min(front,front+k*.006f),std::max(front,front+k*.006f),.659,.0139,.801,.0193,TIP,.797);
                quad(p(front,.661,.013),p(front,.796,.018),p(back,.792,-.029),p(back,.664,-.026),k>0?TIP:STEEL,.607);
            }
            if(j%3==0)strip(a-w*.5,a+w*.5,.721,-.027,.787,-.028,CHARGE_FIBRE,.169);
            if(j>0&&j<12){
                strip(a-.054,a+.054,.546,-.056,.561,-.057,HAZARD,.512);
                strip(a-.012,a+.012,.517,.037,.537,-.048,GILL);
            }
        }
    }
    void grilles(float sign){
        // A pair of angled heat exchangers under the harness. Three
        // irregular rows of pin emitters are recessed between their fins.
        auto pos=[&](float x,float t,float lift){
            float u=s(t,0,1),crown=1-.56f*x*x;
            return v(x,.561f-.34f*t+.022f*crown+.038f*sinf(PI*t)+.71f*lift,
                     sign*(.657f+.456f*t-.054f*u+.045f*crown+.013f*sinf(PI*t)+.771f*lift));
        };
        auto plate=[&](float x1,float x2,float a,float b,float level,int m,float val=1){
            int n=std::max(1,int((x2-x1)*15));
            grid(n,std::max(1,int((b-a)*17)),m,[&](float u,float q){
                return pos(x1+(x2-x1)*u,a+q*(b-a),level);
            },val);
        };
        plate(-.923,.923,.01,.991,.002,GILL,.371);
        for(float side:{-1.f,1.f}){
            float x=.917f*side;
            grid(16,1,FPANEL,[&](float t,float h){return pos(x,t,-.118f+h*.17f);},.88);
            plate(x-.028,x+.028,.0,.99,.044,FPANEL);
            plate(x-.012,x+.012,.096,.817,.048,STEEL);
        }
        for(float t:{.003f,.296f,.576f,.855f}){
            plate(-.926,.926,t,t+.128,.039,FPANEL,1.726);
            plate(-.926,.926,t+.111,t+.129,.041,TIP,1.053);
            grid(27,1,STEEL,[&](float u,float v){return pos((u-.5f)*1.85,t+.128f,v*.041f);},.72);
            grid(27,1,GILL,[&](float u,float v){return pos((u-.5f)*1.85,t,v*.041f);});
            for(int j=0;j<7;j++){
                float x=(j-3)*.281f;
                plate(x-.016,x+.016,t,t+.128,.042,GILL);
            }
        }
        for(int j=0;j<3;j++){
            float t=.211f+j*.278f;
            for(int k=0;k<59;k++){
                float x=-.88f+.0301f*k;
                float pitch=k%7==4?.024f:.011f;
                float row=t+.024f*sinf(4.f*sin(x*16)+j);
                plate(x-.013,x+.013,t-.073,t+.074,.012,BLACK,.79);
                if(r.i(5)!=0)plate(x-pitch*.5,x+pitch*.5,row-.032,row+.026,.024,CHARGE_FIBRE,r.f(.31,1.84));
                if(!lod&&k%5<3)plate(x-.004,x+.008,t+.041,t+.055,.027,CHARGE_FIBRE,.92);
            }
        }
        for(int j=0;j<55;j++){
            float x=-.874f+j*.0321f;
            V p=pos(x,.977,.059),q=pos(x,1.03,-.028);
            rod(p,q,.012,FPANEL,8);
        }
    }
    // End caps, keel, pressure skin and sockets. Bow and stern curve
    // under the firing plate, leaving a real recess for the vent slots.
    void core(bool populated=true){
        Profile shell={{-2.11,0,0,.0008,.0008},{-2.062,0,0,.382,.222},{-1.867,0,0,.722,.441},
            {-1.569,0,0,.983,.6},{-1.247,0,0,1.101,.659},{-.936,0,0,1.136,.669},
            {-.33,0,0,1.113,.671},{.33,0,0,1.113,.671},{.936,0,0,1.136,.669},
            {1.247,0,0,1.101,.659},{1.569,0,0,.983,.6},{1.867,0,0,.722,.441},
            {2.062,0,0,.382,.222},{2.11,0,0,.0008,.0008}};
        auto contour=[&](float u,float a,float lift=0){
            V p=sample(shell,u,a,lift,.931);
            float h=length(v(std::max(0.f,fabsf(p.x)-dialX),0,p.z));
            p.y+=s(p.y,.241,.411)*(.047f*s(h,.759,.875)*s(h,1.167,.882));
            p.y+=(std::min(p.y,.334f)-p.y)*s(h,.852,.832);
            p.y=std::max(p.y,-.657f);
            return p;
        };
        grid(lod?87:175,lod?64:140,CHERSHI,[&](float u,float a){return contour(u,a*tau);});
        for(float sign:{-1.f,1.f}){
            rod(v(sign*2.057,0,0),v(sign*2.111,0,0),.086,CHERSHI,20,.077);
            caplet(v(sign*2.103,.035,0),norm3(v(sign,.131,0)),.061);
            // Narrow lip at the joint between the upper and lower castings.
            auto seamline=[&](float y,float w,float d,int m,float val){
                grid(163,2,m,[&](float u,float v){
                    float bend=.13f*s(fabsf(u-.5f),.283f,.417f)-.099f*s(fabsf(u-.5f),.407,.462);
                    return contour(u,(1.531f+bend+y+(v-.5f)*w)*sign,d);
                },val);
            };
            seamline(.0,.039,.004,GILL,.726);
            seamline(-.027,.012,.005,QUILL,1.101);
            seamline(.031,.009,.006,FPANEL,.931);
            for(float u:{.131f,.248f,.411f,.589f,.752f,.869f}){
                float k=u>.5f?1:-1;
                auto seam=[&](float d,float width,float lift,int mat){
                    grid(76,1,mat,[&](float t,float z){
                        float a=(.121f+t*(PI-.121f))*sign;
                        float f=u+k*(.021*s(t,.011,.16)-.024*s(t,.17,.33)+.007*s(t,.48,.51)+.024*s(t,.68,.74));
                        return contour(f+d+width*(z-.5f),a,lift);
                    },.914);
                };
                seam(0,.0021,.0041,GILL);
                if(!lod)seam(.00167,.00062,.0057,QUILL);
            }
            grilles(sign);
            shroud(sign);
        }
        if(populated)spineArray(shell);
        // The glass follows a continuous capsule with two round ends.
        // The bezel spans between the curved vent castings.
        auto bridge=[&](float y0,float z0,float y1,float z1,int mat,float value=1){
            for(float k:{-1.f,1.f}){
                V p=v(0,y0,k*z0),q=v(0,y1,k*z1);
                quad(p-X*dialX,q-X*dialX,q+X*dialX,p+X*dialX,mat,value);
            }
        };
        bridge(.391,.686,.512,.661,GILL);
        bridge(.512,.661,.586,.631,FPANEL);
        bridge(.586,.631,.652,.541,FPANEL);
        bridge(.652,.541,.703,.512,FPANEL);
        bridge(.703,.512,.712,.491,TIP,.58);
        bridge(.712,.491,.701,.464,FPANEL);
        for(float k:{-1.f,1.f}){
            V center=X*(dialX*k);
            // Undercut backdrop. Circumferential seams in the raised saddle.
            rod(center+Y*.341,center+Y*.616,.558,GILL,64,.521);
            rod(center+Y*.388,center+Y*.443,.825,FPANEL,64,.785);
            for(int j=-8;j<=8;j++){
                float x=j*.109;
                box(v(x,.697,k*.509),{.043,.011,.017},BLACK,.61);
                box(v(x,.697,k*.511),{.009,.019,.018},TIP,.616);
            }
        }
        // Convex smoked crystal and the two machined ends.
        box(v(0,.499,0),v(1.936,.334,1.106),GILL);
        grid(lod?54:113,38,CIRCUIT,[&](float u,float v0){
            float x=(u-.5f)*2*(dialX+.4741f);
            float dx=std::max(0.f,fabsf(x)-dialX);
            float z=(2*v0-1)*sqrtf(std::max(.000001f,.4743f*.4743f-dx*dx));
            return v(x,.7043f-.009f*(z*z+dx*dx),z);
        });
        // A split three-lobed backplate, flush with the cold end.
        V cap=v(-dialX,.705,0);
        rod(cap-Y*.014,cap+Y*.039,.274,GILL,64,.264);
        for(int i=0;i<3;i++)group({cap,ry(tau*i/3+.173)},[&]{
            auto at=[&](float u,float w,float dy){
                float a=(w-.5f)*(2.072f-.35f*(1.f-u))+.157f*sin(PI*u);
                float r=.061f+.193f*u-.029f*s(w,.352,.442)*s(w,.648,.561);
                return ry(a)*X*r+Y*(.047f+.031f*(1-u*u)+dy);
            };
            grid(12,34,FPANEL,[&](float u,float w){return at(u,w,0);});
            grid(2,34,STEEL,[&](float t,float w){return at(1,w,-t*.018f);});
            for(float k:{0.f,1.f})grid(12,2,BLACK,[&](float u,float t){return at(u,k,-t*.044);});
            grid(13,2,GILL,[&](float u,float t){return at(u,.32f+.027f*t,.0014);});
        });
        rod(cap+Y*.029,cap+Y*.071,.064,FPANEL,36,.057);
        // The underside stays inside the bearing plane of the deck.
        rod(-Y*.643,-Y*.668,.329,GILL,48,.276);
        rod(-Y*.665,-Y*.671,.272,FPANEL,48,.248);
        ring(-Y*.67,ID,.209,.043,.005,24,STEEL,.093,.677);
    }
    // Smooth, dark lobes nest into one another over the red activator.
    // Retain the exact contact height of the thumb in the hover sequence.
    void spindle(){
        auto ringProfile=[&](float r,float y,float s,float h,int m,float val=1){
            grid(2,lod?44:116,m,[&](float t,float a){
                return ry(tau*a)*X*(r+(s-r)*t)+Y*(y+(h-y)*t);
            },val);
        };
        ringProfile(.247,-.032,.256,-.002,FPANEL);
        ringProfile(.256,-.002,.231,.016,BLACK);
        ringProfile(.231,.016,.157,.123,GILL);
        ringProfile(.157,.123,.142,.134,FPANEL);
        ringProfile(.142,.134,.131,.136,TIP,.81);
        ringProfile(.131,.136,.125,.129,GILL);
        ringProfile(.125,.129,.124,.117,LATCH,.59);
        ringProfile(.124,.117,.116,.117,BLACK);
        ringProfile(.115,.117,.111,.137,FPANEL);
        ringProfile(.111,.137,.106,.141,STEEL);
        ringProfile(.106,.141,.104,.141,LATCH,.71);
        ringProfile(.104,.141,0,.151,COUNTER);
        for(int j=0;j<3;j++)group({{},ry(j*tau/3)},[&]{
            // Broad polished faces and trapezoidal openings in the base.
            auto shape=[&](float t,float u,float dr=0){
                float a=u*(1.022f-.121f*(1-t));
                float x=.253f-.0987f*t+.009f*sinf(PI*t);
                float y=.002f+.1311f*t;
                float bevel=s(fabsf(u),.939,1)*.0041f;
                return ry(a)*X*(x+dr-bevel)+Y*y;
            };
            grid(26,54,FPANEL,[&](float u,float t){return shape(u,t*2-1);},1.141);
            for(float k:{-1.f,1.f}){
                grid(12,3,STEEL,[&](float u,float t){return shape(u,k,-.021f*t);},.619);
                grid(2,28,FPANEL,[&](float u,float t){return shape(1.f,t*k,-.0131f*u);});
                grid(24,1,GILL,[&](float u,float v){
                    float off=.38f+.24f*s(u,.162,.31)-.11f*s(u,.68,.837);
                    return shape(u,.012f*v+off*k,.00071);
                });
                grid(17,1,LATCH,[&](float u,float t){
                    float x=u*.881f,y=.736f-.17f*s(u,.21,.311)+.138f*s(u,.581,.713);
                    return shape(x,(y+.014f*t)*k,.00127);
                },.684);
            }
            auto lobe=[&](float offset,int m,float width,float dur,float rise,float val){
                grid(7,12,m,[&](float u,float t){
                    float y=(t*2-1)*width;
                    float x=u*(dur-.042f*s(fabsf(y)/width,.57,.87));
                    return shape(x,offset+y*(1-.37f*x),rise);
                },val);
            };
            lobe(-.15,GILL,.243,.397,.00186,.661);
            lobe(-.15,HAZARD,.217,.367,.00207,.873);
            lobe(-.15,LATCH,.094,.116,.0024,.941);
            for(int k=0;k<4;k++)lobe(-.32+k*.102,BLACK,.005,.348,.0027,.514);
            V a=v(.084,.144,.074),b=v(.064,.147,.047),c=v(.067,.148,.024);
            bar(a,b,.003,.003,FPANEL);bar(b,c,.003,.003,FPANEL);
            bar(v(.017,.152,-.043),v(.042,.149,-.074),.0023,.0018,LATCH);
        });
        // The shallow lens carries the same physical surface as the
        // contact solve. The illumination is generated inside the glass.
        ell(.151*Y,{.113,.027,.113},COUNTER,48);
    }
