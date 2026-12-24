import {catalog,lookup,scenes} from '../src/catalog'
import {View} from '../src/engine/aim'
import {Particles,ballistic,evaluate,type Painter} from '../src/engine/particles'
import {Firework} from '../src/engine/effects'
import {Show,fireCue,shot} from '../src/engine/show'
import {clamp,lightAt,outputSize,pt,type RGB,type V} from '../src/engine/math'
import {defaults,readState,clock} from '../src/state'

let tests=0,failures=0,samples=0
const ok=(condition:unknown,why:string)=>{if(!condition)throw Error(why)}
const close=(a:number,b:number)=>Math.abs(a-b)<1e-5
function test(name:string,f:()=>void){
  tests++
  try{f();console.log('PASS',name)}
  catch(e){console.error('FAIL',name,e instanceof Error?e.message:String(e));failures++}
}
const view=new View()
class Probe implements Painter{
  count=0;bad=0
  star(p:V,size:number,c:RGB,power:number){
    this.count++
    if(!Number.isFinite(p.x+p.y+p.z+size+power+c[0]+c[1]+c[2])||size<0)this.bad++
  }
  stroke(a:V,b:V,width:number,c:RGB,power:number,tail=1){
    this.count++
    if(!Number.isFinite(a.x+a.y+a.z+b.x+b.y+b.z+width+c[0]+c[1]+c[2]+power+tail)||tail<0||width<0)this.bad++
  }
  fog(p:V,size:number,c:RGB,a:number){this.star(p,size,c,a)}
}
const build=(id:string)=>{
  const sim=new Particles(502035)
  const hand={tip:pt(1,3,230),end:pt(2,0,232)}
  new Firework(sim,view.aim(),hand).fire(id)
  return sim
}
test('烟花、名称和四个场景的目录一致',()=>{
  ok(lookup.size===catalog.length&&lookup.size===48,'缺少烟花或 ID 冲突')
  ok(new Set(catalog.map(i=>i.name)).size===48,'重名')
  ok(scenes.length===4,'场景不完整')
})
test('2K 和 4K 的像素下限覆盖桌面、手机、超宽和小窗口',()=>{
  for(const [w,h] of [[1280,720],[360,800],[390,844],[3840,2160],[1280,1024],[2560,1080],[960,540],[900,1254],[1728,860],[1080,1920],[430,932]]){
    for(const target of [2560,3840]){
      const [x,y]=outputSize(w,h,target)
      ok(Math.min(x,y)>=target*.5625&&Math.max(x,y)>=target,'分辨率不足')
      ok(Math.abs(x/y-w/h)<.003,'宽高比偏差')
      ok(!(x%2||y%2),'录屏宽高必须为偶数')
    }
  }
  ok(outputSize(1600,900,2560).join('x')==='2560x1440','16:9 画布')
})
test('定点透视反算、水平旋转、远近与变焦',()=>{
  const v=new View()
  const aim=v.aim(.5,.33)
  ok(close(aim.center.x,0),'中心对齐')
  ok(v.aim(.8).center.x>0&&v.aim(.2).center.x<0,'左右偏移')
  ok(v.aim(.4,.2).center.y>v.aim(.4,.5).center.y,'上下偏移')
  v.yaw=Math.PI*.5
  ok(v.aim(.8).center.z<0&&close(v.aim(.8).center.x,0),'旋转后应在世界坐标中变换')
  ok(v.aim(.5,.3,1,'auto',1.25).center.x<0,'深度变化')
  v.magnify(1.5);ok(v.fov<50,'拉近')
  v.reset();ok(v.yaw===0&&v.zoom===1,'复位')
})
test('重力、空气阻力、风和绝对时间采样',()=>{
  const a=pt(1,8,2),v=pt(61,27,12),f=ballistic(a,v,1.4,16)
  ok(evaluate(f,4).y<evaluate(f,1).y,'缺少下降')
  ok(evaluate(f,4,2).x>evaluate(f,4,0).x,'横风')
  ok(close(evaluate(f,0).z,2),'初始位置')
  ok(evaluate(f,2).x-evaluate(f,1).x<evaluate(f,1).x-1,'阻力')
})
test('昼夜与设置缺失时的默认值',()=>{
  ok(lightAt(720).day>.99&&lightAt(1260).day===0,'正午和夜晚')
  ok(lightAt(1116).sunset>.9,'落日')
  ok(clock(1439)==='23:59'&&clock(0)==='00:00','分钟显示')
  ok(defaults().res===2560&&readState().selection==='chrys','默认画质')
})
for (const x of catalog) test(x.name+' · 真实运动采样与自然结束',()=>{
  const w=build(x.id), probe=new Probe()
  let last=0
  const times=[0,.1,.25,.53,.88,1.12,1.335,1.437,1.934,2.11,2.63,3.06,3.71,4.08,5.61,6.3,7.54,9.22,12,16]
  if(x.id==='long')times.push(60,183,299.87)
  for (const t of times){
    while(w.now<t-.2)w.step(.2)
    w.step(t-w.now);w.draw(probe)
    if(w.trails.length)last=t
    ok(!probe.bad,x.id+' @ '+t+'s 非数值或负宽度')
  }
  ok(last>0&&probe.count>1,'没有可见星体')
  if(x.id==='long')ok(last>299,'长喷花提前结束')
  samples+=probe.count
  w.step(30)
  ok(!w.queue.length&&!w.trails.length&&!w.glows.length&&!w.live.length&&!w.puffs.length,'余焰或事件没有释放')
})
test('牡丹无拖尾，菊花逐星留痕，垂柳长时下坠',()=>{
  const pe=build('peony'),ch=build('chrys'),wi=build('willow')
  for(const w of [pe,ch,wi])w.step(2.65)
  ok(pe.trails.length>200&&pe.trails.every(x=>x.tail===0),'牡丹留痕')
  ok(ch.trails.filter(s=>s.tail>1).length>150,'菊花拖尾')
  const star=wi.trails[0]
  ok(star.tail>2&&star.life>7&&evaluate(star.path,7).y<evaluate(star.path,2).y,'柳枝')
})
test('千轮菊的二次开花有共同延迟',()=>{
  const w=build('thousand')
  w.step(1.97);ok(w.bursts===1,'子花太早')
  w.step(.27);ok(w.bursts>=21,'子花太少')
})
test('步步高升有三次旋升回落，末次最高',()=>{
  const w=build('step')
  for(let i=0;i<3;i++){
    const traj=w.trails.find(a=>a.life>1.8&&a.start>=w.now-1e-5)!
    const peak=evaluate(traj.path,.98)
    ok(close(peak.y-.76,[15,28,43][i]),'高度和轮次')
    ok(close(evaluate(traj.path,1.96).y,.76),'没有回到原高度')
    w.step(2.06)
  }
})
test('日景彩烟独立于普通烟雾开关',()=>{
  const w=build('cloud');w.smoke=0;w.step(3.1)
  ok(new Set(w.puffs.filter(e=>e.paint).map(e=>String(e.color))).size>=7,'缺少颜色')
})
test('延迟、截止边界、自定义顺序和循环',()=>{
  const w=new Particles(), marks:string[]=[]
  const s=new Show(w,view,c=>marks.push(c.id))
  s.play({program:'custom',delay:3,duration:10,gap:2,list:['heart','jelly','thousand']})
  s.tick(2.95);ok(!marks.length&&s.countdown===1,'提前发射')
  s.tick(.05);ok(marks.length===1,'准点发射')
  s.tick(10)
  ok(marks.join('/')==='heart/jelly/thousand/heart/jelly','错序或超时发射')
  ok(!s.active&&s.finished,'没有自然结束')
})
test('数值回归 · 拖尾终点不向辉光缓冲传播无效亮度',()=>{
  const w=new Particles()
  // A deliberately awkward fraction exercises the terminal (duration * N) / N rounding boundary.
  const p=new Probe()
  for(let i=1;i<=1500;i++)w.trail(ballistic(pt(0,109,0),pt(1,0,0)),[1,.3,.1],5,i*.001477,1.1)
  w.step(2.3);w.draw(p);ok(p.bad===0,'亮度越界')
  for(const dt of [.37,.8,1.44,2.12,3.4,5.3,7,9,11,13,15,17]){
    const sim=new Particles(),show=new Show(sim,view)
    show.welcome();show.tick(dt);sim.draw(p)
    ok(!p.bad,'开场后 '+dt+'s')
  }
  samples+=p.count
})
test('发射和采样与浏览器帧率无关',()=>{
  const w=build('thousand'),alt=build('thousand')
  w.step(2.85)
  for(let i=0;i<171;i++)alt.step(1/60)
  ok(alt.emitted===w.emitted&&alt.bursts===w.bursts,'发射数不一致')
  const a=w.trails[0],b=alt.trails[0]
  const pa=evaluate(a.path,w.now-a.start),pb=evaluate(b.path,alt.now-b.start)
  ok(close(pa.x,pb.x)&&close(pa.y,pb.y)&&close(pa.z,pb.z),'同一时刻坐标不同')
})
test('队列清空后不再追加',()=>{
  const w=build('long')
  w.step(1.3)
  const count=w.emitted
  w.reset();w.step(2.1)
  ok(w.emitted===count&&w.trails.length===0&&w.queue.length===0,'清空后仍有发射')
})
console.log(`${tests-failures}/${tests} passed, ${samples} particle, ribbon and smoke samples, ${failures} failures`)
if(failures)(globalThis as any).process.exitCode=1
