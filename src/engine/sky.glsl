varying vec2 vUv;
uniform sampler2D terrain, skyMap, moonMap, waves;
uniform vec3 eyeRight, eyeUp, eyeDir;
uniform vec2 span;
uniform float clockTime, day, sunset, hour, wind;
uniform int sceneId;
uniform float decor;
const float PI=3.14159265359;

vec3 sky(vec3 ray){
  float a=atan(ray.x,-ray.z);
  float u=fract(.5+a/(2.*PI));
  float h=clamp(ray.y,0.,1.);
  float alt=asin(h);
  float t=clockTime;
  float band=clamp(alt*2./PI,.002,.998);
  vec2 uv=vec2(u,band);
  float gal=texture2D(skyMap,vec2(fract(uv.x-.19),uv.y/3.)).r;
  float stars=texture2D(skyMap,vec2(fract(uv.x-.19),.6666667+uv.y/3.)).r;
  float cloud=texture2D(skyMap,vec2(fract(uv.x+t*wind*.00038+.07),.3333333+uv.y/3.)).r;
  float noise=texture2D(waves,vec2(uv.x*6.,uv.y*1.24)).b;
  float thin=pow(smoothstep(.19,.85,cloud),1.55);
  float edge=exp(-7.1*alt);
  float hazy=exp(-3.95*alt);
  vec3 dark=vec3(.012,.021,.063);
  vec3 haze=vec3(.09,.135,.27);
  vec3 glow=vec3(.154,.092,.136);
  if(sceneId==1){haze=vec3(.044,.134,.211);glow=vec3(.30,.182,.114);}
  if(sceneId==2){haze=vec3(.049,.138,.273);glow=vec3(.10,.272,.235);}
  if(sceneId==3){haze=vec3(.065,.131,.25);glow=vec3(.228,.123,.235);}
  vec3 night=dark+hazy*haze+edge*glow;
  float lightHaze=.32+.68*noise;
  night+=vec3(.06,.057,.095)*thin*lightHaze*(hazy+.38);
  night+=mix(vec3(.072,.081,.21),vec3(.17,.145,.259),gal)*gal*(.15+noise*.73)*smoothstep(.04,.72,h);
  night+=(stars*.24+stars*stars*.25)*vec3(.76,.83,1.)*smoothstep(.046,.46,h)*(1.-thin*.58);
  if(sceneId==2&&decor>0.) {
    float w=a*.88+sin(a*2.7+t*.071)*.26+t*.023;
    float au=.255+.115*sin(5.*w)+.085*sin(9.5*w);
    float drift=alt-au;
    float veil=texture2D(waves,vec2(w*.26+drift*.036,t*.0081+.043*drift)).b;
    float beams=texture2D(waves,vec2(w*.54+drift*.057,t*.010+drift*.067)).r;
    float strength=smoothstep(-.03,.057,drift)*exp(-max(0.,drift)*5.7)*(.35+veil+beams*.36);
    night+=mix(vec3(.026,.44,.316),vec3(.21,.099,.42),smoothstep(.08,.46,drift))*strength*(.62-.21*cos(a*5.4));
  }
  float angle=hour<12.?-.62:.66;
  float sunH=(hour-5.8)*(18.85-hour)*.0265;
  vec3 sunRay=normalize(vec3(sin(angle)*cos(sunH),sin(sunH),-cos(angle)*cos(sunH)));
  float sunDist=length(ray-sunRay);
  vec3 skyDay=mix(vec3(.77,.878,.99),vec3(.055,.30,.69),pow(smoothstep(-.11,1.06,h),.63));
  skyDay=mix(skyDay,vec3(.94,.97,1.),thin*(.56+.27*h));
  skyDay+=vec3(.25,.232,.17)*exp(-sunDist*4.1);
  vec3 skyCol=mix(night,skyDay,day);
  vec3 dusk=mix(vec3(.89,.453,.238),vec3(.25,.199,.426),smoothstep(-.032,.38,alt));
  dusk=mix(dusk,vec3(.046,.089,.218),smoothstep(.22,1.065,alt));
  dusk+=thin*vec3(.3,.126,.081)*(.43+edge);
  dusk+=vec3(.42,.184,.058)*exp(-sunDist*4.2);
  skyCol=mix(skyCol,dusk,clamp(sunset*.96,0.,1.));
  skyCol+=vec3(1.25,.91,.46)*(1.-smoothstep(.026,.028,sunDist))*clamp(day+sunset,0.,1.);
  float moonAngle=sceneId==3?.52:sceneId==1?-.42:sceneId==2?.608:-.637;
  float altitude=.298+.099*cos((hour-1.)*PI/10.);
  vec3 mdir=vec3(sin(moonAngle)*cos(altitude),sin(altitude),-cos(moonAngle)*cos(altitude));
  vec2 mxy=vec2(dot(mdir,eyeRight),dot(mdir,eyeUp))/max(.001,dot(mdir,eyeDir));
  vec2 mc=(vUv*2.-1.)*span-mxy;
  float distM=length(mc);
  float moonSize=sceneId==1?.041:sceneId==3?.033:sceneId==2?.016:.015;
  float ambient=(1.-day)*(1.-sunset*.85);
  float md=distM/moonSize;
  skyCol+=ambient*vec3(.082,.107,.158)*exp(-md*.36);
  if(md<1.04){
    vec2 cr=mc/moonSize;
    float maria=texture2D(moonMap,.5+cr*.5).r;
    float edgeLight=sqrt(max(0.,1.-dot(cr,cr)));
    float shade=sceneId==0?smoothstep(-.18,.14,cr.x-.61*edgeLight+.45*cr.y):.92;
    skyCol=mix(skyCol,vec3(1.,.941,.816)*pow(maria,2.1)*(.76+edgeLight*.18),ambient*(1.-smoothstep(.949,1.015,md))*shade);
  }
  return skyCol;
}

