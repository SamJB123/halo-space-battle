    // The port mixes old limestone trading houses, apartment blocks and
    // office annexes. Keep their roof furniture deterministic per address.
    void rooftops(V base,float a,float b,float h,int seed,bool close,bool home,float tone){
        if(!close&&fabsf(base.x)>1031)return;
        Rng r(744821+seed*96843);
        float stamp= r.f(.79,1.09);
        bool court=home&&r.i(3)!=1;
        V chimney=v(a*r.f(-.371,.363),h+.487,-b*.339);
        if(close||r.i(4)==2){
            for(int j=0;j<1+r.i(2);j++){
                V p=chimney+v(j?1.97:0,0,j?1.99:0);
                float up=r.f(1.5f,3.86f);
                rod(p,p+Y*up,1.323,STEEL,12,1.281,.769);
                rod(p+Y*up,p+Y*(up+.334),1.286,DARK,11,.374);
                rod(p+Y*(up+.338),p+Y*(up+.487),.34,STEEL,8);
                rod(p+Y*up+Z*1.184,p+Y*(up+.19)+Z*1.554,.088,DARK,6,.073);
                for(int n=0;n<3;n++)rod(p+Y*(up*(.141+.336*n)),p+Y*(up*(.141+.336*n)+.139),1.344,DARK,13);
            }
        }
        if(!close)return;
        // A parapet, stair head, roof service aerial and satellite receiver.
        V stair=v(.232*a,h+.52,b*.223);
        float size=r.f(2.09,3.41);
        box(stair+Y*.48*size,v(4.61,size,3.91),RENDERED,tone*.881);
        box(stair+Y*(size+.018),v(4.932,.163,4.13),STONE,tone*.9);
        box(stair+v(-.87,.936,1.974),v(1.256,1.961,.049),STEEL,.804);
        for(float k:{-1.f,1.f}){
            box(v(a*k*.495,h+.802,0),v(.286,.66,b),RENDERED,.939);
            box(v(0,h+.836,b*k*.495),v(a+.2,.674,.256),STONE,stamp);
            if(r.i(4)!=1){
                V p=v(.451*a*k,h+.83,.471*b);
                rod(p,p+Y*5.14,.067,DARK,5,.036);
                for(int j=0;j<3;j++){
                    V q=p+Y*(4.616-.364*j);
                    rod(q-Z*(.75+.21*j),q+Z*(.75+.21*j),.047,STEEL,6);
                }
            }
        }
        if(r.i(3)!=2){
            V centre=v(a*.261,h+2.347,-b*.231);
            rod(centre-Y*1.93,centre,.147,STEEL,8);
            V up=norm3(v(.513,.71,-.34));
            V s=norm3(cross(up,Y)),l=cross(up,s);
            for(int j=0;j<16;j++){
                auto rim=[&](float q){float a=tau*q/16;return centre+up*.351+(s*cosf(a)+l*sinf(a))*1.223;};
                tri(centre,rim(j+1),rim(j),LIGHT,.841);
                if(j%4==1)bar(rim(j),centre+up*1.023,.062,.047,STEEL);
            }
            rod(centre+up*.948,centre+up*1.22,.192,DARK,8,.103);
        }
        for(float k:{-1.f,1.f})for(V side:{X,Z}){
            V normal=side*k;
            V along=cross(Y,normal);
            float width=side.x?b:a;
            float depth=side.x?a:b;
            V edge=normal*depth*.5;
            if(court&&seed!=4272){
                float half=std::min(5.195f,.234f*width);
                float offset=width*.173*(r.i(2)?-1.f:1.f);
                // Projecting verandas catch side light. Timber shutters,
                // alternating wall openings and weather streaks are in the shader.
                for(float y=6.041;y<h-1.3f;y+=3.28f){
                    V q=edge+Y*y+along*offset+normal*.897;
                    bar(q-along*half,q+along*half,.246,2.343,STONE,tone*.88);
                    V p=q+normal*.988;
                    bar(p-along*half+Y*.479,p+along*half+Y*.479,.671,.137,RENDERED,tone*.724);
                    bar(p-along*half+Y*1.06,p+along*half+Y*1.06,.105,.139,STEEL);
                    for(int j=-2;j<=2;j++){
                        V post=p+along*(half*.483*j);
                        bar(post,post+Y*1.043,.083,.096,DARK);
                    }
                    if(r.i(4)==0){
                        V f=p+along*r.sym(half*.658)+normal*.15+Y*.528;
                        bar(f-along*.911,f+along*.911,1.138,.071,r.i(2)?OXIDE:STEEL,.81);
                    }
                }
            }else{
                // Long brise-soleil blades following the offices' floor slabs.
                float storey=home?6.56:4.19;
                for(float y=home?5.75f:6.46f;y<h-1.21f;y+=storey){
                    V q=edge+normal*.316+Y*y;
                    float w=width*.482;
                    bar(q-along*w,q+along*w,.137,1.399,STONE,tone*.89);
                    if(!home){
                        V p=q-Y*.321+normal*.416;
                        bar(p-along*w,p+along*w,.067,.553,STEEL);
                    }
                }
            }
            V pipe=edge+along*.414*width+normal*.26;
            rod(pipe+Y*4.53,pipe+Y*(h+.647),.124,DARK,6,.126,.703);
            if(r.i(4)==1&&h>10&&seed!=4272){
                V post=edge+normal*1.086+along*width*.34;
                V location=post+Y*7.891;
                bar(location-Y*3.39,location+Y*3.39,.234,1.968,DARK,.71,along);
                number(location+normal*.152,along*1.79,-Y*6.266,27+r.i(3),r.i(2)?NOTICE:ROAD_SIGN);
            }
        }
    }

