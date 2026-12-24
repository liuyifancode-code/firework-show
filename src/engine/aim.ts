import {clamp,pt,type V} from './math'
import type { Hue } from '../catalog'
export interface Aim {
  center:V
  base:V
  radius:number
  scale:number
  yaw:number
  hue:Hue
}
export class View {
  yaw=0
  pitch=.167
  zoom=1
  height=2.1
  distance=236
  aspect=16/9
  get fov() {return clamp((55+Math.max(0,1.35-this.aspect)*18)/this.zoom,31,86)}
  get tangent() {return Math.tan(this.fov*Math.PI/360)}
  get eye() { return pt(Math.sin(this.yaw)*this.distance,this.height, Math.cos(this.yaw)*this.distance) }
  reset(){this.yaw=0;this.pitch=.167;this.zoom=1;this.height=2.1}
  ray(x:number,y:number,depth:number):V{
    const d=this.tangent
    const sx=(x*2-1)*this.aspect*d,sy=(1-y*2)*d
    const cp=Math.cos(this.pitch),sp=Math.sin(this.pitch)
    const k=depth/(cp-sy*sp)
    const a=sx*k,b=this.distance-depth
    return pt(Math.cos(this.yaw)*a+Math.sin(this.yaw)*b,this.height+k*(sp+sy*cp),-Math.sin(this.yaw)*a+Math.cos(this.yaw)*b)
  }
  aim(x=.5,y=.33,size=1,hue:Hue='auto',distance=1):Aim{
    const depth=this.distance*distance
    const p=this.ray(x,y,depth)
    const portrait=Math.min(1,this.aspect*1.08)
    const scale=size*distance*portrait
    const radius=54*scale
    p.y=clamp(p.y,Math.max(21,16*scale),340)
    // Fan the launch points out, without leaning launch trails towards an arbitrary corner.
    const base=pt(p.x*.92,.76,p.z*.92)
    return {center:p,base,radius,scale,yaw:this.yaw,hue}
  }
  drag(x:number,y:number){
    this.yaw+=x*1.74
    this.pitch=clamp(this.pitch+y*1.19,-.085,.68)
  }
  magnify(factor:number) {this.zoom=clamp(this.zoom*factor,.76,1.74)}
}
