import {Game} from './game'

async function boot(){
  const canvas=document.querySelector('canvas')!
  let game:Game|undefined
  try{
    game=new Game(canvas)
    await game.init()
    if(location.hash==='#qa')Object.defineProperty(window,'__huahuo',{value:game})
  }catch(err){
    game?.dispose()
    console.error(err)
    const splash=document.getElementById('splash')!
    splash.className='error'
    splash.replaceChildren()
    const title=document.createElement('strong')
    title.textContent='暂时无法启动三维场景'
    const detail=document.createElement('p')
    detail.textContent=err instanceof Error?err.message:'请使用支持 WebGL 2 的新版浏览器。'
    const button=document.createElement('button')
    button.textContent='重新打开';button.className='primary';button.onclick=()=>location.reload()
    const advice=document.createElement('p')
    advice.textContent='关闭占用显存的程序，确认系统已启用图形加速并更新显卡驱动。Windows 用户可直接打开花火人间.exe。'
    splash.append(title,detail,advice,button)
  }
}
void boot()
