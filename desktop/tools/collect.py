"""Fetch the CC0 material photos needed for an art rebuild only. The game is offline."""
import requests, hashlib, json, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw
import io
p = Path('.work/native/source')
p.mkdir(exist_ok=True,parents=True)
ua = {'User-Agent':'Huahuo Windows game (CC0 material authoring)'}
def fetch(name,url,info=None):
    file=p/name
    if file.exists():return file
    for attempt in range(3):
        try:
            r=requests.get(url,timeout=(10,65),headers=ua)
            r.raise_for_status()
            buf=r.content
            if info and 'md5' in info:
                assert len(buf)==info['size'] and hashlib.md5(buf).hexdigest()==info['md5']
            file.write_bytes(buf)
            return file
        except Exception as e:
            if attempt==2:print(name,str(e)[:180],flush=True)
            else:time.sleep(1)
def material(n):
    f=fetch(n+'.json','https://api.polyhaven.com/files/'+n)
    if not f:return
    a=json.loads(f.read_bytes())
    if 'tonemapped' in a:
        k=a['tonemapped']
        fetch(n+'.jpg',k['url'],k)
    else:
        for key in ['Diffuse','nor_gl','Rough','AO']:
            v=a.get(key,{}).get('2k',{})
            if 'jpg' in v:fetch(n+'_'+key+'.jpg',v['jpg']['url'],v['jpg'])
    print(n,'finished',flush=True)
materials=['wood_floor_deck','lacquered_cherry_wood','granite_tile_03','rough_wood','rock_face_03','pavement_03']
skies=['qwantani_dusk_1_puresky','qwantani_sunset_puresky','kloofendal_38d_partly_cloudy_puresky','qwantani_moonrise_puresky']
if __name__=='__main__':
    with ThreadPoolExecutor(4) as ex:list(ex.map(material,materials+skies))
    fetch('moon.jpg','https://svs.gsfc.nasa.gov/vis/a000000/a004700/a004720/lroc_color_poles_2k.tif')
    for k,ls in enumerate([materials,skies]):
        page=Image.new('RGB',(1200,900 if k==0 else 1160))
        for i,n in enumerate(ls):
            file=p/(n+('_Diffuse' if not k else '')+'.jpg')
            if file.exists():
                im=Image.open(file)
                im.thumbnail((396,416) if not k else (598,530))
                x,y=(i%3*400,i//3*450) if not k else (i%2*600,i//2*580)
                page.paste(im,(x,y))
                ImageDraw.Draw(page).text((x,y+im.height+4),n)
        page.save(p/f'mat{k}.jpg',quality=93)
