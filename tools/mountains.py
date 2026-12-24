"""Bake the alpine skyline from an eroded procedural height field (no panorama)."""
import numpy as np
import cv2 as cv
from PIL import Image
from textures import save
w,h,d = 6144,1160,1190
rng = np.random.default_rng(4034)
def layer(xcount,ycount):
    grid=rng.standard_normal((ycount,xcount)).astype('float32')
    x,y=np.meshgrid(np.arange(w,dtype='f')*(xcount/w),np.arange(d,dtype='f')*(ycount/d))
    return cv.remap(grid,x,y,cv.INTER_CUBIC,borderMode=cv.BORDER_WRAP)
def render():
    x=np.arange(w).astype('float32')
    rim=np.interp(x,[0,380,603,996,1230,1510,1643,1850,2115,2350,2692,2810,2960,3310,3575,3690,3920,4200,4750,4835,4980,5240,5740,5990,6144],
        [480,690,650,755,589,510,690,640,970,619,420,522,476,280,460,340,539,790,550,670,620,730,380,520,480]).astype('float32')
    z=np.arange(d,dtype='f')[:,None]
    q=layer(15,4)*57
    r=layer(26,10)
    tex=np.zeros_like(r)
    for j in range(8):
        noise=layer(36<<j,8<<j)
        tex+=np.abs(noise)*(.55**j)
    mid=270+q
    ridge=rim[None,:]+65*q/55-np.abs((z-mid-r*26)*1.02)
    lower=(rim*.5)[None,:]-np.abs(z-698-q*.3)*.93
    field=np.maximum(ridge,lower)+85*(1.25-tex)
    field*=1-np.maximum(0,z-760)/430
    field+=23*layer(46,26)-20
    fy,fx=np.gradient(field)
    slope=np.sqrt(1+fx*fx+fy*fy)
    ndl=(1.18-fx*.72+fy*.38)/slope
    snowline=np.clip((field+q-160)/270,0,1)
    snow=np.clip((1/slope-.165+snowline*.23+(tex-1.3)*.085)*4,0,1)*snowline
    # Rock faces have long, ridged shadows as well as local occlusion.
    shadow=np.minimum.accumulate((x[None,:]*.32-field),axis=1)+field-x[None,:]*.32
    exposure=np.clip(1+shadow/125,.18,1)
    light=np.clip(ndl*.9,.06,1)*exposure
    lum=(.102+snow*.88)*(.31+.78*light)
    result=np.zeros((h,w,4),np.uint8)
    top=np.zeros(w,np.int32)
    old=np.zeros((w,3))
    for j in range(d):
        t=j/d
        y=np.clip(field[j],0,h-1).astype(int)
        v=np.clip(lum[j],0,1)
        mist=.18*(1-t)**1.5
        rgb=np.uint8(np.clip((v[:,None]*np.array([.77,.90,1.02])+np.array([.44,.69,1.1])*mist)*(1.1-.66*t)*255,0,255))
        width=top-y
        for i in range(1,min(38,int(width.max()))+1):
            idx=np.flatnonzero(width>=i)
            result[y[idx]+i,idx,:3]=rgb[idx]
            result[y[idx]+i,idx,3]=255
        result[y,np.arange(w),:3]=rgb
        result[y,np.arange(w),3]=255
        top=y
        old=rgb
    v=np.maximum.accumulate(result[::-1,:,3],axis=0)[::-1]
    result[:,:,3]=v
    save('alpine',result[::-1],92)
if __name__=='__main__': render()
