// Cut the rendered D77 through two bulkheads. Intersect every triangle
// including its original vertex normals and markings. Leave no empty shells.
inline void bulkhead(Mesh& h,int piece,float x,float direction){
    float y=x>0?-.442:.029;
    float breadth=x>0?5.236:4.111;
    float deep=x>0?4.521:4.262;
    h.slab(v(x+direction*.494,y,0),v(.481,deep,breadth),DARK,.36);
    h.slab(v(x+direction*.263,y,0),v(.121,deep*.73,breadth*.89),STEEL,.27);
    Rng r(62431+piece);
    for(int i=0;i<17;i++){
        float z=breadth*((i%6)/6.f-.418);
        float h0=deep*((i/6)/3.f-.319);
        V q=v(x+direction*.453,y+h0,z);
        h.slab(q,v(r.f(.646,1.183),deep*.264,breadth*.153),i%3?BLACK:DARK,.328);
        h.rod(q+X*direction*.083,q-X*direction*r.f(.536,1.207),.074,i%3?STEEL:OXIDE,7,.104);
        if(r.i(2))h.rod(q-Z*.387,q+X*.057+Z*.221,.041,AMBER,7,.052,.429);
    }
    for(float k:{-1.f,1.f}){
        h.rod(v(x+direction*3.17,y+deep*.382,breadth*.39*k),v(x-direction*.52,y+deep*.39,breadth*.42*k),.121,STEEL,7,.092);
        h.bar(v(x+.016,y+deep*.401,breadth*.407*k),v(x-.059,y-deep*.406,breadth*.411*k),.129,.15,STEEL);
    }
}
inline Mesh divide(int piece,int level){
    Mesh h("Separated D77",level);
    if(level)return h;
    D77::Dropship from("D77");
    from.build();
    auto field=[](V p){return .117f*p.z-.139f*p.y+.219f*sinf(3.38f*p.y+1.521f*p.z)+p.x;};
    for(size_t n=0;n<from.verts.size();n+=3){
        Riven::Polygon whole,a,b,c,d;
        for(int j=0;j<3;j++)whole.append(from.verts[n+j]);
        whole.slice(a,b,[&](V p){return field(p)+5.653f;});
        b.slice(c,d,[&](V p){return field(p)-7.825f;});
        (piece==0?a:piece==1?c:d).fill(&h);
    }
    if(piece<2)bulkhead(h,piece,-5.653f,piece==0?-1.f:1.f);
    if(piece>0)bulkhead(h,piece,7.825f,piece==1?-1.f:1.f);
    return h;
}

