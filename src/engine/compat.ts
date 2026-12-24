import {View} from './aim'
import {clamp,lightAt,outputSize,type V,type RGB} from './math'
import type {Particles,Painter} from './particles'
import {Renderer,WebGLUnavailable,type Visual} from './renderer'

// Retain the simulation, camera, sound and menus when a browser has no WebGL 2.
// This path deliberately has no meshes, HDR, depth buffer or reflection pass.
export function rendererFor(canvas:HTMLCanvasElement,view=new View()){
  try{return new Renderer(canvas,view)}
  catch(error){
    if(!(error instanceof WebGLUnavailable))throw error
    return new CanvasPreview(canvas,view)
  }
}

export class CanvasPreview implements Painter {
  width=0
  height=0
  readonly hdr=false
  private ctx:CanvasRenderingContext2D
  private focal=1
  private cp=1
  private sp=0
  private cy=1
  private sy=0
  private px=0
  private py=0
  private scale=1
  private budget=0
  constructor(public canvas:HTMLCanvasElement,public view:View){
    const context=canvas.getContext('2d',{alpha:false})
    if(!context)throw Error('当前设备无法创建画布。请释放图形内存并启用硬件加速，或使用 Windows 版。')
    this.ctx=context
  }
  async init(_scene:number){}
  dispose(){this.canvas.width=1;this.canvas.height=1}
  select(_scene:number){}
  resize(w:number,h:number,preset:number){
    const [width,height]=outputSize(Math.max(1,w),Math.max(1,h),preset,4096)
    if(this.width===width&&this.height===height)return
    this.canvas.width=this.width=width
    this.canvas.height=this.height=height
    this.view.aspect=width/height
  }
  private project(p:V){
    const y=p.y-this.view.height,depth=this.view.distance-p.x*this.sy-p.z*this.cy
    const z=depth*this.cp+y*this.sp
    if(z<.6)return false
    this.scale=this.focal/z
    this.px=this.width*.5+(p.x*this.cy-p.z*this.sy)*this.scale
    this.py=this.height*.5+(depth*this.sp-y*this.cp)*this.scale
    return this.px>=-128&&this.px<=this.width+128&&this.py>=-128&&this.py<=this.height+128
  }
  private color(c:RGB){
    return 'rgb('+Math.round(255*Math.sqrt(clamp(c[0])))+','+Math.round(255*Math.sqrt(clamp(c[1])))+','+Math.round(255*Math.sqrt(clamp(c[2])))+')'
  }
  star(p:V,size:number,c:RGB,energy:number,mode=0){
    if(energy<.014||!this.project(p))return
    const ctx=this.ctx
    const r=clamp(size*this.scale*.43,.85,mode?94:16)
    ctx.fillStyle=this.color(c);ctx.globalAlpha=clamp(energy*(mode?.14:.89))
    if(r<3)ctx.fillRect(this.px-r,this.py-r,r*2,r*2)
    else{ctx.beginPath();ctx.arc(this.px,this.py,r,0,Math.PI*2);ctx.fill()}
  }
  fog(p:V,size:number,c:RGB,alpha:number){
    this.star(p,size,c,alpha*.45,1)
  }
  stroke(a:V,b:V,width:number,c:RGB,energy:number){
    if(this.budget<=0||energy<.04||!this.project(a))return
    const x=this.px,y=this.py
    if(!this.project(b))return
    --this.budget
    const ctx=this.ctx
    ctx.globalAlpha=clamp(energy);ctx.strokeStyle=this.color(c)
    ctx.lineWidth=clamp(width*this.scale,.7,7)
    ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(this.px,this.py);ctx.stroke()
  }
  draw(world:Particles,vis:Visual){
    const ctx=this.ctx,v=this.view
    this.focal=.5*this.height/v.tangent
    this.cp=Math.cos(v.pitch);this.sp=Math.sin(v.pitch)
    this.cy=Math.cos(v.yaw);this.sy=Math.sin(v.yaw)
    const {day,sunset}=lightAt(vis.time)
    world.daylight=day
    const horizon=clamp(.5+this.focal*this.sp/this.cp/this.height,.12,.98)
    const sky=ctx.createLinearGradient(0,0,0,this.height)
    sky.addColorStop(0,day>.5?'#438ec3':'#050617')
    sky.addColorStop(horizon,sunset>.4?'#df735a':day>.5?'#b2dcef':['#432c50','#203755','#174445','#1f2544'][vis.scene])
    sky.addColorStop(1,day>.5?'#366e97':'#050916')
    ctx.globalAlpha=1;ctx.globalCompositeOperation='source-over'
    ctx.fillStyle=sky;ctx.fillRect(0,0,this.width,this.height)
    ctx.fillStyle=day>.5?'#30586b':'#080e20'
    for(let i=0;i<128;i++){
      const x=i*this.width/128,h=this.height*(.03+.016*Math.sin(i*.87)+.017*Math.cos(i*.07+vis.scene))
      ctx.fillRect(x,this.height*horizon-h,this.width/128+1,h+1)
    }
    ctx.globalCompositeOperation='lighter';this.budget=10000
    world.draw(this)
    ctx.globalAlpha=1;ctx.globalCompositeOperation='source-over'
  }
  async photo(world:Particles,vis:Visual){
    this.draw(world,vis)
    return new Promise<Blob>((ok,fail)=>this.canvas.toBlob(b=>b?ok(b):fail(Error('图片生成失败')),'image/png'))
  }
}
