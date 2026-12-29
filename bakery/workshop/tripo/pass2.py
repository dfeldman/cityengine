import json,re,time,os,hashlib,urllib.request,urllib.parse,urllib.error,html
UA={'User-Agent':'credits-list/1.0 (read-only script)'}
D='build/live/tripo/'
def fetch(url,data=None):
    for t in range(8):
        time.sleep(3)
        try:
            b=urllib.request.urlopen(urllib.request.Request(url,data,UA),timeout=60).read()
            if data and b.startswith(b'{') and b'"maxlag"' in b[:200]: print('maxlag',flush=True); time.sleep(15); continue
            return b
        except urllib.error.HTTPError as e:
            print(e.code,flush=True)
            if e.code not in (429,503): return None
            time.sleep(int(e.headers.get('Retry-After') or 30*(t+1)))
        except Exception as e: print(str(e)[:50],flush=True); time.sleep(20)
def api(host,**q):
    q.update(format='json',formatversion='2',maxlag='5')
    b=fetch(f'https://{host}/w/api.php',urllib.parse.urlencode(q).encode()); return json.loads(b) if b else {}
T='Japanese Tea Garden (San Francisco)'; G='Golden Gate Park'
EN={T:'tea-garden','Ashurbanipal (sculpture)|Statue of Ashurbanipal (San Francisco)':'ashurbanipal','Balclutha (1886)':'balclutha','C.A. Thayer (1895)':'ca-thayer','Blue & Gold Fleet':'blue-and-gold-ferry','Golden Gate Ferry':'golden-gate-ferry','Eureka (ferryboat)':'eureka','USS Pampanito':'pampanito','Carnival Luminosa':'carnival-luminosa','Queen Mary 2':'queen-mary-2',
'Dewey Monument':'dewey','Goddess of Democracy':'goddess','Joseph Strauss (engineer)':'joseph-strauss','Statue of Mahatma Gandhi (San Francisco)':'gandhi','Monumento a Miguel Hidalgo (San Francisco)|Dolores Park':'miguel-hidalgo','Statue of Junípero Serra (San Francisco)':'junipero-serra','Pioneer Mother monument':'pioneer-mother','Peace Pagoda (San Francisco)|Japan Center (San Francisco)':'japantown-peace-pagoda','Philo Farnsworth':'philo-farnsworth','Sun Yat-sen (Bufano)|St. Mary\'s Square (San Francisco)':'sun-yat-sen','Lone Sailor':'lone-sailor-vista-point','McKinley Monument (San Francisco)|The Panhandle (San Francisco)':'mckinley-memorial','Willie Mays':'willie-mays','Yoda Fountain':'yoda-fountain',
'Spire (Goldsworthy)|List of public art in San Francisco':'sf-art','Buckyball (sculpture)|Exploratorium':'exploratorium-buckyball','Venus (Argent)|Trinity Place':'venus-trinity','Node (sculpture)':'roxy-paine-node','July Column':'genie-liberte','Equestrian statue of Henry IV':'henri-iv','Monument à la République':'marianne','La Chiffonnière':'x'}
FR={'Colonne de Juillet|Génie de la Liberté':'genie-liberte','Charlemagne et ses leudes':'charlemagne','Statue de Charles de Gaulle (Paris)|Avenue des Champs-Élysées':'de-gaulle','Statue de Georges Clemenceau (Paris)|Place Clemenceau (Paris)':'clemenceau','Statue de Danton (Paris)|Carrefour de l\'Odéon':'danton','Statue équestre d\'Henri IV (Pont-Neuf)|Statue équestre d\'Henri IV':'henri-iv','Statue de Jeanne d\'Arc (place des Pyramides)|Place des Pyramides':'jeanne-darc-pyramides','Monument à la République (Paris)':'marianne','Statue équestre d\'Étienne Marcel':'etienne-marcel'}
out={}
for host,M in (('en.wikipedia.org',EN),('fr.wikipedia.org',FR)):
    for titles,key in M.items():
        q=dict(action='query',prop='pageimages|images',titles=titles,piprop='name',imlimit='500',redirects='1')
        j=api(host,**q)
        for p in j.get('query',{}).get('pages',[]):
            t=([p['pageimage'].replace('_',' ')] if p.get('pageimage') else [])+[x['title'].split(':',1)[1] for x in p.get('images',[]) if re.search(r'\.jpe?g$',x['title'],re.I)]
            if t: out.setdefault(key,{}).setdefault(host[:2]+': '+p['title'],list(dict.fromkeys(t)))
        print(key,flush=True)
json.dump(out,open(D+'art.json','w'),ensure_ascii=False,indent=0)
# facts and thumbnails; big list articles only where a file name names a subject
W=re.compile(r'spire|bufano|peace|corpus|pin|crab|sea lion|guardian|hills|hands|lalanne|ape|serpent|naga|lion|okeeffe|o.keeffe|stevenson|mermaid|seal|skygate|globe|francis|time sig|pardo|wave|heart|dewey|gandhi|hidalgo|gate|pagoda|lantern|crane|heron|tea house|tsukubai|basin',re.I)
want={k:list(dict.fromkeys(t for a,v in m.items() for t in (v if len(v)<=30 and k!='sf-art' else [x for x in v if W.search(x)]) if not re.search(r'logo|map|flag of|icon|plaque',t,re.I)))[:30 if k in('tea-garden','sf-art') else 8] for k,m in out.items()}
json.dump(want,open(D+'want.json','w'),ensure_ascii=False,indent=0)
F=json.load(open(D+'info.json'))
allt=list(dict.fromkeys(t for v in want.values() for t in v if t not in F))
for i in range(0,len(allt),40):
    j=api('commons.wikimedia.org',action='query',prop='imageinfo',iiprop='url|extmetadata',iiurlwidth='330',iiextmetadatafilter='Artist|LicenseShortName',titles='|'.join('File:'+w for w in allt[i:i+40]))
    q=j.get('query',{}); back={n['to']:n['from'] for n in q.get('normalized',[])}
    for g in q.get('pages',[]):
        k=back.get(g['title'],g['title']).split(':',1)[1]
        if not g.get('imageinfo'): continue
        x=g['imageinfo'][0]; m=x.get('extmetadata',{}); v=lambda n:re.sub(r'\s+',' ',html.unescape(re.sub(r'<[^>]+>',' ',str(m.get(n,{}).get('value',''))))).strip()
        F[k]={'by':v('Artist')[:150],'licence':v('LicenseShortName'),'page':x['descriptionurl'],'thumb':x.get('thumburl'),'title':g['title'].split(':',1)[1]}
json.dump(F,open(D+'info.json','w'),ensure_ascii=False,indent=0)
for v in want.values():
    for t in v:
        f=F.get(t); p=D+'thumbs/'+hashlib.md5(t.encode()).hexdigest()[:10]+'.jpg'
        if f and f.get('thumb') and not os.path.exists(p):
            b=fetch(f['thumb'])
            if b: open(p,'wb').write(b)
print('done',flush=True)
