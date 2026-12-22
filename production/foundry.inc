    // Plate outlines are laid out in elevation in metres. Each strake can
    // have its own cant. A rolled edge catches light without a painted line.
    struct Corner{float x,y;};
    using Outline=std::initializer_list<Corner>;
    void cheek(float k,float width,float depth,Outline path,int mat=PLATE,
               float level=1,float lip=2.1f,float slope=0,float hinge=0,float taper=0){
        // Immutable layout. Compute all mitres on the original canted plane.
        // The old successive bevels used a corner already lowered by its
        // neighbour, warping the centre of the pressing.
        V b[40],back[40],in[40],offset[40],front[40],shoulder[40];
        int N=(int)path.size();
        assert(N>=3&&N<40);
        int j=0;
        for(auto p:path)b[j++]=v(p.x,p.y,k*(width+(p.y-hinge)*slope+p.x*taper));
        V normal=norm3(v(-taper,-slope,k));
        float area=0;
        for(int i=1;i+1<N;i++)area+=dot(normal,cross(b[i]-b[0],b[i+1]-b[0]));
        float turn=area<0?-1.f:1.f;
        for(int i=0;i<N;i++){
            V along=b[(i+1)%N]-b[i];
            in[i]=turn*norm3(cross(normal,along));
        }
        float bevel=lod==2?0.f:std::min(depth*.49f,lip);
        for(int i=0;i<N;i++){
            V u=in[i],h=in[(i+N-1)%N];
            offset[i]=(u+h)/std::max(.067f,1.f+dot(u,h));
        }
        for(int i=0;i<N;i++){
            int n=(i+1)%N;
            V edge=b[n]-b[i];
            float pinch=dot(norm3(edge),offset[i]-offset[n]);
            if(pinch>0)bevel=std::min(bevel,.83f*length(edge)/pinch);
        }
        for(int i=0;i<N;i++){
            back[i]=b[i]-k*Z*depth;
            shoulder[i]=b[i]-k*Z*bevel*.73f;
            front[i]=b[i]+bevel*offset[i];
        }
        // Roll the existing chamfer across its width. Its span, bearing
        // surface and the silhouette at both ends of the strake stay fixed.
        for(int i=0;i<N;i++){
            int next=(i+1)%N;
            quad(back[i],back[next],shoulder[next],shoulder[i],mat,level*.74f);
            if(bevel<=0)continue;
            int count=lod?2:5;
            auto at=[&](int h,int p){
                float t=float(p)/count;
                V pos=shoulder[h]*sq(1-t)+b[h]*(2*t*(1-t))+front[h]*sq(t);
                V gradient=(b[i]-shoulder[i])*(1-t)+(front[i]-b[i])*t;
                V n=norm3(cross(b[next]-b[i],gradient))*turn;
                // Along the bevel in metres, then the sampled arc. Use
                // an unused coordinate range distinct from the decals.
                vertex(pos,n,mat,level*(.74f+.26f*t),
                       UV{4.f+length(b[h]-b[i]),t});
            };
            for(int p=0;p<count;p++){
                at(i,p);at(next,p);at(next,p+1);
                at(i,p);at(next,p+1);at(i,p+1);
            }
        }
        // Several cheek plates have concave corners. An ear-clipped cap
        // does not grow a false triangle across a re-entrant opening.
        auto cap=[&](V* pt,bool outside){
            int ids[40],left=N;
            for(int i=0;i<N;i++)ids[i]=i;
            auto area2=[&](int i,int j,int f){return turn*dot(normal,cross(pt[j]-pt[i],pt[f]-pt[i]));};
            while(left>=3){
                int ear=-1;float score=-1;
                for(int k=0;k<left;k++){
                    int l=ids[(k+left-1)%left],a=ids[k],r=ids[(k+1)%left];
                    float A=area2(l,a,r);if(A<1.e-5)continue;
                    bool inside=false;
                    for(int m=0;m<left;m++){
                        int q=ids[m];
                        if(q==l||q==a||q==r)continue;
                        if(area2(l,a,q)>=-.0001f&&area2(a,r,q)>=-.0001f&&area2(r,l,q)>=-.0001f){inside=true;break;}
                    }
                    float value=A/(.0001f+length_squared(pt[r]-pt[l]));
                    if(!inside&&value>score){score=value;ear=k;}
                }
                assert(ear>=0);
                int l=ids[(ear+left-1)%left],a=ids[ear],r=ids[(ear+1)%left];
                if(outside){
                    for(int m:{l,a,r})vertex(pt[m],normal,mat,level,UV{-4.f,0});
                }else tri(pt[l],pt[r],pt[a],mat,level*.62f);
                for(int m=ear+1;m<left;m++)ids[m-1]=ids[m];
                --left;
            }
        };
        cap(front,true);cap(back,false);
    }
    // The same construction for shallow etched metal trays, ribs and rub strips.
    void strip(float k,float w,UV p,UV q0,float width,int mat,float value=1,
               float relief=.69f,float slope=0,float hinge=0){
        V a=v(p.x,p.y,k*(w+(p.y-hinge)*slope));
        V b=v(q0.x,q0.y,k*(w+(q0.y-hinge)*slope));
        V out=norm3(v(0,-slope,k));
        bar(a,b,relief,width,mat,value,out);
    }
    // Raised cover over a dark recessed service channel with navigation lights.
    void race(float k,float w,UV start,UV end,float scale=1,float rake=0,float datum=0,int lamp=BLUE){
        if(lod>=2)return;
        strip(k,w,start,end,2.48*scale,BLACK,.6,.96*scale,rake,datum);
        if(lod)return;
        UV d=end-start;
        strip(k,w+.38f*scale,start,end,1.05*scale,STEEL,.77,.44*scale,rake,datum);
        float extent=length(d);
        for(int j=0;j<extent/42;j++){
            float u=(j+.35f)*42/extent;
            if(u>.86)continue;
            strip(k,w+.56f*scale,start+d*u,start+d*std::min(.97f,u+5.36f/extent),
                  .54*scale,lamp,lamp==BLUE?.334:.257,.38*scale,rake,datum);
        }
    }
    void louver(float k,float w,V center,float pitch,int n,float h,float s=1){
        if(lod>=2)return;
        V a=v(center.x,center.y,w*k);
        box(a,{(n+1)*pitch,h+4,1.1f*s},BLACK,.73);
        if(lod)return;
        for(int i=0;i<n;i++){
            V c=a+X*(i-.5f*(n-1))*pitch+Z*1.01f*k*s;
            slab(c,{pitch*.61f,h,2.94f*s},STEEL,.22,.79f,ry(k*.39));
            box(c+v(.43*pitch,h*.336,k*.22*s),{.135f*pitch,h*.28f,.31f*s},i%6?DARK:BLUE,.21);
        }
    }
    // Open, stepped Marathon nozzle. X increases *into* the ship. Both
    // the chamber and the small return ports have their own recesses.
    // The slotted faces are cut in local coordinates, even on the rotating
    // stern half. Coolant lines stay lit longer than the exhaust.
    void chamber(V p,float radius,bool main,float intensity){
        group({p,ID.scale(W*radius)},[&]{
            int n=lod==2?18:lod==1?32:main?112:56;
            Basis along=rz(PI*.5f);
            auto turn=[&](float x0,float r0,float x1,float r1,int m,float value){
                rod(X*x0,X*(x1==x0?x0+.0001f:x1),r0,m,n,r1,value,false);
            };
            rod(X*.562,X*2.36,1.008,DARK,n,1.08,.88);
            turn(.067,.994,1.574,1.073,STEEL,.74);
            turn(.067,.994,.004,.968,PLATE,.86);
            turn(.004,.968,.013,.936,SILL,1.02);
            turn(.013,.936,.31,.914,SLEEVE,.94);
            turn(.31,.914,.392,.744,SLEEVE,.62);
            turn(.18,.726,.392,.749,SLEEVE,.86);
            turn(.18,.726,.206,.686,SILL,.77);
            turn(.206,.686,.246,.611,SLEEVE,1.12);
            turn(.246,.611,.297,.601,MANIFOLD,intensity);
            turn(.297,.601,.313,.578,SLEEVE,.72);
            turn(.313,.578,.378,.423,SLEEVE,.84);
            turn(.378,.423,.344,.411,SILL,1.13);
            turn(.344,.411,.345,.398,MANIFOLD,1.189*intensity);
            turn(.345,.398,.419,.382,SLEEVE,1.14);
            turn(.419,.382,.432,.334,MANIFOLD,.49*intensity);
            turn(.432,.334,.493,.328,SLEEVE,.86);
            rod(X*.492,X*.56,.334,PLENUM,n,.349,intensity);
            if(lod>=2)return;
            const int sectors=main?20:16;
            for(int i=0;i<sectors;i++){
                Basis b=rx((i+.5)*tau/sectors);
                V r=b.y;
                float w=2.f*tanf(PI/sectors);
                float h=.811+.113*cosf(i*437.51);
                // Round return ports, half-buried behind the projecting lip.
                V a=X*.214+r*.826;
                int m=lod?8:main?28:14;
                rod(a,a+X*.132,.078,SLEEVE,m,.082,.61,false);
                rod(a,a+X*.005,.078,SILL,m,.067,1.02,false);
                rod(a+X*.005,a+X*.066,.067,SLEEVE,m,.062,.73,false);
                rod(a+X*.066,a+X*.14,.062,INTAKE,m,.057,.74);
                // Three independently machined courses around the hot
                // end of the shroud. The sleeve is visible in the seams.
                // Preserve the real arc length on tapered faces and caps.
                size_t mark=verts.size();
                slab(X*.178+r*1.029,v(.147,.069,w*.981),CASING,.23,h*.91,b);
                slab(X*.564+r*1.032,v(.604,.068,w*.984),CASING,.16,h,b);
                slab(X*.972+r*1.039,v(.187,.066,w*.973),CASING,.27,h*.741,b);
                for(int j=mark;j<verts.size();j++){
                    auto &vtx=verts[j];V d=vtx.p-p;
                    vtx.attrib.x=dot(d,X)/radius;
                    vtx.attrib.y=dot(d,b.z)/(radius*w)+.5f;
                }
                box(X*1.198+r*1.046,{.116,.072,w*.976f},BLACK,.81,b);
                if(lod)continue;
                const float q=i%2?-1:1;
                for(float side:{-1.f,1.f}){
                    V a=X*.82+r*1.067+b.z*(side*w*.365f);
                    box(a,v(.073,.014,.034),DARK,.9,b);
                    box(a+X*.007+r*.009,v(.036,.008,.019),STEEL,1.23,b);
                }
                V pipe=X*.128+r*1.067-b.z*(w*.346*q);
                box(pipe+X*.413,v(.838,.014,.023),BLACK,.68,b);
                rod(pipe+r*.006,pipe+r*.006+X*.831,.007,STEEL,6,.007,.807);
                for(float t:{.023f,.132f,.361f,.502f,.744f}){
                    box(pipe+X*t+r*.009,v(.025,.021,.027),DARK,.97,b);
                    if(main)box(pipe+X*t+r*.021,v(.013,.004,.019),PLATE,1.15,b);
                }
                if(main||i%2){
                    V hinge=X*.966+r*1.073+b.z*(w*.11*q);
                    box(hinge,v(.136,.018,.081),BLACK,.76,b);
                    box(hinge+r*.007,v(.082,.022,.053),STEEL,1.09,b);
                    for(int j=0;j<4;++j)
                        box(hinge+X*(.012*j-.018)+r*.019,v(.006,.005,.042),DARK,.87,b);
                }
                if(main&&i%3){
                    // Stepped ceramic seams just behind the tapered lip.
                    for(int j=0;j<5;++j){
                        V latch=X*.123+r*1.065+b.z*((j-2)*.032);
                        box(latch,v(.016,.007,.027),BLACK,.684,b);
                        box(latch+r*.004,v(.011,.007,.021),STEEL,1.21,b);
                    }
                    V pad=X*.572+r*1.068+b.z*(q*.061);
                    box(pad,v(.277,.009,.071),DARK,.737,b);
                    for(int j=0;j<7;++j)
                        box(pad+r*.008+X*(.034*j-.103),v(.026,.012,.063),j==1&&i%7==0?OXIDE:STEEL,.89,b);
                }
                box(X*.123+r*.941,v(.175,.031,w*.865),SLEEVE,h,b);
                box(X*.035+r*.943,v(.023,.026,w*.888),SILL,h,b);
                box(X*.613+r*1.064,v(.728,.024,.014),DARK,.91,b);
                box(X*.654+r*1.079,v(.47,.01,.009),STEEL,.88,b);
                box(X*.335+r*1.064+b.z*.042,v(.126,.026,.072),DARK,.84,b);
                if(i%2)box(X*.34+r*1.078+b.z*.042,v(.03,.006,.046),PLATE,1.29,b);
                box(X*.253+r*.741,v(.116,.017,.061),BLACK,.86,b);
                box(X*.177+r*.712,v(.044,.035,w*.121),SLEEVE,.84,b);
                for(float k:{-1.f,1.f}){
                    box(X*.212+r*.714+b.z*(k*.042),v(.033,.015,.013),STEEL,.98,b);
                    if(main)box(X*.292+r*.868+b.z*(k*.089),v(.091,.006,.015),DARK,.86,b);
                }
            }
            ring(1.02*X,along,1.053,.068,.091,n,DARK,.037,.81);
            ring(.186*X,along,.713,.026,.014,sectors*2,MANIFOLD,.379,.957);
            ring(.235*X,along,.632,.011,.02,sectors*2,BLACK,.033,.78);
            if(!lod){
                ring(.079*X,along,.997,.022,.062,n,STEEL,.012,.78);
                ring(.219*X,along,.737,.008,.021,sectors*3,SILL,.069,.78);
                ring(.304*X,along,.591,.017,.011,sectors*3,MANIFOLD,.34,.82);
                ring(.382*X,along,.418,.011,.021,sectors*2,STEEL,.096,.91);
                if(main){
                    turn(.334,.417,.336,.392,MANIFOLD,1.087*intensity);
                    turn(.336,.392,.392,.393,SLEEVE,1.07);
                    turn(.324,.422,.326,.417,SILL,.891);
                }
                ring(.436*X,along,.35,.008,.014,sectors*3,DARK,.052,.77);
                for(int i=0;i<sectors*2;i++){
                    Basis b=rx(i*tau/(sectors*2));
                    V r=b.y;
                    box(X*.312+r*.493,v(.057,.132,.012),SLEEVE,.81,b*rz(-.34));
                    box(X*.323+r*.482,v(.031,.019,.009),MANIFOLD,i%2?.59:1.034,b);
                    if(!main)continue;
                    box(X*.37+r*.391,v(.013,.026,.029),SLEEVE,.79,b);
                    box(X*.373+r*.377,v(.032,.024,.007),MANIFOLD,.42,b);
                    box(X*.218+r*.66,v(.008,.058,.017),SLEEVE,.95,b*rz(.44));
                }
            }
            if(!main){
                turn(.439,.286,.445,.271,MANIFOLD,.838);
                turn(.44,.184,.438,.176,MANIFOLD,.923);
                rod(X*.471,X*.511,.126,INTAKE,n,.128,.76);
                return;
            }
            // Central yoke. Feed lines run horizontally behind the stem,
            // two ranks of shutters cross the vertical bus at either end.
            auto part=[&](float x,float y,float z,float dx,float dy,float dz,int m,float val){
                box(v(x,y,z),v(dx,dy,dz),m,val);
            };
            part(.483,0,0,.066,.65,.102,SLEEVE,1.08);
            part(.461,0,0,.069,.211,.224,SLEEVE,.79);
            for(float k:{-1.f,1.f}){
                for(float h:{-1.f,1.f}){
                    part(.448,k*.123,h*.158,.031,.009,.29,SILL,.714);
                    part(.444,k*.19,h*.147,.06,.078,.139,SLEEVE,1.13);
                    part(.447,k*.171,h*.139,.067,.034,.113,MANIFOLD,1.06);
                    part(.432,k*.214,h*.141,.026,.012,.137,MANIFOLD,.94);
                    // The two diagonal outriggers support the horizontal
                    // compression bands. All cross-bars bridge actual rails.
                    bar(v(.418,k*.084,h*.057),v(.418,k*.142,h*.129),.014,.027,MANIFOLD,1.16,X);
                    bar(v(.423,k*.212,h*.197),v(.423,k*.235,h*.222),.012,.031,MANIFOLD,.98,X);
                    part(.444,k*.25,h*.096,.018,.048,.051,SLEEVE,.83);
                    for(int i=0;i<3;i++)
                        part(.428,k*.246,h*(.078+.017*i),.017,.041,.008,MANIFOLD,.749);
                    if(lod)continue;
                    for(int i=0;i<4;i++){
                        part(.458,k*(.034+i*.014),h*.198,.048,.009,.043,SLEEVE,1.26);
                        part(.432,k*(.034+i*.014),h*.198,.006,.004,.033,MANIFOLD,.67);
                        part(.429,k*(.034+i*.014),h*.153,.013,.004,.018,MANIFOLD,.91);
                    }
                }
                part(.401,k*.076,0,.024,.012,.113,MANIFOLD,1.24);
                part(.425,k*.101,0,.047,.037,.109,SLEEVE,.86);
                part(.422,k*.141,0,.027,.041,.119,SLEEVE,1.19);
                part(.406,k*.273,0,.016,.127,.018,MANIFOLD,1.129);
                part(.461,0,k*.101,.085,.252,.013,SILL,1.17);
                for(int i=0;i<3;i++){
                    part(.446,.012f*(i-1),k*.215,.021,.005,.211,SILL,.95);
                    part(.435,.012f*(i-1),k*.214,.014,.002,.211,MANIFOLD,.74);
                    part(.399,k*.111,k*(.008+.013*i),.014,.047,.007,MANIFOLD,.869);
                }
            }
            for(int i=-2;i<=2;i++){
                float w=abs(i)==1?.142:.191;
                part(.408,.023*i,0,.032,.021,w,SLEEVE,.89);
                part(.389,.023*i,0,.014,.014,w*.956,MANIFOLD,abs(i)==1?.73:1.231);
            }
        });
    }

    // Annular, open exhaust. The iris, flow straighteners and central cone sit
    // behind the lip so parallax reveals dark cavities in an oblique view.
    void drive(V p,float radius,bool main,float intensity=1){
        if(radius>19){chamber(p,radius,main,intensity);return;}
        group({p,ID.scale(W*radius)},[&]{
            int n=lod==2?12:lod==1?24:48;
            rod(X*.58,X*2.36,1.01,DARK,n,1.08);
            rod(X*.132,X*1.51,1.016,STEEL,n,1.062,.71,false);
            rod(X*.0,X*.142,.985,PLATE,n,1.016,.88,false);
            rod(O,X*.049,.985,STEEL,n,.899,1.14,false);
            rod(X*.049,X*.589,.899,BLACK,n,.776,.7,false);
            rod(X*.57,X*.604,.79,BLACK,n,.67);
            rod(X*.498,X*.567,.633,ENGINE,n,.63,intensity);
            rod(X*.49,X*.502,.288,BLUE,n,.319,.71);
            for(int i=0;i<(lod>=2?0:main?20:12);i++){
                Basis b=rx((i+.5)*tau/(main?20:12));
                V r=b.y;
                V a=X*.231+r*.832;
                rod(a,a+X*.151,.078,STEEL,8,.094);
                rod(a-X*.013,a,.051,BLUE,8,.054,main?.91:.49);
                box(X*.587+r*1.038,{.871,.048,.222},PLATE,.93,b);
                box(X*1.198+r*1.046,{.112,.072,.26},BLACK,.81,b);
                if(!lod){
                    box(X*.386+r*.792,{.407,.116,.034},DARK,.74,b*rx(.11));
                    box(X*.356+r*1.065,{.32,.021,.073},STEEL,.83,b);
                    box(X*.335+r*.75,{.037,.024,.093},BLUE,.56,b);
                    box(X*.45+r*.614,{.07,.046,.091},BLACK,.55,b);
                }
            }
            if(lod<2){
                Basis along=rz(PI*.5f);
                ring(.041*X,along,.958,.059,.054,n,DARK,.066,.82);
                ring(.436*X,along,.673,.067,.104,n,STEEL,.042,.86);
                ring(.411*X,along,.626,.014,.031,n,BLUE,.12,.43);
                ring(.902*X,along,1.04,.048,.071,n,DARK,.028,.73);
                if(!lod){
                    ring(.178*X,along,1.014,.029,.071,n,STEEL,.052,.88);
                    ring(.37*X,along,.716,.046,.029,n,BLACK,.06,.63);
                    ring(.388*X,along,.711,.029,.019,n,PLATE,.13,1.1);
                }
            }
        });
    }

