    // The roof is carried on the bridge visor. The little hinges on each
    // edge line up with the corresponding vertical mullions of the windows.
    void canopyFF(){
        beam({{9,47.11,0,.7,18.4,.31},{14,47.39,0,1.33,20.2,.35},
             {22,46.94,0,2.37,22.4,.26},{31,46.42,0,3.48,21.4,.22},
             {33.9,46.81,0,1.87,20.7,.27}},DARK,.72f);
        beam({{11.73,47.64,0,.11,18.41,.6},{14.3,47.65,0,1.03,20.6,.34},
             {32.51,47.38,0,1.59,21.56,.38},{34.4,46.44,0,.66,19.03,.21}},STEEL,.81);
        if(lod){slab({23.73,48.15,0},{18.1,.464,20.96},PLATE);return;}
        group({v(23.875,48.382,0),ID},[&](){
            slab({0,-.45,0},{19.42,.617,21.1},BLACK,.31);
            Rng plates(14271);
            for(int col=-3;col<=3;col++){
                float z=col*2.91;
                for(int row=-3;row<=3;row++){
                    float x=row*2.698;
                    V c=v(x,0,z);
                    bool middle=abs(col)<3;
                    int skin=middle?PLATE:STEEL;
                    float value=plates.f(.77,1.03);
                    slab(c-Y*.124f,{2.68,.248,2.887},skin,.247,value);
                    // Inset access points, captured pins and a row of drive dogs.
                    for(float i:{-1.f,1.f})for(float k:{-1.f,1.f}){
                        V o=c+v(1.191*i,0,1.275*k);
                        rod(o-Y*.006f,o+Y*.003f,.048f,BLACK,12);
                        rod(o,o+Y*.005,.033,STEEL,6,.027,.94);
                        rod(o+Y*.005,o+Y*.0058,.014,BLACK,6);
                        box(o-X*.12*i,{.061,.003,.041},LIGHT,.728);
                    }
                    if(abs(col)==3){
                        slab(c+Y*.035,{2.17,.17,1.47},BLACK,.486);
                        for(int i=-9;i<=9;i++)slab(c+v(i*.101,.121,0),{.071,.137,1.34},STEEL,.31,.89,rz(.39));
                    }else if((row+col*2+4)%3==0){
                        for(float k:{-1.f,1.f}){
                            V p=c+k*Z*1.19f;
                            slab(p,{.872,.018,.165},DARK,.27);
                            for(float i:{-1.f,1.f})box(p+i*X*.215+Y*.008,{.34,.014,.042},STEEL);
                        }
                    }
                }
            }
            for(float k:{-1.f,1.f}){
                // Service tracks at either side of the windshield.
                float z=7.254*k;
                slab({0,-.012,z},{18.72,.32,.621},DARK,.29);
                slab({0,.139,z},{18.64,.131,.443},BLACK,.21);
                for(float j:{-1.f,1.f})rod(v(-9.2,.243,z+.148*j),v(9.2,.243,z+.148*j),.072,STEEL,9);
                for(int i=-5;i<=5;i++){
                    float x=i*1.64f;
                    slab({x,.258,z},{.348,.211,.5},PLATE);
                    box({x,.356,z},{.185,.039,.237},BLACK);
                    if(i%3==0)box({x,.377,z},{.08,.013,.199},AMBER,.21);
                }
                for(int j=0;j<6;j++){
                    V p=v(-7.92+3.123*j,0,k*5.31);
                    // Lines stop at inspection breaks so their spacing gives
                    // an honest speed reference as the boots slide.
                    for(int n=0;n<3;n++)box(p+X*.428*n,{.239,.004,.43},STRIPE,.816,ry(.521*k));
                    box(p+X*2.05,{1.72,.005,.094},LIGHT,.836);
                    box(p+v(2.05,0,.13*k),{1.72,.004,.039},LIGHT,.88);
                }
                for(int j=0;j<8;j++){
                    V p=v(j*2.39-8.36,-.3,10.43*k);
                    slab(p,{2.14,.61,.71},PLATE,.51);
                    slab(p+Z*.32*k,{1.42,.313,.29},BLACK,.216);
                    box(p+Z*.47*k,{.691,.058,.05},LAMP,.25);
                }
                box({8.17,-3,11.13f*k},{2.77,1.81,.37},DARK);
            }
            paint(v(5.389,.008,-2.91),-Z*1.742,-X*2.438,EAGLE,.87);
            for(int j=-5;j<=5;j++){
                V p=v(9.617,-4.83,j*1.75);
                slab(p,{.661,1.53,1.774},BLACK,.28,.87,rz(-.193));
                box(p+X*.313,{.13,1.363,1.511},GLASS,.911,rz(-.193));
                for(int n=0;n<3;n++)box(p+v(.214,-.627,.421*n-.421),{.13,.072,.384},LAMP,.117);
                slab(p+v(.34,0,.826),{.369,1.72,.136},STEEL,.23,.98,rz(-.193));
            }
            slab(v(9.677,-5.81,0),v(1.44,.55,20.4),PLATE,.29);
            slab(v(9.244,-3.94,0),v(2.11,.435,21.8),DARK,.31);
        });
    }

