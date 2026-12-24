import {lookup} from './catalog'
import {Renderer} from './engine/renderer'
import {rendererFor,CanvasPreview} from './engine/compat'
import {pt,clamp,straw,gold,length} from './engine/math'
import {Particles} from './engine/particles'
import {Firework,type Hand} from './engine/effects'
import {type Cue, type ShowConfig, Show, shot} from './engine/show'
import {Soundscape} from './engine/audio'
import {readState,storeState,defaults,localMinute,pad,type Settings} from './state'
import {Interface} from './ui/interface'
import type {Aim} from './engine/aim'
import {greeting} from './engine/greeting'

export function saveBlob(blob:Blob,extension:string){
  const d=new Date()
  const stamp=[d.getFullYear(),d.getMonth()+1,d.getDate(),d.getHours(),d.getMinutes(),d.getSeconds()].map(pad).join('')
  const url=URL.createObjectURL(blob)
  const a=document.createElement('a')
  a.href=url;a.download='花火人间-'+stamp+'.'+extension
  document.body.append(a);a.click();a.remove()
  window.setTimeout(()=>URL.revokeObjectURL(url),60000)
}
const reduced=()=>matchMedia('(prefers-reduced-motion: reduce)').matches
export class Game {
  settings=readState()
  ren:Renderer|CanvasPreview
  sound:Soundscape
  world:Particles
  show:Show
  ui!:Interface
  paused=false
  hidden=false
  when=0
  newYear=false
  private launchAt=0
  private special=false
  private timedShow?:ShowConfig
  private hand:Hand={tip:pt(),end:pt()}
  private handUntil=0
  private longUntil=0
  private pointer={x:.54,y:.45}
  private last=0
  private traced=-1
  private force=true
  private stored=true
  private frameTimes:number[]=[]
  fps=0
  private lastOpened=0
  private clockCarry=0
  private recording?:MediaRecorder
  private clipStart=0
  private recorderTracks?:MediaStream
  private captureTrack?:CanvasCaptureMediaStreamTrack
  private captureSlot=-1
  private encoderStarted=false
  private stopTimer=0
  recordingElapsed=0
  private rafId=0
  private pageAway=false
  private lost=false
  private disposed=false
  private generation=0
  private retryCount=0
  private lastFault=-Infinity
  private wakeTimer=0
  private lifecycle=new AbortController()
  private slowSeconds=0
  private frameCount=0
  private windowSeconds=0
  private limited=false
  private snapshots=0
  private rebuilding=false
  private recordingPending=false
  shots=0
  constructor(public canvas:HTMLCanvasElement) {
    this.ren=rendererFor(canvas)
    // Query capabilities early. The first codec lookup can take seconds even
    // when the browser reports that MediaRecorder is already recording.
    if(typeof VideoEncoder!=='undefined'&&typeof MediaRecorder!=='undefined'){
      void VideoEncoder.isConfigSupported({codec:'vp09.00.50.08',width:2560,height:1440,
        bitrate:18000000,framerate:30}).catch(()=>{})
    }
    this.sound=new Soundscape(this.ren.view)
    this.world=new Particles(1919173,this.sound.play)
    this.show=new Show(this.world,this.ren.view,c=>this.release(c))
    this.settings.flashes=this.settings.flashes&&!reduced()
  }
  get state(){return this.settings}
  get resolution(){return this.limited?2560:this.state.res}
  get available(){return !this.disposed&&!this.lost&&!this.rebuilding}
  private showCapabilities(){
    if(this.ren instanceof CanvasPreview){
      this.canvas.dataset.mode='preview'
      this.ui.toast('WebGL 2 不可用，已切换二维观赏。启用图形加速或打开 Windows 版可体验完整场景。',12000)
    }else{
      this.canvas.dataset.mode=this.ren.hdr?'hdr':'sdr'
      if(!this.ren.hdr)this.ui.toast('显卡不支持浮点色彩缓冲，已启用标准色彩模式，辉光效果会有差异。',9600)
    }
  }
  get view(){return this.ren.view}
  get active(){return this.show.active||!!this.when}
  get wand(){return this.world.now<this.handUntil}
  get recordingNow(){return !!this.recording}
  get visual(){
    return {width:this.ren.width,height:this.ren.height,res:this.state.res,scene:this.state.scene,time:this.state.time,bloom:this.state.bloom,water:this.state.water,decor:this.state.decor}
  }
  async init(){
    await this.ren.init(this.state.scene)
    try{
      this.ren.resize(this.canvas.clientWidth||innerWidth,this.canvas.clientHeight||innerHeight,this.resolution)
    }catch(err){
      if(this.resolution<=2560)throw err
      this.limited=true
      this.ren.resize(this.canvas.clientWidth||innerWidth,this.canvas.clientHeight||innerHeight,2560)
    }
    this.apply()
    if(this.state.mode==='local')this.state.time=localMinute()
    this.updateHand()
    this.show.welcome(reduced())
    if(reduced())this.paused=true
    this.ui=new Interface(this)
    this.ui.mount()
    this.showCapabilities()
    try{this.render()}catch(error){this.onRenderError(error)}
    const splash=document.getElementById('splash')!
    splash.classList.add('loaded')
    window.setTimeout(()=>splash.remove(),550)
    this.canvas.dataset.ready='true'
    this.lastOpened=performance.now()
    this.last=0
    this.rafId=requestAnimationFrame(this.frame)
    const {signal}=this.lifecycle
    window.addEventListener('resize',()=>{this.resize();this.ui.reflow()},{signal})
    window.addEventListener('pagehide',event=>{
      if(!event.persisted)this.dispose()
    },{signal})
    document.addEventListener('visibilitychange',()=>{
      this.pageAway=document.hidden
      if(this.pageAway&&this.recordingNow)this.stopRecording()
      this.sound.pause(this.paused||this.pageAway||!this.available)
      this.last=0;this.force=true;this.resetRate()
    },{signal})
    this.canvas.addEventListener('webglcontextlost',e=>{
      e.preventDefault()
      this.lost=true;this.generation++;this.rebuilding=false
      this.stopRecording();this.sound.pause(true)
      this.ui.toast('显卡资源暂时不可用，正在等待恢复',12000)
      clearTimeout(this.wakeTimer)
      this.wakeTimer=window.setTimeout(()=>{if(this.lost)this.offerRestart()},12000)
    },{signal})
    this.canvas.addEventListener('webglcontextrestored',()=>{
      // Let Three finish its synchronous restore handlers before disposal.
      queueMicrotask(()=>{
        if(this.disposed||!this.lost)return
        this.lost=false;clearTimeout(this.wakeTimer);this.retryCount=0
        void this.rebuild()
      })
    },{signal})
  }
  private offerRestart(){
    if(this.disposed||document.getElementById('graphics-retry'))return
    const button=document.createElement('button')
    button.id='graphics-retry'
    button.textContent='画面恢复失败，点击重新打开'
    button.addEventListener('click',()=>location.reload(),{signal:this.lifecycle.signal})
    document.body.append(button)
  }
  private onRenderError(error:unknown){
    if(this.disposed||this.lost||this.rebuilding)return
    if(this.ren instanceof Renderer&&this.ren.gpu.getContext().isContextLost())return
    const now=performance.now()
    if(now-this.lastFault>30000)this.retryCount=0
    this.lastFault=now
    if(this.resolution>2560)this.limited=true
    console.warn('画面绘制中断',error)
    if(++this.retryCount>2){
      this.stopRecording();this.sound.pause(true);this.lost=true
      this.offerRestart();return
    }
    void this.rebuild()
  }
  private async rebuild(){
    if(this.rebuilding||this.disposed||this.lost)return
    const token=++this.generation
    this.rebuilding=true
    this.stopRecording();this.sound.pause(true)
    this.ui?.toast('正在恢复画面…',5000)
    const view=this.view
    try{
      this.ren.dispose()
      const next=this.ren=rendererFor(this.canvas,view)
      await next.init(this.state.scene)
      if(token!==this.generation||this.disposed||this.lost)return
      next.resize(this.canvas.clientWidth||innerWidth,this.canvas.clientHeight||innerHeight,this.resolution)
      this.updateHand();this.render()
      this.last=0;this.frameTimes.length=0;this.resetRate()
      this.rebuilding=false
      this.sound.pause(this.paused||this.pageAway)
      document.getElementById('graphics-retry')?.remove()
      this.ui.reflow();this.ui.status()
      this.ui.toast(this.limited?'画面已恢复，暂时使用 2K':'画面已恢复')
      this.showCapabilities()
    }catch(error){
      if(this.generation!==token)return
      this.rebuilding=false
      this.onRenderError(error)
    }
  }
  dispose(){
    if(this.disposed)return
    this.disposed=true;this.generation++
    cancelAnimationFrame(this.rafId);clearTimeout(this.wakeTimer)
    this.lifecycle.abort()
    document.getElementById('graphics-retry')?.remove()
    this.stopRecording()
    clearTimeout(this.stopTimer)
    if(this.recording?.state==='recording')this.recording.stop()
    this.recorderTracks?.getTracks().forEach(t=>t.stop())
    this.ui?.dispose();this.sound.dispose();this.ren.dispose()
  }
  private resetRate(){this.slowSeconds=0;this.frameCount=0;this.windowSeconds=0}
  private measure(elapsed:number){
    if(this.resolution!==3840||!this.state.adaptive||this.paused||this.ui.inMenu||this.recordingNow||this.snapshots||elapsed<=0||elapsed>.5){
      this.resetRate();return
    }
    this.windowSeconds+=elapsed;this.frameCount++
    if(this.windowSeconds<1)return
    this.slowSeconds=this.frameCount/this.windowSeconds<24?this.slowSeconds+this.windowSeconds:0
    this.windowSeconds=0;this.frameCount=0
    if(this.slowSeconds>=4){
      this.limited=true;this.resize();this.ui.status()
      this.ui.toast('当前帧率较低，已临时切到 2K。设置中可关闭自动稳帧。',5400)
    }
  }
  private frame=(now:number)=>{
    if(this.disposed)return
    this.rafId=requestAnimationFrame(this.frame)
    if(!this.available||this.pageAway)return
    try{this.advance(now)}catch(error){this.onRenderError(error)}
  }
  private advance(now:number){
    const elapsed=this.last>0?Math.max(0,(now-this.last)*.001):0
    this.last=now
    this.measure(elapsed)
    if(!this.available)return
    if(this.when&&Date.now()>=this.when)this.beginTimed()
    if(this.state.mode==='local'){
      const m=localMinute()
      if(m!==this.state.time){this.state.time=m;this.force=true}
    }
    if(!this.paused) {
      const dt=Math.min(.12,elapsed)*this.state.speed
      // Let a new viewer see the opening arrangement bloom before advancing.
      const reveal=clamp((now-this.lastOpened)/1300)
      const step=dt*(this.show.warm?.2+.8*reveal:1)
      if(this.state.mode==='cycle'){
        this.clockCarry+=dt*12
        this.state.time=(this.state.time+Math.floor(this.clockCarry))%1440
        this.clockCarry%=1
      }
      this.show.tick(step)
      if(this.show.finished){
        this.show.finished=false
        this.endSources()
        this.ui.toast('本场烟花秀已结束')
        this.ui.status()
      }
    }
    if(this.recordingNow&&!this.recordingPending){
      const seconds=(performance.now()-this.clipStart)/1000
      this.recordingElapsed=Math.floor(seconds)
      const slot=Math.floor(seconds*30)
      if(seconds>=120)this.stopRecording()
      else if(this.captureTrack&&slot>this.captureSlot){
        this.captureTrack.requestFrame()
        this.captureSlot=slot;this.force=true
      }
    }
    if(!this.paused||this.force){
      this.updateHand()
      this.render()
      this.frameTimes.push(now)
      while(this.frameTimes[0]<now-1100)this.frameTimes.shift()
      if(this.frameTimes.length>5)this.fps=Math.round((this.frameTimes.length-1)*1000/(now-this.frameTimes[0]))
    }
    this.ui.tick(now)
  }
  private render(){
    this.ren.draw(this.world,this.visual)
    this.force=false
  }
  invalidate(){this.force=true}
  resize(){
    // A capture track must keep its pixel size until the encoder has stopped.
    if(!this.available||this.recordingNow)return
    try{
      this.ren.resize(this.canvas.clientWidth||innerWidth,this.canvas.clientHeight||innerHeight,this.resolution)
    }catch(err){this.onRenderError(err);return}
    this.resetRate()
    this.force=true
  }
  apply(){
    const s=this.state
    this.world.wind=s.wind
    this.world.smoke=s.smoke?1:0
    this.world.density=s.density
    this.world.flashes=s.flashes
    this.sound.level(s.volume)
    this.force=true
  }
  remember(){
    const success=storeState(this.state)
    if(!success&&this.stored)this.ui.toast('浏览器限制了本地保存，设置在本次游玩中有效')
    this.stored=success
  }
  update<K extends keyof Settings>(key:K,value:Settings[K]){
    if(key==='res'||key==='adaptive'){
      if(this.recordingNow){this.ui.toast('请先结束录制再切换画质');return}
      this.limited=false;this.resetRate()
    }
    this.state[key]=value
    this.apply();this.remember()
    if(key==='res'||key==='adaptive')this.resize()
    this.ui.status()
  }
  resetAppearance(){
    if(this.recordingNow){this.ui.toast('请先结束录制再恢复默认设置');return}
    this.limited=false;this.resetRate()
    const a=defaults()
    const {hue,size,count,volume,wind,smoke,decor,flashes,density,water,bloom,speed,res,hints,adaptive}=a
    Object.assign(this.state,{hue,size,count,volume,wind,smoke,decor,flashes,density,water,bloom,speed,res,hints,adaptive})
    this.apply();this.remember();this.resize()
    this.ui.status()
  }
  changeScene(id:number){
    if(id===this.state.scene)return
    this.state.scene=id
    this.view.reset()
    if(this.available)this.ren.select(id)
    this.resetRate()
    this.remember();this.force=true;this.ui.status()
  }
  resetView(){
    this.view.reset()
    this.force=true;this.ui.status()
  }
  point(x:number,y:number){
    const old=this.hand.tip
    this.pointer.x=x;this.pointer.y=y;this.updateHand()
    const tip=this.hand.tip
    if(this.wand&&!this.paused&&length(tip,old)>.002&&length(tip,old)<.71){
      if(this.traced===this.world.now&&length(tip,old)<.008)return
      this.traced=this.world.now
      this.world.emitter(1.14,(t,d)=>{
        d.stroke(old,tip,.0085,straw,1.08*(1-t/1.14)**2)
        d.stroke(old,tip,.034,gold,.19*(1-t/1.14)**2)
      })
    }
  }
  private updateHand(){
    const {x,y}=this.pointer
    this.hand.tip=this.view.ray(clamp(x,.02,.98),clamp(y,.03,.91),3.8)
    this.hand.end=this.view.ray(x+.155,1.21,3.2)
  }
  private release(cue:Cue){
    const {id,x,y,size,hue,depth}=cue
    const near=lookup.get(id)?.group===3&&id!=='candle'||id==='step'
    const aim=this.view.aim(x,y,size,hue,depth)
    if(near&&id!=='wand'){
      const dist=(id==='cold'?122:id==='step'?101:id==='square'?81:['dragon','cracker','door','bless','roll','lion'].includes(id)?71:48)*Math.max(.79,Math.min(1.85,.98/this.view.aspect))
      const origin=this.view.ray(x,.635,dist)
      aim.base=pt(origin.x,.41,origin.z)
      this.platform(aim,id)
    }
    if(id==='wand'){
      if(this.wand)return
      this.handUntil=this.world.now+10
    }
    if(id==='long'){
      if(this.longUntil>this.world.now)return
      this.longUntil=this.world.now+300
    }
    new Firework(this.world,aim,this.hand).fire(id)
    this.shots++
  }
  private platform(aim:Aim,id:string){
    // A low pontoon under ground effects gives the jets a stable origin.
    const c=Math.cos(aim.yaw),s=Math.sin(aim.yaw)
    const k=(id==='cold'?51:id==='square'?20:['dragon','cracker','door','bless','roll','lion'].includes(id)?39:2.56)*aim.scale
    const a=pt(aim.base.x-c*k,.146,aim.base.z+s*k),b=pt(aim.base.x+c*k,.146,aim.base.z-s*k)
    this.world.emitter(lookup.get(id)!.duration,(_,d)=>{
      d.stroke(a,b,.31,[.052,.044,.046],1)
      d.star(a,.28,[1,.388,.059],.94);d.star(b,.28,[1,.388,.059],.94)
    })
  }
  private clearEffects(){
    this.world.reset()
    this.handUntil=0;this.longUntil=0
    this.sound.clear()
  }
  private endSources(){
    this.world.endStreams()
    this.world.live.length=0
    this.handUntil=0;this.longUntil=0
  }
  choose(id:string,preview=true) {
    if(!lookup.has(id))return
    if(id!==this.state.selection&&(this.wand||this.world.now<this.longUntil))this.clearEffects()
    this.update('selection',id)
    this.ui.showSelection()
    if(preview)this.fire(.5,.334,true)
  }
  fire(x=.5,y=.33,preview=false){
    const id=this.state.selection
    if(this.show.active){
      this.stopShow(true)
    }
    if(this.paused)this.pause(false)
    if(id==='wand'){
      this.point(preview?.49:x,preview?.405:y)
      if(!this.wand)this.ui.toast('移动鼠标或滑动手指，挥动仙女棒',2700)
    }
    const count=id==='wand'||id==='long'||preview?1:this.state.count
    const hue=this.state.hue,size=this.state.size
    for(let i=0;i<count;i++){
      const delta=i-(count-1)/2
      const posX=clamp(x+.155*delta,.045,.955)
      const cue=shot(0,id,posX,clamp(y+Math.abs(delta)*.071,.065,.583),size*(count===1?1:.74),hue,1)
      this.release(cue)
    }
    this.force=true
    this.ui.pulse()
    this.ui.status()
  }
  play(opt:ShowConfig,when=0,newYear=false){
    this.stopShow(true)
    this.state.show={...opt,list:[...opt.list]};this.remember()
    this.newYear=newYear
    if(when>0||opt.delay>0){
      this.when=when||Date.now()+opt.delay*1000
      this.launchAt=this.when
      this.special=!!when
      this.timedShow=opt
    }else this.beginProgram(opt)
    this.pause(false);this.ui.status()
  }
  private beginTimed(){
    const opt=this.timedShow||this.state.show
    this.when=0;this.timedShow=undefined
    this.pause(false)
    this.clearEffects()
    this.beginProgram(opt)
    this.ui.status()
  }
  private beginProgram(opt:ShowConfig){
    const wish=opt.wish||(this.newYear?'新年快乐':'')
    this.show.play({...opt,delay:0,wish})
    if(wish)greeting(this.world,this.view,wish,this.state.hue)
  }
  stopShow(clear=false){
    this.when=0;this.timedShow=undefined
    this.special=false;this.launchAt=0;this.newYear=false
    this.show.stop()
    if(clear)this.clearEffects()
    else this.endSources()
    this.force=true;this.ui.status()
  }
  get absolute(){return this.special}
  get countdown(){return Math.max(0,Math.ceil((this.when-Date.now())/1000))}
  get launchDate(){return new Date(this.launchAt)}
  pause(value=!this.paused){
    this.paused=value
    this.sound.pause(value)
    this.force=true;this.ui.status()
  }
  toggleShow(){
    if(this.active){this.stopShow();this.ui.toast('已停止自动燃放')}
    else this.play({...this.state.show,delay:0})
  }
  async toggleSound(){
    if(this.state.volume<.01)this.update('volume',.55)
    const want=!this.sound.enabled
    const status=await this.sound.set(want)
    this.ui.status()
    if(want&&!status)this.ui.toast('声音未能启动，请检查浏览器音频权限')
    else if(status){this.sound.play('chime',this.view.eye,.32,659);this.ui.toast('音效已开启',1400)}
  }
  async photograph(){
    if(!this.available||this.snapshots>=3){this.ui.toast('请等待当前画面处理完成');return}
    const {width,height}=this.ren
    this.snapshots++
    try{
      const image=await this.ren.photo(this.world,this.visual)
      saveBlob(image,'png')
      this.ui.toast('已拍照 · '+width+' × '+height+' PNG')
    }catch{this.ui.toast('无法保存照片，请检查浏览器下载权限')}
    finally{this.snapshots--}
  }
  async record(){
    if(this.recordingNow){this.stopRecording();return}
    if(!this.available)return
    if(!window.MediaRecorder||!this.canvas.captureStream){this.ui.toast('当前浏览器不支持录屏，请使用新版 Edge 或 Chrome');return}
    const formats=['video/webm;codecs=vp9','video/webm;codecs=vp8','video/webm','video/mp4','video/mp4;codecs=avc1.640033,mp4a.40.2']
    const mimeType=formats.find(f=>MediaRecorder.isTypeSupported(f))
    if(!mimeType){this.ui.toast('当前浏览器未提供录屏格式');return}
    try{
      const manual=typeof CanvasCaptureMediaStreamTrack!=='undefined'&&
        typeof CanvasCaptureMediaStreamTrack.prototype.requestFrame==='function'
      const stream=this.recorderTracks=this.canvas.captureStream(manual?0:30)
      this.captureTrack=manual?stream.getVideoTracks()[0] as CanvasCaptureMediaStreamTrack:undefined
      this.captureSlot=-1;this.encoderStarted=false
      const audio=this.sound.capture()
      if(audio)stream.addTrack(audio)
      const rec=this.recording=new MediaRecorder(stream,{mimeType,videoBitsPerSecond:this.resolution>2560?38000000:18000000})
      const pieces:Blob[]=[]
      rec.onstart=()=>{
        this.encoderStarted=true
        if(this.recordingPending&&rec.state==='recording')rec.stop()
      }
      rec.ondataavailable=e=>{if(e.data.size)pieces.push(e.data)}
      rec.onstop=()=>{
        clearTimeout(this.stopTimer)
        stream.getTracks().forEach(t=>t.stop())
        this.sound.releaseCapture()
        this.recordingPending=false
        this.captureTrack=undefined
        this.recording=undefined;this.recorderTracks=undefined
        if(this.disposed)return
        this.resize()
        if(pieces.length) {
          saveBlob(new Blob(pieces,{type:mimeType}),mimeType.includes('mp4')?'mp4':'webm')
          this.ui.toast('录像已导出')
        }else this.ui.toast('没有录到画面')
        this.ui.status()
      }
      rec.onerror=()=>{
        this.stopRecording()
        if(!this.disposed)this.ui.toast('录制中断，请检查浏览器编码支持')
      }
      this.clipStart=performance.now()
      this.recordingElapsed=0
      rec.start(250);this.force=true;this.ui.status()
    }catch{
      this.recorderTracks?.getTracks().forEach(t=>t.stop())
      this.sound.releaseCapture()
      this.captureTrack=undefined;this.recordingPending=false
      this.recording=undefined;this.recorderTracks=undefined
      this.ui.toast('此浏览器暂时无法录制，请尝试 2K 画质')
    }
  }
  stopRecording(){
    const rec=this.recording
    if(!rec||rec.state!=='recording'||this.recordingPending)return
    this.recordingPending=true
    // A cold encoder may still have all submitted frames in flight. Stop
    // requesting new images and mute incoming sound immediately. Let the
    // encoder return its first frame before finalizing, with a bounded wait.
    if(this.encoderStarted||this.disposed||!this.captureTrack){rec.stop();return}
    for(const track of rec.stream.getAudioTracks())track.enabled=false
    this.ui.toast('正在保存录像…')
    this.stopTimer=window.setTimeout(()=>{if(rec.state==='recording')rec.stop()},6000)
  }
}
