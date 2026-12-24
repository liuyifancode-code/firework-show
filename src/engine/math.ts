export const TAU=Math.PI*2
export const clamp=(v:number,lo=0,hi=1)=>Math.min(hi,Math.max(lo,v))
export const mix=(a:number,b:number,t:number)=>a+(b-a)*t
export function smooth(a:number,b:number,v:number) {const t=clamp((v-a)/(b-a));return t*t*(3-2*t)}
export interface V {x:number;y:number;z:number}
export const pt=(x=0,y=0,z=0):V=>({x,y,z})
export const offset=(p:V,x:number,y:number,z:number):V=>pt(p.x+x,p.y+y,p.z+z)
export const length=(a:V,b:V)=>Math.hypot(a.x-b.x,a.y-b.y,a.z-b.z)
export class Random {
  constructor(public seed:number) {}
  next() { let a=this.seed|0; a^=a<<13; a^=a>>>17; a^=a<<5;this.seed=a;return (a>>>0)/4294967296 }
  range(lo:number,hi:number){return mix(lo,hi,this.next())}
  sign(){return this.next()>.5?1:-1}
  one<T>(a:readonly T[]):T{return a[Math.floor(this.next()*a.length)]}
}
export type RGB = readonly [number,number,number]
export const gold:RGB=[1,.55,.16], straw:RGB=[1,.78,.39], pearl:RGB=[1,.94,.79], silver:RGB=[.75,.88,1], white:RGB=[1,1,1]
export const red:RGB=[1,.08,.075], rose:RGB=[1,.095,.29], pink:RGB=[1,.25,.6], orange:RGB=[1,.28,.05]
export const blue:RGB=[.13,.35,1], ice:RGB=[.19,.67,1], cyan:RGB=[.11,.90,.98], mint:RGB=[.09,1,.63], green:RGB=[.45,1,.1], lilac:RGB=[.65,.26,1]
export const rainbow:readonly RGB[]=[red,orange,straw,mint,ice,blue,lilac,pink]
export const hueMap={gold,red,pink,blue:ice,jade:mint,purple:lilac,white:silver}
export function lightAt(minute:number) {
  const h=minute/60
  const day=smooth(5.4,7.4,h)*(1-smooth(16.5,19.5,h))
  const sunset=Math.exp(-((h-18.6)**2)*.9)+.82*Math.exp(-((h-5.85)**2)*.9)
  return {day,sunset,h}
}
// At every aspect ratio the shorter axis has at least 1440 samples and the longer one at least 2560.
export function outputSize(w:number,h:number,preset:number,limit=8192){
  let s=Math.max(preset/Math.max(w,h),(preset*9/16)/Math.min(w,h))
  s=Math.min(s,limit/Math.max(w,h))
  return [Math.ceil(w*s*.5)*2,Math.ceil(h*s*.5)*2]
}
