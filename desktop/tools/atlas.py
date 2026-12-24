"""Generate native contact sheets and selection art from real game framebuffer captures."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import argparse,csv,re
parser=argparse.ArgumentParser()
parser.add_argument('--samples',default='catalog1',help='Output of --styles under .work/native')
parser.add_argument('--places',default='',help='Output of --places under .work/native')
parser.add_argument('--places-only',action='store_true',help='Bake destination thumbnails without touching the fireworks')
args=parser.parse_args()
root=Path(__file__).resolve().parents[2]
inbox=root/'.work/native'/args.samples
out=root/'desktop/art'
if args.places:
    source=root/'.work/native'/args.places
    union=Image.new('RGB',(1280,1440))
    for i in range(7):
        im=Image.open(source/f'location{i}.png').convert('RGB')
        if im.width < 2560 or im.width*9 != im.height*16:
            raise ValueError(f'Expected 2K or better, 16:9 for location{i}')
        if i == 6:
            wide=im.resize((1280,720),Image.Resampling.LANCZOS)
            union.paste(wide.crop((0,180,1280,540)),(0,1080))
        else:
            union.paste(im.resize((640,360),Image.Resampling.LANCZOS),(i%2*640,i//2*360))
    union.save(out/'places.jpg',quality=95,subsampling=0)
    print('Baked seven native location tiles')
if args.places_only:
    if not args.places:parser.error('--places-only requires --places')
    raise SystemExit(0)
catalog=(root/'desktop/catalog.h').read_text('utf8')
entries=catalog.split('items[] = {',1)[1].split('};',1)[0]
names=re.findall(r'^\s*\{L"([^"]+)",L"',entries,re.MULTILINE)
assert len(names)==65
font=ImageFont.truetype('C:/Windows/Fonts/msyh.ttc',18)
def fit(im,center,side):
    x,y=center
    x,y=round(im.width*x),round(im.height*y)
    s=int(im.height*side*.5)
    box=(x-s,y-s,x+s,y+s)
    # Tone down clipped sky at the edge of wide fans by holding the horizon away from the crop.
    return im.crop(box)
def crop(im,k,style):
    tile=fit(im,(.5,.351),.68)
    if k in (5,8,11,13,14,15,16,23):tile=fit(im,(.5,.35),.57)
    if k in (6,18,19,20,21,37,38,41,42,46):tile=fit(im,(.5,.485),.955)
    if k in [17,24,*range(26,35),36]:tile=fit(im,(.5,.604),.46)
    if k in (29,30,31,32,33,34):tile=fit(im,(.5,.694),.25)
    if k==25:tile=fit(im,(.5,.50),.57)
    if k==24:tile=fit(im,(.50,.355),.536)
    if k in (31,33,34):tile=fit(im,(.50,.67),.53)
    if k==35:tile=fit(im,(.50,.419),.425)
    if k in (28,36):tile=fit(im,(.50,.555),.691)
    if k==30:tile=fit(im,(.575,.689),.247)
    if k==38:tile=fit(im,(.50,.386),.776)
    if k in (48,50,52,54,55,57,58,41,42,45,46):tile=fit(im,(.5,.456),.842)
    if k in (49,51,53,56,59,60,61,63,44):tile=fit(im,(.5,.432),.824)
    if k==64:tile=fit(im,(.5,.388),.79)
    if style and k in (0,1,2,3,4,5,7,8,9,10,11,12,13,14,15,16,22,23,39,40,47,62):
        tile=fit(im,(.5,.345),.72)
    if style and k in (24,25,29,30,32,34):tile=fit(im,(.5,.63 if k>25 else .45),.57 if k>25 else .68)
    if k==48:tile=fit(im,(.5,.475),.88)
    return tile
atlas=Image.new('RGB',(16*192,17*192))
info=list(csv.DictReader((inbox/'styles.csv').open(encoding='utf-8-sig')))
assert len(info)==4*len(names)
for k in range(len(names)):
    if k%5==0:sheet=Image.new('RGB',(1612,5*254+66),'#090d18')
    draw=ImageDraw.Draw(sheet)
    if k%5==0:draw.text((15,14),f'花火人间    /    同款花式     {k//5+1:02d}   ·   13',font=ImageFont.truetype('C:/Windows/Fonts/msyh.ttc',25),fill='#ffe1ad')
    for style in range(4):
        item=info[k*4+style]
        assert int(item['id'])==k and item['name']==names[k] and int(item['design'])==style
        im=Image.open(inbox/f'v{k}-{style}.png').convert('RGB')
        tile=crop(im,k,style)
        cell=k+style*65
        thumb=tile.resize((192,192),Image.Resampling.LANCZOS)
        atlas.paste(thumb,(cell%16*192,cell//16*192))
        x,y=style*400+8,(k%5)*254+61
        sheet.paste(im.resize((395,222),Image.Resampling.LANCZOS),(x,y))
        draw.text((x+11,y+224),names[k]+'    /    '+item['description'],font=font,fill='#ffce95' if style==3 else '#e4e6ef')
    if k%5==4:sheet.save(inbox/f'花式{k//5+1:02d}.jpg',quality=95,subsampling=0)
atlas.save(out/'tray.jpg',quality=97,subsampling=0)
atlas.resize((1344,1428),Image.Resampling.LANCZOS).save(inbox/'reel.jpg',quality=94)
print('Baked',len(info),'in-game variants')
