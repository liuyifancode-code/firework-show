"""Make the original storefronts and paper lamps. No photographs, video frames or online assets."""
from math import sin, cos, tau, pi, exp
from pathlib import Path
import random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

root=Path(__file__).resolve().parents[1]/'art'
fonts=Path('C:/Windows/Fonts')
random.seed(2027)
rng=np.random.default_rng(64)
W,H=512,320
out=Image.new('RGB',(W*8,H*8))
paint=['#241b1c','#461b16','#172931','#1f2126','#882316','#302125']
bronze='#9e5826'
gilt='#e09747'
ruby='#881b0e'
ivory='#ffe3a1'
dark='#210f10'
def stamp(id,im):
    im=im.convert('RGB').resize((W-8,H-8),Image.Resampling.LANCZOS)
    out.paste(Image.fromarray(np.pad(np.asarray(im),((4,4),(4,4),(0,0)),'edge')),(id%8*W,id//8*H))
def shade(im,k=.16,grain=2):
    a=np.array(im,dtype='f')
    h,w=a.shape[:2]
    y,x=np.mgrid[-1:1:complex(h),-1:1:complex(w)]
    a*=1-k*(x*x*.44+y*y*.66)[:,:,None]
    if grain:
        a+=rng.normal(0,grain,(h//2,w//2)).repeat(2,axis=0).repeat(2,axis=1)[:,:,None]
    return Image.fromarray(np.clip(a,0,255).astype('uint8'))
def text(d,s,x,y,fs,color,font='simkai.ttf',stroke=1,outline=None):
    f=ImageFont.truetype(str(fonts/font),fs)
    box=f.getbbox(s)
    d.text((x-(box[0]+box[2])/2,y-(box[1]+box[3])/2),s,fill=color,font=f,stroke_width=stroke,stroke_fill=outline)
def cloud(d,x,y,scale,c,pen=3):
    pts=[]
    for j in range(85):
        a=j*tau/84
        r=scale*(1+.33*sin(5*a))
        pts.append((x+1.7*r*cos(a),y+.83*r*sin(a)))
    d.line(pts,c,pen)
def brocade(d,x,y,k,c):
    for n in range(8):
        a=n*pi/4
        def p(x0,y0):return (x+k*(x0*cos(a)+y0*sin(a)),y+k*(-x0*sin(a)+y0*cos(a)))
        d.line([p(3,0),p(12,5),p(19,0),p(12,-5),p(3,0)],fill=c,width=3)
    d.ellipse((x-4*k,y-4*k,x+4*k,y+4*k),fill=c)
signs=['河頭老街','南 門','懷遠橋','盛世碼頭','呔商宴','水上市集','祈福閣','惠豐湖',
       '棋子烧饼','唐山饹馇','糖炒栗子','蜂蜜麻糖','滦州茶社','糖葫芦','丰南老醋','皮影戏馆',
       '运河酒家','老车柿集','锦绣坊','评剧茶座','手工糖人','丰润糕点','大唐东市','金漆彩绘',
       '灯影戏楼','河头画舫','中码头','湖口码头','迎春纳福','喜乐长安','锦鲤灯市','河头老街']
for i,s in enumerate(signs):
    w,h=896,232
    im=Image.new('RGB',(w,h),paint[i%6] if i not in (0,1,2,3,24) else '#19151a')
    d=ImageDraw.Draw(im)
    for m,c,pen in [(2,bronze,6),(10,gilt,3),(17,bronze,2),(23,'#925231',2)]:
        d.rounded_rectangle((m,m,w-1-m,h-1-m),radius=14,outline=c,width=pen)
    for x in (52,w-52):
        for y in (44,188):brocade(d,x,y,1.17,gilt)
        cloud(d,x,h/2,12,bronze)
    amount=len(s);gap=min(183,690/amount);f=int(min(145,gap*.9))
    for j,letter in enumerate(s):
        a=w/2+(j-(amount-1)/2)*gap
        text(d,letter,a+4,h*.52+5,f,'#10090a',stroke=5)
        text(d,letter,a,h*.50+2,f,'#a9491b',stroke=5)
        text(d,letter,a,h*.49,f,'#ffe397' if i%4!=2 else '#ffedc4',stroke=3)
    d.rectangle((w-97,143,w-65,185),fill='#c52e18',outline=gilt,width=1)
    text(d,'印',w-81,163,26,ivory)
    stamp(i,shade(im,.17,1.7))
for n in range(8):
    im=Image.new('RGB',(512,512),'#44170c')
    d=ImageDraw.Draw(im)
    for j in range(3):
        x=10+167*j
        c=random.choice(['#efa550','#d68339','#fac177','#ef9938','#ffcd85']) if n!=5 else '#0d1c25'
        d.rectangle((x,12,x+155,370),c,outline='#93401a',width=7)
        d.rectangle((x+5,374,x+150,496),fill='#42160f',outline='#9f502c',width=5)
        d.rectangle((x+16,384,x+139,485),outline='#813616',width=4)
        brocade(d,x+77,433,2.12,'#98612a')
        for k in range(6,152,36):
            d.line((x+k,20,x+k,364),dark,6)
        if n%3==0:
            for y in range(23,363,35):
                d.line((x+7,y,x+148,y),dark,5)
                for k in range(4):
                    a=x+24+36*k;d.line((a,y-12,a+12,y,a,y+12,a-12,y,a,y-12),dark,3)
        if n%3==1:
            for y in (32,57,89,275,316,353):
                d.line((x+7,y,x+148,y),dark,8)
            d.ellipse((x+22,130,x+134,246),dark,outline=gilt,width=3)
            text(d,'茶酒福春糖喜糕香'[n],x+75,188,82,ivory)
        if n%3==2:
            for k in range(-7,5):
                a=x+9+k*36
                for yy in range(0,336,84):
                    if a>=x and a+36<x+153:
                        d.line((a,yy+20,a+36,yy+62,a,yy+104),dark,6)
                        d.line((a+36,yy+20,a,yy+62,a+36,yy+104),dark,6)
        for y in (92,273):d.line((x,y,x+154,y),'#44190c',8)
    d.rectangle((2,1,508,510),outline='#30150b',width=11)
    stamp(32+n,shade(im,.38,1.8))

# Three differently decorated paper drums, unrolled around the cylinder.
for k in range(3):
    h,w=512,1024
    y,x=np.mgrid[0:h,0:w]
    rgb=np.array([(255,163,37),(248,56,14),(253,189,74)][k],dtype='f')
    l=(.77+.28*np.sin(pi*y/h))*(.98-.17*np.maximum(0,np.cos(y*.455))**10)
    l*=.98-.105*np.maximum(0,np.cos(x*(32*tau/w)))**30
    im=Image.fromarray(np.clip(l[:,:,None]*rgb,0,255).astype('uint8'))
    d=ImageDraw.Draw(im)
    for v in (19,469):
        d.rectangle((0,v,w,v+24),fill='#922315')
        for i in range(0,w,32):
            d.line((i,v+4,i+25,v+4,i+25,v+19,i+5,v+19,i+5,v+11,i+16,v+11),fill=gilt,width=3)
    for j in range(4):
        x=128+256*j
        for v in (86,425):cloud(d,x,v,22,'#af3b15',5)
        d.ellipse((x-94,151,x+94,354),outline='#ba4015',width=6)
        d.ellipse((x-84,161,x+84,344),outline='#c54914',width=3)
        text(d,['河頭老街','吉祥如意','平安喜乐'][k][j],x,254,134,'#882611' if k!=1 else ivory,stroke=5)
        for v in (165,325):brocade(d,x-111,v,1.06,'#d35213')
    stamp(40+k,im)
# Banks of square lamps built into the sides of the lantern towers.
for row in range(3):
    n=row+3
    im=Image.new('RGB',(n*144,166),'#a71b0b');d=ImageDraw.Draw(im)
    for j in range(n):
        x=j*144
        d.rounded_rectangle((x+11,5,x+134,160),20,'#501205',outline='#ed5e15',width=4)
        d.rounded_rectangle((x+20,15,x+125,146),27,'#f89420',outline='#ffb22a',width=4)
        d.rounded_rectangle((x+25,19,x+120,139),28,'#ffc554')
        d.line((x+31,36,x+31,121),'#ef9328',3)
        d.line((x+115,36,x+115,121),'#ef9328',3)
        cloud(d,x+72,82,18,'#f59420',3)
        brocade(d,x+72,81,1.01,'#dc6718')
        for y in (21,131):
            d.rectangle((x+44,y,x+101,y+5),fill='#ba4a0b')
        d.rectangle((x+5,0,x+10,166),'#6c1409')
    stamp(43+row,shade(im,.09,1))

for k in range(2):
    im=Image.new('RGB',(768,168),'#741514' if not k else '#095455');d=ImageDraw.Draw(im)
    for x in range(0,768,96):
        d.polygon([(x,84),(x+48,24),(x+96,84),(x+48,144)],fill='#0d343c' if not k else '#641e13',outline=gilt,width=4)
        brocade(d,x+48,84,1.88,gilt)
        for y in (21,146):cloud(d,x,y,20,bronze,4)
    for y in (7,15,152,160):d.line((0,y,767,y),gilt,5)
    stamp(46+k,shade(im,.08,1.5))
# Roof tiles and stone spandrels.
for i in range(2):
    im=Image.new('RGB',(512,512),'#282432')
    d=ImageDraw.Draw(im)
    if i==0:
        for v in range(0,512,32):
            for x in range(0,512,32):
                d.rectangle((x,v,x+30,v+28),fill=random.choice(['#495761','#58616b','#464852','#3c494d']))
                d.rectangle((x,v,x+6,v+31),fill='#384245')
                d.line((x+3,v,x+3,v+28),'#7a7e85',3)
                d.line((x+7,v+28,x+30,v+28),'#666b75',2)
    else:
        for v in range(0,512,32):
            for x in range(-64 if v%64 else 0,512,64):
                a=x+(32 if v%64 else 0)
                d.rectangle((a,v,a+60,v+28),random.choice(['#7e7370','#936b57','#947767','#775441','#927565']),outline='#715849')
                d.line((a+2,v+2,a+59,v+2),'#ad846c',2)
    stamp(48+i,shade(im,.03,3.3))
for k in range(4):
    im=Image.new('RGB',(512,384),['#241c1d','#121c2b','#2d2f36','#222637'][k]);d=ImageDraw.Draw(im)
    for r in range(8):
        for j in range(8):
            x,y=j*64,r*48
            d.rectangle((x,y,x+63,y+46),outline='#19212d',width=4)
            if random.random()<.42:
                c=random.choice(['#b58a5f','#98654a','#c4824a','#938c73','#858b93','#75665b'])
                d.rectangle((x+11,y+11,x+54,y+35),c)
                d.line((x+33,y+9,x+33,y+36),'#382928',3)
    stamp(50+k,im)
for k in range(2):
    im=Image.new('RGB',(512,512),'#59332a');d=ImageDraw.Draw(im)
    for j in range(8):
        d.rectangle((j*64,0,j*64+63,511),fill=('#df5d29' if k else '#741c12') if j%2 else '#f1bf80')
        d.line((j*64,0,j*64,511),'#7b4c3d',3)
    for v in (11,482):d.rectangle((0,v,512,v+9),fill='#693218')
    stamp(54+k,shade(im,.19,1.3))
for n,s in enumerate(['糖葫芦','茶坊','灯市','看戏','老字号','夜游船','火树银花','祈福']):
    im=Image.new('RGB',(192,576),'#801809' if n%2 else '#122639')
    d=ImageDraw.Draw(im)
    for i in (5,12,21):
        d.rounded_rectangle((i,i,191-i,575-i),15,outline=gilt,width=3)
    for j,l in enumerate(s):
        text(d,l,96,288+min(147,490/len(s))*(j-(len(s)-1)/2),111,ivory,stroke=3)
    for cy in (45,528):cloud(d,96,cy,13,gilt)
    stamp(56+n,shade(im,.14,1))
out.save(root/'hetou.jpg',quality=96,subsampling=0,optimize=True)
