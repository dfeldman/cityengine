import sys
from PIL import Image,ImageChops
rows=[]
for nm in sys.argv[2:]:
    ims=[Image.open(f'film/film_{nm}_{i}.png').convert('RGB') for i in range(6)]; W,H=ims[0].size; sm=[i.convert('L').resize((W//10,H//10),Image.BOX) for i in ims]; cs=[]
    for k in range(6):
        a=ImageChops.difference(sm[k],sm[(k+2)%6]); b=ImageChops.difference(sm[k],sm[(k+4)%6]); d=ImageChops.darker(a,b); w,h=d.size; px=d.load(); col=[sum(px[x,y]>18 for y in range(h//5,h)) for x in range(w)]; run=[sum(col[max(0,x-6):x+7]) for x in range(w)]; m=max(run); cs.append((run.index(m)*10,m))
    print(nm,(W,H),cs); w=int(H*.55); r=Image.new('RGB',(900,int(150*H/w)))
    for i,(c,_) in enumerate(cs):
        x=min(max(0,c-w//2),W-w); r.paste(ims[i].crop((x,0,x+w,H)).resize((150,r.size[1]),Image.LANCZOS),(150*i,0))
    rows.append(r)
o=Image.new('RGB',(900,sum(r.size[1] for r in rows))); y=0
for r in rows: o.paste(r,(0,y)); y+=r.size[1]
o.save(sys.argv[1],quality=86)
