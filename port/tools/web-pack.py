#!/usr/bin/env python3
"""web-pack.py OUT [SOURCE] : the folder of the web version, ready to serve. Uploads nothing. (web-version.sh makes all that it takes.)

Which files: the declarations alone (port/data/files, files.py): every pack of every city and what is declared `web` go to
OUT/g/data, the `page` ones beside ride.html, the start list of each city into ride.html. No list here.
SOURCE: the checkout with the built program (port/build/engine-web); default: this one.
Texts and tables lie there gzip-packed under their plain names. OUT.tsv says so, a line for each file: name, content-type,
content-encoding, cache-control (web-site/serve.mjs and web-upload.sh read it). Ends with 1 when something is missing."""
import collections, gzip, hashlib, json, os, re, sys
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import files

PACKED = {'js', 'wasm', 'json', 'jsonl', 'txt', 'bin', 'html', 'tex', 'md', 'conf', 'tsv', 'glb'}
TEXT = {'json', 'jsonl', 'txt', 'conf', 'html', 'tsv', 'md'}
TYPES = {'html': 'text/html; charset=utf-8', 'js': 'text/javascript; charset=utf-8', 'wasm': 'application/wasm',
         'json': 'application/json', 'png': 'image/png', 'jpg': 'image/jpeg', 'webp': 'image/webp', 'ktx2': 'image/ktx2',
         'glb': 'model/gltf-binary', 'ogg': 'audio/ogg', 'mp3': 'audio/mpeg', 'mp4': 'video/mp4',
         **{k: 'text/plain; charset=utf-8' for k in ('txt', 'md', 'conf', 'tsv')}}
FOREVER, ASK = 'public, max-age=31536000, immutable', 'private, no-cache'
HOME = rb'/(?:Users|home)/dfeldman'   # a note of where a file was made: nobody reads it
SECRET = re.compile(rb'/(?:Users|home)/\w+|sk-ant-\w{8}|AKIA[0-9A-Z]{12}|BEGIN [A-Z ]*PRIVATE KEY|[\w.]+@(?:gmail|icloud)\.com')
MAIL = re.compile(rb'\s*[(<]?(?<![\w/@.])[\w.+-]{2,40}@[A-Za-z][\w-]{2,30}\.(?:com|org|net|fr|de|io|edu)\b[>)]?')
LICENCE = re.compile(r'(?i)licen[cs]e|ofl|copying')
INDEX = 'port/build/web/index.txt'
TILE = re.compile(r'/v3/-?\d+_-?\d+\.')   # only ever read, never asked for by name: not in the index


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
    return key.removeprefix('port/web-site/').removeprefix('public/')


def start_script(have, errors):
    """What a ride asks for one after another at its start, fetched by the page all at once beforehand."""
    lists = {}
    for city in files.cities():
        lists[city] = files.start_list(city, errors)
        errors += [f'{city}: in the start list, but not packed: {k}' for k in lists[city] if k not in have]
    return ("<script>{const L=%s,q=new URLSearchParams(location.search).get('city');for(const k of L[q]||[])"
            "fetch('g/data/'+k+'?b='+rideStamp).then(r=>r.arrayBuffer()).catch(()=>0)}</script>" % json.dumps(lists, separators=(',', ':')))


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


def ride_page(built, name, stamp, start):
    page = open(f'{built}/cityride.html').read()
    load = ('<script>if(Module){const t=document.createElement("script");t.src="g/%s"+(globalThis.rideTiny?"-phone":"")+".js?2";'
            'document.body.append(t)}</script>' % name)
    page, n = re.subn(r'<script[^>]*src="?cityride\.js"?[^>]*></script>', lambda m: load, page)
    page, m = re.subn(r'\bModule\s*=\s*\{', "Module={locateFile:f=>f.replace('cityride','g/%s')," % name, page, count=1)
    assert n == m == 1 and page.count('<body>') == 1, 'cityride.html is not as expected (engine/web/shell.html)'
    return page.replace('<body>', f"<body><script>globalThis.rideStamp='{stamp}';globalThis.rideBase='g/'</script>{start}")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    built = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else files.REPO) + '/port/build/engine-web'
    data, errors = out + '/g/data/', []
    keys = files.web_files(errors) - {INDEX}
    pages = {k for _, _, ks in files.everything(errors) for k, h in ks.items() if h[0] == 'page'}
    errors += [f'not on this disk: {k}' for k in sorted(keys | pages) if not os.path.isfile(files.bp.source(k))]
    if errors:
        sys.exit('\n'.join('WEB: ' + e for e in list(dict.fromkeys(errors))[:20]))
    with ProcessPoolExecutor(4) as pool:
        done = list(pool.map(one, [(k, data + k) for k in sorted(keys)], chunksize=64))
        beside = list(pool.map(one, [(k, f'{out}/{page_name(k)}') for k in sorted(pages)]))
    put(data + INDEX, ''.join(f'{n} {k}\n' for k, n, *_ in done if not TILE.search(k)).encode())   # sizes as packed here
    stamp = hashlib.sha1(''.join(h for _, _, h, _ in done).encode()).hexdigest()[:12]
    name, leaks = program(built, out + '/g')
    put(out + '/ride.html', ride_page(built, name, stamp, start_script(keys | {INDEX}, errors)).encode())
    leaks += [(k, w) for k, _, _, w in done + beside if w]

    want = {'g/data/' + k for k in keys | {INDEX}} | {page_name(k) for k in pages} | {'ride.html'}
    size, rows = collections.Counter(), []
    for d, _, names in os.walk(out):
        for f in names:
            path = f'{d}/{f}'
            key = path[len(out) + 1:]
            if key not in want and not key.startswith('g/' + name):   # left from another time
                os.remove(path)
                continue
            rows.append('\t'.join((key, TYPES.get(ext(key), 'application/octet-stream'), 'gzip' if ext(key) in PACKED else '', FOREVER if key.startswith('g/') else ASK)))
            size['/'.join(key.split('/')[:4])] += os.path.getsize(path)
    files.write(out + '.tsv', sorted(rows))
    print(f'{sum(size.values()) / 1e6:.1f} MB in {len(rows)} files; data {stamp}, program {name}')
    print(', '.join(f'{k} {v / 1e6:.0f}' for k, v in size.most_common(8)))
    errors += [f'private words in {k}: {w}' for k, w in leaks]
    for e in errors[:20]:
        print('WEB:', e, file=sys.stderr)
    sys.exit(1 if errors else 0)


if __name__ == '__main__':
    main()
