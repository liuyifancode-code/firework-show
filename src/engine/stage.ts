import * as T from 'three'
import {Random, TAU, type RGB, type V, pt, offset, gold, straw, red, orange, ice, silver, pearl} from './math'
import type { Painter } from './particles'
import type { View } from './aim'
type Lamp={p:V,c:RGB,size:number,intensity:number}
const timber:RGB=[.087,.032,.026],roof:RGB=[.035,.04,.069], rock:RGB=[.038,.045,.055]
const lamp:RGB=[1.25,.61,.156],paper:RGB=[.98,.227,.048],foliage:RGB=[.01,.055,.056]
const shade=(c:RGB,k:number):RGB=>[c[0]*k,c[1]*k,c[2]*k]

// The close scenery is real geometry in world coordinates. Merge the small
// timbers, lamps and tiles into one vertex buffer per moving object.
class Structure {
  pos:number[]=[];rgb:number[]=[]; lamps:Lamp[]=[]
  triangle(a:V,b:V,c:V,color:RGB){
    this.pos.push(a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z)
    for(let i=0;i<3;i++)this.rgb.push(...color)
  }
  quad(a:V,b:V,c:V,d:V,col:RGB){
    this.triangle(a,b,c,col);this.triangle(a,c,d,col)
  }
  block(x:number,y:number,z:number,a:number,b:number,c:number,col:RGB){
    const ps=[]
    for(let i=0;i<8;i++)ps.push(pt(x+(i&1?a:-a)*.5,y+(i&2?b:-b)*.5,z+(i&4?c:-c)*.5))
    for(const [i,j,k,l,s] of [[0,1,3,2,.79],[4,5,7,6,1],[2,3,7,6,1.15],[1,5,7,3,.76],[0,2,6,4,.68],[0,4,5,1,.6]])
      this.quad(ps[i],ps[j],ps[k],ps[l],shade(col,s))
  }
  pipe(a:V,b:V,r:number,s:number,col:RGB,n=7){
    const axis=new T.Vector3(b.x-a.x,b.y-a.y,b.z-a.z).normalize()
    const t=new T.Vector3(Math.abs(axis.y)>.9?1:0,Math.abs(axis.y)>.9?0:1,0).cross(axis).normalize()
    const v=new T.Vector3().crossVectors(axis,t)
    const ring=(p:V,q:number,i:number)=>{
      const x=q*Math.cos(TAU*i/n),y=q*Math.sin(TAU*i/n)
      return offset(p,x*t.x+y*v.x,x*t.y+y*v.y,x*t.z+y*v.z)
    }
    for(let i=0;i<n;i++){
      const p=ring(a,r,i),q=ring(a,r,i+1),m=ring(b,s,i+1),k=ring(b,s,i)
      this.quad(p,q,m,k,shade(col,.82+.18*Math.sin(i*TAU/n)))
      if(s>0)this.triangle(b,k,m,col)
    }
  }
  light(p:V,c:RGB,size=1,intensity=1){
    this.lamps.push({p,c,size,intensity})
  }
  group(uniforms:Record<string,T.IUniform>){
    const geom=new T.BufferGeometry()
    geom.setAttribute('position',new T.Float32BufferAttribute(this.pos,3))
    geom.setAttribute('tint',new T.Float32BufferAttribute(this.rgb,3))
    const material=new T.ShaderMaterial({side:T.DoubleSide,uniforms,
      vertexShader:`attribute vec3 tint;
        varying vec3 tone;
        varying vec3 wp;
        void main(){
          wp=(modelMatrix*vec4(position,1.)).xyz;
          gl_Position=projectionMatrix*viewMatrix*vec4(wp,1.);
          tone=tint;
        }`,
      fragmentShader:`uniform float day;
        uniform vec3 flashLight;
        varying vec3 tone;
        varying vec3 wp;
        void main(){
          if(wp.y<-.24)discard;
          vec3 color=tone;
          float lit=step(.388,max(max(tone.r,tone.g),tone.b));
          color*=1.-day*lit*.36;
          color+=(day*(vec3(.088)+tone*2.44)+flashLight*(tone+.045)*1.52)*(1.-lit);
          color+=min(.96,length(cameraPosition-wp)*.00174)*vec3(.023,.036,.087);
          gl_FragColor=vec4(color,1.);
        }`})
    const mesh=new T.Mesh(geom,material)
    return mesh
  }
}

