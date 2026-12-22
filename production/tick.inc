    // R'sisho boarding craft. The pressure pod ends at the root of
    // the boarding tube. The two shoulders and the much deeper keel
    // are independently sprung grapples with a clear gap to the tube.
    void tick(){
        using namespace Grapple;
        if(lod==2){
            beam({{-30,0,0,9,12},{-22,0,0,20,21},{-11,0,0,22,22},{1,0,0,15,16},{5,0,0,12,12}},COV);
            for(int j=0;j<3;j++)group({{},rx(clocking(j))},[&]{
                beam({{-26,6,0,4,5},{-19,10,0,11,10},{-9,13,0,8,8},{2,14,0,5,6},{16,reach,0,3,4},{31,reach,0,.63,.79}},SKIN);
                box(v(23,reach+.63,0),{11,.161,.35},LAMP,.72);
            });
            for(float k:{-1.f,1.f})box(v(-30,0,k*5),{1,3.72,4.1},PLASMA);
            rod(X*4,X*26,5.1,COV,12,4.98);
            for(float x:{9.f,15.f,21.f,26.f})rod(X*(x-.67),X*x,5.27,GILL,12,5.26,1,false);
            return;
        }
        Profile hull={{-30.46,0,0,1.43,.87},{-28.98,0,0,7.39,5.74},{-25.2,.24,0,9.87,8.61},
                      {-18,.44,0,10.87,9.42},{-9,.37,0,10.04,9.105},{-1,0,0,8.03,7.58},
                      {3.24,0,0,6.36,6.43},{4.41,0,0,5.84,5.76}};
        loft(hull,GILL,52,.89);
        Profile crown={{-29,2.03,0,2.93,1.33},{-24,5,0,6.15,4.217},{-15,7.14,0,5.6,4.17},
                       {-7,7.79,0,4.51,3.04},{1,7.43,0,3.439,1.79},{5,6.63,0,2.46,1.19},{6.18,6.46,0,.93,.44}};
        Profile lip={{-26,-3,0,3,1.6},{-16,-6.5,0,5.9,3.42},{-6,-7.21,0,5.14,2.49},
                     {1,-6.84,0,3.91,1.78},{5,-6.19,0,2.46,1.08},{6.08,-6,0,.7,.25}};
        loft(crown,COV,42,.81);loft(lip,SKIN,32,.817);
        // Crown splits at the ridge. Raised violet ceramic layers
        // overlap the dark flexible seams of the central body.
        auto reveal=[&](const Profile &prof,float u,float lo,float hi,float arc,float shape,float scale){
            auto join=[&](float width,float dz,float lift,int m,float val){
                grid(lod?8:26,1,m,[&](float t,float q){
                    float a=lo+(hi-lo)*t;
                    float z=u+dz+arc*(1-cosf(t*PI))*.5f+width*(q-.5f);
                    return sample(prof,z,a,lift,shape);
                },val);
            };
            join(.0063*scale,0,.057,GILL,.62);
            if(!lod)join(.0016*scale,.004*scale,.064,VANE,1.02);
        };
        for(float k:{-1.f,1.f}){
            seam(crown,GILL,.124,.93,k*.74,k*.29,.087,.058,.81);
            seam(crown,VANE,.159,.87,k*.808,k*.359,.023,.083,.81);
            seam(crown,PLASMA,.197,.38,k*.684,k*.544,.018,.1,.81,.42);
            seam(crown,GILL,.24,.938,k*1.731,k*1.672,.214,.087,.81);
            seam(crown,LAMP,.586,.892,k*1.747,k*1.695,.067,.105,.81,.72);
            for(float f:{.36f,.49f,.695f,.81f})reveal(crown,f,0,k*1.86,-.047,.81,1);
            for(float f:{.24f,.55f,.69f})reveal(lip,f,k*1.314,k*PI,-.065,.817,1);
            Profile fair={{-24,-1,k*5,1.68,1.91},{-19,0,k*8.13f,3.2,4.81},{-10,0,k*8.43f,3.31,4.746},
                          {-2,0,k*7.43f,2.12,3.003},{3,0,k*6.52f,1.46,1.68},{5.57,0,k*5.83f,.36,.44}};
            loft(fair,COV,36,.81,1.12);
            seam(fair,SKIN,.18,.97,k*1.91,k*1.504,.309,.057,.81);
            seam(fair,VANE,.23,.91,k*1.744,k*1.407,.063,.093,.81);
            for(int i=0;i<3;i++)reveal(fair,.22+i*.121,k*.55,k*2.58,.057,.81,.94);
            for(float side:{-1.f,1.f}){
                float ang=k*(side>0?.771f:2.385f);
                seam(hull,GILL,.285,.965,ang,ang,.388,.158,.89);
                for(int i=0;i<9;i++){
                    float u=.292f+i*.074f;
                    V p=sample(hull,u,ang,.369,.89),q=sample(hull,u+.069,ang,.369,.89);
                    Basis b=face(q-p,rx(ang)*Y);
                    V c=(p+q)/2;
                    group({c,b},[&]{
                        beam({{-.49f*length(q-p),0,0,2.1,2.69,.661},{-.35f*length(q-p),.17,0,2.46,3.21,.681},
                              {.38f*length(q-p),.18,0,2.47,3.22,.69},{.495f*length(q-p),0,0,2.06,2.77,.641}},STEEL,.831);
                        if(!lod){
                            slab({-.16,1.404,0},{.927,.138,1.42},GILL,.37);
                            box({-.16,1.491,0},{.131,.069,1.063},i==1||i==7?BLUE:STEEL,.64);
                        }
                    });
                }
            }
            for(int i=0;i<4;i++){
                V p=v(1.71+i*.742,7.15,k*(3.93-.218*i));
                box(p,{.463,.42,.35},GILL,.77);
                box(p+Z*(k*.161),{.297,.367,.14},LAMP,.57);
            }
            // Twin recessed gravity drive apertures at the plume origins.
            ell(v(-26,0,k*5),{7.49,9.1,9.16},SKIN,30>>lod,.96);
            auto rim=[&](float x1,float x2,float r1,float r2,int m,float val=1,bool caps=false){
                rod(v(x1,0,k*5),v(x2,0,k*5),r1,m,52>>lod,r2,val,caps);
            };
            rim(-27.3,-29.69,4.379,3.82,GILL);
            rim(-29.42,-30.09,3.97,3.44,VANE);
            rim(-30.09,-30.618,3.44,3.104,STEEL);
            rim(-30.618,-30.71,3.104,2.86,SKIN);
            rim(-30.71,-29.96,2.86,2.52,GILL);
            rim(-30.404,-30.483,2.696,2.58,PLASMA,.87);
            rim(-30.213,-30.283,2.47,2.47,PLASMA,.57,true);
            rim(-30.267,-30.339,1.774,1.77,ENGINE,1.32,true);
            if(!lod)for(int i=0;i<30;i++){
                Basis b=rx(tau*i/30);
                box(v(-30.38,0,k*5)+b.y*3.183,{.363,.257,.139},i%5?DARK:VANE,.91,b*rz(PI*.22));
            }
        }
        // Claw shoulders sweep forward, then neck down to a very thin
        // steel-backed lance. Paired strips lie on the inside of the tines.
        for(int j=0;j<3;j++)group({{},rx(clocking(j))},[&]{
            float y=reach;
            Profile arm={{-27.4,4.66,0,1.91,1.47},{-22.3,8.94,0,5.31,5.01},{-16.05,11.62,0,5.24,5.337},
                         {-10.66,13.26,0,4.613,4.01},{-5,14.269,0,4.11,3.03},{1.18,14.69,0,3.54,2.269},
                         {5.38,14.63,0,3.15,1.798},{7.41,14.32,0,2.71,1.236},{7.89,14,0,1.761,.62}};
            loft(arm,COV,40,.767);
            // A recessed channel runs across the crown of each shoulder.
            seam(arm,SKIN,.163,.761,-.034,.015,.158,.076,.767);
            seam(arm,VANE,.168,.747,-.056,-.011,.024,.091,.767);
            if(!lod)for(int i=0;i<6;i++){
                float u=.359f+i*.054f;
                V p=sample(arm,u,-.132f,.066f,.767);
                Basis b=face(sample(arm,u+.019f,-.132,.066,.767)-p,rx(-.132f)*Y);
                slab(p,{1.366,.126,.571},GILL,.361,.731,b);
                for(float l:{-1.f,1.f})box(p+b*v(.023,.071,.095*l),{.897,.038,.041},i==1||i==2?LAMP:VANE,.733,b);
            }
            for(float k:{-1.f,1.f}){
                seam(arm,SKIN,.04,.879,k*1.22,k*.29,.308,.098,.767);
                seam(arm,VANE,.073,.826,k*1.414,k*.468,.053,.129,.767);
                seam(arm,GILL,.126,.867,k*2.062,k*1.881,.221,.143,.767);
                seam(arm,LAMP,.222,.544,k*1.935,k*1.83,.033,.153,.767,.513);
                for(float f:{.266f,.46f,.663f,.801f})reveal(arm,f,0,2.353*k,.051,.767,.74);
            }
            Profile shaft={{-5,13.3,0,3.47,2.1},{2,13.92,0,3.43,2.03},{7.51,14.18,0,2.85,1.81},
                           {15.336,14.087,0,2.419,1.481},{20.08,13.93,0,1.81,1.096},
                           {26.5,y,0,1.216,.926},{30.37,y,0,.89,.714},{31,y,0,.77,.533}};
            loft(shaft,GILL,22,.602);
            seam(shaft,STEEL,.12,.95,-.066,.04,1.933,.081,.602,.87);
            for(float k:{-1.f,1.f}){
                seam(shaft,VANE,.248,.963,k*1.46,k*1.41,.091,.073,.602,.88);
                seam(shaft,SKIN,.387,.992,k*2.11,k*2.05,.417,.085,.602,.91);
                seam(shaft,LAMP,.599,.946,k*2.61,k*2.831,.121,.111,.602,1.247);
                seam(shaft,PORT,.68,.963,k*1.71,k*1.591,.073,.103,.602,.74);
                for(float f:{.287f,.378f,.484f,.591f,.709f,.811f,.91f})reveal(shaft,f,0,k*PI,.033,.602,1.34);
                if(!lod)for(int i=0;i<13;i++){
                    float a=k*(i%4?2.816f:2.76f);
                    V p=sample(shaft,.246f+.022f*i,a,.132,.602);
                    Basis b=rx(a);
                    slab(p,{.761,.154,.784},STEEL,.31,.926,b);
                    box(p+b.y*.094,{.377,.053,.633},i==5||i==11?LAMP:BLUE,.87,b);
                }
                for(int i=0;i<4;i++){
                    auto p=sample(shaft,.45f+.036f*i,k*1.8,.176,.602);
                    Basis b=rx(k*1.8f);
                    box(p,{1.136,.171,.717},SKIN,.929,b);
                    box(p+b.y*.098,{.894,.076,.092},i==2?PLASMA:LAMP,.74,b);
                }
            }
            rod(v(24.41,y,0),v(26.46,y,0),1.022,STEEL,14,.823);
            rod(v(26.46,y,0),v(26.796,y,0),.82,GILL,14,.766);
            rod(v(26.786,y,0),v(26.826,y,0),.711,PLASMA,14,.674,.513);
            rod(v(30.21,y,0),v(30.9,y,0),.786,STEEL,14,.614);
            rod(v(30.896,y,0),v(31.014,y,0),.609,BLACK,14,.597);
            if(lod)return;
            for(int i=0;i<11;i++){
                float u=.264f+.039f*i;
                V p=sample(shaft,u,0,.134,.602);
                Basis b=rz(-.041);
                slab(p,{.81,.193,1.061},SKIN,.32,.86,b);
                box(p+Y*.099,{.62,.064,.131},i%7?STEEL:PLASMA,.532,b);
            }
        });
        for(float k:{-1.f,1.f}){
            V p=bowJet(k),d=norm3(v(1,.08,k*.38));
            rod(p-d*2.23,p,.78,GILL,18,.667);
            rod(p-d*.29,p+d*.077,.728,VANE,18,.676);
            rod(p+d*.077,p+d*.109,.57,SKIN,18);
            rod(p+d*.109,p+d*.112,.477,PLASMA,18,-1,.47);
        }
        // A four-section telescoping tunnel. Its black intake can
        // be seen from ahead between the separated grappling arms.
        int count=lod?28:64;
        auto bore=[&](float x,float y,float r0,float r1,int m,float val=1){
            grid(1,count,m,[&](float u,float v){
                return X*(x+(y-x)*u)+rx(v*tau)*Y*(r0+(r1-r0)*u);
            },val);
        };
        bore(2,4.6,6.52,5.84,GILL);
        bore(4.6,5.86,5.84,5.47,STEEL);
        bore(5.86,6.06,5.47,5.43,SKIN);
        bore(5.86,26.22,4.794,4.671,GILL);
        bore(26.22,26.22,4.671,4.456,STEEL);
        bore(26.22,4.1,4.456,4.33,GILL,.61);
        rod(X*3.76,X*4.13,4.91,BLACK,count);
        for(float k:{-1.f,1.f}){
            V socket=v(6.117,6.269*k,0);
            rod(socket-X*.77,socket,.856,SKIN,16,.726);
            rod(socket,socket+X*.11,.615,VANE,16,.572);
            rod(socket+X*.11,socket+X*.127,.384,BLUE,16,.353,.57);
        }
        for(int j=0;j<4;j++){
            float x=6.14f+5.003f*j;
            float radius=5.29f-.051f*j;
            bore(x-.18,x+.43,radius,radius,GILL);
            bore(x+.43,x+.57,radius,radius-.25,VANE);
            for(int i=0;i<6;i++){
                float a=(i+.5f)*tau/6;
                shell(*this,x+.617,x+4.73,a,.982,4.662,radius-.073,COV,1.16,-.379);
                shell(*this,x+.717,x+4.782,a-.43,.062,radius-.101,radius-.026,VANE,1,-.267);
                if(lod)continue;
                shell(*this,x+.692,x+4.29,a+.139,.26,radius-.078,radius-.021,SKIN,1.04,-.721);
                shell(*this,x+1,x+3.62,a+.17,.084,radius-.05,radius+.023,VANE,.93,-.357);
                for(int k:{-1,0,1}){
                    Basis b=rx(a+k*.092f);
                    slab(b*v(x+.176,radius,0),{.61,.244,.438},STEEL,.21,.918,b);
                    box(b*v(x+.187,radius+.132,0),{.354,.117,.302},k?LAMP:BLUE,.891,b);
                    box(b*v(x+1.137,radius+.036,k*.29),{.499,.093,.166},k?STEEL:LAMP,.684,b);
                }
            }
        }
        bore(25.79,26.14,5.05,5.084,VANE);
        bore(26.14,26.25,5.084,4.878,GILL);
        bore(26.25,26.22,4.878,4.62,STEEL);
        if(!lod)for(int i=0;i<46;i++){
            Basis b=rx(i*tau/46);
            box(b*v(26.23,4.742,0),{.111,.517,.131},i%3?DARK:PORT,.67,b);
            box(b*v(25.17,4.467,0),{1.717,.139,.151},STEEL,.67,b);
        }
    }

