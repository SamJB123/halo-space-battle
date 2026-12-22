// A piece of the identification band and two torn induction rails.
// Its exterior face keeps the orientation and pitch of the Moncton lettering.
void tornBelt(){
    Rng g(7131);
    slab({-21,2,1},{64,53,13},DARK,.2,.79);
    slab({34,3,1},{44,52,12},STEEL,.27,.58);
    slab({-21,3,6},{63,47,8},PLATE,.09);
    slab({34,3,6},{43,47,8},PLATE,.1);
    label({-21,4,10.2},X*54,-Y*14,2,STENCIL,.84);
    label({34,4,10.2},X*29,-Y*15,1,STENCIL,.84);
    for(int j:{-1,1}){
        float y=22*j+3;
        box(v(3,y,10),{91,1.23,.31},OXIDE);
        for(int i=-5;i<=5;i++)box(v(i*8,y-3*j,10),{6.1,.43,.27},i==1?STRIPE:DARK);
        for(int k=-2;k<=1;k++){
            float h=g.sym(17),b=g.sym(16);
            V from=v(-65+h,y+k*1.31,-9+k*4),to=v(73+b,y+k*1.31,-9+k*4);
            bar(from,to,2.1,2.1,k==-2?BLACK:STEEL);
            V a=to;
            for(int i=0;i<6;i++){
                V c=a+v(3,g.sym(1.5)+i*j*.35,g.sym(2)+i*.74);
                bar(a,c,1.81,2.22,i>3?DARK:STEEL);
                a=c;
            }
        }
    }
    for(int i=0;i<13;i++){
        float x=-54+9*i;
        box(v(x,3,-13),{4.62,42,12},DARK);
        for(int j=0;j<5;j++)slab(v(x,18-j*8,-19),{7,6,5},j%3?BLACK:STEEL,.25);
        rod(v(x,-21,-22),v(x,24,-22),.52,OXIDE);
    }
    for(int i=0;i<83;i++){
        float j=g.i(2)*2-1;
        V p=v(-55+113*g.f(),3+j*21,g.sym(9));
        int k=g.i(5);
        V n=v(g.sym(3),j*g.f(.4,5),g.sym(3));
        float w=g.f(.15,1.1);
        for(int h=0;h<=k;h++){
            V e=p+n;
            bar(p,e,w,w*1.3,i%6?STEEL:OXIDE);
            if(i%18==0&&h==k)box(e,W*.63,HOT);
            p=e;n+=g.box(W*.81);
        }
    }
    for(int j:{-1,1})for(int i=0;i<144;i++){
        V a=v(j*g.f(53,62),g.sym(21),g.sym(9));
        box(a,v(g.f(.31,8),g.f(.7,4.3),g.f(.74,3.48)),i%7?DARK:BLACK,.83,axis(g.dir(),g.sym(.83)));
    }
}
