// Pixel-centred reconstruction of the two source reels. Three separate samplers
// retain chroma phase at the original resolution. Smooth bicubic interpolation
// with a small, bounded high-frequency lift, limited-range BT.709 to RGB.
float4 cubicW(float t){
    float a=t*t,b=t*a;
    return float4(-.5*t+a-.5*b,1.-2.5*a+1.5*b,.5*t+2.*a-1.5*b,-.5*a+.5*b);
}
float tap(texture2d<float> src,float2 pt){
    float2 base=floor(pt),f=pt-base;
    float4 x=cubicW(f.x),y=cubicW(f.y);
    float2 scale=1./float2(src.get_width(),src.get_height());
    float2 a=(base-.5)*scale;
    float sum=0.;
    for(int i=0;i<4;i++)for(int j=0;j<4;j++)sum+=src.sample(linTex,a+float2(i,j)*scale).r*x[i]*y[j];
    return sum;
}
kernel void plateImage(texture2d<float,access::write> dest[[texture(0)]],texture2d<float> y[[texture(1)]],texture2d<float> u[[texture(2)]],texture2d<float> v[[texture(3)]],constant Globals &g[[buffer(0)]],constant float4 &arg[[buffer(1)]],uint2 p[[thread_position_in_grid]]){
    float2 uv=(float2(p)+.5)/float2(dest.get_width(),dest.get_height());
    float2 srcSize=float2(y.get_width(),y.get_height());
    float2 src=uv*srcSize-.5;
    float2 sub=src*.5-float2(0.,.25);
    float l=tap(y,src);
    if(dest.get_width()>1900){
        float2 step=1./srcSize;
        float mean=(y.sample(linTex,uv+step).r+y.sample(linTex,uv-step).r+
                    y.sample(linTex,uv+step*float2(1.,-1.)).r+y.sample(linTex,uv+step*float2(-1.,1.)).r)*.25;
        l+=clamp(l-mean,-.037,.037)*.174;
    }
    float Y=(l*255.-16.)/219.;
    float U=(tap(u,sub)*255.-128.)/224.,V=(tap(v,sub)*255.-128.)/224.;
    float3 rgb=float3(Y+1.5748*V,Y-.18732*U-.46812*V,Y+1.8556*U);
    float3 noise=hash33(float3(float2(p),g.env.w));
    rgb+=((noise.x+noise.y-1.)*.006)*smoothstep(.014,.12,Y);
    dest.write(float4(saturate(rgb)*g.sky.w,1.),p);
}
