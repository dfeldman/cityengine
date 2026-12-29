# pics.py : the second good picture beside the first, small, names under
import os
from PIL import Image, ImageDraw
from common import *
C = 118; n = 10; T = items(); H = -(-len(T) // n); s = Image.new('RGB', (C * n, (C + 11) * H), 'white'); d = ImageDraw.Draw(s)
for i, x in enumerate(T):
    p = f"{D}/cut/p-{x['name']}.png"; X, Y = i % n * C, i // n * (C + 11); d.text((X + 2, Y + C), x['name'], fill='black')
    if os.path.exists(p): c = Image.open(p).resize((C, C)); s.paste(c, (X, Y), c)
s.save(D + '/pics.jpg', quality=82)
