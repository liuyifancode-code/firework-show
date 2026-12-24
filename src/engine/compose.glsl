varying vec2 vUv;
uniform sampler2D sceneTex, lightA, lightB, lightC, lightD, waves;
uniform float clockTime, day, sunset, wind, bloom, pitch, water, grain;
uniform vec2 span, invPixel;
uniform int sceneId;
float random(vec2 p){
  vec3 p3=fract(vec3(p.xyx)*.1031);
  p3+=dot(p3,p3.yzx+33.33);
  return fract((p3.x+p3.y)*p3.z);
}
vec3 scatter(vec2 source){
  return texture2D(lightA,source).rgb*.345
    +texture2D(lightB,source).rgb*.446
    +texture2D(lightC,source).rgb*.545
    +texture2D(lightD,source).rgb*.723;
}
vec3 surface(vec2 xy,float alt) {
  float t=clockTime*.112;
  float d=clamp(-alt,0.,1.);
  float nz=max(.0001,d);
  float horizon=tan(pitch+.006);
  float f=xy.y;
  // Reflect the eye ray in the horizontal water plane in camera space.
  float cy=cos(2.*(pitch+.006)),sy=sin(2.*(pitch+.006));
  float den=max(.12,cy-sy*f);
  vec2 mirror=vec2(xy.x/den,(-sy-cy*f)/den)/span*.5+.5;
  vec2 surfaceUV=vec2(xy.x*.215/(.146+nz),-log(nz+.047)*.96);
  float speed=(.58+.065*abs(wind));
  vec2 n1=texture2D(waves,surfaceUV*.62+vec2(t*.066,.063*t)*speed,-1.47).rg-.5;
  vec2 n2=texture2D(waves,surfaceUV*1.37-vec2(t*.062,t*.085)*speed,-1.24).rg-.5;
  vec2 n3=texture2D(waves,surfaceUV*.239+vec2(t*.035,-t*.036),-1.34).rg-.5;
  vec2 rip=n1+n2*.8+n3*.83;
  float factor=water*(sceneId==3?1.32:sceneId==1?.7:1.)*(.856+abs(wind)*.092);
  float s=clamp(.33+d*2.56,.1,1.21)*factor;
  vec2 distortion=vec2((.018+.032*d)*s/span.x,(.156+.27*d)*s)*smoothstep(0.,.044,d);
  float lineNoise=random(floor(gl_FragCoord.xy*vec2(.21,1.)))*.41-.205;
  vec2 reflected=mirror+distortion*(rip+vec2(0.,lineNoise*.4));
  float shore=.5+horizon*.5/span.y+.0015;
  reflected.y=shore+abs(reflected.y-shore);
  // Keep the bright sky in the reflected field even when the camera points up.
  reflected.y=1.-abs(1.-reflected.y);
  vec2 off=vec2(.0018,.013)*s;
  vec3 clearRay=texture2D(sceneTex,reflected).rgb;
  vec3 softRay=(texture2D(sceneTex,reflected+off).rgb+texture2D(sceneTex,reflected-off).rgb)*.5;
  vec3 reflectedColor=mix(clearRay,softRay,.4);
  reflectedColor+=bloom*(scatter(reflected)*.98+scatter(mirror)*.54);
  reflectedColor+=texture2D(lightC,reflected*.5+mirror*.5).rgb*.34;
  // A broad lobe towards the far shore adds broken columns of reflected light
  // from low windows between the short, bright specular ripples.
  vec2 streetRay=vec2(reflected.x,shore+(reflected.y-shore)*.24);
  vec3 column=texture2D(lightB,streetRay).rgb*.98+texture2D(lightC,streetRay).rgb*.65;
  column+=texture2D(sceneTex,streetRay).rgb*.29;
  float caustic=pow(clamp(.41+rip.x+.36*rip.y+lineNoise,.0,1.),2.);
  reflectedColor+=column*(1.-day*.9)*caustic*max(.0,1.44-d*2.18);
  vec3 lakeColor=mix(vec3(.005,.014,.032),vec3(.035,.164,.234),day);
  float z=smoothstep(0.,.32,d);
  float fresnel=(.85-.32*z)*(1.+(1.-day)*.27);
  float spec=clamp(.875+rip.y*.86-lineNoise*.46,.38,1.51);
  lakeColor+=vec3(.014,.021,.044)*clamp(spec-.6,0.,1.);
  if(sceneId==2)lakeColor+=vec3(.012,.04,.058)*z;
  return lakeColor+reflectedColor*fresnel*spec*vec3(.864,.935,.983);
}
void main(){
  vec2 p=(vUv-.5)*2.*span;
  float alt=sin(pitch+.006)+cos(pitch+.006)*p.y;
  vec4 sampleColor=texture2D(sceneTex,vUv);
  vec3 base=sampleColor.rgb;
  vec3 col;
  if(alt<0.){
    col=surface(p,alt);
    // Real nearby objects (a sparkler or a dock) may extend across the horizon.
    if(alt<-.012)col=col*(1.-clamp(sampleColor.a,0.,1.))+base+texture2D(lightA,vUv).rgb*.14*bloom;
  }else{
    col=base+bloom*scatter(vUv);
  }
  vec2 q=(vUv-.5)*vec2(1.,.84);
  col*=1.017-.45*dot(q,q);
  col+=vec3(.003,.002,.007);
  vec3 excess=max(col-.68,0.);
  col=min(col,vec3(.68))+.32*(1.-exp(-excess*3.125));
  col+=grain*(random(gl_FragCoord.xy)-.5)/255.;
  gl_FragColor=vec4(col,1.);
}
