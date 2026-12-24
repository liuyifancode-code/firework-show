from __future__ import annotations
from pathlib import Path
import json, sys, time, subprocess, shutil
from check_clip import inspect_clip
from playwright.sync_api import sync_playwright, expect, TimeoutError as PlaywrightTimeoutError

ROOT = Path(__file__).resolve().parents[1]
HTML = (Path(sys.argv[1]) if len(sys.argv)>1 else ROOT / '花火人间.html').resolve().as_uri() + '#qa'
OUT = Path(sys.argv[2]) if len(sys.argv)>2 else ROOT / '.work' / 'qa' / 'acceptance'
OUT.mkdir(parents=True, exist_ok=True)
ARGS = ['--enable-gpu','--use-angle=d3d11','--ignore-gpu-blocklist','--disable-background-timer-throttling']

class Check:
    def __init__(self): self.items=[]; self.errors=[]
    def ok(self, name, value=True, detail=''):
        self.items.append({'name':name,'ok':bool(value),'detail':detail})
        if not value: self.errors.append(name)
    def require(self, name, value, detail=''):
        self.ok(name,value,detail)
        if not value: raise AssertionError(f'{name}: {detail}')


def open_page(browser, width=1280, height=720, touch=False):
    page = browser.new_page(viewport={'width':width,'height':height}, has_touch=touch, accept_downloads=True)
    console_errors=[]; page_errors=[]
    page.on('console', lambda m: console_errors.append(f'{m.type}: {m.text}') if m.type in ('error','warning') else None)
    page.on('pageerror', lambda e: page_errors.append(str(e)))
    page.goto(HTML, wait_until='load', timeout=30000)
    page.wait_for_function("window.__huahuo && document.querySelector('canvas[data-ready=true]')", timeout=30000)
    page.wait_for_timeout(300)
    return page, console_errors, page_errors


def panel(page, act):
    page.locator(f'#hud [data-act="{act}"]:visible').first.click()
    page.locator('.panel').wait_for(state='visible', timeout=4000)


def close(page):
    page.keyboard.press('Escape')
    page.wait_for_timeout(80)


