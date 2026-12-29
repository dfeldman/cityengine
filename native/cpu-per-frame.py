# CPU ms per frame from a measure-mac.sh run: pairs process CPU samples with the alpha's frame counter.
# usage: measure-mac.sh ... | tee out.txt; python3 native/cpu-per-frame.py out.txt [from_s]
import re, sys
txt = open(sys.argv[1], errors='ignore').read(); frm = float(sys.argv[2]) if len(sys.argv) > 2 else 60
cpu = [(int(a) * 1000, float(c)) for t, a, c in re.findall(r'mem t=(\d+)s at=(\d+) cpu=([\d.]+)s', txt) if int(t) >= frm]
fr = [(int(a), int(f)) for f, a in re.findall(r'frames=(\d+) at=(\d+)', txt)]
def frames_at(ms):
    best = min(fr, key=lambda p: abs(p[0] - ms)); return best[1]
if len(cpu) < 2 or not fr: sys.exit('not enough samples')
(a0, c0), (a1, c1) = cpu[0], cpu[-1]; f0, f1 = frames_at(a0), frames_at(a1)
print(f'window {(a1-a0)/1000:.0f}s frames {f1-f0} cpu {c1-c0:.1f}s -> {1000*(c1-c0)/max(1,f1-f0):.1f} cpu-ms/frame, wall fps {1000*(f1-f0)/(a1-a0):.1f}')
