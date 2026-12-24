#include "common.hlsli"
Texture2D terrain:register(t0), landMask:register(t1), starAtlas:register(t2), clearSky:register(t3), sunsetSky:register(t4);
Texture2D noiseMap:register(t5), waves:register(t6), moon:register(t7), cloudMap:register(t8);
Texture2DArray surfaces:register(t9), bumps:register(t10);
Texture2D wrapping:register(t16);
Texture2D<float> opaqueDepth:register(t15);
TextureCube<float> fuseMap:register(t17);
Texture2D mirror:register(t11),sunMap:register(t12),fireMap:register(t13), needles:register(t14);
#include "park.hlsli"
Full vsFull(uint id:SV_VertexID){
 Full o;o.uv=float2((id<<1)&2,id&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
float weather(float2 p){return noiseMap.SampleLevel(linearWrap,p,1).r;}
float3 scatterLight(float3 rd){
 float3 dust=0;
 [unroll] for(int j=0;j<4;j++){
  float3 a=fires[j].pos.xyz-eye.xyz;
  float b=saturate(dot(rd,a)*rsqrt(dot(a,a)+.001));
  float t=1-b;
  dust+=fires[j].intensity.rgb*(.0018/(.014+t));
 }
 return dust;
}
float3 air(float3 r,float angle,float altitude){
 float2 s=float2(angle/(PI*2),clamp(1-altitude*(2/PI),.002,.998));
 float t=eye.w;
 float h=max(r.y,0);
 float dr=exp(-4.5*h);
 float cloud=cloudMap.SampleLevel(linearWrap,s+float2(.527+t*environment.x*.00019,0),0).r;
 float cover=smoothstep(.31,.87,cloud);
 float3 fogHue=day.w<.5?float3(.078,.047,.105):day.w<1.5?float3(.095,.045,.034):day.w<2.5?float3(.018,.091,.12):day.w<3.5?float3(.072,.034,.085):float3(.033,.039,.074);
 if(day.w>4.5)fogHue=day.w>5.5?float3(.052,.069,.139):float3(.049,.028,.131);
 float3 night=float3(.0017,.0035,.0106)+float3(.008,.017,.043)*dr+fogHue*exp(-12*h);
 night+=float3(.009,.012,.019)*cover*(.23+dr*1.1);
 float astro=starAtlas.SampleLevel(linearWrap,s+float2(.321,0),.12).r;
 float gal=smoothstep(.045,.59,h)*(1-cover*.68)*(day.w<.5?.37:1);
 night+=float3(.60,.725,1)*(square(max(astro-.156,0))*.082+pow(max(0,astro-.52),3)*3.6)*gal;
 if(day.w>1.5&&day.w<2.5&&environment.w>.5){
    float u=angle+.14*sin(angle*2+t*.059)+.049*sin(angle*6.1+t*.095)+t*.012;
    float3 aurora=0;
    [unroll] for(int k=0;k<3;k++){
     float w=u+k*.074;
     float a=altitude-(.27+.091*sin(w*4)+.15*sin(w*2.3)+.034*cos(w*8.8))-.026*k;
     float2 fil=noiseMap.SampleLevel(linearWrap,float2(w*.51+a*.039,.21+t*.007+k*.03),.9).rg;
     float curtain=smoothstep(-.024,.08,a)*exp(-3.95*max(0.,a))*(.17+fil.x)*(.42+.86*fil.y);
     aurora+=lerp(float3(.003,.126,.077),float3(.041,.017,.123),smoothstep(.025,.366,a))*curtain*.63;
    }
    night+=aurora*smoothstep(.012,.16,h);
 }
 
 float3 mr=normalize(float3(primary.z,0,-primary.x)+float3(1e-5,0,0));
 float md=length(primary.xyz-r);
 if(day.w>3.5&&day.x<.5)md*=1.56;
 float2 m=float2(dot(r,mr),-dot(r,cross(primary.xyz,mr)))/(day.w>3.5?.01346:.021);
 if(day.x<.5){
   night+=float3(.056,.083,.161)*exp(-22*md)*(.48+cover);
   float maria=moon.SampleLevel(linearClamp,.5+m*.5,0).r;
   float phase=day.w<.5?smoothstep(-.15,.085,m.x+.21-.44*sqrt(saturate(1-dot(m,m)))-m.y*.35):1;
   night+=phase*float3(1,.94,.78)*(1-smoothstep(.0199,.021,md))*maria*maria*3.4;
 }
 float3 tone=night;
 if(day.x>.001||day.y>.001){
    float2 pos=s+float2(.551-atan2(primary.x,primary.z)/(2*PI),0);
    float3 sunsky=clearSky.SampleLevel(linearWrap,pos,.2).rgb;
    float3 sunset=sunsetSky.SampleLevel(linearWrap,pos,0).rgb;
    float d=md;
    float3 daylight=sunsky*sunsky*float3(.75,.90,1.1)+float3(.021,.048,.093)*dr;
    daylight+=float3(1,.873,.65)*(.043/(.024+d));
    float3 twilight=lerp(float3(.71,.17,.054),float3(.094,.043,.129),smoothstep(.0,.36,h));
    twilight=lerp(twilight,float3(.01,.031,.108),smoothstep(.27,1,h));
    twilight*=.42+square(sunset.r)*.93+cover*.34;
    twilight+=float3(.73,.225,.044)*(.064/(.03+d));
    tone=lerp(lerp(tone,daylight,day.x),twilight,day.y);
    tone+=float3(12.5,8.8,4.8)*(1-smoothstep(.011,.015,d))*saturate(day.x+day.y);
 }
 return tone+scatterLight(r)*(.37+cover*.9);
}
float4 psSky(Full o):SV_Target {
 float3 ray=normalize(viewRay(o.uv));
 if(ray.y<-.026)return float4(.009,.016,.026,1);
 float a=atan2(ray.x,ray.z);
 float h=asin(max(0.,ray.y));
 float3 c=air(ray,a,h);
 if(day.w==5&&environment.w>.5)c+=gardenSky(ray);
 int id=(int)(day.w+.5);
 float2 uv;float blend=1;
 if(id==0){uv=float2(.441+a*.293+.10*sin(a),1-h/.203);blend=1-smoothstep(1.12,1.39,abs(a));}
 else if(id==1){uv=float2(.464+a/(PI*2),1-h/.263);}
 else if(id==2){uv=float2(.436+a/PI+.025*sin(a),1-h/.408);}
 else if(id==5||id==6){uv=float2(.86+a/(PI*2),1-h/.068);blend=.73;}
 else if(id==4){uv=float2(.579+a/(PI*2),1-h/.104);blend=.78;}
 else {uv=float2(.539+a/PI,1-h/.18);blend=smoothstep(.21,.63,abs(a));}
 if(uv.y>=0){
  uv.x=frac(uv.x);
  float3 rgb=terrain.SampleLevel(linearClamp,uv,0).rgb;
  float m=landMask.SampleLevel(linearClamp,uv,0).r*blend;
  float3 low,high;
  float3 g=scatterLight(ray);
  if(id==0){
    float3 city=rgb*rgb;
    low=city*(.57+city*city*1.24)+float3(.002,.004,.009)+g*.36;
    high=lerp(float3(.064,.097,.14),float3(.37,.415,.44),gray(rgb))+.13*city;
    c+=float3(.027,.009,.017)*exp(-11*h)*(1-day.x);
  } else if(id==2){
    low=rgb*rgb*float3(.53,.86,1.29)+float3(.002,.006,.016)+g*.84;
    high=pow(saturate(rgb),1.46)*1.4+float3(.04,.079,.119);
  } else{
    low=rgb*rgb*float3(.052,.11,.19)+float3(.003,.007,.014)+.016*h+g*.24;
    high=rgb*rgb*float3(.83,.94,.86)+float3(.043,.091,.119);
  }
  float3 farColor=lerp(low,high,day.x*(1-.75*day.y))+float3(.052,.021,.018)*day.y;
  c=lerp(c,farColor,m);
 }
 return float4(c,1);
}

struct Input { float3 p:POSITION,n:NORMAL,col:COLOR;float2 uv:TEXCOORD0;float mat:TEXCOORD1;float4 props:TEXCOORD2;};
struct GeoOut{float4 p:SV_POSITION;float3 world:TEXCOORD0;float3 n:NORMAL;float3 col:COLOR;float2 uv:TEXCOORD1; float4 props:TEXCOORD2;nointerpolation float mat:TEXCOORD3;};
float3 moveObject(Input v){
 float3 p=v.p;
 if(v.mat==8){
    float phase=eye.w*.51+v.p.z*.17;
    p.x+=.07*sin(phase+v.p.x*.34)*(1+.18*abs(environment.x))*v.uv.y;
    p.y+=.052*cos(phase*.8+v.p.x*.54)*v.uv.y;
 }
 if(v.mat==26||v.mat==40||v.mat>=30&&v.mat<=37){
    float motion=min(1,.43+.13*abs(environment.x))*environment.w;
    float wave=eye.w*1.56+v.p.z*.74+v.p.x*.47;
    if(v.mat==26){
       p.z+=motion*.23*sin(wave+v.uv.x*5.4)*v.uv.x;
       p.y+=motion*.129*cos(wave*1.26+v.uv.x*3)*v.uv.x;
    }else if(v.mat==40){
       p.z-=motion*.15*(.7+.68*sin(wave+v.uv.y*3))*(1-v.uv.y);
    }else{
       p.x+=motion*.121*sin(wave*.73)*v.uv.y*v.uv.y;
       p.z+=motion*.077*cos(wave*.86)*v.uv.y;
    }
 }
 if(v.mat==9){p.y+=.042*sin(eye.w*1.2+v.p.x*.14)+.026*cos(eye.w*.88+v.p.z*.14);}
 return p;
}
GeoOut vsObject(Input v){
 GeoOut o;o.world=moveObject(v);o.p=projection(o.world);o.n=v.n;o.col=v.col;o.uv=v.uv;o.mat=v.mat;o.props=v.props;return o;
}
struct ShadowOut{float4 pos:SV_Position;float2 uv:TEXCOORD0;nointerpolation float mat:TEXCOORD1;};
ShadowOut vsShadow(Input v){
 ShadowOut o;
 float3 p=moveObject(v);
 if(misc.x>7.5)o.pos=float4(gardenProject(p),1);
 else if(misc.x<1.5)o.pos=float4(shadowProject(p,(uint)misc.x),1);
 else {
    int k=(int)misc.x-2;
    float3 r=p-nearby[0].pos.xyz;
    float3 a=k==0?float3(-r.z,r.y,r.x):k==1?float3(r.z,r.y,-r.x):
      k==2?float3(r.x,-r.z,r.y):k==3?float3(r.x,r.z,-r.y):
      k==4?r:float3(-r.x,r.y,-r.z);
    o.pos=float4(a.xy,(a.z-.016)*1.001001,a.z);
 }
 o.uv=v.uv;o.mat=v.mat;return o;
}
void psShadow(ShadowOut i){
 if(i.mat>=30&&i.mat<50)clip(gardenSample(i.mat,i.uv).a-(i.mat==41?.235:.36));
 if(i.mat>=17&&i.mat<19){float3 s=needles.Sample(linearClamp,i.uv).rgb;clip(s.g-(i.mat>17?.37:.52));}
}
float visibility(float3 p,float3 n,int which) {
 if(environment.z<.5)return 1;
 float3 q=shadowProject(p+n*.009,which);
 float border=max(abs(q.x),abs(q.y));
 float remote=1;
 if(day.w>4.5&&which==0&&(border>.843||q.z<0||q.z>1))remote=gardenOcclusion(p,n);
 if(border>.998||q.z>1||q.z<0)return remote;
 q.xy=q.xy*float2(.5,-.5)+.5;
 float sum=0;
 [unroll]for(int i=0;i<4;i++){
   float2 uv=q.xy+(float2(i&1,i>>1)-.5)*.00078;
   sum+=which==0?sunMap.SampleCmpLevelZero(shadowSampler,uv,q.z-.00036):fireMap.SampleCmpLevelZero(shadowSampler,uv,q.z-.00036);
 }
 return lerp(.25*sum,remote,smoothstep(.843,.998,border));
}
float3 brdf(float3 n,float3 v,float3 l,float3 albedo,float metal,float rough){
 float3 h=normalize(l+v);
 float nv=saturate(dot(n,v))+.0001;
 float nl=saturate(dot(n,l));
 float nh=saturate(dot(n,h)),lh=saturate(dot(l,h));
 float a=max(.014,rough*rough);
 float d=square(a)/max(.000001,PI*square((nh*a)*(nh*a)+1-nh*nh));
 float k=(rough+1)*(rough+1)*.125;
 float vis=1./(4*lerp(nl,1,k)*lerp(nv,1,k));
 float3 f0=lerp(.038,albedo,metal);
 float3 f=f0+(1-f0)*fifth(1-lh);
 return nl*((1-f)*albedo*(1-metal)/PI+d*vis*f);
}
float4 psObject(GeoOut o):SV_Target {
 if(forward.w>.5&&o.world.y<-.01)discard;
 float3 v=eye.xyz-o.world;
 float dist=length(v);v/=max(dist,.01);
 float3 n=normalize(o.n);
 if(dot(n,v)<0)n=-n;
 float metal=o.props.x,rough=o.props.y,ao=o.props.z,em=o.props.w;
 float3 albedo=o.col,emissive=0;
 float night=1-day.x*.91+day.y*.17;
 if(o.mat>=50){
    float k=o.mat-50;
    float2 grid=float2(fmod(k,8),floor(k*.125));
    float3 paint=botanic.Sample(anisotropicWrap,(grid+.014+.972*saturate(o.uv))*.125).rgb;
    if(k>=40&&k<=45){
       float falloff=lerp(.48,1,sqrt(abs(dot(n,v))));
       em*=falloff;
       paint*=float3(1,.89,.802);
    }
    float fiber=weather(o.world.xy*.43+o.world.zy*.07)-.5;
    albedo*=paint*paint*(1+.105*fiber);
    if(k<32||k>=56){
       float gilt=smoothstep(.36,.78,paint.g);
       metal=lerp(.078,.46,gilt);
       rough=lerp(.49,.25,gilt);
       em*=.052+.686*gilt;
    }else if(k>=32&&k<40||k>=43&&k<46||k>=50&&k<54){
       float paper=smoothstep(.12,.57,paint.g);
       // Room light varies by pane and by bay. Dark frames stay
       // readable even when a bright letter or fixture fills the view.
       em*=(.064+paper)*(k<40?.713:(k<46?.852:1));
       rough=.31+fiber*.13;
    }else if(k==48||k==49){
       n=normalize(n+float3(.089*fiber,.14*fiber,.07*fiber));
       rough=.57+fiber*.14;
    }
 }else if(o.mat>=21)gardenSurface(o.world,o.mat,o.uv,dist,n,albedo,rough,em,ao);
 if(o.mat==20){
    // Tree canopy, gullies and rock outcrops remain anchored to the hills.
    float2 st=(o.world.xz+o.world.y*float2(.41,-.72))*.00233;
    float3 hills=noiseMap.Sample(linearWrap,st).rgb-.5;
    float3 brush=noiseMap.Sample(linearWrap,st*5.41+hills.rg*.019).rgb-.5;
    float slope=saturate((.59-n.y)*2.47+.51*hills.b+brush.x*.29);
    float height=o.uv.y;
    float3 forest=lerp(float3(.55,.667,.76),float3(1.18,1.34,.98),saturate(.41+1.15*hills.g+.69*brush.z));
    albedo*=forest*(.92+.29*hills.b+.43*brush.g);
    albedo=lerp(albedo,float3(.099,.112,.112)*(.86+.48*hills.r+.34*brush.b),.713*slope);
    n=normalize(n+float3(brush.x,hills.y,brush.g)*.493);
    ao*=saturate(.79+.198*height+.143*hills.b);
 }
 if(o.mat>=17&&o.mat<19){
   float3 tex=needles.Sample(linearClamp,o.uv).rgb;
   clip(tex.g-(o.mat>17?.34:.52));
   float salt=smoothstep(.46,.97,tex.b);
   albedo=lerp(o.col*(.33+tex.r*1.7),float3(.61,.764,.855)*(.215+.68*tex.r+.28*tex.b),o.mat>17?salt:0);
   n=normalize(n+float3(0,.336,0));
 }
 if(o.mat==19){
    float3 paper=wrapping.Sample(anisotropicWrap,o.uv).rgb;
    float gilt=smoothstep(.47,.85,paper.g)*smoothstep(.59,.88,paper.r);
    float thread=weather(o.uv*float2(4.17,8.56))-.5;
    albedo*=paper*paper*(1+.23*thread);
    rough=lerp(.434,.239,gilt)+.15*thread;metal=.035+gilt*.653;
    n=normalize(n+float3(.061*thread,.047*thread,0));
 }
 if((o.mat>0&&o.mat<6.5)||(o.mat>=11&&o.mat<17)){
    float3 coord=float3(o.uv,o.mat<10?o.mat-1:o.mat-5);
    float3 base=surfaces.Sample(anisotropicWrap,coord).rgb;
    float3 ns=bumps.Sample(anisotropicWrap,coord).rgb;
    float3 dx=ddx(o.world),dy=ddy(o.world);
    float2 tx=ddx(o.uv),ty=ddy(o.uv);
    float3 t=dx*ty.y-dy*tx.y,b=dx*ty.x-dy*tx.x;
    float div=rsqrt(max(1e-15,max(dot(t,t),dot(b,b))));
    float handed=sign(tx.x*ty.y-tx.y*ty.x);
    float2 offset=ns.xy*2-1;
    n=normalize(n+(t*offset.x+b*offset.y)*(div*handed*.62));
    albedo*=base*base;
    rough=clamp(rough*(.45+.77*ns.b),.095,.95);
 }
 float3 amb=lerp(float3(.022,.033,.071),float3(.47,.63,.8),day.x)*(.42+.56*saturate(n.y*.78+.45));
 amb=lerp(amb,float3(.185,.102,.121),day.y);
 if(o.mat==19)amb+=float3(.157,.128,.093);
 if(o.mat>=11&&o.mat<15) {
   float rim=pow(saturate(1-abs(dot(n,v))),3.05);
   float3 skyBounce=lerp(float3(.088,.115,.197),float3(.161,.167,.183),day.x);
   amb+=skyBounce*(.42+.49*saturate(n.y+.45)+.52*rim);
   amb+=float3(.043,.023,.017)*saturate(-n.z*.65+.5);
   amb+=rim*(.136+.37*scatterLight(normalize(o.world-eye.xyz)))*float3(.58,.64,.84);
 }
 float3 position=o.world;
 if(n.y>.52&&o.world.y<(day.w>5.5?8.3:day.w>4.5?4.86:1.76)&&dist<24){
   [unroll]for(int person=0;person<6;person++){
     float3 delta=o.world-walkers[person].xyz;
     ao*=1-walkers[person].w*.73*exp(-5.6*dot(delta,delta));
   }
 }
 float3 c=albedo*amb*ao;
 if(o.mat==7){
    float corrugation=1-.175*pow(abs(cos(o.uv.x*PI*24)),17);
    float d=sin(o.uv.y*PI);
    float rings=saturate((.29-abs(o.uv.y-.5))*9);
    float fiber=weather(o.uv*float2(.67,.42))*.37+.8;
    em*=corrugation*(.33+1.18*d*d)*(.52+.45*abs(dot(v,n)))*fiber;
    albedo.g*=.58+.48*rings;
    albedo*=corrugation;
 }
 if(em>0)emissive=albedo*em*night;
 if(em<3.5){
   float shadow0=visibility(position,n,0);
   c+=solar.rgb*brdf(n,v,primary.xyz,albedo,metal,rough)*shadow0;
   [unroll]for(int j=0;j<4;j++){
     float3 dv=fires[j].pos.xyz-position;
     float r=dot(dv,dv);
     float3 l=dv*rsqrt(.0001+r);
     float3 light=fires[j].intensity.rgb*(51000/(r+8200));
     float shade=(j==0)?visibility(position,n,1):1;
     c+=light*(brdf(n,v,l,albedo,metal,max(rough,.22))*shade+.024*ao*albedo);
   }
   if(nearby[0].pos.w>.5&&dist<37){
      [unroll] for(int j=0;j<3;j++){
         float3 delta=nearby[j].pos.xyz-position;
         float dd=dot(delta,delta);
         float3 dir=delta*rsqrt(dd+.00001);
         float shade=1;
         if(j==0&&environment.z>.5){
            float3 q=-delta+n*.004;
            float z=max(abs(q.x),max(abs(q.y),abs(q.z)));
            float depth=(1-.016/max(z-.003,.016))*1.001001-.000063;
            shade=.084+.916*fuseMap.SampleCmpLevelZero(shadowSampler,q,depth);
         }
         float fade=1-smoothstep(45,138,dd);
         c+=nearby[j].intensity.rgb*(fade/(.032+dd))*(brdf(n,v,dir,albedo,metal,max(.221,rough))*shade+.014*albedo*ao);
      }
   }
   if(dist<65){
      [unroll]for(int m=0;m<6;m++){
        float3 delta=lamps[m].pos.xyz-position;float dd=dot(delta,delta);
        float3 L=delta*rsqrt(dd+.0001);
        c+=lamps[m].intensity.rgb*night*(brdf(n,v,L,albedo,metal,max(.164,rough))+.008*albedo)*ao/(.14+dd);
      }
   }
   if(forward.w<.5&&environment.y>.5&&dist<43&&rough<.76){
     float3 r=reflect(-v,n);
     float4 pp=projection(eye.xyz+float3(r.x,-r.y,r.z));
     float2 uv=pp.xy/max(pp.w,.001)*float2(.5,-.5)+.5;
     float f=fifth(1-saturate(dot(v,n)));
     float3 F0=lerp(.024,albedo,metal);
     float3 refl=mirror.SampleLevel(linearClamp,saturate(uv),clamp(rough*8,1,6)).rgb;
     c+=refl*(F0+f*(1-F0))*(1-rough)*smoothstep(.0,.4,pp.w)*(.64+.36*n.y);
   }
 }
 if(day.w>5.5){
    // Light spilling from the colonnade and the rows of hanging paper lights.
    float x=abs(position.x);
    float dz=position.z-18-14*clamp(round((position.z-18)/14),0,29);
    float lamp=4.63/(2+square(x-19.5)+.56*dz*dz+.37*square(position.y-5));
    float wall=4.34/(4+square(x-32)+.47*square(position.y-4.32));
    float faces=dot(n,float3(1,0,0))*sign(position.x);
    float grazing=saturate(.43+.37*n.y+.24*faces);
    float entrance=2.046/(3+.11*square(position.z+22)+.26*square(position.y-6));
    float warm=(lamp*(.72+.21*abs(n.x)) + wall*grazing+entrance)*(.05+.95*night);
    float fabric=o.mat>=82&&o.mat<96?.36:1;
    c+=albedo*ao*(float3(1,.443,.168)*warm*fabric+float3(.077,.073,.114)*night);
    c+=albedo*night*float3(.128,.022,.019)*saturate(1-abs(x-17)*.17)*saturate(1-abs(dz)*.24);
    if(n.y>.66&&position.y<2&&position.y>1.34){
       float damp=smoothstep(.33,.63,weather(position.xz*.174))*saturate(.35+.65*weather(position.xz*.86));
       c+=float3(.55,.181,.026)*night*warm*pow(saturate(1-dot(n,v)),3)*damp;
    }
 }else if(o.mat>=21)c+=gardenLighting(o.world,o.mat,n,albedo,ao);
 c+=emissive;
 float mist=1-exp(-dist*(day.w==2?.00142:.00074));
 if(o.mat==20){
    float layer=saturate(o.world.y*.031);
    mist*=.894+.42*(1-layer);
    c+=day.y*float3(.061,.031,.019)*(1-layer);
 }
 c=lerp(c,lerp(float3(.026,.033,.065),float3(.32,.43,.59),day.x)+scatterLight(-v),mist);
 return float4(max(c,0),1);
}

struct WaterOut{float4 c:SV_Target;float depth:SV_Depth;};
WaterOut psWater(Full i){
 float3 ray=viewRay(i.uv);
 if(ray.y>=-.00034)discard;
 float z=-eye.y/ray.y;
 float3 p=eye.xyz+ray*z;
 float2 xz=p.xz;
 float t=eye.w*(.65+.08*abs(environment.x));
 float level=clamp(log2(z*.052),0,6.61);
 float2 dir=normalize(float2(.67,1));
 float2 x0=xz*.0092+t*float2(.006,.002);
 float2 x1=xz*.018+t*float2(-.008,.003);
 float2 x2=xz*.052+t*float2(.003,-.011);
 float2 r0=waves.SampleLevel(linearWrap,x0,level).rg-.5;
 float2 r1=waves.SampleLevel(linearWrap,x1,level+.22).rg-.5;
 float2 r2=waves.SampleLevel(linearWrap,x2,level+.51).rg-.5;
 float2 slope=r0*.78+r1*.57+r2*.38;
 slope.y+=sin(dot(xz,float2(.59,2.1))+t*1.42)*.037;
 float2 d=slope*grade.w*(1-.51*smoothstep(20,130,z))*(.74+.064*abs(environment.x))*(day.w>5.5?.557:day.w>4.5?.38:day.w>3.5?.658:day.w>2.5?1.37:day.w<.5?1:.81);
 if(day.w==5&&environment.w>.5&&p.y<.02&&p.z>41&&p.z<77){
    float2 rel=float2(abs(p.x)-13.5,p.z-60);
    float radius=length(rel);
    d+=rel/max(.09,radius)*sin(radius*3.1-eye.w*5.6)*.023*grade.w*(1-smoothstep(4,15,radius));
 }
 float3 vn=normalize(float3(d.x*.13,1,d.y*.18));
 float3 v=normalize(-ray);
 float3 r=reflect(-v,vn);
 float2 local=float2(dot(float3(d.x,0,d.y),rightAxis.xyz),dot(float3(d.x,0,d.y),normalize(float3(forward.x,0,forward.z))));
 float alt=saturate(-ray.y);
 float2 jump=smoothstep(.0001,.043,alt)*float2((.014+.069*alt),.31+.37*alt)*local;
 float h=.5+forward.y/(2*upAxis.w*max(.11,upAxis.y));
 float2 uv=i.uv+jump;
 uv.y=h+abs(uv.y-h);
 uv.y=1-abs(1-uv.y);
 float lod=.64+alt*1.37+smoothstep(20,160,z)*.54;
 float3 image=mirror.SampleLevel(linearClamp,uv,lod).rgb;
 float3 soft=mirror.SampleLevel(linearClamp,uv,lod+1.82).rgb;
 float3 light=mirror.SampleLevel(linearClamp,float2(uv.x,h+abs(uv.y-h)*.35),3.21).rgb;
 float cs=saturate(.47+.75*slope.x+.98*slope.y);
 float f=.089+.759*fifth(1-saturate(dot(v,vn)));
 float3 wat=lerp(float3(.0017,.0051,.0113),day.w>3.5?float3(.012,.075,.071):day.w>2.5?float3(.007,.136,.178):float3(.016,.087,.122),day.x);
 float3 c=wat*(.58+cs)+lerp(image,soft,.34)*f*(.89+.27*cs);
 c+=light*square(cs)*(.39-.34*day.x)*(1-smoothstep(.02,.92,alt));
 c+=solar.xyz*pow(saturate(dot(r,primary.xyz)),700)*3;
 [unroll]for(int k=0;k<6;k++){
    float3 source=normalize(fires[k].pos.xyz-p);
    float dX=dot(source-r,rightAxis.xyz);
    float dY=source.y-r.y;
    float g=exp(-39*dX*dX-7*dY*dY)*(.004+.24*cs*cs);
    c+=fires[k].intensity.rgb*g;
 }
 if(day.w>5.5){
    // Stretched highlights break up over the ripples without painting the water orange.
    float2 offset=float2(slope.x*.006,.019+.055*abs(slope.y))*grade.w;
    float3 trail=(mirror.SampleLevel(linearClamp,saturate(uv+offset),lod+1).rgb+
       mirror.SampleLevel(linearClamp,saturate(uv-offset),lod+1.3).rgb)*.5;
    c+=trail*(.047+.22*cs)*(.26+.74*(1-day.x));
 }
 if(environment.y<.5)c=wat*(.79+.41*cs)+.0015;
 WaterOut o;o.c=float4(c,1);o.depth=misc.z/z;return o;
}

struct Instance {float4 pos:POSITION;float4 prev:TEXCOORD0;float4 color:COLOR;};
struct SprOut{float4 p:SV_POSITION;float2 uv:TEXCOORD0;float4 color:COLOR;float4 params:TEXCOORD1;float3 world:TEXCOORD2;};
SprOut vsSprite(Instance v,uint idx:SV_VertexID){
 SprOut o;
 float2 u=float2(idx&1,(idx>>1)&1)*2-1;
 float4 a=projection(v.pos.xyz),b=projection(v.prev.xyz);
 float type=v.color.w;
 float2 px=viewport.zw*2;
 float rad=v.pos.w<0?-v.pos.w*viewport.y/1440:v.pos.w*viewport.y*.5/(upAxis.w*max(a.w,.05));
 float size=max(type<.5?1.21:.86,rad);
 float4 p=a;
 if(misc.w>0.5){
    o.world=v.pos.xyz+(rightAxis.xyz*u.x+upAxis.xyz*u.y)*v.pos.w;
    p.xy+=u*size*px*p.w;
    o.params=v.prev;
    o.color=float4(v.color.rgb,v.pos.w);
 }else{
    o.world=v.pos.xyz;
    float intensity=v.prev.w;
    if(type>=1&&type<1.5){
        float2 au=a.xy/max(a.w,.05),bu=b.xy/max(b.w,.05);
        float2 d=(au-bu)*viewport.xy;
        float di=length(d);
        d=di>.0001?d/di:float2(0,1);
        float2 n=float2(-d.y,d.x);
        p=u.y>0?a:b;
        p.xy+=(n*u.x*size+d*u.y*min(.56,size*.35))*px*p.w;
        intensity*=min(1,rad/size);
    }else{
        p.xy+=u*size*px*p.w;
        intensity*=min(1,rad*rad/(size*size));
    }
    o.params=float4(rad,intensity,0,type);
    o.color=float4(v.color.rgb*intensity,type);
    if(min(a.w,b.w)<.045)p=float4(4,4,1,1);
 }
 o.p=p;o.uv=u;return o;
}
float4 psSpark(SprOut o):SV_Target{
 float t=o.params.w;
 float r=dot(o.uv,o.uv);
 float f;
 if(t>=1&&t<1.5){
   f=saturate(1-abs(o.uv.x));
   f=f*(.67+.33*f)*lerp(1,saturate(.55+.47*o.uv.y),(t-1)*2);
 } else if(t>=2){
    f=exp2(-r*5.22)*saturate(1-r);
 }else {
    f=exp2(-5.9*r)*saturate(1-r);
    if(t>.2)f+=.155*(exp(-65*abs(o.uv.x))+exp(-65*abs(o.uv.y)))*saturate(1-r);
 }
 return float4(min(380,o.color.rgb*f),0);
}
float4 psFog(SprOut o):SV_Target{
 float2 u=o.uv;float4 data=o.params;
 float sn,cs;sincos(data.x+data.y*.185,sn,cs);
 float2 p=float2(dot(u,float2(sn,cs)),dot(u,float2(-cs,sn)));
 float2 base=p*.263+data.x*float2(.21,.15);
 float3 a=noiseMap.Sample(linearWrap,base+float2(.029,-.056)*data.y).rgb-.5;
 float3 b=noiseMap.Sample(linearWrap,base*1.91+a.rg*.069-float2(data.y*.025,0)).rgb-.5;
 float2 d=u+.17*a.gb+.26*b.rg;
 float border=1-dot(d,d);
 float density=saturate((border+.58*a.r+.33*b.r-.08)*1.27)*saturate((1-dot(u,u))*2.1);
 density*=saturate(.71+.67*a.x+.39*b.g+.19*a.b);
 float3 albedo=o.color.rgb;
 float3 lighting=lerp(float3(.012,.018,.035),float3(.55,.62,.78),day.x)+day.y*float3(.32,.112,.059);
 float3 n=normalize(float3(p+a.xy*.54,sqrt(saturate(border))));
 [unroll] for(int j=0;j<6;j++){
  float3 D=fires[j].pos.xyz-o.world;
  float rr=dot(D,D);
  float facing=dot(n,normalize(D+.0001));
  float soft=(.74+facing*.23+.17*b.r)*exp(-max(0,density-.7)*.74);
  lighting+=fires[j].intensity.rgb*soft*(825/(368+rr));
 }
 if(nearby[0].pos.w>.5){
   [unroll] for(int i=0;i<3;i++){
     float3 r=nearby[i].pos.xyz-o.world;
     lighting+=nearby[i].intensity.rgb*(.131/(.037+dot(r,r)));
   }
 }
 float paint=max(data.z,0);
 float3 col=albedo*(lighting*(.83+a.y*.244)+paint*(.467+.541*day.x));
 float low=saturate(1-o.world.y*.043);
 col+=float3(.083,.053,.034)*low*(.42+.36*a.x);
 col+=albedo*float3(.046,.061,.094)*(.87+low*.36)*saturate(.57+.86*b.g)*(.89-day.x*.78);
 col*=.91+.25*n.z;
 if(data.z<-.5){
    // Multiple scales of turbulent extinction give the back-lit plumes a bright crest
    // and a soft dark side, even after the initial flash has faded.
    float stem=saturate(-data.z-1);
    float age=data.y*(1/2.7);
    float curl=dot(a, float3(.46,.55,.21))+b.x*.34;
    float rim=saturate(1-density+.46*curl);
    float3 skyFill=lerp(float3(.098,.139,.21),float3(.51,.328,.171),stem);
    col=col*(.66+.34*rim)+skyFill*(1-day.x*.76)*(.39+1.26*rim+.37*curl)*(1-smoothstep(.23,.93,age));
    col+=stem*float3(.88,.38,.099)*exp(-age*4.9)*(.89+.76*curl);
    density*=saturate(.865+curl);
 }
 if(forward.w<.5){
    float background=misc.z/max(opaqueDepth.Load(int3(o.p.xy,0)),.00001);
    float thickness=max(.024,o.color.w*.47);
    density*=smoothstep(0,thickness,background-1/max(.00001,o.p.w));
 }
 return float4(col,saturate(density*data.w));
}

