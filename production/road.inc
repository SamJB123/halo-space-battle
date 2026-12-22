    void strips(float begin,float end){
        Rng debris(6543+abs(int(begin)));
        for(float side:{-1.f,1.f}){
            float x=.5f*(begin+end),w=end-begin;
            box(v(x,-.154,side*10.23),v(w,.306,18.52),TARMAC,.979);
            box(v(x,.061,side*19.821),v(w,.177,.633),STONE,.773);
            for(float z:{1.38f,18.86f})box(v(x,.0017,side*z),v(w,.005,.124),PAINTLINE);
            for(int i=0;i<3;i++){
                float y=(i+1)*4.22+1.66;
                for(float p=begin+2;p<end-1.3f;p+=9.67f){
                    float q=i==1?2.71f:3.81f;
                    box(v(p,.0016,side*y),v(q,.005,.172),i==1?LANE:PAINTLINE);
                    if(i!=0)box(v(p+2.1,.012,side*y),v(.145,.029,.151),LIGHT);
                }
            }
            for(float xi=begin+3;xi<end-2.1;xi+=3.93){
                bool stripe=int(xi/4)%2>0;
                box(v(xi,.282,side*1.02),v(3.867,.578,.396),STONE,.81);
                if(stripe)box(v(xi,.238,side*1.226),v(2.8,.176,.016),LANE);
                if(int(xi*3)%8==0){
                    box(v(xi,.73,side*1.085),v(.269,.226,.076),STEEL);
                    box(v(xi,.75,side*1.132),v(.215,.161,.017),LANE);
                }
            }
            // Stone coping, casting strips and cross drains.
            for(float xi=begin+4;xi<end-4;xi+=9.3){
                box(v(xi,.004,side*18.2),v(.932,.021,.45),DARK);
                for(int j=-4;j<=4;j++)box(v(xi+j*.093,.017,side*18.2),v(.043,.026,.394),STEEL);
            }
            for(int j=0;j<int(w/1.33f);j++){
                V p=v(debris.f(begin,end),.011,side*debris.f(16.93,19.03));
                float d=debris.f(.19,.5);
                box(p,v(d,.059,.71*d),j%3==0?RENDERED:STEEL,debris.f(.36,.8),ry(debris.sym(3))*rx(debris.sym(.341)));
            }
            for(float q=begin+73;q<end-9;q+=103){
                V centre=v(q,.005,10.331*side);
                box(centre,v(3.61,.009,.31),PAINTLINE);
                for(float flip:{-1.f,1.f})box(centre+v(-side*1.37,0,.467*flip),v(1.33,.008,.201),PAINTLINE,.89,ry(-.684*flip*side));
            }
            for(float head:{end-9,begin+9}){
                if(w<40)continue;
                for(int i=0;i<13;i++)box(v(head,.009,side*(i*1.32+2.41)),v(3.91,.008,.794),PAINTLINE,.799);
            }
        }
        box(v(.5*(end+begin),-.13,0),v(end-begin,.236,2.38),STONE);
    }
    void gantry(float x,int word,float z=1.f){
        float h=12.9f;
        for(float k:{-1.f,1.f}){
            V a=v(x,0,21.5*k);
            slab(a+Y*1.21,v(2.56,2.83,2.47),STONE);
            bar(a+Y*1.54,a+Y*9.2,1.21,1.46,STEEL);
            bar(a+Y*8.5,a+Y*h-Z*(1.6*k),1.19,1.17,STEEL);
        }
        bar(v(x,h,20.7),v(x,h,-20.7),1.04,1.2,STEEL);
        for(int i=0;i<3;i++){
            V p=v(x,h,(i-1)*11.5);
            box(p,v(1.46,4.43,11.17),DARK);
            number(p-X*.752,Z*11.08,-Y*4.31,(word+i)%6,i==2?ROAD_SIGN:HIGHWAY);
            box(p+v(-.793,2.06,0),v(.47,.68,10.14),STEEL);
            for(float k:{-1.f,1.f}){
                rod(p+v(-.71,-1.96,k*3.68),p+v(-2.19,-2.17,k*3.68),.042,STEEL,7);
                V lamp=p+v(-2.31,-2.11,k*3.68);
                box(lamp,v(.43,.28,.79),DARK);
                box(lamp+Y*.14,v(.343,.028,.697),LAMP,.36);
            }
        }
    }
    void road(){
        box(v(-7,-.194,0),v(2523,.321,96),TARMAC,.747);
        strips(-1255,-784);strips(-743,-368);strips(-321,-78);strips(63,369);strips(407,1246);
        for(float x:{-761.f,-345.f,-6.f,387.f}){
            float w=x==-6?138:37;
            box(v(x,-.162,0),v(w,.311,447),TARMAC);
            for(float k:{-1.f,1.f}){
                float z=k*119;
                box(v(x-.44*w,.002,z),v(.16,.014,186),PAINTLINE,.75);
                box(v(x+.44*w,.002,z),v(.16,.014,186),PAINTLINE,.74);
                for(int j=0;j<24;j++)box(v(x,.002,z+(j-11)*7.69),v(.17,.014,2.61),PAINTLINE,.84);
            }
        }
        for(float k:{-1.f,1.f}){
            for(float x=-1221;x<=1224;x+=42.6f){
                if(fabs(x+761)<42||fabs(x+345)<48||fabs(x-387)<42||fabs(x)<108)continue;
                V base=v(x-.3,0,k*33.21);
                box(base-Y*.059,v(42.59,.312,26.19),STONE,.683);
                V p=v(x,0,k*23);
                rod(p,p+Y*1.53,.369,STEEL,7,.312,.69);
                rod(p+Y*1.53,p+Y*11,.222,DARK,8,.161,.68);
                V head=p+Y*12.7-Z*3.7*k;
                bar(p+Y*10.79,head,.23,.16,STEEL);
                slab(head-Z*k*.911,v(.603,.37,2.127),DARK,.34);
                box(head-Z*k*.966-Y*.159,v(.462,.083,1.811),LAMP,.293);
                if(int(x)%3==0){
                    V mark=p+Y*6.2+Z*k*1.281;
                    box(mark,v(.237,6.13,2.327),STEEL);
                    box(mark-X*.118,v(.031,5.81,2.136),k<0?OXIDE:STRIPE);
                    number(mark-X*.146,Y*5.51,Z*2.03,6+abs(int(x))%5,k<0?ROAD_SIGN:NOTICE);
                }
                if(int(x)%4==0){
                    for(int i=0;i<4;i++){
                        slab(p+v(2.3*i-6.f,.56,k*2.63),v(1.37,1.12,.931),STEEL,.21,.67);
                    }
                }
            }
        }
        gantry(-1012.4,3);gantry(-463,0);gantry(246,1);
        for(int i=0;i<4;i++){
            V p=v(-1219+41*i,0,56);
            group({p,ID},[&]{
                float h=20.42+(i%3)*1.29f;
                float tint=.693+.071*((i+2)%4);
                four(Y*h*.5,v(21,h,34),i==2?OFFICE:BANDGLASS,STONE,tint);
                box(Y*h,v(22,.98,35),RENDERED,tint);
                for(float z:{-13.f,0.f,13.f}){
                    box(v(-10.64,h*.48,z),v(1.06,h*.963,.937),RENDERED,tint);
                    box(v(10.64,h*.48,z),v(1.06,h*.963,.941),STONE);
                }
                rooftops(p,21,34,h,549+i*102,true,false,tint);
                condenser(v(-4.1,h+.493,.38),i,tint);
                box(v(0,4.1,-17.83),v(6.28,.621,3.592),RENDERED);
            });
        }
        // Pallet yard on the water and a single primary customs gate.
        group({v(-1131,0,-79),ID},[&](){
            four(v(0,10,0),v(123,20,49),BANDGLASS);
            box(Y*20,v(125,.96,51),STEEL);
            for(int k:{-1,1}){
                box(v(0,20.873,k*25),v(125,.89,.473),STONE,.864);
                box(v(k*61.91,20.873,0),v(.59,.89,50.51),RENDERED,.871);
                // Raked clerestories over the customs sheds.
                for(int j=-4;j<=4;j++){
                    V base=v(j*11.117,20.613,k*13);
                    four(base+Y*.634,v(7.21,1.649,13.45),OFFICE);
                    box(base+v(.27,1.469,0),v(8.41,.483,14.036),RENDERED,.833,rz(-.117));
                    for(int r:{-1,1})box(base+v(-3.61,.618,4.49*r),v(.311,1.58,.172),STEEL);
                }
                for(int j=-1;j<=1;j++)condenser(v(k*54.61,20.476,j*14.17),j+2,.822);
                for(int j=0;j<3;j++){
                    V q=v(0,13.97+j*2.113,k*24.694);
                    box(q,v(122,.193,1.93),STONE,.836);
                    box(q+v(0,-.32,k*.86),v(122,.123,.533),STEEL,.722);
                }
                for(int j=-5;j<=5;j++)
                    box(v(j*11,5.66,k*25.614),v(8,.347,.292),k<0?OXIDE:STRIPE,.769);
            }
            box(v(0,20.85,0),v(101,.846,4.88),DARK,.739);
            for(int j=-4;j<=4;j++)box(v(j*11.119,21.41,0),v(10.761,.392,5.31),STEEL,.711);
            for(int i=-5;i<=5;i++){
                box(v(i*11,5,-25),v(9,10,1),STEEL);
                box(v(i*11,6,25),v(9,12,1),DARK);
                box(v(i*11,12,25),v(11,.313,3),RENDERED);
            }
            number(v(-61.6,14,0),Z*36,-Y*7,24,ROAD_SIGN);
        });
    }
    void coconut(){
        Rng leaf(82377);
        V last=O;
        for(int i=1;i<=22;i++){
            float u=i/22.f;
            V next=v(1.267*u*u,11.32*u,.461*u);
            float radius=.236-.116*u;
            rod(last,next,radius,BARK,7,radius*.91,leaf.f(.661,1.218));
            last=next-Y*.011;
        }
        for(int i=0;i<21;i++){
            float y=leaf.f(-.63,.86);
            V f=ry(i*2.41)*X,side=cross(f,Y);
            float length=leaf.f(2.8,4.8);
            auto stem=[&](float u){return last+length*(f*u+Y*(y*u-.72*u*u));};
            for(int k=0;k<6;k++)bar(stem(k/6.f),stem((k+1)/6.f),.041,.078,BARK,.6);
            for(int j=0;j<21;j++){
                float b=leaf.f(.9,1.26);
                float u=j*.047+.034;
                float r=length*.21f*sqrtf(fmaxf(0,1.f-u*u));
                for(float k:{1.f,-1.f}){
                    V a=stem(u);
                    V end=a+side*r*k*b+f*r*leaf.f(.121,.861)-Y*r*leaf.f(.34,.991);
                    tri(a,a+f*.139,end,PINNA,leaf.f(.627,1.395));
                    tri(a,end,a+f*.061+Y*.076,PINNA,.721);
                }
            }
        }
    }
    void acacia(){
        Rng tree(38961);
        rod(O,Y*3.31,.39,BARK,8,.31);
        for(int i=0;i<10;i++){
            V side=ry(i*2.743)*X;
            V tip=side*tree.f(1.16,3.47)+Y*tree.f(4.63,7.43);
            rod(Y*tree.f(2,3.22),tip,.21,BARK,7,.086);
            for(int j=0;j<3;j++){
                V end=tip+tree.box(v(1.71,.96,1.08));
                rod(tip,end,.076,BARK,5,.04);
                ell(end,v(2.513,1.81,2.14),PINNA,7,tree.f(.412,.883));
                for(int n=0;n<13;n++){
                    V p=end+tree.dir()*v(1.27,.88,1.03);
                    V d=tree.dir()*.37;
                    tri(p,p+d,p+tree.dir()*.47,PINNA,tree.f(.47,1.26));
                }
            }
        }
    }

