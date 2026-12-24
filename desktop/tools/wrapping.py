"""Original foil illustrations for the handheld mode. No third-party packaging or trademarks."""
import math, re, random, functools
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
base=Path(__file__).resolve().parents[2]
fontfile=base/'.work/assets/zhimangxing.ttf'
directory=(base/'desktop/catalog.h').read_text('utf8').split('items[] = {',1)[1].split('};',1)[0]
names=re.findall(r'^\s*\{L"([^"]+)",L"',directory,re.M)
assert len(names)==65
# The last seven swatches are used by the teahouses behind the promenade.
names+=['灯市','浏阳河','春满人间','茶楼','桂花糕','小满','福']
n=512
combined=Image.new('RGB',(n*8,n*9))
tau=math.tau
@functools.lru_cache(None)
def brush(size):
    return ImageFont.truetype(str(fontfile),size)
def colour(color):
    return np.array([int(color[i:i+2],16) for i in (0,2,4)])
y,x=np.mgrid[:n,:n]/n
for i,name in enumerate(names):
    rng=random.Random(185+i)
    schemes=[('c32321','540a17','fa5539'),('16345c','020c22','446cb2'),('27544d','061825','34b1aa'),
             ('82254c','300c30','f25675'),('4f2885','150e3e','7b56c7'),('b35b22','601513','f2943f')]
    s=1 if i==64 else 0 if 25<=i<=35 or i>=65 else (i*7+3)%6
    a,b,wind=map(colour,schemes[s])
    if i>=65:a,b,wind=map(colour,['411913','170b0a','793821'])
    coords=(y*.51+np.hypot(x-.47,y-.24)*.52+.044*np.sin(x*13+y*9))[:,:,None]
    grain=np.random.default_rng(i+807).normal(0,4.2,(n,n,1))
    pic=Image.fromarray(np.clip((1-coords)*a+coords*b+grain,0,255).astype('uint8'))
    d=ImageDraw.Draw(pic,'RGBA')
    gold=(249,191,92);cream=(255,241,190);bronze=(221,143,56)
    def stroke(points,k,c):
        d.line(points,fill=c,width=k,joint='curve')
    for row in range(15):
        for col in range(10):
            cx=col*64-32*(row%2)
            cy=row*38+19
            for j in [13,19,26,32]:
                d.arc((cx-j,cy-j,cx+j,cy+j),188,352,fill=gold+(34,),width=1)
    def spark(cx,cy,r,m,tone):
        for j in range(m):
            phi=tau*j/m+rng.uniform(-.025,.025)
            size=r*rng.uniform(.55,1.03)
            color=gold if j%6 else cream
            if j%3==2:color=tone
            path=[(cx+math.cos(phi)*t*size,cy+math.sin(phi)*t*size+t**3*r*.186)for t in np.linspace(.09,1,13)]
            stroke(path,1+int(j%4==1),color+(rng.randint(97,215),))
            q,w=path[-1]
            rr=rng.uniform(1.4,4.8)
            d.ellipse((q-rr,w-rr,q+rr,w+rr),color+(240,))
    if i<65:
        spark(132,135,108,54,tuple(wind))
        spark(378,99,67,41,cream)
        spark(315,178,115,68,tuple(wind))
        for j in range(6):
            path=[]
            for k in range(0,n+4,4):
                val=394+18*j+25*math.sin(k*.012+j*.81)+8*math.sin(.043*k)+4*math.sin(.094*k)
                path.append((k,val))
            d.polygon(path+[(n,n),(0,n)],fill=tuple(np.uint8(b*.73))+(101,))
            stroke(path,2,gold+(136,))
            stroke([(q,w+5) for q,w in path],1,gold+(83,))
        for j in range(151):
            q,w=rng.randint(4,507),rng.randint(40,463)
            rr=rng.choice([1,1,1,2,3])
            d.ellipse((q-rr,w-rr,q+rr,w+rr),gold+(rng.randint(70,240),))
        d.rounded_rectangle((56,227,456,357),radius=21,fill=tuple(b)+(217,),outline=bronze,width=3)
        d.rounded_rectangle((61,232,451,352),radius=18,outline=gold,width=1)
    for gutter,width in [(10,4),(18,1),(25,2)]:
        d.rectangle((gutter,gutter,n-gutter,n-gutter),outline=gold+(230,),width=width)
    for hx in [1,-1]:
        for hy in [1,-1]:
            stroke([(t if hx>0 else n-t,q if hy>0 else n-q) for t,q in [(13,74),(33,74),(33,34),(66,34),(66,57),(47,57),(47,46),(56,46)]],4,gold)
    title=name.split('·')[-1]
    def word(text,center,width,height,tint):
        f=brush(min(height,round(width/(max(1,len(text))-.17))))
        x0,y0,x1,y1=d.textbbox((0,0),text,font=f)
        origin=(center[0]-(x0+x1)*.5,center[1]-(y0+y1)*.5)
        d.text((origin[0]+2,origin[1]+4),text,font=f,fill=(26,3,4,218),stroke_width=2)
        d.text(origin,text,font=f,fill=tint,stroke_width=1)
    word(title,(256,292 if i<65 else 251),341 if i<65 else 420,113 if i<65 else 241,cream)
    if i<65:
        word('花火人间',(255,446),194,45,gold)
        if i==64:word('浏阳',(83,198),59,39,cream)
    combined.paste(pic,(i%8*n,i//8*n))
combined.save(base/'desktop/art/wrapping.jpg',quality=93,subsampling=0)
combined.crop((0,4096,1024,4608)).save(base/'.work/native/illustrations.jpg',quality=94)
print('Original illustrated labels',len(names),combined.size)

