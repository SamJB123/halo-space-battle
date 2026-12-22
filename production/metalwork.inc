    // Limb plates are pressed around a rounded mandrel. The exponent
    // controls the square shoulder of a plate independently of the seam.
    void formed(std::initializer_list<Sect> cross,int m=OLIVE,float strength=1,int count=32,float k=.905){
        Pattern p;
        if(lod>0)count=std::max(12,count/2);
        for(auto sec:cross){
            Row r;
            auto q=[&](float a){
                return copysignf(powf(fabsf(a),sec.ch),a);
            };
            for(int j=-1;j<=count+1;j++){
                float phi=tau*(j+.5)/count;
                r.push_back(v(sec.y+sec.h*.5*q(cosf(phi)),sec.x,sec.z+sec.w*.5*q(sinf(phi))));
            }
            p.push_back(r);
        }
        skin(p,m,strength,k);
        for(int end:{0,1}){
            auto& edge=end?p.back():p.front();
            auto& s=end?*(cross.end()-1):*cross.begin();
            for(int i=0;i<count;i++)tri(v(s.y,s.x,s.z),edge[i],edge[i+1],m,strength*.86);
        }
    }
    // A pattern is laid out at actual millimetre scale. Cross sections share
    // vertices. Fillet normals wrap the light around the radiused cut edges.
    using Row=vector<V>;
    using Pattern=vector<Row>;
    void mm(std::function<void()> work){
        size_t first=verts.size();work();
        for(size_t j=first;j<verts.size();++j)verts[j].p*=.001f;
    }
    // Fit broad contours without losing the fillet normals cut into each
    // casting. Transform surface normals by the cofactor of the fit.
    template<class F> void fit(size_t at,F contour){
        for(;at<verts.size();at++){
            auto& a=verts[at];V p=a.p;
            auto axis=[&](V e){return contour(p+.125f*e)-contour(p-.125f*e);};
            V x=axis(X),y=axis(Y),z=axis(Z);
            a.p=contour(p);
            V n=cross(y,z)*a.n.x+cross(z,x)*a.n.y+cross(x,y)*a.n.z;
            if(length_squared(n)>1.e-14f)a.n=norm3(n);
        }
    }
    void pair(std::function<void()> work){
        auto t=verts.size();
        work();size_t stop=verts.size();verts.reserve(stop*2-t);
        for(;t<stop;t++){
            Vertex a=verts[t];a.p.z=-a.p.z;a.n.z=-a.n.z;verts.push_back(a);
        }
    }
    void skin(const Pattern& f,int m=OLIVE,float val=1,float sharp=.81,bool edge=false){
        int h=f.size(),w=f[0].size();
        vector<vector<V>> nor(h,Row(w));
        for(int i=0;i<h-1;i++)for(int j=0;j<w-1;j++){
            V d1=f[i+1][j+1]-f[i][j],d2=f[i+1][j]-f[i][j+1];
            nor[i][j]=norm3(cross(d1,d2));
        }
        for(int i=0;i<h-1;i++)for(int j=0;j<w-1;j++){
            V p=nor[i][j];
            auto add=[&](int x,int y){
                V n=O;
                for(int a=std::max(0,x-1);a<std::min(x+1,h-1);a++)
                    for(int b=std::max(0,y-1);b<std::min(y+1,w-1);b++){
                        V k=nor[a][b];
                        if(dot(k,p)>sharp)n+=k;
                    }
                float e=edge&&(x==0||x==h-1||y==0||y==w-1)?1:0;
                if(m==OLIVE){
                    float rim=0;
                    for(int a=std::max(0,x-1);a<std::min(x+1,h-1);a++)
                        for(int b=std::max(0,y-1);b<std::min(y+1,w-1);b++)
                            rim=std::max(rim,1-dot(nor[a][b],p));
                    e=std::max(e,std::min(.397f,.42f*rim));
                }
                vertex(f[x][y],norm3(n),m,val,{2+e,0});
            };
            add(i,j);add(i,j+1);add(i+1,j+1);
            add(i,j);add(i+1,j+1);add(i+1,j);
        }
    }
    void path(const Row& r,float radius,int m,float val=1,int steps=7){
        for(int j=1;j<r.size();j++){
            if(length_squared(r[j-1]-r[j])>.0001f)
                rod(r[j-1],r[j],radius,m,steps,-1,val);
        }
    }
    // Domed pressed panel. Convex perimeter, backing off along the inside
    // of the armour. Radius and edge treatment are independent of thickness.
    void pressed(Row ring,V into,float roll=1.38,int m=OLIVE,float val=1,float swell=0){
        V center=O;for(V p:ring)center+=p;center/=ring.size();
        V normal=-norm3(into);
        int n=ring.size();
        Row rim,side,top,base;
        for(V p:ring){
            V inward=norm3(center-p);
            rim.push_back(p);
            side.push_back(p-normal*roll*.68);
            top.push_back(p+inward*roll);
            base.push_back(p+into);
        }
        auto strip=[&](const Row& a,const Row& b,float k1,float k2,float curve,float shade){
            for(int j=0;j<n;j++){
                int l=(j+1)%n;
                V u=norm3(cross(b[j]-a[j],a[l]-a[j]));
                V out=norm3((a[j]+a[l])*.5-center);
                V fn=dot(u,out)<0?-u:u;
                auto pt=[&](V p,V q,float k){vertex(p,q,m,val*shade,{2+k,0});};
                V na=norm3(fn*(1-curve)+normal*curve),nb=norm3(fn*(1-.81f*curve)+normal*(.81f*curve));
                pt(a[j],na,k1);pt(a[l],na,k1);pt(b[l],nb,k2);
                pt(a[j],na,k1);pt(b[l],nb,k2);pt(b[j],nb,k2);
            }
        };
        strip(top,rim,.34,.91,.27,1.04);strip(rim,side,1,.62,.122,.94);strip(side,base,.66,0,0,.85);
        auto fan=[&](Row& points,V c,bool back){
            for(int j=0;j<n;j++){
                auto a=points[j],b=points[(j+1)%n];V u=norm3(cross(a-c,b-c));
                u*=dot(u,normal)<0?-1:1;
                auto pt=[&](V p,float e){vertex(p,norm3(u*.18+normal*.82+norm3(p-c)*(.061*swell*e)),m,val*(back?.61:1),{2+e,0});};
                pt(c,0);pt(a,back?0:.24);pt(b,back?0:.24);
            }
        };
        fan(top,center+normal*swell,false);fan(base,center+into,true);
    }
    void sockets(V p,V along,float r1=4.f){
        if(lod==2)return;
        rod(p-along*2,p+along*.41,r1*1.4,UNDERSUIT,18);
        rod(p,p+along*.73f,r1,TITANIUM,12,-1,.68);
        rod(p+along*.72,p+along*.78,r1*.47,UNDERSUIT,6);
    }


