# count.py: every statue, bust, monument in the two city boxes (OSM), which have a model of their own, which only a stand-in, by kind -> all.json + table
import json,re,math,glob,collections,sys
P='build/live/genstat/'
def km(a,b,c,d): return math.hypot((a-c)*111320,(b-d)*111320*math.cos(math.radians(a)))
own=[];ids={}   # what exists already: places and OSM ids of the landmark manifests, statues with a model
def walk(o,f):
    if isinstance(o,dict):
        for r in ([o['osm']] if isinstance(o.get('osm'),str) else o.get('osm') or []):
            if isinstance(r,str): ids[r.replace('/','').replace('node','n').replace('way','w').replace('relation','r')]=o.get('name') or o.get('id')
        if isinstance(o.get('lat'),(int,float)) and isinstance(o.get('lon'),(int,float)): own.append((o['lat'],o['lon'],o.get('name') or o.get('id') or '',f))
        for c in o.get('clear') or []:
            if isinstance(c,list): own.append((c[0],c[1],o.get('name') or '',f))
        for k,v in o.items():
            if k not in('clear','osm'): walk(v,f)
    elif isinstance(o,list):
        for v in o: walk(v,f)
for f in glob.glob('../public/landmarks/*.json')+glob.glob('../public/landmarks/paris/*.json')+glob.glob('../public/landmarks/san-francisco/*.json'):
    if re.search('info|where|cemeter|mosaic|generic',f): continue
    try: walk(json.load(open(f)),f.split('landmarks/')[1])
    except Exception as e: print(f,e)
G=collections.defaultdict(list)
for o in own: G[int(o[0]*1000),int(o[1]*1000)].append(o)
def near(la,lo):
    best=None
    for i in(-1,0,1):
        for j in(-1,0,1):
            for o in G[int(la*1000)+i,int(lo*1000)+j]:
                d=km(la,lo,o[0],o[1])
                if d<(7 if 'statue' in o[3] else 12) and (best is None or d<best[0]): best=(d,o[2],o[3])
    return best
W=lambda s:re.compile(s,re.I)
ANIMAL=W(r'\b(lions?|cheval|chevaux|horses?|chien|dog|taureau|bull|cerf|deer|stag|ours|bear|aigle|eagle|coq|elephant|éléphant|rhinoc|chat|cat|sphinx|tigre|tiger|panth[eè]re|loup|sanglier|oiseau|bird|poisson|fish|whale|baleine|gorille|gorilla|crocodile|tortue|turtle|seal|penguin|cygne|swan|frog|grenouille|dragon|owl|bison|buffalo)\b')
SAINT=W(r'\b(saint|sainte|st|ste|notre[- ]dame|vierge|virgin|madonna|christ|jésus|jesus|our lady|calvaire|santa|fray|junipero|archange|angel|ange|crucifix|abb[eé]|pape|pope|buddha|guanyin)\b')
WAR=W(r'(morts pour|aux morts|war memorial|soldat|soldier|doughboy|guerre|veteran|poilu|combattant|résistan|resistan|déport|holocaust|shoah|victimes|bataille|regiment|régiment|navy|sailor|marin\b|1914|1939|fusill|libération)')
WOMAN=W(r"\b(femme|woman|women|girl|fille|jeanne|marie|madame|mme|reine|queen|princesse|duchesse|marquise|comtesse|nymphe?|v[eé]nus|diane|diana|flore|baigneuse|danseuse|dancer|muse|m[eè]re|mother|maternit|clio|pomone|sapho|ballerina|louise|anne|marguerite|catherine|blanche|c[eé]r[eè]s|bacchante|psych[eé]|[eè]ve|clotilde|genevi[eè]ve|dalida|simone|olympe|sarah|george sand|[eé]dith|valentine|laure|mathilde|clémence|bathilde|berthe|parisienne|florence)\b")
ALLEG=W(r"\b(la |le |l'|les )?(r[ée]publique|libert[eé]|liberty|victoire|victory|renomm[eé]e|justice|paix|peace|gloire|fame|marianne|france|art|musique|po[eé]sie|architecture|peinture|sculpture|science|commerce|industrie|agriculture|printemps|[eé]t[eé]|automne|hiver|spring|summer|autumn|winter|seine|loire|marne|afrique|am[eé]rique|asie|europe|temps|nuit|jour|aurore|fortune|abondance|triomphe|naissance|vie|force|loi|p[eé]gase|mercure|apollon|hercule|neptune|triton|bacchus|minerve|mars|jupiter|junon|h[eé]b[eé])\b")
CHILD=W(r'\b(enfants?|child|children|kids?|boy|gar[cç]on|putt[oi]|petit|ch[eé]rubins?|amours?|cupid)\b'); SEAT=W(r'\b(assise?|seated|sitting|penseur|thinker)\b'); GROUP=W(r"\b(groupe|group|famille|family|couple|baiser|kiss|lutteurs|wrestlers|bourgeois|et (?:la|le|l')|trois|three|adam)\b"); EQUES=W(r'(équestre|equestrian|horseback|cavalier|rider\b)')
MODERN=W(r'(steel|acier|inox|abstract|corten|stainless|contempor|glass|verre|plasti|polyester|aluminium|aluminum|kinetic|neon)')
NAME=W(r"^(buste |statue |monument |mémorial |memorial )?(de |du |d'|à |of |to |en hommage à )?(the )?[A-ZÉ][\wéèêëïôç.'-]+( (de |du |des |d'|von |van |la |le |y )*[A-ZÉ][\wéèêëïôç.'-]+)+"[:-1]+'+')if False else re.compile(r"^(?:[Bb]uste |[Ss]tatue |[Mm]onument |[Mm]émorial |[Mm]emorial )?(?:de |du |d'|à |of |to )?[A-ZÉ][\wéèêëïôç.'-]+(?: (?:de |du |des |d'|von |van |la |le |y )*[A-ZÉ][\wéèêëïôç.'-]+)+")
def kind(t,c):
    n=' '.join(t.get(k,'') for k in('name','name:en','description','subject','inscription','subject:name')); a=t.get('artwork_type',''); m=t.get('memorial',''); y=re.search(r'(1[4-9]|20)\d\d',t.get('start_date','')); yr=int(y.group()) if y else None; nm=t.get('name','')
    if a in('obelisk','stele','stone','column','khachkar') or t.get('man_made')=='obelisk' or m in('obelisk','stele','stone','cross','column','pillar') or re.search(r'ob[eé]lisque|obelisk|st[eè]le|colonne|column',nm,re.I): return 'obelisk or stele',yr
    if a=='relief' or re.search(r'bas-?relief|m[eé]daillon',n,re.I): return 'relief',yr
    if a=='bust' or m=='bust' or re.search(r'\bbuste?\b',nm,re.I): return 'bust',yr
    if EQUES.search(n): return 'equestrian',yr
    if m=='war_memorial' or WAR.search(nm): return 'war memorial',yr
    if ANIMAL.search(nm): return 'animal',yr
    if SAINT.search(nm) and not re.search(r'saint-[A-Z]\w+$',nm): return 'saint',yr
    if CHILD.search(nm): return 'child',yr
    if GROUP.search(nm): return 'group',yr
    if SEAT.search(n): return 'seated',yr
    if WOMAN.search(nm): return 'standing woman',yr
    if a=='sculpture' and (MODERN.search(t.get('material','')+n) or (yr and yr>=1955) or c=='san-francisco' and not NAME.match(nm)): return 'modern abstract',yr
    if ALLEG.search(nm): return 'allegory',yr
    if NAME.match(nm) or t.get('subject:wikidata'): return 'standing man',yr
    return {'statue':'figure, no name','sculpture':'sculpture, unknown'}.get(a or m,'monument, form unknown'),yr