function tower(g:Structure,x:number,z:number,k:number,floors:number){
  const ring=(y:number,r:number,a:number)=>pt(x+Math.cos(a)*r*k,k*y,z+Math.sin(a)*r*k)
  g.pipe(pt(x,-1,z),pt(x,3*k,z),16*k,14*k,rock,8)
  for(let floor=0;floor<floors;floor++){
    const w=1-floor*.052,h=floor*7.9+3
    g.pipe(pt(x,h*k,z),pt(x,(h+6.8)*k,z),w*8*k,w*7.5*k,timber,8)
    for(let i=0;i<8;i++){
      const a=TAU*(i+.5)/8,b=a+TAU/8
      const pi=(y:number,r:number,f:number)=>{
        const v=ring(y,r*w,a),u=ring(y,r*w,b)
        return pt(v.x+(u.x-v.x)*f,v.y,v.z+(u.z-v.z)*f)
      }
      const beam=pi(h,8.3,0)
      g.pipe(beam,pi(h+5.7,8.3,0),.28*k,.28*k,[.35,.067,.023])
      for(let j=0;j<5;j++){
        const f=.055+j*.18
        g.quad(pi(h+1.4,8.04,f),pi(h+1.4,8.04,f+.135),pi(h+4.3,8.04,f+.135),pi(h+4.3,8.04,f),shade(lamp,.44+.35*Math.sin(i*5+j*5+floor)))
        g.pipe(pi(h+.19,9.67,f),pi(h+1.53,9.67,f),.059*k,.075*k,orange,4)
      }
      for(const y of [h+.1,h+1.49])g.pipe(pi(y,9.67,0),pi(y,9.67,1),k*.09,k*.09,orange,4)
      const top=floor===floors-1
      const tile=(f:number,t:number)=>{
        const rim=Math.pow(Math.abs(f*2-1),4)
        return pi(h+4.37+Math.pow(t,1.7)*(top?11.1:3.53)+rim*(1-t)*2.22,13.4-(top?13.2:5.77)*t+rim*1.08*(1-t),f)
      }
      for(let j=0;j<12;j++){
        const f=j/12,n=(j+1)/12
        for(let l=0;l<4;l++)g.quad(tile(f,l/4),tile(n,l/4),tile(n,(l+1)/4),tile(f,(l+1)/4),j%2?roof:shade(roof,1.49))
        g.pipe(tile(f,0),tile(n,0),.109*k,.112*k,gold,4)
        if(j%3===0)g.light(tile(f,0),gold,.53*k,.88)
      }
      const corner=tile(0,0)
      g.pipe(corner,offset(corner,0,k*1.15,0),.24*k,.01,straw,4)
      g.light(corner,orange,2*k,1.2)
    }
  }
  const peak=(3+floors*7.9+7.5)*k
  g.pipe(pt(x,peak,z),pt(x,peak+7*k,z),1.09*k,.028*k,lamp,8)
  g.light(pt(x,peak+7*k,z),gold,2.1*k,1.85)
}
function bridge(g:Structure){
  const h=(t:number)=>2+(1-Math.cos(t*TAU))*3.36
  for(let j=0;j<6;j++){
    const base=20+j*29
    for(let i=0;i<22;i++){
      const arc=(n:number,delta:number)=>{
        const t=n/22
        return pt(base+t*29, h(t)+delta,-27+t*3+j*3)
      }
      g.quad(arc(i,-2.7),arc(i,0),arc(i+1,0),arc(i+1,-2.7),[.087,.076,.069])
      g.pipe(arc(i,0),arc(i+1,0),.097,.097,lamp,4)
      g.pipe(arc(i,1.4),arc(i+1,1.4),.08,.08,gold,4)
      if(i%2===0)g.pipe(arc(i,0),arc(i,1.47),.1,.1,timber,4)
      if(i%5===0)g.light(arc(i,1.6),orange,1.36,.97)
    }
  }
}
function garden(g:Structure,rng:Random) {
  tower(g,-147,-14,1.15,6);tower(g,-187,-39,.61,4);tower(g,171,-57,.78,5)
  bridge(g)
  for(let i=0;i<96;i++){
    const x=rng.sign()*rng.range(114,257),z=rng.range(-73,-23)
    const h=rng.range(3,13)
    g.pipe(pt(x,-1,z),pt(x,h,z),rng.range(5,15),rng.range(2,7),[.017,.035,.052])
    for(let j=0;j<3;j++){
      const xx=x+rng.range(-7,7),zz=z+rng.range(-9,9)
      const high=rng.range(5,14)
      g.pipe(pt(xx,h,zz),pt(xx,h+high,zz),.48,.18,timber,4)
      for(let m=0;m<3;m++)g.pipe(pt(xx,h+high*(.5+m*.2),zz),pt(xx+rng.range(-1,1),h+high*(1.2+m*.13),zz+1),high*(.57-m*.14),.16,foliage,6)
    }
  }
  for(let i=0;i<82;i++) {
    const x=rng.range(-226,256),z=rng.range(-185,-129),h=rng.range(4,11)
    g.block(x,h*.5,z,9,h,7,timber)
    g.pipe(pt(x,h-.43,z),pt(x,h+4,z),8.4,.8,roof,4)
    for(let j=0;j<4;j++)g.block(x-3.3+j*2.16,h*.57,z+3.61,1.38,1.82,.1,shade(lamp,rng.range(.31,1.12)))
    g.light(pt(x,.9,z+3.9),gold,rng.range(.6,2.1),1)
  }
}

