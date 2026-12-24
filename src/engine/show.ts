import { type Hue, lookup } from '../catalog'
import type { View } from './aim'
import { Particles } from './particles'
import { Firework } from './effects'
import { Random } from './math'

export interface Cue { at:number; id:string; x:number; y:number; size:number; hue:Hue; depth:number }
export const shot=(at:number,id:string,x=.5,y=.32,size=1,hue:Hue='auto',depth=1):Cue=>({at,id,x,y,size,hue,depth})
export function fireCue(w:Particles,v:View,cue:Cue){
  const {x,y,size,hue,depth}=cue
  const goal=v.aim(x,y,size,hue,depth)
  new Firework(w,goal).fire(cue.id)
}

const welcome=[
  shot(0,'chrys',.471,.343,1.177,'auto',1.02),
  shot(.36,'peony',.224,.377,.72,'red',1.18),
  shot(.46,'chrys',.764,.319,.843,'blue',1.22),
  shot(.64,'chrys',.276,.492,.499,'pink',.79),
  shot(.846,'chrys',.631,.449,.51,'gold',.86),
  shot(2.01,'chrys',.364,.27,.78,'purple',1.16),
  shot(2.23,'pistil',.609,.296,.97,'auto',1.04),
  shot(2.44,'chrys',.837,.44,.54,'pink',.88)
]
export const programs=[
  {id:'wander',name:'漫天花火',desc:'经典花型与创意烟花交替绽放'},
  {id:'gala',name:'迎春盛典',desc:'红金礼花、银扇与满天金钛柳'},
  {id:'dream',name:'星海来信',desc:'水母、星环和冰蓝流星雨'},
  {id:'romance',name:'心心相映',desc:'粉色花海、蝴蝶与双层爱心'},
  {id:'custom',name:'我的编排',desc:'按自己的顺序循环燃放'}
]
export type Program=typeof programs[number]['id']
export interface ShowConfig {program:Program; duration:number; delay:number; gap:number; list:string[]; wish?:string}
const themed:Record<string,string[]> = {
  wander:['chrys','thousand','pistil','chrys','titan','heart','chrys','peony','saturn','jelly','chrys','willow','cross','fan','chrys','bee','butterfly','palm','peony','crown'],
  gala:['chrys','fan','peony','titan','chrys','cake','thousand','chrys','crown','wish','peony','willow'],
  dream:['pistil','jelly','meteor','saturn','chrys','ballet','moon','jelly5','chrys','star'],
  romance:['peony','heart','rose','chrys','butterfly','love','tree','peony','heart']
}
export class Show {
  active=false
  start=0
  next=0
  count=0
  warm=false
  finished=false
  deadline=Infinity
  config:ShowConfig={program:'wander',duration:0,delay:0,gap:2.5,list:['chrys','peony','heart','titan']}
  random=new Random(2027)
  private opening:Cue[]=[]
  private lastSlot=0
  constructor(private w:Particles,private v:View,private emit:(c:Cue)=>void=c=>fireCue(w,v,c)){}
  // Warm start with the same parametric paths the player can fire.
  welcome(freeze=false){
    const w=this.w
    this.active=true; this.start=w.now;this.warm=true;this.next=this.start+2.88
    this.count=0;this.deadline=Infinity
    this.opening=[]
    const t=2.68
    w.silent=true
    for(const cue of welcome)if(cue.at<=t){
      w.step(this.start+cue.at-w.now)
      this.emit(cue)
    }else this.opening.push(cue)
    w.step(this.start+t-w.now)
    w.silent=false
    if(freeze)this.stop()
  }
  play(opt:ShowConfig) {
    this.active=true; this.warm=false;this.finished=false;this.count=0
    this.config={...opt,list:[...opt.list]}
    this.start=this.next=this.w.now+opt.delay
    if(opt.wish)this.next+=3.38
    this.deadline=opt.duration>0?this.start+opt.duration:Infinity
    this.lastSlot=0;this.opening.length=0
  }
  stop(){this.active=false;this.warm=false;this.opening.length=0;this.finished=false}
  get countdown(){return this.active?Math.max(0,Math.ceil(this.start-this.w.now)):0}
  get remaining(){return this.active?Math.max(0,Math.ceil(this.deadline-Math.max(this.w.now,this.start))):0}
  tick(dt:number) {
    const w=this.w, end=w.now+dt
    if(this.active){
      while(this.opening.length && this.start+this.opening[0].at<=end) {
        const item=this.opening.shift()!
        w.step(this.start+item.at-w.now)
        this.emit(item)
      }
      while(this.next<=end&&this.next<this.deadline-1e-6){
        w.step(this.next-w.now)
        this.next+=this.cue(this.count++)
      }
      if(end>=this.deadline) {
        w.step(Math.max(0,this.deadline-w.now))
        w.endStreams()
        this.active=false; this.finished=true
      }
    }
    w.step(end-w.now)
  }
  private cue(n:number){
    const {program,list,gap}=this.config,r=this.random
    if(program==='custom'){
      const id=list[n%list.length]
      this.emit(shot(0,id,[.5,.32,.68,.45,.61][n%5],.327,1))
      return id==='long'?Math.max(gap,300):gap
    }
    const names=themed[program]||themed.wander
    const id=names[n%names.length]
    const large=lookup.get(id)!.group===4||['jelly5','ballet','meteor','rose'].includes(id)
    const pos=[.485,.244,.736,.389,.61,.19,.795,.526]
    const idx=[0,1,2,3,4,1,0,2,3,4,5,6,7,1,4,2][(n+(this.warm?1:0))%16]
    const center=large||idx===0||idx===7
    const x=large?.5:pos[idx]+r.range(-.039,.039)
    const y=center?r.range(.284,.36):r.range(.303,.452)
    const k=center?r.range(1.01,1.22):r.range(.7,1.01)
    const colors:Hue[]=program==='gala'?['red','gold','gold','red']:program==='dream'?['blue','purple','white','jade']:program==='romance'?['pink','red','purple','pink']:['gold','pink','blue','red','purple','jade']
    const col=id==='chrys'||id==='peony'?r.one(colors):'auto'
    this.emit(shot(0,id,x,y,k,col,r.range(.84,1.21)))
    if((n%3===1||large)&&!['king','cake','meteor','hills','rose'].includes(id)){
      const side=this.lastSlot<4?.785:.207
      this.emit(shot(0,'chrys',side,r.range(.37,.47),r.range(.48,.65),r.one(colors),1.23))
    }
    this.lastSlot=idx
    return large?r.range(1.53,2.04):r.range(.76,1.04)
  }
}