rows=[]
for c in('paris-centre','san-francisco'):
    B=[float(v) for v in open(P+f'osm/{c}.box').read().split(',')]
    for l in open(P+f'osm/{c}.jsonl'):
        f=json.loads(l); t=f['properties']; a=t.get('artwork_type',''); m=t.get('memorial','')
        if m in('plaque','stolperstein','blue_plaque','ghost_bike','tree','bench','garden','park','ship','vehicle','cannon','anchor','street_lamp','clock','grave','wall','plate') or a and a not in('statue','sculpture','bust','relief','stele','obelisk','column','stone','khachkar'): continue
        if not(a or m in('statue','bust','sculpture','stele','obelisk','war_memorial','stone','cross','column') or t.get('man_made')=='obelisk' or t.get('historic')=='monument' and not t.get('building')): continue
        if t.get('indoor')=='yes' or t.get('level') not in(None,'0') or re.search('wall|building|facade|ceiling',t.get('support','')+t.get('location','')) or t.get('disused') or t.get('razed'): continue
        q=[]
        def fl(x):
            if isinstance(x[0],(int,float)): q.append(x)
            else: [fl(v) for v in x]
        fl(f['geometry']['coordinates']); lo=sum(v[0] for v in q)/len(q); la=sum(v[1] for v in q)/len(q)
        if not(B[0]<=lo<=B[2] and B[1]<=la<=B[3]): continue
        i=f['id']
        if i[0]=='a': n=int(i[1:]); i='w%d'%(n//2) if n%2==0 else 'r%d'%((n-1)//2)   # (areas carry 2 x id)
        k,yr=kind(t,c); h=near(la,lo); mod=ids.get(i) or (h and h[1]) or None
        rows.append(dict(id=i,city=c,lat=round(la,6),lon=round(lo,6),kind=k,year=yr,name=t.get('name',''),model=mod,size=round(max(km(la,lo,v[1],v[0]) for v in q),1),t=t))
seen=set();out=[]
for r in rows:
    if (r['city'],r['id']) not in seen: seen.add((r['city'],r['id'])); out.append(r)
for r in out: t=r['t']; r['drawn']=bool(r['city']=='paris-centre' and r['id'][0]=='n' and t.get('artwork_type',t.get('memorial','')) in('statue','bust','sculpture') and (t.get('tourism')=='artwork' or t.get('historic')=='memorial'))
json.dump(out,open(P+'all.json','w'),ensure_ascii=False)
T=collections.Counter((r['city'][0],r['kind'],'m' if r['model'] else 'd' if r['drawn'] else 'n') for r in out)
print(f"{'kind':24}| Paris: model, stand-in, nothing | SF: model, nothing")
for k in sorted({x[1] for x in T}): print(f"{k:24}| "+' '.join(f"{T['p',k,s]:5}" for s in 'mdn')+' | '+' '.join(f"{T['s',k,s]:5}" for s in 'mn'))