def main():
    c=Check(); result={'url':HTML,'browsers':{},'checks':c.items}
    with sync_playwright() as p:
      channels=[]
      for ch in ('chrome','msedge'):
        try:
          b=p.chromium.launch(headless=True, channel=ch, args=ARGS)
          channels.append((ch,b))
        except Exception as e:
          c.ok(f'{ch} 可启动', False, str(e))
      if not channels:
        raise RuntimeError('没有可用的 Chromium 浏览器')
      for ch,b in channels:
        page,console_errors,page_errors=open_page(b)
        brow={'viewport':[1280,720],'errors':console_errors,'pageerrors':page_errors}
        try:
          dim=page.evaluate("()=>({canvas:[document.querySelector('canvas').width,document.querySelector('canvas').height],ren:[__huahuo.ren.width,__huahuo.ren.height],scene:__huahuo.state.scene,time:__huahuo.state.time,selection:__huahuo.state.selection})")
          c.require(f'{ch} 初始画布达到2K', dim['ren']==[2560,1440], json.dumps(dim,ensure_ascii=False))
          c.require(f'{ch} 初始画布可渲染', dim['canvas'][0]>=2560 and dim['canvas'][1]>=1440, json.dumps(dim,ensure_ascii=False))

          # 场景切换
          panel(page,'scene')
          scenes=page.locator('.scene-card')
          c.require(f'{ch} 四个场景均可见', scenes.count()==4, str(scenes.count()))
          for i in range(4):
            scenes.nth(i).click(); page.wait_for_timeout(100)
            c.require(f'{ch} 场景{i+1}可选', page.evaluate('()=>__huahuo.state.scene')==i, str(i))
            if i<3: panel(page,'scene'); scenes=page.locator('.scene-card')
          close(page)

          # 时间和昼夜
          panel(page,'time')
          page.locator('[data-minute="720"]').click()
          c.require(f'{ch} 时间可设为白天', page.evaluate('()=>__huahuo.state.time')==720, str(page.evaluate('()=>__huahuo.state.time')))
          page.locator('input[type="range"][data-range="time"]').fill('1260')
          c.require(f'{ch} 时间轴可设为夜晚', page.evaluate('()=>__huahuo.state.time')==1260, str(page.evaluate('()=>__huahuo.state.time')))
          close(page)

          # 烟花库搜索、选择、收藏
          panel(page,'library')
          search=page.locator('.search input')
          search.fill('水母'); page.wait_for_timeout(100)
          matches=page.locator('.lib-entry')
          c.require(f'{ch} 烟花库搜索水母', matches.count()>=1, str(matches.count()))
          matches.first.locator('[data-favorite]').click()
          c.require(f'{ch} 烟花可收藏', page.evaluate('()=>__huahuo.state.favorites.length')>=1, str(page.evaluate('()=>__huahuo.state.favorites')))
          matches.first.locator('[data-effect]').click()
          c.require(f'{ch} 搜索结果可选择烟花', page.evaluate('()=>__huahuo.state.selection') in ['jelly','olympic','ballet','rose'], str(page.evaluate('()=>__huahuo.state.selection')))
          close(page)

          # 镜头拖拽、缩放、复位
          before=page.evaluate('()=>({yaw:__huahuo.view.yaw,pitch:__huahuo.view.pitch,zoom:__huahuo.view.zoom})')
          page.mouse.move(500,350); page.mouse.down(); page.mouse.move(650,400,steps=4); page.mouse.up(); page.mouse.wheel(0,-300)
          after=page.evaluate('()=>({yaw:__huahuo.view.yaw,pitch:__huahuo.view.pitch,zoom:__huahuo.view.zoom})')
          c.require(f'{ch} 镜头拖拽与缩放有效', after!=before, json.dumps({'before':before,'after':after},ensure_ascii=False))
          page.keyboard.press('r'); page.wait_for_timeout(80)
          reset=page.evaluate('()=>({yaw:__huahuo.view.yaw,pitch:__huahuo.view.pitch,zoom:__huahuo.view.zoom})')
          c.require(f'{ch} R键可复位镜头', abs(reset['yaw'])<.001 and abs(reset['pitch']-.167)<.01 and abs(reset['zoom']-1)<.01, json.dumps(reset))

          # 直接燃放与键盘
          shots0=page.evaluate('()=>__huahuo.shots')
          page.keyboard.press(' '); page.wait_for_timeout(120)
          c.require(f'{ch} 空格可燃放', page.evaluate('()=>__huahuo.shots')>shots0, str(page.evaluate('()=>__huahuo.shots')))
          page.keyboard.press('p'); page.wait_for_timeout(50)
          c.require(f'{ch} P键可暂停', page.evaluate('()=>__huahuo.paused') is True, str(page.evaluate('()=>__huahuo.paused')))
          page.keyboard.press('p'); page.wait_for_timeout(50)
          c.require(f'{ch} P键可继续', page.evaluate('()=>__huahuo.paused') is False, str(page.evaluate('()=>__huahuo.paused')))
          page.keyboard.press('h'); page.wait_for_timeout(50)
          c.require(f'{ch} H键可进入纯享模式', page.evaluate('()=>__huahuo.hidden') is True, str(page.evaluate('()=>__huahuo.hidden')))
          page.keyboard.press('h'); page.wait_for_timeout(50)
          c.require(f'{ch} H键可恢复界面', page.evaluate('()=>__huahuo.hidden') is False, str(page.evaluate('()=>__huahuo.hidden')))

          # 2K / 4K 设置
          panel(page,'settings')
          page.locator('[data-choose="res"][data-value="3840"]').click(); page.wait_for_timeout(100)
          d4=page.evaluate('()=>({res:__huahuo.state.res,ren:[__huahuo.ren.width,__huahuo.ren.height],canvas:[document.querySelector("canvas").width,document.querySelector("canvas").height]})')
          c.require(f'{ch} 4K画质真实生效', d4['res']==3840 and d4['ren']==[3840,2160] and d4['canvas'][0]>=3840 and d4['canvas'][1]>=2160, json.dumps(d4))
          page.locator('[data-choose="res"][data-value="2560"]').click(); page.wait_for_timeout(100)
          close(page)

          # 节目设置、祝福、短倒计时和停止
          panel(page,'show')
          page.locator('[data-program="custom"]').click()
          wish=page.locator('#wish'); wish.fill('新年快乐')
          page.locator('[data-choose="schedule"][data-value="3"]').click()
          page.wait_for_timeout(100)
          c.require(f'{ch} 节目面板可编辑祝福', page.locator('#wish').input_value()=='新年快乐', page.locator('#wish').input_value())
          page.locator('[data-act="start"]').click(); page.wait_for_timeout(200)
          countdown=page.evaluate('()=>({when:__huahuo.when,active:__huahuo.active,countdown:__huahuo.countdown})')
          c.require(f'{ch} 短倒计时已预约', countdown['when']>0 and countdown['countdown']>=2, json.dumps(countdown))
          page.wait_for_timeout(3600)
          state=page.evaluate('()=>({when:__huahuo.when,active:__huahuo.active,showActive:__huahuo.show.active,wish:__huahuo.state.show.wish,live:__huahuo.world.live.length})')
          c.require(f'{ch} 预约节目自动开始', state['when']==0 and state['showActive'] is True, json.dumps(state))
          page.keyboard.press('t'); page.wait_for_timeout(50)
          if page.locator('.panel').count() and page.locator('.panel').is_visible():
            page.locator('[data-act="stop"]:visible').click()
          else:
            page.evaluate('()=>__huahuo.stopShow()')
          page.wait_for_timeout(100)
          c.require(f'{ch} 节目可停止且不再active', page.evaluate('()=>__huahuo.active') is False, str(page.evaluate('()=>__huahuo.active')))

          # 清屏和拍照下载
          page.keyboard.press('Backspace'); page.wait_for_timeout(80)
          c.require(f'{ch} Backspace可清空烟花', page.evaluate('()=>__huahuo.world.live.length')==0, str(page.evaluate('()=>__huahuo.world.live.length')))
          with page.expect_download(timeout=10000) as di:
            page.keyboard.press('c')
          download=di.value; photo=OUT/f'{ch}-photo.png'; download.save_as(str(photo))
          c.require(f'{ch} C键可下载PNG', photo.exists() and photo.stat().st_size>10000, f'{photo} {photo.stat().st_size if photo.exists() else 0}')
          try:
            from PIL import Image
            im=Image.open(photo); c.require(f'{ch} PNG尺寸为2K', im.size==(2560,1440), str(im.size))
          except Exception as e: c.ok(f'{ch} PNG可解析',False,str(e))

          # 录屏短测，先开启音效
          page.keyboard.press('m'); page.wait_for_timeout(250)
          panel(page,'settings')
          page.evaluate("""()=>{
            const log=window.recordAudit=[]
            const event=(stage,extra={})=>log.push({stage,at:Math.round(performance.now()),...extra})
            const g=__huahuo
            const toast=g.ui.toast.bind(g.ui)
            g.ui.toast=(text,...args)=>{event('toast',{text});return toast(text,...args)}
            const start=MediaRecorder.prototype.start
            MediaRecorder.prototype.start=function(...args){
              for(const name of ['start','stop','dataavailable','error']){
                this.addEventListener(name,e=>event(name,{size:e.data?.size,format:this.mimeType,error:e.error?.message}))
              }
              event('recorder',{tracks:this.stream.getTracks().map(x=>x.kind)})
              return start.apply(this,args)
            }
            document.addEventListener('click',e=>{
              const button=e.target.closest('[data-act=record]')
              if(button)event('button',{recording:g.recordingNow})
              if(e.target.download)event('save',{file:e.target.download})
            },true)
          }""")
          with page.expect_download(timeout=20000) as di:
            page.locator('[data-act="record"]:visible').click()
            page.wait_for_function('__huahuo.recordingNow',timeout=5000)
            page.wait_for_timeout(2600)
            page.locator('[data-act="record"]:visible').click()
          rec=di.value; video=OUT/f'{ch}-recording.{"webm" if "webm" in (rec.suggested_filename or "webm") else "mp4"}'; rec.save_as(str(video))
          c.require(f'{ch} 可导出短视频', video.exists() and video.stat().st_size>10000, f'{video} {video.stat().st_size if video.exists() else 0}')
          metadata = inspect_clip(video)
          c.require(f'{ch} 2K 录像实际解码且有声音轨道', metadata['size']=='2560x1440' and
                    metadata['unique']>1 and 2 < metadata['span'] < 4 and metadata['audio'],metadata)
          close(page)

          # 移动触控页面单独检查
          mobile,mc,me=open_page(b,390,844,True)
          mobile.locator('#ignite').click(); mobile.wait_for_timeout(80)
          c.require(f'{ch} 手机尺寸可燃放', mobile.evaluate('()=>__huahuo.shots')>=1, str(mobile.evaluate('()=>__huahuo.shots')))
          panel(mobile,'library'); mobile.locator('.search input').fill('爱心'); mobile.wait_for_timeout(80)
          c.require(f'{ch} 手机烟花库可搜索', mobile.locator('.lib-entry').count()>=1, str(mobile.locator('.lib-entry').count()))
          mobile.close()
          brow['errors']=console_errors; brow['pageerrors']=page_errors
          c.ok(f'{ch} 控制台无错误', not console_errors and not page_errors, json.dumps({'console':console_errors,'page':page_errors},ensure_ascii=False))
          brow['ok']=True
        except Exception as e:
          brow['ok']=False; brow['exception']=repr(e)
          c.ok(f'{ch} 端到端流程完成',False,repr(e))
          page.screenshot(path=str(OUT/f'{ch}-failure.png'), full_page=True)
        finally:
          if not page.is_closed():
            brow['recording']=page.evaluate('window.recordAudit || []')
          page.close()
          result['browsers'][ch]=brow
      for _,b in channels: b.close()
    result['checks']=c.items
    result['passed']=not c.errors
    result['failed']=c.errors
    (OUT/'result.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps({'passed':result['passed'],'failed':c.errors,'checks':len(c.items),'out':str(OUT)},ensure_ascii=False,indent=2))
    return 0 if result['passed'] else 1

if __name__=='__main__':
    raise SystemExit(main())

