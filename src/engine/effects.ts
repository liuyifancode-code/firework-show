import { lookup } from '../catalog'
import { TAU, clamp, mix, pt, offset, type V, type RGB, gold, straw, pearl, white, silver, red, rose, pink, orange, blue, ice, cyan, mint, green, lilac, rainbow, hueMap, Random } from './math'
import { Particles, ballistic, evaluate, type Path, type Trail } from './particles'
import { fibonacci, outline } from './shapes'
import type { Aim } from './aim'

export type Hand = {tip:V, end:V}
export class Firework {
  private rng:Random
  private co:number
  private si:number
  private s:number
  constructor(private w:Particles, private aim:Aim,private hand?:Hand) {
    this.rng=new Random((w.rng.next()*2147483647|0)||8107)
    this.co=Math.cos(aim.yaw); this.si=Math.sin(aim.yaw);this.s=aim.scale
  }
  private color(c:RGB,i=0):RGB{
    const h=this.aim.hue
    if(h==='auto')return c
    if(h==='rainbow')return rainbow[Math.abs(i)%rainbow.length]
    return hueMap[h]
  }
  private local(x:number,y:number,z=0){return pt(x*this.co+z*this.si,y,z*this.co-x*this.si)}
  private at(p:V,x:number,y:number,z=0){
    return offset(p,x*this.co+z*this.si,y,z*this.co-x*this.si)
  }
  private count(n:number,min=1){return Math.max(min,Math.floor(n*this.w.density))}
  private rocket(start:V,end:V,duration:number,c:RGB,reach:()=>void,k=1,spiral=0,quiet=false){
    const w=this.w,r=this.rng
    const curve=r.range(-1.1,1.1)*k
    const path:Path=(p,t)=>{
      const u=clamp(t/duration),f=u*(1.58-.58*u),arc=Math.sin(u*Math.PI)
      const v=u*TAU*3.8
      p.x=mix(start.x,end.x,f)+arc*(curve+spiral*Math.sin(v))
      p.y=mix(start.y,end.y,f)+arc*2.5*k
      p.z=mix(start.z,end.z,f)+arc*(curve*.33+spiral*Math.cos(v))
    }
    w.trail(path,c,duration,.55*k+.14,2.2*Math.sqrt(k),{width:.34*k,glitter:.94,scatter:.52*k,energy:1.08,spark:1.5,fade:.98})
    w.glow(start,gold,13*k,.47,.55)
    if(!quiet)w.sound('lift',start,.44*Math.sqrt(k))
    if(k>.74)for(let i=0;i<10;i++){
      const t=i*.084*duration,p=evaluate(path,t)
      w.after(t,()=>w.puff(p,pt(r.range(-1,1),.65,.4),pearl,8.3*k,r.range(2,4.4),.126))
    }
    w.after(duration,reach)
  }
  private explode(p:V,radius:number,c:RGB,kind='chrys',power=1,volume=1){
    const w=this.w, r=this.rng
    const peony=kind==='peony',willow=kind==='willow', crown=kind==='crown',titan=kind==='titan'
    const palm=kind==='palm',leaves=kind==='leaves', glittering=willow||crown||titan
    const k=clamp(radius/54,.12,1.72),widthScale=Math.sqrt(k)
    const n=this.count((peony?455:palm?14:crown?225:titan?326:willow?206:leaves?180:265)*power*Math.min(1.26,k**.74),palm?7:26)
    const rotation=r.range(0,TAU)
    w.flash(p,c,k*.91,true)
    if(volume>0)w.sound('boom',p,volume*clamp(widthScale,.33,1.15),r.range(.83,1.15))
    if(titan||crown) w.after(.56,()=>w.sound('spray',p,.35,2.7))
    // trail() copies options on insertion. Reuse them across this shell.
    const cfg:Partial<Trail>={scatter:(titan?.51:willow?.27:palm?.84:.287)*widthScale,
      spark:glittering?.96:palm?1.8:.91,fade:peony?.69:willow?.48:crown?.81:leaves?.71:.51,
      flicker:leaves?.77:titan?.76:glittering?.42:.24}
    for(let i=0;i<n;i++){
      const v=fibonacci(i,n,rotation+r.range(-.053,.053)/Math.max(.45,k))
      // Long-lived descending stars use more drag and reach terminal velocity sooner.
      const drag=(willow?1.69:crown?1.37:titan?1.45:palm?1.6:1.58)*r.range(.91,1.09)
      const speed=radius*drag*r.range(willow?.77:.91,1.084)
      let life=r.range(.86,1.13)*(willow?9.46:crown?7.8:titan?6.13:palm?4.96:leaves?5.48:peony?2.09:2.98)*clamp(widthScale,.71,1.22)
      let tail=peony||leaves?0:willow?r.range(2.08,3.65):crown?r.range(1.7,2.95):titan?r.range(1.56,2.46):palm?1.89:r.range(1.04,1.98)
      const gravity=(crown?25:willow?20:titan?21:peony?7:leaves?14:palm?16:10.3)*widthScale
      let color=this.color(c,i)
      if(glittering&&this.aim.hue==='auto')color=r.one(willow?[straw,gold,gold,gold]:titan?[pearl,straw,straw,gold]:[straw,gold,orange,gold])
      if(leaves)color=this.color(c===pink||c===rose||c===red?r.one([pink,rose,red]):r.one([straw,orange,red]),i)
      const vx=(v.x+r.range(-.025,.025))*speed, vz=(v.z+r.range(-.025,.025))*speed
      let vy=(v.y+r.range(-.022,.022))*speed
      if(crown)vy=(v.y*.39+.57)*speed
      if(palm)vy=(.5+.5*v.y)*speed
      if(willow||titan)vy=(v.y*.79+.2)*speed
      if(crown)life=clamp((p.y-7+r.range(-8,6)+vy/drag)*drag/gravity+.56,2.8,10.2)
      const base=ballistic(p,pt(vx,vy,vz),drag,gravity,r.range(.79,1.24))
      let path:Path=base
      if(leaves){
        const frequency=r.range(2.2,5.8), phase=r.range(0,TAU)
        path=(a,t,b)=>{base(a,t,b);a.x+=Math.sin(t*frequency+phase)*2.7*t;a.y+=Math.cos(t*frequency+phase)*2.4}
      }
      const hero=i%7===0
cfg.width=(palm?.91:crown?.245:glittering?.15:.188)*r.range(.65,1.42)*widthScale*(hero?1.21:1)
      cfg.glitter=peony||leaves?0:titan?1:glittering||palm?.84:r.range(.29,.67)
      cfg.energy=r.range(.79,1.42)*(peony?1.26:glittering?.96:1.14)
      if(glittering)cfg.end=this.color(gold,i)
      if(leaves)cfg.energy=1.54
      w.trail(path,color,life,tail,(palm?3.7:leaves?2.82:peony?2.34:glittering?1.53:1.71)*r.range(.71,1.31)*widthScale,cfg)
      if(palm)for(let j=0;j<6;j++){
        const p2=ballistic(p,pt(vx+r.range(-4,4),vy+r.range(-4,4),vz+r.range(-3,3)),drag,gravity)
        w.trail(p2,color,life*r.range(.75,1),tail,1.2*widthScale,{...cfg,width:.12,energy:.71,spark:.84})
      }
      if(i%Math.max(8,Math.floor(n/15))===0&&k>.42){
        const t=.53
        w.after(t,()=>w.puff(evaluate(path,t,w.wind),pt(vx*.115,vy*.11,vz*.09),color,r.range(8,19)*k,4.9,.112))
      }
    }
    // A few small interior embers add depth without adding a trail to peonies.
    if(!peony&&!leaves&&!palm&&k>.4){
      this.sparkBurst(p,k,c,Math.floor(60*k),.85)
    }
  }
  private sparkBurst(p:V,k:number,c:RGB,n:number,life:number){
    const r=this.rng
    for(let i=0;i<this.count(n);i++){
      const v=fibonacci(i,this.count(n),r.range(0,TAU))
      const speed=r.range(6,44)*k
      const dir=pt(v.x*speed,v.y*speed,v.z*speed)
      this.w.trail(ballistic(p,dir,1.7,11),this.color(i%4===1?pearl:c,i),life*r.range(.41,1.23),.12,1.32*Math.sqrt(k),
        {energy:r.range(.75,1.4),glitter:.46,scatter:.3,width:.135*Math.sqrt(k)})
    }
  }
  private pattern(p:V,a:number,id:string){
    const w=this.w,r=this.rng,k=Math.sqrt(a/53)
    w.flash(p,id==='heart'?pink:ice,k*.73)
    w.sound('boom',p,.78)
    let i=0
    outline(id,(x,y,z,c,width=1)=>{
      const d=a*1.76
      const dir=this.local((x+r.range(-.007,.007))*d,(y+r.range(-.007,.007))*d,z*d)
      const path=ballistic(p,dir,1.76,6*k,.8)
      w.trail(path,this.color(c,i++),r.range(2.9,3.7),0,2.45*width*k,{glitter:0,energy:1.2,flicker:.28,fade:.73})
    })
  }
  private hundreds(p:V,a:number,kind:string){
    const cross=kind==='cross',w=this.w, r=this.rng
    w.flash(p,straw,a/63);w.sound('boom',p,.8)
    const n=cross?32:23
    for(let i=0;i<n;i++){
      const v=fibonacci(i,n,.2),c=this.color(r.one(cross?[straw,white,ice]:[pink,lilac,ice,rose,red,straw,mint]),i)
      const d=a*1.78*r.range(.77,1.19),v0=pt(v.x*d,v.y*d,v.z*d)
      const path=ballistic(p,v0,1.36,9)
      const t=cross?r.range(.57,.87):r.range(.734,.815)
      w.trail(path,c,t,cross?.24:.35,2.23*this.s,{glitter:.61,width:.215,fade:.93})
      w.after(t,()=>{
        const pos=evaluate(path,t,w.wind)
        if(i%4===0)w.sound('pop',pos,.53)
        if(!cross){
          this.explode(pos,a*r.range(.158,.259),c,i%3===0?'peony':'chrys',.65,0)
        }else{
          const rotation=r.range(0,Math.PI)
          w.glow(pos,pearl,7*this.s,.92,.31)
          for(let j=0;j<4;j++){
            const angle=j*TAU/4+rotation
            w.trail(ballistic(pos,this.local(Math.cos(angle)*a*.46,Math.sin(angle)*a*.46,r.range(-4,4)),1.7,11),this.color(silver,i),1.89,.53,1.47*this.s,{glitter:.87})
          }
        }
      })
    }
  }
  private swarm(p:V,a:number) {
    const w=this.w,r=this.rng
    w.flash(p,green,.74*this.s)
    w.sound('boom',p,.56);w.sound('whistle',p,.29)
    const n=this.count(108)
    for(let i=0;i<n;i++){
      const phase=r.range(0,TAU),omega=r.range(4,12)*r.sign(),radius=r.range(.047,.21)*a
      const v=fibonacci(i,n,phase),speed=r.range(.63,1.24)*a
      const drift=ballistic(p,pt(v.x*speed,v.y*speed,v.z*speed),1.13,6)
      const path:Path=(pos,t,b)=>{
        drift(pos,t,b)
        const wave=t*omega+phase,amp=radius*clamp(t*1.46)
        pos.x+=amp*(Math.cos(wave)+Math.sin(wave*.33))
        pos.y+=amp*Math.sin(wave*.84)
        pos.z+=amp*Math.sin(wave*.62)
      }
      w.trail(path,this.color(r.one([straw,gold,green,mint]),i),r.range(2.7,4.5),r.range(.21,.39),2.54*this.s,
        {width:.34*this.s,glitter:.72,flicker:.52,energy:1.37})
    }
  }
  private jelly(p:V,a:number,c:RGB,spin=0,rotary=false){
    const w=this.w,r=this.rng,scale=clamp(a/46,.29,1.45)
    const n=this.count(232*scale**.43,70)
    w.glow(p,c,46*scale,.27,.9)
    if(!rotary)w.sound('pop',p,.41)
    // The bell consists of radial chains on a hemisphere. Tendrils separate
    // after the bell opens, then curl and sink at slightly different rates.
    for(let i=0;i<n;i++){
      const rim=i/n<.33
      const phase=rim?i*2.39996:TAU*((i%16)/16)
      const h=rim?.016:Math.sin((i/n-.33)*2.3)
      const radius=Math.sqrt(1-h*h)
      const path:Path=(pos,t,b)=>{
        const f=1-Math.exp(-2.89*t)
        const theta=phase+t*spin,rad=a*f*radius*(1+.044*Math.sin(t*4.2))
        pos.x=p.x+rad*Math.cos(theta)+b*t+Math.sin(t*1.63)*a*.052*t
        pos.y=p.y+h*a*.63*f-a*(.15*t+.024*t*t)+f*a*.16
        pos.z=p.z+rad*Math.sin(theta)
      }
      w.trail(path,rim?this.color(r.one([silver,pink,c]),i):this.color(c,i),r.range(4.1,5.7),rim?.26:.61,
        (rim?2.21:1.87)*Math.sqrt(scale),{glitter:.43,width:.15*scale,energy:rim?1.42:1.22,flicker:.31,fade:.6})
    }
    for(let i=0;i<23;i++){
      const phase=i*TAU/23,lambda=r.range(1.94,3.6),d=r.range(.18,.84),length=r.range(.76,1.56)
      const hue=this.color(r.one([lilac,pink,silver,c,c]),i)
      const path:Path=(pos,t,b)=>{
        const f=1-Math.exp(-2.35*t),theta=phase+spin*Math.min(t,1.42)
        const k=a*d*f
        pos.x=p.x+k*Math.cos(theta)+b*t+f*a*(.073*Math.sin(lambda*t+phase)+.054*t*Math.sin(t*1.64))
        pos.y=p.y+f*a*.05-a*(t*.48*length+.017*t*t)
        pos.z=p.z+k*Math.sin(theta)+f*a*.11*Math.cos(lambda*t)
      }
      w.trail(path,hue,r.range(3.5,5.1),r.range(2.17,3.92),1.62*Math.sqrt(scale),{width:.26*Math.sqrt(scale),energy:1.15,glitter:.87,scatter:.25})
    }
  }
  private jellyShow(id:string,p:V,a:number,b:V){
    const w=this.w,r=this.rng,ballet=id==='ballet',music=id==='rose'
    const n=ballet?19:music?7:5
    w.every(n,ballet?.116:music?.56:.18,i=>{
      const f=ballet?r.range(-1,1):((i/(n-1))-.5)*2
      const col=music?(i%2?pink:rose):ballet?r.one(rainbow):[ice,straw,white,mint,red][i]
      const start=this.at(b,a*f*1.15,0,r.range(-16,19)*this.s)
      const dest=this.at(p,a*f*1.32,a*(ballet?r.range(-.49,.21):-.39*Math.abs(f)-.14*(i%2)),r.range(-9,8))
      if(ballet){
        dest.y*=.69
        const life=r.range(1.48,2.21)
        const path:Path=(pos,t)=>{
          const u=t/life,theta=i+t*11.5
          pos.x=mix(start.x,dest.x,u)+Math.cos(theta)*a*.083
          pos.y=mix(start.y,dest.y,1-(1-u)**1.48)
          pos.z=mix(start.z,dest.z,u)+Math.sin(theta)*a*.083
        }
        w.trail(path,col,life,.34,1.9*this.s,{width:.24,glitter:.9})
        if(i%4===0)w.sound('whistle',start,.19)
        w.after(life,()=>this.jelly(evaluate(path,life),a*.127,col,1.28,true))
      }else{
        this.rocket(start,dest,1,col,()=>{
          this.jelly(dest,a*(music?.33:.27),col,.42,false)
          if(music)w.sound('chime',dest,.76,[523.25,659.26,783.99,1046.5,987.77,783.99,659.26][i])
        },.57)
      }
    })
  }
  private rainbowSmoke(day:boolean,p:V,a:number,b:V){
    const w=this.w,r=this.rng
    const cols:RGB[]=[red,orange,[1,.84,.07],mint,cyan,blue,lilac]
    for(let i=0;i<7;i++){
      const f=(i-3)/3
      const start=this.at(b,a*f*(day?.08:1.07),0,0)
      const high=this.at(p,a*f*1.28,a*(day?-.59*f*f:r.range(-.19,.23)),r.range(-12,12))
      const col=this.color(cols[i],i)
      w.after((day?i:Math.abs(i-3))*.14,()=>{
        const time=r.range(1.08,1.32)
        this.rocket(start,high,time,day?col:silver,()=>{
          w.sound('pop',high,.48)
          this.sparkBurst(high,.88*this.s,white,42,.88)
          for(let j=0;j<35;j++){
            const v=this.local(r.range(-.39,.39)*a,r.range(-.19,.47)*a,r.range(-.34,.34)*a)
            w.after(j*.021,()=>{
              w.puff(high,v,col,a*r.range(.43,.87),r.range(5.7,9.4),r.range(.38,.68),true)
              if(j%3===0)w.glow(this.at(high,v.x*.86,v.y*.86,v.z),pearl,r.range(1.1,4.8)*this.s,1.5,.42,0)
            })
          }
        },.66)
        if(day)w.every(26,.044,j=>{
          const u=clamp(j*.044/time),f=u*(1.58-.58*u)
          w.puff(pt(mix(start.x,high.x,f),mix(start.y,high.y,f),mix(start.z,high.z,f)),pt(0,2,0),col,a*(.14+.15*u),5.7,.48,true)
        })
      })
    }
  }
  private meteor(p:V,a:number) {
    const w=this.w,r=this.rng
    w.every(this.count(136),.021,(i)=>{
      const start=this.at(p,r.range(-2.3,2.36)*a,a*r.range(.27,1.08),r.range(-58,58)*this.s)
      const path=ballistic(start,this.local(-a*r.range(.19,.36),-a*r.range(.42,.72),r.range(-5,13)),.31,8)
      w.trail(path,this.color(i%7===0?cyan:ice,i),r.range(1.9,4.18),r.range(.81,1.61),r.range(1.78,3.16)*this.s,
        {tailHue:this.color(blue,i),glitter:.9,scatter:.35,width:r.range(.207,.37)*this.s,energy:1.48})
      if(i%36===0)w.sound('chime',start,.17,r.one([783.99,987.77,1174.66,1318.5]))
    })
  }
  private ascend(p:V) {
    const w=this.w,k=this.s
    const h=[15,28,43],colors=[mint,rose,straw]
    w.every(3,2.06,i=>{
      const path:Path=(pos,t)=>{
        const u=t/1.96,theta=TAU*(4.3+i)*u
        pos.x=p.x+k*Math.sin(theta)*3*Math.sin(u*Math.PI)
        pos.z=p.z+k*Math.cos(theta)*3*Math.sin(u*Math.PI)
        pos.y=p.y+4*h[i]*k*u*(1-u)
      }
      const col=this.color(colors[i],i)
      w.sound('whistle',p,.58,.87+i*.15)
      w.trail(path,col,1.96,.52,2.9*k,{width:.27*k,glitter:.9,fade:.91})
      w.every(37,.052,j=>{
        const a=j*1.3, v=this.local(Math.cos(a)*14*k,2,Math.sin(a)*14*k)
        w.trail(ballistic(evaluate(path,j*.052),v,1.7,12),col,.51,.21,1.05*k,{width:.16,glitter:.72})
      })
    })
  }
  private shooter(id:string,p:V,b:V,a:number) {
    const w=this.w,r=this.rng,fast=id==='gatling'
    w.every(fast?96:9,fast?.038:.71,i=>{
      const col=this.color(fast?rainbow[(i/6|0)%8]:r.one(rainbow),i)
      const theta=TAU*i/25
      const dir=this.local((fast?Math.sin(theta)*.61+r.range(-.11,.11):r.range(-.15,.15))*a,
        p.y*r.range(.86,1.23),fast?Math.cos(theta)*a*.54:r.range(-.18,.18)*a)
      const path=ballistic(b,dir,.97,16)
      const t=fast?r.range(1.04,1.66):1.4
      w.trail(path,col,t,fast?.48:.75,(fast?2.94:4.03)*this.s,{energy:1.5,width:.39*this.s,glitter:.92,scatter:.38})
      w.glow(b,col,7*this.s,.52,.147)
      if(!fast||i%3===0)w.sound('pop',b,fast?.27:.56)
      if(!fast||i%5===0)w.after(t,()=>{
        const c=evaluate(path,t,w.wind)
        this.sparkBurst(c,fast?.34:.59,col,fast?18:41,.78)
        w.glow(c,col,(fast?7:22)*this.s,.57,.48)
      })
    })
  }
  private fountain(id:string,p:V) {
    const w=this.w,r=this.rng,s=this.s,wand=id==='wand'&&!!this.hand
    const cold=id==='cold',square=id==='square',long=id==='long'
    const life=long?300:cold?6:square?12:wand?10:7.38
    const tempo=wand?.038:cold?.055:.04
    const total=Math.round(life/tempo)
    if(wand&&this.hand){
      const hand=this.hand
      w.emitter(life,(_,d)=>{
        d.stroke(hand.tip,hand.end,.013,[.27,.21,.15],1)
        d.star(hand.tip,.069,pearl,2.3); d.star(hand.tip,.63,gold,.26,1)
      })
    }
    w.every(total,tempo,i=>{
      const time=i*tempo
      const k=wand?.039:s
      if(i%Math.floor(1.86/tempo)===0)w.sound('spray',wand?this.hand!.tip:p,wand?.23:.42,Math.min(2.1,life-time))
      const points=cold?7:square?4:1
      for(let j=0;j<points;j++){
        if(square&&time<=8&&Math.floor(time/2)!==j)continue
        const offsetX=(j-(points-1)/2)*k*(square?10:15)
        const o=wand?{...this.hand!.tip}:this.at(p,offsetX,0,0)
        const c=long?rainbow[Math.floor(time/6)%8]:square?[rose,ice,gold,mint][j]:cold?silver:straw
        const strength=(.8+.18*Math.sin(time*3+j*1.51))*(wand?.89:1)
        if(!wand&&i%2===0)w.glow(o,c,6*k,.29,.25)
        for(let a=0;a<this.count(wand?11:cold?6:14);a++){
          const clr=this.color(a%3===0?(cold?silver:gold):c,j+i)
          const v=(wand?106:53)*strength*r.range(.39,1.16)*k
          const side=cold?.081:a%5===0?.51:.268
          const angle=r.range(0,TAU)
          const vel=wand?pt(Math.cos(angle)*v,Math.sin(angle)*v,r.range(-.58,.58)*v):
            this.local(v*(r.range(-side,side)+(cold?(j-3)*.061:0)),v,v*r.range(-side,side))
          const path=ballistic(o,vel,wand?3.65:1.54,(wand?109:36)*k,wand?.004:.32)
          const lifetime=r.range(.46,1.7)*(wand?.26:1)
          w.trail(path,clr,lifetime,wand?.062:.174,(wand?.53:.38)*k,
            {width:(wand?.085:.051)*k,glitter:wand?.61:.68,scatter:.27*k,energy:r.range(.62,1.22),spark:.72})
          if(!cold&&a===0&&(wand||i%3===0)){
            w.after(lifetime*.59,()=>{
              const tip=evaluate(path,lifetime*.59,w.wind)
              for(let j=0;j<6;j++){
                const q=j*TAU/6+angle
                w.trail(ballistic(tip,pt(Math.sin(q)*19*k,Math.cos(q)*19*k,0),3.46,38*k,k*.25),pearl,wand?.15:.28,.06,k*.32,{width:.047*k,glitter:0})
              }
            })
          }
        }
        if(!wand&&i%10===0&&!cold)w.puff(o,this.local(r.range(-2,2),11*s),pearl,12*s,3.8,.12)
      }
    })
  }
  private firecrackers(id:string,p:V) {
    const w=this.w,r=this.rng,s=this.s
    const count=id==='door'?46:id==='lion'?38:76
    w.every(count,id==='door'?.045:id==='lion'?.097:.052,i=>{
      const t=i/count
      const h=id==='lion'?Math.abs(Math.sin(i*.72))*10:id==='roll'?Math.abs(Math.sin(t*19))*15:0
      const x=id==='dragon'?(1-t)*(i%2?1:-1):id==='bless'?(Math.floor(t*5)-2)/2:t*2-1
      const o=this.at(p,(x*33+r.range(-1,1))*s,(h+r.range(.2,2))*s,Math.sin(i*.2)*3)
      const big=i%7===0
      w.glow(o,red,(big?16:5)*s,w.flashes?1.45:.62,.18)
      this.sparkBurst(o,(big?.67:.29)*s,i%3?red:gold,big?22:11,.43)
      w.puff(o,pt(0,4,1),orange,s*r.range(3,9),2.9,.38)
      w.sound(id==='lion'&&big?'drum':'crack',o,big?.68:.34)
    })
    const n=id==='door'?3:id==='bless'?5:1
    for(let i=0;i<n;i++){
      w.after((id==='door'?2.4+ i*.53:4),()=>{
        const o=this.at(p,(i-(n-1)/2)*s*17,2*s)
        w.sound('boom',o,.57)
        w.flash(o,orange,s*.33)
        this.sparkBurst(o,s,this.color(red,i),62,.67)
      })
    }
  }
  private wings(p:V,a:number) {
    const w=this.w,r=this.rng
    const point=(side:number,t:number,l:number)=>{
      const rise=.78*Math.sin(t*Math.PI*.86)+.53*t+.44*t*t
      const length=l*(.36+Math.sin(Math.PI*t)*.68)
      return this.at(p,side*a*(.073+1.69*t-length*.27),a*(.23+rise-length),a*.21*Math.cos(3*t))
    }
    for(const side of [-1,1])for(let i=0;i<=29;i++){
      const f=i/29
      const end=point(side,f,0)
      const delay=.59*f
      w.after(delay,()=>{
        this.rocket(p,end,.97,this.color(ice,i),()=>{
          if(i%5===0)w.glow(end,silver,7*this.s,.52,.32)
          for(let n=0;n<16;n++){
            const l=n/16*.96*(.84+.165*Math.sin(i*7))
            const tar=point(side,f,l)
            const jitter=r.range(-.71,.71)*this.s
            const path:Path=(pos,t,b)=>{
              const u=1-Math.exp(-3*t)
              pos.x=mix(end.x,tar.x,u)+side*Math.sin(u*Math.PI)*a*.09+b*.23*t
              pos.y=mix(end.y,tar.y+jitter,u)-1.49*t*t
              pos.z=mix(end.z,tar.z,u)
            }
            const c=this.color(n<2?pearl:n>10?ice:silver,i)
            w.trail(path,c,r.range(2.7,4.28),.36,1.6*this.s,{energy:1.25,glitter:.75,width:.14*this.s})
          }
        },.5,0,true)
      })
    }
    w.sound('spray',p,.51,2.34)
    w.after(1.46,()=>w.sound('chime',p,.68,783.99))
  }
  private fan(p:V,a:number) {
    const w=this.w,s=this.s,r=this.rng
    for(let layer=0;layer<3;layer++)for(let i=0;i<31;i++){
      const f=(i-15)/15
      const tilt=f*1.12
      const x=Math.sin(tilt),y=Math.cos(tilt)
      const k=(1-layer*.197)*a*2.56
      const v=this.local(k*x,k*y,r.range(-.23,.23)*k)
      const c=this.color(silver,i)
      w.after(layer*.65+Math.abs(f)*.3,()=>{
        w.trail(ballistic(p,v,1.4,16),c,3.88,1.95,1.82*s,{width:.31*s,glitter:.91,scatter:.4*s,energy:1.21})
        if(i%11===0) w.sound('lift',p,.31)
      })
    }
    w.sound('spray',p,.38,2.7)
  }
  private tree(p:V,b:V,a:number,blossom:boolean){
    const w=this.w,r=this.rng
    const c=blossom?pink:gold
    const top=this.at(p,0,-a*.16)
    // The luminous trunk and bent boughs grow in world space, then shed embers.
    const branch=(root:V,end:V,delay:number,k:number)=>{
      w.after(delay,()=>{
        const path:Path=(pos,t,wind)=>{
          const u=clamp(t/.89)
          pos.x=mix(root.x,end.x,u*u*.63+u*.37)+wind*.08*t
          pos.y=mix(root.y,end.y,u)+Math.sin(Math.PI*u)*a*.081-1.18*Math.max(0,t-1.2)**2
          pos.z=mix(root.z,end.z,u)
        }
        w.trail(path,this.color(blossom?rose:straw,0),5.55,5.23,k*1.54,{width:.32*k,scatter:.17*k,glitter:.91,spark:.57,energy:1.27,fade:.52})
      })
    }
    for(let i=0;i<9;i++){
      const tip=this.at(top,a*r.range(-.084,.084),a*r.range(-.24,.15),r.range(-3,3))
      branch(b,tip,i*.055,1.41*this.s)
    }
    w.after(1.06,()=>{
      w.sound('boom',top,.56)
      for(let i=0;i<37;i++){
        const v=fibonacci(i,37,0)
        const start=this.at(top,0,-a*r.range(0,.66),0)
        const end=this.at(top,a*v.x*1.22,(.63*v.y+.2)*a,a*v.z*.8)
        const time=r.range(.75,1.22)
        branch(start,end,r.range(0,.14),.66*this.s)
        w.after(time,()=>{
          this.explode(end,a*r.range(.17,.33),blossom?r.one([pink,red,rose]):r.one([straw,gold,pearl]),blossom?'leaves':'chrys',.85,i%7===0?.31:0)
        })
      }
    })
  }
  private sequence(id:string,p:V,b:V,a:number) {
    const w=this.w,r=this.rng,s=this.s
    if(id==='love'){
      for(let j=0;j<2;j++){
        const side=j===0?1:-1
        const from=this.at(b,side*a*.68,0),to=this.at(p,-side*a*.54,a*-.36)
        this.rocket(from,to,1.51,j?pink:ice,()=>this.explode(to,a*.43,j?pink:ice,'peony',.76,.46))
      }
      w.after(1.66,()=>this.rocket(b,p,.99,straw,()=>this.pattern(p,a*.94,'heart')))
    }else if(id==='moon'){
      for(let i=0;i<9;i++){
        const f=(i-4)/4
        const from=this.at(b,f*a*1.33,0)
        this.rocket(from,p,1.67,straw,()=>{},.76,.8,i%3!==0)
      }
      w.after(1.67,()=>{
        this.pattern(p,a*.9,'moon')
        this.explode(p,a*1.22,straw,'crown',.6,.64)
      })
    }else if(id==='hills'){
      w.every(29,.081,i=>{
        const f=i/14-1
        const factor=.48+.41*Math.abs(Math.sin(f*6+.3))+.07*Math.sin(f*16)
        const from=this.at(b,a*f*1.82,0)
        const to=this.at(p,a*f*1.82,(factor-1)*p.y)
        const c=this.color(i%2===0?mint:ice,i)
        this.rocket(from,to,1.19,c,()=>this.explode(to,a*.29,c,'chrys',.58,i%5===0?.54:0),.56,0,i%5!==0)
        w.after(2.61-i*.081,()=>{
          for(let m=0;m<9;m++){
            const v=this.local(r.range(-6,6),r.range(-6,2),r.range(-3,3))
            w.trail(ballistic(this.at(to,a*(m-4)*.017,0),v,1.21,13),this.color(m%3?mint:ice,m),4.27,2.03,1.38*s,{glitter:.92,width:.15,scatter:.37,energy:1.35})
          }
        })
      })
    }else{
      const king=id==='king',tri=id==='tri'
      const num=tri?3:king?22:14
      const step=tri?1.02:king?.22:.32
      w.every(num,step,i=>{
        const f=tri?(i-1)*.94:Math.sin(i*.76)*(king?1.42:1.16)
        const c=this.color(tri?[gold,red,ice][i]:r.one(rainbow),i)
        const end=this.at(p,a*f,(i/num-.73)*a*(king?1.32:.66),r.range(-16,16))
        this.rocket(this.at(b,f*a*.42,0),end,1.27,c,()=>this.explode(end,a*(tri?.62:.39),c,i%2?'peony':'chrys',.8,.53),.71)
      })
      w.after(num*step,()=>{
        const colors=tri?[gold,red,ice]:king?[ice,pink,straw,rose,lilac]:[red,gold,mint]
        colors.forEach((c,i)=>{
          const f=i-(colors.length-1)/2
          const end=this.at(p,f*.76*a,a*(.32-.24*Math.abs(f)))
          this.rocket(this.at(b,f*.39*a,0),end,1.14,this.color(c,i),()=>this.explode(end,a*(king?.65:.59),c,'chrys',.82,.53),.85*s)
        })
      })
    }
  }
  fire(id:string){
    if(!lookup.has(id))throw new RangeError('烟花名称无效')
    const w=this.w,{center:p,base:b,radius:a}=this.aim
    switch(id){
      case 'gatling':case 'candle':return this.shooter(id,p,b,a)
      case 'meteor':return this.meteor(p,a)
      case 'jelly5':case 'ballet':case 'rose':return this.jellyShow(id,p,a,b)
      case 'step':return this.ascend(b)
      case 'cloud':case 'day':return this.rainbowSmoke(id==='day',p,a,b)
      case 'fountain':case 'cold':case 'wand':case 'square':case 'long':return this.fountain(id,b)
      case 'cracker':case 'door':case 'bless':case 'lion':case 'dragon':case 'roll':return this.firecrackers(id,b)
      case 'fan':return this.fan(b,a)
      case 'wing':return this.wings(b,a)
      case 'wish':case 'tree':return this.tree(p,b,a,id==='tree')
      case 'moon':case 'cake':case 'love':case 'hills':case 'tri':case 'king':return this.sequence(id,p,b,a)
    }
    const isRocket=id==='rocket'
    const hue=this.color(id==='jelly'?ice:id==='peony'?rose:straw)
    if(isRocket)w.sound('whistle',b,.73)
    this.rocket(b,p,isRocket?1.63:id==='jelly'?1.21:1.33,hue,()=>{
      switch(id) {
        case 'thousand':case 'cross':return this.hundreds(p,a,id)
        case 'heart':case 'smile':case 'butterfly':case 'star':case 'saturn':return this.pattern(p,a,id)
        case 'jelly':return this.jelly(p,a*.91,ice,.14)
        case 'bee':return this.swarm(p,a)
        case 'pistil':
          this.explode(p,a,ice,'chrys',.9)
          this.explode(p,a*.63,lilac,'peony',.76,0)
          return this.explode(p,a*.32,gold,'chrys',.92,0)
        case 'rocket':
          this.explode(p,a*.83,blue,'chrys',1)
          return this.explode(p,a*.53,gold,'peony',.8,0)
        case 'peony':return this.explode(p,a,rose,id)
        case 'palm':case 'leaves':case 'willow':case 'crown':case 'titan':return this.explode(p,a,gold,id)
        default:
          this.explode(p,a,gold)
          this.explode(p,a*.53,straw,'chrys',.6,0)
          return this.explode(p,a*.2,pearl,'peony',.7,0)
      }
    },(id==='palm'?1.56:1)*Math.sqrt(this.s),isRocket?2.2:0)
  }
}
