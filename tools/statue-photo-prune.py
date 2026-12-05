# Prunes what tools/statue-photo-geosearch.ts fetched: keeps a photo only if its title names the work (a distinctive name word,
# or the sculptor when the name has none), is not a street/station/church-interior shot, and looks like the work. --apply to act.
import os, re, sys, unicodedata
ROOT = '/Users/dfeldman/assetkit/statues_to_model/paris'
APPLY = '--apply' in sys.argv
def fold(s): return ''.join(c for c in unicodedata.normalize('NFD', s.lower()) if unicodedata.category(c) != 'Mn')
STOP = set('''saint sainte enfant enfants amour amours statue monument place fontaine femme femmes deux trois tenant avec general marechal jean
hommage notre dame grand grande paris versailles courbevoie neuilly poeme baptiste louis pierre paul charles marie
de du des la le les et au aux un une en sur pour d l a son sa ses dans'''.split())
MON = re.compile(r'statue|monument|buste|bust|sculpt|bronze|marbre|marble|memorial|stele|fontaine|fountain|medaillon|groupe', re.I)
JUNK = re.compile(r'btv1b|lithogra|litograf|masque|score|partition|manuscri|lettre|letter|\bavenue\b|\brue\b|arret|\bbus\b|boite|\bmetro\b|station|velib|acces|'
                  r'\bplace\b|\bsquare\b|passage|boulevard|interieur|interior|eglise|church|kiosque|cimeti|tombe|\bhc\b|mairie|lambris|maison|laboratoire|'
                  r'photographi|ecriteau|rond.?point|\bparc\b|canons?\b|crue', re.I)
STARTS = re.compile(r'^(statue|buste|monument|fontaine|sculpture)\b', re.I)
BAD = [('la-legende-de-la-terre','mer'),('lion-tuant-une-chevre','negres'),('nymphes-de-la-neva','seine'),('moliere-jean','ecriteau'),('cadran-solaire','halles')]
LINE = re.compile(r'^  - `(\d+)\.(\w+)`: "(.*)" (.*)$')
kept_n = drop_n = 0
for slug in sorted(os.listdir(ROOT)):
    p = f'{ROOT}/{slug}/about.md'
    if not os.path.exists(p): continue
    about = open(p).read()
    m = re.search(r'- Images, from a Commons geosearch within[^\n]*\n((?:  - [^\n]*\n)*)', about)
    if not m: continue
    name = re.sub(r'-\d+-\d+$', '', slug)
    sc = re.search(r' by (.+?), in ', about)
    sculpt = {w for w in re.split(r'[^a-z]+', fold(sc.group(1))) if len(w) > 3} if sc else set()
    nw = {w for w in re.split(r'[^a-z0-9]+', fold(name)) if len(w) > 2 and w not in STOP and not w.isdigit()}
    keys = nw or (sculpt - STOP)
    keep, drop = [], []
    for ln in m.group(1).splitlines():
        lm = LINE.match(ln)
        if not lm: continue
        t = fold(lm.group(3)); tw = re.split(r'[^a-z0-9]+', t)
        ok = any(w in keys for w in tw) and (STARTS.match(t) or not JUNK.search(t)) and (
            MON.search(t) or any(w in sculpt for w in tw) or any(w in keys for w in tw[:4]))
        ok = ok and not any(slug.startswith(a) and b in t for a, b in BAD)
        (keep if ok else drop).append(lm)
    kept_n += len(keep); drop_n += len(drop)
    print(f"{slug}: keep {len(keep)} drop {len(drop)}" + ''.join(f"\n   + {k.group(3)[:70]}" for k in keep))
    if not APPLY or not drop: continue
    d = f'{ROOT}/{slug}'
    for x in drop: os.remove(f'{d}/{x.group(1)}.{x.group(2)}')
    lines = []
    for i, k in enumerate(keep, 1):
        src = f'{d}/{k.group(1)}.{k.group(2)}'; dst = f'{d}/{i}.{k.group(2)}'
        if src != dst: os.rename(src, dst)
        lines.append(f'  - `{i}.{k.group(2)}`: "{k.group(3)}" {k.group(4)}\n')
    head = m.group(0).split('\n')[0] + '\n'
    block = head + ''.join(lines) if keep else '- Images, from a geotagged search:\n  - none found\n'
    open(p, 'w').write(about.replace(m.group(0), block))
print(f'kept {kept_n} dropped {drop_n}')
