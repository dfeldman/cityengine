#!/usr/bin/env python3
"""tools/sound-bank.py — cuts, evens out and packs the clips of data/sound into the banks the game reads (SOUND.md). The originals (2.4 GB) never ship.
  python3 tools/sound-bank.py            on ml1 (ffmpeg with libvorbis; the originals are in /scratch/ce/game/share/data/sound)
  SRC=<data/sound> OUT=<folder> JOBS=6
A bank: "CRSB0001", u32 length of the index, the index (JSON), then the Ogg files end to end. The index: {"bank", "conf": <tune/sound/zones.conf as it was>, "clips": [row…]}, a row:
  id "name.take", kind loop|shot|piece|music|voice, group (engine/app/sound_mix.hpp), gain, near (m: full loudness this close), off, len, sec, ch,
  lang "" (en, fr: only for a voice), text "" (what is said; the caption shows it), area "" (music: the kinds of area it is for, with commas), file "" (music: its own .ogg, read as it plays),
  licence, maker, source.   A clip without a row in data/sound/sources.json is refused; so is a bank over its limit.
Loops are cut where the recording is steadiest and closed on themselves; shots are its loudest moments, each a take. All mono (music later: stereo)."""
import array, json, math, os, struct, subprocess, sys, warnings
from concurrent.futures import ThreadPoolExecutor
warnings.filterwarnings('ignore'); import audioop
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.environ.get('SRC', '/scratch/ce/game/share/data/sound'); OUT = os.environ.get('OUT', HERE + '/../build/live/sound/bank'); XF = 1.5
LIMIT = {'shared': 6e6, 'paris': 4e6, 'sf': 4e6}; QUALITY = 1   # Vorbis -q: about 1.2 to 1.6 bits a sample
# bank | name | source (its number or name; a+b: mixed, @x: played x times as fast) | how: loop:s  hits:n:s  whole  piece:from:s  cut:from:s | group | near m | gain dB | kHz
CLIPS = '''
shared|click|freewheel-click-1,freewheel-click-2,freewheel-click-3,freewheel-click-4,freewheel-click-5,freewheel-click-6|whole|bike|1|0|32
shared|chain|380288|loop:12|bike|1|0|32
shared|tyre.smooth|tyre-smooth|whole-loop|bike|1|0|24
shared|tyre.loose|524115|loop:20|bike|1|0|32
shared|tyre.earth|218301|loop:12|bike|1|0|24
shared|rattle|482723|hits:8:0.35|bike|1|0|32
shared|brake|267904|hits:3:1.2|bike|1|0|32
shared|air|air-past-ears|whole-loop|bike|1|0|24
shared|bed.city|479561|loop:38|street|1|0|24
shared|bed.far|700948|loop:31|street|1|0|16
shared|car.roll|tyre-smooth@0.8+522225@1.6|loop:6|street|7|2|24
shared|car.pass|534125,98692,443321|cut:0:8.5|street|12|0|24
shared|car.away|36832,36831,36830|cut:0:6|street|7|0|24
shared|horn|734253,349922|cut:0:1.6|street|12|0|24
shared|car.idle|522225|loop:14|street|3|0|22
shared|bus.roll|831721|loop:4|street|8|0|24
shared|moto.roll|432304@1.5|loop:5|street|7|0|24
shared|dog.small|519283|hits:4:0.6|street|3|0|32
shared|dog.large|786602|hits:3:0.7|street|3|0|32
shared|leaves|817192|loop:37|nature|1|0|32
shared|birds|548383|loop:40|nature|1|0|32
shared|sparrow|333214|hits:5:3|nature|4|0|32
shared|crow|440805|hits:4:1.6|nature|6|0|32
shared|duck|547263|hits:4:1.5|nature|4|0|32
shared|dove|625330|hits:2:3|nature|4|0|24
shared|wings|479605|hits:4:1.2|nature|3|0|32
shared|wings|689998|hits:2:1.6|nature|3|0|32
shared|fountain|738777|loop:23|nature|4|0|32
shared|fountain.small|169254|loop:24|nature|2|0|32
shared|fall|463265|loop:30|nature|9|0|32
shared|fall.small|698306|loop:26|nature|5|0|32
shared|creek|737350|loop:30|nature|3|0|32
shared|river|318064|loop:34|nature|1|0|24
shared|quay|851906|loop:11|nature|5|0|32
shared|busk.guitar|168659|piece:0:76|street|5|0|32
shared|busk.guitar|170433|piece:0:53|street|5|0|32
shared|busk.guitar|568316|piece:0:35|street|5|0|32
shared|busk.trumpet|417963|piece:0:76|street|6|0|32
shared|busk.trumpet|416026|piece:0:38|street|6|0|32
paris|busk.accordion|426938|piece:0:46|street|5|0|32
paris|busk.accordion|21684|piece:0:80|street|5|0|32
sf|busk.accordion|172557|piece:0:18|street|5|0|32
paris|blackbird|811988|hits:6:5|nature|6|0|32
paris|magpie|555096|hits:3:1.5|nature|6|0|32
paris|swift|430067|hits:3:4|nature|10|0|32
paris|tram.roll|750533|loop:9|street|8|0|24
paris|tram.bell|543825|hits:2:2|street|8|0|32
paris|metro.roll|181929|loop:12|street|10|0|24
paris|bell.big|139110|cut:0:31|street|60|0|32
paris|bell.hill|441110|cut:4:32|street|60|0|32
paris|bell.old|633208|cut:0:4.6|street|40|0|32
sf|gull|331685|hits:6:2.5|nature|10|0|32
sf|songsparrow|171463|hits:5:3.5|nature|5|0|32
sf|waves|709210|loop:38|nature|1|0|24
sf|waves.soft|517945|loop:30|nature|1|0|24
sf|cable.bell|351992|hits:4:3|street|8|0|32
sf|cable.hum|136628|loop:5|street|3|0|24
sf|cable.roll|494805|loop:10|street|6|0|24
sf|tram.roll|237501|loop:9|street|8|0|24
sf|tram.bell|497561|hits:1:2|street|8|0|32
sf|metro.roll|424145|loop:10|street|10|0|24
sf|foghorn|507471|cut:0:7.5|street|120|0|16
sf|sealions|184491|loop:34|nature|12|0|24
sf|clock|578082|cut:0:40|street|50|0|32
'''
rows = json.load(open(SRC + '/sources.json')); by = {}
for r in rows: b = os.path.basename(r['file']); by[b.split('__')[0]] = r; by[os.path.splitext(b)[0]] = r
db = lambda x: 10 ** (x / 20)
def pcm(spec, R):
    parts = []
    for one in spec.split('+'):
        key, _, sp = one.partition('@'); r = by.get(key) or sys.exit(f'no row in sources.json: {key}'); sp = float(sp or 1)
        f = f'aresample={R},highpass=f=45' + (f',asetrate={int(R * sp)},aresample={R}' if sp != 1 else '')
        p = subprocess.run(['ffmpeg', '-v', 'error', '-i', f"{SRC}/{r['file']}", '-af', f, '-ac', '1', '-f', 's16le', '-'], capture_output=True)
        if p.returncode: sys.exit(p.stderr.decode()[-300:])
        parts.append((p.stdout, r))
    if len(parts) == 1: return parts[0][0], [parts[0][1]]
    n = max(len(p) for p, _ in parts); mix = b'\0' * n
    for p, _ in parts: p = level(p, -26); mix = audioop.add(mix, (p * (n // max(1, len(p)) + 1))[:n], 2)
    return mix, [r for _, r in parts]
def level(p, want, top=-2.5): return audioop.mul(p, 2, min(db(want) * 32767 / (audioop.rms(p, 2) or 1), db(top) * 32767 / (audioop.max(p, 2) or 1)))
def steady(p, R, sec):
    """the start of the window whose loudness wanders least, never one with a bang in it"""
    st = R // 10 * 2; e = [audioop.rms(p[i:i + st], 2) + 1 for i in range(0, len(p) - st, st)]; w = int(sec * 10)
    if len(e) <= w: return 0
    mid = sorted(e)[len(e) // 2]; best = (1e18, 0)
    for i in range(0, len(e) - w, 3):
        q = e[i:i + w]; m = sum(q) / w; dev = sum((x - m) ** 2 for x in q) / w / m / m; best = min(best, (dev + .3 * (max(q) / m - 1) + .5 * abs(m - mid) / mid, i))
    return best[1] * st
def close(p, R):
    """a loop closed on itself: its last XF seconds melt into its first"""
    a = array.array('h', p); n = min(int(R * XF), len(a) // 4); body = a[:len(a) - n]; tail = a[len(a) - n:]
    for i in range(n): body[i] = max(-32767, min(32767, int(body[i] * (i / n) ** .5 + tail[i] * (1 - i / n) ** .5)))
    return body.tobytes()
def soft(p, R, a, b):
    s = array.array('h', p); n = len(s)
    for m, back in ((int(a * R), 0), (int(b * R), 1)):
        for i in range(min(m, n)): j = n - 1 - i if back else i; s[j] = int(s[j] * i / m)
    return s.tobytes()
def hits(p, R, n, sec):
    st = R // 50 * 2; e = [audioop.rms(p[i:i + st], 2) for i in range(0, len(p) - st, st)]; w = int(sec / .02); got = []
    for i in sorted(range(len(e)), key=lambda i: -e[i]):
        if len(got) >= n: break
        a = i
        while a > 0 and i - a < w // 2 and e[a - 1] > e[i] * .08: a -= 1   # back to where it begins
        a = max(0, a - 2)
        if all(abs(a - b) > w for b in got) and e[i] > 40: got.append(a)
    return [p[a * st:(a + w) * st] for a in sorted(got)]
def quietCut(p, R):   # the silence at both ends goes
    st = R // 50 * 2; e = [audioop.rms(p[i:i + st], 2) for i in range(0, len(p), st)]; t = max(e) * .02; on = [i for i, x in enumerate(e) if x > t]; return p[on[0] * st:(on[-1] + 1) * st] if on else p
def ogg(p, R, ch, path):
    r = subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 's16le', '-ar', str(R), '-ac', str(ch), '-i', '-', '-c:a', 'libvorbis', '-q:a', str(QUALITY), '-map_metadata', '-1', path], input=p, capture_output=True)
    if r.returncode: sys.exit(r.stderr.decode()[-300:])
def make(line):
    bank, name, src, how, group, near, gain, khz = line.split('|'); R = int(khz) * 1000; out = []; k, *q = how.split(':')
    for s in src.split(','):
        p, rs = pcm(s, R); kind = 'loop'; F = 2 * R
        if k == 'loop': sec = min(float(q[0]) + XF, len(p) / F); a = steady(p, R, sec); cuts = [level(close(p[a:a + int(sec * R) * 2], R), -24)]
        elif k == 'whole-loop': cuts = [level(p, -24)]
        elif k == 'whole': cuts = [level(p, -20, -6)]; kind = 'shot'
        elif k == 'hits': cuts = [level(soft(x, R, .008, min(.25, float(q[1]) / 3)), -21, -5) for x in hits(p, R, int(q[0]), float(q[1]))]; kind = 'shot'
        else: a, sec = float(q[0]), float(q[1]); x = quietCut(p[int(a * R) * 2:int((a + sec) * R) * 2], R); kind = 'piece' if k == 'piece' else 'shot'; cuts = [level(soft(x, R, .05, 1.5), -22, -3) + (b'\0' * (F * 2) if k == 'piece' else b'')]
        for c in cuts: out.append((bank, name, kind, group, float(near), db(float(gain)), 1, c, rs, R, {}))
    return out
def main():
    os.makedirs(OUT, exist_ok=True); lines = [l for l in CLIPS.strip().split('\n') if l]; cf = HERE + '/../tune/sound/zones.conf'; conf = open(cf).read() if os.path.exists(cf) else ''
    with ThreadPoolExecutor(int(os.environ.get('JOBS', 6))) as ex: made = [c for l in ex.map(make, lines) for c in l]
    # the made-up tones for tests/sound_mix_test.cpp: one in each slot, music and voices too, which nothing fills yet
    tone = lambda f, s, ch: array.array('h', [int(6000 * math.sin(6.283185 * f * i / 32000)) for i in range(int(32000 * s)) for _ in range(ch)]).tobytes(); own = [dict(licence='own work', maker='made', page='', file='tone')]
    test = [('test', 'tone.' + g, k, g, 2., 1., ch, tone(f, 6, ch), own, 32000, x) for g, k, f, ch, x in (('bike', 'loop', 220, 1, {}), ('street', 'loop', 330, 1, {}), ('nature', 'loop', 440, 1, {}), ('music', 'music', 550, 2, {'area': 'park'}), ('music', 'music', 660, 2, {'area': 'street'}), ('voices', 'voice', 880, 1, {'lang': 'en', 'text': 'a tone'}), ('voices', 'voice', 990, 1, {'lang': 'fr', 'text': 'un son'}))]
    banks = {}; take = {}; total = 0; bad = 0; table = {}
    for c in made + test: banks.setdefault(c[0], []).append(c)
    for bank, cs in banks.items():
        idx, blob = [], b''
        for _, name, kind, group, near, gain, ch, p, rs, R, more in cs:
            n = take[(bank, name)] = take.get((bank, name), 0) + 1; f = f'{OUT}/tmp.ogg'; ogg(p, R, ch, f); d = open(f, 'rb').read(); os.remove(f)
            t = table.setdefault((bank, name), [0, 0, 0, set()]); t[0] += len(d); t[1] += len(p) / 2 / ch / R; t[2] += 1; t[3] |= {(r['file'], r.get('bytes', 0)) for r in rs}
            idx.append({'id': f'{name}.{n}', 'kind': kind, 'group': group, 'gain': round(gain, 3), 'near': near, 'off': len(blob), 'len': len(d), 'sec': round(len(p) / 2 / ch / R, 2), 'ch': ch, 'lang': '', 'text': '', 'area': '', 'file': '', 'licence': ' + '.join(r['licence'] for r in rs), 'maker': ' + '.join(r['maker'] for r in rs), 'source': ' + '.join(r.get('page') or r['file'] for r in rs), **more}); blob += d
        j = json.dumps({'bank': bank, 'conf': conf if bank == 'shared' else '', 'clips': idx}, ensure_ascii=False).encode(); b = b'CRSB0001' + struct.pack('<I', len(j)) + j + blob; over = len(b) > LIMIT.get(bank, 1e9); bad |= over
        if not over: open(f'{OUT}/{bank}.bank', 'wb').write(b)
        if bank != 'test': total += len(b)
        print(f'{bank}: {len(idx)} clips, {sum(i["sec"] for i in idx):.0f} s, {len(b) / 1e6:.2f} MB' + (f'  TOO BIG, over {LIMIT[bank] / 1e6:.0f} MB, not written' if over else ''))
    with open(OUT + '/table.txt', 'w') as f:
        f.write('bank    clip              takes  seconds  original MB  shipped KB\n')
        for (bank, name), t in table.items(): f.write(f'{bank:7} {name:18}{t[2]:4}{t[1]:9.1f}{sum(b for _, b in t[3]) / 1e6:12.1f}{t[0] / 1e3:12.1f}\n')
    print(f'all: {total / 1e6:.2f} MB from {sum(b for _, b in set().union(*[t[3] for t in table.values()])) / 1e6:.0f} MB of originals; the table: {OUT}/table.txt'); sys.exit(1 if bad else 0)
main()
