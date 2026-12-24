from bake import *
from collect import fetch, material
def additional():
    for k,n in enumerate(['knitted_fleece','quatrefoil_jacquard_fabric','denim_fabric','brown_leather','snow_01','pine_bark']):
        if not (wd/(n+'_Diffuse.jpg')).exists():material(n)
        c=np.asarray(Image.open(wd/(n+'_Diffuse.jpg')).convert('L').resize((1024,1024),Image.Resampling.LANCZOS),dtype='f')
        ao=np.asarray(Image.open(wd/(n+'_AO.jpg')).convert('L').resize((1024,1024),Image.Resampling.LANCZOS),dtype='f') if (wd/(n+'_AO.jpg')).exists() else 255
        b=np.asarray(Image.open(wd/(n+'_nor_gl.jpg')).convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS),dtype='f').copy()
        b[:,:,2]=np.asarray(Image.open(wd/(n+'_Rough.jpg')).convert('L').resize((1024,1024),Image.Resampling.LANCZOS),dtype='f')
        save(f'surf{6+k}.jpg',(184+(c-c.mean())*min(4,30/max(.001,c.std())))*(.48+.52*ao/255),91)
        save(f'bump{6+k}.jpg',b,92)
    if not (wd/'pine_twig_alpha.jpg').exists():
        import json
        meta=json.loads(fetch('fir_tree_01.json','https://api.polyhaven.com/files/fir_tree_01').read_bytes())
        for m in ['twig_diff','twig_alpha']:
            item=meta[m]['2k']['jpg']
            fetch('pine_'+m+'.jpg',item['url'],item)
    color=Image.open(wd/'pine_twig_diff.jpg').convert('L')
    alpha=Image.open(wd/'pine_twig_alpha.jpg').convert('L')
    # Multi-layer branch silhouette baked from CC0 spruce needles for alpha-tested geometry.
    n=1024
    branch=Image.new('RGBA',(n,n))
    rng=np.random.default_rng(503)
    def twig(x,y,width,angle,scale,light):
        c=rng.choice(3)
        bounds=[(91,116,194,232),(190,132,287,249),(191,10,282,111)][c]
        aa=tuple(int(v*alpha.width/298) for v in bounds)
        mat=np.asarray(color.crop(aa),dtype='f')
        img=Image.fromarray(np.uint8(np.clip(np.stack([mat*light,mat*1.82,mat*.70],axis=-1),0,255)))
        img.putalpha(alpha.crop(aa))
        h=int(width*scale)
        img=img.resize((int(width),h)).rotate(angle,expand=True,resample=Image.Resampling.BICUBIC)
        pos=(int(x-math.sin(math.radians(angle))*h*.39-img.width*.5),int(y-math.cos(math.radians(angle))*h*.39-img.height*.5))
        branch.alpha_composite(img,dest=pos)
    ImageDraw.Draw(branch).line((512,1017,512,86),fill=(62,96,42,255),width=12)
    for j in range(23):
        y=967-j*34
        for side in [-1,1]:
            twig(512,y,300-6.2*j,side*rng.uniform(27,68),rng.uniform(1.06,1.67),rng.uniform(1.2,2.3))
        if j%2==0:twig(512,y,316-6*j,rng.uniform(-24,24),1.1,1.64)
    twig(512,154,131,-3,1.26,1.61)
    c=np.asarray(branch)
    a=c[:,:,3].astype('f')/255
    # Green=opacity, red=variation in albedo, blue=snow on upper needle clusters.
    filled=cv.dilate(a,cv.getStructuringElement(cv.MORPH_ELLIPSE,(11,12)))
    snow=cv.GaussianBlur(filled,(13,13),2.8)
    snow=np.roll(snow,-7,axis=0)
    y,x=np.mgrid[0:1024,0:1024];drift=(np.sin(x*.099+y*.065)+np.cos(x*.03-y*.113))*26
    save('spruce.png',np.stack((c[:,:,0],np.maximum(a*255,snow*132),np.clip(snow*229+drift,0,255)),axis=2))
if __name__=='__main__':additional()
