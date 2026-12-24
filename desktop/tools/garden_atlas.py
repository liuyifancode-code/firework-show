"""Paint original botanical clusters, architectural glass and ironwork for the park.
Run with Python, Pillow, NumPy. No external models or downloaded art.
"""
from pathlib import Path
from math import sin, cos, pi, tau, sqrt
from random import Random
import numpy as np
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[1] / "art" / "garden.png"
tile, supersampling = 512, 2
canvas = Image.new("RGBA", (4 * tile, 4 * tile))
r = Random(66225)
rnd = r.uniform

def new():
    global im, d
    im = Image.new('RGBA', (tile * supersampling,) * 2)
    d = ImageDraw.Draw(im)

def save(i):
    # Straight alpha preserves edge colour when the hardware generates mipmaps.
    small = im.resize((tile, tile), Image.Resampling.LANCZOS)
    canvas.paste(small, (tile * (i % 4), tile * (i // 4)))

def pts(seq):
    return [(int(x*supersampling),int(y*supersampling)) for x,y in seq]

def seg(seq, c, w=1):
    d.line(pts(seq), fill=c, width=max(1,int(w*supersampling)),joint='curve')

def poly(seq,c):
    d.polygon(pts(seq),fill=c)

def ellipse(x,y,rx,ry,c,outline=None,w=1):
    d.ellipse(pts([(x-rx,y-ry),(x+rx,y+ry)]),fill=c,outline=outline,width=max(1,int(w*supersampling)))

def disk(x,y,radius,c,outline=None,w=1):
    ellipse(x,y,radius,radius,c,outline,w)

def tint(c, k):
    return tuple(int(min(255,max(0,a*k))) for a in c)

def leaf(x,y,a,s,w,col,veins=True):
    dx,dy=cos(a),sin(a)
    def at(u,v):
        return x+dx*u*s-dy*v*w, y+dy*u*s+dx*v*w
    A,B=at(-.42,0),at(.58,0)
    poly([A, at(-.2,.39),at(.03,.48),at(.32,.27),B,at(.29,-.3),at(-.07,-.44),at(-.32,-.31)],col)
    poly([A,at(-.2,.39),at(.03,.48),at(.32,.27),B],tint(col,.74))
    if veins:seg([A,B],tint(col,1.26),.58)

def flower(x,y,s,palette):
    c=tint(r.choice(palette),rnd(.76,1.22))
    n=r.randint(5,8)
    for j in range(n):
        a=tau*j/n
        px,py=x+s*.5*cos(a),y+s*.5*sin(a)
        disk(px,py,.5*s,tint(c,.74+.36*abs(cos(a))))
        leaf(px,py,a+.21,.8*s,.7*s,tint(c,1.15),False)
    for j in range(3):
        disk(x+.27*s*cos(2.1*j),y+.27*s*sin(2.1*j),s*.2,(255,203,85))

foliage=[(123,159,63),(79,139,70),(61,116,79),(128,168,68),(63,139,108),(77,149,66),(98,156,89),(82,135,86)]
petals=[[(248,142,142),(246,81,130),(255,203,193)],[(249,166,64),(255,205,73),(241,99,55)],[(187,125,247),(230,181,254),(131,148,255)],[(241,224,206),(250,216,213),(255,194,95)]]
# The crowns are built from branch sprays distributed over a volume, never full tree billboards.
for k in range(8):
    new()
    shrub=k>=3
    bunches = []
    if not shrub:
        def branch(x,y,a,size,w,levels):
            for j in range(3):
                a+=rnd(-.13,.13)
                xn,yn=x+cos(a)*size/3,y+sin(a)*size/3
                xn=max(36,min(476,xn));yn=max(51,min(481,yn))
                seg([(x,y),(xn,yn)],(87,61,39),max(.85,w*(1-j*.15)))
                x,y=xn,yn
            if levels:
                for side in [-1,1]:
                    branch(x,y,a+side*rnd(.31,.78),size*rnd(.6,.78),w*.593,levels-1)
            if levels<=2:bunches.append((x,y,levels))
        branch(256,520,-pi*.5,131,12,5)
    else:
        for j in range(53):
            x=rnd(25,487)
            h=rnd(.15,.96)*sqrt(max(.01,1-((x-256)/251)**2))
            y=473-h*412
            seg([(256+rnd(-90,90),525),(x,y)],(77,98,50),rnd(1,4))
            bunches.append((x,y,h))
        bunches.sort(key=lambda p:p[1])
    for b,(x,y,h) in enumerate(bunches):
        col=foliage[k]
        extent=rnd(31,64) if shrub else rnd(21,47)
        light=rnd(.72,1.24)*(.56+.41*b/len(bunches)+.34*(1-y/512))
        for j in range(64 if shrub else 47):
            a=rnd(0,tau)
            radius=extent*sqrt(r.random())
            qx=x+cos(a)*radius
            qy=y+sin(a)*radius
            if abs(qx-256)>234 or qy<23:continue
            length=rnd(19,51) if shrub else rnd(14,35)
            leaf(qx,qy,a-.5+rnd(-.62,.62),length,length*rnd(.29,.65),tint(col,light*rnd(.66,1.51)*(.78+.29*j/50)))
        if k>=4 or (k==2 and rnd(0,1)<.38):
            palette=petals[(k-4)%4] if shrub else petals[0]
            for j in range(r.randint(5,14)):
                flower(x+rnd(-31,31),y+rnd(-25,20),rnd(8,19) if shrub else rnd(4,12),palette)
    save(k)

gold=(246,180,76)
light=(255,231,158)
dark=(58,29,28)
silk=(26,51,107)
ruby=(144,43,70)
def polarpoint(rad,a,x=256,y=256):
    return x+rad*cos(a), y+rad*sin(a)
def star(x,y,rad,n,fill,ratio=.37):
    poly([polarpoint(rad*(1 if j%2==0 else ratio),pi*j/n-pi/2,x,y) for j in range(2*n)],fill)
def ribbon(points):
    seg(points,dark,9);seg(points,gold,5);seg([(x-1,y-1) for x,y in points],light,1.37)
def rosette(cx,cy,radius,count,phase,colors):
    for j in range(count):
        a=tau*j/count+phase
        ps=[]
        for i in range(65):
            t=i*tau/64
            rad=radius*(.57+.43*cos(t))
            ps.append(polarpoint(rad,a+.47*tau/count*sin(t),cx,cy))
        poly(ps,colors[j%len(colors)])
        seg(ps,light,radius*.023)
        leaf(*polarpoint(radius*.66,a,cx,cy),a,radius*.53,radius*pi/count*.69,gold,True)
        disk(*polarpoint(radius*.818,a,cx,cy),radius*.024,light)
def rings(radii):
    for rad,color,width in radii:
        disk(256,256,rad,None,color,width)

new()
disk(256,256,255,silk)
for j in range(32):
    a=tau*j/32
    seg([(256,256),polarpoint(238,a)],gold,2.5)
    disk(*polarpoint(228,a),6,light)
rosette(256,256,211,16,0,[(41,157,191),(80,144,248),(156,105,228),(255,115,111)])
rosette(256,256,134,8,pi/8,[(209,51,99),(249,112,70)])
rosette(256,256,82,8,0,[(122,24,71),(229,66,104)])
disk(256,256,30,gold,light,3)
star(256,256,28,8,light)
rings([(254,gold,12),(245,light,3),(217,light,4)])
save(8)
new()
disk(256,256,253,dark,gold,9)
disk(256,256,222,(255,225,159),light,6)
rings([(240,light,3),(201,dark,2),(145,gold,4),(139,dark,1)])
rosette(256,256,124,12,0,[(244,167,84),(229,177,121)])
for i in range(60):
    a=i*tau/60
    seg([polarpoint(215,a),polarpoint(201 if i%5 else 190,a)],dark,2 if i%5 else 7)
    disk(*polarpoint(233,a),2.6,light)
    if i%5==0:star(*polarpoint(173,a),14,4,dark,.43)
# The hands are shaded from the game's own local time.
disk(256,256,18,dark,gold,5)
save(9)
new()
poly([(0,0),(512,0),(512,512),(256,418),(0,512)],silk)
for x in range(512):
    seg([(x,0),(x,511-94*(1-abs(x-256)/256))],tint(silk,.87+.19*sin(x*.048)+.08*sin(x*.089)),1)
for a in [13,32]:
    seg([(a,0),(a,506-a),(256,418-a),(512-a,506-a),(512-a,0)],gold,7 if a==13 else 2)
for i in range(9):star(68+i*47,47,9,4,light)
rosette(256,220,155,8,pi/8,[ruby,silk])
star(256,220,94,8,light,.31)
disk(256,220,23,ruby,gold,6)
star(256,371,31,4,gold,.42)
save(10)
new()
iron=(41,64,76)
for x in [4,256,508]:
    seg([(x,0),(x,512)],iron,15)
for x in [130,382]:
    for s in [-1,1]:
        path=[(x+s*(35+77*sin(i*pi/100)),20+i*4.72) for i in range(101)]
        seg(path,iron,14)
        for y,sgn in [(132,1),(380,-1)]:
            path=[(x+s*(52+cos(t)*(63-t*5)),y+sgn*sin(t)*(63-t*5)) for t in np.linspace(0,9,85)]
            seg(path,iron,11)
            disk(*path[-1],11,gold)
    seg([(x,0),(x,512)],iron,12)
    for y in [43,469]:disk(x,y,14,gold)
    star(x,256,87,4,iron,.38);star(x,256,66,4,gold,.33);disk(x,256,14,light)
for y in [9,504]:seg([(0,y),(512,y)],iron,18)
save(11)

def panel(x0,y0,x1,y1,c,outline=None,w=1):
    d.rectangle(pts([(x0,y0),(x1,y1)]),fill=c,outline=outline,width=int(w*supersampling))
new()
disk(256,139,135,(255,208,113))
ellipse(256,148,241,141,(255,208,113))
panel(15,148,497,512,(252,180,71))
for row in range(7):
    for col in range(6):
        a=20+col*79.2;b=138+row*54
        panel(a+2,b,a+76,b+52,tint((255,189,93),rnd(.67,1.37)),(147,74,31),3)
for i in range(13):
    a=i*pi/12
    seg([(256,147),(256+237*cos(a),147-140*sin(a))],(124,69,38),6)
for x in [19,177,335,493]:
    seg([(x,140),(x,512)],dark,16)
    seg([(x-3,140),(x-3,512)],gold,3)
for y in [140,300,503]:
    seg([(15,y),(497,y)],dark,12)
    seg([(15,y-4),(497,y-4)],light,2)
seg([(256+243*cos(t),146-140*sin(t)) for t in np.linspace(0,pi,60)],dark,15)
disk(256,100,49,ruby,gold,6)
star(256,100,38,6,light,.39)
save(12)
new()
for j in range(24):
    panel(j*22,0,j*22+21,512,tint((94,38,33),rnd(.72,1.31)),dark,1.5)
for x in [128,384]:
    panel(x-117,5,x+117,507,None,gold,6)
    for y in [132,391]:
        panel(x-96,y-87,x+96,y+87,silk,gold,4)
        rosette(x,y,77,8,pi/8,[ruby,silk])
        star(x,y,29,6,light)
    for y in [18,280,495]:
        for j in range(-3,4):disk(x+j*30,y,5,gold,light,1)
    disk(x+83*(1 if x==128 else -1),247,15,dark,gold,5)
save(13)
new()
font=ImageFont.truetype('C:/Windows/Fonts/simhei.ttf',102*supersampling) if Path('C:/Windows/Fonts/simhei.ttf').exists() else ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',101*supersampling)
for j,(words,c) in enumerate([('花间糖屋',ruby),('星愿商店',silk),('云朵茶室',(32,89,89)),('暮光画廊',(92,58,114))]):
    panel(0,j*128,511,j*128+127,c,light,5)
    panel(10,10+j*128,501,118+j*128,None,gold,2.5)
    d.text((256*supersampling,(j*128+61)*supersampling),words,font=font,fill=light,anchor='mm',stroke_width=2,stroke_fill=gold)
    for x in [38,474]:star(x,j*128+64,17,4,light)
save(14)
new()
disk(256,256,253,(59,109,133),light,4)
for j in range(64):
    a=tau*j/64
    seg([polarpoint(245,a),polarpoint(222 if j%4 else 209,a)],light,1 if j%4 else 4)
for j in range(16):
    a=tau*j/16
    star(*polarpoint(197,a+pi/16),11,4,light)
    t=[polarpoint(206 if j%2==0 else 161,a),polarpoint(73,a-.192), (256,256),polarpoint(73,a+.192)]
    poly(t,(249,199,137));poly(t[:3],(173,92,58))
    seg(t+t[:1],light,2)
rings([(248,gold,6),(219,gold,3),(146,(247,182,91),3),(65,light,4)])
disk(256,256,60,silk,gold,6)
rosette(256,256,54,8,0,[ruby])
save(15)
canvas.save(out, optimize=True)
print(out, out.stat().st_size, canvas.size)
