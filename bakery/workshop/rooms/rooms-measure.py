# rooms-measure.py TAG...: brightness (linear, of the picture) of a room against the wall beside it, in the pictures of rooms-shots.sh
import sys,os
from PIL import Image
D=os.path.join(os.path.dirname(os.path.realpath(__file__)),'../../../runtime/build/live/rooms-t/')
B={'san-francisco':{3:((.44,.56,.57,.72),(.40,.42,.64,.45)),4:((.71,.50,.80,.67),(.665,.5,.685,.7))},'paris-centre':{1:((.345,.58,.40,.70),(.24,.55,.31,.70)),2:((.34,.55,.56,.71),(.35,.27,.65,.35)),3:((.40,.55,.60,.70),(.35,.36,.60,.42))}}
def L(im,b):
    w,h=im.size; r=im.crop((int(b[0]*w),int(b[1]*h),int(b[2]*w),int(b[3]*h))).tobytes(); f=lambda v:(v/255)**2.2
    p=[.2126*f(r[i])+.7152*f(r[i+1])+.0722*f(r[i+2]) for i in range(0,len(r),3)]; return sum(p)/len(p), sum(x>.8 for x in p)/len(p)
for t in ('day','dusk','night'):
    for c in B:
        for k,(a,b) in B[c].items():
            o=f'{t:6}{c[:6]:7}{k}'
            for g in sys.argv[1:]:
                f=f'{D}{g}-{c}-{t}-{k}-full.jpg'; f=f if os.path.exists(f) else f.replace('-full','')
                if os.path.exists(f): im=Image.open(f).convert('RGB'); r,cl=L(im,a); w,_=L(im,b); o+=f'   {g}: room {r:.3f} wall {w:.3f} ratio {r/w:.2f} white {cl:.0%}'
            print(o)
