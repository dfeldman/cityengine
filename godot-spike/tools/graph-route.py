#!/usr/bin/env python3
# A --route for city_bench that follows streets: shortest path over index.json's traffic graph
# between the graph nodes nearest two points (Babylon x,z). Prints "x,z;x,z;..." (points thinned to STEP m).
# usage: graph-route.py <tiles dir> x1,z1 x2,z2 [--step=8] [--car]   (--car: no footways)
import json, sys, heapq, math
STEP = 8.0
args = [a for a in sys.argv[1:] if not a.startswith('--')]
for a in sys.argv[1:]:
    if a.startswith('--step='): STEP = float(a[7:])
car = '--car' in sys.argv
t = json.load(open(args[0] + '/index.json'))['traffic']
P = [tuple(map(float, a.split(','))) for a in args[1:3]]
nodes = {n['id']: n for n in t['nodes']}
adj = {}
for e in t['edges']:
    if e.get('tun') or (car and e.get('foot')): continue
    p = e['pts']; L = sum(math.dist(p[i:i+2], p[i+2:i+4]) for i in range(0, len(p) - 2, 2))
    adj.setdefault(e['a'], []).append((e['b'], L, p)); adj.setdefault(e['b'], []).append((e['a'], L, p[::-1] and [v for i in range(len(p) - 2, -1, -2) for v in p[i:i+2]]))
near = lambda q: min((n for n in nodes.values() if n['id'] in adj), key=lambda n: (n['x'] - q[0]) ** 2 + (n['z'] - q[1]) ** 2)['id']
s, g = near(P[0]), near(P[1])
dist, prev, pq = {s: 0}, {}, [(0, s)]
while pq:
    d, u = heapq.heappop(pq)
    if u == g: break
    if d > dist[u]: continue
    for v, L, p in adj.get(u, []):
        if d + L < dist.get(v, 1e18): dist[v] = d + L; prev[v] = (u, p); heapq.heappush(pq, (d + L, v))
if g not in prev: sys.exit('no path')
chain, u = [], g
while u != s: u0, p = prev[u]; chain.append(p); u = u0
pts = []
for p in reversed(chain):
    for i in range(0, len(p), 2):
        q = (p[i], p[i+1])
        if not pts or math.dist(pts[-1], q) >= STEP: pts.append(q)
print(';'.join(f'{x:.1f},{z:.1f}' for x, z in pts))
print(f'{dist[g]:.0f} m, {len(pts)} points', file=sys.stderr)
