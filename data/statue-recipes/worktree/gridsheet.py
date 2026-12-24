import sys,json
from PIL import Image,ImageDraw
n=sys.argv[1:]; s=Image.new('RGB',(480*4,480*len(n)))
for r,b in enumerate(n):
    J=json.load(open(b+'.json')); c,S=J['c'],J['S']
    for i in range(4):
        im=Image.open(f'{b}-{i}.png').convert('RGB'); d=ImageDraw.Draw(im); u0=[c[0],c[1],-c[0],-c[1]][i]
        for k in range(-24,40):
            v=k*.5; x=240+(v-u0)/S*480; y=240-(v-c[2])/S*480; col=(220,60,60) if k%2==0 else (90,110,160)
            if 0<=x<480: d.line((x,0,x,480),fill=col); k%2==0 and d.text((x+1,468),f'{v:g}',fill='yellow')
            if 0<=y<480: d.line((0,y,480,y),fill=col); k%2==0 and d.text((1,y),f'{v:g}',fill='yellow')
        d.text((200,2),['front: x right','side(+x): y right','back: -x right','side(-x): -y right'][i],fill='white'); s.paste(im,(i*480,r*480))
s.save('gs.jpg',quality=80); print(s.size)
