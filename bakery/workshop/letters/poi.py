import json,sys,re
pat=re.compile(sys.argv[2],re.I); seen=set()
for l in open(sys.argv[1]):
    if '"name"' not in l: continue
    d=json.loads(l.lstrip('\x1e')); p=d['properties']; n=p.get('name','')
    if not pat.search(n) or 'highway' in p or 'route' in p: continue
    if not any(k in p for k in('amenity','shop','tourism','building','leisure','office','man_made')): continue
    def f(c): return [c] if isinstance(c[0],(int,float)) else [z for y in c for z in f(y)]
    c=f(d['geometry']['coordinates']); la=sum(q[1] for q in c)/len(c); lo=sum(q[0] for q in c)/len(c)
    k=(n,round(la,4))
    if k in seen: continue
    seen.add(k); print(f"{n} | {p.get('@type','')}{p.get('@id','')} | {la:.5f},{lo:.5f} | {p.get('addr:housenumber','')} {p.get('addr:street','')} | {p.get('amenity') or p.get('shop') or p.get('tourism') or p.get('building')}")
