    void depot(){
        // The seaward end of the market. The last metre of the unloading
        // gallery and the concrete blocks across the drive are separate.
        box(v(151,-.166,-114.26),v(176,.304,98.52),TARMAC,.888);
        for(int j=0;j<11;j++){
            V o=v(78+j*12.4,0,-87.62);
            box(o+Y*.003,v(.071,.014,17.718),PAINTLINE,.771);
            box(o+Z*8.857,v(12.33,.014,.108),PAINTLINE,.716);
            box(o+v(6.17,.17,6.92),v(2.4,.369,.526),STONE,.651);
        }
        for(int j=0;j<9;j++){
            V m=v(71,0,-106.2)+v(17.3*j,0,0);
            box(m,v(9.1,.009,.118),PAINTLINE,.719);
        }
        rooftop(v(91.104,0,-151.064),27.442,22.614,36.8,4272,true);
        four(v(90.31,8.328,-139.13),v(28.42,16.61,1.13),BLOCKWORK,STONE,.818);
        for(int i=0;i<5;i++){
            box(v(78.977+5.713*i,4.52,-138.407),v(4.91,8.513,.513),SHUTTERED,.57);
            box(v(78.977+5.713*i,9.1,-138.18),v(1.124,.184,.247),LAMP,.492);
        }
        box(v(88.04,12.027,-136.551),v(25.693,.911,3.901),STONE,.877);
        box(v(88.04,12.154,-134.567),v(25.64,.296,.127),STRIPE,.815);
        for(int i=0;i<9;i++){
            V p=v(76.104+i*2.947,11.72,-138.27);
            bar(p-Y*1.83,p+Z*3.431,.217,.283,STEEL);
            rod(p+Z*3.606+Y*.632,p+Z*3.606+Y*1.784,.064,STEEL);
        }
        rod(v(76.11,13.503,-134.671),v(99.717,13.503,-134.671),.076,DARK);
        number(v(90.425,14.489,-138.49),X*18.418,-Y*3.76,8,NOTICE);
        for(int j=0;j<=7;j++){
            V p=v(78.18+j*3.456,17.22,-138.667);
            box(p,v(.436,2.3,.261),STEEL);
        }
        // Processed freight and gantry on the far side of the apron.
        for(int i=0;i<3;i++){
            box(v(132+12*i,1.194,-155.61),v(11.896,2.43,2.441),i==0?STEEL:OXIDE,.724);
            for(int j=0;j<33;j++)box(v(126.39+i*12+j*.351,1.194,-154.386),v(.158,2.13,.176),DARK,.571);
        }
        for(int i=0;i<6;i++){
            V p=v(202,0,-156+i*9.22);
            box(p+Y*3.64,v(.61,7.28,.641),STONE);
            box(p+Y*6.79,v(.74,.33,9.22),DARK);
        }
        number(v(201.39,4.794,-126.73),Z*18,-Y*3.41,6,NOTICE);
        for(int i=0;i<2;i++){
            V a=v(116.47+36*i,.216,-152.94);
            rod(a,a+Y*14.169,.207,DARK);
            bar(a+Y*14.13,a+Y*14.716+Z*4.671,.252,.161,STEEL);
            slab(a+Y*14.718+Z*4.44,v(.656,.281,1.462),STEEL,.16);
            box(a+Y*14.566+Z*4.41,v(.577,.036,1.273),LAMP,.402);
        }
    }
    void lintel(){
        box(v(0,-.145,-1.981),v(3.744,.911,3.958),STONE,.891);
        box(v(0,.006,-.117),v(3.739,.297,.234),STRIPE,.918);
        for(float s:{-.8f,.8f}){
            V q=v(s,0,-.113);
            bar(q-Y*.44,q-Y*1.727-Z*3.491,.214,.249,STEEL);
            rod(q+Y*.22,q+Y*1.327,.074,DARK);
        }
        rod(v(-1.78,1.328,-.113),v(1.768,1.328,-.113),.067,DARK);
    }
    void bollard(){
        // One metre of the dividing wall. The separate courses can be
        // followed from every viewpoint and start moving on contact.
        box(v(.926,2.105,0),v(1.852,4.207,1.093),STONE,.831);
        box(v(.948,4.314,0),v(1.876,.194,1.092),STONE,.711);
        box(v(.041,3.718,0),v(.078,.123,1.091),LANE,.814);
        for(float h:{.559f,2.733f})rod(v(.011,h,0),v(-.002,h,0),.036,BLACK,6);
    }

