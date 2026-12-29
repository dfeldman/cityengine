"""Side-by-side sheets of photo | game pairs for a reader: PER pairs stacked, labelled with the pair number.

  python3 -I tools/pmx-pairs/sheets.py <dir> [per=5] [w=350]
Writes <dir>/sheets/sheet_NN.jpg and <dir>/sheets/index.json (sheet -> [pair number, id, lat, lon, az]).
"""
import json, os, sys
from PIL import Image, ImageDraw

d = sys.argv[1]; kw = dict(a.split('=') for a in sys.argv[2:]); PER = int(kw.get('per', 5)); W = int(kw.get('w', 350)); H = int(W / 1.75)
# aerial=1: IGN ortho | game top-down (aerial/, game-aerial/) instead of photo | game
A = kw.get('aerial') == '1'; PH, GM, SH = ('aerial', 'game-aerial', 'sheets-aerial') if A else ('photo', 'game', 'sheets')
pairs = [p for p in json.load(open(f"{d}/pairs.json")) if os.path.exists(f"{d}/{GM}/{p['id']}.png")]
os.makedirs(f"{d}/{SH}", exist_ok=True); index = {}
for s in range(0, len(pairs), PER):
    grp = pairs[s:s + PER]; sheet = Image.new('RGB', (2 * W + 6, len(grp) * (H + 4)), 'white'); dr = ImageDraw.Draw(sheet)
    for i, p in enumerate(grp):
        y = i * (H + 4)
        sheet.paste(Image.open(f"{d}/{PH}/{p['id']}.jpg").convert('RGB').resize((W, H)), (0, y))
        sheet.paste(Image.open(f"{d}/{GM}/{p['id']}.png").convert('RGB').resize((W, H)), (W + 6, y))
        dr.rectangle((0, y, 26, y + 14), fill='black'); dr.text((3, y + 2), f"{s + i + 1}", fill='yellow')
    name = f"sheet_{s // PER:02d}.jpg"; sheet.save(f"{d}/{SH}/{name}", quality=82)
    index[name] = [[s + i + 1, p['id'], p['lat'], p['lon'], p['az']] for i, p in enumerate(grp)]
json.dump(index, open(f"{d}/{SH}/index.json", 'w'), indent=1)
print(len(pairs), 'pairs in', len(index), 'sheets')