void main(){
  vec2 p=(vUv*2.-1.)*span;
  vec3 ray=normalize(eyeDir+p.x*eyeRight+p.y*eyeUp);
  if(ray.y<-.012){gl_FragColor=vec4(0.);return;}
  vec3 col=sky(ray);
  float a=atan(ray.x,-ray.z);
  float h=asin(max(ray.y,0.));
  if(sceneId==0&&h<.255){
    // Curved matte for the far shore. The lights and waterfront are reprojected
    // separately from the 3D foreground and the atmospheric sky.
    float u=a/PI+.435+.124*sin(a);
    float v=h/.245;
    vec4 land=texture2D(terrain,vec2(u,v));
    vec3 city=land.rgb;
    city=pow(city,vec3(1.27))*vec3(.924,.942,.994)+vec3(.008,.012,.034);
    city+=max(city-.68,0.)*.44;
    vec3 daylight=vec3(.265,.352,.447)+land.rgb*vec3(.349,.319,.276);
    city=mix(city,daylight,day*.9);
    float lit=1.-day;
    city+=sunset*vec3(.089,.042,.059);
    float heat=.081*exp(-h*14.);
    col+=lit*heat*vec3(.83,.27,.57);
    col=mix(col,city,land.a*(1.-smoothstep(.986,1.,v)));
  }else if(sceneId==1&&h<.35){
    vec4 land=texture2D(terrain,vec2(.467+a/(2.*PI),h/.347));
    vec3 mount=vec3(.016,.031,.057)+land.rgb*vec3(.084,.129,.235)+h*.243;
    mount=mix(mount,land.rgb*vec3(.72,.89,.784)+vec3(.091,.17,.185),day);
    mount+=sunset*vec3(.076,.024,.027);
    col=mix(col,mount,land.a);
  }else if(sceneId==2&&h<.45){
    vec4 land=texture2D(terrain,vec2(.49+a/PI+.031*sin(a),h/.443));
    vec3 mountain=vec3(.012,.018,.05)+land.rgb*vec3(.52,.79,.95);
    mountain+=vec3(.0,.086,.077)*exp(-h*18.);
    mountain=mix(mountain,land.rgb*1.42+vec3(.117,.178,.237),day);
    mountain+=sunset*vec3(.172,.081,.118);
    col=mix(col,mountain,land.a*(1.-smoothstep(.413,.442,h)));
  }else if(sceneId==3&&h<.14){
    vec4 land=texture2D(terrain,vec2(.549+a/PI-.054*sin(a),h/.138));
    vec3 mountain=mix(vec3(.025,.055,.105)+land.rgb*.06,vec3(.158,.256,.35)+land.rgb*.51,day);
    col=mix(col,mountain,land.a*smoothstep(.14,.61,abs(a)));
  }
  gl_FragColor=vec4(col,1.);
}
