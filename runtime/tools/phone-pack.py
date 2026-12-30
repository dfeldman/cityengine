#!/usr/bin/env python3
"""phone-pack.py OUT.zip — everything the phone's first test reads, in one data pack (basic, San Francisco): whole folders, links followed, plus the kit files a logged ride asked for.
   build/ios/files.log: a ride on this Mac with GP_FILELOG=1 --phone=high (lines GP_FILE <rel> <from> <bytes>). Uses tools/build-packs.py for the zip itself."""
import os, re, subprocess, sys
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); R = os.path.dirname(P); B = P + '/build/ios'; out = os.path.abspath(sys.argv[1]); os.makedirs(B, exist_ok=True)
SKIP_PUBLIC = {'cities', 'devmaps', 'trailer.mp4', 'og.jpg'}; want = set()
def tree(rel):
    top = os.path.join(R, rel)
    if os.path.isfile(top): want.add(rel); return
    for d, ds, fs in os.walk(top, followlinks=True):
        ds[:] = [x for x in ds if not x.startswith('.')]
        for f in fs:
            if not f.startswith('.'): want.add(os.path.relpath(os.path.join(d, f), R))
for x in sorted(os.listdir(R + '/public')):
    if x not in SKIP_PUBLIC: tree('public/' + x)
tree('public/cities/san-francisco'); tree('runtime/assets'); tree('runtime/tune'); missing = 0
if os.path.exists(B + '/files.log'):
    for l in open(B + '/files.log', errors='replace'):
        m = re.match(r'GP_FILE (.+) (\S+) (\d+)$', l.strip())
        if m and m[2] != 'missing' and '/cities/' not in m[1] and 'build/' not in m[1]: want.add(m[1])
for l in subprocess.run(['git', 'ls-files', 'src', 'data'], cwd=R, capture_output=True, text=True).stdout.split('\n'):   # the small data files a short ride may not have asked for
    if re.search(r'\.(json|bin|txt|conf)$', l) and os.path.isfile(os.path.join(R, l)) and os.path.getsize(os.path.join(R, l)) < 4e6: want.add(l)
for kit, top, sub in (('kits/avatarkit/', os.path.expanduser('~/avatarkit/'), 'public/mh'), ('kits/assetkit/', os.path.expanduser('~/assetkit/'), 'public/plants'), ('kits/assetkit/', os.path.expanduser('~/assetkit/'), 'public/trees')):   # whole: one ride asks for only some, and a missing body file ends the game
    for d, _, fs in os.walk(top + sub): want.update(kit + os.path.relpath(os.path.join(d, f), top) for f in fs if not f.startswith('.'))
want = sorted(w for w in want if 'paris' not in w.split('/')[-1].lower() or w.startswith('kits/')) if '--no-paris' in sys.argv else sorted(want)
lst = B + '/files.txt'; open(lst, 'w').write('\n'.join(want) + '\n'); work = B + '/pack'
subprocess.check_call([sys.executable, P + '/tools/build-packs.py', 'pack', '--id', 'sf-phone', '--kind', 'basic', '--city', 'san-francisco', '--name', 'San Francisco', '--list', lst, '--out', work])
os.replace(work + '/sf-phone.zip', out); print(f'{out}: {len(want)} files, {os.path.getsize(out) / 1e6:.0f} MB')