function ship(g:Structure,color:RGB,scale=1,sail=false) {
  const k=scale
  for(let i=0;i<20;i++){
    const hull=(x:number,t:number)=>pt(x*k,(.18+(2+x*x*.0039)*t)*k,k*(1-(x/14)**2)*2.7)
    const a=(i-10)*1.4
    g.quad(hull(a,0),hull(a,1),hull(a+1.4,1),hull(a+1.4,0),[.069,.062,.085])
    g.quad(hull(a,.72),hull(a,1),hull(a+1.4,1),hull(a+1.4,.72),color)
    if(i%2===0)g.light(hull(a,.71),color,.73*k,.78)
  }
  if(sail){
    g.pipe(pt(0,2*k,0),pt(0,29*k,0),.23*k,.095*k,rock)
    g.triangle(pt(-11*k,5*k,0),pt(-.7*k,5*k,k),pt(-.1*k,27*k,0),[.195,.202,.254])
    g.triangle(pt(.5*k,5*k,0),pt(9*k,5*k,-k),pt(.5*k,22*k,0),[.129,.142,.198])
    g.light(pt(0,29*k,0),gold,k,1.2)
    return
  }
  for(let i=0;i<2;i++){
    const width=(21-6*i)*k,y=(3+i*1.64)*k
    g.block(0,y,0,width,1.74*k,3*k,roof)
    g.block(0,y+.94*k,0,width+.84*k,.29*k,4*k,color)
    const count=11-i*3
    for(let j=0;j<count;j++) {
      const x=width*((j+.5)/count-.5)
      g.block(x,y,1.56*k,1.11*k,.83*k,.21*k,lamp)
      if(i===0&&j%3===0)g.light(pt(x,y,1.79*k),gold,1.12*k,.76)
    }
  }
  g.pipe(pt(2*k,4*k,0),pt(2*k,8*k,0),.16*k,.1*k,pearl,4)
  g.light(pt(2*k,8*k,0),red,.8*k,1)
}

function winter(g:Structure,rng:Random) {
  for(let i=0;i<475;i++){
    const x=rng.range(-365,365),z=rng.range(-177,-79)+Math.abs(x)*.27
    const k=rng.range(3,18)*(.42+Math.abs(x)/212)
    for(let j=0;j<4;j++){
      const trunk=pt(x,-.32+j*.18*k,z)
      g.pipe(trunk,offset(trunk,0,k*.65,0),(.29-j*.032)*k,0,[.018,.056,.078],5)
      g.pipe(offset(trunk,0,k*.023,0),offset(trunk,0,k*.71,0),(.257-j*.032)*k,0,[.133,.185,.257],5)
    }
  }
  for(let j=-2;j<=2;j++){
    const x=-137+j*15,z=-58+3*Math.sin(j*1.1),h=6.2
    g.block(x,h*.5,z,12,h,7,timber)
    g.pipe(pt(x,h-1,z),pt(x,h+6,z),10.12,.144,[.175,.223,.297],4)
    for(let m=-1;m<=1;m++)g.block(x+3.3*m,h*.51,z+3.71,1.75,2.58,.24,lamp)
    g.light(pt(x,h*.5,z+4.1),gold,3.5,1.36)
  }
}

function palms(g:Structure,rng:Random) {
  for(let side of [-1,1])for(let j=0;j<5;j++){
    const z=136-14*j,x=side*(102+12*j)
    const base=pt(x,-.1,z)
    g.pipe(pt(x,-5,z),pt(x,2,z),28,15,rock)
    const end=pt(x-side*(7+3*j),30+rng.next()*20,z)
    const trunk=(t:number)=>pt(x+(end.x-x)*t**1.7,end.y*t,z)
    for(let k=0;k<15;k++)g.pipe(trunk(k/15),trunk((k+1)/15),1.29-.043*k,1.18-.04*k,shade(timber,.43),7)
    for(let k=0;k<16;k++){
      const a=k*TAU/16,dx=Math.cos(a),dz=Math.sin(a),len=rng.range(12,24)
      const raise=rng.range(0,12)
      const branch=(t:number)=>offset(end,dx*t*len,raise*t+Math.sin(t*Math.PI)*7-t*t*10,dz*t*len)
      for(let l=0;l<22;l++){
        const t=l/22
        const p=branch(t),q=branch((l+1)/22)
        g.pipe(p,q,.21*(1.02-t),.19*(1.02-t),foliage,3)
        const n=Math.sin((.12+t*.88)*Math.PI)*rng.range(2.6,4.9)
        for(let dir of [1,-1])g.triangle(p,q,offset(p,(dx*.42+dir*dz)*n,-n*.84,(dz*.42-dir*dx)*n),shade(foliage,rng.range(.32,.87)))
      }
    }
  }
}

