"""Build the optional third quick guide using only native game captures."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageOps
from functools import lru_cache
import argparse
cli=argparse.ArgumentParser()
cli.add_argument('park',type=Path)
cli.add_argument('film',type=Path)
cli.add_argument('output',type=Path)
args=cli.parse_args()
dest=args.output
dest.mkdir(exist_ok=True,parents=True)
W,H=2048,2870
page=Image.new('RGB',(W,H),'#0c1324')
d=ImageDraw.Draw(page)
gold,cream,body,dim,line='#ffd492','#fff6e6','#dee6f2','#aebbd3','#364462'
@lru_cache(None)
def font(size,bold):
    return ImageFont.truetype('C:/Windows/Fonts/msyh'+('bd' if bold else '')+'.ttc',size)
def put(x,y,words,size=40,c=body,weight=False,anchor='lm',space=None):
    f=font(size,weight)
    if space is not None:assert d.textlength(words,font=f)<=space,(words,space)
    d.text((x,y),words,font=f,fill=c,anchor=anchor)
def photo(path,x,y,w,h):
    im=ImageOps.fit(Image.open(path).convert('RGB'),(w,h),Image.Resampling.LANCZOS)
    page.paste(im,(x,y))
def key(x,y,txt,w=114):
    d.rounded_rectangle((x,y-37,x+w,y+37),radius=12,fill='#2b2730',outline='#906e45',width=2)
    put(x+w/2,y-2,txt,38,gold,True,'mm',w-19)
def rule(y):
    d.line((90,y,W-90,y),line,2)
def item(x,y,number,headline):
    put(x,y,number,40,gold,True)
    put(x+85,y-3,headline,52,cream,True)
put(94,88,'花火人间    /    场景手册',38,gold,True)
put(1954,88,'WINDOWS     2.4       /       03',32,dim,True,'rm')
rule(154)
put(88,266,'上海迪士尼',112,cream,True)
key(1094,274,'Ctrl + 6',222)
put(1344,273,'直达',41)
key(1504,274,'T')
put(1647,273,'宽图下方右侧',41)
photo(args.park/'lake.png',0,382,W,1110)
put(100,1567,'城堡星愿',61,gold,True)
put(404,1570,'30 秒夜秀',42,cream,True)
put(1948,1570,'双翼花火    /    蓝色星雨    /    玫瑰爱心    /    金冠',36,dim,False,'rm')
rule(1650)
item(94,1735,'01','沿湖去城堡')
item(1050,1735,'02','录下完整夜秀')
photo(args.park/'bridge.png',96,1820,898,504)
photo(args.film/'castle-195.png',1052,1820,898,504)
for x,words in [(96,['站在湖岸，向左或向右走到石桥入口。','按住 Shift + W 跑过桥，沿坡道上行到门廊。','按 N 亲手点火，按 Home 返回观景台。']),
                (1052,['按 T 选夜晚，按 C 选「贴近水面」。','按 G 选「城堡星愿」，按 F8 设为不限时。','选择「逐帧导出」，点击左下角开始导出。'])]:
    for k,t in enumerate(words):put(x,2405+73*k,t,38,body,space=903)
rule(2641)
put(96,2705,'F9  实时开始或保存      /      F10  暂停或续录      /      F12  原图拍照',37,gold,True)
put(96,2791,'录像与照片保存在系统「图片」下的「花火人间」。场景为原创游戏设计，可走到城堡门前。',32,dim)
page.save(dest/'03 上海迪士尼.jpg',quality=95,subsampling=0)
for name,path in [('上海迪士尼',args.film/'castle-86.png'),('上海迪士尼-漫游',args.park/'park-silver.png')]:
    source=Image.open(path).convert('RGB')
    source.save(dest/(name+'.jpg'),quality=96,subsampling=0)
    print(name,source.size)
print('Guide',page.size)
