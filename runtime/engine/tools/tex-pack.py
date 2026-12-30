#!/usr/bin/env python3
"""tex-pack.py SOURCE [builder] : every picture a browser would otherwise encode while riding (godot/src/tex_compress.h), encoded beforehand for both kinds of graphics card, ASTC (phones, Macs) and BC (Windows, Linux):
SOURCE/runtime/build/texweb/{astc,bc}/KEY.tex. SOURCE: a built copy (~/cr-web-web6). Works on the builder; only new or changed pictures are sent and made. web-pack.py takes the whole folder. The scanned surfaces: surf-pack.sh.
RULES: which folders are read, flipped or not, block size, halvings, as the loaders ask on the web (found by matching the keys of real rides, 24 Dec). A key missing in a ride shows in /served as missing: add its folder here."""
import os, re, subprocess, sys
S = os.path.abspath(os.path.expanduser(sys.argv[1])); HOST = sys.argv[2] if len(sys.argv) > 2 else 'builder.internal'; H = os.path.expanduser('~'); HERE = os.path.dirname(os.path.abspath(__file__))
RULES = [('public/props/', 'n', 'astc4', 0), ('public/facades/walls/', 'n', 'astc8', 1), ('public/facades/', 'n', 'astc4', 1), ('kits/assetkit/public/plants/textures/', 'n', 'astc4', 1), ('kits/assetkit/public/trees/textures/', 'n', 'astc4', 1),
  ('public/sftrees/textures/', 'n', 'astc4', 1), ('public/palms/', 'n', 'astc4', 1), ('public/murals/', 'n', 'astc4', 0), ('public/roads/', 'n', 'astc8', 1), ('runtime/assets/signs/', 'n', 'astc4', 0), ('kits/avatarkit/public/mh/tex/hair/', 'n', 'astc4', 0),
  ('runtime/assets/roadsigns/', 'n', 'astc4', 0), ('public/affiches/', 'f', 'astc4', 0), ('runtime/assets/flags/', 'f', 'astc4', 0), ('runtime/assets/', 'f', 'astc4', 0), ('runtime/assets/mosaics/', 'n', 'astc4', 0), ('runtime/assets/litter/', 'n', 'astc4', 0), ('public/rocks/textures/', 'f', 'astc8', 1)]
def fnv(s):
    h = 1469598103934665603
    for c in s.encode(): h = ((h ^ c) * 1099511628211) & (2 ** 64 - 1)
    return '%016x' % h
jobs = []; M = 2 ** 64 - 1
def fnvb(b):
    h = 1469598103934665603
    for c in b: h = ((h ^ c) * 1099511628211) & M
    return str(h)
def raw(k): return open(S + '/' + k if not k.startswith('kits/') else H + '/' + k[5:], 'rb').read()
lines = open(S + '/runtime/build/web/index.txt').read().split('\n')[:-1]; listed = {l.split(' ', 1)[1] for l in lines}
for a, _, fs in os.walk(H + '/avatarkit/public/mh/tex'): lines += [l for l in ('%d kits/%s/%s' % (os.path.getsize(a + '/' + f), a[len(H) + 1:], f) for f in fs if '.lo.' in f) if l.split(' ', 1)[1] not in listed]   # as web-pack.py adds them
for l in lines:
    size, k = l.rstrip('\n').split(' ', 1); d = k[:k.rfind('/') + 1]
    if not re.search(r'\.(png|jpe?g|webp)$', k) or ' ' in k: continue
    for r, flip, fmt, skip in RULES + ([(d, 'n', 'astc4', 0)] if d.startswith('kits/avatarkit/public/mh/tex/') and '.lo.' in k and d != 'kits/avatarkit/public/mh/tex/hair/' else []):   # (the people's small pictures)
        if d == r: jobs.append((fnv('/repo/' + k.replace('kits/', 'kits/home/', 1) + '|0|%s|%s|%s|mobile|s%d' % (size, flip, fmt, skip)), k, flip, fmt, skip))
