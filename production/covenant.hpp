#pragma once
#include "mesh.hpp"
#include "projectors.hpp"
#include "transfer.hpp"
struct Covenant : Mesh {
    using Mesh::Mesh;
    // Waterlines normal to the keel. Loft a smooth shell and then apply the raised bands.
    struct Station {float x,y,z,w,h;};
    using Profile=vector<Station>;
    static Station eval(const Profile& c,float u){
        int i=std::min((int)c.size()-2,int(u*(c.size()-1)));
        float f=u*(c.size()-1)-i;
        auto a=c[i],b=c[i+1],p=c[std::max(0,i-1)],q=c[std::min(i+2,(int)c.size()-1)];
        auto curve=[&](float p,float a,float b,float q){
            float da=(b-p)*.5f,db=(q-a)*.5f;
            return a+f*(da+f*(3*(b-a)-2*da-db+f*(da+db+2*(a-b))));
        };
        return {curve(p.x,a.x,b.x,q.x),curve(p.y,a.y,b.y,q.y),curve(p.z,a.z,b.z,q.z),
                std::max(.04f,curve(p.w,a.w,b.w,q.w)),std::max(.04f,curve(p.h,a.h,b.h,q.h))};
    }
    static V sample(const Profile &c,float u,float angle,float lift=0,float shape=1){
        auto [x,y,z,w,h]=eval(c,u);
        auto f=[&](float a){return copysignf(powf(std::abs(a),shape),a);};
        return v(x,y+(h+lift)*f(cosf(angle)),z+(w+lift)*f(sinf(angle)));
    }
    void loft(const Profile &c,int m,int seg=48,float shape=1,float val=1){
        int nx=(c.size()-1)*(lod==2?2:lod?4:7);
        grid(nx,std::max(10,seg>>lod),m,[&](float u,float v){return sample(c,u,v*tau,0,shape);},val);
    }
    void band(const Profile &c,int m,float start,float end,float a,float b,float lift,float shape=1,float val=1,float arch=0){
        int nx=std::max(6,int((end-start)*c.size()*(lod?3:7)));
        int ny=std::max(2,int(fabs(b-a)*(lod?5:11)));
        grid(nx,ny,m,[&](float u,float v){
            float angle=a+(b-a)*v;
            float k=sat(start+u*(end-start)+arch*sinf(v*PI));
            return sample(c,k,angle,lift,shape);
        },val);
    }
    void seam(const Profile &c,int m,float start,float end,float a,float b,float w,float rise=1,float shape=1,float val=1){
        int n=lod?12:42;
        grid(n,1,m,[&](float u,float v){
            return sample(c,start+u*(end-start),a+(b-a)*smooth(u)+(v-.5f)*w,rise,shape);
        },val);
    }
    void lights(const Profile &c,float a,float b,float ang,float size,int n,float shape=1,int m=PLASMA){
        if(lod>1)return;
        for(int i=0;i<n;i++){
            float x=a+(b-a)*i/n;
            float len=(b-a)*r.f(.28,.84)/n;
            if(r.i(6)==0)continue;
            grid(2,1,r.i(8)==1?BLUE:m,[&](float u,float v){return sample(c,x+len*u,ang+(v-.5f)*size,1.6,shape);},r.f(.5,2.3));
        }
    }
    // Tapered channels follow the plate contours. The dark joint, extruded lip and light run are distinct.
    void flute(const Profile &c,float u,float side,float low,float high,float amount,float w,float shape=1){
        auto strip=[&](float shift,float width,int m,float offset){
            grid(lod?9:21,2,m,[&](float x,float y){
                float t=u+amount*(1-x)*(1-x)+width*(.12+.88*sinf(PI*x))*(y-.5f)+shift;
                return sample(c,t,side*(low+(high-low)*x),offset,shape);
            });
        };
        strip(0,w,GILL,2.2);
        if(!lod){
            strip(-w*.53,w*.15,SHELL,3.4);
            strip(0,w*.038,PLASMA,3.3);
        }
    }
    // Nested swept lamellae. The undercuts reveal a stippled, cooled inner hull.
    void lamella(const Profile& c,float u,float du,float side,float start,float end,float sweep,float height,float shape,int m){
        grid(lod?7:16,lod?12:22,m,[&](float x,float y){
            float w=.32f+.68f*sinf(PI*powf(y,.73f));
            float p=u+sweep*sq(1-y)+(x-.5f)*du*w;
            float angle=side*(start+(end-start)*y+.02f*sinf(PI*x));
            float lift=height*powf(std::max(0.f,sinf(PI*x)*sinf(PI*y)),.42f)*(.6f+.6f*x);
            return sample(c,sat(p),angle,lift+.12f,shape);
        });
    }
    void spine(const Profile &c,float side,float start,float end,float theta,float spread,float shape,int count,float scale){
        if(lod>1)return;
        band(c,GILL,start,end,side*(theta-spread),side*(theta+spread),2*scale,shape,.43);
        if(lod)return;
        for(int j=0;j<count;j++){
            float t=r.f(start,end),a=side*(theta+r.sym(spread));
            V p=sample(c,t,a,scale*2,shape);
            Basis b=face(sample(c,t+.0007f,a)-sample(c,t-.0007f,a),v(0,cosf(a),sinf(a)));
            float w=r.f(.8,3.2)*scale,h=r.f(1,3)*scale,len=r.f(3,10)*scale;
            box(p,v(len,h,w),r.i(3)?GILL:SKIN,r.f(.4,1.1),b);
            if(r.i(10)==0)box(p+b.y*(h*.55f),v(len*.45f,.36,w*.66f),r.i(2)?PLASMA:BLUE,.63,b);
        }
    }
    // Solid cellular armour inside the break. Use each station of the same loft to
    // fit reinforcement under the skin instead of cutting an empty double surface.
    void lining(const Profile& c,float shape=1){
        for(float f:{.977f,.932f,.852f,.756f,.63f,.51f,.4f,.27f,.12f}){
            Profile inner=c;
            for(auto &b:inner){b.w*=f;b.h*=f;}
            int m=f>.954?VANE:f>.91?GILL:f>.55?STEEL:SKIN;
            grid((inner.size()-1)*3,lod?20:42,m,[&](float u,float v){return sample(inner,u,v*tau,0,shape);},.46);
        }
    }
    void ket(bool structure=false){
        // Ket. Flared shoulders, keel, distinct neck, forebulb and paired sensor fins.
        const Profile shell={{-891,-19,0,1,1},{-873,-9,0,97,29},{-810,2,0,162,52},{-700,7,0,193,70},
        {-569,9,0,179,79},{-503,1,0,161,68},{-452,-4,0,186,63},{-412,-6,0,313,58},
        {-358,-7,0,396,61},{-261,-9,0,431,62},{-111,-8,0,410,60},{44,-7,0,337,55},
        {183,-10,0,217,49},{296,-15,0,117,47},{348,-17,0,95,43},{417,-16,0,111,51},
        {541,-14,0,149,67},{675,-20,0,153,70},{798,-31,0,123,58},{868,-50,0,71,39},{891,-59,0,1,1}};
        if(!structure)loft(shell,COV,80,.86);
        const Profile deck={{-510,27,0,1,1},{-471,33,0,86,38},{-373,40,0,168,68},{-250,45,0,200,86},
            {-100,46,0,192,80},{61,37,0,151,62},{193,28,0,91,37},{290,22,0,3,1}};
        const Profile blister={{-488,60,0,1,1},{-439,67,0,74,31},{-347,74,0,138,62},{-221,72,0,156,72},
            {-74,65,0,130,57},{98,47,0,76,34},{203,37,0,1,1}};
        if(!structure){loft(deck,GILL,52,.86);loft(blister,SHELL,52);}
        const Profile belly={{-492,-24,0,1,1},{-387,-38,0,126,49},{-212,-53,0,167,66},
            {-29,-52,0,146,63},{168,-39,0,107,44},{306,-26,0,1,1}};
        if(structure){
            lining(shell,.86);lining(blister);lining(belly);
            // Arched pressure ribs following the wing's transverse slope.
            for(int j=0;j<54;j++){
                float start=.343+j*.00672;
                auto a=eval(shell,start);
                for(int k=-9;k<=9;k++){
                    float offset=k*.096;
                    float h=a.h*sqrtf(1-offset*offset)*.90;
                    box(v(a.x,a.y,a.w*offset),v(j%3==0?5:1.78,h*2,a.w*.088),j%4?GILL:STEEL);
                    if(!lod&&r.i(3)==0)box(v(a.x,a.y+h*.82f,a.w*offset),v(6.2,1.13,a.w*.063),AMBER,.61);
                }
            }
            return;
        }
        loft(belly,SKIN,44);
        const Profile aft={{-877,13,0,1,1},{-833,25,0,58,27},{-759,40,0,113,53},{-667,42,0,134,61},
            {-559,37,0,97,46},{-481,29,0,1,1}};
        loft(aft,GILL,40);
        band(aft,SHELL,.094,.88,-1.32,1.32,7);
        for(float side:{-1.f,1.f}){
            if(lod<2){
                spine(shell,side,.386,.603,.468,.142,.86,500,1.15);
                spine(shell,side,.082,.282,1.38,.081,.86,170,.84);
                spine(shell,side,.773,.927,1.55,.098,.86,172,.72);
                spine(blister,side,.214,.779,1.032,.106,1,280,.74);
                for(int j=0;j<5;j++){
                    lamella(shell,.387+j*.052,.052,side,.46,1.5,.049,14-j,.86,j%2?VANE:COV);
                    lamella(shell,.387+j*.052,.051,side,2.67,1.59,.051,9,.86,SKIN);
                }
                lamella(shell,.855,.159,side,.16,1.3,-.025,7,.86,VANE);
                lamella(blister,.51,.57,side,.23,1.03,.17,12,1,VANE);
                seam(shell,GILL,.048,.96,side*1.69,side*1.53,.11,1,.86);
                seam(shell,SKIN,.71,.94,side*.3,side*.87,.058,1,.86);
                seam(blister,GILL,.14,.95,side*.69,side*.23,.037,1.5);
                seam(blister,COV,.15,.8,side*.82,side*.34,.18,1.15);
                seam(belly,GILL,.13,.92,side*2.2,side*2.9,.12);
                seam(aft,COV,.13,.82,side*.32,side*.83,.18,8);
                band(shell,SKIN,.68,.70,side*.02,side*3.12,1.5,.86);
                for(int j=0;j<5;j++){
                    flute(shell,.413+j*.052,side,.48,1.47,.049,.016-j*.001,.86);
                    flute(shell,.413+j*.052,side,2.83,1.74,.049,.008,.86);
                }
                for(int j=0;j<3;j++)flute(shell,.80+j*.051,side,.15,1.47,.019,.005,.86);
                for(int j=0;j<4;j++)flute(shell,.11+j*.039,side,.39,1.5,.027,.009,.86);
                lights(shell,.09,.315,side*1.7,.019,45,.86);
                lights(shell,.43,.64,side*1.69,.021,55,.86);
                lights(shell,.75,.93,side*1.7,.016,39,.86);
                lights(deck,.17,.80,side*1.29,.015,71,.86,BLUE);
                lights(belly,.15,.82,side*2.34,.018,61);
            }
            for(int j=0;j<3;j++){
                V port=Plasma::pointDefense(j,side);
                ell(port-v(13,0,side*18),{26,8,21},VANE,10,.931);
                rod(port-v(11,0,side*7),port-X*2,6,GILL,10,4.7);
                rod(port-X*2,port,3.6,PLASMA,10,3);
            }
            for(int j=0;j<4;j++){
                Pose port=Plasma::sternPort(j,side);
                group(port,[&](){
                    float radius=j?6.21f:12.48f;
                    ell(-X*(j?17:32)-Z*side*(j?-12:-14),v(j?21:58,j?8:17,j?17:24),COV,lod?8:14,.88);
                    rod(-X*(j?23:54),-X*2,radius*1.53,VANE,lod?8:18,radius);
                    rod(-X*2,-X*.61,radius,GILL,12,radius*.89);
                    rod(-X*.618,-X*.33,radius*.66,BLACK,12,radius*.61);
                    rod(-X*.36,O,radius*.399,j?PLASMA:BLUE,10);
                    if(!lod)for(int m=0;m<3;m++)ring(-X*(4+m*3.51f),rz(PI*.5),radius*(1.031f+.046*m),1.116,2.31,18,m?SHELL:GILL,.012);
                });
            }
            if(lod<2)for(int j=0;j<3;j++){
                // Tessellated fairing on the outside of the neck. The sleeve
                // follows the fire axis all the way to an open annular aperture.
                const Pose exit=Plasma::throat(j,side);
                V root=exit.p;
                Profile fairing={{root.x-171,-23,side*(j==2?106.f:61.f),1,1},
                    {root.x-114,root.y*.69f,root.z-side*67,36,18},
                    {root.x-76,root.y*.93f,root.z-side*43,41,23},
                    {root.x-42,root.y+3.8f,root.z-side*23,34,22},
                    {root.x-22,root.y+1.9f,root.z-side*11,24,18},
                    {root.x-13,root.y+1.f,root.z-side*4,18,15}};
                loft(fairing,GILL,28,.85);
                band(fairing,SKIN,.14,.93,side*.25,side*1.69,1.36,.85,.97,.044);
                band(fairing,VANE,.11,.86,side*1.83,side*2.83,1,.85,.8,.071);
                seam(fairing,PLASMA,.28,.885,side*1.73,side*1.76,.037,1.12,.85,.72);
                if(!lod)for(int n=0;n<5;n++)flute(fairing,.43+.084*n,side,.79,1.68,.041,.014,.85);
                group(exit,[&](){
                    Basis ringAxis=rz(PI*.5f);
                    rod(-X*25,-X*5.4,21.4,BLACK,32,15.2,.54,false);
                    rod(-X*8,-X*4,14.8,GILL,32,13.3,.69);
                    ring(-X*10.4,ringAxis,17.4,2.39,6.7,32,SKIN,.048);
                    ring(-X*5.5,ringAxis,14.93,2.69,6.03,27,VANE,.047);
                    ring(-X*2.9,ringAxis,11.79,1.53,5.8,32,SHELL,.022);
                    ring(-X*2.76,ringAxis,10.04,1.36,3.5,24,BLUE,.143,.71);
                    ell(-X*4.1,{6.56,15,15},BLUE,lod?12:24,.33);
                    if(lod)return;
                    for(int i=0;i<8;i++){
                        Basis rot=rx(tau*i/8);
                        V p=rot.y*13.2;
                        bar(p-X*6,p+X*1.37,3.27,3.5,STEEL,.44,rot.y);
                        bar(p+X*1.42,p+X*1.66,1.07,2.49,PLASMA,.62,rot.y);
                    }
                    for(int i=0;i<3;i++){
                        Basis rot=rx(tau*i/3+PI*.5);
                        V p=rot.y*16.3;
                        ell(p-X*9.1,{23.57,7.05,10.43},COV,16,.85,rot);
                        ell(p-X*5+rot.y*2.81,{8.4,1.76,1.92},BLUE,12,.43,rot);
                    }
                });
            }
            // Exposed engine nacelles sit under the rear wing.
            Profile engines={{-864,-31,side*104,2,2},{-823,-26,side*115,48,25},{-701,-18,side*125,67,37},
                {-561,-14,side*109,61,41},{-451,-26,side*99,2,2}};
            loft(engines,GILL,28);
            ell(v(-836,-30,side*121),v(33,28,68),ENGINE,lod?12:24,1.45,ry(-side*.32));
            ell(v(-874,-31,side*46),v(19,18,56),BLUE,lod?10:20,1);
            float k=side;
            Profile vane={{504,-81,85*k,1,1},{535,-120,106*k,11,47},{577,-133,115*k,14,72},
                {617,-115,114*k,16,50},{681,-84,99*k,13,22},{699,-69,80*k,1,1}};
            loft(vane,VANE,20,.66);
            if(!lod)seam(vane,GILL,.2,.93,side*2.1,side*1.2,.11);
            for(int j=0;j<3;j++){
                V p=v(-283+j*140,-59,side*(294-36*j));
                ell(p,{44,19,33},GILL,lod?10:18);
                ell(p-Y*8,{23,5,15},PLASMA,12);
            }
        }
        ell({-123,-112,0},{146,25,114},GILL,30);
        group({v(-123,-122,0),rx(PI)},[&](){
            rod(O,Y*6.1,49,VANE,30,42);
            rod(Y*6,Y*7,39,GILL,35,36,.73);
            ring(Y*5,ID,45,5.23,5.4,32,SKIN,.084,.91);
            ring(Y*7.4,ID,36.5,1.7,3.6,40,PLASMA,.13,.76);
            ring(Y*7.8,ID,30,5.3,4.4,37,SHELL,.037,.9);
            ell({0,6.11,0},{51,5.13,51},PLASMA,lod?14:36,.46);
            if(lod)return;
            for(int j=0;j<6;j++){
                Basis d=ry(tau*j/6);
                V ptr=d.x*43;
                ell(ptr+Y*1.13,{43,17,14},SKIN,14,.91,d);
                ell(ptr+Y*7.9,{18,3,4},BLUE,16,.76,d);
            }
        });
        if(!lod){
            ell({-238,140,0},{122,10,116},SKIN,42);
            ell({-238,143,0},{110,7,105},VANE,42);
            ell({-238,146,0},{91,3,86},SHELL,42);
            for(int i=0;i<50;i++){
                V p=sample(deck,r.f(.14,.76),r.sym(1.66),.5,.86);
                ell(p,v(r.f(4,23),7,9),SKIN,10);
            }
        }
    }
    #include "underbelly.inc"
    void syfon(){
        const auto first=verts.size();
        // Swept, segmented dorsal shell, a stepped city in its gap and an open lower jaw.
        const Profile main={{-2673,34,0,2,2},{-2596,47,0,271,92},{-2390,65,0,417,157},{-2161,73,0,461,179},
        {-1840,41,0,496,207},{-1600,12,0,716,217},{-1297,4,0,938,249},{-955,21,0,1028,277},
        {-643,49,0,949,265},{-393,63,0,768,246},{-154,105,0,598,219},{190,148,0,475,184},
        {586,162,0,390,152},{932,145,0,352,144},{1242,97,0,403,176},{1611,18,0,554,235},
        {1948,-91,0,639,288},{2234,-178,0,579,287},{2473,-249,0,420,233},{2636,-312,0,202,137},{2673,-353,0,1,1}};
        loft(main,COV,88,.85);
        const Profile crown={{-1962,194,0,1,1},{-1687,210,0,318,101},{-1216,214,0,541,173},{-755,218,0,611,207},
        {-312,247,0,563,181},{150,258,0,410,144},{535,265,0,305,109},{900,247,0,207,83},
        {1286,223,0,142,63},{2010,93,0,1,1}};
        loft(crown,SHELL,50);
        const Profile jaw={{876,-392,0,1,1},{1073,-379,0,161,44},{1447,-367,0,276,93},{1838,-339,0,434,140},
            {2216,-321,0,508,181},{2470,-325,0,394,162},{2626,-343,0,198,97},{2671,-350,0,1,1}};
        loft(jaw,SKIN,52,.85);
        const Profile keel={{-2021,-27,0,1,1},{-1775,-82,0,273,99},{-1465,-151,0,491,191},{-1149,-153,0,650,258},
            {-835,-168,0,632,270},{-552,-122,0,453,222},{-352,-135,0,293,190},{-195,-217,0,202,136},{-132,-303,0,1,1}};
        loft(keel,SKIN,52);
        const Profile trench={{-2624,119,0,1,1},{-2359,185,0,148,66},{-2082,185,0,266,113},{-1705,239,0,308,146},
            {-1304,272,0,341,156},{-922,342,0,325,137},{-500,386,0,222,73},{-111,384,0,141,54},
            {424,339,0,82,57},{1120,277,0,20,33},{1721,126,0,1,1}};
        loft(trench,GILL,44,.68);
        for(float k:{-1.f,1.f}){
            // Fin-like rim, with the carrier's characteristic split on each side of the stern.
            Profile wing={{-2071,41,382*k,1,1},{-1920,54,477*k,147,76},{-1651,26,604*k,249,162},
                {-1281,-21,742*k,303,179},{-937,-12,847*k,275,209},{-612,43,773*k,242,182},{-260,101,495*k,205,136},{129,128,375*k,1,1}};
            loft(wing,SHELL,48,.86);
            Profile aft={{-2622,63,k*292,1,1},{-2476,103,k*323,126,94},{-2179,120,k*339,148,140},
                {-1879,164,k*375,162,152},{-1548,219,k*366,147,116},{-901,246,k*288,1,1}};
            loft(aft,VANE,32);
            ell(v(-2577,26,k*196),v(117,104,228),ENGINE,18,1.4);
            ell(v(-2500,26,k*328),v(84,87,94),PLASMA,18,1.67);
            if(lod<2){
                spine(main,k,.552,.923,1.44,.074,.85,1140,2.3);
                spine(wing,k,.24,.836,.756,.08,.86,400,2);
                spine(keel,k,.22,.878,2,.14,1,450,1.7);
                for(int j=0;j<6;j++)lamella(main,.6165+j*.053,.054,k,.23,1.47,.031,14,.85,j%2?VANE:COV);
                for(int j=0;j<4;j++)lamella(wing,.27+j*.168,.173,k,.12,1.55,-.046,22,.86,VANE);
                seam(main,GILL,.03,.96,k*1.47,k*1.66,.085,3,.85);
                seam(main,SKIN,.526,.95,k*.34,k*.48,.1,5,.85);
                seam(wing,SKIN,.14,.92,k*.45,k*1.65,.11,2,.86);
                seam(jaw,GILL,.08,.99,k*1.63,k*2.02,.15,2,.85);
                seam(crown,COV,.14,.90,k*.93,k*.17,.082,3);
                lights(main,.54,.94,k*1.66,.013,103,.85);
                lights(wing,.13,.85,k*1.5,.016,96,.86);
                lights(keel,.17,.76,k*2.11,.009,93,1,BLUE);
                lights(jaw,.25,.91,k*1.91,.023,76,.85);
                for(int i=0;i<7;i++)flute(main,.59+.053f*i,k,.24,1.4,.031,.006,.85);
                for(int i=0;i<4;i++)flute(wing,.23+.167*i,k,.04,1.59,-.065,.028,.86);
            }
            for(int i=0;i<7;i++){
                V p=sample(trench,.08+.087*i,k*.51,12,.68);
                ell(p,v(241,51,81),SKIN,lod?12:18);
            }
        }
        if(lod<2)for(int i=0;i<(lod?146:660);i++){
            float x=r.f(.109,.81),a=r.sym(1.2);
            V p=sample(trench,x,a,8,.68);
            float h=r.f(9,32)*(r.i(22)?1:2.13);
            V size=v(r.f(7,55),h,r.f(6,24));
            box(p,size,r.i(2)?GILL:SKIN);
            if(r.i(3)==0)box(p+Y*(h*.49f),v(size.x*.9,1.6,size.z*.85),BLUE,.3);
        }
        for(int i=0;i<3;i++)for(int k:{-1,1}){
            V base=Plasma::blister(i,k);
            ell(base,{58,28,27},SKIN,18);
            V turret=Plasma::bore(i,k);
            rod(base+Z*(7*k),turret-X*4,13.74,VANE,18,9.53);
            rod(turret-X*4,turret,6.1,PLASMA,18,5.1,1.17);
        }
        underbelly();
        TransferBay::cut(verts,first);
    }
};


