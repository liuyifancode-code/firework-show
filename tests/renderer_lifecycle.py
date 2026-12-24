"""Headless regression for the historical browser renderer. Never opens the desktop game."""
from pathlib import Path
import argparse
import json
import traceback
from check_clip import inspect_clip
from playwright.sync_api import sync_playwright

ARGS = ['--enable-gpu', '--use-angle=d3d11', '--ignore-gpu-blocklist', '--disable-background-timer-throttling']


def exercise(browser, name, mode, url, out, report):
    key = f'{name}-{mode}'
    page = browser.new_page(viewport={'width': 1280, 'height': 720}, accept_downloads=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    check = report[key] = {'errors': errors, 'checks': []}

    def require(rule, ok, detail=None):
        check['checks'].append({'case': rule, 'pass': bool(ok), 'detail': detail})
        assert ok, (key, rule, detail)

    try:
        if mode == 'preview':
            page.add_init_script("""const orig=HTMLCanvasElement.prototype.getContext;
              HTMLCanvasElement.prototype.getContext=function(kind,...args){
                return kind==='webgl2'?null:orig.call(this,kind,...args);
              }""")
        if mode == 'sdr':
            page.add_init_script("""const orig=WebGL2RenderingContext.prototype.getExtension;
              WebGL2RenderingContext.prototype.getExtension=function(s){
                return s==='EXT_color_buffer_float'?null:orig.call(this,s);
              }""")
        page.goto(url, wait_until='load', timeout=40000)
        page.wait_for_function('window.__huahuo && __huahuo.available && __huahuo.canvas.dataset.ready', timeout=40000)
        info = page.evaluate("""()=>{const g=window.game=__huahuo
          return {width:g.ren.width,height:g.ren.height,mode:g.canvas.dataset.mode,
            video:typeof MediaRecorder==='function'&&!!g.canvas.captureStream,
            canMP4:typeof MediaRecorder==='function'&&MediaRecorder.isTypeSupported('video/mp4')}
        }""")
        require('2K', [info['width'], info['height']] == [2560, 1440], info)
        if mode in ('preview', 'sdr'):
            require('Fallback identified', info['mode'] == mode, info)
            status = page.locator('#message').text_content()
            require('Player sees fallback', ('二维观赏' if mode == 'preview' else '标准色彩') in status, status)
        page.wait_for_function('performance.now()>300')
        page.keyboard.press('Space')
        page.wait_for_function('game.shots>0')
        before = page.evaluate('()=>game.world.now')
        page.wait_for_function('x=>game.world.now>x', arg=before)
        require('Animation advances after input', page.evaluate('game.world.now') > before)
        page.evaluate("""()=>{game.pause(true);game.changeScene(1);game.view.yaw=.15;game.invalidate()}""")
        # Check PNG content after the live canvas has been resized and drawn again.
        snap = page.evaluate("""async()=>{
          const g=game
          const read=async image=>{
            const b=await image
            const img=new Image()
            const url=URL.createObjectURL(b);img.src=url;await img.decode();URL.revokeObjectURL(url)
            const c=document.createElement('canvas');c.width=96;c.height=54
            const ctx=c.getContext('2d');ctx.drawImage(img,0,0,96,54)
            const a=ctx.getImageData(0,0,96,54).data
            let peak=0,total=0
            for(let i=0;i<a.length;i+=4){peak=Math.max(peak,a[i],a[i+1],a[i+2]);total+=a[i]+a[i+1]+a[i+2]}
            return [img.width,img.height,peak,total]
          }
          const results=[read(g.ren.photo(g.world,g.visual))]
          g.update('res',3840);g.state.time=720
          results.push(read(g.ren.photo(g.world,g.visual)))
          g.update('res',2560);g.state.time=1260;g.changeScene(0)
          results.push(read(g.ren.photo(g.world,g.visual)))
          g.ren.draw(g.world,g.visual)
          return await Promise.all(results)
        }""")
        require('2K 4K 2K photographs survive next draw',
                [x[:2] for x in snap] == [[2560,1440], [3840,2160], [2560,1440]] and
                all(x[2] > 60 and x[3] > 20000 for x in snap) and snap[0][3] != snap[1][3], snap)
        if mode == 'recovery':
            require('Hardware context', info['mode'] in ('hdr', 'sdr'))
            stats = page.evaluate("""()=>{
              const r=game.ren,history=[]
              const original=r.glow.slice()
              for(let round=0;round<5;round++){
                for(const id of [1,2,3,0]){
                  game.changeScene(id);r.draw(game.world,game.visual)
                }
                const m=r.gpu.info.memory
                history.push([m.geometries,m.textures,r.scene.children.length,r.gpu.info.programs.length])
              }
              return {history,reused:original.every((t,i)=>t===r.glow[i])}
            }""")
            require('20 scene switches stable allocations and 5 shared glow targets', stats['reused'] and
                    all(row == stats['history'][1] for row in stats['history'][2:]), stats)
            page.evaluate("""()=>{const r=game.ren
              window.initial={renderer:r,view:game.view,world:game.world,clock:game.world.now,shots:game.shots}
              window.loss=r.gpu.getContext().getExtension('WEBGL_lose_context')
              if(!loss)throw Error('No context loss test extension')
              loss.loseContext()
            }""")
            page.wait_for_function('game.lost')
            page.wait_for_timeout(350)
            page.evaluate('loss.restoreContext()')
            page.wait_for_function('game.available&&game.ren!==initial.renderer', timeout=30000)
            state = page.evaluate("""()=>({sameView:game.view===initial.view,sameWorld:game.world===initial.world,
              sameTime:game.world.now===initial.clock,sameShots:game.shots===initial.shots,
              released:initial.renderer.scene.children.length===0,
              buffer:game.ren.painter!==initial.renderer.painter,
              gl:!game.ren.gpu.getContext().isContextLost()&&game.ren.gpu.info.render.calls>0})""")
            require('Restoration recreates resources and retains world and camera', all(state.values()),state)
            page.evaluate("""()=>{window.afterLoss=game.ren;afterLoss.draw=()=>{throw Error('injected frame error')};game.invalidate()}""")
            page.wait_for_function('game.available&&game.ren!==afterLoss', timeout=30000)
            page.wait_for_function('performance.now()-game.ui.lastAction>230')
            page.keyboard.press('Space')
            page.wait_for_function('game.shots>initial.shots && game.world.now>initial.clock')
            require('Input and animation after single draw exception', page.evaluate('game.retryCount===1'))
            guard = page.evaluate("""()=>{
              game.update('res',3840)
              for(let i=0;i<500;i++)game.measure(1/60)
              const kept=game.ren.width===3840
              for(let i=0;i<100;i++)game.measure(.05)
              return [kept,game.ren.width,game.state.res]
            }""")
            require('4K protection preserves preference', guard == [True,2560,3840], guard)
            # The recorder sees the current 2K surface even when the saved preference
            # is 4K. Resize and settings must not change the video mid-stream.
            page.evaluate("""async()=>{
              window.recordAudit=[]
              const mark=(name,info={})=>recordAudit.push({name,at:Math.round(performance.now()),...info})
              document.addEventListener('click',e=>{if(e.target.download)mark('save',{file:e.target.download})},true)
              await game.record()
              window.capture=game.recorderTracks
              const recorder=game.recording
              for(const name of ['start','dataavailable','error','stop']){
                recorder?.addEventListener(name,e=>mark(name,{size:e.data?.size,error:e.error?.message,
                  format:recorder.mimeType,toast:document.querySelector('#message').textContent}))
              }
            }""")
            page.wait_for_function('game.recordingNow&&capture.active')
            page.set_viewport_size({'width':1280,'height':800})
            page.evaluate("""()=>{
              game.update('adaptive',false);game.resetAppearance()
              game.update('res',2560);game.resize()
            }""")
            page.wait_for_timeout(950)
            locked = page.evaluate("""()=>[game.ren.width,game.ren.height,game.state.res,
              game.state.adaptive,game.recordingNow,game.canvas.width,game.canvas.height]""")
            require('Recording size locked during resize and settings reset',
                    locked == [2560,1440,3840,True,True,2560,1440],locked)
            with page.expect_download(timeout=20000) as pending:
                page.evaluate('game.stopRecording()')
            clip = pending.value
            dest = out / f'{key}-resized{Path(clip.suggested_filename).suffix}'
            clip.save_as(str(dest))
            page.wait_for_function('!game.recordingNow&&game.ren.height===1600')
            metadata = inspect_clip(dest)
            require('Short video actually decodes with motion across the requested time',
                    metadata['size'] == '2560x1440' and metadata['unique'] > 1
                    and .55 < metadata['span'] < 1.6, metadata)
            drained = page.evaluate("""()=>!game.recorderTracks&&capture.getTracks().every(t=>t.readyState==='ended')""")
            require('Export releases tracks and applies deferred resize',drained and dest.stat().st_size>10000,
                    {'bytes':dest.stat().st_size,'tracks_ended':drained})
        page.evaluate("window.dispatchEvent(new PageTransitionEvent('pagehide',{persisted:true}))")
        require('Back/forward cache preserves the game',page.evaluate('game.available'))
        page.evaluate("window.dispatchEvent(new PageTransitionEvent('pagehide',{persisted:false}))")
        require('Noncached page exit disposes the game',page.evaluate('!game.available'))
        page.evaluate("""()=>{game.dispose();game.dispose();window.ended=game.shots}""")
        page.wait_for_function('performance.now()-game.ui.lastAction>230')
        page.keyboard.press('Space')
        require('Idempotent disposal removes input', page.evaluate('game.shots===ended&&!game.sound.enabled'))
        require('No page errors', not errors, errors)
        check['passed'] = True
    except Exception:
        check['passed'] = False
        check['exception'] = traceback.format_exc()
        if not page.is_closed():
            page.screenshot(path=out / f'{key}.png', timeout=15000)
    finally:
        if not page.is_closed() and mode == 'recovery':
            check['recording'] = page.evaluate('window.recordAudit || []')
        page.close()
        print(key, len(check['checks']), 'passed' if check.get('passed') else check.get('exception'), flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('build', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--browsers', nargs='+', default=['chrome','msedge','firefox','webkit'])
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    report = {}
    with sync_playwright() as pw:
        for name in args.browsers:
            engine = {'chrome':pw.chromium,'msedge':pw.chromium,'firefox':pw.firefox,'webkit':pw.webkit}[name]
            chromium = engine == pw.chromium
            options = dict(channel=name,args=ARGS) if chromium else {}
            browser = engine.launch(headless=True, **options)
            try:
                modes = ['recovery','sdr','preview'] if chromium else ['compatibility']
                for mode in modes:
                    exercise(browser, name, mode, args.build.resolve().as_uri()+'#qa', args.out, report)
                    (args.out/'result.json').write_text(json.dumps(report, ensure_ascii=False,indent=2),encoding='utf8')
            finally:
                browser.close()
    assert report and all(x['passed'] for x in report.values())
    print('PASS', sum(len(x['checks']) for x in report.values()))
