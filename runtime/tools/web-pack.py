#!/usr/bin/env python3
"""web-pack.py OUT [SOURCE] : the page and the program of the web version, put into the folder where the bake has published its files.

The files that the game reads (OUT/g/files, OUT/g/manifest.json) come from the bake: bakery/bake publish packs --to OUT. Here come
beside them what is declared `page` (runtime/data/files), ride.html, and the program as OUT/g/app-HASH. Uploads nothing.
SOURCE: the checkout with the built program (runtime/build/engine-web); default: this one.
Texts and tables lie there gzip-packed under their plain names. OUT.page.tsv says so, a line for each file: name, content-type,
content-encoding, cache-control; OUT.tsv says it of the bake's files (web-site/serve.mjs and web-upload.sh read both).
Ends with 1 when something is missing. The bake's step `web` cleans and packs its files with one() and put()."""
import gzip, hashlib, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import files

PACKED = {'js', 'wasm', 'json', 'jsonl', 'txt', 'bin', 'html', 'tex', 'md', 'conf', 'tsv', 'glb'}
TEXT = {'json', 'jsonl', 'txt', 'conf', 'html', 'tsv', 'md'}
TYPES = {'html': 'text/html; charset=utf-8', 'js': 'text/javascript; charset=utf-8', 'wasm': 'application/wasm',
         'json': 'application/json', 'png': 'image/png', 'jpg': 'image/jpeg', 'webp': 'image/webp', 'ktx2': 'image/ktx2',
         'glb': 'model/gltf-binary', 'ogg': 'audio/ogg', 'mp3': 'audio/mpeg', 'mp4': 'video/mp4',
         **{k: 'text/plain; charset=utf-8' for k in ('txt', 'md', 'conf', 'tsv')}}
FORMAT = 1   # of g/manifest.json
FOREVER, ASK = 'public, max-age=31536000, immutable', 'private, no-cache'
HOME = rb'/(?:Users|home)/dfeldman'   # a note of where a file was made: nobody reads it
SECRET = re.compile(rb'/(?:Users|home)/\w+|sk-ant-\w{8}|AKIA[0-9A-Z]{12}|BEGIN [A-Z ]*PRIVATE KEY|[\w.]+@(?:gmail|icloud)\.com')
MAIL = re.compile(rb'\s*[(<]?(?<![\w/@.])[\w.+-]{2,40}@[A-Za-z][\w-]{2,30}\.(?:com|org|net|fr|de|io|edu)\b[>)]?')
LICENCE = re.compile(r'(?i)licen[cs]e|ofl|copying')


def ext(name):
    return name.rsplit('.', 1)[-1]


def put(dst, data):
    """Written packed, and only when it differs: an upload by date then sends what is new."""
    if ext(dst) in PACKED:
        data = gzip.compress(data, 6, mtime=0)
    if not (os.path.isfile(dst) and open(dst, 'rb').read() == data):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'wb').write(data)


def one(job):
    """(key, bytes unpacked, hash, private words in it) of a file put in its place."""
    key, dst = job
    data = open(files.bp.source(key), 'rb').read()
    if ext(key) in TEXT:
        data = re.sub(HOME, b'', data)
        if not LICENCE.search(key):
            data = MAIL.sub(b'', data)
    leaks = [w.decode() for w in SECRET.findall(data) if not (LICENCE.search(key) and b'@' in w)][:2] if ext(key) in TEXT | {'js', 'glb', 'bin'} else []
    put(dst, data)
    return key, len(data), hashlib.sha1(data).hexdigest(), leaks


def page_name(key):
    return key.removeprefix('runtime/web-site/').removeprefix('public/')


# What a ride asks for one after another at its start, fetched by the page all at once beforehand: the manifest names it. The
# program reads the manifest from here (engine/src/platform_web.cpp). Not on the first load of a first visit: that one ends at once.
START = """<script>globalThis.rideBase='g/';if(self.crossOriginIsolated)globalThis.rideList=fetch('g/manifest.json').then(r=>{
if(!r.ok)throw Error('g/manifest.json '+r.status);return r.json()}).then(m=>{if(m.format!==%d)throw Error('g/manifest.json is of another format');
globalThis.rideManifest=m;const q=new URLSearchParams(location.search),o=m.maps[q.get('city')]||{};
for(const n of [m.all,o.paths,q.has('ride')&&o.tiles,...o.start||[]])if(n)fetch('g/files/'+n).then(r=>r.arrayBuffer()).catch(()=>0)})</script>""" % FORMAT


