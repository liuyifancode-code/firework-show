// All radiance remains linear until the sensor pass. Coordinates in metres, +Y up, +Z toward the far shore.
struct Source {float4 pos,intensity;};
cbuffer SceneData:register(b0) {
 float4 eye,forward,rightAxis,upAxis;    // w: time, mirror flag, tan(fov/2)*aspect, tan(fov/2)
 float4 viewport;                        // size and reciprocal size
 float4 day;                             // mix, twilight, hours, scene index
 float4 environment;                     // wind, reflection, shadow, decoration
 float4 grade;                           // bloom, exposure, time, wave height
 float4 primary,solar;                   // sunlight/moonlight & view-dependent radiance
 float4 lightRight[2],lightUp[2],lightDir[2];
 float4 misc;                            // shadow index, quality, near, variable
 Source fires[6];
 Source lamps[6];
 float4 focus; float4 walkers[6];
 Source nearby[3];
}
SamplerState linearClamp:register(s0);
SamplerState linearWrap:register(s1);
SamplerState anisotropicWrap:register(s2);
SamplerComparisonState shadowSampler:register(s3);
static const float PI=3.14159265;
float gray(float3 x){return dot(x,float3(.2126,.7152,.0722));}
float square(float t){return t*t;}
float fifth(float x){float v=x*x;return v*v*x;}
float interleaved(float2 p){return frac(52.982*frac(dot(p,float2(.06711056,.00583715))));}
struct Full {float4 p:SV_POSITION;float2 uv:TEXCOORD0;};
float3 viewRay(float2 uv){
 return forward.xyz+rightAxis.xyz*((uv.x*2-1)*rightAxis.w)+upAxis.xyz*((1-uv.y*2)*upAxis.w);
}
float4 projection(float3 p) {
 float3 v=p-eye.xyz;
 return float4(dot(v,rightAxis.xyz)/rightAxis.w,dot(v,upAxis.xyz)/upAxis.w,misc.z,dot(v,forward.xyz));
}
float3 shadowProject(float3 p,uint id){
 float3 v=p-focus.xyz;
 return float3(dot(v,lightRight[id].xyz),dot(v,lightUp[id].xyz),.5-dot(v,lightDir[id].xyz));
}

