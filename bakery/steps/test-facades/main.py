import os
from PIL import Image
import job
from testing import check, done, few

tested, table = job.folder("tested"), job.read("tested", "atlas.json")
sheet = Image.open(os.path.join(tested, "atlas.png")).convert("RGBA")
wide, high = sheet.size
check("the sheet is as wide as its table says", wide == table["size"], f"{wide} x {high}")
off, plain = [], []
for name, cells in table["elements"].items():
    for i, c in enumerate(cells):
        box = [round(v) for v in (c["u0"] * wide, c["v0"] * high, c["u1"] * wide, c["v1"] * high)]
        if not (0 <= box[0] < box[2] <= wide and 0 <= box[1] < box[3] <= high):
            off.append(f"{name} {i}")
        elif all(low == top for low, top in sheet.crop(box).getextrema()):
            plain.append(f"{name} {i}")
check("every cell lies on the sheet", not off, few(off))
check("something is drawn in every cell", not plain, few(plain))
gone, flat = [], []
for name, path in table["walls"].items():
    p = os.path.join(tested, path)
    if not os.path.isfile(p):
        gone.append(path)
    elif all(low == top for low, top in Image.open(p).convert("RGB").getextrema()):
        flat.append(path)
check("every wall in the table has its picture", not gone, few(gone))
check("no wall is one flat colour", not flat, few(flat))
done()
