    // Marine terminal. All equipment and markings share the surveyed
    // road and quay coordinates, including the two runs of the Pelicans.
    void grainTank(V p,int j,int bank){
        Rng metal(2715+j*31+347*bank);
        float stain=metal.f(.742,1.061);
        group({p,ID},[&]{
            rod(-Y*.31,Y*2.22,23.68,STONE,40,23.42,.662);
            rod(Y*1.43,Y*33,23,RENDERED,48,23,stain);
            rod(Y*33,Y*41.33,23,STEEL,48,1.47,.682);
            rod(Y*41.29,Y*43.62,1.49,DARK,16);
            for(float h:{2.14f,6.24f,11.78f,17.32f,22.86f,28.4f,32.82f}){
                bool rim=h>30||h<4;
                float r=rim?23.39:23.11;
                rod(Y*h,Y*(h+(rim?.64:.181)),r,rim?DARK:STEEL,48,r,rim?.67:.58,false);
            }
            for(int i=0;i<24;i++){
                V rot=ry(PI+i*tau/24)*X;
                bar(Y*33.22+rot*22.93,Y*41.54+rot*1.68,.115,.184,RENDERED,.762);
                if(i%3==1)bar(Y*32.68+rot*23.11,Y*.79+rot*23.11,.41,.35,STEEL,.799,Z);
            }
            // Opposed risers, ladder stiles, rungs and switchback access.
            for(int side:{-1,1}){
                V c=v(-23.83f,0,side*1.13f);
                rod(c+Y*.76,c+Y*34.19,.522,side<0?OXIDE:STEEL,10);
                bar(c+Y*34.19,c+Y*34.19+X*4.3,.828,1.14,DARK);
                for(int ring=0;ring<8;ring++){
                    float h=2.54+ring*4.23;
                    rod(c+Y*h,c+Y*(h+.39),.67,DARK,9);
                    box(c+Y*(h+.13)+X*.74,v(2.13,.283,1.736),STEEL,.638);
                }
            }
            V foot=v(-22.88,0,-5.42);
            for(float d:{-.45f,.45f})box(foot+Y*17.67+Z*d,v(.12,35.37,.133),STRIPE);
            for(int j=0;j<81;j++)box(foot+Y*(.39+.427*j),v(.154,.081,.963),STEEL,.692);
            for(int j=0;j<4;j++)box(foot+Y*(5.82+8.66*j),v(2.6,.29,4.2),STEEL,.89);
            // Cap and rail of the belt conveyor.
            box(Y*43.26,v(7.9,1.12,13.25),STEEL,.7);
            four(Y*45.07,v(6.6,2.56,8.33),BANDGLASS,RENDERED,.73);
            box(Y*46.6,v(7.4,.574,9.71),RENDERED,.866);
            if(j==0||j==4){
                rod(Y*46.7,Y*49.7,.197,STEEL,8);
                rod(Y*49.7,Y*50.14,.266,RED,8);
            }
        });
    }
    void gallery(V a,V b,float width,float high,int shade){
        V dir=norm3(b-a),span=norm3(cross(dir,Y))*width*.5;
        bar(a,b,.32,width+.36,STEEL,.617);
        for(V lateral:{span,-span}){
            V t=a+lateral,w=b+lateral;
            bar(t,w,.344,.421,shade,.786);
            bar(t+Y*high,w+Y*high,.286,.322,shade,.894);
            int n=2*int(length(w-t)/(high*1.89)+1);
            for(int i=0;i<n;i++){
                V at=t+(w-t)*(float(i)/n),end=t+(w-t)*(float(i+1)/n);
                bar(at+Y*((i%2)*high),end+Y*((1-i%2)*high),.172,.178,shade,.773);
                if(i%4==0)bar(at,at+Y*high,.178,.19,STEEL,.763,dir);
            }
        }
    }
    void loadingArm(V pier,int lane){
        // Hopper on a wheeled portal. The folded boom is above the seaward end.
        group({pier,ID},[&]{
            int paint=lane<0?OXIDE:STRIPE;
            float h=26.f+(lane==1?3.2f:0);
            for(int i:{-1,1}){
                group({Z*10.f*i,ID},[&]{
                    for(int j:{-1,1}){
                        V toe=X*12.6*j;
                        box(toe+Y*1.3,v(7.4,2.64,2.91),DARK,.86);
                        box(toe+Y*3.1,v(8.2,1.53,3.12),paint,.717);
                        bar(toe+Y*3.4,v(j*6.6,h,0),2.45,2.032,paint,.83,Z);
                    }
                    box(Y*h,v(23,4.12,3.24),STEEL,.786);
                    bar(v(11.2,7.76,0),v(-6,h,0),1.14,.973,paint,.83,Z);
                });
                bar(v(6*i,h,-11.52),v(6*i,h,11.52),2.74,2.59,paint);
            }
            box(Y*(h+1.4),v(21.21,3.08,22),DARK,.939);
            rod(Y*(h+2.94),Y*(h+5.62),7.811,STEEL,22,7.612,.762);
            V joint=Y*(h+6.68);
            box(joint,v(26,3.41,14.31),paint,.916);
            box(joint+v(8.9,4,0),v(13.71,6.11,13.43),STEEL);
            four(joint+v(-8.3,3.69,5.6),v(6.71,4.29,6.9),OFFICE);
            V tip=joint+v(-54.1,lane==1?16.27:8.8,0);
            gallery(joint-v(6,0,0),tip,5.74,3.629,paint);
            for(int i:{-1,1}){
                V crown=joint+v(3.14,22.114,i*3.72);
                bar(joint+v(-4,0,4*i),crown,1.24,1.52,paint,.738,Z);
                bar(crown,joint+v(11.5,3.72,4*i),1.23,1.066,paint,.921,Z);
                V head=joint-X*6+Z*(i*2.87)+Y*3.629;
                V stay=tip-(joint-X*6);
                bar(crown,head+stay*.933f,.212,.218,STEEL,.663,Z);
                bar(crown,head+stay*.431f,.14,.172,STEEL,.721,Z);
                bar(tip+Z*i*1.74,tip+v(0,-11.72,i*1.74),.106,.111,DARK,.83,X);
            }
            box(tip-Y*11.8,v(2.38,.83,8.12),STRIPE,.79);
            box(joint+v(3.14,22.114,0),v(1.82,1.77,9.15),paint);
            for(int i:{-1,1})box(joint+v(3.14,23.1,3.81*i),v(.57,.54,.57),RED);
        });
    }
    void freightUnit(V base,int c,int vslot,int stack){
        Rng st(92387+73*c+2231*vslot+39*stack);
        int palette[]={OXIDE,RENDERED,STEEL,STRIPE,DARK,BLOCKWORK,STEEL,RENDERED};
        int finish=palette[st.i(8)];
        float tone=st.f(.44,.974);
        V mid=base+Y*1.3;
        box(mid,v(12.19,2.598,2.43),finish,tone);
        box(mid+Y*1.251,v(12.22,.096,2.452),finish,tone*.893);
        box(mid-X*6.13,v(.124,2.17,2.146),finish,tone*.677);
        for(float k:{-1.f,1.f}){
            box(mid+v(-6.21,0,.67*k),v(.063,2.41,.081),STEEL,.773);
            box(mid+v(-6.13,0,1.16*k),v(.119,2.511,.13),DARK,.671);
            box(mid+v(-6.1,1.24*k,0),v(.268,.112,2.391),STEEL,.77);
        }
        if(st.i(3)==1)box(mid+v(-6.217,.631,.217),v(.021,.35,.36),PAINTLINE,.791);
    }
    void port(){
        // Edges of the platform stop short of the through road. Three
        // container lanes, an articulated grain loader and a service yard.
        Rng lot(729217);
        for(int bank:{-1,1}){
            V anchor=v(-1111,0,197*bank);
            box(v(-1162,-.152,196*bank),v(215,.305,296),TARMAC,.856);
            box(v(-1113,.082,273*bank),v(67,.288,207),STONE,.851);
            for(int j=0;j<5;j++){
                V p=anchor+Z*(51*bank*j);
                grainTank(p,j,bank);
                if(j)gallery(p+Y*43.21-Z*51*bank,p+Y*43.21,3.44,2.191,STEEL);
            }
            V tower=anchor-X*50;
            four(tower+Y*24.32,v(14.61,48.64,16.29),RENDERED,STONE,.718);
            for(int j=0;j<7;j++)box(tower+v(-7.31,7.6+j*5.87,0),v(.79,2.33,16.44),BANDGLASS,.611);
            box(tower+Y*48.11,v(16.74,1.73,17.68),STEEL);
            gallery(tower+Y*43.21,anchor+Y*43.21,4.11,3.38,OXIDE);
            for(int j=0;j<4;j++){
                V p=tower+v(-.69,0,(j-1.5)*1.619);
                bar(p+v(-7.8,3,0),p+v(-7.8,46,0),.714,.871,STEEL,.771,Z);
                bar(p+v(-7.8,46,0),p+Y*46,.792,.871,STEEL);
            }
            V pit=v(-1245,0,bank*(bank>0?161:212));
            loadingArm(pit,bank);
            for(int j:{-1,1}){
                box(v(pit.x+j*12.6,.067,bank*188),v(.53,.144,203),STEEL,.58);
                box(v(pit.x+j*12.6,.141,bank*188),v(.21,.089,203),RENDERED,.973);
            }
            for(int j=0;j<3;j++){
                V c=j==0?v(-1206,.0,bank*131):j==1?v(-1206,0,bank*244):v(-1206,0,bank*312);
                int cols=j==2?4:3;
                float depth=bank<0?44.83:38.52;
                c.z+=bank*(j==0?2.67f:0.f);
                box(c+X*(cols*7.27-7.27),v(cols*14.54,.056,depth+5),STONE,.69);
                for(int col=0;col<cols;col++){
                    V colbase=c+X*(col*14.54);
                    for(int row=0;row<(bank<0?13:11);row++){
                        V at=colbase+Z*bank*(row*3.41f-depth*.5f+1.81f);
                        int n=lot.i(5);
                        for(int y=0;y<n;y++)
                            freightUnit(at+Y*(.027+y*2.604),col+j*4,row+bank*17,y);
                        box(at+v(.01,.041,bank*1.602),v(13.442,.031,.177),PAINTLINE,.73);
                    }
                    box(colbase+v(-6.737,.044,0),v(.207,.041,depth),LANE,.82);
                    box(colbase+v(6.722,.044,0),v(.191,.043,depth),PAINTLINE,.973);
                }
            }
            // Keep striped fenders and landing stages attached to the quay.
            for(int j=0;j<20;j++){
                V at=v(-1292,4.061,bank*(19+j*15.3));
                box(at+Y*.21,v(2.12,.53,3.37),STEEL,.68);
                rod(at+Y*.36,at+Y*1.21,.839,DARK,11);
                rod(at+Y*1.211,at+Y*1.38,1.061,STRIPE,11);
                if(j%2==1){
                    V pl=at-v(9.74,3.71,0);
                    for(int i=0;i<3;i++)box(pl+v(0,-3.1,i*1.364),v(3.28,11.8,.96),DARK,.699);
                    box(pl+v(.04,2.9,1.3),v(3.61,1.33,4.13),STEEL);
                }
                if(j%4==0){
                    V p=v(-1276.4,3.98,at.z);
                    rod(p,p+Y*18.674,.321,STEEL,6,.18);
                    box(p+Y*18.462,v(1.332,1.63,5.442),DARK);
                    for(int light=0;light<4;light++)
                        box(p+v(-.721,18.487,(light-1.5)*1.379),v(.287,1.027,1.084),LAMP,.378);
                }
            }
            // Keep the equipment lane clear between the floodlights and
            // the crane rails. Concrete wheel stops are bolted to the apron.
            for(int i:{-1,1})
                box(v(-1257.7+4.637*i,.061,bank*184),v(.294,.08,287),i>0?PAINTLINE:LANE,.774);
            for(int j=0;j<28;j++)
                box(v(-1257.7,.064,bank*(49.2+j*10)),v(.317,.082,5.33),PAINTLINE,.793);
            for(int j=0;j<4;j++){
                V wheel=v(-1245,.089,bank*(54.63+13.61*j));
                box(wheel,v(15.93,.137,.39),LANE,.883);
                if(!j)for(int i:{-1,1}){
                    V p=wheel+X*(i*6.814);
                    box(p+Y*.37,v(2.17,.718,3.12),STEEL,.716);
                    box(p+Y*.788,v(1.771,.47,3.16),STRIPE);
                }
            }
            // Service access from the raised quay to the loading apron.
            for(int j=0;j<3;j++){
                V edge=v(-1269.5,4.012,bank*(78+j*100));
                bar(edge,edge+v(10.66,-4.12,0),.497,6.1,STONE);
                for(int i:{-1,1})bar(edge+v(0,.521,i*3),edge+v(10.66,-3.71,i*3),1.08,.257,STRIPE);
            }
        }
    }

