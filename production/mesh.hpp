#pragma once
#include "math.hpp"
// Material numbers are also used in shade.metal.
enum Material { PLATE=0, LIGHT=1, DARK=2, BLACK=3, STEEL=4, OXIDE=5, STRIPE=6, GLASS=7, GRID=8,
    COV=10,SHELL=11,SKIN=12,GILL=13,VANE=14,
    LAMP=20,AMBER=21,RED=22,BLUE=23,PLASMA=24,COIL=25,ENGINE=26,PORT=27,HOT=28,JADE=29,
    STENCIL=30,SIGN=31,GLYPH=32, FEED=33, CITY=34, AERO=35, CHERSHI=36, FPANEL=37, CIRCUIT=38, HAZARD=39, LATCH=40, COUNTER=41, EAGLE=42, ROUNDEL=43, OLIVE=44, WEAVE=45, VISOR=46, TITANIUM=47, RIDGE=48, UNDERSUIT=49, HUD=50,
    OCEAN=51,TARMAC,RENDERED,OFFICE,BLOCKWORK,SHUTTERED,STONE,COAST_SIGN,PINNA,BARK,PAINTLINE,BANDGLASS,LANE,
    HIGHWAY,ROAD_SIGN,NOTICE,TRANSFERS,
    SLEEVE=68,SILL=69,MANIFOLD=70,PLENUM=71,INTAKE=72,CASING=73,QUILL=74,TIP=75,CHARGE_FIBRE=76,
    DECK_PLATE=77,INSET=78,BURNISHED=79,GUARD=80,ANTISLIP=81 };
