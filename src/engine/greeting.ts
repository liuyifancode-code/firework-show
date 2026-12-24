import type {View} from './aim'
import type {Particles,Path} from './particles'
import {clamp,pt,mix,straw,pearl,gold,pink,ice,hueMap,rainbow,TAU} from './math'
import type {Hue} from '../catalog'

export function sanitizeWish(s:string) {
  return Array.from(s.replace(/[\x00-\x1f\x7f]/g,'').trim()).slice(0,8).join('')
}
// Build the formation from font coverage. Each lit sample becomes a 3D star
// with its own lift, depth, radiance, little oscillations and fall time.
export function greeting(w:Particles,view:View,input:string,hue:Hue='auto'){
  const message=sanitizeWish(input)||'新年快乐'
  const canvas=document.createElement('canvas')
  const ctx=canvas.getContext('2d',{willReadFrequently:true})!
  const font='700 108px "Microsoft YaHei","PingFang SC",sans-serif'
  ctx.font=font
  const width=canvas.width=Math.ceil(ctx.measureText(message).width+16)
  const height=canvas.height=143
  ctx.fillStyle='#fff'
  ctx.font=font;ctx.textBaseline='middle';ctx.textAlign='center'
  ctx.fillText(message,width/2,height/2)
  const rgba=ctx.getImageData(0,0,width,height).data
  const span=Math.min(.8,.386*width/height/view.aspect)
  const step=width>670?5:4
  const r=w.rng
  const k=clamp(span*view.aspect*382/width,.23,1.37)*view.tangent/.52
  const root=view.ray(.5,.32,241)
  const n=clamp(Math.round(width/112),1,8)
  const hubs=Array.from({length:n},(_,i)=>view.ray(.5+span*((i+.5)/n-.5),.33,241))
  hubs.forEach((hub,i)=>{
    const start=pt(hub.x*.76,.71,hub.z*.64)
    const lift:Path=(p,t)=>{
      const f=1-(1-clamp(t/.91))**1.74
      p.x=mix(start.x,hub.x,f)
      p.y=mix(start.y,hub.y,f)
      p.z=mix(start.z,hub.z,f)
    }
    w.trail(lift,i%2?pearl:straw,.91,.51,1.73,{glitter:.87,width:.27})
    if(i%2===0)w.sound('lift',start,.31)
  })
  w.after(.91,()=>{
    w.sound('boom',root,.79)
    for(const hub of hubs)w.flash(hub,straw,.37*k)
    for(let y=2;y<height;y+=step){
      for(let x=2;x<width;x+=step){
        const intensity=rgba[(x+y*width)*4+3]/255
        if(intensity<.38)continue
        const col=Math.floor(x*n/width)
        const hub=hubs[col]
        const target=view.ray(.5+span*(x/width-.5),.32+(y-height/2)*view.aspect*span/width,r.range(239,243))
        const phase=r.next()*TAU,vx=r.range(-1.2,1.2),vy=r.range(.65,2.28),time=r.range(1.74,2.83)
        const path:Path=(p,t,wind)=>{
          const u=1-Math.exp(-5.1*t)
          const fall=Math.max(0,t-time)
          p.x=mix(hub.x,target.x,u)+wind*.31*fall+vx*fall+Math.sin(phase+t*2.8)*.031
          p.y=mix(hub.y,target.y,u)-vy*fall*fall*3.7+.05*Math.cos(phase+t*1.96)
          p.z=mix(hub.z,target.z,u)
        }
        const c=hue==='auto'?r.one([gold,straw,straw,pearl]):hue==='rainbow'?rainbow[col%8]:hueMap[hue]
        w.trail(path,c,time+r.range(.62,1.11),.046,k*r.range(2.05,2.65),{glitter:0,energy:r.range(.83,1.26)*intensity,width:.068*k,flicker:.39,fade:.65})
      }
    }
    for(const side of [-1,1]){
      const pos=view.ray(.5+side*.36,.428,269)
      for(let i=0;i<60;i++){
        const a=i*TAU/60,d=r.range(13,24)*k
        const path:Path=(p,t)=>{
          const f=1-Math.exp(-2.38*t)
          p.x=pos.x+Math.cos(a)*d*f*Math.cos(view.yaw)
          p.y=pos.y+Math.sin(a)*d*f-2.9*t*t
          p.z=pos.z-Math.cos(a)*d*f*Math.sin(view.yaw)
        }
        w.trail(path,side>0?ice:pink,r.range(1.37,2.09),.76,1.75*k,{glitter:.67})
      }
    }
  })
}
