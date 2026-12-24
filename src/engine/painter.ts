import * as T from 'three'
import type { Painter } from './particles'
import type { RGB,V } from './math'
// Preserve the opaque scenery mask for the water compositor. Light sprites
// contribute radiance only, including the dim outer pixels of a launch flash.
const additive={
  blending:T.CustomBlending, blendSrc:T.OneFactor, blendDst:T.OneFactor,
  blendSrcAlpha:T.ZeroFactor, blendDstAlpha:T.OneFactor
} as const

const maxSpritePixels=1430
const pointsVertex=`
attribute vec4 colorPower;
attribute vec2 options;
uniform float pixels;
varying vec4 light;
varying float mode;
void main(){
  vec4 p=modelViewMatrix*vec4(position,1.);
  gl_Position=projectionMatrix*p;
  float d=min(${maxSpritePixels}.,options.x*pixels/max(.01,-p.z));
  gl_PointSize=max(2.,d);
  light=vec4(colorPower.rgb,colorPower.a*min(1.,.56*d));
  mode=options.y;
}`
const pointsFrag=`
varying vec4 light;
varying float mode;
void main(){
  vec2 uv=gl_PointCoord*2.-1.;
  float r=dot(uv,uv);
  if(r>1.)discard;
  vec3 c;
  if(mode>.5) {
    c=light.rgb*light.a*max(0.,exp(-4.77*r)-.0085);
  }else{
    float inner=exp(-25.*r);
    float outer=exp(-5.66*r);
    c=light.a*(light.rgb*(inner*.97+.78*outer)+vec3(.62,.53,.45)*inner*inner);
  }
  gl_FragColor=vec4(c,1.);
}`
const fogFrag=`
uniform sampler2D puff;
varying vec4 light;
varying float mode;
void main(){
  float s=sin(mode),c=cos(mode);
  vec2 p=mat2(c,s,-s,c)*(gl_PointCoord-vec2(.5))+.5;
  float alpha=texture2D(puff,p).r;
  gl_FragColor=vec4(light.rgb,clamp(alpha*light.a,0.,1.));
}`
const lineVertex=`
attribute vec3 aPos, bPos;
attribute vec3 dim;
attribute vec3 tone;
uniform vec2 viewSize;
uniform float pixels;
varying vec3 light;
varying float edge;
void main(){
  vec4 v0=modelViewMatrix*vec4(aPos,1.);
  vec4 v1=modelViewMatrix*vec4(bPos,1.);
  vec4 p0=projectionMatrix*v0;
  vec4 p1=projectionMatrix*v1;
  vec2 axis=(p1.xy/p1.w-p0.xy/p0.w)*viewSize;
  vec2 tangent=axis/max(.0001,length(axis));
  vec2 perp=vec2(-tangent.y,tangent.x);
  vec4 p=mix(p0,p1,position.x);
  float width=dim.x*pixels/max(.01,-mix(v0.z,v1.z,position.x));
  float cover=max(1.68,width*1.84);
  vec2 shift=(perp*position.y*cover+tangent*(position.x-.5)*.96)/viewSize;
  gl_Position=vec4(p.xy+shift*p.w,p.zw);
  if(v0.z>-.04||v1.z>-.04)gl_Position=vec4(0.,0.,-2.,1.);
  light=tone*mix(dim.y,dim.z,position.x)*min(1.,.79*width);
  edge=position.y;
}`
const lineFrag=`
varying vec3 light;
varying float edge;
void main(){
  float f=1.-edge*edge;
  gl_FragColor=vec4(light*f*f*1.23,1.);
}`

