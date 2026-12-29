import glob,sys
from PIL import Image,ImageDraw
O='build/live/props/now/'; P=[p for p in sorted(glob.glob(O+'san-francisco-c?.jpg'))+sorted(glob.glob(O+'paris-centre-c?.jpg'))+[O+'low-GP_NOPROPS=0.jpg']]
import os; P=[p for p in P if os.path.exists(p) and os.path.getmtime(p)>float(sys.argv[1])]
W=300; n=(len(P)+2)//3; o=Image.new('RGB',(900,n*190))
for i,p in enumerate(P):
    im=Image.open(p).convert('RGB'); o.paste(im.resize((W,188)),(i%3*W,i//3*190)); ImageDraw.Draw(o).text((i%3*W+4,i//3*190+2),os.path.basename(p)[:-4],fill='yellow')
o.save(O+'sheet3.jpg',quality=80); print([os.path.basename(p) for p in P])