struct Mesh {
    string name;
    vector<Vertex> verts;
    Rng r;
    Pose frame;
    int lod;
    Mesh(string n,int l=0):name(n),r(813),lod(l){}
    void group(Pose a,std::function<void()> fn){Pose save=frame;frame=frame*a;fn();frame=save;}
    void vertex(V p,V n,int m,float value=1,UV uv={0,0}){verts.push_back({frame*p,frame.b*n,{uv.x,uv.y,(float)m,value}});}
    void tri(V a,V b,V c,int m,float value=1){V n=norm3(cross(b-a,c-a));vertex(a,n,m,value);vertex(b,n,m,value);vertex(c,n,m,value);}
    void quad(V a,V b,V c,V d,int m,float value=1,UV u={0,0},UV w={1,1}){
        V n=norm3(cross(b-a,d-a));
        vertex(a,n,m,value,u);vertex(b,n,m,value,{w.x,u.y});vertex(c,n,m,value,w);
        vertex(a,n,m,value,u);vertex(c,n,m,value,w);vertex(d,n,m,value,{u.x,w.y});
    }
    void grid(int nx,int ny,int mat,std::function<V(float,float)> f,float val=1){
        auto pt=[&](int i,int j){
            float x=i/float(nx),y=j/float(ny);
            const float e=.0003;
            V a=f(sat(x+e),y)-f(sat(x-e),y),b=f(x,sat(y+e))-f(x,sat(y-e));
            V n=norm3(cross(a/e,b/e));
            return Vertex{frame*f(x,y),frame.b*n,{x,y,float(mat),val}};
        };
        vector<Vertex> last(nx+1),now(nx+1);
        for(int j=0;j<=ny;j++){
            for(int i=0;i<=nx;i++){
                now[i]=pt(i,j);
                if(i&&j)verts.insert(verts.end(),{last[i-1],last[i],now[i],last[i-1],now[i],now[i-1]});
            }
            swap(last,now);
        }
    }
    void box(V center,V size,int m=PLATE,float value=1,Basis b=ID){
        V a=b.x*size.x*.5f,c=b.y*size.y*.5f,d=b.z*size.z*.5f;
        for(float k:{-1.f,1.f}){
            V p=center+k*a;quad(p-c-d,p+c-d,p+c+d,p-c+d,m,value);
            p=center+k*c;quad(p-a-d,p+a-d,p+a+d,p-a+d,m,value);
            p=center+k*d;quad(p-a-c,p+a-c,p+a+c,p-a+c,m,value);
        }
    }
    // Octagonal section, with optional non-uniform taper. The longitudinal axis is local X.
    struct Sect {float x,y,z,h,w,ch=.24f;};
    void beam(std::initializer_list<Sect> prof,int m=PLATE,float value=1){
        V last[8];
        int j=0;
        for(auto a:prof){
            float h=a.h*.5f,w=a.w*.5f,e=a.ch*std::min(h,w),x=a.x;
            V f[8]={{x,h,w-e},{x,h-e,w},{x,-h+e,w},{x,-h,w-e},{x,-h,-w+e},{x,-h+e,-w},{x,h-e,-w},{x,h,-w+e}};
            for(auto &p:f)p+=Y*a.y+Z*a.z;
            if(j==0||j==int(prof.size())-1)for(int i=1;i<=6;i++)tri(f[0],f[i],f[i+1],m,value);
            if(j)for(int i=0;i<8;i++){int k=(i+1)%8;quad(last[i],last[k],f[k],f[i],m,value);}
            std::copy(f,f+8,last);j++;
        }
    }
    void slab(V c,V size,int m=PLATE,float bevel=.22f,float value=1,Basis b=ID){
        if(lod>=2){box(c,size,m,value,b);return;}
        float e=.5f*bevel*std::min({size.x,size.y,size.z}),x=size.x*.5f;
        group({c,b},[&](){
            if(bevel<.005f)box(O,size,m,value);
            else beam({{-x,0,0,size.y-e,size.z-e,bevel*.65f},{-x+e*.55f,0,0,size.y,size.z,bevel},{x-e*.55f,0,0,size.y,size.z,bevel},{x,0,0,size.y-e,size.z-e,bevel*.65f}},m,value);
        });
    }
    void rod(V a,V b,float radius,int m=STEEL,int sides=8,float end=-1,float value=1,bool caps=true,float offset=0){
        V d=norm3(b-a),t=tangent(d),u=cross(d,t);
        if(end<0)end=radius;
        for(int i=0;i<sides;i++){
            float k=offset+i*tau/sides,l=k+tau/sides;V n=cosf(k)*t+sinf(k)*u,o=cosf(l)*t+sinf(l)*u;
            V p=a+radius*n,h=a+radius*o,g=b+end*o,f=b+end*n;
            quad(p,h,g,f,m,value);
            if(caps){tri(a,p,h,m,value);tri(b,g,f,m,value);}
        }
    }
    void bar(V a,V b,float h,float w,int m=STEEL,float val=1,V top=Y){
        box((a+b)*.5f,v(length(b-a),h,w),m,val,face(b-a,top));
    }
    void ell(V c,V size,int m,int k=24,float value=1,Basis b=ID){
        grid(k,k/2,m,[&](float u,float t){float a=u*tau,l=(t-.5f)*(PI-.0002f);return c+b*(size*v(sinf(l),cosf(a)*cosf(l),sinf(a)*cosf(l))*.5f);},value);
    }
    void ring(V c,Basis b,float radius,float thickness,float h,int count,int m,float gap=.01f,float val=1){
        for(int i=0;i<count;i++){
            float a=i*tau/count;Basis d=b*ry(a);
            box(c+d.x*radius,v(thickness,h,2*radius*tanf(PI/count)*(1-gap)),m,val,d);
        }
    }
    void label(V c,V right,V down,int line,int mat=STENCIL,float val=1){
        V p=c-(right+down)*.5f;
        quad(p,p+right,p+right+down,p+down,mat,val,{0,line/16.f},{1,(line+1)/16.f});
    }
    // Markings sit on the sloped face of each individual hull panel.
    // Right reads correctly from the outside on both sides of the ship.
    void paint(V c,V right,V down,int kind=EAGLE,float val=.84){
        V p=c-(right+down)*.5f;
        quad(p,p+right,p+right+down,p+down,kind,val,{0,0},{1,1});
    }
    void panel(V a,V right,V down,int m=PLATE,float factor=1){
        V n=norm3(cross(right,down));float w=length(right),h=length(down);
        Basis b={norm3(right),norm3(down),n};
        int nx=std::max(1,int(w/22)),ny=std::max(1,int(h/14));
        for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
            float e=r.f(.3,1.4)*factor;
            V p=a+right*((i+.5f)/nx)+down*((j+.5f)/ny);
            box(p,v(w/nx*.976f,h/ny*.945f,e),m,r.f(.72,1.15),b);
        }
    }
};



