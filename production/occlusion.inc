    // Draw the two actual yard models into separate parts of a voxel
    // atlas. A mip cone over a point on the plating estimates how much of
    // the environment can be seen through the structures above it. Stored in
    // ship space so it is invariant to camera speed, distance and motion blur.
    Texture yardVolume(const vector<Mesh>& models){
        constexpr int nx=704,ny=256,nz=448;
        vector<uint8_t> grid(size_t(nx)*ny*nz,0);
        auto sample=[&](V c){
            int x=int(c.x),y=int(c.y),z=int(c.z);
            if(unsigned(x)<nx&&unsigned(y)<ny&&unsigned(z)<nz)
                grid[(z*ny+y)*nx+x]=255;
        };
        for(int m:{MARATHON,OUTFIT,STALWART}){
            auto& data=models[m*3].verts;
            bool small=m==STALWART;
            float scale=small?1.25f:.5f;
            V offset=v(nx*.5f,ny*.5f,nz*(small?.75f:.25f));
            for(size_t i=0;i<data.size();i+=3){
                auto type=int(data[i].attrib.z);
                if(type>=20)continue;
                V a=data[i].p*scale+offset;
                V b=data[i+1].p*scale+offset;
                V c=data[i+2].p*scale+offset;
                // Walk rows perpendicular to the longest side.
                float u=length_squared(b-a),v0=length_squared(b-c),w=length_squared(c-a);
                if(v0>u&&v0>w)std::swap(a,c);
                else if(w>u)std::swap(c,b);
                V edge=b-a;
                int h=1+int(1.7f*length(cross(norm3(edge),c-a)));
                for(int j=0;j<=h;j++){
                    float t=float(j)/h;
                    V start=a+(c-a)*t;
                    V run=edge*(1-t);
                    int width=1+int(1.45*length(run));
                    V per=run/float(width);
                    for(int k=0;k<=width;k++)sample(start+per*float(k));
                }
            }
        }
        Texture vol=tex(nx,ny,MTLPixelFormatR8Unorm,false,true,nz,true);
        [vol replaceRegion:MTLRegionMake3D(0,0,0,nx,ny,nz) mipmapLevel:0 slice:0 withBytes:grid.data() bytesPerRow:nx bytesPerImage:nx*ny];
        auto cmd=[queue commandBuffer];auto blit=[cmd blitCommandEncoder];
        [blit generateMipmapsForTexture:vol];[blit endEncoding];[cmd commit];
        return vol;
    }
