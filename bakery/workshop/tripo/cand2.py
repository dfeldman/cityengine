import sys,json,re,time; sys.path.insert(0,'build/live/tripo'); from api import *
out={k:v for k,v in json.load(open('build/live/tripo/cand.json')).items() if v}
def pages(host,title):
    j=get(host,action='query',prop='pageimages|images',titles=title,piprop='name',imlimit=60,redirects=1)
    p=j['query']['pages'][0]; lead=p.get('pageimage'); t=[lead.replace('_',' ')] if lead else []
    return t+[x['title'].split(':',1)[1] for x in p.get('images',[]) if re.search(r'\.jpe?g$',x['title'],re.I)]
def cat(c): return [x['title'][5:] for x in get('commons.wikimedia.org',action='query',list='categorymembers',cmtitle='Category:'+c,cmtype='file',cmlimit=12)['query']['categorymembers']]
C={'exploratorium-buckyball':['Buckyball (Villareal)'],'bufano-peace':['Peace (Bufano)'],'pier39-crab-topiary':[],'la-chiffonniere':['La Chiffonnière (Dubuffet)'],'roxy-paine-node':['Node (Roxy Paine)'],
'philo-farnsworth':['Statue of Philo Farnsworth (San Francisco)'],'stevenson-galleon':['Robert Louis Stevenson Memorial (San Francisco)'],'skygate':['SkyGate (Barr)'],'presidio-spanish-cannon':['Cannons in the Presidio of San Francisco'],
'venus-trinity':['Venus (Argent)'],'mckinley-memorial':['McKinley Monument (San Francisco)'],'corridor-pin-blue':['Corridor Pin, Blue'],'yoda-fountain':['Yoda Fountain'],'japantown-peace-pagoda':['Peace Pagoda (San Francisco)'],
'tea-garden-pagoda':['Japanese Tea Garden (San Francisco)'],'genie-liberte':['Génie de la Liberté (July Column)'],'charlemagne':['Statue of Charlemagne (Paris)','Charlemagne et ses Leudes'],'de-gaulle':['Statue of Charles de Gaulle (Champs-Élysées)'],
'clemenceau':['Statue of Georges Clemenceau (Paris)'],'danton':['Statue of Danton (Paris)'],'henri-iv':['Equestrian statue of Henri IV (Pont-Neuf)'],'jeanne-darc-pyramides':['Statue of Joan of Arc (Place des Pyramides)'],
'marianne':['Monument à la République (Paris)'],'marianne-lion':['Monument à la République (Paris)'],'etienne-marcel':['Statue of Étienne Marcel (Paris)'],'sphinx-de-young':['Sphinxes by Arthur Putnam'],
'lalanne-ape':[],'guardians-of-the-gate':[],'naga-sea-serpent':[]}
FR={'charlemagne':'Charlemagne et ses leudes','jeanne-darc-pyramides':"Statue équestre de Jeanne d'Arc (Paris)",'marianne':'Monument à la République (Paris)','etienne-marcel':'Statue équestre d\'Étienne Marcel','danton':'Statue de Danton (Paris)','de-gaulle':'Statue de Charles de Gaulle (Paris)','clemenceau':'Statue de Georges Clemenceau (Paris)','genie-liberte':'Génie de la Liberté (Dumont)','henri-iv':'Statue équestre d\'Henri IV (Pont-Neuf)'}
for i in dict.fromkeys(list(C)+list(FR)):
    if i in out and i not in FR: continue
    t=out.get(i,[])[:4]
    try:
        if i in FR: t+=pages('fr.wikipedia.org',FR[i])[:4]
        for c in C.get(i,[]): t+=cat(c)
    except Exception as e: print(i,e)
    out[i]=list(dict.fromkeys(t))[:8]; json.dump(out,open('build/live/tripo/cand.json','w'),ensure_ascii=False)
F=info([t for v in out.values() for t in v])
print('have',{i:len(v) for i,v in out.items() if v})
import os,hashlib,urllib.request,urllib.error
os.makedirs('build/live/tripo/thumbs',exist_ok=True)
for i,v in out.items():
    for t in v:
        f=F.get(t)
        if not f or not f.get('thumb'): continue
        p='build/live/tripo/thumbs/'+hashlib.md5(t.encode()).hexdigest()[:10]+'.jpg'
        if os.path.exists(p): continue
        time.sleep(1.2)
        try: open(p,'wb').write(urllib.request.urlopen(urllib.request.Request(f['thumb'],headers=UA),timeout=60).read())
        except Exception as e:
            print('thumb',str(e)[:60],flush=True); time.sleep(30)
print('done')
