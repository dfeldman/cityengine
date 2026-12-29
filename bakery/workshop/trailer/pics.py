# python3 -I pics.py : the eight splash pictures (1280x731) and og.jpg (1200x630) from the takes
import os
from PIL import Image, ImageFont, ImageDraw, ImageEnhance
os.makedirs('out/splash',exist_ok=True)
G=[round(255*(i/255)**(1/1.13)) for i in range(256)]*3
def cut(f,w,h):
    im=Image.open(f'st/{f}.jpg').convert('RGB').point(G); s=max(w/im.width,h/im.height); im=im.resize((round(im.width*s),round(im.height*s)),Image.LANCZOS); x,y=(im.width-w)//2,(im.height-h)//2; return ImageEnhance.Color(im.crop((x,y,x+w,y+h))).enhance(1.05)
for n,f in {'sf-day': 'hd2/gg/f0070', 'sf-dusk': 'hd2/gg2/f0100', 'sf-night': 'pic/sfnight/f0012', 'sf-dawn': 'pic/gg3/f0044', 'paris-day': 'hd2/eiffel/f0070', 'paris-dusk': 'hd2/troca2/f0120', 'paris-night': 'hd2/latin/f0020', 'paris-dawn': 'pic/eiffel3/f0012'}.items(): cut(f,1280,731).save(f'out/splash/{n}.jpg',quality=84,optimize=True,progressive=True)
og=cut('hd2/gg2/f0100',1200,630).convert('RGBA'); t=Image.open('text/title-h.png'); b=t.getbbox(); t=t.crop(b); t=t.resize((760,round(760*t.height/t.width)),Image.LANCZOS); og.alpha_composite(t,(220,60)); og.convert('RGB').save('out/og.jpg',quality=88,optimize=True)
