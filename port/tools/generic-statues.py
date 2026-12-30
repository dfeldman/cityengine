#!/usr/bin/env python3
"""tools/generic-statues.py : the library of invented statues, busts, steles, modern forms and minor fountains, placed by rule where a work has no model of its own.
in:  build/live/genstat/all.json (count.py), osm/*-f.jsonl (fountains), osm/*-hb.jsonl (roads, buildings), the baked tiles, assets/statue-models-generic.json (genfit.py)
out: ../public/landmarks/{paris,san-francisco}-statues-generic.json (rows as in paris-statues.json) and -fountains-generic.json (water), build/live/genstat/own-model.tsv, places.json
Rules: kind, material, date from the map; no same piece within 400 m while the pool lasts, else the farthest one in another look; choice by the OSM id; nothing in a house, on a road or a path; faces the nearest path."""
import json,math,re,hashlib,collections,glob,os,struct,unicodedata,sys
P='build/live/genstat/'; KIT=os.path.expanduser('~/assetkit/public/img2glb/webp/'); K=111320.
APART=400; MOTOR=dict(motorway=7,trunk=6,primary=6,secondary=5,tertiary=4,residential=3.2,unclassified=3.2,living_street=2.5,service=2,busway=3.2); FOOT=.9
LIB=json.load(open('assets/statue-models-generic.json'))['models']; BOX={}
for i in LIB:
    b=open(f'{KIT}{i}/{i}.lod0.glb','rb').read(); j=json.loads(b[20:20+struct.unpack('<I',b[12:16])[0]]); A=j['accessors'][j['meshes'][0]['primitives'][0]['attributes']['POSITION']]; BOX[i[3:]]=[A['max'][k]-A['min'][k] for k in range(3)]
h=lambda *a:int(hashlib.md5('|'.join(map(str,a)).encode()).hexdigest()[:8],16)
POOL={'bust':['bust-beard','bust-moustache','bust-old','bust-roman'],'bust-f':['bust-woman','bust-lady'],'man':['man-coat','man-cloak','man-orator','man-seated','man-modern'],'officer':['man-officer'],'woman':['woman-draped','woman-modern','season-spring','season-summer'],
 'seated':['man-seated','girl-reading'],'equestrian':['equestrian'],'war':['soldier'],'saint':['saint-staff','man-cloak'],'virgin':['mother-child'],'allegory':['woman-republic','woman-draped','season-spring','season-summer','season-autumn'],
 'group':['group-two'],'child':['child-hoop','girl-reading','boy-fish'],'figure':['season-spring','season-summer','season-autumn','season-winter','woman-draped','man-cloak','gardener','shepherdess','group-two','girl-reading'],
 'lion':['lion-lying','lion-sitting'],'chien|dog':['dog'],'sanglier|boar':['boar'],'coq|rooster':['rooster'],'heron|héron|oiseau|bird|crane':['heron'],'cerf|deer|stag|daim|biche':['stag'],'ours|bear':['bear'],'seal|otarie':['sealion']}
SFMAN=['man-modern','man-coat','man-orator','man-officer']
HT=dict(man=2.2,figure=1.8,woman=1.9,equestrian=3.4,war=2.0,saint=1.9,virgin=1.9,allegory=2.2,group=2.1,child=1.2,seated=1.7,officer=2.2)
FEM=re.compile(r"\b(mme|madame|marie|jeanne|louise|anne|gis[eè]le|simone|olympe|marguerite|catherine|blanche|genevi[eè]ve|dalida|sarah|[eé]dith|berthe|clotilde|mathilde|valentine|laure|suzanne|jos[eé]phine|colette|germaine|lucie|h[eé]l[eè]ne|elisabeth|elizabeth|charlotte|alice|rosa|sophie|c[eé]cile|agn[eè]s|jacqueline|yvonne|th[eé]r[eè]se|maria|dianne|dorothy|florence|princesse|reine|duchesse|comtesse|marquise|femme|woman|girl|fille|baigneuse|danseuse|nymphe|v[eé]nus|diane|flore)\b",re.I)
GRAN='#8d8984';LIME='#c6bda9';PINK='#a5837a';DARK='#4e4d4c';CONC='#a5a39d';CORT='#77462c';STEEL='#9b9ea0';RED='#a02a1e';WHITE='#cfccc4'
r2=lambda v:round(v,2)
def st(h,b,t=None,**k): t=t or b; return dict(h=r2(h),base=[r2(b[0]),r2(b[1])],top=[r2(t[0]),r2(t[1])],**k)
def pedestal(kind,w,d,ht,c):
    """six types, sized after the piece's foot w x d; -> stages, (height of the name, its front face z, widest line, letter height)"""
    W,D=w+.12,d+.12
    if kind=='column': W=max(W,.42); s=[st(.14,(W+.34,W+.34)),st(.12,(W+.18,W+.18),(W,W),sides=16),st(ht-.42,(W-.02,W-.02),(W-.08,W-.08),sides=16),st(.16,(W-.06,W-.06),(W+.14,W+.14),sides=16)]; return s,None
    if kind=='square': s=[st(.18,(W+.5,D+.5)),st(.14,(W+.34,D+.34),(W+.1,D+.1)),st(ht-.56,(W+.06,D+.06),(W,D)),st(.12,(W+.02,D+.02),(W+.26,D+.26)),st(.12,(W+.28,D+.28))]; return s,(.32+(ht-.56)*.6,D/2+.02,W*.86,min(.13,W*.12))
    if kind=='stele': s=[st(.12,(W+.3,D+.3)),st(ht-.12,(W+.04,D+.04),(W,D))]; return s,(ht*.72,D/2+.012,W*.84,min(.11,W*.13))
    if kind=='rock': a=ht*.45; s=[st(a,(W+1.1,D+1.0),(W+.75,D+.6),sides=7,tilt=[.0,.0]),st(ht-a,(W+.62,D+.5),(W+.12,D+.14),sides=6)]; return s,None
    if kind=='low': s=[st(ht,(W+.36,D+.36),(W+.3,D+.3))]; return s,(ht*.5,D/2+.166,W*1.1,min(.1,ht*.4)) if ht>=.3 else None
    s=[st(.2,(W+.3,W+.3),sides=14),st(ht-.32,(W+.1,W+.1),(W-.02,W-.02),sides=14),st(.12,(W,W),(W+.2,W+.2),sides=14)]; return s,None     # fountain centre
