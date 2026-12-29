# ml1: looks.py OUT NAME... : cut-out and four views of closed skins, two objects a row
import sys,os
from PIL import Image,ImageDraw
B='/scratch/bh/'; o,*N=sys.argv[1:]; C=112; H=150; S=Image.new('RGB',(C*10+10,H*-(-len(N)//2)),'white'); D=ImageDraw.Draw(S)
for i,n in enumerate(N):
    x0=(i%2)*(C*5+10); y=i//2*H; k=n[:-2] if n.endswith('-7') else n
    for d in ('own/cut','k-cut'):
        p=f'{B}{d}/{k}.png'
        if os.path.exists(p): c=Image.open(p).convert('RGBA'); c.thumbnail((C,H)); S.paste(c,(x0,y),c); break
    for j,a in enumerate((180,225,90,0)):
        p=f'{B}pic/{n}/y{a:03d}.png'
        if not os.path.exists(p): p=f'{B}pic/{n}/y{a}.png'
        if os.path.exists(p): c=Image.open(p).convert('RGB'); c.thumbnail((C,H)); S.paste(c,(x0+C*(j+1),y))
    D.text((x0+2,y+1),n,fill='red')
S.save(o,quality=82)
