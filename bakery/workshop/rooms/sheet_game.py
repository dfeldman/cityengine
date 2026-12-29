# the ten views of a shoot.py sheet stand two a row: picks some of them, day left, night right -> rooms-game.jpg
import os, sys
from PIL import Image
S = sys.argv[1]; W = 450
def cell(f, i): m = Image.open(f'{S}/{f}.jpg').convert('RGB'); w, h = m.width // 2, m.height // 5; c = m.crop((i % 2 * w, i // 2 * h, i % 2 * w + w, i // 2 * h + h)); return c.resize((W, W * h // w))
R = [('gpd', 'gpn', i) for i in (0, 2, 7, 9)]
if os.path.exists(f'{S}/gsn.jpg'): R += [('gsd', 'gsn', i) for i in (1, 5, 8)]
elif os.path.exists(f'{S}/gsd.jpg'): R += [('gsd', 'gsd', (0, 1)), ('gsd', 'gsd', (2, 3)), ('gsd', 'gsd', (4, 5)), ('gsd', 'gsd', (6, 7)), ('gsd', 'gsd', (8, 9))]
rows = [(cell(a, i[0] if isinstance(i, tuple) else i), cell(b, i[1] if isinstance(i, tuple) else i)) for a, b, i in R]; h = rows[0][0].height
o = Image.new('RGB', (2 * W, h * len(rows)))
for y, (a, b) in enumerate(rows): o.paste(a, (0, y * h)); o.paste(b, (W, y * h))
o.save('build/live/rooms-game.jpg', quality=86); print(o.size)
