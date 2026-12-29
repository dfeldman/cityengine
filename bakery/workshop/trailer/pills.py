# python3 -I pills.py : chyrons, title and end card as see-through pictures in text/ (the game's blue night, amber and white; Avenir Next like the old trailer's captions)
import os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
os.chdir(os.path.dirname(os.path.abspath(__file__))); os.makedirs('text',exist_ok=True)
F='/System/Library/Fonts/Avenir Next.ttc'
def font(size,style):
    for i in range(14):
        f=ImageFont.truetype(F,size,index=i)
        if f.getname()[1]==style: return f
AMBER=(251,176,36); INK=(11,15,36)
def spaced(d,x,y,t,f,fill,gap):
    for c in t: d.text((x,y),c,font=f,fill=fill); x+=d.textlength(c,font=f)+gap
    return x
def wide(d,t,f,gap): return sum(d.textlength(c,font=f)+gap for c in t)-gap
def shadow(im,b=9,k=.75):
    a=im.getchannel('A').filter(ImageFilter.GaussianBlur(b)).point(lambda v:min(255,int(v*1.6*k))); s=Image.new('RGBA',im.size,INK+(0,)); s.putalpha(a); return Image.alpha_composite(s,im)
def chyron(name,sub,title,W,H):
    im=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(im); v=H>W; x=80; y=H-(520 if v else 190); f=font(68,'Bold'); g=font(28,'Demi Bold')
    d.rounded_rectangle((x,y,x+6,y+112),3,fill=AMBER); spaced(d,x+28,y-6,sub.upper(),g,AMBER,6); d.text((x+25,y+30),title,font=f,fill='white'); shadow(im).save(f'text/{name}-{"v" if v else "h"}.png')
def centre(name,rows,W,H,solid=False):
    im=Image.new('RGBA',(W,H),INK+(255,) if solid else (0,0,0,0)); d=ImageDraw.Draw(im); y=H/2-sum(r[2]*1.35 for r in rows)/2
    for t,style,size,col,gap in rows:
        f=font(size,style); w=wide(d,t,f,gap); spaced(d,(W-w)/2,y,t,f,col,gap); y+=size*1.35
    (im if solid else shadow(im,14)).save(f'text/{name}-{"v" if H>W else "h"}.png')
C=[l.strip().split('|') for l in open('cut.txt') if l.strip() and l[0]!='#']
for W,H in ((1920,1080),(1080,1920)):
    v=H>W
    for n,sub,title in {(c[1],c[4],c[5]) for c in C if len(c)>5 and c[5]}: chyron(n,sub,title,W,H)
    centre('title',[('Cycle Dash','Heavy',150 if v else 170,'white',2),('SAN FRANCISCO  ·  PARIS','Demi Bold',38 if v else 44,AMBER,8)],W,H)
    centre('end',[('Cycle Dash','Heavy',140 if v else 160,'white',2),('Play free in your browser','Demi Bold',54 if v else 62,AMBER,1),('dash.dfeldman.org','Demi Bold',46 if v else 52,'white',2)],W,H,True)
