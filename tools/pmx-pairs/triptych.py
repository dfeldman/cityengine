"""photo | game before | game after rows, for a before/after check on a subset (check/pairs.json with 'n').
  python3 -I tools/pmx-pairs/triptych.py <dir> <out.jpg> [aerial=1] [only=17,18,...] [w=300]"""
import json, sys
from PIL import Image, ImageDraw
d, out = sys.argv[1:3]; kw = dict(a.split('=') for a in sys.argv[3:]); A = kw.get('aerial') == '1'; W = int(kw.get('w', 300)); H = int(W / 1.75)
only = set(map(int, kw['only'].split(','))) if 'only' in kw else None
P = [p for p in json.load(open(f"{d}/pairs.json")) if not only or p['n'] in only]
s = Image.new('RGB', (3 * W + 8, len(P) * (H + 4)), 'white'); dr = ImageDraw.Draw(s)
for i, p in enumerate(P):
    y = i * (H + 4)
    for j, f in enumerate([f"{d}/{'aerial' if A else 'photo'}/{p['id']}.jpg", f"{d}/game{'-aerial' if A else ''}-before/{p['id']}.png", f"{d}/game{'-aerial' if A else ''}/{p['id']}.png"]):
        s.paste(Image.open(f).convert('RGB').resize((W, H)), (j * (W + 4), y))
    dr.rectangle((0, y, 22, y + 13), fill='black'); dr.text((3, y + 1), str(p['n']), fill='yellow')
s.save(out, quality=82)
