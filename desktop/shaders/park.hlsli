// Material IDs 21..29 are masonry, roof slate, limestone, metal, paving, pennant,
// architectural gilt, painted timber and dressed stone. IDs 30..45 are atlas layers.
Texture2D botanic:register(t18);
Texture2D<float> gardenMap:register(t19);

float3 gardenProject(float3 p){
 if(day.w>5.5){
    float3 rel=p-float3(0,17,225);
    return float3(dot(rel,lightRight[0].xyz)*.051,dot(rel,lightUp[0].xyz)*.051,.5-dot(rel,primary.xyz)/672);
 }
 float3 a=p-float3(0,19,72);
 return float3(dot(a,lightRight[0].xyz)*(.14857143),
               dot(a,lightUp[0].xyz)*(.14857143),
               .5-dot(a,primary.xyz)/256);
}
float gardenOcclusion(float3 p,float3 n){
 float3 q=gardenProject(p+n*.031);
 if(max(abs(q.x),abs(q.y))>.998||q.z>1||q.z<0)return 1;
 float2 uv=q.xy*float2(.5,-.5)+.5;
 float occ=0;
 [unroll]for(int k=0;k<4;k++){
    float2 d=(float2(k&1,k>>1)-.5)*.00059;
    occ+=gardenMap.SampleCmpLevelZero(shadowSampler,uv+d,q.z-(day.w>5.5?.00023:.00009));
 }
 return occ*.25;
}
float4 gardenSample(float id,float2 uv){
 float tile=id-30;
 float2 offset=float2(fmod(tile,4),floor(tile*.25));
 return botanic.Sample(linearClamp,(offset+.003+.994*float2(uv.x,1-uv.y))*.25);
}
float handStroke(float2 uv,float fraction,float arm,float width){
 float sn,cs;sincos(fraction*(2*PI),sn,cs);
 float2 pt=uv-float2(.5,.5);
 float2 q=pt-float2(sn,cs)*clamp(dot(pt,float2(sn,cs)),-.055,arm);
 float aa=clamp(length(fwidth(uv)),.001,.051);
 return 1-smoothstep(width-aa*.42,width+aa*.42,length(q));
}
float3 gardenSky(float3 ray){
 // Thin beams scattered by moisture above the far shore. Evaluate them in
 // world space so a spectator on either bridge sees the same sweep.
 if(ray.z<.12||eye.z>150)return 0;
 float3 p=eye.xyz+ray*((154-eye.z)/ray.z);
 float h=p.y-9;
 if(h<=0||h>=146)return 0;
 float3 light=0;
 float time=focus.w>=0?focus.w:eye.w;
 [unroll]for(int j=0;j<3;j++){
    float side=j*11.2+20;
    float fan=.28+j*.26+sin(time*.457+j*.38)*.33;
    float dist=abs(abs(p.x)-side-h*fan);
    float a=dist/(.85+h*.036);
    float glow=.012*exp2(-a*a*.27)+.035*exp2(-a*a*2.4);
    light+=glow*lerp(float3(.32,.56,1),float3(.87,.28,.68),.5+.5*sin(time*.59+j*1.5));
 }
 return light*smoothstep(.5,12,h)*(1-smoothstep(29,125,h))*(1-day.x)*(.69+.3*sin(time*.43));
}

