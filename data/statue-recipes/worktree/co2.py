# rembg's cut, plus and minus outlines drawn by hand (percent of the photograph)
import sys; sys.path.insert(0,'/home/dfeldman/assetkit/tools/img2glb')
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter
import numpy as np
from lib.cutout import _rembg
from rembg import remove
B=Path('/scratch/bh')
ADD={'gl':[[27,79],[35,77.5],[42,73],[46,67],[51,62],[62,61],[70,67],[75,71],[80,76],[86,85],[86,89],[75,92],[60,92.5],[45,91.5],[33,88],[27.5,83]],'mAb':[[19,60],[45,58.5],[60,53],[70,51],[80,51.5],[82,56],[83,61],[88,62],[86,64.5],[80,67.5],[72,69.5],[66,71],[55,70],[40,69.3],[30,69],[20,67]],
'mNa':[[18.5,57],[30,55.5],[45,54],[60,55],[73,56],[77,60.5],[77,64.5],[70,65.5],[72,69.5],[60,70.6],[55,70.6],[47.8,72.6],[40,73.8],[32.5,74.6],[27.5,72.5],[24.5,69],[21.5,68.8],[20.5,64],[18.5,62]],
'mVi':[[22,62],[35,61],[55,62],[70,62],[76,66],[80,73],[82,77.5],[80,81],[70,84.5],[57,87],[48,86],[40,84.5],[28,82],[19,81],[16,78],[16,71],[20,67]]}
SUB={'mVi':[[44.3,30.6],[47.5,30],[53,39.5],[51.2,38.6],[47.2,34.4],[44.5,33.4]],'gl':[[0,79],[25,78],[27.5,83.5],[33,88],[45,91.5],[60,92.5],[75,92],[86,88.5],[90,86],[100,86],[100,100],[0,100]],'mCo':[[72.5,30],[80,30],[80,46],[73.5,46]]}
ADD2={'mVi':[[69,50.5],[72,50],[73.5,48],[71.6,46.5],[71.6,44],[75.5,44],[77,45.8],[79.5,45.6],[82.5,43.8],[84,44.3],[82.8,46.5],[82.3,48.3],[85.3,47.3],[86,50],[84.5,52.7],[81,53.8],[77.3,53.2],[79,51],[78,50],[75.5,51.3],[74,53.5],[72,54.3],[69.5,54]]}
for n in sys.argv[1:]:
    im=Image.open(B/'mir'/f'{n}.jpg').convert('RGB'); im.thumbnail((2048,2048)); W,H=im.size; a=remove(im,session=_rembg()).getchannel('A')
    P=lambda q:[(x*W/100,y*H/100) for x,y in q]
    a=a.point(lambda v:0 if v<90 else min(255,int((v-90)*2.2)))
    if n=='gl': im=im.point([int(255*(v/255)**.7) for v in range(256)]*3)
    if n in ADD: m=Image.new('L',(W,H),0); ImageDraw.Draw(m).polygon(P(ADD[n]),fill=255); m=m.filter(ImageFilter.GaussianBlur(14)).point(lambda v:255 if v>127 else 0).filter(ImageFilter.GaussianBlur(1.2)); a=Image.fromarray(np.maximum(np.array(a),np.array(m)))
    if n in ADD2: m=Image.new('L',(W,H),0); ImageDraw.Draw(m).polygon(P(ADD2[n]),fill=255); a=Image.fromarray(np.maximum(np.array(a),np.array(m.filter(ImageFilter.GaussianBlur(1)))))
    if n in SUB: ImageDraw.Draw(a).polygon(P(SUB[n]),fill=0)
    im.putalpha(a); bb=a.getbbox(); c=im.crop(bb); s=int(max(c.size)*1.12); q=Image.new('RGBA',(s,s),(255,255,255,0)); q.paste(c,((s-c.width)//2,(s-c.height)//2)); w=Image.new('RGBA',(s,s),(255,255,255,255)); w.alpha_composite(q); w.putalpha(q.getchannel('A')); w.resize((1024,1024),Image.LANCZOS).save(B/'cut'/f'{n}.png'); print(n,bb)
