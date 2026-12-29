"""For the pages of letters: glyphs-*.json (one table of letters for each lettering) and scripts.json (whole lines)."""
import os, unicodedata
from PIL import Image
import job
from testing import check, done, few, note

names = [n for n in os.listdir(job.folder("tested")) if n.endswith(".json") and os.path.isfile(os.path.join(job.folder("tested"), n[:-5] + ".png"))]
check("there is a page with its table", names, few(names))
for n in names:
    table, page = job.read("tested", n), Image.open(os.path.join(job.folder("tested"), n[:-5] + ".png"))
    letters = page.getchannel("A") if "A" in page.getbands() else page.convert("L")
    size = table["page"] if "page" in table else [table["w"], table["h"]]
    check(f"{n}: the page is as large as its table says", list(page.size) == size, page.size)
    if "lines" in table:
        boxes = [(text, q[i:i + 4]) for _, text, _, q in table["lines"] for i in range(0, len(q), 6)]
        wrong = [(m, r) for m, rows in table["cities"].items() for r in rows if not 0 <= r[2] < len(table["lines"])]
        check(f"{n}: every shop's line is in the table", not wrong, few(wrong))
        check(f"{n}: every map has shops with a line", all(table["cities"].values()), {m: len(r) for m, r in table["cities"].items()})
    else:
        boxes = [(f"{s['font']} {chr(int(c))}", [g[k] for k in "xywh"]) for s in table["styles"] for c, g in s["glyphs"].items() if "w" in g]
    off = [t for t, (x, y, w, h) in boxes if x < 0 or y < 0 or w <= 0 or h <= 0 or x + w > size[0] or y + h > size[1]]
    check(f"{n}: every letter lies on the page", not off, few(off))
    unseen = [t for t, _ in boxes if unicodedata.category(t[0]) == "Cf"]   # (a name on the map can begin with a joiner: a gap on the sign, no more)
    if unseen:
        note(f"{n}: begins with a character that is not seen", few(ascii(t) for t in unseen))
    empty = [t for t, (x, y, w, h) in boxes if (e := letters.crop((x, y, x + w, y + h)).getextrema())[0] == e[1] and t not in unseen]
    check(f"{n}: every letter is drawn", not empty, f"{len(boxes)} boxes, empty: {few(empty)}")
done()
