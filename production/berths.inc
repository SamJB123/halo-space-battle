    // Surface coordinates in this section use the local outward normal as +Y.
    void vent(float w,float h,int rows,bool recessed=false){
        slab(v(0,0,0),v(w,.79,h),STEEL,.21);
        box(Y*.393,v(w*.937,.14,h*.946),BLACK,.47);
        if(lod)return;
        for(float k:{-1.f,1.f}){
            box(X*(k*w*.486)+Y*.394,v(.19,.16,h*.93),LIGHT,.8);
            box(Z*(k*h*.479)+Y*.392,v(w*.934,.16,.31),DARK);
            box(X*(k*w*.411)+Y*.462,v(w*.044,.12,h*.934),STEEL);
        }
        for(int j=0;j<rows;j++){
            float step=h*.86f/rows;
            float z=step*(j-(rows-1)*.5f);
            box(v(0,.547,z),v(w*.763,.251,step*.574),recessed?BLACK:DARK,1,rx(-.377f));
            box(v(0,.684,z-step*.205),v(w*.753,.096,.125),STEEL,.84);
        }
    }
    void umbilical(){
        if(lod>1)return;
        for(float k:{-1.f,1.f}){
            // A deep rectangular sleeve under each retractable docking fork.
            box(v(k*33,2,23),{12,29,108},DARK);
            box(v(k*38.95,2,21),{1,22,96},BLACK);
            slab(v(k*38.81,1,23),{1.84,17,95},PLATE,.21);
            for(int j=-4;j<=4;j++){
                V p=v(k*39.78,2,22+j*8.7);
                box(p,{.21,3.1,3.1},BLACK);
                if(!lod){
                    box(p+v(k*.057,-.96f,0),{.21,.69,2.38},STEEL);
                    box(p+v(k*.064,2.74,0),{.16,.21,2.9},DARK);
                    box(p+v(k*.062,-6,0),{.141,.73,6.93},DARK);
                }
            }
            for(int j:{-1,1}){
                V pos=v(k*32,j*22,21);
                box(pos,{3.72,4,91},STEEL);
                box(pos+Y*j*1.97,{1.68,.31,92},BLACK);
                for(int i=-2;i<=2;i++)slab(pos+Z*(i*18),{4.43,5.27,1.69},LIGHT,.15,.8);
            }
            V pos=v(k*37,7,162);
            slab(pos,{4.9,38,59},DARK,.24);
            slab(pos+X*(k*2.53),{2.16,33,54},PLATE,.21);
            for(int j:{-1,1}){
                V q=pos+v(k*3.65,j*9.7,0);
                box(q,{.19,3.6,45},BLACK,.5);
                for(int i=-2;i<=2;i++)box(q+Z*(i*9)+v(.14*k,0,0),{.23,3.76,.93},STEEL);
            }
            group({v(k*41.04,7,162),rz(-k*PI*.5)},[&](){vent(12,38,10);});
            box(v(24*k,25,163),{2,3,43},BLACK);
            for(int j=-3;j<=3;j++)box(v(24*k,26.46,163+6*j),v(2.26,.51,3.87),STEEL);
            if(!lod){
                for(int j=0;j<6;j++)for(float sg:{-1.f,1.f}){
                    V p=v(k*25+sg*3,sg*14,65+j*15);
                    box(p,{4.6,2.9,2.3},j==0||j==5?STRIPE:DARK);
                    rod(p-Z*2,p+Z*3,.641f,STEEL,6);
                }
                box(v(k*14,26,143),{12,.1,2},STRIPE);
                box(v(k*14,26,146),{12,.1,1},STRIPE);
                box(v(k*15,26,188),{9,.19,1.6},BLACK);
                for(int j=0;j<7;j++)box(v(k*(12+j),26.12,188),{.39,.15,1.48},j%2?LAMP:DARK,.38);
            }
        }
        group({v(0,-25.91,165),rx(PI)},[&](){vent(26,42,16);});
    }
    void inductionPack(float x,float y,int i){
        if(lod>1)return;
        // Axial fins, interlocking access panels and lugged cable trays.
        Basis wall={{0,0,1},{1,0,0},{0,1,0}};
        group({v(x+6.4,y,0),wall},[&](){
            if(i!=4&&i!=5&&i!=6)vent(27,43,14,true);
            else{
                for(float k:{-1.f,1.f}){
                    box(Z*k*27,{28,.47,1.23},DARK);
                    box(Z*k*25+Y*.26,{19,.28,.32},STEEL);
                }
            }
            for(float k:{-1.f,1.f}){
                box(X*k*19.54,{4.39,.71,52},DARK);
                for(int j=-1;j<=1;j++){
                    V p=v(k*19.44,.43,17*j);
                    slab(p,{4.21,1.04,15.5},PLATE,.37,.96);
                    box(p+Y*.547,{1.03,.081,8.87},BLACK);
                    if(!lod){
                        box(p+Y*.573,{.71,.13,8.06},STEEL,.76);
                        for(float d:{-1.f,1.f}){
                            rod(p+Y*.42+Z*d*6,p+Y*1.122+Z*d*6,.582,BLACK,7);
                            rod(p+Y*.8+Z*d*6,p+Y*1.157+Z*d*6,.372,STEEL,7);
                        }
                    }
                }
                V b=v(k*14.74,.31,-25.6);
                box(b,{4.5,.39,2.3},BLACK);
                if(!lod)for(int j=-2;j<=2;j++)box(b+X*.74*j+Y*.25,{.27,.11,2.01},i%3?PLATE:STRIPE,.85,ry(.28));
            }
        });
        if(lod)return;
        for(float k:{-1.f,1.f}){
            for(int n:{-1,1}){
                V b=v(34+k*1.68,y,n*31.71);
                box(b,{2.51,58,2.41},DARK);
                box(b+Z*n*1.24,{1.06,58,.48},n==1?STEEL:OXIDE);
                for(int j=-2;j<=2;j++){
                    V c=b+Y*(j*11.5);
                    box(c,{2.89,1.68,3.27},STEEL);
                    box(c+Z*n*1.62,{1.84,.52,.25},GRID);
                }
            }
        }
    }
    void gallery(V edge){
        if(lod>1)return;
        for(int k:{-1,1}){
            V rail=edge+v(1,k*9,0);
            box(rail,{1,3,62},DARK);
            box(rail+X*.63,{1,.84,63},LIGHT,.72);
            for(int j=-3;j<=3;j++){
                V c=rail+v(.55,k*3,j*8.36);
                slab(c,{1.88,4.7,7.9},PLATE,.18);
                if(!lod){
                    box(c+X*.97,{.18,1.72,2.56},BLACK);
                    box(c+v(1.1f,.54,0),{.12,.59,2.47},STEEL);
                    box(c+v(1.16f,-1.4f,0),{.18,.18,4.34},DARK);
                }
            }
            if(!lod){
                for(int j=-10;j<=10;j++){
                    V c=edge+v(1.63,0,j*2.8);
                    box(c,{1.13,13.2,.29},STEEL);
                }
            }
        }
    }
