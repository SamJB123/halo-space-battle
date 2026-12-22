    // A continuous hollow casting between the arm section and the inclined
    // launch face. Each band shares its vertices with the neighbouring band.
    // Widths and heights here are half extents. The central aperture is open.
    void cargoEnd(){
        const Pose mount=Berth::socket();
        using Loop=array<V,8>;
        auto shape=[](float w,float h,float notch,float z){
            return Loop{v(-w+notch,-h,z),v(w-notch,-h,z),v(w,-h+notch,z),v(w,h-notch,z),
                    v(w-notch,h,z),v(-w+notch,h,z),v(-w,h-notch,z),v(-w,-h+notch,z)};
        };
        auto stitch=[&](const Loop& a,const Loop& b,int mat,float level){
            for(int i=0;i<8;i++){
                int j=(i+1)%8;
                quad(a[i],a[j],b[j],b[i],mat,level);
            }
        };
        auto section=[&](float w,float h,float notch,float depth){
            Loop p=shape(w,h,notch,depth);
            for(V& x:p)x=mount*(x+Y*Berth::halfHeight);
            return p;
        };
        auto shell=shape(28.71,22.7,4.63,141);
        // x points up the arm. Reorder the octagon at the root to maintain
        // the winding after turning the collar into the launch plane.
        std::rotate(shell.begin(),shell.begin()+6,shell.end());
        auto station=[&](Loop next,int mat,float level=1.f){
            stitch(shell,next,mat,level);shell=next;
        };
        station(section(26.21,25.51,5.4,1.6),PLATE,.84);
        station(section(25.37,24.8,5.21,3.37),STEEL,.8);
        station(section(24.76,24.2,5.08,3.77),LIGHT,.74);
        station(section(24.49,23.96,5.01,3.1),BLACK,.68);
        station(section(23.31,22.87,4.83,3.1),DARK,.69);
        station(section(22.6,21.53,4.68,4.16),STEEL,.94);
        station(section(21.97,14.36,3.92,4.16),PLATE,.84);
        station(section(21.68,13.73,3.77,3.89),DARK,.82);
        station(section(20.61,12.34,3.43,3.89),BLACK,.62);
        station(section(19.91,11.78,3.36,4.67),STEEL,.81);
        station(section(18.91,9.31,2.52,4.67),PLATE,.93);
        station(section(18.28,8.72,2.16,3.94),DARK,.9);
        station(section(17.09,6.57,1.19,1.73),STEEL,.91);
        station(section(16.78,6.24,.89,.91),BLACK,.67);
        // Beam and hinge loads pass into the ribs that already run through
        // the berth. Behind the flared lip the leaves each have a pocket.
        group(mount,[&]{
            for(float k:{-1.f,1.f}){
                slab(v(k*20.94,3.74,-8.67),{5,31.6,15.43},STEEL,.18,.77);
                slab(v(k*22.83,3.74,1.34),{2.86,26.4,4.53},DARK,.11);
                slab(v(0,3.74+12.66*k,-8.841),{38.9,11.9,18.6},DARK,.12);
                box(v(k*18.83,3.74,-.95),{4.81,12.9,.91},BLACK);
                box(v(k*18.59,3.74,1.12),{4.38,12.4,.79},BLACK);
                slab(v(k*19.79,3.74,4.16),{1.64,15.23,1.51},LIGHT,.23,.73);
                box(v(k*19.79,3.74,4.94),{.67,9.1,.19},BLACK);
                box(v(k*19.79,3.74,5.05),{.176,8.72,.1},AMBER,.63);
                for(int j:{-1,1}){
                    float y=3.74+j*15.46;
                    slab(v(k*11.3,y,4.53),{19.72,4.79,1.71},PLATE,.29);
                    slab(v(k*15.12,3.74+j*12.79,4.31),{7.62,2.96,1.14},STEEL,.2);
                    box(v(k*9.12,y,5.41),{9.34,1.41,.252},BLACK);
                    box(v(k*9.12,y,5.56),{8.42,.376,.093},j>0?LAMP:AMBER,.81);
                    // Scalloped corner ends continue the shoulder of the prong.
                    bar(v(k*22,3.74+j*11.71,4.65),v(k*16.93,3.74+j*19.63,4.84),2,1.56,STEEL,.83,Z);
                }
                if(lod>=2)continue;
                // Thin stripes are split at the latching plates, never drawn
                // through a vent or across either sliding door.
                for(int i=0;i<5;i++){
                    float x=(2.13+3.67*i)*k;
                    for(int j:{-1,1}){
                        float y=3.74+j*8.67;
                        slab(v(x,y,4.72),{3.54,2.79,1.17},i%4==0?LIGHT:PLATE,.23,.82);
                        box(v(x,y+j*.92,5.341),{2.93,.19,.07},DARK);
                        box(v(x,y-j*.71,5.343),{3.07,.312,.094},i==1?STRIPE:STEEL,.88);
                        if(!lod){
                            for(int l=-2;l<=2;l++){
                                box(v(x+.53*l,y+.76*j,5.41),{.28,.32,.27},STEEL,.89);
                                rod(v(x+.53*l,y+.76*j,5.49),v(x+.53*l,y+.76*j,5.576),.072,BLACK,5);
                            }
                        }
                    }
                }
                for(int i=-4;i<=4;i++){
                    V p=v(k*23.18,3.74+i*3.57,3.98);
                    slab(p,{3.45,3.36,1.72},i%3?PLATE:STEEL,.21,.78);
                    box(p+Z*.89,{2.61,1.98,.17},BLACK,.52);
                    for(int j=-2;j<=2;j++)
                        box(p+v(0,j*.347,1.019),{2.27,.121,.31},STEEL,.8,rx(.34));
                }
                for(int j:{-1,1}){
                    float y=3.74+j*18.64;
                    rod(v(k*2,y,4.47),v(k*15.79,y,4.47),.384,BLACK,11);
                    for(int h=0;h<7;h++)box(v((2.32+h*2.13)*k,y,4.62),{.41,1.71,1.4},STEEL);
                    slab(v(k*7.41,y+j*2.36,4.57),{14.24,2.88,1.28},DARK,.23);
                    for(int h=0;h<6;h++){
                        V p=v(k*(1.83+2.18*h),y+j*2.36,5.21);
                        slab(p,{2.05,1.94,.84},PLATE,.15);
                        box(p+Z*.42,{1.57,.637,.077},BLACK);
                        box(p+Z*.478,{1.14,.133,.061},h%4?STEEL:AMBER,.71);
                    }
                }
            }
        });
    }

