varying vec2 vUv;
uniform sampler2D src;
uniform vec2 delta;
uniform float threshold;
void main(){
  vec2 d=delta;
  vec3 a=texture2D(src,vUv+d*vec2(.5,.5)).rgb;
  vec3 b=texture2D(src,vUv+d*vec2(-.5,.5)).rgb;
  vec3 c=texture2D(src,vUv+d*vec2(.5,-.5)).rgb;
  vec3 e=texture2D(src,vUv-d*.5).rgb;
  vec3 color=(a+b+c+e)*.25;
  if(threshold>.0){
    float peak=max(max(color.r,color.g),color.b);
    color*=smoothstep(threshold*.37,threshold*1.34,peak)*.92;
  }else {
    vec3 outer=texture2D(src,vUv+d*vec2(1.49,0.)).rgb+texture2D(src,vUv-d*vec2(1.49,0.)).rgb+
      texture2D(src,vUv+d*vec2(0.,1.49)).rgb+texture2D(src,vUv-d*vec2(0.,1.49)).rgb;
    color=color*.54+outer*.115;
  }
  gl_FragColor=vec4(color,1.);
}
