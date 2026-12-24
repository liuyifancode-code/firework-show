import {clamp, mix, pt, smooth, type RGB, type V, Random, pearl, white} from './math'

export type SoundName='lift'|'boom'|'pop'|'crack'|'whistle'|'spray'|'chime'|'drum'
export type Sound=(name:SoundName,position:V,volume:number,tone?:number)=>void
export interface Painter {
  star(p:V, size:number, col:RGB, intensity:number, mode?:number):void
  stroke(a:V,b:V,width:number,col:RGB,intensity:number,tail?:number):void
  fog(p:V,size:number,col:RGB,alpha:number,spin:number):void
}
export interface Path { (p:V,t:number,wind:number):void }
export interface Trail {
  path:Path; life:number; start:number; hue:RGB; end?:RGB; size:number; energy:number
  tail:number; width:number; scatter:number; glitter:number; seed:number
  tailHue?:RGB; tip?:boolean; flicker:number; fade:number; spark:number
}
interface Puff {
  anchor:V; color:RGB; velocity:V; size:number
  life:number; start:number; opacity:number; spin:number; paint:boolean
}
interface Glow {pos:V; col:RGB; size:number; energy:number; start:number; life:number; kind:number}
export interface FrameEmitter { (t:number,draw:Painter):void }
interface Event {at:number; action:()=>void}
interface Live {start:number;life:number;draw:FrameEmitter}

