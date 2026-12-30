# plain-faces.py DIR [n]: from lm_audit's cur_*.tsv: area (m2) with no real stuff on it, by class and by builder. "plain" = a guessed face that fell through to the thin default coat (PLASTER, plaster3, dark, CONCRETE), pale walls of stone:false builders left smooth (SMOOTH), or a surface id lmLook does not know
import sys,json,collections,os
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__))))
D=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 45; KNOWN={*range(1,25),32,99}   # 12..24: rock, leaves, panels, tiles, nets: their own look; 32: lights
def rd(f,o):
    try: L=json.load(open(R+'/public/landmarks/'+f))
    except Exception: return
    for e in L:
        if 'include' in e: rd(e['include'],o)
        elif 'procedural' in e: o.append(e)
G=0
for city,f in (('paris','cur_paris-centre'),('san-francisco','cur_san-francisco')):
    o=[]; rd(city+'.json',o); st=collections.defaultdict(set)
    for e in o: st[e['procedural']].add(e.get('stone',True))
    cls=collections.Counter(); col=collections.defaultdict(collections.Counter); P=collections.defaultdict(collections.Counter); road={}; tot=0
    for l in open(f'{D}/{f}.tsv'):
        c=l.rstrip('\n').split('\t')
        if len(c)<12: continue
        n=c[0]; A=sum(map(float,c[4:7])); tag=int(c[10]); g=c[11]; road[n]=float(c[2]); tot+=A
        if tag==0:
            if g=='STONE' and st[n]=={False}: g='SMOOTH'
            r,gr,b=map(float,c[7:10]); L=.3*r+.59*gr+.11*b
            if g=='PLASTER' and .24<gr<.62 and .5*gr<r<.85*gr and b<.66*gr: A-=float(c[6])   # its own lawn (turf in the shader)
            if g=='dark' and L<.13 and max(r,gr,b)-min(r,gr,b)<.6*max(r,gr,b): continue   # a deep dark arch (lmCave)
            if g not in('PLASTER','plaster3','dark','CONCRETE','SMOOTH'): continue
        elif tag in KNOWN: continue
        else: g='T%d'%tag
        cls[g]+=A; P[n][g]+=A; col[g][tuple(round(float(x),2) for x in c[7:10])]+=A
    s=sum(cls.values()); print(f'== {city}: {len(road)} builders, {tot:.0f} m2, plain {s:.0f} ({s/tot*100:.1f}%)', dict((k,round(v)) for k,v in cls.most_common()))
    if N>0:
        for g in cls: print('  ',g,' '.join(f"{'/'.join(map(str,k))}:{v:.0f}" for k,v in col[g].most_common(9)))
        print('; '.join(f"{n} {sum(k.values()):.0f} ({' '.join(f'{a}{b:.0f}' for a,b in k.most_common(3))})" for n,k in sorted(P.items(),key=lambda t:-sum(t[1].values()))[:N]))
