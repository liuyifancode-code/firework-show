import { Random, clamp, length, TAU, type V } from './math'
import type { SoundName } from './particles'
import type { View } from './aim'

// All sounds are synthesized locally. A short noise transient, resonant low
// end and delayed reflections give a different signature to each launch.
const voiceLimit=52
export class Soundscape {
  private ctx?:AudioContext
  private out?:GainNode
  private comp?:DynamicsCompressorNode
  private media?:MediaStreamAudioDestinationNode
  private voices=new Set<AudioBufferSourceNode>()
  private clips=new Map<SoundName,AudioBuffer>()
  private rng=new Random(73891)
  private paused=false
  enabled=false
  volume=.55
  private warmTimer=0
  constructor(private view:View){
    // Creating an AudioBuffer needs no playback permission. Synthesize
    // the long clips between frames without opening an AudioContext.
    const queue:SoundName[]=['boom','lift','spray','crack','pop','chime','drum','whistle']
    const prepare=()=>{
      const name=queue.shift()
      if(!name||typeof AudioBuffer==='undefined')return
      try{this.clip(name)}catch{return}
      this.warmTimer=window.setTimeout(prepare,48)
    }
    this.warmTimer=window.setTimeout(prepare,64)
  }
  dispose(){
    clearTimeout(this.warmTimer)
    this.enabled=false;this.clear();this.releaseCapture();this.clips.clear()
    this.out?.disconnect();this.comp?.disconnect()
    if(this.ctx)void this.ctx.close().catch(()=>{})
    this.ctx=undefined;this.out=undefined;this.comp=undefined
  }
  async set(enabled:boolean) {
    this.enabled=enabled
    if(enabled&&!this.ctx){
      try{
        const ctx=this.ctx=new AudioContext({latencyHint:'interactive'})
        this.comp=ctx.createDynamicsCompressor()
        this.comp.threshold.value=-15
        this.comp.knee.value=14;this.comp.ratio.value=6
        this.comp.attack.value=.003;this.comp.release.value=.23
        this.out=ctx.createGain()
        this.out.gain.value=this.volume
        this.comp.connect(this.out);this.out.connect(ctx.destination)
      }catch{ this.enabled=false;return false }
    }
    if(!enabled)this.clear()
    this.level()
    if(enabled&&!this.paused&&this.ctx?.state==='suspended'){
      try{await this.ctx.resume()}catch{this.enabled=false;return false}
    }
    return this.enabled
  }
  pause(paused:boolean){
    this.paused=paused
    if(this.ctx&&paused)void this.ctx.suspend().catch(()=>{})
    else if(this.ctx&&this.enabled)void this.ctx.resume().catch(()=>{})
  }
  level(volume=this.volume) {
    this.volume=clamp(volume)
    if(this.out&&this.ctx)this.out.gain.setTargetAtTime(this.enabled?this.volume:0,this.ctx.currentTime,.027)
  }
  capture(){
    if(!this.enabled||!this.ctx||!this.out)return null
    this.media=this.ctx.createMediaStreamDestination()
    this.out.connect(this.media)
    return this.media.stream.getAudioTracks()[0]||null
  }
  releaseCapture(){
    if(this.media&&this.out)this.out.disconnect(this.media)
    this.media?.stream.getTracks().forEach(t=>t.stop())
    this.media=undefined
  }
  clear(){
    for(const v of this.voices)v.stop()
    this.voices.clear()
  }
  private clip(name:SoundName){
    if(this.clips.has(name))return this.clips.get(name)!
    const ctx=this.ctx
    const duration={lift:1.26,boom:3.28,pop:.76,crack:.51,whistle:1.46,spray:2.16,chime:1.55,drum:.66}[name]
    const hz=ctx?.sampleRate||48000
    const res=ctx?ctx.createBuffer(1,Math.ceil(hz*duration),hz):new AudioBuffer({length:Math.ceil(hz*duration),sampleRate:hz,numberOfChannels:1})
    const data=res.getChannelData(0),r=this.rng
    let low=0,mid=0,fine=0,phase=0,transient=0
    for(let i=0;i<data.length;i++){
      const t=i/hz,n=2*r.next()-1
      low+=.013*(n-low)
      mid+=.066*(n-mid)
      fine+=.42*(n-fine)
      let y=0
      if(name==='boom'||name==='pop'||name==='crack'){
        const deep=name==='boom',short=name==='crack'
        const f=deep?1:short?6.7:3.74,dt=t*f
        phase+=TAU*(((deep?38:84)+112*Math.exp(-dt*34))*Math.sqrt(f))/hz
        y+=(.38*Math.sin(phase)+low*1.94)*Math.exp(-dt*7.72)
        y+=(fine*.97+n*.23)*Math.exp(-dt*26.1)+(mid*.79+low*1.67)*Math.exp(-dt*2.47)
        if(deep){
          y+=low*.76*Math.exp(-((dt-.45)**2)*10)
          if(r.next()<.00027&&t<1.7)transient+=r.next()*.088
          y+=fine*transient; transient*=.987
        }
      }else if(name==='lift'){
        phase+=TAU*(86+142*Math.exp(-t*23))/hz
        y=(.6*Math.sin(phase)+mid)*Math.exp(-t*25)
        y+=(mid*.48+fine*.21)*Math.exp(-t*2.67)
      }else if(name==='drum'){
        phase+=TAU*(93+76*Math.exp(-t*24))/hz
        y=(.63*Math.sin(phase)+mid*.89)*Math.exp(-t*9)
      }else if(name==='whistle'){
        phase+=TAU*(635+510*Math.sin(t*1.98)+13*Math.sin(t*49))/hz
        y=(.21*Math.sin(phase)+.073*Math.sin(phase*2)+mid*.26)*Math.sin(t/duration*Math.PI)
      }else if(name==='spray'){
        if(r.next()<.0026)transient+=.38+r.next()*.94
        transient*=.97
        y=((n-fine)*.089+fine*.11+mid*.226+n*transient*.51)*Math.min(1,t*17,(duration-t)*5)
      }else{
        phase+=523.25*TAU/hz
        y=(.34*Math.sin(phase)+.13*Math.sin(phase*2.006)+.046*Math.sin(phase*4.07))*Math.exp(-2.86*t)
      }
      data[i]=y*Math.min(1,i/12,(data.length-i)/300)
    }
    if(name!=='spray'&&name!=='whistle'){
      for(const [delay,level] of [[.118,.22],[.239,.115],[.337,.13],[.501,.069]]){
        const d=Math.round(delay*hz)
        for(let i=d;i<data.length;i++)data[i]+=data[i-d]*level
      }
    }
    this.clips.set(name,res)
    return res
  }
  play=(name:SoundName,p:V,level:number,tone?:number)=>{
    const ctx=this.ctx
    if(!ctx||!this.enabled||this.paused||!this.volume||this.voices.size>=voiceLimit)return
    const eye=this.view.eye
    const dist=length(p,eye), yaw=this.view.yaw
    const pan=clamp(((p.x-eye.x)*Math.cos(yaw)-(p.z-eye.z)*Math.sin(yaw))/Math.max(dist,1)*1.42,-1,1)
    const player=ctx.createBufferSource()
    const gain=ctx.createGain(),stereo=ctx.createStereoPanner()
    player.buffer=this.clip(name)
    player.playbackRate.value=name==='chime'?(tone||523.25)/523.25:
      name==='spray'?this.rng.range(.91,1.07):tone||this.rng.range(.84,1.19)
    const distanceDelay=name==='chime'||name==='lift'?0:clamp(dist/860,0,.54)
    const at=ctx.currentTime+distanceDelay
    const amplitude=level*clamp(1.48-dist/580,.32,1)
    gain.gain.value=amplitude
    if(name==='spray'&&tone){
      gain.gain.setValueAtTime(amplitude,at+Math.max(.01,tone-.11))
      gain.gain.linearRampToValueAtTime(0,at+Math.max(tone,.12))
    }
    stereo.pan.value=pan
    player.connect(gain);gain.connect(stereo);stereo.connect(this.comp!)
    player.onended=()=>{this.voices.delete(player);player.disconnect();gain.disconnect();stereo.disconnect()}
    this.voices.add(player)
    player.start(at)
  }
}
