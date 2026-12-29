import os
from PIL import Image
import job
from testing import check, done, few

across, down = job.params["across"], job.params["down"]
names = sorted(n for n in os.listdir(job.folder("tested")) if n.endswith((".png", ".webp")))
sizes = {}
for n in names:
    page = Image.open(os.path.join(job.folder("tested"), n)).convert("RGB")
    sizes[n] = page.size
    w, h = page.width // across, page.height // down
    plain = [(x, y) for y in range(down) for x in range(across) if all(a == b for a, b in page.crop((x * w, y * h, x * w + w, y * h + h)).getextrema())]
    check(f"{n}: something is drawn in every cell", not plain, few(plain))
check("all pages have one size", len(set(sizes.values())) == 1, few(set(sizes.values())))
done()
