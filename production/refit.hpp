#pragma once
#include "homefleet.hpp"
// Removable equipment and light wells. Coordinates share the head, collar,
// hangar sill and belly planes of the primary casting in marathon.inc.
struct Refit : HomeFleet {
    using HomeFleet::HomeFleet;
    void mount(V seat,Basis rot,bool helix){
        group({seat,rot.scale(W*(helix?.53f:1.f))},[&]{
            int n=lod?8:16;
            rod(-Y*4,Y*1.9,13.5,DARK,n,12);
            rod(Y*1.92,Y*3.87,11.79,BLACK,n,10.7);
            beam({{-11,9,0,7,16,.4},{-5,10,0,13,21,.42},
                  {7,9,0,11,19,.47},{10,8,0,8,13,.29}},STEEL);
            for(int k:{-1,1}){
                slab(v(-.7,10.5,k*8),{17,9,7},PLATE,.24);
                V a=v(6,10,4.91*k),d=norm3(v(1,.171,0));
                rod(a,a+d*11,2,DARK,n,1.65);
                rod(a+d*10,a+d*25,1.29,STEEL,n,1.08);
                rod(a+d*22,a+d*26,1.63,DARK,n,1.51,.77,false);
                rod(a+d*26,a+d*26.1,1.51,STEEL,n,1,1,false);
                if(!lod){
                    rod(a+d*26.1,a+d*24,.99,BLACK,n,.89);
                    box(v(-1,15.66,k*8.2),{8,.31,2},DARK);
                }
            }
            if(!lod){
                slab({-2,16,0},{6,3.2,8},STEEL,.39);
                box({1.17,16,0},{.42,1.6,5},GLASS);
                box({1.38,16,0},{.21,.46,2},BLUE,.43);
            }
        });
    }
    void hangar(float k){
        // Large flight deck opening, lit apron, pressure shutters and two
        // deep truck lanes behind the split in the armour. Four ship lengths
        // of distance later, the repeating deck interval is still resolvable.
        box(v(-146,14,115.4*k),{232,63,3.1},DARK,.42);
        box(v(-137,13,118*k),{202,55,4},BLACK,.42);
        for(int h:{-1,1}){
            box(v(-135,14+28*h,123*k),{215,6,18},STEEL,.64);
            box(v(-135,14+26*h,132*k),{205,3,3},DARK,.74);
            box(v(-135,14+24*h,129*k),{189,1.4,1.4},BLUE,.139);
            for(int i=0;i<7;i++){
                V p=v(-221+27*i,13+28*h,133*k);
                slab(p,{25,7,6},PLATE,.23,.83);
                box(p+Z*3.1*k,{14,2.7,.71},BLACK,.66);
                box(p+v(0,-.7*h,3.51*k),{8,.78,.27},i%3?BLUE:AMBER,.48);
                if(lod)continue;
                for(int j:{-1,1}){
                    bar(p+v(10*j,1,0),p+v(11*j,-11*h,-6*k),2.1,1.8,STEEL);
                    box(p+v(9*j,.7,3.7*k),{.6,2.49,.41},LIGHT);
                }
            }
        }
        for(int j=0;j<7;j++){
            float x=-218+27*j;
            V p=v(x,14,120*k);
            if(j<2||j>4){
                box(p,{26,43,3},STEEL,.57);
                for(int l=0;l<8;l++)box(p+v(0,l*5.1-18,2*k),{24,4.78,2},PLATE,.48);
                bar(p+v(-11,-19,5*k),p+v(11,19,5*k),2.6,5.3,DARK);
                bar(p+v(-11,-19,5.6*k),p+v(11,19,5.6*k),1.4,2.9,STEEL);
            }else{
                box(p+v(0,-19,5*k),{28,5,12},BLACK);
                box(p+v(0,-16.4,8*k),{24,.41,9},STEEL,.54);
                for(int f=-2;f<=2;f++){
                    box(p+v(f*4,-16.11,9*k),{.44,.09,6},f==2?LAMP:AMBER,.54);
                    if(!lod)box(p+v(f*4,14,1.47*k),{3.2,.42,.65},BLUE,.22);
                }
            }
            V side=p+v(-13.56,0,4.1*k);
            slab(side,{3,49,11},STEEL,.38,.73);
            for(int h:{-1,1}){
                box(side+v(0,16*h,6*k),{1.2,4,1.31},AMBER,.43);
                if(!lod)box(side+v(0,13*h,5.7*k),{4,.74,1.7},LIGHT,.51);
            }
        }
        for(int j=0;j<26;j++){
            float x=-235+j*7.5;
            V v0=v(x,-9,134*k);
            box(v0,{.81,5,.96},DARK);
            if(!lod&&j%2)box(v0+Y*2.73,{.89,.75,.93},BLUE,.39);
        }
        // Densely serviced cargo deck forward of the hangar.
        for(int j=0;j<4;j++){
            V a=v(26+23*j,10,122*k);
            slab(a,{21,33,11},DARK,.19);
            box(a+Z*5.64*k,{19,18,1},BLACK);
            for(int l=-3;l<=3;l++)box(a+v(2.37*l,1,6.7*k),{1.79,16,1.36},STEEL,.83);
            box(a+v(0,12,6.1*k),{16,2,.66},GLASS);
            box(a+v(2,12,6.74*k),{11,.63,.79},j%3?BLUE:AMBER,.31);
        }
        if(!lod){
            yard(v(-8,9,k*131),Y*41,X*12*k,42,.88);
            yard(v(-247,19,k*132),Y*33,X*16*k,29,.86);
        }
    }
    void head(float k){
        // Long-axis sensors, navigation and deflector illumination.
        box(v(574,59,27*k),{8,82,13},STEEL,.61);
        box(v(579,62,25*k),{3,57,9},BLACK);
        for(int i=0;i<12;i++){
            V p=v(580,40+i*4.07,25*k);
            box(p,{2.6,2.91,7},STEEL,.63);
            if(i%5==3)box(p+X*1.4,{.43,.92,5.01},AMBER,.46);
        }
        bar(v(494,0,64*k),v(530,0,64*k),4,4,BLACK);
        box(v(541,4,41*k),{17,18,6},STEEL);
        rod(v(541,4,41*k),v(567,6,41*k),2.27,DARK,9,1.21);
        bar(v(544,4,42*k),v(562,19,45*k),2.1,2.1,PLATE);
        box(v(549,6,17*k),{13,9,31},DARK);
        rod(v(554,6,17*k),v(557,6,17*k),3.91,STEEL,12);
        rod(v(557,6,17*k),v(558,6,17*k),2.6,AMBER,12,2.3,.42);
        for(float x:{407,427,462,486,535,560}){
            V a=v(x,120.5,27*k);
            slab(a,{12,6,12},DARK,.22);
            box(a+v(6.1,1,0),{1,2,7},x==535?AMBER:GLASS,.37);
        }
        race(k,80,{489,108},{548,108},1.17,-.132,56);
        race(k,80,{545,106},{545,58},.81,-.132,56);
        race(k,80,{495,54.8},{552,54.8},1,-.132,56);
        race(k,77,{485,28},{543,28},1,.016,46,AMBER);
        race(k,77,{500,19},{500,47},.92,.016,46);
        race(k,94,{407,28},{449,28},.91,.114,31);
        race(k,95,{411,43},{454,43},1.23,-.146,53);
        race(k,95,{438,112},{438,77},1,-.146,53);
        race(k,98,{467,45},{467,103},1.13,-.112,53);
        louver(k,93.4,{431,11,0},2.44,6,16,.8);
        box(v(446,61,94*k),{15,32,5},BLACK);
        box(v(446,58,96.64*k),{11,24,1},STEEL,.65);
        for(int j=0;j<4;j++)
            box(v(431+j*3.68,94,92*k),{1.7,5,1.3},j==1?BLUE:BLACK,.59);
        box(v(395,41,92*k),{9,117,13},BLACK);
        for(int i=0;i<12;i++){
            V c=v(395,5+i*8,99*k);
            box(c,{7.9,6.9,5.1},i%3?STEEL:DARK,.58);
            if(i%4==0)box(c+Z*2.74*k,{6,.81,.58},AMBER,.74);
        }
        if(lod)return;
        strip(k,80,{521,111},{521,56},.59,DARK,.92,.47,-.132,56);
        for(int i=0;i<3;i++){
            float x=511+i*2.33;
            for(int j=0;j<3;j++){
                float y=38+j*34;
                strip(k,j?80:77,{x,y},{x,y+5.12f},.72,j==1?STEEL:BLUE,.19,.51,j?-.132:.016,j?56:46);
            }
        }
        windows(v(526,30,77.67*k),X*2.46,Y*2.3,13,1,.58);
        yard(v(519,1,k*75),X*33,Y*10*k,31,.57);
        yard(v(396,57,k*99),Y*49,X*6.2*k,25,.73);
    }
    void flanks(float k){
        // Large unbroken plates against fine seams and ladders of navigation lights.
        race(k,127,{255,143},{255,32},1.17,-.202,43);
        race(k,127,{263,44},{311,44},1,-.202,43);
        race(k,118,{326,100},{327,53},.95,-.24,46);
        race(k,118,{341,50},{381,50},1.54,-.24,46);
        race(k,115,{325,35},{384,35},1.66,.12,-13);
        race(k,115,{326,34},{326,-49},.91,.12,-13);
        race(k,115,{347,-58},{393,-58},1.45,.12,-13);
        race(k,115,{350,-65},{394,-65},.71,.12,-13);
        race(k,115,{387,-15},{387,-85},.96,.12,-13);
        race(k,126,{224,-25},{261,12},1.53,.097,3);
        race(k,126,{261,-62},{261,-19},.89,.097,3);
        race(k,129,{211,36},{211,110},1.31,-.192,35);
        for(int j=0;j<3;j++){
            float x=276+j*2.89;
            strip(k,127,{x,109},{x,116},.88,BLUE,.223,.51,-.202,43);
            strip(k,115,{x+84,9},{x+84,19},.94,BLUE,.33,.71,.12,-13);
        }
        // Command gallery set back behind the lightly chamfered rails.
        box(v(160,98,127.84*k),{79,16,4},BLACK);
        box(v(160,98,130*k),{76,9,.56},GLASS);
        windows(v(160,98,k*130.54),X*2.41,Y*3.13,31,2,.89);
        for(int j:{-1,1}){
            box(v(160,98+7*j,k*131.2),{81,2,6},STEEL);
            box(v(160+45*j,29,k*130.1),{1.2,93,2.03},DARK);
            box(v(160+45*j,68,k*131),{.67,16,.73},BLUE,.328);
            for(int i=0;i<3;i++){
                V c=v(160+39*j,54+i*3,k*130.21);
                box(c,{6,1.51,1},DARK,.48);
                box(c+Z*.63*k,{3.82,.57,.36},AMBER,.38);
            }
        }
        for(int j=-3;j<=3;j++)slab(v(160+j*11,98,131.14*k),{1.21,14,4.7},DARK,.26);
        box(v(161,-17,130.4*k),{83,4,1},OXIDE,.72);
        for(int j=0;j<8;j++)box(v(193-j*2.74,-17,131*k),{1.79,4,.32},j%3?DARK:STRIPE,.7,rz(-.31));
        if(!lod){
            for(int j=-1;j<=1;j++){
                box(v(160+43*j,72,130.2*k),{6,.64,.61},STEEL,.71);
                box(v(160+43*j,45,130.4*k),{5,.61,.81},DARK,.71);
            }
            for(int j:{-1,1})for(int i=0;i<17;i++){
                V p=v(160+43.12*j,-11+i*5.24,130.42*k);
                box(p,{1.27,.53,1.27},i%6?STEEL:DARK,.87);
            }
            for(int j=0;j<3;j++)strip(k,130,{119,1.53f*j+7},{133,1.53f*j+7},.61,STEEL,.88,.53);
            windows(v(364,-62,109.7*k),X*2.75,Y*3,13,1,.77);
        }
        for(int i=0;i<6;i++){
            float w[]={130,131,132,131,129,125};
            float x[]={-270,-152,-77,29,92,116};
            float slope[]={-.359f,-.36f,-.35f,-.37f,-.37f,-.19f};
            float cx=x[i],t=i>=3?i==5?36:44:50;
            float limit=i==0?94:i==1?57:i==2?54:i==3?53:i==4?5:27;
            float b=54.8;
            race(k,w[i],{cx,b},{cx+limit,b},1.41,slope[i],t);
            race(k,w[i],{cx,b},{cx,113},1.02,slope[i],t);
        }
        race(k,131,{-269,-26},{-121,-26},1.29,.208,-21);
        race(k,131,{-204,-30},{-204,-53},.83,.208,-21);
        race(k,129,{-102,-27},{-35,-27},.97,.139,-18);
        race(k,126,{-18,-25},{86,-25},1.02,.2,-19);
        race(k,126,{79,-92},{79,-31},1.05,.2,-19);
        race(k,126,{16,-115},{16,-67},1,.2,-19);
        race(k,126,{16,-67},{29,-59},1,.2,-19);
        race(k,126,{29,-59},{29,-23},1,.2,-19);
        race(k,78,{187,-122},{304,-122},1.17,.12,-114,AMBER);
        race(k,75,{123,-112},{133,-162},1.05,.17,-104);
        // Mechanical lockers at the edges of the spall liners.
        louver(k,127,{50,-49,0},3.3,6,34,1.27);
        louver(k,124,{231,72,0},2.18,8,21,1.1);
        for(int i=0;i<5;i++){
            V p=v(-260+31*i,-65,93*k);
            slab(p,{24,10,9},STEEL,.21,.79);
            louver(k,98,p,2.7,6,5,.68);
        }
        if(lod)return;
        for(int j=0;j<2;j++)for(int i=0;i<3;i++){
            float x=368-j*83;
            float y=-45+j*18+i*2.91;
            strip(k,j?126:115,{x-14,y},{x-1,y},1.12,i==1?BLUE:DARK,.24,.67,j?.097:.12,j?3:-13);
        }
        for(int i=0;i<7;i++){
            float x=-273+i*23.5;
            strip(k,131,{x,-48},{x+15,-48},.83,i==2?BLUE:STEEL,.41,.61,.208,-21);
        }
        for(int i=0;i<18;i++){
            V p=v(358+2*i,40,118.1*k);
            box(p,{1.77,5,2},STEEL,.51);
            box(p+Z*1.19*k,{1.2,.89,.39},i%2?BLUE:AMBER,.26);
        }
    }
    void tail(float k){
        race(k,141,{-381,151},{-381,69},1.3,-.263,64);
        race(k,141,{-376,119},{-309,119},.83,-.263,64);
        race(k,146.5,{-378,69},{-312,69},1,-.13,65);
        race(k,146.5,{-323,-23},{-323,-60},1,.056,-19);
        race(k,146.5,{-311,-23},{-373,-23},1,.056,-19);
        race(k,141,{-313,-124},{-313,-93},.91,.179,-74);
        race(k,141,{-375,-93},{-355,-130},.91,.179,-74);
        race(k,112,{-544,-67},{-535,-128},1.21,.5,-51);
        race(k,112,{-514,-67},{-492,-128},1.31,.5,-51);
        race(k,106,{-554,141},{-433,141},1.12,-.51,113);
        // Crossfeed bundles between the forward clamp and aft thrust structure.
        for(int j=-2;j<=2;j++){
            V a=v(-388,20+j*9,142*k);
            V b=a+v(82,0,-2*k);
            rod(a,b,3.92,j%3?STEEL:BLACK,8);
            if(lod)continue;
            for(int h=0;h<6;h++){
                V p=a+X*(7+h*12);
                rod(p,p+X*3,4.49,h==0?OXIDE:DARK);
            }
        }
        for(int j:{-1,1}){
            V a=v(-380,24+65*j,140*k);
            slab(a,v(43,48,10),DARK,.16);
            louver(k,145,a,4.74,6,34,1.45);
            box(a+v(-20,11,5.31*k),{2,9,2},AMBER,.59);
            slab(v(-408,19+91*j,85*k),{14,41,24},STEEL,.26);
            windows(v(-416,22+89*j,88*k),Z*3,Y*4,7,3);
            if(lod)continue;
            yard(v(-423,20+j*101,k*98),X*18,Y*22*k,46,.68);
            for(int i=0;i<5;i++){
                V p=v(-445+i*9.81,21+46*j,114*k);
                box(p,{8,28,5},STEEL,.83);
                box(p+v(1,5,2.91*k),{2,6,1},BLACK);
                if(i%3==0)box(p+v(1,5,3.6*k),{1.6,4,.63},BLUE,.38);
            }
        }
        for(int j=0;j<3;j++){
            float x=-341+3.54*j;
            strip(k,141,{x,154},{x,174},1.83,j?DARK:BLUE,.61,1.22,-.263,64);
            strip(k,112,{x-126,-94},{x-125,-121},1.66,j?DARK:STEEL,.81,1.09,.5,-51);
        }
        box(v(-286,16,134*k),{9,49,9},STEEL);
        box(v(-285,23,139*k),{3,16,2},BLUE,.33);
        box(v(-281,32,141*k),{3,6,4},AMBER,.48);
    }
    void ordnance(float k){
        // Three M66 mounts and six close defence positions per side.
        mount({-334,102,139*k},rx(k*PI*.5),false);
        mount({-212,83,118*k},rx(k*1.218),false);
        mount({345,68,113*k},rx(k*1.32),false);
        for(V p:{v(450,55,94*k),v(238,-52,122*k),v(-116,86,119*k),v(-217,-66,92*k)})
            mount(p,rx(k*PI*.5),true);
        mount({-345,-144,31*k},rx(PI),true);
        mount({160,146,38*k},ID,true);
        // Access and lighting along both sides of the vertical launch wells.
        for(int n=0;n<4;n++){
            V c=Deck::cruiser(n,k).p;
            for(float side:{-1.f,1.f}){
                V wall=c+Z*side*13.24-Y*6.33;
                box(wall,{70,15,2.9},STEEL,.78);
                box(wall+Y*7.81,{66,1.04,2.31},DARK,.81);
                box(wall+v(26,8.41,0),{6,.41,1.66},STRIPE);
                if(lod)continue;
                for(int j=-3;j<=3;j++)box(wall+v(j*10,8.77,0),{3,.63,.78},j%3?BLUE:AMBER,.42);
            }
            slab(c+v(36.57,-4,0),{2.8,12,26},DARK,.1);
            if(!lod)for(int i=0;i<6;i++)box(c+v(36.9,1.82,-10+i*4),{2.41,.57,2.02},i%2?STRIPE:BLACK,.79);
        }
        for(int j=0;j<11;j++){
            V x=v(314+7*j,116,37*k);
            slab(x,{6.7,8,23},DARK,.18,.78);
            box(x+Y*4.2,{5.7,.62,21},STEEL,.92);
            box(x+v(0,4.61,8*k),{2.71,.27,2},STRIPE,.71);
        }
        for(int j=0;j<13;j++){
            V x=v(-257+j*8,-103,53*k);
            box(x,{7.7,7,22},DARK);
            box(x-Y*3.6,{6,.55,19},STEEL,.89);
        }
    }
    void fit(){
        if(lod==2)return;
        for(float k:{-1.f,1.f}){
            hangar(k);
            head(k);
            flanks(k);
            tail(k);
            ordnance(k);
            V a=v(144,-169,24*k);
            for(int j=0;j<3;j++){
                V start=a+Y*(1.9*j);
                rod(start,start+X*(64-7*j),1.31,STEEL,7,.87);
                rod(start+X*61,start+X*(81-6*j),.46,DARK,6);
            }
            windows(v(146,-177,0),Z*2,Y*2.66,27,3,.75);
            windows(v(147,-148,65*k),X*2.37,Y*3,16,2,.72);
            box(v(281,-152,58*k),{8,9,9},STEEL);
            box(v(281,-157,58*k),{6,1,7},k>0?RED:JADE,.81);
            if(lod)continue;
            yard(v(134,-139,50*k),X*42,Z*11,37,.81);
            bar(v(60,166,k*18),v(136,165,k*19),2.5,1.43,STEEL);
        }
        for(int i=0;i<5;i++){
            V a=v(-28,-112,-41+i*20.5);
            rod(a+Y*9,a-Y*5,7.8,DARK,12);
            rod(a-Y*5,a-Y*5.5,6.9,STEEL,12,6.4);
        }
    }
};
