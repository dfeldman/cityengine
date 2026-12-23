# the sheet: the room open, and small in the corner of the 5 m rooms what a window upstairs shows of it with its curtain or blind
import sys
from PIL import Image
d,out,w=sys.argv[1],sys.argv[2],int(sys.argv[3]); ims=[]
def comp(p,ls):
    b=Image.open(f'{d}/{p}_0.png').convert('RGBA'); b.putalpha(255)
    for l in ls: b.alpha_composite(Image.open(f'{d}/{p}_{l}.png').convert('RGBA'))
    return b.convert('RGB')
for p in sys.argv[4:]:
    hall=any(k in p for k in('mall','lobby','theatre','store','hotel','church')); h=int(w*(8.5/12 if hall else .68)); m=comp(p,'12' if hall else '1').resize((w,h),Image.LANCZOS)
    if not hall:
        c=comp(p,'12'); W,H=c.size; c=c.crop((int(W*(.5-.75/5)),int(H*(1-2.75/3.4)),int(W*(.5+.75/5)),int(H*(1-.88/3.4)))); q=int(w*.23); c=c.resize((q,int(q*1.87/1.2)),Image.LANCZOS); f=Image.new('RGB',(c.width+8,c.height+8),(245,243,238)); f.paste(c,(4,4)); m.paste(f,(w-f.width-8,h-f.height-8))
    ims.append(m)
H=max(i.height for i in ims); r=(len(ims)+1)//2; s=Image.new('RGB',(2*w+6,r*(H+6)-6),(20,20,20))
for i,m in enumerate(ims): s.paste(m,(i%2*(w+6),i//2*(H+6)+(H-m.height)//2))
s.save(out,quality=90)
