    // First deployment, seen from beneath the pressure well. The
    // interlock, chevron rails and charge paths all sit outside the
    // 66 m free bore used by the three successive flights.
    void wellLip(){
        // Fitted arcs leave real shadow gaps instead of drawing lines
        // on the mouth. Radii here are to the inside and outside faces.
        auto arc=[&](float a,float b,float ri,float ro,float y0,float y1,int material,float energy,int n=7){
            V before[4];
            for(int j=0;j<=n;j++){
                V u=ry(a+(b-a)*j/n)*X;
                V after[]={u*ri+Y*y0,u*ro+Y*y0,u*ro+Y*y1,u*ri+Y*y1};
                if(j==0)quad(after[3],after[2],after[1],after[0],material,energy);
                else for(int l=0;l<4;l++){
                    int k=(l+1)%4;
                    quad(before[l],before[k],after[k],after[l],material,energy);
                }
                if(j==n)quad(after[0],after[1],after[2],after[3],material,energy);
                for(int l=0;l<4;l++)before[l]=after[l];
            }
        };
        // Scalloped lip with a thin gas-discharge tube in a recessed
        // ceramic race. The heavier ribs mask the tube every six panels.
        arc(0,tau,71.93,74.13,-18.62,-14.11,GILL,.44,192);
        arc(0,tau,71.87,74.13,-20.43,-18.49,SKIN,.62,192);
        arc(0,tau,71.81,72.21,-20.5,-19.97,GILL,.63,192);
        arc(0,tau,74.1,74.43,-20.44,-19.21,VANE,.71,192);
        for(int i=0;i<48;i++){
            float mid=tau*i/48;
            bool rib=i%6==0;
            float L=mid-.063f,H=mid+.063f;
            arc(L,H,71.47,72.18,-20.73,-19.6,rib?GILL:COV,.64);
            arc(L,H,72.67,74.15,-20.78,-19.6,SKIN,.84);
            arc(L,H,72.19,72.64,-20.65,-20.38,rib?GILL:BLUE,rib?.38f:.339f);
            arc(L,H,71.46,71.96,-19.26,-18.94,SHELL,.517);
            if(!rib)arc(L+.002,H-.014,71.59,71.98,-18.9,-18.41,BLUE,.126);
            arc(L,H,71.53,72.34,-18.36,-14.63,GILL,.6);
            arc(L+.006,H-.01,71.45,72.37,-17.69,-15.24,i%3?COV:VANE,.71);
            arc(L+.016,H-.012,71.413,71.55,-17.04,-16.51,GILL,.51);
            for(int k=0;k<4;k++){
                float m=mid-.038f+.021f*k;
                arc(m,m+.008,71.37,71.47,-16.97,-16.77,k==i%4?PLASMA:SHELL,k==i%4?.185f:.77f,1);
            }
            if(i%2==0){
                Basis axes=ry(mid);
                group({axes.x*72.18f-Y*18.87f,axes},[&]{
                    slab(O,v(2.32,4.47,rib?3.42:1.557),GILL,.19,.492);
                    slab(v(-.131,-.21,0),v(2.628,3.26,rib?2.91:1.32),VANE,.17,.77);
                    slab(v(-1.424,-.247,0),v(.237,2.066,rib?2.09:.833),SKIN,.117,.617);
                    for(float side:{-1.f,1.f}){
                        V p=v(-1.471,-.175,(rib?.838:.229)*side);
                        rod(p,p-X*.102,.168,GILL,12,.152);
                        rod(p-X*.103,p-X*.12,.087,SHELL,9,.067,.636);
                    }
                    if(rib)slab(v(-1.56,-.218,0),v(.079,.743,.092),PLASMA,.16,.29);
                });
            }
        }
        // The walls are a stack of overlapping ceramic scales. Two
        // narrow service ways descend between alternating armatures.
        for(int row=0;row<8;row++){
            float base=-14.6f+row*16.91f;
            for(int i=0;i<36;i++){
                float side=i*tau/36.f;
                float x=side+.003f,y=side+tau/36.f-.003f;
                arc(x,y,71.01,72.14,base,base+16.64,GILL,.52);
                float step=(i%2?.012f:-.012f);
                float start=x+.022f+step;
                arc(start,y-.022f+step,70.89,71.27,base+.41,base+15.36,i%2?SKIN:COV,.64);
                arc(start+.007,y-.03f+step,70.85,70.96,base+1.43,base+14.97,i%4?COV:VANE,.527);
                arc(start+.011,y-.035f+step,70.77,70.9,base+3.11,base+3.63,GILL,.47);
                if((i+row)%4==0)arc(start+.019,y-.05f+step,70.70,70.84,base+3.2,base+3.47,PLASMA,.113);
                for(int j=0;j<3;j++){
                    float yy=base+8.3+j*1.23;
                    arc(start+.013f+j*.009f,y-.039f+step,70.74,70.97,yy,yy+.502f,GILL,.38);
                    if(j==0 && i%2)arc(start+.017,y-.048f+step,70.71,70.82,yy+.119,yy+.311,VANE,1.17);
                }
                arc(x+.003,x+.007,70.77,71.02,base+1.49,base+13.68,i%3?VANE:BLUE,i%3?.818f:.073f,2);
            }
        }
        // Narrow bridges between the guide rails at different depths;
        // repeating light at diminishing scale gives the shaft its depth.
        for(int i=0;i<12;i++){
            Basis axes=ry(i*tau/12+.014);
            group({axes.x*69.44f,axes},[&]{
                for(int j=0;j<5;j++){
                    V p=Y*(j*26.31f-3.25f);
                    slab(p,v(2.49,25.06,2.06),GILL,.17,.51);
                    slab(p-X*.65,v(1.71,24.11,1.77),COV,.18,.72);
                    slab(p-X*1.54,v(.24,19.79,.891),GILL,.16,.57);
                    for(float d:{-1.f,1.f}){
                        V u=p+Z*(.63*d)-X*1.38;
                        rod(u-Y*10.61,u+Y*10.52,.167,SHELL,10,.11,.72);
                        if(i%2)rod(u-Y*10.7-X*.119,u+Y*10.44-X*.119,.06,PLASMA,6,.053,.21);
                    }
                    for(int k=0;k<7;k++){
                        V q=p-X*1.68+Y*(-7.49f+k*2.31f);
                        box(q,v(.114,.361,.63),k==j?BLUE:VANE,k==j?.268:.64);
                    }
                }
            });
        }
    }
    // Matte inset, continuous machined lip and swept shells. Keep
    // exactly the original curve and tip reach of the four ejectors.
    void releaseJaw(const Profile& arm){
        int prev=lod;lod=0;
        loft(arm,GILL,52,1,.721);
        for(float k:{-1.f,1.f}){
            // Shaped cheek plates separated by a cooling channel.
            auto tile=[&](float l,float r,float a,float b,float lift,float bevel,int mat,float tone){
                auto P=[&](float u,float v,float extra){
                    float tip=sinf(v*PI)*.014f+.024f*cosf(v*PI);
                    float at=l+u*(r-l)+tip*(.52f+.48f*sinf(u*PI));
                    float angle=a+(b-a)*v+.13f*smooth(u)-.053f;
                    return sample(arm,at,k*angle,lift+extra);
                };
                grid(13,9,mat,[&](float u,float v){return P(u,v,bevel*sinf(PI*v)*sinf(PI*u));},tone);
                for(float side:{0.f,1.f}){
                    grid(13,2,SKIN,[&](float u,float v){return P(u,side,-lift*v);},.49);
                    grid(2,9,GILL,[&](float u,float v){return P(side,v,-lift*u);},.83);
                }
            };
            for(int i=0;i<5;i++){
                float a=.212f+i*.1391f;
                tile(a,a+.136f,.312,1.418,.077,.066,i==1?COV:SKIN,.774);
                tile(a,a+.136f,1.516,2.612,.089,.078,i==2?VANE:COV,i==2?.579:.735);
                tile(a+.004f,a+.134f,2.629,3.044,.078,.06,SKIN,.68);
                float lo=a+.083f;
                band(arm,GILL,lo,lo+.027,2.109*k,2.447*k,.194,1,.52);
                band(arm,VANE,lo+.006,lo+.01,2.112*k,2.444*k,.217,1,.956);
                for(int j=0;j<3;j++){
                    float u=lo+.013+j*.0043f;
                    band(arm,j==0&&i%2?PLASMA:SHELL,u,u+.0021,2.149*k,2.386*k,.216,1,j==0&&i%2?.161:.861);
                }
            }
            // Raised ribs both sides of the narrow luminous vein.
            seam(arm,GILL,.148,.927,k*1.265,k*1.829,.127,.209,1,.686);
            for(float flank:{-1.f,1.f}){
                float add=flank*.072;
                seam(arm,SKIN,.151,.92,k*(1.265+add),k*(1.829+add),.037,.222,1,1.03);
            }
            seam(arm,k>0?BLUE:PLASMA,.225,.867,1.269*k,1.829*k,.032,.224,1,k>0?.217:.347);
            for(int i=0;i<12;i++){
                float u=.31f+.031f*i;
                float a=2.786f+.039f*sinf(i*.43f);
                seam(arm,GILL,u,u+.025,a*k,(a+.159f)*k,.049,.186,1,.53);
                seam(arm,SHELL,u+.001,u+.026,(a+.031f)*k,(a+.191f)*k,.014,.202,1,.74);
            }
            V out=Z*k; V hub=-Y*.221f;
            auto spindle=[&](float from,float to,float rad,float end,int mat,float power=1.f){
                rod(hub+out*from,hub+out*to,rad,mat,42,end,power);
            };
            spindle(3.02,4.73,4.02,3.44,GILL);
            spindle(4.71,5.9,3.43,3.11,SKIN);
            spindle(5.89,6.05,3.12,3.13,SHELL,.88);
            spindle(6.04,6.19,2.96,2.94,GILL);
            spindle(6.18,6.28,2.62,2.31,VANE,.727);
            spindle(6.26,6.30,1.93,1.89,PLASMA,.57);
            spindle(6.29,6.35,1.77,1.66,GILL);
            spindle(6.33,6.6,.93,.72,SHELL,.723);
            for(int i=0;i<12;i++){
                V n=rz(tau*i/12)*X;
                V root=hub+n*2.798f+out*6.177f;
                rod(root,root+out*.118,.157,SKIN,10,.129);
            }
            // Telescoping actuator under the split outer shell.
            V a=v(2.301,-6.96,k*3.13),b=v(14.51,-13.07,k*2.89);
            V d=b-a;
            rod(a,b,.291f,SHELL,18,.284f,.92);
            rod(a,a+d*.563f,.698f,SKIN,21,.467f,.71);
            for(int j=0;j<4;j++){
                V p=a+d*(.355f+j*.047f);
                rod(p,p+d*.03f,.598,GILL,18,.564);
            }
            rod(b-d*.307f,b,.573f,VANE,18,.726f,.6);
            rod(b-d*.341f,b-d*.308f,.459f,GILL,16,.62f);
        }
        lod=prev;
    }
