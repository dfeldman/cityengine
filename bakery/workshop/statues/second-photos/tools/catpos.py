import json,math,re,sys,time,urllib.request,urllib.parse
S='/private/tmp/claude-501/s/488744139080/scratchpad/'
def api(**k):
    k.update(format='json',action='query'); u='https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode(k)
    for t in range(6):
        try: r=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'statue-check/1.0'}),timeout=60)); time.sleep(2.5); return r
        except Exception as e: print('wait',e,flush=True); time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 25)+3)
    return {}
seen=set(); names=set()
T=[f'{w} in Paris {n} arrondissement' for w in('Statues','Outdoor sculptures','Sculptures','Busts','Monuments and memorials') for n in ['1er']+[f'{i}e' for i in range(2,21)]]+['Busts in Paris','Statues in Hauts-de-Seine','Statues in Meudon','Statues in Montrouge','Statues in Suresnes','Statues in Neuilly-sur-Seine','Statues in Nanterre','Statues in Courbevoie','Statues in Parc de Saint-Cloud','Sculptures in Sèvres','Statues in Boulogne-Billancourt','Sculptures in Boulogne-Billancourt','Outdoor sculptures in La Défense','Sculptures in La Défense','Statues of Madonna and Child in Paris','Equestrian statues in Paris','Fountains in Paris by name']
G=[r for r in json.load(open(S+'ranked.json'))]; hits={}
def flush(L):
    for i in range(0,len(L),50):
        j=api(prop='coordinates',colimit=500,titles='|'.join(L[i:i+50]))
        for p in j.get('query',{}).get('pages',{}).values():
            for c in p.get('coordinates',[])[:1]:
                x=(c['lon']-2.332)*73228; z=(c['lat']-48.8605)*111320
                for r in G:
                    d=math.hypot(r['x']-x,r['z']-z)
                    if d<32: hits.setdefault(r['osm'],[]).append((round(d),p['title'][9:])); print(r['osm'],r['kind'],r['name'],'<-',p['title'][9:],round(d),'m; tour',round(r['d']),flush=True)
    json.dump(hits,open(S+'gen/hits.json','w'),ensure_ascii=False)
buf=[]
for t in T:
    for x in api(list='categorymembers',cmtitle='Category:'+t,cmtype='subcat',cmlimit=500).get('query',{}).get('categorymembers',[]):
        if x['title'] not in seen: seen.add(x['title']); buf.append(x['title'])
    if len(buf)>=50: flush(buf); buf=[]
flush(buf); print('CATDONE',len(seen))
