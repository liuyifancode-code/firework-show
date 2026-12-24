import * as T from 'three'
import skyFrag from './sky.glsl'
import composeFrag from './compose.glsl'
import filterFrag from './filter.glsl'
import skyline from '../../assets/bund.webp'
import snowy from '../../assets/alpine.webp'
import mountain from '../../assets/lake.webp'
import puff from '../../assets/smoke.webp'
import sky from '../../assets/skies.webp'
import wave from '../../assets/water.webp'
import moon from '../../assets/moon.webp'
import { LightPainter } from './painter'
import { lightAt, outputSize } from './math'
import { View } from './aim'
import { Particles } from './particles'
import { Stage } from './stage'

const screenVertex=`varying vec2 vUv;
  void main(){vUv=uv;gl_Position=vec4(position.xy,0.,1.);}`
function screenMat(fragmentShader:string,uniforms:Record<string,T.IUniform>){
  return new T.ShaderMaterial({vertexShader:screenVertex,fragmentShader,uniforms,depthTest:false,depthWrite:false})
}
function target(type:T.TextureDataType,depthBuffer=false){
  return new T.WebGLRenderTarget(1,1,{type,depthBuffer,magFilter:T.LinearFilter,minFilter:T.LinearFilter,generateMipmaps:false})
}
async function imageMap(url:string,repeat:T.Wrapping=T.ClampToEdgeWrapping,wrapY=false){
  const tex=await new T.TextureLoader().loadAsync(url)
  tex.wrapS=repeat
  if(wrapY)tex.wrapT=repeat
  return tex
}

