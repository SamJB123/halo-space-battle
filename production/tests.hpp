#pragma once
Stage modelTest(float t,int test){
    if(test>=276&&test<284){
        int k=test-276;
        const V local[]={{3.08,1.458,0},{5.63,-.837,.714},{-3.61,4.64,3.73},
                  {6.28,.074,.36},{.23,.749,6.43},{2.86,6.69,-1.23},
                  {.067,6.11,-.024},{-.41,-6.27,-.87}};
        const V aim[]={{.24,.387,0},{.64,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0}};
        float F[]={73,55,58,56,59,71,91,93};
        Battle a(t);
        a.sun=norm3(v(.336,.64,-.773));a.power=.236;a.exposure=.847;
        a.span=7;a.sc=O;a.skyLight=.121;a.stars=0;a.bloom=.83;
        a.frame(local[k],aim[k],F[k],k==2?-.047:0,k>=5?X:Y);
        a.light(v(3.44,.043,-1.4),ICE*2.617,3.35);
        a.light(v(3.1,2.78,2.73),ICE*2.04,2.67);
        a.light(v(-2.41,1.46,-3.23),ICE*3.41,2.77);
        a.light(v(-1.412,-2.114,.972),ICE*2.91,2.61);
        warhead(a,{},.98,k==0?.002:.694);
        return a;
    }
    if(test==265){
        float tt=18.431;
        Battle b(tt);
        Sea::survey(b,tt);
        b.sc=Sea::bull(tt).p;b.span=137;b.exposure=.712;
        float x=int(floor(t*25))%8*tau/8.f-.18f;
        V p=ry(x)*v(-131,-15,0);
        b.frame(b.sc+p,b.sc-Y*3,57,-.051);
        b.sun=norm3(v(-.417,.674,.683));
        Sea::walker(b,tt);return b;
    }
    if(test==264){
        Battle b(2);
        Sea::survey(b,2);b.effects.clear();b.placements.clear();
        b.sc=O;b.span=27;b.iris=.003;b.exposure=.77;
        float x=int(floor(t*25))%8*tau/8+.282;
        V p=ry(x)*v(41,13,0);
        b.frame(p,O,53,-.05);
        b.sun=norm3(v(.72,.821,.295));
        Sea::pelican(b,{},0,2,.8);return b;
    }
    if(test==263){
        int selected=int(floorf(t*25));
        float r=selected<16?146.32f:150.31f;
        auto d=flagship(Closing::orbit(r));
        auto a=direct(r+Closing::offset);
        V pt=v(-142,-109,0);
        const V lens[]={{-.311,-.84,-.658},{.337,-.669,-.931},{.742,-.68,-.644},{-.92,-.37,-.477},
            {-.49,-.411,-1},{.05,-.12,-1},{.22,-.92,-.337},{.48,-1,-.11},
            {-.422,-.74,.911},{.401,-.66,.911},{.81,-.74,.691},{-.73,-.571,.631},
            {-.201,-.18,.947},{.249,-.29,1},{.141,-.981,.288},{.525,-.93,.339}};
        int i=selected%16;
        V dir=norm3(lens[i]);
        a.frame(d*(pt+dir*4880),d*pt,62,-.111f,d.b.y);
        a.focus=4880;a.exposure*=.621f;a.skyLight=.33;
        return a;
    }
    // Fixed three-quarter, profile and damage views for checking the same
    // physical models (with fittings and deck geometry) between revisions.
    #include "armour_study.inc"
    if(test>=110&&test<160){
        int ix=test-110;
        Battle a(1.41);
        float q=ix<8?3.21:ix<14?7.2:(ix-14)*.5;
        auto suit=ix<8?Ventral::ride(Ventral::meet+q):ix<14?Crucible::arm(6.49):Crucible::passenger(210+q);
        V eye[]={v(0,0,1),v(.75,.36,.68),v(1,.21,-.27),v(0,1,.11),v(.16,.56,-1),v(-.83,.641,.4),
            v(.82,-.07,.36),v(.69,.037,-.93)};
        int id=ix<8?ix:ix<14?ix-8:1;
        float span[]={3.12,2.81,2.44,3.14,2.61,2.34,1.321,1.126};
        V p=id>=6?v(.243,1.185,0):id==2?v(0,1.034,0):v(-.463,1.083,0);
        if(ix>=8&&ix<14)p.x+=.31;
        a.sc=p;a.span=2.46;
        a.frame(p+norm3(eye[id])*6.31,p,atanf(span[id]/12.62)*360/PI,0);
        a.sun=norm3(v(.57,.791,-.529));a.exposure=1.01;a.weave=0;a.power=1.81;
        a.earth=norm3(v(.19,-.79,-.605));a.radius=.614;
        a.light(v(3.16,2.14,1.05),SUN*.89,4.3);
        a.light(v(1.91,2.76,-2.61),ICE,5.29);
        a.light(v(-2.91,1.83,.219),ICE*1.026,4.71);
        a.light(v(.71,.52,1.95),ICE*.63,3.14);
        MarkVI::draw(a,{},suit);
        warhead(a,{},0,.041);
        return a;
    }
    if((test>=100&&test<110)||(test>=160&&test<170)){
        // Ten camera solves from the two supplied reels. A square gate spans
        // exactly 512 survey pixels, independently of proof resolution.
        struct Fit {float x,y,z,roll,angle,px,py;};
        static const Fit fits[]={
#include "helmet_views.inc"
        };
        int i=test%10;const Fit& c=fits[i];
        Battle a(.72);
        V eye=v(c.x,c.y,c.z),cam=norm3(eye);
        V right=norm3(cross(-cam,Y)),up=cross(right,-cam);
        a.frame(eye,O,c.angle,c.roll);
        a.off={c.px,c.py};
        a.sc=O;a.span=.456;a.stars=0;a.weave=0;
        a.exposure=.903;a.bloom=.86;
        a.focus=length(eye)-.147;a.iris=.007;
        float side=i==4||i==3?-1:1;
        a.sun=norm3(up*.754+right*(-.56*side)+cam*.14);
        a.power=1.23;
        a.earth=norm3(cam*.11f-Y*.77f+right*.65f);
        a.radius=.706;
        MarkVI::State suit;
        suit.chest.b=ry(i==1?-.20:i==2?.22:0);
        if(i!=8)a.obj(AIRLOCK,{v(3.74,-2.379,0),ry(PI*.5f+.134f)},{.23,0,0,142});
        a.light(cam*.69+up*.452-right*.71, v(.72,.94,1.31),1.368);
        a.light(cam*.563-up*.021-right*.55, v(.71,.59,.51),.577);
        a.light(-cam*.46+up*.91-right*.47,v(.67,.86,1.19),1.81);
        a.light(-cam*.563-up*.093-right*1.36,v(.53,.63,.87),2.032);
        a.light(cam*.081-up*.391-right*.81,v(1.17,.22,.034),.544);
        a.light(-cam*2.14+up*1.49+right*1.13,ICE*1.41,5.38);
        a.light(-cam*3.41-up*.54-right*1.69,ICE*2.03,7.07);
        a.light(-cam*7.91+up*.13+right*1.3,ICE*1.97,6.91);
        a.light(cam*.94+up*1.06+right*.874,v(.31,.43,.63),1.386);
        if(i==4||i==5||i==8){
            a.lights.clear();
            float k=i==4?1:-1;
            a.sun=norm3(v(.65,.43,i==4?1:i==8?.55:-.94));a.power=i==4?1.52:i==8?2.29:2.07;
            a.light(v(.902,.038,.441),v(1.071,.99,.76),1.266);
            a.light(cam*.97f+right*(k*.704)-up*.263,v(.65,.94,1.27),1.341);
            a.light(cam*1.21f+right*(k*.324)+up*1.19,v(.72,.91,1.187),1.861);
            a.light(-cam*.833-up*.092+right*(k*1.146),i==5?v(3.1,.12,.009):v(.311,.734,1.276),i==4?1.69:1.29);
            a.light(-cam*.756+up*.316-right*(k*.46),i==5?v(1.53,.941,.74):ICE*1.46,i==5?1.626:1.131);
            if(i==8||i==5){
                a.light(cam*.53+right*(k*.976)+up*.639,v(1.14,1.099,.934),1.62);
                a.exposure=i==5?1.44:1.37;
            }
        }
        if(i<=2){
            a.light(cam*1.61f+up*.374-right*.949,v(1.28,.963,.62),1.52);
            a.light(cam*.277f+up*.63+right*.824,v(.648,.819,1.02),1.142);
        }
        if(test>=160){
            a.span=1.263;a.sc=v(0,-.257,0);
            float k=1,ox=0,oy=0;
            if(i==2){k=1072.f/502;oy=(568-398)/536.f;}
            if(i==8){k=962.f/486;oy=(501-322)/481.f;ox=(940-855)/481.f;}
            if(i==5){k=1380.f/1000;oy=(582-509)/690.f;ox=(751-777)/690.f;}
            a.off={c.px/k+ox,c.py/k+oy};
            a.fov=atanf(tanf(rad(c.angle*.5))*k)*360/PI;
            if(i==2||i==8||i==5){
                suit.chest.b=suit.pelvis.b=i==2?ry(.223f)*rz(.096)*rx(.025f):i==8?ry(.242f)*rz(-.18f)*rx(.018f):ry(.334f)*rz(-.246f);
                for(int j:{0,1}){
                    float side=2*j-1;
                    suit.wrist[j].p=suit.shoulder(j)+suit.chest.b*v(.108,-.715,.09*side);
                    suit.wrist[j].b=suit.chest.b*rz(.26)*ry(.142*side);
                    suit.elbow[j]=suit.chest.b*v(-.99,-.27,.10*side);
                }
            }
            if(i==1||i==3||i==4||i==6||i==7||i==9||i==0){
                float yaw=i==0?0:i==1?-1.37:i==3?-3.122:i==4?-.81:i==6?-.34:i==7?1.298:2.618;
                V u=norm3(v(cosf(yaw),-.066,sinf(yaw)));
                float size=i==6?1.163f:i==7?1.332f:i==9?1.372f:2.416f;
                V sc=v(0,size<2?1.623:1.073,0);
                a.frame(sc+u*6.16,sc,atanf(size/12.32)*360/PI,0);
                a.off={};a.sc=sc;a.power=2.03;a.iris=0;a.focus=6.06;
                a.placements.clear();a.lights.clear();a.exposure=1.161;
                a.sun=norm3(u*.45+Y*.791+cross(u,Y)*.69);
                a.light(u*2.1+v(.07,3.077,-1.6),ICE*1.07,3.29);
                a.light(-u*2.91+v(0,3.51,2.93),ICE*1.32,4.521);
                a.light(u*1.37+v(.14,.388,1.42),SUN*.61,2.971);
                for(int j:{0,1}){
                   float k=2*j-1;
                   suit.wrist[j].p=suit.shoulder(j)+v(.068,-.704,k*.105);
                   suit.wrist[j].b=rz(.193)*ry(k*.38);
                   suit.elbow[j]=v(-.96,-.31,k*.13);
                   suit.open[j]=.736;
                }
                suit.look=i==0?ID:ry(-.19)*rz(-.075);
                suit.chest.b=ID;
                MarkVI::draw(a,{},suit);
                return a;
            }
        }
        MarkVI::draw(a,{-suit.helmet().p,ID},suit);
        return a;
    }
    if(test>=70&&test<80){
        int i=test-70;Battle a(.72);
        a.sc=v(.049,1.93,0);a.span=.647;
        a.stars=.01;a.weave=0;a.exposure=.967;a.bloom=1.12;
        a.sun=norm3(v(.42,.59,.731));a.power=1.98;
        a.earth=norm3(v(.57,-.393,.744));a.radius=.776;
        MarkVI::State suit;
        float side=i<4?-1:1;
        float incline=i<4?-.023:.106;
        float angle[]={ .25f,.32f,.055f,.526f,.15f,.27f,.743f,.0f,0,0};
        suit.look=ry(angle[i])*rz(incline)*rx(.036*side);
        suit.chest.b=ry(-.13*side);
        V eye=v(2.512,1.958,-.065*side);
        V look=v(.039,1.955,-.008*side);
        if(i==6){eye=v(.47,1.901,2.732);suit.look=ry(-.1)*rz(.098);}
        if(i>=7){eye=v(1.69,1.96,1.317);look=v(.01,1.701,.02);}
        if(i==8){eye=v(-1.26,2.046,-1.64);look=v(0,1.576,0);}
        if(i==9){eye=v(2.071,1.76,.26);look=v(.01,1.09,0);}
        a.frame(eye,look,i<7?28.52:i==9?108:59,.037*side);
        a.focus=length(eye-look)-.142;a.iris=.047;
        a.obj(AIRLOCK,{v(3.74,-.443,0),ry(PI*.5f+.134f)},{.23,0,0,142});
        a.light({1.022,2.24,1.01},v(.832,.924,1.12),1.54);
        a.light({.316,1.814,.636},v(.67,.54,.441),.671);
        a.light({-.49,2.53,-1.81},v(.62,.86,1.26),1.87);
        a.light({.17,1.5,-2.34},v(.38,.49,.72),2.29);
        a.light({.363,1.526,1.31},v(2.02,.17,.023),.83);
        a.light({-1.91,3.88,1.043},ICE*1.54,5.17);
        a.light({-3.71,1.13,-2.61},ICE*2.21,7.24);
        a.light({-7.91,2.13,1.3},ICE*1.97,6.91);
        a.light({1.39,2.71,-.817},v(.21,.31,.413),1.13);
        MarkVI::draw(a,{},suit);
        return a;
    }
    if(test>=60&&test<70){
        Battle a(.33);int i=test-60;
        a.stars=.031;a.weave=0;a.exposure=.79;a.bloom=1.06;
        a.sun=norm3(v(.16,.74,-.66));a.power=3.33;
        a.light({1.23,2.61,1.75},ICE*.29,2.11);
        a.light({-1.1,1.77,1.13},v(.79,.96,1.43),2.51);
        a.light({1.72,1.72,-.73},v(.38,.47,.69),1.17);
        a.earth=norm3(v(.86,.32,.14));a.radius=.63;
        a.sc=Y*(i<5?1.743f:1.09f);a.span=i<5?.63f:1.92f;
        V disp[]={v(1,.064,-.16),v(.812,.306,.644),v(.31,-.23,-.942),v(-.69,.13,-.7),Z};
        bool close=i<5;
        a.frame(a.sc+norm3(disp[i%5])*(close?2.53:5.97),a.sc,close?46:55,0);
        if(close){a.iris=.033;a.focus=length(a.eye-a.sc)-.105f;}
        MarkVI::State q;
        MarkVI::draw(a,{},q);
        if(close){
            Pose base={v(4.18,-.03,0),ry(PI*.5)};
            // Lighting comparison inside the pressure lock.
            a.obj(AIRLOCK,base,{.27,0,0,142});
            a.light({.67,3.37,-2.41},v(.71,.936,1.34),3.77);
            a.light({-1.68,4.2,3.16},v(.97,1.17,1.43),3.31);
            a.light({-5.53,4.27,-2.61},ICE*1.51,4.771);
            a.light({-7.91,1.77,1.3},ICE*2.3,6.91);
            a.light({2.91,2.72,.16},v(.86,.91,1.07),2.39);
            a.power=3.71;a.exposure=.93;a.iris=.027;
            a.earth=norm3(v(.83,.143,-.369));a.radius=1.06;
        }
        return a;
    }
    if(test>=50&&test<56){
        Battle a(0);
        float k=test%2?-1:1;
        a.sun=norm3(v(.52,.89,.53*k));a.exposure=.86;a.weave=0;
        if(test<52){
            a.obj(MARATHON,{},Q{0,.11,0,70});a.obj(OUTFIT,{},Q{0,.11,0,70});
            a.sc=v(158,31,131*k);a.span=261;
            a.frame(a.sc+v(-26,13,187*k),a.sc,62,.04);
        }else if(test<54){
            a.obj(STALWART,{},Q{0,.11,0,142});
            a.sc=v(-149,14,74*k);a.span=91;
            a.frame(a.sc+v(24,7,71*k),a.sc,54,-.04);
        }else{
            a.platform({},142,0,.16);
            a.sc=v(0,479,46*k);a.span=228;
            a.frame(a.sc+v(23,10,213*k),a.sc,64,.05,-X*k);
        }
        return a;
    }
    if(test>=30&&test<50){
        bool small=test>=40;
        int n=test%10;
        int m=small?STALWART:MARATHON;
        float size=small?478:1192,scale=size/1192;
        Battle b(180);
        b.span=.661*size;b.stars=.061;b.exposure=.89;b.bloom=.778;
        b.sun=norm3(v(.61,.77,.63));b.earth=norm3(v(-.5,-.66,.49));b.radius=.388;
        if(n==0)b.frame(v(0,106,6110)*scale,O,12.1);
        if(n==1)b.frame(v(1127,-442,1192)*scale,O,43,-.114);
        if(n==2){
            b.frame(v(-1190,287,757)*scale,v(-303,19,0)*scale,39,-.032);
            b.sun=norm3(v(-.64,.57,.84));
        }
        if(n==3)b.frame(v(1593,-41,137)*scale,X*377*scale,55,0);
        if(n==4)b.frame(v(20,5010,37)*scale,O,15.5,0,-Z);
        if(n==5)b.frame(v(614,54,487)*scale,v(422,23,20)*scale,52,.025);
        if(n==6)b.frame(v(-21,238,414)*scale,v(104,46,117)*scale,69,-.09);
        if(n<=6){
            b.obj(m,{},Q{0,.17,0,small?142.f:70.f});
            if(!small)b.obj(OUTFIT,{},Q{0,.17,0,70});
        }else{
            V strike=small?Riposte::breach:Counterfire::impact;
            b.split(m,{},strike,norm3(v(.08,-.23,-1)),3,small?35:76,small?26:54);
            b.frame(strike+v(n==7?0:n==8?313:-279,103,536)*scale,strike,63,0);
            b.light(strike+Z*117*scale,v(1.01,.462,.231),146*scale);
        }
        return b;
    }
    Stage a(t);
    if(test>=5){
        int id=test<=7?KET:test<=9?SYFON:test<=12?STALWART:test<=15?MARATHON:test<=18?LONGSWORD:test<=21?PELICAN:test<=24?BOARDER:SERAPH;
        float length[]={1336,1782,5346,478,1192,64.1,62,1,1,1,1,33,1,30};
        float l=length[id];
        int view=test<=7?(test-5):test<=9?(test-8):(test-10)%3;
        if(id==PELICAN){Battle b(t);Sea::pelican(b,{},0,2,.8);a=b;}else a.obj(id,{},Q{.21,1,0,142});a.span=.64*l;
        if(!view){
            a.frame(v(.53,.52,.94)*l,O,50,.11);
            a.sun=norm3(v(.27,.68,-.73));
            a.world(-.84,-1.4,.47f,.38,.33);
        }
        if(view==1){
            a.frame(v(-.42,-.14,1.31)*l,O,45,-.183);
            a.sun=norm3(v(.19,.64,.55));
            a.world(1.0,-.8,.44f,.47,.19);
        }
        if(view==2){
            a.frame(v(.72,.06,.16)*l,X*l*.165,63,.072);
            a.sun=norm3(v(.11,.7,-.8));
            a.world(-.1,-1.02,.73f);
        }
        return a;
    }
    a.obj(CAIRO,{},Q{.2,1,0,142});
    a.frame({1550,360,930},{0,60,0},75,-.37);
    a.world(-.4,-1.9,.85f,.64f,.29f);
    if(test==2){
        a.frame({156,810,95},{0,639,0},69,-.5);
        a.world(.3,-.98,.72);
        a.sc={0,600,0};a.span=250;
    }
    if(test==3){
        a.frame({475,168,175},{92,53,100},68,.19);
        a.world(.06,-.22,.59f);
        a.span=488;
    }
    if(test==4){a.frame({0,0,1},O,33);a.world(0,-.19,.21,.7,.18);a.placements.clear();a.sun=norm3(V{-.85f,.15f,.44f});}
    return a;
}



