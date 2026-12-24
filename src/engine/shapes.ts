import { type V, type RGB, TAU, pt, pink, red, straw, orange, ice, silver, lilac, cyan, rose, gold, blue } from './math'
export type Mark = (x:number,y:number,z:number,color:RGB,width?:number)=>void
const circle = (i:number,n:number,r:number)=>[Math.cos(i/n*TAU)*r,Math.sin(i/n*TAU)*r]
export function outline(name:string,mark:Mark) {
  if(name==='heart'){
    for(let j=0;j<2;j++)for(let i=0;i<150-j*35;i++){
      const a=TAU*i/(150-j*35),r=(1-j*.17)/16
      mark(r*16*Math.sin(a)**3,r*(13*Math.cos(a)-5*Math.cos(a*2)-2*Math.cos(a*3)-Math.cos(a*4)+2.4),.03*Math.sin(a*3),j?pink:red,j?.72:1.2)
    }
  }else if(name==='smile'){
    for(let i=0;i<160;i++) {const [x,y]=circle(i,160,.99);mark(x,y,0,straw)}
    for(const x of [-.36,.36])for(let i=0;i<16;i++)mark(x+.046*Math.cos(i*TAU/16),.25+.145*Math.sin(i*TAU/16),.03,ice,1.14)
    for(let i=0;i<52;i++){
      const a=(i/51-.5)*2.28
      mark(.62*Math.sin(a),.085-.65*Math.cos(a),0,rose,1.14)
    }
  }else if(name==='butterfly'){
    for(const side of [-1,1]){
      for(const above of [true,false])for(const k of [1,.68]){
        for(let i=0;i<65;i++){
          const a=TAU*i/65
          const x=(.52+k*.42*Math.cos(a))*(above?1:.78)
          const y=(above?1:-1)*(.32+k*.34*Math.sin(a))+(above?.55:-.44)*(x-.43)
          mark(side*x,y,x*.23,k===1?(above?lilac:ice):(above?pink:cyan),k)
        }
      }
      for(let i=0;i<17;i++)mark(side*.22*(i/16)**1.3,.37+.21*Math.sin(i/16*1.9),.015,straw,.86)
    }
    for(let i=0;i<30;i++)mark(0,i/34-.47,.08,straw,1.2)
  }else if(name==='star'){
    for(let i=0;i<10;i++){
      const a=i*TAU/10+Math.PI*.5
      const b=a+TAU/10
      const r=i%2?.43:1, s=i%2?1:.43
      for(let j=0;j<18;j++){
        const f=j/18,x=r*Math.cos(a)*(1-f)+s*Math.cos(b)*f,y=r*Math.sin(a)*(1-f)+s*Math.sin(b)*f
        mark(x,y,0,straw)
        if(j%2===0)mark(x*.61,y*.61,.04,orange,.85)
      }
    }
  }else if(name==='saturn'||name==='moon'){
    const moon=name==='moon'
    for(let i=0;i<192;i++){
      const [x,y]=circle(i,192,1)
      if(moon){
        mark(x*.78,y*.78,0,silver)
        mark(x*.67,y*.67,.02,straw,.8)
      }else mark(x,y*.21+x*.24,y*.71,gold,1)
    }
    if(!moon)for(let i=0;i<280;i++){
      const v=fibonacci(i,280,0)
      mark(v.x*.53,v.y*.53,v.z*.53,v.y>.2?ice:blue,1.07)
    }
  }
}
export function fibonacci(i:number,n:number,rotation:number):V {
  const y=(2*i+1)/n-1
  const xz=Math.sqrt(Math.max(0,1-y*y))
  return pt(xz*Math.cos(i*2.39996323+rotation),y,xz*Math.sin(i*2.39996323+rotation))
}