T = S + '/runtime/build/texweb/'; keys_ = [l.rstrip('\n').split(' ', 1)[1] for l in open(S + '/runtime/build/web/index.txt')]; have = set(keys_); also = []
for k in keys_:   # the people (cast_port.cpp layer()) and the cars' paint (cars_real.h page()): their keys go by the files' contents
    if re.fullmatch(r'runtime/assets/people/p\d+_c\.jpg', k):
        a = k[:-5] + 'a.jpg'; jobs.append((fnvb(raw(k) + (raw(a) if a in have else b'') + b'512astc42'), k, 'n', 'person', 512)); also += [a] if a in have else []
    if re.search(r'/skin_\d\d\.webp$', k): jobs.append((fnvb(raw(k) + b'384astc4'), k, 'n', 'car', 384))
made = {j[0] for j in jobs}; jobs += [(f[:-4], 'runtime/build/texweb/astc/' + f, 'n', 'astc', 0) for f in sorted(os.listdir(T + 'astc')) if f[:-4] not in made and not f.startswith('surf') and len(f) == 20]   # the rooms behind shop windows, as a ride left them (ENGINE_PUT_TEX=1)
new = [j for j in jobs if not all(os.path.isfile(T + c + '/' + j[0] + '.tex') for c in ('astc', 'bc'))]; print('%d pictures, %d to make' % (len(jobs), len(new)))
if '--keys' in sys.argv: [print(*j) for j in jobs]
if not new or '--dry' in sys.argv: sys.exit(0)
run = lambda c, **k: subprocess.run(c, check=True, **k); E = os.path.dirname(HERE)
for base, pick in ((S, lambda k: not k.startswith('kits/')), (H, lambda k: k.startswith('kits/'))):
    f = sorted({k[5 if base == H else 0:] for k in [j[1] for j in new] + (also if new else []) if pick(k)})
    if f: run(['rsync', '-rtL', '--files-from=-', base + '/', HOST + ':texpack/in/' + ('kits/' if base == H else '')], input='\n'.join(f).encode())
run(['rsync', '-rlt', '--delete', '--exclude=/build', '--exclude=/assets', '--exclude=/golden', '--exclude=__pycache__', os.path.dirname(E) + '/', HOST + ':texpack/runtime/'])
sh = r'''cd ~/texpack && mkdir -p o out && E=runtime/engine T=runtime/engine/third_party && export E T
ls $T/astc-encoder/source/astcenc*.cpp $T/libwebp/src/{dec,dsp,utils}/*.c $E/src/image.cpp $E/tools/tex-pack.cpp $(cat extra 2>/dev/null) | grep -v astcenccli | xargs -P 12 -I{} sh -c 'o=o/$(echo {} | tr / _).o; [ $o -nt {} ] || case {} in *.c) cc -O2 -w -I$T/libwebp -I$T/libwebp/src -c {} -o $o;; *) c++ -std=c++20 -O2 -w -DASTCENC_SSE=20 -idirafter /scratch/ce/tools/sysroot/usr/include -I$E/include -I$E/src -I$E/app -Iruntime/base -Iruntime/geo -Iruntime/godot/src -I$T/stb -I$T/sokol -I$T/libwebp/src -I$T/astc-encoder/include -I$T/astc-encoder/source -c {} -o $o;; esac' && c++ o/*.o -o tex-pack -pthread $(ls /scratch/ce/tools/sysroot/usr/lib/x86_64-linux-gnu/libz.* /usr/lib/x86_64-linux-gnu/libz.so.1 2>/dev/null | head -1) && ./tex-pack in out < list'''
run(['ssh', HOST, 'cat > texpack/list'], input=''.join('%s %s %s %s %d\n' % j for j in new).encode()); r = subprocess.run(['ssh', HOST, 'bash -c ' + "'" + sh.replace("'", "'\\''") + "'"], capture_output=True, text=True); print(r.stdout[-1500:], '\n'.join(l for l in r.stderr.split('\n') if re.search('error|undefined', l))[:2500])
if r.returncode and 'pictures,' not in r.stdout: sys.exit(1)
run(['rsync', '-rt', HOST + ':texpack/out/', T]); print({c: len(os.listdir(T + c)) for c in ('astc', 'bc')})
