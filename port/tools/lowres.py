"""lowres.py: a picture for reading, small, and the full one beside it. save(im, "x.jpg") writes x.jpg at most LOW px wide or high (what Claude reads: a full one costs several times the tokens)
and x-full.jpg as taken. A closer look without the full picture:  python3 -I tools/lowres.py crop x-full.jpg out.jpg X Y W H   (in shares of the picture, 0 to 1)"""
import os, sys
LOW = int(os.environ.get('LOWRES', 768))     # px on the longer side; LOWRES=0: only the full picture
def save(im, path, quality=88):
    b, e = os.path.splitext(path); im = im.convert('RGB') if e.lower() in ('.jpg', '.jpeg') else im
    if not LOW or max(im.size) <= LOW: im.save(path, quality=quality); return path
    im.save(b + '-full' + e, quality=quality); k = LOW / max(im.size); im.resize((max(1, round(im.width * k)), max(1, round(im.height * k)))).save(path, quality=80); return f'{path} (small; full: {b}-full{e})'
if __name__ == '__main__' and len(sys.argv) == 8 and sys.argv[1] == 'crop':
    from PIL import Image
    im = Image.open(sys.argv[2]); x, y, w, h = map(float, sys.argv[4:]); c = im.crop((int(x * im.width), int(y * im.height), int((x + w) * im.width), int((y + h) * im.height))); c.thumbnail((LOW or 768, LOW or 768)); c.convert('RGB').save(sys.argv[3], quality=85); print(sys.argv[3], c.size)
