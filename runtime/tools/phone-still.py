#!/usr/bin/env python3
"""phone-still.py NAME... : the table of standing-still tests (tools/phone.sh still): the median over the places of B less A, GPU ms at full clock, and the lowest and highest place"""
import os, re, statistics as st, sys
R = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build/ios/runs')
for n in sys.argv[1:]:
    by, A, P, heat = {}, [], [], []
    for l in open(f'{R}/ride-{n}.log', errors='replace'):
        if m := re.match(r'STILL (\d+) (\S+) a=(\S+) diff=(\S+) lo=(\S+) hi=(\S+) drift=(\S+) heat=(\S+)', l): by.setdefault(m[2], []).append((float(m[4]), float(m[6]) - float(m[5]), float(m[3]))); heat.append(int(m[8]))
        elif l.startswith(('STILL-PLACE', 'STILL-PASSES')): P.append(l.strip())
    print(f'== {n}: heat {min(heat, default=-1)}..{max(heat, default=-1)}'); print('\n'.join(P))
    for k, v in by.items(): d = [x[0] for x in v]; print(f'{k:34} {st.median(d):+7.2f}   places {" ".join(f"{x:+.2f}" for x in d)}   spread {st.median(x[1] for x in v):.2f}   A {st.median(x[2] for x in v):.2f}')
