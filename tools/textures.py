"""Bake small environment textures from the CC0 sources described in docs/素材许可.md.
Run under the project Python only if rebuilding art from the original panoramas.
The game and npm build both use the baked files directly.
"""
from pathlib import Path
import math
import cv2 as cv
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
rng=np.random.default_rng(8086)
work=Path('.work/assets')
assets=Path('assets')
Image.MAX_IMAGE_PIXELS=None

def save(name,v,quality=94):
    im=Image.fromarray(np.uint8(np.clip(v,0,255)))
    im.save(assets/(name+'.webp'),method=5,quality=quality,exact=True)
    im.thumbnail((1500,430))
    im.save(work/(name+'.png'))

def skyline():
    # A manually traced matte, in quarter-size crop coordinates.
    a=np.load(work/'skyline.npy').astype('float32')
    p=[(0,197),(13,190),(26,180),(43,198),(43,208),(61,210),(65,226),(74,225),(75,195),(83,196),(84,225),(94,224),(95,202),(121,198),(121,206),(134,206),(134,215),(141,211),(173,211),(183,215),(183,278),(193,276),(195,297),(206,298),(210,230),(230,230),(231,274),(251,273),(254,239),(266,238),(265,171),(273,164),(296,167),(297,306),(331,305),(339,317),(348,279),(367,278),(370,303),(379,303),(382,279),(394,279),(397,307),(412,307),(415,254),(462,251),(462,294),(480,289),(508,289),(511,274),(528,274),(530,298),(549,298),(552,312),(578,313),(581,279),(600,278),(601,312),(614,313),(631,326),(690,321),(710,304),(729,304),(731,267),(747,266),(749,259),(758,259),(763,242),(775,242),(780,260),(788,260),(792,242),(797,214),(802,240),(810,240),(812,253),(823,237),(838,229),(846,232),(846,249),(854,241),(861,238),(877,238),(879,246),(883,223),(885,149),(877,144),(873,134),(876,124),(883,118),(888,117),(888,96),(885,91),(885,84),(889,78),(889,60),(891,53),(891,10),(894,10),(894,55),(896,62),(896,78),(899,84),(899,93),(896,96),(896,117),(904,119),(911,130),(910,142),(901,148),(901,229),(908,220),(918,212),(927,218),(938,216),(944,225),(947,256),(956,255),(965,268),(970,263),(971,209),(992,208),(994,260),(1004,271),(1008,284),(1029,285),(1030,260),(1043,264),(1056,252),(1056,191),(1065,184),(1077,184),(1088,192),(1089,263),(1099,262),(1099,190),(1109,185),(1113,165),(1112,145),(1142,142),(1143,244),(1150,230),(1164,214),(1179,224),(1182,90),(1189,76),(1201,79),(1206,85),(1212,215),(1244,213),(1246,222),(1268,229),(1268,239),(1276,241),(1283,215),(1307,214),(1321,225),(1323,260),(1337,259),(1347,292),(1374,289),(1382,314),(1413,292),(1427,291),(1436,307),(1453,307),(1455,315),(1475,302),(1492,298),(1497,317),(1515,301),(1528,322),(1550,316),(1558,289),(1570,288),(1573,282),(1589,278),(1602,264),(1613,255),(1625,255),(1629,262),(1646,249),(1669,246),(1677,284),(1692,284),(1698,247),(1728,247),(1733,276),(1757,277),(1775,271),(1783,237),(1796,211),(1808,235),(1816,278)]
    h,w=a.shape[:2]
    mask=np.zeros((h,w),np.uint8)
    cv.fillPoly(mask,[np.array(p+[(1816,335),(0,335)],np.int32)*4],255)
    cv.fillPoly(mask,[np.array([(1118,151),(1136,151),(1128,163),(1123,164)],np.int32)*4],0)
    # Compress neon highlights, retain the real window/light pattern, reserve night sky for the sky shader.
    c=np.maximum(a-[.046,.043,.1],0)*np.array([.17,.155,.155],np.float32)
    im=np.uint8(255*np.minimum(1,(c/(.78+c))**.53))
    # Remove the nearby promenade lamp posts from the distant silhouette.
    lamps=np.zeros((h,w),np.uint8)
    for x,y in [(78,321),(166,317),(185,318),(199,318),(218,316),(240,315),(310,309),(351,310),(420,309),(517,304),(649,301),(832,297),(1033,297),(1283,295),(1453,298),(1549,303),(1604,309),(1660,307),(1700,310),(1759,313)]:
        r=6 if y<=304 else 3
        cv.ellipse(lamps,(x*4,y*4),(r*5,r*7),0,0,360,255,-1)
        cv.line(lamps,(x*4,y*4),(x*4,h),255,6)
    im=cv.inpaint(im,lamps,4,cv.INPAINT_TELEA)
    im=cv.addWeighted(im,1.57,cv.GaussianBlur(im,(0,0),2.3),-.57,0)
    im=np.dstack((im,cv.GaussianBlur(mask,(0,0),2)))
    # An uninterrupted line of warm quay lights anchors the waterline.
    im=np.pad(im,((0,27),(0,0),(0,0)))
    im[h-6:]=[7,11,19,255]
    for i in range(950):
        x=int(rng.uniform(0,w)); y=int(h+rng.uniform(-6,22))
        c=rng.choice([[255,166,80,255],[255,222,152,255],[118,175,255,255],[251,247,220,255]])
        cv.line(im,(x-2,y),(x+int(rng.uniform(1,13)),y),c.tolist(),int(rng.integers(1,4)))
    save('bund',cv.resize(im,(6400,1194),interpolation=cv.INTER_AREA),96)

