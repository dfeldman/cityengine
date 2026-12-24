#!/usr/bin/env python3
"""phone-minutes.py NAME... : a measured ride minute by minute (medians of its seconds): frame, late frames, GPU, CPU, memory, heat, scale; uneven = pictures that stood another number of refreshes than the one before"""
import os, re, statistics as st, sys
R = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build/ios/runs')
for n in sys.argv[1:]:
    f = f'{R}/ride-{n}.log'; f = f if os.path.exists(f) else f'{R}/{n}.out'; rows = [dict(re.findall(r'(\w+)=(\S+)', l)) for l in open(f, errors='replace') if l.startswith('PHONE t=') and ' ride ' in l]
    print(f'== {n}\nmin   fps  worst  GPU ms  step  draw  mem MB  heat     scale  uneven  gov  stalls  noshader')
    t0 = float(rows[0]['t']) if rows else 0
    for m in range(1 + int((float(rows[-1]['t']) - t0) // 60) if rows else 0):
        q = [r for r in rows if int((float(r['t']) - t0) // 60) == m]; v = lambda k: st.median(float(r[k]) for r in q)
        if q: print(f"{m:3} {v('fps'):5.1f} {max(float(r['worst']) for r in q):6.0f} {v('gpu'):7.1f} {v('step'):5.1f} {v('draw'):5.1f} {v('mem'):7.0f}  {q[-1]['heat']:8} {v('scale'):.2f} {sum(int(r.get('uneven', 0)) for r in q):4}/{sum(int(r.get('shown', 0)) for r in q)}  {q[-1].get('gov','-')}  {q[-1]['stalls']}  {q[-1]['noshader']}")
