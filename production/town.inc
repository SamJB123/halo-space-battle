#include "plaster.inc"
    void rooftop(V base,float a,float b,float h,int seed,bool close){
        group({base,ry((seed%4)*PI*.5)},[&](){
            Rng g(1817+seed*17647);
            bool tenement=g.i(3)>0;
            int face=tenement?SHUTTERED:BANDGLASS;
            float tone=g.f(.74,1.13);
            g.f(.58,1.313);
            g.f(.011,.25);
            int n=g.i(4);
            four(v(0,h*.5,0),v(a,h,b),face,STONE,tone);
            if(h>32&&n!=1){
                float depth=h*g.f(.13,.37);
                four(v(a*.078,h+depth*.5,0),v(a*.821,depth,b*.73),face,STONE,tone*.88);
                box(v(a*.078,h+depth,0),v(a*.862,.86,b*.79),STONE,tone);
            }
            if(close||h>25){
                float y=0;
                for(;y<h-1;y+=(tenement?6.56:8.38)){
                    if(y<1)continue;
                    box(v(0,y+.28,0),v(a+.64,.463,b+.62),RENDERED,tone*.915);
                    if(!close&&n%2)break;
                }
                if(n==3){
                    for(int k=0;k<3;k++){
                        V corner=v(.5*a,h*.52,(k-1)*.33*b);
                        box(corner,v(.73,h*1.11,1.77),RENDERED,tone);
                        box(corner-X*a,v(1.13,h*1.067,1.61),RENDERED,tone*.764);
                    }
                }
                box(v(0,h,0),v(a+.69,.93,b+.61),STONE,tone*.97);
                box(v(0,h+.527,0),v(a+.89,.18,b+.84),RENDERED,tone*1.119);
                if(h<37||n==1){
                    for(int i=0;i<4;i++){
                        V p=v(a*g.sym(.369),h+.656,b*g.sym(.313));
                        float w=g.f(.88,4.21),d=g.f(1.21,5.12),up=g.f(.661,3.06);
                        four(p+Y*.5*up,v(w,up,d),RENDERED,STEEL,tone*.749);
                        if(close){
                            box(p+Y*(up+.14),v(w*.87,.31,d*.87),STEEL);
                            box(p+Y*(up+.307),v(w*.73,.057,d*.66),DARK);
                        }
                    }
                    V apex=v(-a*.388,h+.46,b*.277);
                    if(g.i(5)==0){
                        rod(apex,apex+Y*12,.11,STEEL,5,.053);
                        box(apex+Y*12,v(1.73,.075,.051),STEEL);
                        box(apex+Y*11.6,v(1.13,.072,.052),STEEL);
                    }
                }
            }
            if(fabsf(base.z)<285)rooftops(base,a,b,h,seed,close,tenement,tone);
            if(!close)return;
            for(float s:{-1.f,1.f}){
                for(V axis:{Z,X}){
                    float span=axis.x?a:b,wide=axis.x?b:a;
                    V right=cross(axis,Y);
                    V p=axis*(s*span*.5);
                    for(V d:{right,-right}){
                        V c=p+d*(.5*wide-.26);
                        box(c+Y*.5*h,v(1.15,h+1,.94),STONE,tone*.861);
                    }
                    V edge=p+axis*s*.3f;
                    bar(edge-right*.5*wide+Y*4.23,edge+right*.5*wide+Y*4.23,.57,2.38,STONE,tone*.922);
                    int shops=std::max(1,int(wide/5));
                    float step=(wide-1.26)/shops;
                    for(int j=0;j<shops;j++){
                        V e=edge+right*step*(j+.5f-shops*.5f);
                        V top=Y*g.f(2.97,3.7);
                        bar(e-right*(.45*step)+top*.5,e+right*(.45*step)+top*.5,top.y,.596,STEEL,.63);
                        bar(e-right*(.413*step)+top*.5+axis*s*.216,e+right*(.413*step)+top*.5+axis*s*.216,top.y*.91,.258,GLASS);
                        if(g.i(3)==1){
                            V c=e+Y*3.56+axis*s*.815;
                            bar(c-right*(.478*step),c+right*(.478*step),.19,2.1,g.i(2)?OXIDE:DARK);
                        }
                    }
                    if(n!=1){
                        V fl=edge-axis*s*.17;
                        for(int j=0;j<4;j++){
                            V o=fl+right*wide*(j-1.5)*.211+Y*6.414;
                            box(o,v(.418,3.36,.415),RENDERED,tone);
                        }
                    }
                }
                if(h>12){
                    for(int j=0;j<4;j++){
                        V p=v(-a*.341+g.sym(.219*a),7+j*3.28,b*.5*s);
                        if(p.y+2>h)break;
                        box(p+Z*.366*s,v(.927,.674,.824),STEEL,.848);
                        box(p+Z*.778*s,v(.75,.573,.094),DARK);
                    }
                }
            }
        });
    }
    // Fan decks are sunk into a short raised plinth. At aerial scale the
    // recess and its dark grill read more clearly than individual fins.
    void condenser(V p,int id,float tone){
        box(p+Y*.177,v(6.36,.386,2.94),STONE,tone*.714);
        box(p+Y*1.07,v(6.09,1.488,2.676),STEEL,tone);
        box(p+Y*1.812,v(6.241,.131,2.764),RENDERED,tone);
        for(int i:{-1,0,1}){
            V q=p+v(i*1.989f,1.871,0);
            rod(q,q+Y*.112,.871,DARK,12,.827);
            for(int k=-2;k<=2;k++){
                float w=.839-.052*k*k;
                V b=q+v(.257*k,.124,0);
                bar(b-Z*w,b+Z*w,.052,.073,STEEL,.763);
            }
            box(q+v(0,-.792,1.343),v(1.789,.81,.06),DARK);
            for(int k=-1;k<=1;k++)box(q+v(0,-.747+.22*k,1.413),v(1.704,.068,.113),STEEL,.829);
        }
        for(int i:{-1,1}){
            V q=p+v(i*.391,.96,-1.072);
            bar(q,q-Z*1.337,.237,.24,DARK);
            bar(q-Z*1.33,q-Z*1.33-Y*.99,.247,.247,id%3?STEEL:OXIDE,.819,X);
        }
    }
    void district(){
        Rng city(434509);
        // Low, mixed-use blocks on the mainland. The inlet between them and
        // the arcology is spanned by the bridge. Leave a straight viaduct
        // approach and the two street canyons that cross at the Scarab.
        for(float k:{-1.f,1.f}){
            for(int row=0;row<19;row++){
                float start=-1171;
                float pitch=118;
                for(int col=0;col<20;col++){
                    float x=start+pitch*col;
                    float z=k*(436+141*row);
                    if(k>0&&fabs(z-1261)<110)continue;
                    V lot=v(x,0,z);
                    box(lot,v(111,.68,125),STONE);
                    for(int j=0;j<4;j++){
                        V p=lot+v(j<2?-26:26,0,j%2?31:-31)+city.box(v(3,0,3));
                        float h=city.f(7,34);
                        if(city.i(5)==1)h*=city.f(1.37,3.3);
                        // A vacant plot still consumes the same seed draws. Reserving
                        // the grain terminal must never move the rest of the skyline.
                        size_t first=verts.size();
                        if(row<3&&col%4==1&&j==3&&city.i(2))needle(p,h+city.f(27,63),49,city.i(473));
                        else rooftop(p,city.f(32,44),city.f(31,42),h,city.i(42317),false);
                        if(fabs(p.x+1111)<51&&fabs(fabs(p.z)-401)<51)verts.resize(first);
                    }
                }
            }
            for(int row=0;row<3;row++){
                for(int ix=0;ix<31;ix++){
                    float x=-1196.f+ix*78;
                    float z=k*(123.f+row*87.f);
                    if(x<-1001&&fabs(z)>155)continue;
                    if((x>245&&x<327)||(x> -157&&x<212))continue;
                    if(x< -805&&row==0)continue;
                    V lot=v(x,0,z);
                    box(lot,v(69,.59,79),STONE);
                    for(int j=0;j<4;j++){
                        V p=lot+v(j<2?-16:16,0,j%2?18:-18)+city.box(v(.38,0,1));
                        float h=city.f(10,32);
                        if(row==2&&city.i(3)==1)h*=1.67;
                        size_t first=verts.size();
                        if(city.i(9))rooftop(p,city.f(21,30),city.f(22,29),h,city.i(31791),false);
                        bool depot=k>0&&p.x< -658&&p.z<182;
                        bool exchange=k<0&&fabs(p.x+739)<59&&fabs(p.z+217)<59;
                        bool square=fabs(p.z)<181&&fabs(p.x)<236;
                        if(depot||exchange||square)verts.resize(first);
                    }
                }
            }
            // Service road on each side of the slip. A water tower, fuel
            // depot and the split office block mark the entrance to town.
            for(int j=0;j<5;j++){
                V p=v(-912+k*92+j*32,0,k*136);
                float h=15+j*1.51;
                group({p,ID},[&]{
                    float coat=.739+.063*j;
                    four(Y*h*.5,v(28.19,h,46),j%3?BANDGLASS:OFFICE,STONE,coat);
                    box(Y*h,v(29,.974,47),STONE,coat);
                    rooftops(p,28.19,46,h,3172+j+int(k)*253,true,false,coat);
                    condenser(v(-6.52,h+.49,-2.68),j+2,coat);
                });
            }
        }
        group({v(-739,0,-217),ry(.38)},[&](){
            four(Y*47,{61,94,53},OFFICE);
            four(v(15,124,0),{38,77,45},OFFICE);
            bar(v(-29,18,27),v(16,167,27),12,5,STONE,.94,X);
            bar(v(-29,18,-27),v(16,167,-27),12,5,STONE,.94,X);
            box(v(32,106,0),{6,127,59},RENDERED);
            bar(v(14,164,0),v(36,172,0),6,56,RENDERED);
            number(v(-13,119,0),Z*37,-Y*10,6,NOTICE);
        });
    }
    void corniche(){
        Rng city(54311);
        for(float k:{-1.f,1.f}){
            for(int ix=0;ix<30;ix++){
                float x=-1019+ix*63;
                if(x>-225&&x<248)continue;
                float z=k*(64+city.sym(2));
                for(int j=0;j<2;j++){
                    float h=city.f(9,26)+(ix%7==1&&j==0?21.f:0.f);
                    V p=v(x+(2*j-1)*14,0,z);
                    size_t first=verts.size();
                    rooftop(p,city.f(19,26),city.f(21.33,27.4),h,city.i(4721),true);
                    if(p.x< -824)verts.resize(first); // container stacks west of town
                }
            }
            for(int n=0;n<2;n++)for(int i=0;i<7;i++){
                float x=-195+66*i;
                V p=v(x,0,k*(189+n*91));
                float h=city.f(16,68);
                rooftop(p,city.f(39,54),city.f(34,46),h,city.i(19500),true);
            }
            for(int i=0;i<8;i++){
                V p=v(-1056.f+i*29.f,0,k*(64+city.f(0,7)));
                box(p-Y*1.66,v(24,5,29),RENDERED);
                for(int j=0;j<5;j++)for(int n=0;n<4;n++){
                    float row=1+city.i(3);
                    int m[]={OXIDE,STEEL,DARK,STRIPE,RENDERED};
                    for(int y=0;y<row;y++)
                        box(p+v(j*3.1f-6.f,2.21+y*2.66,n*7.f-10),v(2.54,2.62,6.23),m[city.i(5)],city.f(.416,.86));
                }
            }
        }
        // Dense blocks flanking the plaza open into a gap just large enough
        // for the left Pelican to come down across a waterfront courtyard.
        rooftop(v(-182,0,59),31,29,25,1529,true);
        rooftop(v(-142,0,-129),43,46,33,8874,true);
        rooftop(v(-81,0,-131),58,51,27,718,true);
        rooftop(v(-128,0,161),31,34,13,1291,true);
        rooftop(v(12,0,137),31,28,21,2419,true);
        rooftop(v(179,0,74),47,46,32,391,true);
        rooftop(v(119,0,-48),56,44,22,337,true);
    }

