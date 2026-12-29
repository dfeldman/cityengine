# big.py OUT WIDTH CELL i[@crop] ...
import json,subprocess,time,sys,os
from PIL import Image,ImageDraw,ImageOps
Image.MAX_IMAGE_PIXELS=None
d=list(json.load(open('dl/list.json')).items()); out,cell=sys.argv[1],int(sys.argv[2]); ims=[]
os.makedirs('dl/full',exist_ok=True)
for a in sys.argv[3:]:
    i,_,c=a.partition('@'); f=f'dl/full/{i}.jpg'
    if not os.path.exists(f):
        subprocess.run(["curl","-sfL","--max-time","120","-A","photo-research-script/0.1","-o",f,d[int(i)][1]['url'].split('?')[0]]); time.sleep(1.5)
    im=ImageOps.exif_transpose(Image.open(f)).convert('RGB')
    if c: x=[float(v) for v in c.split(',')]; im=im.crop((int(x[0]*im.width),int(x[1]*im.height),int(x[2]*im.width),int(x[3]*im.height)))
    sz=im.size; im.thumbnail((cell,cell)); ims.append((i,im,sz))
n=min(3,len(ims)); sh=Image.new('RGB',(cell*n,cell*((len(ims)+n-1)//n)),'white'); dr=ImageDraw.Draw(sh)
for k,(i,im,sz) in enumerate(ims):
    x,y=k%n*cell,k//n*cell; sh.paste(im,(x,y)); dr.rectangle((x,y,x+100,y+12),fill='yellow'); dr.text((x+2,y),f'{i} {sz[0]}x{sz[1]}',fill='red')
sh.save(out,quality=82)