function layer(max:number,shader:string,uniforms:Record<string,T.IUniform>,normal=false){
  const packed=new T.InterleavedBuffer(new Float32Array(max*9),9)
  packed.setUsage(T.DynamicDrawUsage)
  const geometry=new T.BufferGeometry()
  geometry.setAttribute('position',new T.InterleavedBufferAttribute(packed,3,0))
  geometry.setAttribute('colorPower',new T.InterleavedBufferAttribute(packed,4,3))
  geometry.setAttribute('options',new T.InterleavedBufferAttribute(packed,2,7))
  const material=new T.ShaderMaterial({
    vertexShader:pointsVertex,fragmentShader:shader,uniforms,
    depthWrite:false,depthTest:true,transparent:true,...(normal?{blending:T.NormalBlending}:additive)
  })
  const node=new T.Points(geometry,material)
  node.frustumCulled=false
  node.renderOrder=normal?1:4
  return {packed,node,values:packed.array as Float32Array,count:0}
}
function segments(max:number,uniforms:Record<string,T.IUniform>){
  const packed=new T.InstancedInterleavedBuffer(new Float32Array(max*12),12)
  packed.setUsage(T.DynamicDrawUsage)
  const geometry=new T.InstancedBufferGeometry()
  geometry.setIndex([0,1,2,2,1,3])
  geometry.setAttribute('position',new T.Float32BufferAttribute([0,-1,0,1,-1,0,0,1,0,1,1,0],3))
  geometry.setAttribute('aPos',new T.InterleavedBufferAttribute(packed,3,0))
  geometry.setAttribute('bPos',new T.InterleavedBufferAttribute(packed,3,3))
  geometry.setAttribute('dim',new T.InterleavedBufferAttribute(packed,3,6))
  geometry.setAttribute('tone',new T.InterleavedBufferAttribute(packed,3,9))
  const material=new T.ShaderMaterial({
    vertexShader:lineVertex,fragmentShader:lineFrag,uniforms,
    depthWrite:false,depthTest:true,transparent:true,side:T.DoubleSide,
    ...additive
  })
  material.forceSinglePass=true
  const node=new T.Mesh(geometry,material)
  node.renderOrder=3
  node.frustumCulled=false
  return {packed,node,values:packed.array as Float32Array,count:0}
}

type Layer=ReturnType<typeof layer>
function dot(layer:Layer,p:V,size:number,col:RGB,power:number,mode:number) {
  const a=layer.values
  let i=layer.count
  if(i>=a.length||power<.014)return
  a[i++]=p.x;a[i++]=p.y;a[i++]=p.z
  a[i++]=col[0];a[i++]=col[1];a[i++]=col[2];a[i++]=power
  a[i++]=size;a[i++]=mode
  layer.count=i
}
export class LightPainter implements Painter {
  private uniforms={pixels:{value:1},viewSize:{value:new T.Vector2()},puff:{value:null as T.Texture|null}}
  dots=layer(145000,pointsFrag,this.uniforms)
  clouds=layer(1550,fogFrag,this.uniforms,true)
  lines=segments(104000,this.uniforms)
  constructor(scene:T.Scene,smoke:T.Texture){
    this.uniforms.puff.value=smoke
    scene.add(this.dots.node,this.clouds.node,this.lines.node)
  }
  dispose(){
    for(const layer of [this.dots,this.clouds,this.lines]){
      layer.node.removeFromParent()
      layer.node.geometry.dispose()
      layer.node.material.dispose()
    }
    this.uniforms.puff.value?.dispose()
    this.uniforms.puff.value=null
  }
  begin(w:number,h:number,scale:number){
    this.dots.count=this.clouds.count=this.lines.count=0
    this.uniforms.pixels.value=scale
    this.uniforms.viewSize.value.set(w,h)
  }
  star(p:V,size:number,c:RGB,power:number,mode=0){dot(this.dots,p,size,c,power,mode)}
  fog(p:V,size:number,c:RGB,alpha:number,spin:number){dot(this.clouds,p,size,c,alpha,spin)}
  stroke(a:V,b:V,width:number,c:RGB,power:number,tail=1){
    const s=this.lines,d=s.values
    let i=s.count
    if(i>=d.length||power<.012)return
    d[i++]=a.x;d[i++]=a.y;d[i++]=a.z
    d[i++]=b.x;d[i++]=b.y;d[i++]=b.z
    d[i++]=width;d[i++]=power;d[i++]=power*tail
    d[i++]=c[0];d[i++]=c[1];d[i++]=c[2]
    s.count=i
  }
  end(){
    for(const l of [this.dots,this.clouds,this.lines]){
      l.node.visible=l.count>0
      if(!l.node.visible)continue
      l.packed.clearUpdateRanges()
      l.packed.addUpdateRange(0,l.count)
      l.packed.needsUpdate=true
    }
    this.dots.node.geometry.setDrawRange(0,this.dots.count/9)
    this.clouds.node.geometry.setDrawRange(0,this.clouds.count/9)
    this.lines.node.geometry.instanceCount=this.lines.count/12
  }
}
