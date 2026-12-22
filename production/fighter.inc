    // C709. Metres, with a common origin for the sight, weapon rails and effects.
    void sword(){
        beam({{-29,.7,0,2.65,6.2,.52},{-24,.6,0,4.4,9,.54},{-9,.76,0,6.48,10.9,.54},
            {8,.67,0,6.17,9.41,.54},{18,.26,0,5.57,7.56,.41},{25,.17,0,3.36,5.13,.38},
            {30.55,.09,0,1.62,2.85,.5},{32.05,.11,0,1.1,1.48,.47}},DARK,1.34);
        beam({{-31.8,2,0,2.62,1.04,.51},{-21.9,2.85,0,2.49,3.67,.47},
            {-2,3.41,0,2.41,4.42,.63},{8.51,3.6,0,1.52,5.4,.35},{10.3,3.25,0,.5,4.1}},PLATE,.52);
        // Glasshouse. Curved armour shoulders carry the canopy frames into the chines.
        beam({{5.2,2.83,0,1.87,5.93,.38},{10.9,3.38,0,2.92,6.42,.33},
            {14.8,3.41,0,2.93,6.82,.45},{19.52,2.73,0,2.27,5.89,.38},{24.82,1.57,0,1.35,4.32,.32}},GLASS);
        beam({{4.8,3.66,0,1.31,4.26},{10.82,4.51,0,1.21,5.87,.43},{13.39,4.82,0,.46,5.41,.48},
            {15.5,4.79,0,.28,4.83}},DARK,1.46);
        beam({{17.9,2.09,0,1.08,5.59},{23.5,1.38,0,1.11,5.8},{28.03,1.09,0,.49,4.32},{31.8,.56,0,.28,1.76}},STEEL,.86);
        bar({15.1,4.91,0},{19.41,3.96,0},.16,.24,DARK);
        bar({19.41,3.96,0},{24.83,2.29,0},.16,.22,DARK);
        // Boom and its swept fork. The aft member extends well past both elevons.
        beam({{-32.05,5.9,0,1.05,.65},{-28.8,5.01,0,3.71,1.45},{-17,3.49,0,2.78,2.81},{-6,3.89,0,1.46,2.71}},DARK);
        slab({-21,4.98,0},{14,.23,1.31},STEEL,.31,.91,rz(-.104));
        for(float k:{-1.f,1.f}){
            // Broken delta wing. Its sections have a sharp bevel on the leading
            // edge, a load-bearing upper ridge and a thinner trailing edge.
            struct Station{float z,lead,rear,y,h;};
            Station profile[]={{2.3,27.8,-26.1,.31,2.74},{5,24.1,-25.48,.19,2.02},
                {11.83,16.64,-23.11,.08,1.49},{16.5,10.9,-22.2,.109,1.09},
                {31.3,-8.52,-20.51,.07,.57},{36.77,-15.94,-19.61,.21,.31},{37.5,-17,-18.94,.26,.22}};
            auto panel=[&](Station c,float f,int side=1,float lift=0.f){
                float h=std::min(1.f,std::min(.13f+2.19f*(1-f),f*3.1f+.09f));
                return v(c.rear+f*(c.lead-c.rear),c.y+side*(h*c.h+lift),k*c.z);
            };
            auto part=[&](float z){
                int j=1;
                while(j<6&&profile[j].z<z)j++;
                auto c=profile[j-1],d=profile[j];float f=lin(z,c.z,d.z);
                return Station{z,c.lead+(d.lead-c.lead)*f,c.rear+(d.rear-c.rear)*f,c.y+(d.y-c.y)*f,c.h+(d.h-c.h)*f};
            };
            for(int top:{1,-1}){
                float seams[]={0,.044,.164,.25,.303,.51,.603,.829,.964,1};
                for(int j=0;j<6;j++){
                    auto a=profile[j],b=profile[j+1];
                    for(int h=0;h<9;h++){
                        int mat=h==0||h==8?STEEL:h==1||h==7?DARK:PLATE;
                        float paint=mat==PLATE?(j>2?.61:.49):mat==DARK?1.07:.94;
                        quad(panel(a,seams[h],top),panel(b,seams[h],top),
                             panel(b,seams[h+1],top),panel(a,seams[h+1],top),mat,paint+(j+h*3)%4*.035f);
                    }
                    if(top==1)for(int f:{0,1})quad(panel(a,f),panel(b,f),panel(b,f,-1),panel(a,f,-1),BLACK);
                }
                if(!lod){
                    // Inspection covers, access panels, latches and airbrakes.
                    int j=0;
                    for(float z:{12.2f,14.2f,17.f,21.73f,23.86f,27.12f,30.86f,32.22f,34.7f,35.2f}){
                        auto a=part(z);
                        for(float f:{.163f,.306f,.604f,.833f}){
                            float left=f<=.164f?.032f:f<=.307f?.165f:f<=.605f?.306f:.604f;
                            bar(panel(a,left,top,.04),panel(a,f,top,.04),.069,.067,BLACK,.7);
                        }
                        if(z<31){
                            auto p=panel(a,.073,top,.07);
                            slab(p,v(1.1,.24,.37),DARK,.37,.69,rz(.101*top));
                        }
                        if(++j%3==0){
                            auto b=part(z+.37f);
                            quad(panel(a,.298,top,.067),panel(b,.298,top,.067),panel(b,.577,top,.067),panel(a,.577,top,.067),STEEL,.53);
                        }
                    }
                    for(int i=0;i<22;i++){
                        auto a=part(11.9+i*1.02);
                        for(float f:{.314f,.599f})box(panel(a,f,top,.048),{.26,.058,.094},i%4?BLACK:LIGHT,.59);
                    }
                }
            }
            for(float f:{.164f,.601f,.829f})for(int i=1;i<6;i++)
                bar(panel(profile[i],f,1,.015),panel(profile[i+1],f,1,.015),.12,.17,BLACK);
            for(int i=3;i<6;i++){
                auto a=profile[i],b=profile[i+1];
                bar(panel(a,.978,1,.02),panel(b,.978,1,.02),.18,.37,STEEL);
            }
            V fin=panel(profile[6],.5);
            slab(fin,{1.96,.585,.16},DARK);
            box(fin+Z*k*.087,{.58,.327,.133},k>0?RED:JADE);
            if(!lod){
                auto a=part(21.11),b=part(26.71);
                V mid=panel(a,.45,1,.074);
                V mid2=panel(b,.45,1,.074);
                label((mid+mid2)*.5,(mid2-mid)*k,-X*1.68,0,STENCIL,.59);
                for(float z:{14.29f,14.68f}){
                    auto a=part(z),b=part(z+.27);
                    quad(panel(a,.352,1,.05),panel(b,.352,1,.05),panel(b,.59,1,.05),panel(a,.59,1,.05),OXIDE,.82);
                }
            }
            // Engine beneath each wing. Diamond intake with a recessed baffle.
            beam({{-28,-.42,k*8.06f,3.17,5.8,.44},{-23,-.22,k*8.06f,5.66,7.3,.56},
                  {-9,-.58,k*8.03f,6.98,8.02,.8},{3.51,-.79,k*7.45f,6.41,7.03,.66},
                  {11.7,-1.28,k*6.87f,5.12,6.47,.93},{14.6,-1.31,k*6.54f,4.69,6.21,.98}},DARK,1.16);
            beam({{-25.2,1.67,7.4f*k,1.68,5.64,.41},{-17,2,7.4f*k,2.97,6.3,.4},
                {-1,1.79,6.8f*k,2.83,6.6,.6},{11,1.17,6.21f*k,1.14,4.3,.44},
                {15.2,.81,6.1f*k,.42,3.77}},PLATE,.61);
            bar(v(-24,2.06,5.15*k),v(-31.64,6.03,.43*k),.92,.86,STEEL);
            bar(v(-22,2.78,5.17*k),v(-1,3.07,4.37*k),.36,.63,BLACK);
            V intake=v(14.63,-1.31,k*6.54);
            V corners[]={Y*2.31,Z*3.06,-Y*2.31,-Z*3.06};
            for(int j=0;j<4;j++){
                V p=corners[j],b=corners[(j+1)%4];
                quad(intake+p,intake+b,intake+b*.89+X*.41,intake+p*.89+X*.41,STEEL);
                quad(intake+p*.89+X*.41,intake+b*.89+X*.41,intake+b*.73+X*.06,intake+p*.73+X*.06,DARK);
                tri(intake+p*.73+X*.06,intake+b*.73+X*.06,intake+X*.04,BLACK,.162);
            }
            for(int j=0;j<3;j++)box(intake+v(.139,j*.58-.58,0),{.113,.117,4.35f-1.8f*abs(j-1)},STEEL,.44);
            V nozzle=v(-28.07,-.42,k*8.06);
            slab(nozzle,{.64,3.28,5.91},STEEL,.43);
            slab(nozzle-X*.26,{.71,2.97,5.49},BLACK,.35);
            slab(nozzle-X*.64,{.16,2.26,4.92},HOT,.22,.87);
            for(float s:{1.f,-1.f}){
                for(int j=-3;j<=3;j++){
                    V p=nozzle+v(-.39,s*1.32,j*.691);
                    box(p,{1.82,.257,.61},STEEL,.78,rz(.15*s));
                    if(!lod)box(p+v(.19,s*.13,0),{1.33,.093,.21},DARK);
                }
                box(nozzle+Z*s*2.64-X*.43,{1.49,2.16,.33},DARK);
                box(nozzle-X*.75+Z*s*1.08,{.61,2.16,.16},BLACK);
            }
            V root=v(16,-1.21,k*3.62);
            // The two ventral gun pods have separate shrouds and open muzzles.
            beam({{10,-1.8,k*3.74f,2.77,3.21},{19,-1.47,k*3.51f,1.85,2.26},
                  {22.2,-1.13,3.62f*k,1.27,1.36}},DARK);
            V muzzle=v(24.16,-1.21,3.62*k);
            rod(root+X*5,muzzle-X*.24,.43,STEEL,12,.27);
            rod(muzzle-X*.34,muzzle,.36,DARK,12,.343,1,false);
            rod(muzzle-X*.26,muzzle-X*.23,.292,BLACK,12,-1,.018);
            bar(v(15.28,4.92,2.31*k),v(19.33,3.91,2.55*k),.163,.292,DARK);
            bar(v(19.33,3.91,2.55*k),v(24.61,2.21,2.04*k),.163,.291,DARK);
            // Conformal mullions bend where the top lights meet the side windows.
            for(float x:{11.11f,14.74f,17.01f,19.38f,21.93f}){
                float y=x<14.8?4.922f:x<19.52?4.922f-.216f*(x-14.8f):3.935f-.303f*(x-19.52f);
                float zz=x<14.8?3.47f-.041f*(14.8f-x):x<19.52?3.47f-.098f*(x-14.8f):3-.146f*(x-19.52f);
                V a=v(x,y,(zz-.65)*k),b=v(x-.079,y-.53,zz*k),c=v(x-.62,y-2.14,(zz+.074)*k);
                bar(a,b,.132,.186,DARK);bar(b,c,.217,.137,DARK);
                if(x>13&&x<19.3)bar(a,a-Z*k*(zz-.65),.113,.166,DARK);
            }
            
            
            bar(v(7,3.03,4.01*k),v(18.71,2.38,3.63*k),.38,.37,DARK);
            bar(v(18.71,2.38,3.63*k),v(24,1.69,2.83*k),.26,.42,DARK);
            if(lod)continue;
            for(int i=0;i<12;i++){
                float x=-20.74+i*.75;
                V p=v(x,3.51-.021*(x+16),7.5*k);
                box(p,{.45,.21,3.2},BLACK,.77,rz(.16));
                box(p+X*.203,{.155,.27,3.41},STEEL,.72,rz(.16));
            }
            bar(v(-18,3.48,3.58*k),v(-3,4.11,3.3*k),.18,.51,STEEL);
            bar(v(-6,3.28,5.67*k),v(9.2,2.13,5.19*k),.14,.16,DARK);
            bar(v(24.5,1.53,2.4*k),v(29,.95,1.91*k),.25,.36,DARK);
            for(int j=0;j<5;j++){
                V p=v(23+j*.72,1.94-j*.101,1.62*k);
                box(p,{.47,.079,.26},j?BLACK:STRIPE,.89,rz(-.16));
            }
            for(int j=0;j<4;j++){
                V p=v(-9+j*2.5,-4.07+.03*j,7.86*k);
                box(p,{2.26,.21,1.93},STEEL,.53);
                box(p-Y*.122,{1.47,.14,1.01},BLACK);
            }
            box(v(-23,2.9,6*k),{.29,.27,.44},AMBER,.74);
        }
        if(!lod){
            // Actuators inside the two inboard control surfaces.
            for(float k:{-1.f,1.f}){
                for(int n=0;n<3;n++){
                    V p=v(-20.3+.51*n,.11,k*(13.7+4.27*n));
                    V t=p-X*1.56;
                    rod(t,p+X*3.71,.57,DARK,8,.36);
                    rod(t-X*1.41,t+X*.7,.29,STEEL,8,.23);
                    rod(t-X*1.57,t-X*1.12,.26,BLACK,8,.27);
                }
                V u=v(-10,-2.32,4.31*k),w=v(4,-2.32,k*4.31);
                bar(u,w,.911,.82,BLACK);
                for(int j=0;j<2;j++){
                    auto p=v(-7+j*5.65,-2.58,4.39*k);
                    slab(p,{4.83,.43,1.71},DARK,.37);
                    box(p-Y*.27,{4.72,.24,1.08},STEEL,.77);
                    for(int h:{-1,1})box(p+v(h*1.42,-.396,0),{.16,.063,1.11},STRIPE);
                }
                for(int j=0;j<11;j++){
                    V p=v(-22+j*.85,3.08+.04*j,k*2.03);
                    box(p,{.25,.141,.56},BLACK);
                }
            }
        }
        box({31.92,.12,0},{.29,.49,1.18},BLACK);
        box({32.052,.12,0},{.035,.155,.27},GLASS);
        for(int j=0;j<5;j++)slab(v(-11.5+j*3.3,4.47+.033*j,0),{2.99,.271,2.68},STEEL,.46,.64);
    }