export class Stage {
  private uniforms={day:{value:0},flashLight:{value:new T.Vector3()}}
  private elements:{mesh:T.Mesh;lights:Lamp[];place:(t:number)=>V}[]=[]
  private floats:V[]=[]
  private rng=new Random(310417)
  private p=pt()
  private tmp=pt()
  constructor(private scene:T.Scene,public id:number){
    const staticSet=new Structure()
    if(id===1)garden(staticSet,this.rng)
    if(id===2)winter(staticSet,this.rng)
    if(id===3)palms(staticSet,this.rng)
    if(id===0){
      // Mooring lamps, skyline at the reverse angle, and beacons closer to the viewer.
      for(let i=0;i<580;i++){
        const x=this.rng.range(-460,460),z=this.rng.range(-460,-360)
        staticSet.light(pt(x,this.rng.range(1,9),z),this.rng.one([lamp,ice,straw,silver,red]),this.rng.range(.32,1.83),this.rng.range(.56,1.69))
      }
    }
    this.add(staticSet,()=>pt())
    if(id!==2){
      const first=new Structure(),second=new Structure()
      ship(first,id===1?red:orange,id===3?1.23:.94,id===3)
      ship(second,id===0?ice:gold,.67,id===3)
      this.add(first,t=>pt(-97+Math.sin(t*.019)*39,.16+.14*Math.sin(t*1.4),29))
      this.add(second,t=>pt(93-Math.sin(t*.023)*46,.205+.13*Math.cos(t*1.35),-24))
    }
    for(let i=0;i<600;i++)this.floats.push(pt(this.rng.range(-240,240),this.rng.range(0,225),this.rng.range(-74,180)))
  }
  private add(s:Structure,place:(t:number)=>V){
    const mesh=s.group(this.uniforms)
    this.elements.push({mesh,lights:s.lamps,place})
    this.scene.add(mesh)
  }
  draw(t:number,day:number,wind:number,fx:boolean,light:T.Vector3,draw:Painter,view:View){
    this.uniforms.day.value=day;this.uniforms.flashLight.value.copy(light)
    for(const o of this.elements){
      const v=o.place(t)
      o.mesh.position.copy(v)
      for(const l of o.lights){
        const p=this.p
        p.x=l.p.x+v.x;p.y=l.p.y+v.y;p.z=l.p.z+v.z
        draw.star(p,l.size,l.c,l.intensity*(1-day*.82))
        if(l.size>.96)draw.star(p,l.size*6.5,l.c,l.intensity*.151*(1-day*.89),1)
        if(l.p.y<4&&l.size>.85){
          for(let k=0;k<7;k++){
            const a=this.tmp
            a.x=p.x+.28*Math.sin(t*3+p.x+k*3.72)
            a.y=-.21
            a.z=p.z+k*2.3+.49*Math.cos(t*2+p.x)
            draw.star(a,1.69*l.size,l.c,.15*(1-k/7)*(1-day*.82),1)
          }
        }
      }
    }
    if(!fx)return
    const eye=view.eye
    for(let i=0;i<this.floats.length;i++){
      const f=this.floats[i],a=this.p
      if(this.id===1&&i<98){
        const d=(f.y+1.4*t)%118
        a.x=f.x+wind*d*.109+Math.sin(t*.6+i*37)*2.63
        a.y=d+2.6;a.z=f.z*.37-49
        const scale=.76+.32*Math.cos(i*12)
        draw.star(a,scale*2.34,paper,1.26)
        draw.star(a,scale*7.7,orange,.32,1)
        this.tmp.x=a.x;this.tmp.y=a.y+scale*1.04;this.tmp.z=a.z
        draw.stroke(a,this.tmp,.76*scale,red,1.14)
      }else if(this.id===2) {
        a.x=eye.x+((f.x+655+t*(1.1+wind)+Math.sin(i+t)*.6)%170+170)%170-85
        a.z=eye.z+f.z*.71-94
        a.y=eye.y+(f.y+108-((t*(2.8+.86*Math.sin(i)))%88))%88-14
        draw.star(a,.15+Math.sin(i*.83)*.04,silver,.55)
      }
    }
  }
  dispose(){
    for(const x of this.elements){
      this.scene.remove(x.mesh);x.mesh.geometry.dispose()
      ;(x.mesh.material as T.Material).dispose()
    }
    this.elements.length=0
  }
}