// Linear drag has a closed-form solution. Subsamples on the same trajectory keep
// tail length independent of render frequency and allow slow motion without jitter.
export function ballistic(pos:V,v:V,drag=1.32,gravity=12,drift=1):Path {
  const inv=1/drag,fall=gravity*inv
  return (p,t,w)=>{
    const k=(1-Math.exp(-drag*t))*inv
    const loss=t-k
    p.x=pos.x+v.x*k+w*drift*loss
    p.y=pos.y+v.y*k-fall*loss
    p.z=pos.z+v.z*k
  }
}
// A deferred launch must own its position. Callers that consume it
// immediately can provide a scratch vector instead.
export const evaluate=(path:Path,t:number,w=0,p=pt())=>{path(p,t,w);return p}
const maxTrails=12500
const tailSampleBudget=4200
function hash(k:number) {
  k=(k^(k>>>16))|0;k=Math.imul(k,0x7feb352d);k^=k>>>15;k=Math.imul(k,0x846ca68b);k^=k>>>16
  return (k>>>0)/4294967296
}
const ash:RGB=[.29,.3,.39], fogLight:RGB=[.61,.63,.68]
const color:[number,number,number]=[0,0,0]
function blend(a:RGB,b:RGB,t:number):RGB {
  color[0]=mix(a[0],b[0],t);color[1]=mix(a[1],b[1],t);color[2]=mix(a[2],b[2],t);return color
}
function compact<T extends {start:number;life:number}>(items:T[],now:number){
  let keep=0
  for(const a of items)if(now-a.start<a.life)items[keep++]=a
  items.length=keep
}
export class Particles {
  now=0
  wind=.8
  daylight=0
  smoke=1
  density=1
  flashes=true
  silent=false
  rng:Random
  trails:Trail[]=[]
  puffs:Puff[]=[]
  glows:Glow[]=[]
  queue:Event[]=[]
  live:Live[]=[]
  private a=pt()
  private b=pt()
  private s=pt()
  private c=pt()
  private streamId=0
  bursts=0
  emitted=0
  constructor(seed=1919173,public audio:Sound=()=>{}){this.rng=new Random(seed)}
  sound(type:SoundName,p:V,volume=1,tone?:number) { if(!this.silent) this.audio(type,p,volume,tone) }
  // Nearest event is always at the end, including recursively scheduled events.
  after(delay:number,action:()=>void){
    const at=this.now+delay
    let l=0,h=this.queue.length
    while(l<h){const m=(l+h)>>1;if(this.queue[m].at>at)l=m+1;else h=m}
    if(this.queue.length<2800)this.queue.splice(l,0,{at,action})
  }
  every(count:number,step:number,f:(idx:number)=>void){
    const group=this.streamId
    let i=0
    const next=()=>{
      if(group!==this.streamId)return
      f(i++)
      if(i<count)this.after(step,next)
    }
    if(count>0)next()
  }
  // Stop the unlit part of long sequences. In-flight shells keep their terminal bursts.
  endStreams(){ this.streamId++ }
  emitter(life:number,draw:FrameEmitter) { this.live.push({start:this.now,life,draw}) }
  trail(path:Path,hue:RGB,life:number,tail:number,size:number,o:Partial<Trail>={}){
    if(this.trails.length>=maxTrails)return
    this.trails.push({path,hue,life,start:this.now,tail,size,energy:1,width:.19,glitter:.36,scatter:.22,seed:(this.rng.next()*1073741824)|0,flicker:.13,fade:.59,spark:1,...o})
    this.emitted++
  }
  puff(anchor:V,velocity:V,color:RGB,size:number,life:number,opacity=.25,paint=false) {
    if(this.puffs.length>=1350)return
    this.puffs.push({anchor,velocity,color,size,life,opacity,paint,start:this.now,spin:this.rng.range(-3,3)})
  }
  glow(pos:V,col:RGB,size:number,energy:number,life:number,kind=1) {
    if(this.glows.length<1500)this.glows.push({pos,col,size,energy,life,kind,start:this.now})
  }
  flash(pos:V,col:RGB,scale:number,smoke=true) {
    this.bursts++
    this.glow(pos,col,123*scale,.28,1.26,1)
    if(this.flashes) {
      this.glow(pos,pearl,41*scale,1.13,.24)
      this.glow(pos,white,11*scale,3,.13,0)
    }
    if(!smoke)return
    for(let j=0;j<8;j++){
      const v=this.rng.range(4,18)*scale,a=j*2.4
      this.puff(pos,pt(v*Math.cos(a),v*Math.sin(a)+3,this.rng.range(-7,7)),col,
        this.rng.range(16,42)*scale,this.rng.range(4.3,8.5),this.rng.range(.09,.2))
    }
  }
  step(dt:number){
    const end=this.now+Math.max(dt,0)
    while (this.queue.length && this.queue[this.queue.length-1].at<=end+1e-9){
      const e=this.queue.pop()!
      this.now=e.at
      e.action()
    }
    this.now=end
    compact(this.trails,end); compact(this.puffs,end); compact(this.live,end); compact(this.glows,end)
  }
  reset() {
    this.endStreams()
    this.trails.length=this.queue.length=this.puffs.length=this.glows.length=this.live.length=0
  }
  draw(draw:Painter) {
    const t=this.now, wind=this.wind
    for(const p of this.puffs) {
      if(!p.paint&&this.smoke===0)continue
      const age=t-p.start, u=age/p.life
      const k=(1-Math.exp(-age*.81))/.81
      const v=this.c
      v.x=p.anchor.x+p.velocity.x*k+(age-k)*wind*(1.13+Math.sin(p.spin)*.28)
      v.y=p.anchor.y+p.velocity.y*k+age*(1.02+.46*Math.cos(p.spin))
      v.z=p.anchor.z+p.velocity.z*k
      const size=p.size*(.19+.74*(1-Math.exp(-age*1.75))+.53*u)
      const opacity=p.opacity*smooth(0,.08,age)*(1-smooth(.22,1,u))*(p.paint?1:this.smoke)
      const col=p.paint?p.color:blend(p.color,this.daylight>.44?fogLight:ash,1-.66*Math.exp(-age*.91))
      draw.fog(v,size,col,opacity,p.spin+age*.075*(p.spin>0?1:-1))
    }
    for(const g of this.glows) {
      const a=clamp((t-g.start)/g.life)
      draw.star(g.pos,g.size*(.8+.57*a),g.col,g.energy*(1-a)**2,g.kind)
    }
    for(const f of this.live) f.draw(t-f.start,draw)
    // Reserve budget for every head even on a very large volley.
    const density=Math.min(this.density,tailSampleBudget/Math.max(this.trails.length,1))
    for(const star of this.trails) this.drawStar(star,t-star.start,draw,density)
  }
  private drawStar(st:Trail,t:number,draw:Painter,density:number){
    if(t<0)return
    const life=st.life,u=t/life
    const seed=st.seed
    let a=this.a,b=this.b
    st.path(a,t,this.wind)
    if(a.y<-.4)return
    const pulsate=1-st.flicker*.5+st.flicker*Math.sin(t*(21+(seed%31))+seed%333)*.5
    const energy=st.energy*(1-smooth(st.fade,1,u))
    const brightness=energy*pulsate
    const hue=st.end?blend(st.hue,st.end,smooth(.33,.8,u)):st.hue
    if(st.tip!==false) {
      draw.star(a,st.size*(.94-.3*u),hue,brightness*1.64)
      if(st.size>1.0 && brightness>.28)draw.star(a,st.size*3.4,hue,brightness*.092,1)
    }
    if(st.tail<=0||t<=.001)return
    const portion=Math.min(t,st.tail)
    const seconds=Math.min(st.tail,life)
    const count=Math.max(2,Math.ceil((portion*17+2)*(.64+.36*density)))
    const tc=st.tailHue||hue
    const amount=st.energy*(1-smooth(Math.min(.92,st.fade+.04),1,u))
    const wide=st.width
    let end=1
    for(let k=1;k<=count;k++){
      // At the last vertex (portion * count) / count can exceed portion by one
      // ulp. A negative base to a fractional power would poison the HDR pyramid.
      const delay=portion*(k/count)
      const r=clamp(delay/seconds)
      const tt=t-delay
      st.path(b,tt,this.wind)
      const f=(1-r)**1.18
      const irregular=1-st.glitter*.82+st.glitter*hash(seed+(tt*87|0))
      // Slight fall-off stops a luminous cloud from eating the flower's centre.
      const startOpacity=st.tail>.4?.14+.86*smooth(0,.38,tt):1
      if(b.y>-.22)draw.stroke(a,b,wide*(1-.48*r),tc,amount*irregular*startOpacity*end,f/Math.max(.001,end))
      end=f
      const swap=a;a=b;b=swap
    }
    if(!st.spark||!st.glitter)return
    // Sparks are born at fixed intervals on the trajectory. Each one separates,
    // drifts and cools at a different rate rather than jumping between frames.
    const steps=(17+st.glitter*26)*st.spark*Math.min(1,density)
    const n=Math.floor(t*steps)
    for(let i=n;i>=0&&i>n-steps*portion-1;i--){
      const h=seed+i*13,dt=(i+hash(h))/steps,age=t-dt
      if(age<0)continue
      const s=age/seconds
      const bell=hash(h+7)
      const fade=(1-s/(.42+bell*.64))
      if(fade<.05)continue
      const pos=this.s
      st.path(pos,dt,this.wind)
      const spread=st.scatter*(.36+age*3.26)
      pos.x+=spread*(hash(h+1)*2-1)+age*this.wind*.68
      pos.y+=spread*(hash(h+2)*2-1)-age*age*1.92
      pos.z+=spread*(hash(h+3)*2-1)
      if(pos.y<0)continue
      const flash=(.67+.39*Math.cos(29*age+h%58))
      const c=st.glitter>.68&&bell>.73?pearl:tc
      draw.star(pos,st.size*(.18+.42*hash(h+4)),c,amount*(.46+bell*1.3)*st.glitter*fade*flash)
    }
  }
}
