    // Internal pressure decks, vertical webs and layered drives. Keep the
    // inner volume a little below the shell at every transverse section.
    void core(){
        if(lod>1)return;
        for(int i=0;i<22;i++){
            float x=-1472+i*61;
            float width=x<-978?964+(x+978)*.398:945-.44*(x+966);
            float h=214-fabsf(x+905)*.082;
            float elevation=21+(x+906)*.081;
            int count=int(width/41)-1;
            for(int row=-count;row<=count;row++){
                float z=row*41;
                float height=h*sqrtf(1-sq(z/width));
                if(height<13)continue;
                V p={x,elevation,z};
                int f=r.i(7);
                box(p,{58,height*1.69f,39},f==0?SKIN:GILL,.61);
                float y=r.sym(.63)*height;
                box(p+Y*y,{62,8,42},STEEL,.71);
                if(lod)continue;
                for(float s:{-1.f,1.f}){
                    V q=p+X*(29.7f*s);
                    int n=int(height/33);
                    for(int j=-n;j<=n;j++){
                        V rack=q+Y*22*j;
                        box(rack,v(2.7,3,39),STEEL,.47);
                        box(rack+Y*7.4f,v(2.8,8,r.f(18,37)),r.i(4)?SKIN:VANE,.77);
                        if(!r.i(6))box(rack+Y*12.1,v(3.1,1.39,r.f(12,26)),r.i(3)?HOT:BLUE,.52);
                    }
                    box(q+Z*14,v(4,height*1.58,3),BLACK);
                }
            }
        }
        for(int i=0;i<25;i++){
            float x=-1235+i*37,reach=x<-498?232.f:146.f;
            V p={x,-164,0};
            // Lower plant is narrower and deeper than the hangar decks.
            box(p,v(35,183,reach*2),GILL);
            for(int j=-6;j<=6;j++){
                V p0=p+v(0,-65,j*reach*.14);
                box(p0,v(35,67,16),r.i(2)?STEEL:SKIN);
                if(!lod)rod(p0-Y*61,p0+Y*62,r.f(3,7),r.i(7)?VANE:BLUE,6);
            }
        }
        for(int i=-5;i<=5;i++)for(int j:{-1,1}){
            V p={-1254,76.f*j,75.f*i};
            rod(p,p+X*973,23,GILL,12);
            for(int k=0;k<16;k++)rod(p+X*60*k,p+X*(60*k+11),27,k%5?STEEL:PLASMA,9,-1,.46);
        }
    }
