#include "common.hlsli"
Texture2D source:register(t0);
Texture2D baseImage:register(t1);
float3 tap(float2 uv){return source.SampleLevel(linearClamp,uv,0).rgb;}
float3 downsample(float2 uv,float2 off){
 float3 v=tap(uv)*.36;
 v+=(tap(uv+off)+tap(uv-off)+tap(uv+float2(off.x,-off.y))+tap(uv+float2(-off.x,off.y)))*.16;
 return v;
}
float4 psDown(Full o):SV_Target{
 float3 c=downsample(o.uv,viewport.zw*.372);
 if(misc.w>0){
    float y=max(c.x,max(c.y,c.z));
    float k=smoothstep(.24,1.43,y);
    c*=k*.953+.047;
 }
 return float4(c,1);
}
float4 psUp(Full o):SV_Target{
 float2 u=o.uv;
 float2 d=viewport.zw*1.21;
 float3 c=(tap(u+float2(d.x,0))+tap(u-float2(d.x,0))+tap(u+float2(0,d.y))+tap(u-float2(0,d.y)))*.113;
 c+=downsample(u,d*.836)*.548;
 return float4(c*.796,0);
}
float3 tone(float3 x){
 // Filmic shoulder, preserve the hue of saturated stars as they approach clipping.
 float3 v=(x*(2.51*x+.03))/(x*(2.43*x+.59)+.14);
 float peak=max(x.r,max(x.g,x.b));
 float mask=smoothstep(.23,2.8,peak);
 float3 hue=x/(peak+.0001);
 v=lerp(v,hue*max(max(v.r,v.g),v.b),.38*mask*(1-smoothstep(6,65,peak)));
 return pow(saturate(v),1./2.25);
}
float4 psFinish(Full o):SV_Target {
 float3 hdr=tap(o.uv);
 float3 scatter=baseImage.SampleLevel(linearClamp,o.uv,0).rgb;
 float2 v=(o.uv-.5)*float2(.97,.85);
 float intensity=grade.y*(1-.77*dot(v,v))*(1-.24*day.x);
 hdr+=scatter*float3(.316,.296,.29)*grade.x;
 float3 c=tone(max(hdr*intensity,.000001));
 c+=(interleaved(o.p.xy)-.5)*.0055;
 return float4(c,1);
}

// Camera-space occlusion from the actual D32 depth buffer. Four depth differences
// select a surface tangent without crossing railings or character silhouettes.
Texture2D<float> sceneDepth : register(t15);
float distanceAt(int2 pixel){
 return misc.z/max(.0001,sceneDepth.Load(int3(pixel,0)));
}
float3 viewPosition(float2 uv,float distance){
 return float3((uv*float2(2,-2)+float2(-1,1))*float2(rightAxis.w,upAxis.w),1)*distance;
}
float4 psContact(Full o):SV_Target{
 int2 pixel=int2(o.p.xy)*2;
 float z=distanceAt(pixel);
 if(z>38.0)return float4(0,z,0,1);
 float2 size=.5*viewport.zw;
 float2 uv=(float2(pixel)+.5)*size;
 float3 p=viewPosition(uv,z);
 float3 a=viewPosition(uv+float2(size.x,0),distanceAt(pixel+int2(1,0)))-p;
 float3 b=p-viewPosition(uv-float2(size.x,0),distanceAt(pixel-int2(1,0)));
 float3 c=viewPosition(uv+float2(0,size.y),distanceAt(pixel+int2(0,1)))-p;
 float3 d=p-viewPosition(uv-float2(0,size.y),distanceAt(pixel-int2(0,1)));
 float3 crossProduct=cross(abs(a.z)<abs(b.z)?a:b,abs(c.z)<abs(d.z)?c:d);
 float3 n=crossProduct*rsqrt(dot(crossProduct,crossProduct)+1.e-20);
 float random=interleaved(o.p.xy);
 float angle=random*6.2831853;
 float2 dir=float2(cos(angle),sin(angle));
 float radius=clamp(.41+z*.018,.41,.92);
 float projected=clamp(radius*viewport.y/(z*upAxis.w),4,144);
 float occ=0;
 [unroll]for(int j=0;j<12;j++){
    float t=(float(j)+random)/12.0;
    float2 offset=round(dir*(1.91+projected*t*t));
    float qz=distanceAt(pixel+(int2)offset);
    float3 delta=viewPosition(uv+offset*size,qz)-p;
    float length2=dot(delta,delta);
    float elevation=saturate((dot(n,delta)-.0014)*rsqrt(length2+.000018)-.047);
    occ+=elevation*saturate(1-length2/(radius*radius));
    dir=float2(dot(dir,float2(-.737369,-.67549)),dot(dir,float2(.67549,-.737369)));
 }
 return float4(saturate(occ*.196)*(1-smoothstep(24,38,z)),z,0,1);
}
float4 psContactMix(Full o):SV_Target{
 float z=distanceAt(int2(o.p.xy));
 if(z>=38)return 0;
 int2 pix=int2(o.p.xy*.5);
 float occ=0,weights=0;
 [unroll]for(int j=-1;j<=1;j++)[unroll]for(int i=-1;i<=1;i++){
    float2 m=source.Load(int3(pix+int2(i,j),0)).rg;
    float dz=abs(m.y-z);
    float k=(i==0&&j==0?1.6:1)*saturate(1-dz/(.044+z*.014));
    weights+=k;occ+=m.r*k;
 }
 float darken=min(.63,occ/(weights+.001)*.87);
 return float4(0,0,0,darken);
}
float4 psPresent(Full o):SV_Target{
 return float4(tap(o.uv),1);
}

// Pack 4 consecutive bytes per texel in an RGBA8 target. The first H
// rows carry luma. The following H/2 rows carry interleaved 4:2:0 CbCr.
// Read the final, display-referred surface including any requested HUD.
float2 filmUV(int2 p){
 float3 c=.25*(source.Load(int3(p,0)).rgb+source.Load(int3(p+int2(1,0),0)).rgb+
               source.Load(int3(p+int2(0,1),0)).rgb+source.Load(int3(p+int2(1,1),0)).rgb);
 float y=gray(c);
 return 128./255.+(224./255.)*(c.br-y)/float2(1.8556,1.5748);
}
float4 psNV12(Full o):SV_Target{
 uint w,h;source.GetDimensions(w,h);
 int2 p=int2(o.p.xy);p.x*=4;
 if(p.y<int(h)){
    float4 y=float4(gray(source.Load(int3(p,0)).rgb),
                    gray(source.Load(int3(p+int2(1,0),0)).rgb),
                    gray(source.Load(int3(p+int2(2,0),0)).rgb),
                    gray(source.Load(int3(p+int2(3,0),0)).rgb));
    return 16./255.+(219./255.)*y;
 }
 p.y=(p.y-int(h))*2;
 return float4(filmUV(p),filmUV(p+int2(2,0)));
}