export interface Visual {
  width:number; height:number; res:number; scene:number; time:number; bloom:number; water:number; decor:boolean
}
export class WebGLUnavailable extends Error {}
export class Renderer {
  gpu:T.WebGLRenderer
  scene=new T.Scene()
  readonly hdr:boolean
  private disposed=false
  camera=new T.PerspectiveCamera(55,1,.04,2300)
  private flatCamera=new T.OrthographicCamera(-1,1,1,-1,0,1)
  private screen=new T.Scene()
  private quad=new T.Mesh(new T.PlaneGeometry(2,2),new T.ShaderMaterial())
  private settings={
    eyeDir:{value:new T.Vector3()},eyeUp:{value:new T.Vector3()},eyeRight:{value:new T.Vector3()},
    span:{value:new T.Vector2()},invPixel:{value:new T.Vector2()},day:{value:0},sunset:{value:0},hour:{value:21},
    sceneId:{value:0},pitch:{value:.167},clockTime:{value:0},water:{value:1},bloom:{value:1},
    grain:{value:1.16},decor:{value:1},wind:{value:.8},
    skyMap:{value:null as T.Texture|null},moonMap:{value:null as T.Texture|null},
    terrain:{value:null as T.Texture|null},waves:{value:null as T.Texture|null}
  }
  private target:T.WebGLRenderTarget
  private glow:T.WebGLRenderTarget[]
  private sky:T.ShaderMaterial
  private resolve:T.ShaderMaterial
  private filter:T.ShaderMaterial
  private stage!:Stage
  private terrain:T.Texture[]=[]
  private flash=new T.Vector3()
  painter!:LightPainter
  errors:string[]=[]
  width=0
  height=0
  maxSize=8192
  constructor(public canvas:HTMLCanvasElement,public view=new View()){
    const gl=canvas.getContext('webgl2',{alpha:false,antialias:false,depth:true,stencil:false,powerPreference:'high-performance',preserveDrawingBuffer:false})
    if(!gl)throw new WebGLUnavailable('WebGL 2 不可用')
    this.gpu=new T.WebGLRenderer({canvas,context:gl,antialias:false,alpha:false})
    this.gpu.autoClear=false
    this.gpu.debug.onShaderError=(ctx,program,vert,frag)=>{
      const str=[ctx.getProgramInfoLog(program),ctx.getShaderInfoLog(vert),ctx.getShaderInfoLog(frag)].filter(Boolean).join('\n')
      if(!this.errors.length)this.errors.push(str||"shader link failed")
      console.error(str)
    }
    this.maxSize=Math.min(8192,gl.getParameter(gl.MAX_RENDERBUFFER_SIZE),gl.getParameter(gl.MAX_TEXTURE_SIZE))
    this.quad.frustumCulled=false
    this.screen.add(this.quad)
    this.hdr=!!gl.getExtension('EXT_color_buffer_float')
    const type=this.hdr?T.HalfFloatType:T.UnsignedByteType
    this.target=target(type,true)
    this.glow=Array.from({length:5},()=>target(type))
    this.quad.material.dispose()
    this.sky=screenMat(skyFrag,this.settings)
    this.quad.material=this.sky
    this.filter=screenMat(filterFrag,{delta:{value:new T.Vector2()},threshold:{value:0},src:{value:null}})
    this.resolve=screenMat(composeFrag,{...this.settings,sceneTex:{value:this.target.texture},
      lightA:{value:this.glow[1].texture},lightB:{value:this.glow[2].texture},
      lightC:{value:this.glow[3].texture},lightD:{value:this.glow[4].texture}})
  }
  async init(id=0){
    const [bund,lake,peaks,night,waves,luna,smoke]=await Promise.all([
      imageMap(skyline,T.MirroredRepeatWrapping),imageMap(mountain,T.RepeatWrapping),
      imageMap(snowy,T.MirroredRepeatWrapping),imageMap(sky,T.RepeatWrapping),
      imageMap(wave,T.RepeatWrapping,true),imageMap(moon),imageMap(puff)
    ])
    if(this.disposed){
      for(const map of [bund,lake,peaks,night,waves,luna,smoke])map.dispose()
      return
    }
    this.terrain=[bund,lake,peaks,lake]
    this.settings.skyMap.value=night
    this.settings.waves.value=waves
    this.settings.moonMap.value=luna
    this.painter=new LightPainter(this.scene,smoke)
    this.select(id)
  }
  dispose(){
    if(this.disposed)return
    this.disposed=true
    this.stage?.dispose()
    this.painter?.dispose()
    for(const map of new Set([...this.terrain,this.settings.skyMap.value,this.settings.waves.value,this.settings.moonMap.value]))map?.dispose()
    for(const buffer of [this.target,...this.glow])buffer.dispose()
    for(const mat of [this.sky,this.resolve,this.filter])mat.dispose()
    this.quad.geometry.dispose()
    this.screen.clear();this.scene.clear()
    this.terrain.length=0
    this.gpu.dispose()
  }
  select(id:number) {
    this.stage?.dispose()
    this.stage=new Stage(this.scene,id)
    this.settings.sceneId.value=id
    this.settings.terrain.value=this.terrain[id]
  }
  resize(w:number,h:number,preset=2560) {
    const [width,height]=outputSize(Math.max(1,w),Math.max(1,h),preset,this.maxSize)
    if(this.width===width&&this.height===height)return
    this.width=width;this.height=height
    this.gpu.setSize(width,height,false)
    if(this.gpu.getContext().drawingBufferWidth!==width||this.gpu.getContext().drawingBufferHeight!==height)throw new Error('显卡没有分配足够的绘图空间。请切换到 2K 或关闭其他占用显存的应用。')
    this.view.aspect=width/height
    this.target.setSize(width,height)
    this.glow.forEach((g,i)=>g.setSize(Math.ceil(width/(2<<i)),Math.ceil(height/(2<<i))))
    this.settings.invPixel.value.set(1/width,1/height)
  }
  private pass(mat:T.ShaderMaterial,to:T.WebGLRenderTarget|null){
    this.quad.material=mat
    this.gpu.setRenderTarget(to)
    this.gpu.render(this.screen,this.flatCamera)
  }
  draw(world:Particles,vis:Visual) {
    if(this.stage.id!==vis.scene)this.select(vis.scene)
    const u=this.settings, view=this.view, cam=this.camera
    const {day,sunset,h}=lightAt(vis.time)
    u.clockTime.value=world.now
    u.wind.value=world.wind;u.hour.value=h;u.sunset.value=sunset;u.day.value=world.daylight=day
    u.pitch.value=view.pitch;u.water.value=vis.water
    u.decor.value=vis.decor?1:0
    u.bloom.value=vis.bloom*(1-day*.68-sunset*.39)*.72
    cam.position.copy(view.eye)
    cam.fov=view.fov
    cam.aspect=view.aspect
    cam.rotation.set(view.pitch,view.yaw,0,'YXZ')
    cam.updateProjectionMatrix()
    cam.updateMatrixWorld()
    u.eyeRight.value.setFromMatrixColumn(cam.matrixWorld,0)
    u.eyeUp.value.setFromMatrixColumn(cam.matrixWorld,1)
    u.eyeDir.value.setFromMatrixColumn(cam.matrixWorld,2).negate()
    u.span.value.set(view.tangent*view.aspect,view.tangent)
    this.painter.begin(this.width,this.height,.5*this.height/view.tangent)
    this.flash.set(0,0,0)
    if(world.flashes)for(const g of world.glows){
      if(g.size<26)continue
      const light=g.energy*(1-(world.now-g.start)/g.life)**2*.42
      this.flash.x+=light*g.col[0]; this.flash.y+=light*g.col[1]; this.flash.z+=light*g.col[2]
    }
    this.flash.clampScalar(0,1.28)
    this.stage.draw(world.now,day,world.wind,vis.decor,this.flash,this.painter,view)
    world.draw(this.painter)
    this.painter.end()
    this.gpu.setRenderTarget(this.target)
    this.gpu.clear(true,true,true)
    this.pass(this.sky,this.target)
    this.gpu.render(this.scene,cam)
    let prev=this.target
    for(let i=0;i<this.glow.length;i++){
      const f=this.filter.uniforms
      f.src.value=prev.texture
      f.delta.value.set(1/prev.width,1/prev.height)
      f.threshold.value=i===0?.638+day*.66+sunset*.47:0
      this.pass(this.filter,this.glow[i])
      prev=this.glow[i]
    }
    this.pass(this.resolve,null)
    if(this.errors.length)throw new Error('图形着色器未能加载，请升级显卡驱动或浏览器。')
  }
  // Copy the rendered frame within this task. PNG encoding can finish after a resize, the next frame or even a device loss.
  async photo(world:Particles,vis:Visual,type='image/png',quality=1){
    this.draw(world,vis)
    const frozen=document.createElement('canvas')
    frozen.width=this.width;frozen.height=this.height
    const ctx=frozen.getContext('2d',{alpha:false})
    if(!ctx||this.gpu.getContext().isContextLost())throw Error('无法读取游戏画面')
    ctx.drawImage(this.canvas,0,0)
    try{
      return await new Promise<Blob>((resolve,reject)=>frozen.toBlob(b=>b?resolve(b):reject(Error('图片生成失败')),type,quality))
    }finally{frozen.width=frozen.height=1}
  }
}
