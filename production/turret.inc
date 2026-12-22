    // The anti-boarding battery. The circular seat is fixed on the platform.
    // Only the carriage turns on it. Trunnions and recoil tubes have their
    // own transforms so the underside cannot sweep through the collar.
    void seat(){
        slab({0,-5.9,0},{32,11.9,28},DARK,.46);
        slab({0,-1.9,0},{31.8,3.8,27.1},PLATE,.31);
        rod(-Y*.3,Y*1.87,13.41,STEEL,32,12.77);
        rod(Y*1.76,Y*2.43,12.86,BLACK,32,12.48);
        ring(Y*1.94,ID,12.25,.31,.34,36,PLATE,.03);
        ring(Y*2.14,ID,12.01,.41,.29,36,STEEL,.37);
        for(int i=0;i<16;i++){
            auto b=ry(i*tau/16);
            V p=b.x*11.83;
            box(p+Y*.63,{2.33,1.9,2.21},DARK,.84,b);
            if(!lod){
                box(p+Y*1.12,{2.26,1.14,1.6},STEEL,1,b);
                box(p+Y*1.48,{2.18,.39,.63},i%4?DARK:STRIPE,1,b);
            }
        }
    }
    // The upper gun sits forward of its ammunition lift. The blast wall
    // encloses the vulnerable rear arc. Outboard stops flank the cheeks.
    void blastStop(){
        slab({-20,-6,0},{14,24,29},DARK,.31);
        slab({-19.98,10,0},{8.27,26.43,28},PLATE,.38,.91);
        slab({-20,21.31,0},{8.62,5.29,25.94},STEEL,.31);
        slab({-24.29,11.43,0},{3,17,21},DARK,.19);
        for(int k:{-1,1}){
            beam({{-22,8,k*14.f,24,3},{-14,8,k*14.f,25,4},{-7,6,k*14.f,21,4},{-.6,3,k*15.f,14,3},{6,1,k*15.f,8,2.31}},PLATE,.76);
            bar(v(-21,19,k*16),v(3,3,k*16),1.27,1.41,STEEL);
            bar(v(-19,20,k*16),v(-7,18,k*16),1.08,1.14,DARK);
            box(v(-12,7.81,k*16.24),{11,3,.62},BLACK);
            for(int j=0;j<6;j++)
                box(v(-16+1.62*j,7.86,k*16.62),{.74,2.91,.34},STRIPE,.79,rz(-.29));
            slab(v(-20,23,k*11),{2.08,2.23,2.08},DARK);
            box(v(-20,24.2,k*11),{1.08,.39,1.28},RED);
        }
    }
    void turntable(){
        rod(Y*2.39,Y*3.76,11.79,DARK,32,10.6);
        rod(Y*3.74,Y*4.2,10.76,STEEL,32,10.76);
        slab({-2.1,4.83,0},{18.3,2.17,17.1},DARK,.42);
        slab({-7.23,8.6,0},{6.81,8.85,16.61},PLATE,.36);
        slab({-10.34,8.86,0},{2.11,5.84,13.12},BLACK,.31);
        for(float k:{-1.f,1.f}){
            slab(v(-.51,8.31,7.48*k),{10.5,8.36,3.33},DARK,.25);
            slab(v(-3.72,8.92,8.58*k),{8.13,7.91,2.21},PLATE,.27);
            rod(v(0,12,6*k),v(0,12,9.6*k),4.35,STEEL,28,3.7);
            rod(v(0,12,9.6*k),v(0,12,9.81*k),3.37,BLACK,24);
            rod(v(0,12,9.81*k),v(0,12,10.14*k),2.51,LIGHT,12,2.21);
            rod(v(0,12,10.14*k),v(0,12,10.33*k),1.34,STEEL,12);
            if(!lod){
                for(int i=0;i<10;i++){
                    V p=rz(i*tau/10).x*2.98+v(0,12,k*9.83);
                    rod(p,p+Z*k*.092,.18,PLATE,6);
                }
                for(int i=0;i<7;i++){
                    box(v(-11.44,7.3+i*.49,3.64*k),{.31,.31,5.94},STEEL);
                    box(v(-6.86+i*.73,6.55,9.71*k),{.49,1.11,.23},BLACK,1,rz(-.31));
                }
                for(int j=0;j<3;j++){
                    V b=v(-2-j*.37,5.8,9.52*k);
                    rod(b,b+v(-1.46,1.17,.36*k),.164,DARK);
                    rod(b+v(-1.46,1.17,.36*k),b+v(-5,1.17,.36*k),.164,STEEL);
                    rod(b+v(-5,1.17,.36*k),b+v(-6,2,.02*k),.164,DARK);
                }
            }
        }
    }
    void cradle(){
        rod(-Z*6.61,Z*6.61,3.36,STEEL,24);
        beam({{-8,0,0,4,10,.41},{-4,.34,0,8.2,12.93,.49},{3,.19,0,8.6,13.21,.39},{8,-.41,0,6.28,12.7,.34}},PLATE);
        slab({.13,3.79,0},{9.83,1.89,6.88},DARK,.31);
        slab({.13,4.69,0},{8.91,.53,5.48},STEEL,.21);
        slab({3.71,4.68,0},{3.73,2.2,4.71},PLATE,.29);
        box({5.592,4.79,0},{.16,1.18,3.16},BLACK);
        rod({5.61,4.8,-.58},{5.74,4.8,-.58},.51,STEEL,18);
        rod({5.74,4.8,-.58},{5.78,4.8,-.58},.373,GLASS,18);
        box({5.68,4.81,.73},{.12,.729,.65},GLASS);
        box({5.76,5,.83},{.025,.147,.228},RED);
        for(float k:{-1.f,1.f}){
            V p=v(0,0,4*k);
            rod(p+7.35*X,p+10.73*X,2.84,BLACK,20,2.41);
            rod(p+8*X,p+9.6*X,2.86,STEEL,20,2.84);
            rod(p+9.68*X,p+10.36*X,2.68,PLATE,20,2.53);
            slab(v(3.51,1.21,5.78*k),{8.3,4.28,2.97},LIGHT,.27,.91);
            box(v(3.13,1.73,7.31*k),{6.27,1.61,.084},BLACK);
            for(int j=0;j<13;j++)box(v(.44+j*.449,1.76,7.41*k),{.292,1.52,.23},STEEL,.94,rz(.23));
            if(!lod){
                for(int j=0;j<7;j++)box(v(-6.4+j*.79,4.56,4.57*k),{.29,.13,1.8},DARK);
                for(int j=0;j<5;j++)box(v(4.51+.52*j,3.42,4.6*k),{.24,.14,1.51},j%2?STRIPE:DARK,.81,ry(-.5));
                for(int n=0;n<12;n++){
                    V t=rx(n*tau/12).y;
                    box(p+X*9.13+t*2.812,{.86,.254,.264},n%3?DARK:LIGHT,.81,rx(n*tau/12));
                }
            }
        }
        for(int j=0;j<12;j++)box(v(-3.5+j*.434,5.01,0),{.2,.22,4.28},DARK);
    }
    void recoilBarrel(){
        // The bore, rifling, hot throat and machined annulus are actual surfaces.
        auto pipe=[&](float a,float b,float r0,float r1,int mat,int segments=32,float value=1){
            rod(X*a,X*b,r0,mat,segments,r1,value,false);
        };
        pipe(6,13.91,1.91,1.88,STEEL);
        pipe(12.1,16.17,1.93,1.76,DARK);
        pipe(16.13,24.45,1.45,1.31,STEEL);
        for(int j=0;j<4;j++){
            float x=12.31+j*1.11;
            pipe(x-.09,x,1.94,2.09,BLACK);
            pipe(x,x+.41,2.09,2.09,j==2?PLATE:STEEL);
            pipe(x+.41,x+.54,2.09,1.76,BLACK);
        }
        for(int j=0;j<10;j++){
            Basis b=rx(j*tau/10);
            box(v(19.52,0,0)+b.y*1.403,{6.91,.15,.22},DARK,.67,b*rz(-.018));
        }
        pipe(22.17,22.33,1.36,1.63,BLACK);
        pipe(22.33,23.14,1.63,1.63,DARK);
        pipe(23.14,23.46,1.63,1.851,STEEL);
        pipe(23.46,26.77,1.851,1.79,PLATE);
        pipe(26.77,27.08,1.79,1.64,STEEL);
        pipe(27.08,27.085,1.64,1.34,DARK);
        pipe(27.085,27.126,1.34,1.28,LIGHT);
        pipe(27.126,27.126,1.28,1.09,STEEL);
        pipe(27.126,26.91,1.09,.939,BLACK);
        pipe(26.91,17.42,.939,.939,BLACK,32,.11);
        rod(X*17.4,X*17.47,.949,BLACK,32,-1,.03);
        for(int j=0;j<12;j++){
            Basis b=rx(j*tau/12);
            V t=b.y;
            box(t*1.79+X*24.986,{1.92,.15,.42},BLACK,.23,b);
            box(t*1.843+X*24.99,{1.34,.14,.27},DARK,.33,b);
            if(!lod)bar(X*26.79+t*.963,X*21.41+rx(.36)*t*.962,.092,.087,STEEL,.21,t);
        }
        pipe(24,24.08,.931,.931,STEEL,32,.32);
        pipe(25.39,25.52,.931,.931,STEEL,32,.36);
    }