def landscape():
    a=np.asarray(Image.open(work/'shudu_lake.jpg').crop((0,1488,8192,2026)))
    d=a[:,:,2].astype('float32')
    v=np.arange(a.shape[0])[:,None]
    mask=np.clip((144-d)/65,0,1)
    mask=np.maximum(mask,(v>532).astype(float))
    mask=np.maximum.accumulate(mask,axis=0)
    mask[:72,:]=0
    im=np.dstack((a,mask*255))
    save('lake',im)
    # Channel R carries real high-frequency stars, G the cloud banks, B the Milky Way luminance.
    night=np.asarray(Image.open(work/'qwantani_night_puresky.jpg').convert('L').crop((0,0,8192,2048))).astype('float32')
    cloud=np.asarray(Image.open(work/'kloppenheim_07_puresky.jpg').convert('L').crop((0,0,8192,2048))).astype('float32')
    def low(a):
        return cv.resize(cv.GaussianBlur(cv.resize(a,(512,128)),(0,0),4),(8192,2048))
    def flat(a):
        return a-np.mean(a,axis=1,keepdims=True)
    stars=np.maximum(night-cv.GaussianBlur(night,(0,0),1.8)-15,0)
    neb=flat(low(night))
    c=flat(cloud)-flat(low(cloud))*.5
    # Separate channels packed losslessly in grayscale strips to avoid chroma subsampling.
    save('skies',cv.resize(np.vstack((np.clip(stars*3,0,255),np.clip(c*3+95,0,255),np.clip(neb*3+60,0,255))),(4096,3072),interpolation=cv.INTER_AREA),84)

def fbm(n=512,m=4,octaves=7,decay=.57,aspect=1,seed=27):
    """Periodic fractal field. Used for normal map ripples, smoke puffs and mountain erosion."""
    rgen=np.random.default_rng(seed)
    v=np.zeros((n,n),np.float32)
    for i in range(octaves):
        a=m<<i;b=int(a*aspect)
        grid=rgen.standard_normal((b,a)).astype('float32')
        x,y=np.meshgrid(np.arange(n,dtype='f')*(a/n),np.arange(n,dtype='f')*(b/n))
        v+=cv.remap(grid,x,y,cv.INTER_CUBIC,borderMode=cv.BORDER_WRAP)*(decay**i)
    return (v-v.mean())/v.std()

def effects():
    n=512
    y,x=np.mgrid[-1:1:complex(0,n),-1:1:complex(0,n)]
    r=np.hypot(x,y)
    base=fbm(seed=28)
    small=fbm(m=9,octaves=6,decay=.7)
    noise=fbm(m=3,octaves=8,decay=.72,seed=11)
    curl=fbm(seed=82,m=7)
    a=np.clip((.95-r+.06*noise+.043*base)*1.86,0,1)
    b=np.clip((.65+.14*noise+.1*small+.09*curl),0,1)
    save('smoke',(a*b)**1.5*254,92)
    # Directional derivative approximates the water normal field
    waves=fbm(m=8,octaves=5,decay=.59,seed=112,aspect=2)
    dx=(waves-np.roll(waves,2,1))
    dy=(waves-np.roll(waves,2,0))
    save('water',np.dstack((dx/dx.std(),dy/dy.std(),noise))*48+128,96)
    # Baked procedural lunar albedo
    light=fbm(m=6,decay=.56,seed=38)
    l=1-(np.clip((light+.25*noise+.16*small)*.47,0,.56))*.58+.03*small
    for _ in range(700):
        cx,cy=rng.uniform(-1,1,2);w=int(1+rng.random()**4*11)
        cv.circle(l,(int(256*(1+cx)),int(256*(1+cy))),w,float(rng.uniform(.57,1.1)),1)
    save('moon',np.clip(l*.91,0,1)*255)
if __name__=='__main__':
    import sys
    for fn in (skyline,landscape,effects):
        if not sys.argv[1:] or fn.__name__ in sys.argv[1:]:
            fn()
            print(fn.__name__,flush=True)
