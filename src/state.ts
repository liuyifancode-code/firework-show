import {lookup, colors, type Hue} from './catalog'
import type {ShowConfig} from './engine/show'
import { programs } from './engine/show'
import {clamp} from './engine/math'
import {sanitizeWish} from './engine/greeting'
export type Panel='library'|'scene'|'time'|'settings'|'show'|'help'|'lens'
export type ClockMode='manual'|'local'|'cycle'
export const pad=(n:number)=>String(n).padStart(2,'0')
export const clock=(minutes:number)=>pad(Math.floor(minutes/60)%24)+':'+pad(Math.floor(minutes%60))
export function lengthText(s:number){
  return (s>=3600?pad(Math.floor(s/3600))+':':'')+pad(Math.floor(s/60)%60)+':'+pad(s%60)
}
export const localMinute=()=>{const d=new Date();return d.getHours()*60+d.getMinutes()}
export function localDateTime(d:Date){
  return [d.getFullYear(),pad(d.getMonth()+1),pad(d.getDate())].join('-')+'T'+[pad(d.getHours()),pad(d.getMinutes())].join(':')
}
export const initialShow:ShowConfig={program:'wander',delay:0,duration:0,gap:2.5,list:['chrys','peony','thousand','titan','heart']}
export interface Settings {
  scene:number;time:number;res:number;hue:Hue;size:number;count:number
  volume:number;mode:ClockMode;wind:number;smoke:boolean;decor:boolean
  flashes:boolean;adaptive:boolean;density:number;water:number;bloom:number;speed:number
  show:ShowConfig;favorites:string[]; hints:boolean;selection:string
}
export function defaults():Settings {
  return {scene:0,time:1260,res:2560,hue:'auto',size:1,count:1,volume:.55,mode:'manual',wind:.8,smoke:true,
    decor:true,flashes:true,adaptive:true,density:1,water:1,bloom:1,speed:1,show:{...initialShow,list:[...initialShow.list]},favorites:[],hints:true,selection:'chrys'}
}
export const storageKey='huahuo.settings.v1'
export function readState():Settings{
  const a=defaults()
  try{
    const d=JSON.parse(localStorage.getItem(storageKey)||'{}')
    for(const k of ['smoke','decor','flashes','hints','adaptive'] as const)if(typeof d[k]==='boolean')a[k]=d[k]
    for(const [k,lo,hi] of [['time',0,1439],['size',.6,1.45],['volume',0,1],['wind',-6,6],['water',0,1.6],['bloom',.4,1.54]] as const)if(Number.isFinite(d[k]))a[k]=clamp(d[k],lo,hi)
    for(const [k,vs] of Object.entries({res:[2560,3840],scene:[0,1,2,3],hue:colors.map(c=>c[0]),mode:['manual','local','cycle'],count:[1,3,5],speed:[.5,.75,1],density:[.65,1,1.25]})){
      if((vs as unknown[]).includes(d[k]))Object.assign(a,{[k]:d[k]})
    }
    if(lookup.has(d.selection))a.selection=d.selection
    if(Array.isArray(d.favorites))a.favorites=d.favorites.filter((i:string)=>lookup.has(i))
    if(d.show&&Array.isArray(d.show.list)){
      const list=d.show.list.filter((i:string)=>lookup.has(i)).slice(0,48)
      if(list.length)a.show.list=list
      if(programs.some(p=>p.id===d.show.program))a.show.program=d.show.program
      if(Number.isFinite(d.show.gap))a.show.gap=clamp(d.show.gap,.6,12)
      if(Number.isInteger(d.show.duration))a.show.duration=clamp(d.show.duration,0,3600)
      if(Number.isInteger(d.show.delay))a.show.delay=clamp(d.show.delay,0,120)
      if(typeof d.show.wish==='string')a.show.wish=sanitizeWish(d.show.wish)
    }
  }catch{/* File URLs can have restricted storage. Current session remains usable. */}
  return a
}
export function storeState(s:Settings){
  try{localStorage.setItem(storageKey,JSON.stringify(s));return true}catch{return false}
}
