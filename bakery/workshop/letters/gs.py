# gs.py CITY OUT "lat,lon,TRADE[,dist[,side]]" ...: warms the places, reads the GOODS lines of the log, photographs the shop of that trade nearest each place from the bike's height
import math, re, subprocess, sys
C, out, W = sys.argv[1], sys.argv[2], sys.argv[3:]; O = {'paris-centre': (48.8605, 2.332), 'san-francisco': (37.793, -122.412)}[C]
L = lambda *a: subprocess.run(['python3', 'tools/ml1-live.py', *a, '--at=letters'], capture_output=True, text=True)
def loc(la, lo): return ((lo - O[1]) * 111320 * math.cos(math.radians(O[0])), (la - O[0]) * 111195)
A = 0.7; P = []
for w in W: q = w.split(','); P.append((*loc(float(q[0]), float(q[1])), q[2], float(q[3]) if len(q) > 3 else 5, float(q[4]) if len(q) > 4 else 3))
spots = list(dict.fromkeys((round(p[0]), round(p[1])) for p in P))
r = L('shot', 'build/live/letters/warm.jpg', *[f'x={x} z={z} bearing=0 dist=0 up=30 aim=0' for x, z in spots], '--w=300'); print(r.stdout[-200:], r.stderr[-300:])
log = '\n'.join(l for l in L('log', '--n=20000').stdout.splitlines() if re.search(r'GOODS|SCRIPT|goods', l)); open('build/live/letters/goods.log', 'a').write(log + '\n')
G = [(m[1], float(m[2]), float(m[3]), float(m[4])) for m in re.finditer(r'GOODS (\S*) x=(\S+) z=(\S+) out=(\S+)', log)]; print(len(G), 'shops with goods'); cams = []; H = [(m[1] + '|' + m[6], float(m[2]), float(m[3]), float(m[4]), float(m[5])) for m in re.finditer(r'SCRIPT (\S*) x=(\S+) z=(\S+) out=(\S+) y=(\S+) (.*)', log)]
for x, z, t, d, s in P:
    c = [g for g in (H if t.startswith('S:') else G) if t.replace('S:', '') in g[0]]
    if not c: print('none of', t); continue
    g = min(c, key=lambda g: math.hypot(g[1] - x, g[2] - z)); a = math.radians(g[3]); nx, nz = math.sin(a), math.cos(a); ex, ez = g[1] + nx * d - nz * s, g[2] + nz * d + nx * s; tx, tz = g[1] - nz * -.8, g[2] + nx * -.8
    b = math.degrees(math.atan2(tx - ex, tz - ez)); D = math.hypot(tx - ex, tz - ez); print(t, g[0], 'at', g[1], g[2], round(math.hypot(g[1] - x, g[2] - z)), 'm off'); cams.append(f'x={tx:.1f} z={tz:.1f} bearing={(b + 180) % 360:.0f} dist={D:.1f} up=1.6 aim={2.6 if len(g) > 4 else 0.7} fov=55')
r = L('shot', out, *cams, '--w=1100'); print(r.stdout[-300:], r.stderr[-300:])
