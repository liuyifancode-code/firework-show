import {catalog,lookup,colors,scenes,categories,type Effect} from '../catalog'
import type { Game } from '../game'
import {clock,type Panel} from '../state'
import {programs,type ShowConfig} from '../engine/show'
import {brandGlyph,igniteIcon,icon,type Icon} from './icons'

export function q<T extends Element=HTMLElement>(selector:string,root:ParentNode=document):T{
  const element=root.querySelector<T>(selector)
  if(!element)throw new Error('找不到游戏界面元素 '+selector)
  return element
}
export const all=<T extends Element=HTMLElement>(s:string,root:ParentNode=document)=>Array.from(root.querySelectorAll<T>(s))
export function timeIcon(m:number):Icon{return m<314||m>=1170?'Moon':m<440?'Sunrise':m>=1030?'Sunset':'Sun'}
export function symbol(key:string,img:Icon,title:string,cls=''){
  return `<button type="button" data-act="${key}" class="glyph ${cls}" aria-label="${title}" title="${title}">${icon(img,20)}</button>`
}
export function thumb(id:string) {
  const i=catalog.findIndex(o=>o.id===id)
  return `<i class="thumb" aria-hidden="true" style="background-position:${(i%8)*100/7}% ${Math.floor(i/8)*20}%"></i>`
}
export function card(x:Effect,i?:number,marked=false,favorite=false){
  return `<button class="tile ${marked?'on':''}" type="button" data-effect="${x.id}" aria-label="${x.name}${i===undefined?'':'，快捷键 '+(i+1)}" title="${x.name} · ${x.detail}" aria-pressed="${marked}">
    ${thumb(x.id)}
    ${i===undefined?'':`<kbd>${i+1}</kbd>`}
    ${favorite?icon('Heart',13):''}
    <span>${x.name}</span>
  </button>`
}
export function hud(){
  return `<div class="shade" aria-hidden="true"></div>
  <header>
    <button class="identity" data-act="help" title="操作说明" aria-label="花火人间，查看操作说明">
      ${brandGlyph()}<span class="brand">花火人间</span><span class="seal">贺<br>岁</span>
    </button>
    <div class="environment glass">
      <button data-act="scene" aria-label="选择场景" title="选择场景">${icon('MapPin',18)}<b id="sceneName"></b>${icon('ChevronDown',15)}</button>
      <i></i>
      <button data-act="time" aria-label="设置时间" title="设置时间"><span id="timeIcon"></span><b id="clock"></b>${icon('ChevronDown',15)}</button>
    </div>
    <nav class="tools" aria-label="游戏工具">
      ${symbol('sound','VolumeX','开启音效 (M)','glass')}
      ${symbol('photo','Camera','拍照 (C)','glass')}
      ${symbol('hide','EyeOff','隐藏界面 (H)','glass hide-tool')}
      ${symbol('full','Maximize','全屏 (F)','glass full-tool')}
      ${symbol('settings','Settings','设置','glass')}
    </nav>
  </header>
  <div class="playheads">
    <button data-act="record" class="recording glass" hidden><i></i><span>00:00</span> 结束录制</button>
    <button data-act="pause" class="frozen glass" hidden>${icon('Play',15)} 已暂停 · 继续</button>
    <button data-act="show" class="deadline glass" hidden></button>
  </div>
  <div id="changedView">${symbol('resetView','Focus','重置视角 (R)','glass')}</div>
  <footer>
    <div class="console">
      <div class="library-stack">
        <button class="glass toggle-library" data-act="library">${icon('LayoutGrid',18)} 烟花库 ${icon('ChevronRight',14)}</button>
        <div class="glass show-group">
          <button data-act="toggle" id="toggleShow" aria-label="停止自动燃放" title="停止自动燃放">${icon('Pause',15)}</button>
          <button data-act="show" title="选择节目、编排烟花和定时">烟花秀 ${icon('ChevronRight',14)}</button>
        </div>
      </div>
      <div class="carousel">
        ${symbol('prev','ChevronLeft','上一组烟花','arrow')}
        <div id="hotbar" role="group" aria-label="烟花快捷栏"></div>
        ${symbol('next','ChevronRight','下一组烟花','arrow')}
      </div>
      <div class="ignite-wrap">
        <button data-act="fire" id="ignite" aria-label="燃放烟花" title="燃放烟花 (空格)">${igniteIcon}<strong>燃放</strong></button>
      </div>
    </div>
    <div id="hints"><span>${icon('MousePointer2',14)} 点击天空燃放</span><i></i><span>${icon('Move',14)} 拖动视角</span><i></i><span>${icon('Mouse',14)} 滚轮缩放</span><i></i><span><kbd>空格</kbd> 燃放</span><i></i><span><kbd>H</kbd> 纯享模式</span></div>
    <div id="touchHints">轻触天空燃放　·　滑动转动视角　·　双指缩放</div>
    <button data-act="help" id="help" title="操作说明" aria-label="操作说明">${icon('CircleHelp',18)}</button>
  </footer>`
}
const panelNames:Record<Panel,string>={scene:'选择场景',time:'场景时间',library:'烟花库',settings:'设置',show:'烟花秀',help:'操作说明',lens:'相机'}
export function shell(p:Panel,content:string,extra=''){
  return `<section class="panel p-${p}" role="dialog" aria-modal="true" aria-labelledby="panelTitle" tabindex="-1">
    <div class="panel-head"><h2 id="panelTitle">${panelNames[p]}</h2>${extra}${symbol('close','X','关闭','close')}</div>
    ${content}
  </section>`
}
function row(label:string,control:string,sub=''){
  return `<div class="row"><div class="row-title">${label}${sub?`<small>${sub}</small>`:''}</div>${control}</div>`
}
export function pillSet(name:string,labels:(number|string)[][],on:string|number,cls=''){
  return `<div class="seg ${cls}">${labels.map(([v,label])=>`<button type="button" data-choose="${name}" data-value="${v}" aria-pressed="${v===on}" class="${v===on?'on':''}">${label}</button>`).join('')}</div>`
}
function toggle(label:string,key:string,state:boolean,sub=''){
  return row(label,`<button type="button" class="switch" data-toggle="${key}" role="switch" aria-label="${label}" aria-checked="${state}"><i></i></button>`,sub)
}
function slider(name:string,label:string,lo:number,hi:number,step:number,value:number,display:string){
  return `<div class="slider"><label for="in-${name}">${label}</label><output for="in-${name}" data-output="${name}">${display}</output><input id="in-${name}" data-range="${name}" type="range" min="${lo}" max="${hi}" value="${value}" step="${step}" style="--v:${(value-lo)*100/(hi-lo)}%"></div>`
}
export function scenePanel(g:Game){
  return shell('scene',`<div class="scene-list">${scenes.map(({id,name,desc})=>`<button type="button" data-scene="${id}" class="scene-card ${id===g.state.scene?'on':''}" aria-pressed="${g.state.scene===id}">
    <i style="background-position:50% ${id*100/3}%"></i><strong>${name}</strong><small>${desc}</small>${g.state.scene===id?icon('Check',17):''}
  </button>`).join('')}</div>`)
}
export function timePanel(g:Game){
  const s=g.state,t=Math.floor(s.time)
  return shell('time',`<div class="time-body">
    <div class="digital">${icon(timeIcon(t),30)}<input type="time" aria-label="时分" value="${clock(t)}"></div>
    ${slider('time','一天中的时间',0,1439,1,t,clock(t))}
    <div class="times">${[['黎明',353,'Sunrise'],['白天',720,'Sun'],['黄昏',1103,'Sunset'],['夜晚',1260,'Moon']].map(([text,t,img])=>`<button data-minute="${t}" class="${Number(t)===s.time?'on':''}">${icon(img as Icon,19)} ${text}</button>`).join('')}</div>
    ${pillSet('mode',[['manual','固定时间'],['local','本机时间'],['cycle','昼夜循环']],s.mode,'wide')}
    <p id="timeNote">${s.mode==='cycle'?'两分钟走完一个昼夜，受播放速度影响。':s.mode==='local'?'场景光照跟随这台设备的本地时间。':'可拖动时间轴，或直接编辑上方时分。'}</p>
    <button class="link-btn" data-act="show">${icon('Timer',17)} 设置表演时长与倒计时 ${icon('ChevronRight',15)}</button>
  </div>`)
}
export function libraryShell(g:Game,group:number,adding=false){
  const tabs=[['全部',-1],...categories.map((n,i)=>[n,i]),['收藏',9]]
  return shell('library',`
    <div class="tabs">${tabs.map(([name,value])=>`<button data-group="${value}" aria-pressed="${value===group}" class="${value===group?'on':''}">${value===9?icon('Heart',14):''}${name}</button>`).join('')}</div>
    <div class="library-grid scroll"></div>
    <div class="lib-summary"><div id="libPreview"></div>${adding?'<button class="primary" data-act="returnShow">完成选择</button>':symbol('favorite','Heart','收藏当前烟花','fav')}</div>`,
    `<span class="counter">${catalog.length} 款</span><label class="search">${icon('Search',16)}<input type="search" placeholder="搜索烟花" aria-label="搜索烟花" maxlength="45"></label>`)
}
export const percent=(v:number)=>Math.round(v*100)+'%'
export const windLabel=(v:number)=>v===0?'无风':(v>0?'向右 ':'向左 ')+Math.abs(v).toFixed(1)+' m/s'
export function settings(g:Game){
  const s=g.state
  return shell('settings',`<div class="scroll settings-body">
    <h3>燃放偏好</h3>
    <div class="swatches" role="group" aria-label="烟花颜色">${colors.map(([i,n,c])=>`<button data-choose="hue" data-value="${i}" class="${i===s.hue?'on':''}" style="--dot:${c||'conic-gradient(#ff5757,#ffdd71,#69fab4,#61bbff,#ba77ff,#ff5757)'}" title="${n}" aria-label="${n}" aria-pressed="${i===s.hue}">${i==='auto'?'原色':''}</button>`).join('')}</div>
    ${slider('size','绽放大小',.6,1.45,.05,s.size,percent(s.size))}
    ${row('同时燃放',pillSet('count',[[1,'1 发'],[3,'3 发'],[5,'5 发']],s.count),'手动燃放时生效')}
    ${slider('wind','风力与方向',-6,6,.2,s.wind,windLabel(s.wind))}
    ${row('播放速度',pillSet('speed',[[.5,'0.5×'],[.75,'0.75×'],[1,'1×']],s.speed))}
    <h3>画面与声音</h3>
    ${row('渲染画质',pillSet('res',[[2560,'2K'],[3840,'4K']],g.resolution),'<span id="resolution">'+g.ren.width+' × '+g.ren.height+'</span>')}
    ${row('火星密度',pillSet('density',[[.65,'精简'],[1,'标准'],[1.25,'丰富']],s.density))}
    ${slider('bloom','辉光强度',.4,1.5,.05,s.bloom,percent(s.bloom))}
    ${slider('water','水面波动',0,1.6,.1,s.water,percent(s.water))}
    ${slider('volume','音效音量',0,1,.05,s.volume,percent(s.volume))}
    ${toggle('自动稳帧','adaptive',s.adaptive,'持续低帧时从 4K 临时切到 2K')}
    ${toggle('音效','sound',g.sound.enabled)}
    ${toggle('烟雾','smoke',s.smoke,'保留日景彩烟')}
    ${toggle('环境动效','decor',s.decor,'祈愿灯、极光和飘雪')}
    ${toggle('爆闪','flashes',s.flashes,'关闭可减弱瞬间亮光')}
    ${toggle('操作提示','hints',s.hints)}
    <h3>拍摄与控制</h3>
    <div class="settings-grid">
      <button data-act="record">${icon('Video',17)} ${g.recordingNow?'结束录制':'录制视频'}</button>
      <button data-act="hide">${icon('EyeOff',17)} 纯享模式</button>
      <button data-act="pause">${icon(g.paused?'Play':'Pause',17)} ${g.paused?'继续播放':'暂停画面'}</button>
      <button data-act="clear">${icon('Trash2',17)} 清空烟花</button>
      <button data-act="resetView">${icon('Focus',17)} 重置视角</button>
      <button data-act="help">${icon('CircleHelp',17)} 操作说明</button>
    </div><p>录制最长 2 分钟，切到后台会结束录制。想保留声音，请先开启音效。</p>
    <button class="link-btn" data-act="defaults">${icon('RotateCcw',15)} 恢复燃放与画面默认设置</button>
    </div>`)
}
export function showPanel(g:Game,opt:ShowConfig,scheduled:boolean,datetime:string){
  const manual=opt.program==='custom',active=g.active
  return shell('show',`<div class="show-body scroll">
    <div class="programs">${programs.map((p,i)=>`<button data-program="${p.id}" aria-pressed="${p.id===opt.program}" class="program ${p.id===opt.program?'on':''}">${i===4?icon('Plus',26):thumb(['thousand','titan','jelly','heart'][i])}<span>${p.name}</span></button>`).join('')}</div>
    <p id="programDesc">${programs.find(p=>p.id===opt.program)?.desc}</p>
    ${manual?`<div class="sequence-heading"><b>燃放顺序 · ${opt.list.length}/48</b><button class="text" data-act="editList">${icon('Plus',16)} 添加烟花</button></div>
    <div class="sequence">${opt.list.map((id,i)=>`<button data-remove="${i}" title="移除${lookup.get(id)!.name}" aria-label="移除第 ${i+1} 项 ${lookup.get(id)!.name}">${thumb(id)}${lookup.get(id)!.name}${icon('X',13)}</button>`).join('')||'<p>点击上方“添加烟花”，按顺序选取喜欢的花型。</p>'}</div>
    ${slider('gap','发射间隔',.6,12,.1,opt.gap,opt.gap.toFixed(1)+' 秒')}`:''}
    <div class="schedule">
    ${row('开场祝福','<div class="wish-entry"><input id="wish" aria-label="祝福烟花文字" maxlength="8" placeholder="输入 1–8 个字，可留空"><button class="text" data-act="wish">新年快乐</button></div>')}
    ${row('开场方式',pillSet('schedule',[[0,'立即'],[3,'3 秒'],[10,'10 秒'],[-1,'定时']],scheduled?-1:opt.delay))}
    ${scheduled?`<div class="date-entry"><input aria-label="开始日期与时间" type="datetime-local" value="${datetime}"><button class="text" data-act="newYear">跨年零点</button></div>
      <p>按本机时间开始。请保持游戏在前台，避免设备休眠。</p>`:''}
    ${row('表演时长',pillSet('duration',[[30,'30 秒'],[60,'1 分钟'],[180,'3 分钟'],[0,'循环']],opt.duration))}
    <p>时长按播放进度计算。结束时停止发射，让余焰自然消散。</p>
    </div>
    </div>
    <div class="show-actions">${active?'<button class="secondary" data-act="stop">停止本场</button>':''}<button class="primary" data-act="start">${icon(scheduled?'CalendarClock':'Play',17)} ${scheduled?'预约开场':active?'重新开始':'开始表演'}</button></div>`)
}
export function helpPanel(){
  const keys=[['点击天空','在该位置燃放'],['拖动 / 双指缩放','转动或拉近视角'],['滚轮','拉近或拉远'],['空格','燃放已选烟花'],['数字 1–7','选择并试放'],['← / →','切换一组烟花'],['B / T','烟花库 / 烟花秀'],['M / C','音效 / 保存照片'],['P / H','暂停 / 纯享模式'],['F / R','全屏 / 重置视角'],['退格键','清空烟花并停止表演'],['Esc','返回或显示界面']]
  return shell('help',`<div class="help-body scroll">
    <p>点选烟花会试放一发并停止自动表演。想再放一次，可以点天空或按空格。选择仙女棒后移动指针，就能在空中写字。</p>
    <div class="keys">${keys.map(([k,v])=>`<div><kbd>${k}</kbd><span>${v}</span></div>`).join('')}</div>
    <p>左下角的烟花秀可编排节目、输入开场祝福、设置倒计时，或预约跨年零点。燃放大小、颜色和风力在设置里调整。</p>
    <p class="notice">画面含快速闪光。如对闪光敏感，可在设置中关闭爆闪。这里的效果仅用于游戏观赏。</p>
    <button class="link-btn" data-act="settings">${icon('Settings',16)} 打开设置 ${icon('ChevronRight',14)}</button>
  </div>`)
}
