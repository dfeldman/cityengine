# sheet.py [NAME...] : contact sheets sheets/01.jpg ... : a row an object: picture, three views Hunyuan, three views Trellis (thinned game mesh), triangles raw / closed / game
import json, os, sys
from PIL import Image, ImageDraw
from common import *
C, N = 126, 8; T = [x for x in items(sys.argv[1:]) if os.path.exists(f"{B}/cut/p-{x['name']}.png")]; os.makedirs(D + '/sheets', exist_ok=True)
rows = [(x, s) for x in T for s in ('', '_2') if not s or any(os.path.exists(f"{D}/view/p-{x['name']}_2-{e}.json") for e in ('huny', 'trel'))]
rows = [r for r in rows if any(os.path.exists(f"{D}/view/p-{r[0]['name']}{r[1]}-{e}.json") for e in ('huny', 'trel'))]
for p in range(0, len(rows), N):
    R = rows[p:p + N]; sh = Image.new('RGB', (C * 7, (C + 16) * len(R)), 'white'); d = ImageDraw.Draw(sh)
    for i, (x, s) in enumerate(R):
        y = i * (C + 16); n = 'p-' + x['name'] + s; c = Image.open(f'{B}/cut/{n}.png').resize((C, C)); sh.paste(c, (0, y + 14), c); d.text((3, y + 1), f"{x['name']}{s} {x['h']} m", fill='red')
        for e, q in (('huny', 1), ('trel', 4)):
            if not os.path.exists(f'{D}/view/{n}-{e}.json'): d.text((q * C + 3, y + 1), e + ': none', fill='gray'); continue
            j = json.load(open(f'{D}/view/{n}-{e}.json')); d.text((q * C + 90, y + 1), f"{e}: {j['raw']:,} / {j['closed']:,} / {j['game']:,}", fill='black')
            for v, a in enumerate((180, 300, 60)): sh.paste(Image.open(f'{D}/view/{n}-{e}/{a:03d}.png').convert('RGB').resize((C, C)), ((q + v) * C, y + 14))
    sh.save(f'{D}/sheets/{p // N + 1:02d}.jpg', quality=82)
print('SHEETS', (len(rows) + N - 1) // N, len(rows), 'rows', flush=True)
