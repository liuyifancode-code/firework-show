import type {Game} from '../game'
import {lookup,catalog,scenes, type Effect} from '../catalog'
import {clamp} from '../engine/math'
import {sanitizeWish} from '../engine/greeting'
import {type ShowConfig} from '../engine/show'
import {type Panel,clock,lengthText,localMinute,localDateTime} from '../state'
import {icon,type Icon} from './icons'
import {q,all,card,hud,settings,helpPanel,timeIcon,timePanel,scenePanel,showPanel,libraryShell,windLabel,percent,thumb} from './templates'

const contains=(e:Event)=>e.target as HTMLElement
const nextNewYear=()=>new Date(new Date().getFullYear()+1,0,1,0,0,0)
const keyState=(key:string,attr:string,on:boolean)=>q(key).setAttribute(attr,on?'true':'false')
function text(sel:string,x:string){const e=q(sel);if(e&&e.textContent!==x)e.textContent=x}
function setIcon(element:HTMLElement,img:Icon,title:string,size=20){
  if(element.dataset.icon!==img){
    element.innerHTML=icon(img,size)
    element.dataset.icon=img
  }
  element.title=title;element.setAttribute('aria-label',title)
}

export class Interface {
  private overlay=q('#overlay')
  private hud=q('#hud')
  private restore=q('#restore')
  private panel?:Panel
  private previousFocus?:HTMLElement
  private lifecycle=new AbortController()
  get inMenu(){return !!this.panel}
  dispose(){
    this.lifecycle.abort()
    this.restore.onclick=null
    clearTimeout(this.toastHandle);clearTimeout(this.miniTimer)
    for(const id of this.samples.keys())if(this.g.canvas.hasPointerCapture(id))this.g.canvas.releasePointerCapture(id)
    this.samples.clear()
  }
  private toastHandle=0
  private miniTimer=0
  private lastStatus=-1
  private lastTime=-1
  private recent:Effect[]=[]
  private first=0
  private lastCount=0
  private current?:Effect
  private group=-1
  private adding=false
  private draft:ShowConfig
  private scheduled=false
  private date=localDateTime(nextNewYear())
  private samples=new Map<number,{x:number,y:number}>()
  private down={x:0,y:0}
  private distance=0
  private drag=false
  private tabbing=false
  private lastAction=0
  constructor(private g:Game){this.draft=structuredClone(g.state.show)}
  mount(){
    const {signal}=this.lifecycle
    this.hud.innerHTML=hud()
    this.restore.innerHTML=icon('Eye',21)
    this.restore.onclick=()=>this.hide(false)
    this.overlay.addEventListener('pointerdown',e=>{if(e.target===this.overlay)this.close()},{signal})
    document.addEventListener('click',this.handleClick,{signal})
    this.overlay.addEventListener('input',this.handleRange,{signal})
    this.overlay.addEventListener('change',this.handleChange,{signal})
    this.overlay.addEventListener('pointerover',this.preview,{signal})
    this.overlay.addEventListener('focusin',this.preview,{signal})
    window.addEventListener('keydown',this.handleKey,{signal})
    window.addEventListener('pointerdown',()=>{this.tabbing=false},{passive:true,signal})
    document.addEventListener('fullscreenchange',()=>this.status(),{signal})
    window.addEventListener('pointermove',()=>this.wake(),{passive:true,signal})
    this.g.canvas.addEventListener('wheel',e=>{
      e.preventDefault()
      if(!this.panel){
        this.g.view.magnify(Math.exp(clamp(-e.deltaY,-200,200)*.00135))
        this.g.invalidate();this.updateReset()
      }
    },{passive:false,signal})
    this.g.canvas.addEventListener('pointerdown',this.pointerDown,{signal})
    this.g.canvas.addEventListener('pointermove',this.pointerMove,{signal})
    this.g.canvas.addEventListener('pointerup',this.pointerUp,{signal})
    this.g.canvas.addEventListener('pointercancel',e=>{this.drag=true;this.pointerUp(e)},{signal})
    this.g.canvas.addEventListener('contextmenu',e=>e.preventDefault(),{signal})
    this.g.canvas.addEventListener('lostpointercapture',e=>{this.samples.delete(e.pointerId)},{signal})
    this.showSelection()
    this.status()
  }
  private coordinates(e:PointerEvent){
    const box=this.g.canvas.getBoundingClientRect()
    return {x:(e.clientX-box.left)/box.width,y:(e.clientY-box.top)/box.height}
  }
  private pointerDown=(e:PointerEvent)=>{
    if(this.panel||e.button>0)return
    this.g.canvas.setPointerCapture(e.pointerId)
    const p=this.coordinates(e)
    this.samples.set(e.pointerId,p)
    this.g.point(p.x,p.y)
    if(this.samples.size===1){
      this.down=p;this.drag=false;this.distance=0
    }else if(this.samples.size>1){
      this.drag=true
      this.distance=this.pinchDistance()
    }
  }
  private pinchDistance(){
    const [a,b]=this.samples.values()
    return Math.hypot((a.x-b.x)*innerWidth,(a.y-b.y)*innerHeight)
  }
  private pointerMove=(e:PointerEvent)=>{
    if(this.panel)return
    const p=this.coordinates(e)
    if(this.g.wand)this.g.point(p.x,p.y)
    const prev=this.samples.get(e.pointerId)
    if(!prev)return
    this.samples.set(e.pointerId,p)
    if(this.samples.size>=2){
      const d=this.pinchDistance()
      if(d>4&&this.distance>4)this.g.view.magnify(d/this.distance)
      this.distance=d
      this.g.invalidate()
    }else if(this.distance===0){
      if(Math.hypot((p.x-this.down.x)*innerWidth,(p.y-this.down.y)*innerHeight)>5)this.drag=true
      if(this.drag&&!this.g.wand){
        this.g.view.drag(p.x-prev.x,p.y-prev.y)
        this.g.canvas.classList.add('moving')
        this.g.invalidate()
      }
    }
    this.updateReset()
  }
  private pointerUp=(e:PointerEvent)=>{
    if(!this.samples.has(e.pointerId))return
    const p=this.coordinates(e)
    this.samples.delete(e.pointerId)
    if(!this.samples.size)this.g.canvas.classList.remove('moving')
    if(!this.drag&&!this.panel)this.g.fire(p.x,p.y)
  }
  private count(){return innerWidth<414?3:innerWidth<600?4:innerWidth<838?5:innerWidth<1050?6:7}
  showSelection(){
    const i=catalog.findIndex(x=>x.id===this.g.state.selection)
    if(i<this.first||i>=this.first+this.count())this.first=Math.floor(i/this.count())*this.count()
    this.tray()
  }
  private tray(){
    const n=this.count()
    this.lastCount=n
    this.recent=catalog.slice(this.first,this.first+n)
    q('#hotbar').innerHTML=this.recent.map((x,i)=>card(x,i,this.g.state.selection===x.id,this.g.state.favorites.includes(x.id))).join('')
    q('#hotbar').style.setProperty('--n',String(n))
  }
  reflow(){
    if(this.count()!==this.lastCount){this.first=0;this.showSelection()}
    if(this.panel==='settings')text('#resolution',this.g.ren.width+' × '+this.g.ren.height)
  }
  private move(step:number){
    const n=this.count()
    this.first=(((Math.floor(this.first/n)+step)%Math.ceil(catalog.length/n)+Math.ceil(catalog.length/n))%Math.ceil(catalog.length/n))*n
    this.tray()
  }
  private updateReset(){
    const v=this.g.view
    q('#changedView').classList.toggle('show',Math.abs(v.pitch-.167)>.003||Math.abs(v.yaw)>.004||Math.abs(v.zoom-1)>.002)
  }
  private updateTime(){
    const m=Math.floor(this.g.state.time)
    if(m===this.lastTime)return
    this.lastTime=m
    const img=timeIcon(m)
    text('#clock',clock(m));q('#timeIcon').innerHTML=icon(img,18)
    if(this.panel==='time'){
      const input=q<HTMLInputElement>('#in-time')
      input.value=''+m
      this.progress(input)
      const box=q<HTMLInputElement>('.digital input')
      if(document.activeElement!==box)box.value=clock(m)
      q('.digital svg').outerHTML=icon(img,30)
      text('[data-output="time"]',clock(m))
      for(const b of all('[data-minute]'))b.classList.toggle('on',Number(b.dataset.minute)===m)
    }
  }
  status(){
    const g=this.g,s=g.state
    text('#sceneName',scenes[s.scene].name)
    this.updateTime();this.updateReset()
    setIcon(q('[data-act="sound"]'),g.sound.enabled?'Volume2':'VolumeX',g.sound.enabled?'静音 (M)':'开启音效 (M)')
    setIcon(q('[data-act="full"]'),document.fullscreenElement?'Minimize':'Maximize',document.fullscreenElement?'退出全屏 (F)':'全屏 (F)')
    setIcon(q('#toggleShow'),g.active?'Pause':'Play',g.active?'停止自动燃放':'自动燃放',15)
    q('.show-group').classList.toggle('active',g.active)
    q('.frozen').hidden=!g.paused
    q('.recording').hidden=!g.recordingNow
    this.hud.classList.toggle('no-hints',!s.hints)
    this.g.canvas.classList.toggle('wand',g.wand)
    this.hud.classList.toggle('daytime',s.time>390&&s.time<1160)
    this.lastStatus=-1
    if(this.panel==='settings'){
      text('#resolution',g.ren.width+' × '+g.ren.height)
      this.setChoice('res',String(g.resolution))
      keyState('[data-toggle="sound"]','aria-checked',g.sound.enabled)
    }
  }
  tick(t:number){
    if(t-this.lastStatus<100&&this.lastStatus>=0)return
    this.lastStatus=t
    this.updateTime()
    const g=this.g, count=g.countdown
    const badge=q('.deadline')
    const activeCountdown=count>0&&count<=10
    badge.hidden=!g.when&&(!g.show.active||!Number.isFinite(g.show.deadline))
    if(g.when){
      const days=Math.floor(count/86400)
      text('.deadline',(g.newYear?'跨年倒计时  ':'距离开场  ')+(days?days+' 天 ':'')+lengthText(count%86400))
    }else if(g.show.active&&!badge.hidden)text('.deadline','烟花秀  '+lengthText(g.show.remaining))
    if(g.recordingNow)text('.recording span',lengthText(g.recordingElapsed))
    const label=q('#timer')
    label.hidden=!activeCountdown||!!this.panel
    if(activeCountdown){text('#timer span',g.newYear?'跨年倒计时':'烟花秀即将开场');text('#timer strong',''+count)}
    g.canvas.classList.toggle('wand',g.wand)
    this.hud.classList.toggle('daytime',g.state.time>390&&g.state.time<1160)
  }
  toast(message:string,ms=2300){
    const el=q('#message')
    clearTimeout(this.toastHandle)
    el.textContent=message
    el.classList.add('visible')
    this.toastHandle=window.setTimeout(()=>el.classList.remove('visible'),ms)
  }
  pulse(){
    if(matchMedia('(prefers-reduced-motion: reduce)').matches)return
    q('#ignite').animate([{transform:'scale(.925)'},{transform:'scale(1.035)'},{transform:'scale(1)'}],{duration:300,easing:'ease-out'})
  }
  private wake(){
    if(!this.g.hidden)return
    this.restore.classList.add('visible');this.g.canvas.classList.remove('still')
    clearTimeout(this.miniTimer)
    this.miniTimer=window.setTimeout(()=>{this.restore.classList.remove('visible');this.g.canvas.classList.add('still')},2300)
  }
  hide(value=!this.g.hidden){
    if(this.panel)this.close()
    this.g.hidden=value
    this.hud.inert=value
    this.hud.classList.toggle('hidden',value)
    this.restore.hidden=!value
    this.g.canvas.classList.remove('still')
    if(value){this.wake();if(!('ontouchstart' in window))this.toast('按 H 或 Esc 返回',1450)}
    else clearTimeout(this.miniTimer)
  }
  private open(p:Panel,restore=false){
    if(!this.panel)this.previousFocus=document.activeElement as HTMLElement
    if(p==='show'&&!restore){
      this.draft=structuredClone(this.g.state.show)
      this.scheduled=this.g.absolute&&this.g.when>Date.now()
      this.date=localDateTime(this.scheduled?this.g.launchDate:nextNewYear())
    }
    if(p==='library'&&!restore){this.adding=false;this.current=lookup.get(this.g.state.selection);this.group=-1}
    this.panel=p
    this.hud.inert=true
    this.overlay.hidden=false
    this.overlay.className='for-'+p
    const g=this.g
    this.overlay.innerHTML=p==='library'?libraryShell(g,this.group,this.adding):
      p==='scene'?scenePanel(g):p==='settings'?settings(g):
      p==='time'?timePanel(g):p==='show'?showPanel(g,this.draft,this.scheduled,this.date):helpPanel()
    if(p==='library')this.list()
    if(p==='show')q<HTMLInputElement>('#wish').value=this.draft.wish||''
    q<HTMLElement>('.panel').focus({preventScroll:true})
  }
  private close(){
    if(this.adding&&this.panel==='library'){
      this.adding=false;this.open('show',true);return
    }
    this.panel=undefined;this.overlay.hidden=true;this.overlay.innerHTML=''
    this.hud.inert=this.g.hidden
    if(this.previousFocus?.isConnected&&this.previousFocus.matches(':focus-visible'))this.previousFocus.focus({preventScroll:true})
  }
  private list(){
    const term=q<HTMLInputElement>('.search input').value.trim().toLowerCase()
    const match=catalog.filter(item=>{
      const liked=this.g.state.favorites.includes(item.id)
      const group=this.group
      if(!term&&group!==-1&&(group===9?!liked:item.group!==group))return false
      return (item.name+item.detail+item.tags+item.id).toLowerCase().includes(term)
    })
    const grid=q('.library-grid')
    grid.innerHTML=match.map(x=>{
      const liked=this.g.state.favorites.includes(x.id)
      const label=liked?'取消收藏':'收藏'
      const favorite=this.adding?'':`<button class="tile-favorite ${liked?'liked':''}" data-favorite="${x.id}" aria-label="${label}${x.name}" aria-pressed="${liked}" title="${label}">${icon('Heart',14)}</button>`
      return `<div class="lib-entry">${card(x,undefined,this.g.state.selection===x.id)}${favorite}</div>`
    }).join('')||
      `<p class="empty">${term?'没有找到匹配的烟花，试试“爱心”或“礼花弹”。':'还没有收藏。在详情旁点一下爱心即可收藏。'}</p>`
    grid.scrollTop=0
    text('.counter',this.adding?'已选 '+this.draft.list.length+'/48':match.length+' 款')
    if(!this.current||!match.includes(this.current))this.current=match[0]
    this.updatePreview()
  }
  private preview=(e:Event)=>{
    if(this.panel!=='library')return
    const b=contains(e).closest<HTMLElement>('[data-effect]')
    if(!b)return
    const item=lookup.get(b.dataset.effect!)
    if(item&&item!==this.current){this.current=item;this.updatePreview()}
  }
  private updatePreview(){
    const el=q('#libPreview'),x=this.current
    el.innerHTML=x?`${thumb(x.id)}<div><b>${x.name}</b><span>${this.adding?'点击加入编排 · ':''}${x.detail}</span></div>`:''
    if(!this.adding){
      const b=q<HTMLButtonElement>('.fav')
      b.disabled=!x
      const liked=x&&this.g.state.favorites.includes(x.id)
      b.classList.toggle('on',!!liked);b.title=liked?'取消收藏':'收藏当前烟花';b.setAttribute('aria-label',b.title)
    }
  }
  private favorite(){
    const x=this.current
    if(!x)return
    const favorites=this.g.state.favorites
    this.g.update('favorites',favorites.includes(x.id)?favorites.filter(id=>id!==x.id):[...favorites,x.id])
    const top=q('.library-grid').scrollTop
    this.list()
    q('.library-grid').scrollTop=top;this.tray()
  }
  private progress(e:HTMLInputElement){
    e.style.setProperty('--v',(e.valueAsNumber-Number(e.min))*100/(Number(e.max)-Number(e.min))+'%')
  }
  private manualTime(t:number){
    const g=this.g
    g.state.mode='manual'
    g.update('time',t)
    this.setChoice('mode','manual')
    text('#timeNote','可拖动时间轴，或直接编辑上方时分。')
  }
  private handleRange=(e:Event)=>{
    const input=contains(e) as HTMLInputElement
    if(input.id==='wish'){this.draft.wish=input.value;return}
    if(input.type==='search'){this.list();return}
    const n=input.dataset.range as 'time'|'size'|'wind'|'volume'|'gap'|'water'|'bloom'|undefined
    if(!n||!Number.isFinite(input.valueAsNumber))return
    const value=input.valueAsNumber
    this.progress(input)
    if(n==='time'){this.manualTime(value);q<HTMLInputElement>('.digital input').value=clock(value);return}
    if(n==='gap')this.draft.gap=value
    else {
      this.g.update(n,value)
      if(n==='volume'&&value>0&&!this.g.sound.enabled)void this.g.toggleSound()
    }
    text(`[data-output="${n}"]`,n==='wind'?windLabel(value):n==='gap'?value.toFixed(1)+' 秒':percent(value))
  }
  private handleChange=(e:Event)=>{
    const input=contains(e) as HTMLInputElement
    if(input.type==='time'){
      if(input.value){
        const [h,m]=input.value.split(':').map(Number)
        if(Number.isFinite(h+m))this.manualTime(h*60+m)
      }
      input.value=clock(this.g.state.time)
    }
    if(input.type==='datetime-local')this.date=input.value
  }
  private setChoice(key:string,v:string){
    for(const b of all(`[data-choose="${key}"]`)){
      const on=b.dataset.value===v;b.classList.toggle('on',on);b.setAttribute('aria-pressed',String(on))
    }
  }
  private choice(k:string,val:string){
    const v=Number(val)
    if(k==='duration'){this.draft.duration=v;this.setChoice(k,val)}
    if(k==='schedule'){
      this.scheduled=v===-1
      this.draft.delay=this.scheduled?0:v
      this.open('show',true)
    }
    if(k==='mode'){
      if(val==='local')this.g.state.time=localMinute()
      this.g.update('mode',val as 'manual'|'local'|'cycle')
      this.open('time')
    }
    if(k==='hue'){this.g.update('hue',val as Game['state']['hue']);this.setChoice(k,val)}
    if(k==='count'||k==='density'||k==='speed'||k==='res'){
      if(k==='res'&&this.g.recordingNow){this.toast('请先结束录制再切换画质');return}
      this.g.update(k,v)
      this.setChoice(k,val)
    }
  }
  private async fullscreen(){
    try{
      if(document.fullscreenElement)await document.exitFullscreen()
      else await document.documentElement.requestFullscreen()
    }catch{this.toast('此浏览器未允许全屏，可使用 F11')}
  }
  private act(key:string){
    const g=this.g
    switch(key){
      case 'library':case 'scene':case 'time':case 'show':case 'settings':case 'help':return this.open(key)
      case 'fire':return g.fire()
      case 'prev':return this.move(-1)
      case 'next':return this.move(1)
      case 'photo':return void g.photograph()
      case 'sound':return void g.toggleSound()
      case 'hide':return this.hide()
      case 'full':return void this.fullscreen()
      case 'toggle':return g.toggleShow()
      case 'close':case 'returnShow':return this.close()
      case 'stop':g.stopShow();this.close();return
      case 'record':if(this.panel)this.close();return void g.record()
      case 'resetView':g.resetView();if(this.panel)this.close();return
      case 'defaults':g.resetAppearance();this.open('settings');return
      case 'pause':if(this.panel)this.close();return g.pause()
      case 'clear':g.stopShow(true);if(this.panel)this.close();this.toast('已清空烟花');return
      case 'favorite':return this.favorite()
      case 'editList':this.adding=true;this.group=-1;this.current=undefined;return this.open('library',true)
      case 'wish':
        this.draft.wish='新年快乐';q<HTMLInputElement>('#wish').value=this.draft.wish;return
      case 'newYear':
        this.date=localDateTime(nextNewYear());q<HTMLInputElement>('.date-entry input').value=this.date
        if(!this.draft.wish)this.act('wish')
        return
      case 'start':{
        if(this.draft.program==='custom'&&!this.draft.list.length){this.toast('请先添加至少一款烟花');return}
        const t=this.scheduled?new Date(this.date).getTime():0
        if(this.scheduled&&(!Number.isFinite(t)||t<=Date.now())){this.toast('请选择未来的日期和时间');return}
        const year=this.scheduled&&this.date.endsWith('-01-01T00:00')
        this.draft.wish=sanitizeWish(this.draft.wish||'')
        g.play(this.draft,t,year);this.close();return
      }
    }
  }
  private handleClick=(e:Event)=>{
    const b=contains(e).closest<HTMLButtonElement>('button')
    if(!b||b.disabled)return
    const d=b.dataset,g=this.g
    if(d.act){this.act(d.act);return}
    if(d.favorite){this.current=lookup.get(d.favorite);this.favorite();return}
    if(d.effect){
      if(this.adding){
        if(this.draft.list.length>=48){this.toast('最多可编排 48 项');return}
        this.draft.list.push(d.effect);text('.counter','已选 '+this.draft.list.length+'/48')
        b.animate([{transform:'scale(.92)'},{transform:'scale(1)'}],{duration:160})
        text('#libPreview span','已加入第 '+this.draft.list.length+' 项，点击可再次添加。')
        return
      }
      if(this.panel)this.close()
      g.choose(d.effect)
    }
    if(d.scene!==undefined){g.changeScene(Number(d.scene));this.close()}
    if(d.minute!==undefined)this.manualTime(Number(d.minute))
    if(d.group!==undefined){
      this.group=Number(d.group);q<HTMLInputElement>('.search input').value=''
      for(const item of all('[data-group]')){
        item.classList.toggle('on',item===b);item.setAttribute('aria-pressed',String(item===b))
      }
      this.list()
    }
    if(d.choose)this.choice(d.choose,d.value!)
    if(d.program){this.draft.program=d.program;this.open('show',true)}
    if(d.remove!==undefined){this.draft.list.splice(Number(d.remove),1);this.open('show',true)}
    if(d.toggle){
      if(d.toggle==='sound'){void g.toggleSound();return}
      const v=d.toggle as 'decor'|'smoke'|'flashes'|'hints'|'adaptive'
      g.update(v,!g.state[v]);b.setAttribute('aria-checked',String(g.state[v]))
    }
  }
  private handleKey=(e:KeyboardEvent)=>{
    if(e.ctrlKey||e.metaKey||e.altKey||e.isComposing)return
    if(e.key==='Tab')this.tabbing=true
    if(e.key==='Escape'){
      if(this.panel)this.close()
      else if(this.g.hidden)this.hide(false)
      return
    }
    if(this.panel){
      if(e.key==='Tab'){
        const controls=all<HTMLElement>('.panel button:not(:disabled),.panel input').filter(x=>x.offsetWidth)
        if(e.shiftKey&&(document.activeElement===controls[0]||document.activeElement===q('.panel'))){
          controls.at(-1)?.focus();e.preventDefault()
        }else if(!e.shiftKey&&document.activeElement===controls.at(-1)){controls[0]?.focus();e.preventDefault()}
      }
      return
    }
    if(e.repeat&&e.key!==' ')return
    if(e.key===' '&&this.tabbing&&document.activeElement?.matches('button:focus-visible'))return
    const k=e.key.toLowerCase()
    if(/^[1-7]$/.test(k)){
      const item=this.recent[Number(k)-1]
      if(item)this.g.choose(item.id)
    }
    const map:Record<string,string>={' ':'fire',m:'sound',c:'photo',r:'resetView',p:'pause',f:'full',h:'hide',b:'library',t:'show',arrowleft:'prev',arrowright:'next',backspace:'clear','?':'help'}
    if(map[k]){
      e.preventDefault()
      if(k===' '){
        if(performance.now()-this.lastAction<211)return
        this.lastAction=performance.now()
      }
      this.act(map[k])
    }
  }
}