void gardenSurface(float3 p,float id,float2 uv,float dist,inout float3 n,inout float3 col,
                   inout float rough,inout float em,inout float ao){
 if(id>=30){
    float4 sampleColor=gardenSample(id,uv);
    float threshold=id<38?.3:(id==41?.235:.44);
    clip(sampleColor.a-threshold);
    col*=sampleColor.rgb*sampleColor.rgb*(1.16-.16*sampleColor.a);
    if(id<38){
       float speck=saturate(dot(sampleColor.rgb,float3(.43,.97,.13)));
       n=normalize(n+float3(.15*(uv.x-.5),.24+speck*.56,.11*(uv.y-.5)));
       ao*=.6+.4*uv.y;
       col*=(.84+.31*uv.y);
    }else if(id==39){
       float hands=max(handStroke(uv,day.z/12,.239,.017),handStroke(uv,day.z,.356,.011));
       col=lerp(col,float3(.023,.009,.015),hands);
    }else if(id==42){
       col*=.62+.51*uv.y;
    }
    return;
 }
 float2 pos=abs(n.y)>.66?p.xz:float2(abs(n.x)>.64?p.z:p.x,p.y);
 float3 grain=noiseMap.Sample(linearWrap,pos*.061).rgb-.5;
 float3 grit=noiseMap.Sample(linearWrap,pos*.472).rgb-.5;
 col*=1+.144*grain.x+.135*grit.y;
 if(id==21||id==22||id==25||id==29){
    float2 st=pos*(id==22?float2(2.86,4.36):id==21?float2(1.05,2.28):id==29?float2(.94,1.84):float2(1.78,2.83));
    if(id==25&&abs(n.y)>.78&&p.z<6){
       st=mul(float2x2(.707,-.707,.707,.707),pos)*2.17;
    }
    // Low-pass the fine bevels before they become subpixel.
    float2 pix=clamp(fwidth(st),.00005,2.4);
    st.x+=frac(floor(st.y)*.5);
    float2 block=frac(st)-.5;
    float2 edge=.5-abs(block);
    float2 width=id==22?float2(.024,.092):float2(.014,.026);
    float2 lines=1-smoothstep(width-pix*.4,width+.024+pix*.52,edge);
    float mortar=max(lines.x,lines.y)*(1-smoothstep(.08,.87,max(pix.x,pix.y)));
    float hash=frac(52.982*frac(dot(floor(st),float2(.06711056,.00583715))));
    col*=(1-.289*mortar)*(1+(hash-.5)*.169*(1-smoothstep(.07,.53,length(pix))));
    if(id==22)col*=.91+.29*block.y;
    float2 slope=sign(block)*lines*.24;
    float3 dx=abs(n.y)>.66?float3(slope.x,0,slope.y):abs(n.x)>.64?float3(0,slope.y,slope.x):float3(slope.x,slope.y,0);
    n=normalize(n+grit*.154+grain*.066+dx*(1-smoothstep(.09,.63,length(pix))));
    rough=clamp(rough+grain.g*.17+grit.b*.16,.17,.94);
 }
}
float3 gardenLighting(float3 p,float id,float3 n,float3 col,float ao){
 float t=(focus.w>=0?focus.w:eye.w)*environment.w;
 float3 wash=0;
 float night=(1-day.x)*(.93+.14*day.y);
 if(id>=30&&id<=37){
   float edge=sin(p.x*.58+p.z*.31)*.5+.5;
   float3 uplight=lerp(float3(.065,.13,.23),float3(.37,.154,.059),edge);
   wash=col*(.092+uplight*(.72+.21*n.y))*ao;
 }else if(id==25){
   float stripe=cos(p.x*2.12+p.z*.43);
   wash=col*float3(.026,.041,.097)*(.92+.08*stripe);
 }else if(id==21||id==22||id==23||id==24||id==26||id==27||id==29||id==40){
   if(p.z>105&&abs(p.x)<54){
      float height=p.y;
      float x=abs(p.x);
      float spot=.5+.5*sin(p.x*.92+sin(height*.25));
      float cycle=.5+.5*cos(t*.246+height*.11+x*.042);
      float3 rose=float3(.59,.059,.173);
      float3 violet=float3(.214,.063,.875);
      float3 blue=float3(.038,.245,1.12);
      float3 base=lerp(rose,violet,smoothstep(.1,.92,cycle));
      base=lerp(base,blue,.76*smoothstep(.32,.98,.5+.5*sin(.3*t+.141*height-.28*x)));
      float3 amber=float3(.94,.456,.166);
      float goldFront=exp(-square((height-17)/12)-square(x/10));
      base=lerp(base,amber,.49*goldFront);
      if(focus.w>=0&&environment.w>.5){
         float cool=smoothstep(7.7,9.6,t)*(1-smoothstep(13.7,15.2,t));
         float warm=smoothstep(15.3,16.8,t)*(1-smoothstep(20,21.8,t));
         float finale=smoothstep(22.8,24.4,t)*(1-smoothstep(27.8,30,t));
         base=lerp(base,lerp(violet,blue,.46+.42*sin(p.y*.22+t)),cool*.94);
         base=lerp(base,lerp(rose,amber,goldFront*.719),warm*.86);
         base=lerp(base,lerp(amber,rose,smoothstep(9,42,x)),finale*.813);
      }
      // Light ribbons and an eight-petal caustic are projected across several
      // independent towers. The pattern remains attached to their stonework.
      float2 path=float2(p.x,height-22);
      float a=atan2(path.y+.0001,path.x+.0001);
      float radius=length(path);
      float wavePhase=radius+2.2*sin(a*8+t*.46)-t*3.1;
      float petal=exp2(-square((frac(wavePhase*.056)-.5)*17));
      float sweep=smoothstep(.08,.93,.5+.5*sin(.534*t));
      float flood=.5+.5*cos(2.31*p.x+height*.076);
      float key=pow(saturate(dot(n,normalize(float3(-.55,.09,-.81)))),2);
      float beam=(.077+.265*spot+.53*key+.31*petal*sweep)*(.64+.3*flood);
      beam*=.84+.16*cos(height*.97+sin(x*.69));
      float3 tint=lerp(col,float3(1,.92,1),.36);
      wash=tint*base*beam*ao;
      wash+=float3(.46,.316,.224)*petal*sweep*.19*ao;
      if(id==22)wash=(blue*(.11+.11*spot)+violet*.063)*(.47+saturate(n.y))*(.62+.51*abs(n.x));
      if(id==23)wash=wash*1.051+float3(.059,.046,.063)*(.62+spot*.43)*ao;
      if(id==24)wash*=.115;
      if(id==26)wash*=.31;
      if(id==27)wash=amber*(.246+.186*spot+.156*abs(n.x));
      if(id==29)wash*=.34;
      wash*=.53+.47*smoothstep(1.4,8,height);
   }else{
      float weight=.63+.36*sin(p.x*.65+p.z*.33);
      wash=col*lerp(float3(.098,.096,.204),float3(.444,.149,.066),weight)*ao;
      if(id==27)wash+=float3(.159,.072,.031);
   }
 }
 return wash*night;
}
