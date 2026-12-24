# contact sheet of candidate photos: key index label ...   (reads gen/geo.json, gen/pre.json, gen/cat.json)
import json,io,sys,time,os,urllib.request
from PIL import Image,ImageDraw,ImageOps
S='/private/tmp/claude-501/s/488744139080/scratchpad/gen/'; D={}
for f in('cat','pre','geo'):
    if os.path.exists(S+f+'.json'): D.update(json.load(open(S+f+'.json')))
A=[a.rsplit(':',1) for a in sys.argv[2:]]; n=len(A); s=Image.new('RGB',(7*180,-(-n//7)*240)); d=ImageDraw.Draw(s); os.makedirs(S+'th',exist_ok=True)
for i,(k,j) in enumerate(A):
    r=D[k][int(j)]; o=S+f'th/{k}-{j}.jpg'
    if not os.path.exists(o):
        for t in range(4):
            try: open(o,'wb').write(urllib.request.urlopen(urllib.request.Request(r['thumb'],headers={'User-Agent':'statue-check/1.0'}),timeout=60).read()); break
            except Exception as e: time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 15)+2)
        time.sleep(1)
    try: im=ImageOps.exif_transpose(Image.open(o)).convert('RGB'); im.thumbnail((178,238)); s.paste(im,(i%7*180,i//7*240)); d.text((i%7*180+4,i//7*240+4),f'{k[-8:]}:{j}',fill='red')
    except Exception as e: print(k,j,e)
    print(k,j,r['file'][5:70],r['lic'],r['by'][:18])
s.save(S+sys.argv[1],quality=80)
