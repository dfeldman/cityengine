import sys
from PIL import Image
out=sys.argv[1]; T=[]
for f in sys.argv[2:]:
    i=Image.open(f)
    for y in range(0,i.height-10,375):
        for x in range(0,i.width,600):
            c=i.crop((x,y,x+600,y+375))
            if max(e[1] for e in c.getextrema())>8: T.append(c)
S=Image.new('RGB',(480*3,300*((len(T)+2)//3)))
for k,c in enumerate(T): S.paste(c.resize((480,300)),(k%3*480,k//3*300))
S.save(out,quality=85); print(len(T))