def program(built, out):
    """The program under a name with its hash; that name, and private paths left in it."""
    names = sorted(f for f in os.listdir(built) if re.fullmatch(r'cityride(-phone)?(\.\w+)?\.(js|wasm)', f))
    for need in ('cityride.js', 'cityride.wasm', 'cityride-phone.js', 'cityride-phone.wasm'):
        assert need in names, f'{built}/{need} is missing: engine/tools/build-web-far.sh'
    name = 'app-' + hashlib.sha1(b''.join(open(f'{built}/{f}', 'rb').read() for f in names)).hexdigest()[:12]
    for f in os.listdir(out):
        if f.startswith('app-') and not f.startswith(name):
            os.remove(f'{out}/{f}')
    leaks = []
    for f in names:   # (paths of the same length: the program's texts keep their places)
        data = open(f'{built}/{f}', 'rb').read().replace(b'/Users/dfeldman/', b'/repo/kits/home/').replace(b'/home/dfeldman/', b'/repo/on/build/')
        found = re.findall(rb'/(?:Users|home)/(?!(?:web_user|assetkit|avatarkit|cityengine)\b)\w+[\w/.-]*', data)
        leaks += [(f, [x.decode() for x in found[:2]])] if found else []
        put(f"{out}/{f.replace('cityride', name)}", data)
    return name, leaks


def ride_page(built, name):
    page = open(f'{built}/cityride.html').read()
    load = ('<script>if(Module){const t=document.createElement("script");t.src="g/%s"+(globalThis.rideTiny?"-phone":"")+".js?2";'
            'document.body.append(t)}</script>' % name)
    page, n = re.subn(r'<script[^>]*src="?cityride\.js"?[^>]*></script>', lambda m: load, page)
    page, m = re.subn(r'\bModule\s*=\s*\{', "Module={locateFile:f=>f.replace('cityride','g/%s')," % name, page, count=1)
    assert n == m == 1 and page.count('<body>') == 1, 'cityride.html is not as expected (engine/web/shell.html)'
    return page.replace('<body>', '<body>' + START)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out, errors = os.path.abspath(sys.argv[1]), []
    built = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else files.REPO) + '/runtime/build/engine-web'
    if not os.path.isfile(out + '/g/manifest.json'):
        errors.append(f'{out}/g/manifest.json is missing: bakery/bake publish packs --to {out}')
    pages = sorted({k for _, _, ks in files.everything(errors) for k, h in ks.items() if h[0] == 'page'})
    errors += [f'not on this disk: {k}' for k in pages if not os.path.isfile(files.bp.source(k))]
    if errors:
        sys.exit('\n'.join('WEB: ' + e for e in list(dict.fromkeys(errors))[:20]))
    beside = [one((k, f'{out}/{page_name(k)}')) for k in pages]
    name, leaks = program(built, out + '/g')
    put(out + '/ride.html', ride_page(built, name).encode())
    leaks += [(k, w) for k, _, _, w in beside if w]
    ours = sorted([page_name(k) for k in pages] + ['ride.html'] + ['g/' + f for f in os.listdir(out + '/g') if f.startswith(name)])
    files.write(out + '.page.tsv', ['\t'.join((k, TYPES.get(ext(k), 'application/octet-stream'), 'gzip' if ext(k) in PACKED else '', FOREVER if k.startswith('g/') else ASK)) for k in ours])
    print(f"{sum(os.path.getsize(f'{out}/{k}') for k in ours) / 1e6:.1f} MB in {len(ours)} files; program {name}")
    errors += [f'private words in {k}: {w}' for k, w in leaks]
    for e in errors[:20]:
        print('WEB:', e, file=sys.stderr)
    sys.exit(1 if errors else 0)


if __name__ == '__main__':
    main()
