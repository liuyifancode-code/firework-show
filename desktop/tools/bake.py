"""Create the photographs, signal textures and calligraphic marks in the Windows edition.
See docs/桌面版素材.md. This is an optional art pass. The build ships its baked results.
"""
from pathlib import Path
import numpy as np
import cv2 as cv
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageOps
import math, sys
Image.MAX_IMAGE_PIXELS=None
wd=Path('.work/native/source')
old=Path('.work/assets')
out=Path('desktop/art')
out.mkdir(exist_ok=True,parents=True)
def save(n,a,quality=95):
    if not isinstance(a,Image.Image):a=Image.fromarray(np.clip(a,0,255).astype('uint8'))
    if n.endswith('png'):a.save(out/n,optimize=True)
    else:a.save(out/n,quality=quality,subsampling=0)
def logos():
    font=ImageFont.truetype(str(old/'zhimangxing.ttf'),225)
    layer=Image.new('L',(1130,365))
    d=ImageDraw.Draw(layer)
    for i,(x,y,scale) in enumerate([(0,36,1.13),(243,61,1.03),(454,35,1.21),(719,68,1.02)]):
        d.text((x,y),'花火人间'[i],font=ImageFont.truetype(str(old/'zhimangxing.ttf'),int(222*scale)),fill=255)
    layer=layer.crop(layer.getbbox())
    h,w=np.asarray(layer).shape
    grain=np.random.default_rng(77).normal(0,9,(h,w,1))
    ramp=np.linspace([255,249,227],[240,183,110],h)[:,None,:]+grain
    logo=Image.fromarray(np.uint8(np.clip(ramp,0,255))); logo.putalpha(layer)
    save('logo.png',logo)
    icon=Image.new('RGBA',(512,512))
    d=ImageDraw.Draw(icon)
    for i in range(30): d.rounded_rectangle((i,i,511-i,511-i),radius=115-i,fill=('#090f21' if i>6 else '#ba7b41'))
    for i in range(60):
        a=math.tau*i/60+.05
        r=[190,131,164,105][i%4]
        end=244+math.sin(a)*r
        c=['#ffbf62','#faf6c9','#ff8648','#ffecab'][i%4]
        pts=[(256+math.cos(a)*q*r,228+math.sin(a)*r*q+q**4*38) for q in np.linspace(.18,1,18)]
        d.line(pts,fill=c,width=4 if i%2==0 else 2)
        x,y=pts[-1];d.ellipse((x-6,y-6,x+6,y+6),fill=c)
    d.line((256,228,256,459),fill='#ffe597',width=6)
    d.ellipse((236,208,276,248),fill='#fff7d8')
    icon.save(out/'huahuo.ico',sizes=[(k,k) for k in (16,24,32,48,64,96,128,256)])
def terrain():
    for name in ['bund','lake','alpine']:
        a=Image.open('assets/'+name+'.webp').convert('RGBA')
        c=np.asarray(a.convert('RGB'))
        alpha=a.getchannel('A')
        if name=='bund':
            c=cv.addWeighted(c,1.58,cv.GaussianBlur(c,(0,0),2),-.58,0)
        save(name+'.jpg',c,96)
        save(name+'_a.png',alpha)
def skies():
    # Reproject NASA's cylindrical near side to a physical disc.
    img=np.asarray(Image.open(wd/'moon.jpg').convert('L'));h,w=img.shape
    y,x=np.mgrid[-1:1:512j,-1:1:512j].astype('f')
    z=np.sqrt(np.clip(1-x*x-y*y,0,1))
    moon=cv.remap(img,(np.arctan2(x,z)/math.tau+.50)*w,(np.arcsin(y)/math.pi+.50)*h,cv.INTER_CUBIC)
    save('moon.jpg',cv.addWeighted(moon,2,cv.GaussianBlur(moon,(0,0),2),-1,0),98)
    night=np.array(Image.open(old/'qwantani_night_puresky.jpg').crop((0,0,8192,2048)).convert('L'),dtype='f')
    small=cv.GaussianBlur(night,(0,0),1.55)
    large=cv.resize(cv.GaussianBlur(cv.resize(night,(384,96)),(0,0),6),(8192,2048))
    m=large.mean(axis=1,keepdims=True)
    neb=np.clip((large-m)*2.35+61,0,255)
    high=np.clip((night-small-14)*3.8,0,255)
    av=np.clip((night-large)*.42+neb*.78+high*1.12,0,255)
    save('galaxy.jpg',av,94)
    del night,small,large,high,av
    day=Image.open(wd/'kloofendal_38d_partly_cloudy_puresky.jpg').crop((0,0,8192,2048))
    save('day.jpg',day.resize((6144,1536),Image.Resampling.LANCZOS),94)
    c=np.asarray(Image.open(old/'kloppenheim_07_puresky.jpg').crop((0,0,8192,2048)).convert('L'),dtype='f')
    c=c-c.mean(axis=1,keepdims=True)
    save('clouds.jpg',cv.resize(c*3+106,(4096,1024),interpolation=cv.INTER_AREA))
    dusk=Image.open(wd/'qwantani_sunset_puresky.jpg').crop((0,0,8192,2048))
    save('dusk.jpg',dusk.resize((4096,1024),Image.Resampling.LANCZOS),92)
def materials():
    for i,n in enumerate(['wood_floor_deck','lacquered_cherry_wood','granite_tile_03','rough_wood','rock_face_03','pavement_03']):
        def load(t,k=3):
            a=Image.open(wd/(n+'_'+t+'.jpg')).convert('RGB' if k==3 else 'L')
            return np.array(a.resize((1024,1024),Image.Resampling.LANCZOS),dtype='f')
        color=load('Diffuse')
        ao=load('AO',1)
        save('surf%d.jpg'%i,color*(.25+.75*ao[:,:,None]/255),93)
        normal=load('nor_gl')
        normal[:,:,2]=load('Rough',1)
        save('bump%d.jpg'%i,normal,95)
def field():
    # Spectral slope field. Independent length scales are sampled at different speeds on the GPU.
    rng=np.random.default_rng(394)
    m=1024
    y,x=np.meshgrid(np.fft.fftfreq(m)*m,np.fft.fftfreq(m)*m)
    def band(fx,fy,peak,b):
        r=np.hypot(x*fx,y*fy).clip(.01)
        spec=np.exp(-.5*(peak/r)**2)/(r**b)
        fn=np.fft.ifft2(np.fft.fft2(rng.standard_normal((m,m)))*spec).real
        return fn/fn.std()
    h=band(1,.58,8,2.31)+.32*band(1,1,18,2.26)
    waves=[]
    for ax in [1,0]:
        v=np.roll(h,-1,ax)-np.roll(h,1,ax)
        waves.append(v/v.std())
    save('sea.jpg',np.stack(waves+[h],axis=2)*43+127,97)
    save('noise.jpg',np.stack([band(1,1,4,1.61),band(1,1,11,1.46),band(1,1,22,1.49)],axis=2)*43+127,97)
if __name__=='__main__':
    for func in [logos,terrain,field,skies,materials]:
        if len(sys.argv)<2 or func.__name__ in sys.argv:
            func()
            print(func.__name__,flush=True)

