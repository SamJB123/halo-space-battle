    // Surfaces visible in the free-fall and ventral views on the supplied
    // closing reel. The six transfer sockets remain open along the keel.
    void underbelly(){
        const Profile terrace={{-2060,-111,0,1,1},{-1810,-169,0,365,76},{-1524,-215,0,446,114},
            {-1167,-230,0,569,164},{-844,-211,0,529,161},{-448,-146,0,452,126},
            {-267,-114,0,353,97},{-31,-58,0,236,53},{371,41,0,45,6},{610,66,0,1,1}};
        loft(terrace,GILL,48,.456,.62);
        const Profile blister={{-706,-342,0,1,1},{-429,-336,0,87,29},{-189,-311,0,156,73},
            {34,-246,0,219,134},{232,-191,0,171,116},{371,-135,0,83,51},{419,-113,0,1,1}};
        loft(blister,SHELL,56,.833,.84);
        for(float k:{-1.f,1.f}){
            Profile rail={{-2572,-27,214*k,1,1},{-2398,-91,250*k,66,63},{-2113,-158,313*k,96,73},
              {-1822,-173,411*k,92,84},{-1494,-183,509*k,89,107},
              {-1261,-184,557*k,69,104},{-1098,-198,592*k,1,1}};
            loft(rail,SHELL,30,.84);
            if(lod==2)continue;
            seam(rail,SKIN,.12,.98,2.91*k,3.04*k,.045,1.2,.84);
            seam(blister,GILL,.073,.836,2.69*k,1.82*k,.039,1.6,.833);
            seam(blister,SKIN,.13,.856,2.65*k,1.79*k,.014,1.1,.833);
            seam(blister,VANE,.147,.981,3.03*k,2.935*k,.083,2.3,.833);
            for(int j=0;j<9;j++)band(blister,j%4?SKIN:GILL,.102+.092*j,.105+.092*j,
                      1.801*k,2.96*k,1.3,.833,.46,.025f);
            lights(blister,.269,.88,2.7*k,.012,83,.833,PORT);
        }
        // Broad aft teardrop fairing. The rib on its centreline runs from
        // a tri-lobed valve toward the projector. The raised porcelain
        // strips let the edges read when the beam silhouettes the surface.
        const Profile cover={
            {-2213,-268,0,1,2},{-2118,-284,0,164,72},{-1987,-303,0,247,123},
            {-1771,-326,0,307,158},{-1573,-343,0,318,153},{-1391,-352,0,251,137},
            {-1197,-382,0,169,102},{-1092,-423,0,106,62},{-997,-439,0,33,23},
            {-988,-449,0,1,1}};
        loft(cover,SHELL,64,.746,1.19);
        for(int k:{-1,1}){
            if(lod==2)continue;
            for(float band:{.217f,.59f,1.13f}){
                float phi=k*(PI-band);
                seam(cover,GILL,.078,.966,phi,phi+k*.134,.019,1.16,.746,.92);
                seam(cover,VANE,.078,.966,phi+k*.012,phi+k*.148,.006,1.56,.746,1.14);
            }
            for(int i=0;i<11;i++){
                float u=.123+i*.063;
                band(cover,i%3==0?GILL:SKIN,u,u+.0023,2.03*k,k*3.138f,1.1,.746,.88,.012+.018*sinf(i*3.126));
            }
            for(int n=0;n<(lod?11:72);n++){
                float u=.34+n*(.41f/(lod?11:72));
                if(n%7==0)continue;
                float az=k*(PI-.215f+.132f*s(u,.078,.966));
                V p=sample(cover,u,az,2,.746);
                box(p,{lod?8.f:3.4f,1.6,2},n%9?PORT:BLUE,n%8?.413:.84);
            }
        }
        group({{-1741,-489,0},rx(PI)},[&]{
            rod(-Y*86,Y*4,104,SKIN,56,78);
            rod(Y*3,Y*17,73,SHELL,42,66);
            if(lod==2)return;
            rod(Y*17,Y*19,61,GILL,56,59);
            ring(Y*20,ID,51,13,9,64,VANE,.044,1.22);
            ring(Y*21,ID,38,7,6,48,STEEL,.033);
            for(int j=0;j<3;j++){
                Basis b=ry(tau*j/3);
                V p=b.x*122;
                slab(p-Y*21,{132,51,39},GILL,.21,.64,b*rz(-.09));
                for(int i:{-1,1})
                    box(b*v(135,-1,17*i),{124,14,4},VANE,1.19,b*rz(-.09));
                for(int i=-2;i<=2;i++){
                    box(b*v(131,-1,6*i),{118,10,3},STEEL,.8,b*rz(-.084));
                    box(b*v(121,6,5*i),{82,2,1.7},i?SHELL:PORT,.75,b*rz(-.084));
                }
                slab(b.x*23+Y*24,{28,8,14},STEEL,.23,.77,b*ry(-.29));
                box(b.x*42+Y*23,{13,7,8},SKIN,1,b);
            }
            V a=v(39,8,0),b=v(348,7,0);
            rod(a,b,31,SKIN,27,29,.89);
            rod(a+Y*8,b+Y*8,26,SHELL,22,24,1.31);
            ell(b+Y*8,{55,48,49},SHELL,25);
            ell(b+X*19+Y*11,{19,27,31},PORT,22,1.8);
            for(int k:{-1,1}){
                bar(a+Z*k*31,b+Z*k*29,8,3,STEEL);
                for(int i=0;i<31;i++)
                    box(v(68+8.87*i,26,k*21),{4.7,4,3},i%3?SKIN:PORT,.83);
            }
        });
        // Projector rim, insulator and radially segmented lens. Positive Y at
        // the surface points away from the carrier into the engagement volume.
        group({{-938,-470,0},rx(PI)},[&]{
            rod(-Y*151,Y*4,194,GILL,48,151);
            rod(-Y*11,Y*9,143,SKIN,46,124);
            rod(Y*8,Y*11,110,BLUE,48,103,1.07);
            rod(Y*11,Y*16,88,PORT,48,84,1.3);
            if(lod>1)return;
            ring(Y*6,ID,133,12,16,54,VANE,.077,.72);
            ring(Y*8,ID,118,12,13,54,GILL,.02);
            ring(Y*8,ID,96,9,9,54,BLACK,.22);
            ring(Y*15,ID,74,4,8,35,GILL,.29);
            ring(Y*15,ID,61,5,4,35,BLUE,.042,.34);
            ring(Y*15,ID,24,3,4,29,LAMP,.022,.81);
            for(int j=0;j<18;j++){
                Basis b=ry(j*tau/18);
                V p=b.x*162;
                slab(p-Y*29,{56,68,38},j%3?SKIN:VANE,.3,.69,b*rz(-.36));
                box(p-Y*5.8,{16,28,7},GILL,.6,b*rz(-.36));
                if(!lod)box(p+Y*5,{2.3,2.8,11},BLUE,.48,b);
            }
        });
        if(lod==2)return;
        // The wedge-shaped island ahead of the projector carries a second,
        // three-pronged circular valve visible as the bomb reaches the hull.
        group({{-121,-398,0},rx(PI)},[&]{
            rod(-Y*109,Y*4,84,SKIN,52,69);
            rod(Y*2,Y*16,61,GILL,48,54);
            ring(Y*16,ID,55,7,12,48,VANE,.054);
            ring(Y*21,ID,43,8,3,42,SHELL,.028);
            for(int j=0;j<3;j++){
                Basis b=ry(tau*j/3);
                slab(b.x*95-Y*15,{92,36,37},GILL,.16,.84,b*rz(-.23));
                for(int l:{-1,1})box(b*v(96,3,14*l),{83,6,4},VANE,.82,b*rz(-.23));
            }
            for(int i=0;i<28;i++){
                Basis b=ry(i*tau/28);
                box(b.x*32+Y*19,v(15,r.f(9,23),5.25),i%2?SKIN:STEEL,1,b);
            }
        });
        Rng blocks(15692);
        // Vary the spacing and direction of gallery floors to break up the
        // regular grid. Use a stable layout at both distances.
        for(int i=0;i<77;i++){
            float x=-1947+i*22;
            for(int k=-25;k<=25;k++){
                float z=k*21;
                float e=1-sq((x+1134)/986)-sq(z/642);
                if(e<.02||sq(x+938)+z*z<174*174)continue;
                if(x> -784&&fabsf(z)<490&&fabsf(z)>214)continue;
                if(x> -407||(x> -657&&abs(k)<8))continue;
                int kind=blocks.i(10);
                float bar=blocks.f(15,40);
                float yaw=blocks.sym(.016);
                float off=blocks.sym(2);
                float h=blocks.f(7,34)+46*sq(blocks.f());
                float value=blocks.f(.46,.86);
                if(x<-1060&&sq((x+1737)/803)+sq(z/306)<1.04)continue;
                if(kind<2||(lod&&kind>4))continue;
                float b=228+168*sqrtf(e);
                V c={x,-b,z+off};
                box(c+Y*81,v(21,h*1.8f+203,19),kind==7?SKIN:GILL,value,ry(yaw));
                V roof=c-Y*(h*.9f+20.5f);
                if(lod)continue;
                box(roof,{11,4,17},kind==2?VANE:SKIN,value,ry(yaw));
                if(kind%3==0){
                    box(roof-Y*4.1,{8,5,12},GILL);
                    box(roof-Y*6.68,{1+bar*.08f,.61,6},kind==9?LAMP:PORT,value*.19);
                }
                if(kind==4||kind==8)for(int j=-2;j<=2;j++)
                    box(roof+v(-6,-.74,3.5*j),{3.6,.78,1.57},kind==4?BLUE:PORT,value*.32);
            }
        }
    }