def abstract(i,H,c):
    """modern forms built from the pedestal's own stages; five kinds, sizes from H"""
    k=h(i,'form')%6; q=[CORT,STEEL,DARK,RED,WHITE][h(i,'col')%5] if not c else c; f=[dict(st(.12,(H*.62,H*.62)),at=[0,0,0],colour=CONC)]; B=lambda x,y,z,hh,b,t=None,**o:f.append(dict(st(hh,b,t,**o),at=[r2(x),r2(y),r2(z)],colour=q))
    if k==0: [B(H*.10*((h(i,n)%3)-1),.12+n*H*.2,H*.08*((h(i,n,2)%3)-1),H*.2,(H*(.34-.03*n),H*(.26-.02*n))) for n in range(5)]               # stacked blocks, each pushed aside
    elif k==1: B(-H*.14,.12,0,H*.95,(H*.2,H*.12),(H*.05,H*.1)); B(H*.13,.12,H*.05,H*.7,(H*.17,H*.1),(H*.04,H*.1)); B(0,.12,-H*.1,H*.45,(H*.3,H*.07))      # three blades
    elif k==2: B(-H*.24,.12,0,H*.8,(H*.14,H*.2)); B(H*.24,.12,0,H*.8,(H*.14,H*.2)); B(0,.12+H*.8,0,H*.15,(H*.78,H*.2),(H*.62,H*.2))                     # gate
    elif k==3: B(0,.12,0,H*.5,(H*.18,H*.18),(H*.36,H*.36),sides=5); B(0,.12+H*.5,0,H*.45,(H*.36,H*.36),(H*.05,H*.05),sides=5)                             # crystal
    elif k==4: [B(0,.12+H*(.02+.19*n),0,H*.13,(H*w,H*w),sides=18) or B(0,.12+H*(.15+.19*n),0,H*.06,(H*.12,H*.12),sides=8) for n,w in enumerate((.42,.28,.38,.2))]   # turned discs
    else: [B(H*(-.24+.12*n),.12,H*.05*(n%2),H*(.45+.12*((h(i,n)%5))),(H*.07,H*.07),sides=8) for n in range(5)]                                               # a row of posts
    return f
def text(n):
    n=re.sub(r"\(.*?\)|[«»\"]",'',n); n=re.sub(r"^(la |le )?(statue|buste|monument|mémorial|memorial|fontaine|sculpture|stèle|bust|obélisque)( équestre)?( commémoratif)?( en hommage| en mémoire| dédiée?)?( of| to| de la| de l'| du| des| de| d'| d’| à la| à l'| à| aux| au)? ?",'',n,flags=re.I).split(' - ')[0].split(',')[0].strip()
    n=''.join(q for q in unicodedata.normalize('NFD',n.replace('œ','oe').replace('’',"'")) if not unicodedata.combining(q)).upper()
    if not re.fullmatch(r"[A-Z0-9 .'&-]{3,36}",n) or n in('SANS TITRE','UNTITLED','SANS NOM'): return []
    if len(n)<=13 or ' ' not in n: return [n]
    w=n.split(); k=min(range(1,len(w)),key=lambda i:abs(len(' '.join(w[:i]))-len(' '.join(w[i:])))); return [' '.join(w[:k]),' '.join(w[k:])]
