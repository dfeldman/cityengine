import glob,io,sys
from PIL import Image,ImageDraw
n=int(sys.argv[1]); R=[]
for s in sys.argv[2:]:
    f=sorted(glob.glob('/scratch/ce/game/trailer/takes/'+s+'/f*.jpg'))
    if not f: continue
    w=1080//n; a=Image.open(f[0]); h=w*a.height//a.width; r=Image.new('RGB',(1080,h))
    for i in range(n): r.paste(Image.open(f[round(i*(len(f)-1)/(n-1))]).convert('RGB').resize((w-1,h-1)),(i*w,0))
    d=ImageDraw.Draw(r); d.rectangle((0,0,90,11),fill=0); d.text((2,0),s,fill=(255,255,0)); R.append(r)
S=Image.new('RGB',(1080,sum(r.height for r in R))); y=0
for r in R: S.paste(r,(0,y)); y+=r.height
b=io.BytesIO();S.save(b,'JPEG',quality=82);sys.stdout.buffer.write(b.getvalue())
