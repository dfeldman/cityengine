# CPU ms per frame for each A/B phase of an alpha run with __ab set (see alpha.ts "draw-cost A/B").
# usage: python3 native/ab-phases.py out.txt [settle_s]
import re, sys
txt = open(sys.argv[1], errors='ignore').read(); settle = float(sys.argv[2]) if len(sys.argv) > 2 else 15
cpu = [(int(a) * 1000, float(c)) for a, c in re.findall(r'mem t=\d+s at=(\d+) cpu=([\d.]+)s', txt)]
fr = [(int(a), int(f)) for f, a in re.findall(r'frames=(\d+) at=(\d+)', txt)]
ph = [(n, int(a), rest) for n, a, rest in re.findall(r'phase (\w+) at=(\d+) (.*)', txt)]
rms = [(int(a), float(r)) for r, a in re.findall(r'rstat rms=([\d.]+) .*?at=(\d+)', txt)]
def interp(pts, x):
    pts = sorted(pts)
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        if x0 <= x <= x1: return y0 + (y1 - y0) * (x - x0) / max(1, x1 - x0)
    return None
for (n, a, rest), (_, b, _) in zip(ph, ph[1:]):
    s = a + settle * 1000
    c0, c1, f0, f1 = interp(cpu, s), interp(cpu, b), interp(fr, s), interp(fr, b)
    r = [v for t, v in rms if s <= t <= b]
    if None in (c0, c1, f0, f1): print(n, 'no samples'); continue
    print(f'{n:12s} {(b-s)/1000:4.0f}s frames {f1-f0:6.0f}  cpu-ms/frame {1000*(c1-c0)/max(1,f1-f0):6.1f}  fps {1000*(f1-f0)/(b-s):5.1f}  render-ms {sum(r)/max(1,len(r)):5.1f}  {rest[:90]}')