num=lambda s:float(m.group()) if (m:=re.match(r'\d+(\.\d+)?',(s or '').replace(',','.'))) else None
# ---- the places
R=[r for r in json.load(open(P+'all.json')) if not r['model']]; tsv=[l.rstrip('\n').split('\t') for l in open('build/live/statues-without-model.tsv')][2:]; rank={l[7]:int(l[0]) for l in tsv if l[7:]}; own=[]
baked=collections.defaultdict(list); bakedN=collections.Counter(); ID=json.load(open('../public/cities/paris-centre/v3/index.json')); IT=ID['dict']['items']; O={'paris-centre':ID['origin'],'san-francisco':json.load(open('../public/cities/san-francisco/v3/index.json'))['origin']}
WANT={k for k,v in enumerate(IT) if v in('statue','bust','sculpture')}; cx=lambda c,la,lo:((lo-O[c]['lon'])*K*math.cos(math.radians(O[c]['lat'])),(la-O[c]['lat'])*K)
for f in glob.glob('../public/cities/paris-centre/v3/*_*.json'):
    m=re.search(r'(-?\d+)_(-?\d+)\.json',f)
    if not m: continue
    s=open(f).read(); k=s.find('"items"'); 
    if k<0: continue
    d=(json.loads(s)['items'] or {}).get('data') or []
    for i in range(0,len(d),8):
        if d[i+4] in WANT: x,z=int(m[1])*200+d[i]/100,int(m[2])*200+d[i+1]/100; baked[int(x//10),int(z//10)].append((x,z)); bakedN[IT[d[i+4]]]+=1
def drawn(x,z): return any(math.hypot(a-x,b-z)<2.5 for i in(-1,0,1) for j in(-1,0,1) for a,b in baked[int(x//10)+i,int(z//10)+j])
for r in R: r['x'],r['z']=cx(r['city'],r['lat'],r['lon']); r['drawn']=r['city']=='paris-centre' and drawn(r['x'],r['z'])
FN=re.compile('wallace|drinking|bottle|refill|spray|splash|misting|brumi',re.I); exec(open(P+'count.py').read().split('W=lambda')[0].split('own=[]')[0]); C={}
src=open(P+'count.py').read(); ns={}; exec(src[:src.index('W=lambda')],ns); nearM,idsM=ns['near'],ns['ids']; Fo=[]
MK=[o for o in ns['own'] if 'statue' not in o[3] and 'fountain' not in o[3]]; marks=lambda la,lo:any(abs(o[0]-la)<5e-4 and math.hypot((o[0]-la)*K,(o[1]-lo)*K*math.cos(math.radians(la)))<50 for o in MK)
for c in('paris-centre','san-francisco'):
    B=[float(v) for v in open(P+f'osm/{c}.box').read().split(',')]; seen=set()
    for l in open(P+f'osm/{c}-f.jsonl'):
        f=json.loads(l); t=f['properties']; q=[]
        def fl(x): q.append(x) if isinstance(x[0],(int,float)) else [fl(v) for v in x]
        fl(f['geometry']['coordinates']); lo=sum(v[0] for v in q)/len(q); la=sum(v[1] for v in q)/len(q); i=f['id']
        if i[0]=='a': n=int(i[1:]); i='w%d'%(n//2) if n%2==0 else 'r%d'%((n-1)//2)
        if i in seen or not(B[0]<=lo<=B[2] and B[1]<=la<=B[3]): continue
        seen.add(i); x,z=cx(c,la,lo); p=[cx(c,v[1],v[0]) for v in q]; w=d=0; ang=None; rnd=True
        if len(p)>3:
            a,b=max(zip(p,p[1:]),key=lambda e:math.dist(*e)); ang=math.atan2(b[0]-a[0],b[1]-a[1]); u=[(v[0]-x)*math.sin(ang)+(v[1]-z)*math.cos(ang) for v in p]; v_=[(v[0]-x)*math.cos(ang)-(v[1]-z)*math.sin(ang) for v in p]; d,w=max(u)-min(u),max(v_)-min(v_)
            ar=abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip([(m[0]-x,m[1]-z) for m in p],[(m[0]-x,m[1]-z) for m in p[1:]])))/2; rnd=len(p)>6 and ar/(w*d+1e-9)<.88 and .8<w/(d+1e-9)<1.25
        h0=nearM(la,lo); Fo.append(dict(id=i,city=c,lat=round(la,6),lon=round(lo,6),name=t.get('name',''),t=t,x=x,z=z,w=w,d=d,ang=ang,rnd=rnd,kind='fountain',year=num(re.sub(r'\D*(\d{4}).*',r'\1',t.get('start_date',''))),model=idsM.get(i) or (h0 and h0[1]),
            small=bool(t.get('drinking_water')=='yes' or FN.search(' '.join(t.values())+' '.join(t)) or t.get('indoor')=='yes' or t.get('level') not in(None,'0'))))
Fn=[r for r in Fo if not r['model'] and not r['small']]
# ---- "needs its own model": every named or catalogued work without one, by any sculptor (the owner, 25 Dec: no date rule), best known and nearest to a tour first
TOUR=[]
for f_ in glob.glob('../src/city/**/tours.ts',recursive=True):
    for part in open(f_).read().split('stops:')if 'stops:' in open(f_).read() else re.split(r"\n  \{|id:",open(f_).read()): TOUR.append([(float(a),float(b)) for a,b in re.findall(r'lat: (-?[\d.]+), lon: (-?[\d.]+)',part)])
def tourd(la,lo):
    k=math.cos(math.radians(la)); best=9e9
    for L in TOUR:
        for a,b in zip(L,L[1:]+L[-1:]):
            ax,ay,bx,by=(a[1]-lo)*k*K,(a[0]-la)*K,(b[1]-lo)*k*K,(b[0]-la)*K; s_=max(0,min(1,-(ax*(bx-ax)+ay*(by-ay))/((bx-ax)**2+(by-ay)**2+1e-9))); best=min(best,math.hypot(ax+s_*(bx-ax),ay+s_*(by-ay)))
    return best
langs={l[7]:int(l[6] or 0) for l in tsv if len(l)>7}
def ownlist():
    kept={r['id'] for r,_ in own}; gen={p[0].split('-',1)[1]:p[1] for p in places}; rows=[]
    for r in R+Fn:
        t=r['t']; wd=t.get('wikidata') or t.get('subject:wikidata') or t.get('memorial:wikidata') or ''
        if not(r['name'] or wd) or r['kind'] in('obelisk or stele','war memorial','fountain') and not(wd or t.get('wikipedia')): continue
        d=tourd(r['lat'],r['lon']); fame=1+langs.get(r['id'],0)+(3 if r['name'] else 0)+(15 if t.get('wikipedia') else 0)+(6 if t.get('wikidata') else 2 if wd else 0); rows.append((fame/(1+d/150),r['city'],r['kind'],r['name'],t.get('artist_name',''),wd,round(d),r['id'],r['lat'],r['lon'],'stand-in or nothing' if r['id'] in kept else 'generic '+gen[r['id']] if r['id'] in gen else 'nothing or stand-in'))
    rows.sort(key=lambda v:-v[0]); open(P+'own-model.tsv','w').write('# works without a model of their own, any sculptor (source photographs must be free); best known and nearest to a tour first; metres are straight between the way points of the tours\nrank\tscore\tcity\tkind\tname\tby\twikidata\tmetres to a tour\tosm\tlat\tlon\tstands there now\n'+'\n'.join('\t'.join(map(str,(i+1,round(v[0],2))+v[1:])) for i,v in enumerate(rows))+'\n'); print('own-model list',len(rows))
CODE=collections.defaultdict(list)     # places written in the builders themselves (the garden Tino-Rossi, the parks ...): lat, lon pairs in geo/
for f_ in glob.glob('geo/**/*.hpp',recursive=True):
    for a,b in re.findall(r'\b((?:48\.[789]|37\.[78])\d{3,})\s*,\s*((?:2\.[0-4]|-122\.[345])\d{3,})\b',open(f_,errors='ignore').read()): CODE[int(float(a)*1000)].append((float(a),float(b)))
coded=lambda la,lo:any(math.hypot((a-la)*K,(b-lo)*K*math.cos(math.radians(la)))<5 for i in(-1,0,1) for a,b in CODE[int(la*1000)+i])
# ---- roads and houses round them
CELL=40; near={}
for c in O:
    g=collections.defaultdict(list); 
    for r in R+Fn:
        if r['city']==c: r['ways']=[]; r['inside']=False; r['wall']=(99,0,0); [g[int(r['x']//CELL)+i,int(r['z']//CELL)+j].append(r) for i in(-1,0,1) for j in(-1,0,1)]
    for l in open(P+f'osm/{c}-hb.jsonl'):
        f=json.loads(l); t=f['properties']; G=f['geometry']; hw=t.get('highway')
        L=[G['coordinates']] if G['type']=='LineString' else G['coordinates'][:1] if G['type']=='Polygon' else [p[0] for p in G['coordinates']] if G['type']=='MultiPolygon' else []
        if t.get('tunnel') in('yes','building_passage') or t.get('layer','0')[0]=='-' or hw in('corridor','elevator','proposed','construction'): continue
        for ln in L:
            p=[cx(c,v[1],v[0]) for v in ln]; hit={}
            for a,b in zip(p,p[1:]):
                n=int(math.dist(a,b)//CELL)+1
                for k in range(n+1): 
                    for r in g.get((int((a[0]+(b[0]-a[0])*k/n)//CELL),int((a[1]+(b[1]-a[1])*k/n)//CELL)),()): hit[id(r)]=r
            for r in hit.values():
                best=(1e9,0,0)
                for a,b in zip(p,p[1:]):
                    dx,dz=b[0]-a[0],b[1]-a[1]; s=max(0,min(1,((r['x']-a[0])*dx+(r['z']-a[1])*dz)/(dx*dx+dz*dz+1e-9))); X,Z=a[0]+s*dx,a[1]+s*dz; D=math.hypot(X-r['x'],Z-r['z']); best=min(best,(D,X,Z))
                if hw and G['type']=='LineString': r['ways'].append(best+(MOTOR.get(hw.replace('_link',''),FOOT),))
                elif not hw and t.get('building') not in('roof','no'):
                    ins=False
                    for a,b in zip(p,p[1:]):
                        if (a[1]>r['z'])!=(b[1]>r['z']) and r['x']<(b[0]-a[0])*(r['z']-a[1])/(b[1]-a[1])+a[0]: ins=not ins
                    r['inside']|=ins; r['wall']=min(r['wall'],best)
def settle(r,rad):
    """a free spot at most 2.5 m from the mapped one, or None"""
    x,z=r['x'],r['z']
    for _ in range(6):
        bad=[(w[3]+rad-math.hypot(w[1]-x,w[2]-z),w) for w in r['ways']]; bad=[b for b in bad if b[0]>.02]
        if not bad: break
        q,w=max(bad,key=lambda b:b[0]); dx,dz=x-w[1],z-w[2]; l=math.hypot(dx,dz)
        if l<.05: return None
        x+=dx/l*(q+.03); z+=dz/l*(q+.03)
        if math.hypot(x-r['x'],z-r['z'])>2.5: return None
    else: return None
    if r['wall'][0]<30 and math.hypot(r['wall'][1]-x,r['wall'][2]-z)<rad*.9: return None
    return x,z
def facing(r,x,z):
    v=num(r['t'].get('direction',''))
    if v is not None: return v%360
    q=[w for w in r['ways'] if w[0]<60]
    if not q: return h(r['id'],'b')%360
    w=min(q,key=lambda w:w[0]-(2 if w[3]==FOOT else 0)); return round(math.degrees(math.atan2(w[1]-x,w[2]-z))%360)
PUT=[]; used=collections.defaultdict(list); why=collections.Counter(); out={'paris':[],'san-francisco':[]}; wat={'paris':[],'san-francisco':[]}; use=collections.Counter(); places=[]
def pick(r,pool,looks):
    pool=[p for p in pool if p in BOX]
    if not pool: return None,None
    o=sorted(pool,key=lambda p:h(r['id'],p)); far=lambda p:min([math.hypot(a-r['x'],b-r['z']) for a,b,c,l in used[p] if c==r['city']] or [1e9])
    p=next((q for q in o if far(q)>APART),None)
    if not p: p=max(o,key=far); why['same piece nearer than 400 m']+=1
    near1=min(((math.hypot(a-r['x'],b-r['z']),l) for a,b,c,l in used[p] if c==r['city']),default=(1e9,''))[1]; L=[l for l in looks if l!=near1] or looks; return p,L[h(r['id'],'look')%len(L)]
def looks(r,k):
    m=r['t'].get('material','').lower()
    if 'marbre' in m or 'marble' in m: return ['gs-marble']
    if re.search('stone|pierre|calcaire|granit|concrete|sandstone',m): return ['gs-stone']
    if re.search('bronze|metal|copper|brass|iron|cuivre',m): return ['gs-green','gs-bronze']
    return dict(bust=['gs-bronze','gs-green','gs-marble'],figure=['gs-stone','gs-marble','gs-stone','gs-green'],saint=['gs-stone'],virgin=['gs-stone'],woman=['gs-marble','gs-stone','gs-green'],allegory=['gs-stone','gs-green','gs-marble']).get(k,['gs-green','gs-bronze'])
def ll(r,x,z): c=O[r['city']]; return round(c['lat']+z/K,7),round(c['lon']+x/(K*math.cos(math.radians(c['lat']))),7)
for r in sorted(R,key=lambda r:h(r['id'])):
    t=r['t']; n=r['name']; k=r['kind']; sf=r['city']=='san-francisco'; reg='san-francisco' if sf else 'paris'; yr=r['year']; i=r['id']
    if t.get('wikipedia') or (rank.get(i,999)<=60 and n and k not in('sculpture, unknown','figure, no name')): own.append((r,rank.get(i,''))); why['famous: needs its own model']+=1; continue
    if r['inside']: why['inside a house']+=1; continue
    if k=='relief': why['relief: left out']+=1; continue
    if coded(r['lat'],r['lon']): why['has its own form in the code']+=1; continue
    if not n and any(math.hypot(a_-r['x'],b_-r['z'])<5 for a_,b_,c_ in PUT if c_==r['city']): why['nameless, 5 m from another piece']+=1; continue
    if not r['drawn'] and marks(r['lat'],r['lon']): why['nothing drawn, but beside a landmark that may carry it']+=1; continue
    late=bool(yr and yr>=1950); lab=None
    if k=='bust': lab='bust-f' if FEM.search(n) else 'bust'
    elif k=='animal': lab=next((a for a in list(POOL)[13:] if re.search(r'\b('+a+r')s?\b',n,re.I)),None)
    elif k=='obelisk or stele': lab='stele'
    elif k=='war memorial': lab='war' if r['drawn'] else 'stele'
    elif k in('modern abstract','monument, form unknown') : lab='abstract' if k[0:3]=='mod' else 'stele'
    elif k=='sculpture, unknown': lab='abstract' if late or r['lon']<2.253 or h(i,'mod')%10<4 else 'figure'
    elif k=='figure, no name': lab='man' if sf else 'officer' if re.search('g[eé]n[eé]ral|mar[eé]chal',n,re.I) else 'figure'
    elif k=='saint': lab='virgin' if re.search('vierge|notre|madon|lady|marie|virgin',n,re.I) else 'saint'
    elif k=='standing man': lab='woman' if FEM.search(n) else 'abstract' if re.match(r"(la|le|les|l'|the|un|une) ",n,re.I) else 'officer' if re.search('g[eé]n[eé]ral|mar[eé]chal|colonel|captain',n,re.I) else 'man'
    else: lab={'standing woman':'woman','allegory':'allegory','child':'child','group':'group','seated':'seated','equestrian':'equestrian'}[k]
    if lab is None: why['animal without a piece']+=1; continue
    H=num(t.get('height')); q=dict(id='gen-'+i,name=n or 'generic '+k,range=160); c=[LIME,GRAN,LIME,CONC][h(i,'st')%4] if not sf else [GRAN,CONC,DARK][h(i,'st')%3]
    if lab=='abstract' and not re.search('statue',t.get('artwork_type','')):
        Hq=min(6,max(1.2,H or 1.8+(h(i,'h')%14)/10)); rad=Hq*.34; s=settle(r,rad)
        if not s: why['on a path, road or wall']+=1; continue
        m=t.get('material','').lower(); q.update(parts=abstract(i,Hq,STEEL if re.search('steel|acier|inox|alu',m) else CORT if 'corten' in m else LIME if re.search('stone|pierre',m) else DARK if 'bronze' in m else WHITE if 'marb' in m else None),plinthColour=CONC); piece='abstract-%d'%(h(i,'form')%6)
    elif lab=='stele':
        ob=bool(re.search('ob[eé]lis',n+t.get('man_made','')+t.get('memorial','')+t.get('artwork_type',''),re.I)); Hq=min(9,max(1,H or (4.2 if ob else 1.7+(h(i,'h')%8)/10)))
        w=.16*Hq if ob else .8; rad=w*.8 if ob else .55; s=settle(r,rad)
        if not s: why['on a path, road or wall']+=1; continue
        if ob: q['pylon']=[st(.3,(w*1.9,w*1.9)),st(Hq*.2,(w*1.35,w*1.35)),st(Hq*.7,(w,w),(w*.62,w*.62)),st(Hq*.07,(w*.62,w*.62),(.02,.02))]; T=(.3+Hq*.11,w*.675,w*1.2,min(.12,w*.16)); piece='obelisk'
        else: q['pylon'],T=pedestal('stele',w,.2,Hq,c); piece='stele'
        x=text(n)
        if x: q['text']=x; q['textAt']=[round(v,3) for v in T]
        q['plinthColour']=c
    else:
        if lab=='abstract': lab='figure'
        pool=POOL[lab] if not(sf and lab=='man') else SFMAN
        if lab=='man' and late: pool=['man-modern','man-coat']
        if lab=='officer': pool=['man-officer','man-orator','man-cloak']
        if lab=='bust' and n and any(p in BOX for p in pool[:3]): pool=pool[:3]     # no Roman under a modern name, once the others exist
        piece,look=pick(r,pool,looks(r,lab))
        if not piece: why['no piece yet for '+lab]+=1; continue
        fh=.75 if 'bust' in lab else HT.get(lab,LIB['gs-'+piece]['metres']*(1.25 if lab=='lion' else 1)); ph=1.45 if 'bust' in lab else 1.0 if lab=='child' else .7 if lab in list(POOL)[13:] else 1.5 if lab in('man','officer','allegory','saint','war') else 1.1
        if H and .4<H<12: 
            if 'bust' in lab: fh=min(1.1,max(.5,H*.36 if H>1.2 else H)); ph=max(.3,H-fh) if H>1.2 else 1.35
            else: fh=min(4.5,H if H<2.4 else H*.6); ph=.25 if H<2.4 else H-fh
        b=BOX[piece]; sc=fh/b[1]; w,d=b[0]*sc,b[2]*sc
        typ='column' if 'bust' in lab and h(i,'ped')%5<2 else 'stele' if 'bust' in lab else 'low' if ph<.62 or late else 'rock' if lab in list(POOL)[13:]+['child'] and h(i,'ped')%2 else 'square'
        if typ=='low': ph=min(ph,.5)
        if 'bust' in lab: w,d=max(.4,w*.8),max(.38,d*.8)
        s=settle(r,max(w,d)/2+.2)
        if not s: why['on a path, road or wall']+=1; continue
        q['pylon'],T=pedestal(typ,w,d,ph,c); x=text(n)
        if x and T: q['text']=x; q['textAt']=[round(v,3) for v in T]
        q.update(asset='gs-'+piece,shader=look,height=round(fh,2),plinthColour=c,lodRanges=[18,50,160]); used[piece].append((r['x'],r['z'],r['city'],look))
    PUT.append((r['x'],r['z'],r['city']))
    q['lat'],q['lon']=ll(r,*s); q['bearing']=facing(r,*s); use[piece]+=1; out[reg].append(q); why['placed: '+('stand-in before' if r['drawn'] else 'nothing before')+(' SF' if sf else ' Paris')]+=1; places.append((q['id'],piece,q['lat'],q['lon'],q['bearing'],n,r['drawn']))
# ---- fountains: stone or concrete in the statue list (rows without a model), water in the fountain list
FK=collections.Counter(); fw=collections.Counter(); table=collections.Counter()
for r in sorted(Fn,key=lambda r:h(r['id'])):
    t=r['t']; i=r['id']; sf=r['city']=='san-francisco'; reg='san-francisco' if sf else 'paris'; big=max(r['w'],r['d']); size='no outline' if not big else 'under 3 m' if big<3 else '3 to 8 m' if big<8 else '8 to 18 m' if big<18 else 'over 18 m'; table[reg[:5],size]+=1
    if marks(r['lat'],r['lon']) or coded(r['lat'],r['lon']): fw['beside a landmark']+=1; continue
    if any(o is not r and math.hypot(o['x']-r['x'],o['z']-r['z'])<14+max(o['w'],o['d'],big)/2 and (max(o['w'],o['d']),o['id'])>(big,i) for o in Fo if o['city']==r['city']): fw['part of a bigger or neighbouring fountain']+=1; continue
    if t.get('wikipedia') or t.get('wikidata'): own.append((r,'')); fw['famous: own model']+=1; continue
    if big>=18: fw['over 18 m: left']+=1; continue
    if r['inside'] and not big: fw['in a house']+=1; continue
    mod=sf or (r['year'] or 0)>1955 or r['lon']<2.253; wall=r['wall'][0]<1.6 and big<4
    ks=['wall','trough'] if wall else ['modern','jet','column','modern'] if mod else ['jet','tiers','column','figure','tiers','trough'] if big<8 else ['jet','tiers','figure','column']
    if big and big<2: ks=[k for k in ks if k in('wall','trough','modern','jet')] or ['trough']
    far=lambda p:min([math.hypot(a-r['x'],b-r['z']) for a,b,c,l in used['f-'+p] if c==r['city']] or [1e9]); o=sorted(dict.fromkeys(ks),key=lambda p:h(i,p)); k=next((p for p in o if far(p)>APART),None) or max(o,key=far)
    W=r['w'] or (2.6 if k!='trough' else 1.7); D=r['d'] or W; sq=k in('column','trough','wall') or not r['rnd']
    if k in('wall','trough'): W,D=min(max(W,1.3),2.6),min(max(min(r['d'] or .8,.9),.7),.9)
    if not sq: W=D=min(W,D)
    s=(r['x'],r['z']) if big>=2 and k not in('wall','trough') else settle(r,max(W,D)/2 if k not in('wall','trough') else .5)
    if not s: fw['on a path, road or wall']+=1; continue
    x,z=s; b=round(math.degrees(r['ang'])%360) if r['ang'] is not None and k not in('wall','trough') else facing(r,x,z)
    if k in('wall','trough') and r['wall'][0]<4: b=round(math.degrees(math.atan2(x-r['wall'][1],z-r['wall'][2]))%360)
    c=CONC if k=='modern' else [LIME,GRAN,LIME][h(i,'st')%3]; n=0 if sq else 20; rim=.24 if max(W,D)<5 else .34; hb=.5 if max(W,D)<5 else .6; o_=dict(sides=n) if n else {}; q=dict(id='genf-'+i,name=r['name'] or 'generic fountain',range=220,plinthColour=c,bearing=b); p=[]; Y=hb-.1
    if k!='modern': q['parts']=[dict(st(hb,(W,D),rim=rim,deep=.16,**o_),at=[0,0,0])]; p.append(dict(kind='pool',at=[0,round(Y-.02,2),0],w=r2(W-2*rim),d=r2(D-2*rim),sides=n or 4))
    TA=2*math.pi/10
    S=lambda y,hh,bb,tt=None,x=0,zz=0,**o2:q['parts'].append(dict(st(hh,bb,tt,**o2),at=[r2(x),r2(y),r2(zz)]))
    m=min(W,D)
    if k=='jet': hj=min(6,max(1,m*.55)); S(.1,Y+.02,(.36,.36),(.24,.24),sides=12); p+=[dict(kind='jet',at=[0,round(Y,2),0],height=r2(hj),r=.035+hj*.008),dict(kind='foam',at=[0,round(Y,2),0],r=r2(m*.22))]
    elif k=='tiers':
        y=.1; R1=m*.27
        for a in range(3 if m>4 else 2): f=1-.38*a; hh=min(1.1,m*.24)*(1-.15*a)+(.35 if a==0 else 0); S(y,hh,(R1*.42*f,)*2,(R1*.3*f,)*2,sides=12); y+=hh; S(y,.2*f+.05,(R1*.5*f,)*2,(R1*2*f,)*2,sides=20); y+=.2*f+.05; nx=R1*f*(1.35 if a==0 else 1.2); y1=Y-.1 if a==0 else y-hh-.2*f; p+=[dict(kind='arc',**{'from':[r2(math.sin(q_*TA)*R1*f),r2(y-.03),r2(math.cos(q_*TA)*R1*f)],'to':[r2(math.sin(q_*TA)*nx),r2(y1),r2(math.cos(q_*TA)*nx)]},rise=.05,r=.018) for q_ in range(10)]
        p.append(dict(kind='jet',at=[0,r2(y-.1),0],height=.45,r=.035))
    elif k=='column': a=max(.45,min(1.1,m*.18)); hh=min(3.4,1.5+m*.22); S(.1,.6,(a*1.5,a*1.5)); S(.7,hh-.7,(a,a),(a*.86,a*.86)); S(hh,.16,(a*1.25,a*1.25)); S(hh+.16,a*.6,(a*.8,a*.8),(.04,.04)); p+=[dict(kind='arc',**{'from':[r2(e[0]*a*.5),1.15,r2(e[1]*a*.5)],'to':[r2(e[0]*(a*.5+m*.16)),r2(Y-.1),r2(e[1]*(a*.5+m*.16))]},rise=.08,r=.025) for e in((1,0),(-1,0),(0,1),(0,-1))]
    elif k=='figure':
        P_=[v for v in('boy-fish','dolphin','season-summer','woman-draped') if v in BOX]; u,look=pick(r,P_,['gs-green','gs-bronze'] if h(i)%3 else ['gs-stone'])
        if not u: fw['no figure yet']+=1; continue
        fh=min(2.2,max(1,m*.3)); sc=fh/BOX[u][1]; fr=max(BOX[u][0],BOX[u][2])*sc; ph=min(1.3,.75+m*.08); ps,_=pedestal('fountain',fr,fr,ph,c); q.update(asset='gs-'+u,shader=look,height=r2(fh),pylon=ps,lodRanges=[18,50,220]); used[u].append((r['x'],r['z'],r['city'],look)); f_=fr/2+.1; p+=[dict(kind='arc',**{'from':[r2(math.sin(a)*f_),r2(ph*.7),r2(math.cos(a)*f_)],'to':[r2(math.sin(a)*(f_+m*.17)),r2(Y-.1),r2(math.cos(a)*(f_+m*.17))]},rise=.06,r=.02) for a in(0,1.571,3.142,4.712)]
    elif k=='wall': S(0,2.0,(W*.92,.26),zz=-D/2-.1); S(2.0,.14,(W*1.04,.4),zz=-D/2-.1); S(2.14,.34,(W*.8,.26),(.2,.2),zz=-D/2-.1); S(1.12,.34,(.34,.2),(.26,.16),zz=-D/2+.06,sides=8); p+=[dict(kind='arc',**{'from':[0,1.2,r2(-D/2+.17)],'to':[0,r2(Y-.1),r2(-D/2+.42)]},rise=.03,r=.025)]
    elif k=='trough': S(0,1.25,(.36,.3),(.3,.26),zz=-D/2-.12); S(1.25,.16,(.42,.36),(.1,.1),zz=-D/2-.12); p+=[dict(kind='arc',**{'from':[0,.98,r2(-D/2+.05)],'to':[0,r2(Y-.1),r2(-D/2+.36)]},rise=.02,r=.02)]
    else: q['parts']=[dict(st(.13,(W,D),**o_),at=[0,0,0],colour='#7d7b77')]; e=max(1,min(3,int(m/1.6))); g=m/(e+.6); p+=[dict(kind='jet',at=[r2((a-(e-1)/2)*g),.05,r2((b_-(e-1)/2)*g)],height=r2(min(2.6,.6+m*.12)*(1+.35*((a+b_)%2))),r=.035) for a in range(e) for b_ in range(e)]; p.append(dict(kind='pool',at=[0,.06,0],w=r2(W-.3),d=r2(D-.3),sides=n or 4))
    q['lat'],q['lon']=ll(r,x,z); out[reg].append(q); wat[reg].append(dict(lat=q['lat'],lon=q['lon'],bearing=b,pieces=p)); used['f-'+k].append((r['x'],r['z'],r['city'],'')); FK[reg[:5],k]+=1; places.append((q['id'],'fountain-'+k,q['lat'],q['lon'],b,r['name'],False))
# ---- works a landmark already carries: an attached statue has no lat/lon of its own, so the list of models misses it (statues.hpp attachPlace; the Concorde's cities)
words=lambda s:set(re.findall(r'[a-z0-9]{3,}',unicodedata.normalize('NFD',s.lower()).encode('ascii','ignore').decode()))-{'generic','statue','monument','fontaine','les','des','aux','the'}
def attached():
    A=[]
    for reg in('paris','san-francisco'):
        L='../public/landmarks/'+reg; host={}
        for f in[L+'.json']+sorted(glob.glob(L+'/*.json')):
            j=json.load(open(f))
            for l in(j if isinstance(j,list) else j.get('landmarks',[])):
                if 'lat' in l: host.setdefault(l.get('name'),l)
        for f in glob.glob(L+'-statues.json')+glob.glob(L+'-statues-img2glb.json'):
            for r in json.load(open(f)):
                a=r.get('attach'); o=a and host.get(a['to'])
                if not o or r.get('lat'): continue
                t=math.radians(o.get('rotateDeg',0)); d=o.get('offset',[0,0,0]); x,_,z=a['at']
                A.append((o['lat']+(z*math.cos(t)-x*math.sin(t)+d[2])/K,o['lon']+(x*math.cos(t)+z*math.sin(t)+d[0])/(K*math.cos(math.radians(o['lat']))),words(r.get('name',''))))
    return A
ATT=attached()
covered=lambda q:any(math.hypot((a-q['lat'])*K,(b-q['lon'])*K*math.cos(math.radians(a)))<5 and words(q['name'])&w for a,b,w in ATT)     # near and the same name
for g in out: out[g]=[q for q in out[g] if not covered(q)]     # dropped here, after the choosing, so that no other place changes its piece
for g in out: json.dump(out[g],open(f'../public/landmarks/{g}-statues-generic.json','w'),ensure_ascii=False,separators=(',',':')); json.dump(wat[g],open(f'../public/landmarks/{g}-fountains-generic.json','w'),ensure_ascii=False,separators=(',',':'))
json.dump(places,open(P+'places.json','w'),ensure_ascii=False); ownlist()
print('baked stand-ins',dict(bakedN),'| rows without model, by what stands there:',collections.Counter((r['city'][:5],'stand-in' if r['drawn'] else 'nothing') for r in R)); print(dict(why)); print('pieces',dict(use)); print('fountains mapped',collections.Counter(r['city'][:5] for r in Fo),'small/drinking',sum(r['small'] for r in Fo),'with model',sum(bool(r['model']) for r in Fo),'by size',dict(table)); print(dict(FK),dict(fw))
T=collections.Counter((r['kind'],r['city'][0],r['drawn']) for r in R); print('\n'.join(f"{k}: Paris stand-in {T[k,'p',True]}, nothing {T[k,'p',False]}; SF nothing {T[k,'s',False]}" for k in sorted({r['kind'] for r in R})))
