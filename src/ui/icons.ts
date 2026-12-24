import {
  MapPin, ChevronDown, ChevronRight, ChevronLeft, ChevronsUpDown, Moon, Sun, Sunrise,
  Sunset, X, Check, Play, Pause, Camera, Video, Volume2, VolumeX, Maximize, Minimize,
  Settings, SlidersHorizontal, Search, LayoutGrid, Radio, ListMusic, Mouse, MousePointer2,
  Move, RotateCcw, EyeOff, Eye, Trash2, Clock3, CalendarClock, Wind, Keyboard, Square,
  Plus, Minus, RefreshCw, Timer, Heart, ArrowLeft, ArrowRight, CircleHelp, Info,
  ChevronUp, CirclePlay, CirclePause, Clapperboard, Aperture, Sparkles, GalleryVerticalEnd,
  Images, ArrowUpFromLine, Film, Focus, MoveHorizontal
} from 'lucide'
const shapes={MapPin, ChevronDown, ChevronRight, ChevronLeft, ChevronsUpDown, Moon, Sun, Sunrise, Sunset, X, Check, Play,
  Pause, Camera, Video, Volume2, VolumeX, Maximize, Minimize, Settings, SlidersHorizontal, Search, LayoutGrid, Radio,
  ListMusic, Mouse, MousePointer2, Move, RotateCcw, EyeOff, Eye, Trash2, Clock3, CalendarClock, Wind,
  Keyboard, Square, Plus, Minus, RefreshCw, Timer, Heart, ArrowLeft, ArrowRight, CircleHelp, Info, ChevronUp,
  CirclePlay, CirclePause, Clapperboard, Aperture, Sparkles, GalleryVerticalEnd, Images, ArrowUpFromLine, Film, Focus, MoveHorizontal }
export type Icon=keyof typeof shapes
export function icon(name:Icon,size=20,stroke=1.72){
  return `<svg width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="${stroke}" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${shapes[name].map(([tag,attrs])=>`<${tag} ${Object.entries(attrs).map(([k,v])=>`${k}="${v}"`).join(' ')}/>`).join('')}</svg>`
}
export function brandGlyph(){
  const rays=Array.from({length:16},(_,i)=>{
    const long=i%2===0, angle=i*22.5
    return `<g transform="rotate(${angle} 32 32)">
      <path d="M32 27 Q31 ${long?17:20} 32 ${long?8:14}" stroke="url(#brandGold)" stroke-width="${long?1.92:1.36}" stroke-linecap="round" fill="none"/>
      <circle cx="32" cy="${long?3.9:10.3}" r="${long?1.86:1.26}" fill="currentColor"/>
      ${long?'<circle cx="36.8" cy="15.2" r=".95" fill="currentColor"/>':''}</g>`
  }).join('')
  return `<svg class="brandGlyph" viewBox="0 0 64 64" aria-hidden="true"><defs><linearGradient id="brandGold" x2="0" y2="1"><stop stop-color="#ffbd5a"/><stop offset="1" stop-color="#ffedbf"/></linearGradient></defs>${rays}<path d="M32 24L34 30L40 32L34 34L32 40L30 34L24 32L30 30Z" fill="#fff4d3"/></svg>`
}
export const igniteIcon=`<svg width="35" height="35" viewBox="0 0 40 40" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
<g transform="rotate(36 20 20)">
<path d="M14.7 13h10.6v11H14.7zM12 13h16l-8-9-8 9Z" fill="currentColor" fill-opacity=".09"/>
<path d="M15 18l7-5M15 23l10-7M20 24l5-4M20 25v11M14.8 27v4m10.4-4v6"/>
</g><path d="M8 4v7m-3.5-3.5h7M30 27v5m-2.5-2.5h5"/></svg>`
