import sys,json,os,re,time,urllib.request,urllib.parse; sys.path.insert(0,'build/live/tripo'); from api import *
T='Japanese Tea Garden (San Francisco)'
Q={ # id: (en article, commons search)
'ashurbanipal':('Statue of Ashurbanipal (San Francisco)','Ashurbanipal statue San Francisco'),
'balclutha':('Balclutha (1886)','Balclutha under sail'),
'eureka':('Eureka (ferryboat)','Eureka ferry model'),
'blue-and-gold-ferry':('Blue & Gold Fleet','Blue Gold Fleet ferry San Francisco'),
'golden-gate-ferry':('Golden Gate Ferry','Golden Gate Ferry boat'),
'carnival-luminosa':('Carnival Luminosa','Carnival Luminosa'),
'queen-mary-2':('Queen Mary 2','Queen Mary 2 side'),
'exploratorium-buckyball':(None,'Buckyball Exploratorium Villareal'),
'bufano-peace':(None,'Bufano Peace statue Brotherhood Way'),
'corpus-pier-14':(None,'Corpus sculpture Pier 14 San Francisco'),
'pier39-crab-topiary':(None,'Pier 39 crab topiary'),
'guardians-of-the-gate':(None,'Pier 39 sea lion sculpture Guardians'),
'hills-bros-coffee-drinker':(None,'Hills Bros coffee statue'),
'hope-peace-hands':(None,'Hands sculpture Palumbo Hope Peace San Francisco'),
'la-chiffonniere':(None,'Chiffonniere Dubuffet'),
'naga-sea-serpent':(None,'Naga sea serpent Golden Gate Park'),
'roxy-paine-node':(None,'Roxy Paine Node San Francisco'),
'de-young-perry-lion':(None,'de Young lion Perry sculpture'),
'philo-farnsworth':('Statue of Philo Farnsworth','Philo Farnsworth statue Presidio'),
'georgia-okeeffe':(None,'Marisol Georgia O Keeffe de Young'),
'stevenson-galleon':(None,'Robert Louis Stevenson memorial Portsmouth Square'),
'lou-seal-plaza':(None,'Seal statue ball Oracle Park'),
'skygate':(None,'SkyGate Barr Embarcadero'),
'presidio-spanish-cannon':(None,'Presidio Spanish cannon Peru Pershing Square'),
'st-francis-hugging-globe':(None,'Saint Francis globe Schmalz cathedral San Francisco'),
'ordonez-gun':(None,'Ordonez gun Presidio'),
'time-signature':(None,'Time Signature Deutsch sculpture San Francisco'),
'pardo-van-ness-lighting':(None,'Pardo Van Ness lamps'),
'venus-trinity':(None,'Venus Lawrence Argent Trinity Place'),
'wave-heart':(None,'Wave heart sculpture San Francisco General Hospital hearts'),
'mckinley-memorial':(None,'McKinley monument San Francisco Panhandle'),
'taj-mahal-houseboat':(None,'Taj Mahal houseboat Sausalito'),
'corridor-pin-blue':(None,'Oldenburg safety pin Corridor Pin blue'),
'lalanne-ape':(None,'Lalanne singe'),
'yoda-fountain':(None,'Yoda fountain Letterman'),
'sphinx-de-young':(None,'Sphinx Arthur Putnam DSC00129'),
'dewey-monument':('Dewey Monument (San Francisco)','Dewey Monument Union Square column capital'),
'tea-garden-pagoda':(T,'Japanese Tea Garden San Francisco pagoda'),
'japantown-peace-pagoda':(None,'Japantown Peace Pagoda San Francisco'),
'tea-garden-main-gate':(None,'Japanese Tea Garden San Francisco main gate'),
'tea-garden-temple-gate':(None,'Japanese Tea Garden San Francisco temple gate'),
'tea-garden-hagiwara-gate':(None,'Japanese Tea Garden San Francisco Hagiwara gate'),
'tea-garden-tea-house':(None,'Japanese Tea Garden San Francisco tea house'),
'tea-garden-stone-lantern':(None,'Japanese Tea Garden San Francisco stone lantern'),
'tea-garden-stone-pagoda':(None,'Japanese Tea Garden San Francisco stone pagoda'),
'tea-garden-cranes':(None,'Japanese Tea Garden San Francisco cranes sculpture'),
'tea-garden-tsukubai':(None,'Japanese Tea Garden San Francisco tsukubai'),
'genie-liberte':('July Column','Génie de la Liberté Bastille Dumont'),
'charlemagne':(None,'Charlemagne et ses Leudes statue parvis Notre-Dame'),
'de-gaulle':(None,'Statue de Gaulle Champs-Élysées Cardot'),
'clemenceau':(None,'Statue Clemenceau Champs-Élysées Cogné'),
'danton':(None,'Statue de Danton Odéon'),
'henri-iv':('Equestrian statue of Henry IV','Statue équestre Henri IV Pont Neuf'),
'jeanne-darc-pyramides':(None,"Jeanne d'Arc Frémiet Pyramides"),
'marianne':(None,'Marianne statue Place de la République Morice'),
'marianne-lion':(None,'Lion monument à la République Morice suffrage'),
'etienne-marcel':(None,'Statue équestre Étienne Marcel'),
}
out=json.load(open('build/live/tripo/cand.json')) if os.path.exists('build/live/tripo/cand.json') else {}
for i,(art,q) in Q.items():
    if i in out: continue
    titles=[]
    if art:
        j=get('en.wikipedia.org',action='query',prop='pageimages|images',titles=art,piprop='name',imlimit=40,redirects=1)
        p=j['query']['pages'][0]; lead=p.get('pageimage')
        if lead: titles.append(lead.replace('_',' '))
        titles+=[x['title'].split(':',1)[1] for x in p.get('images',[]) if re.search(r'\.jpe?g$',x['title'],re.I)][:5]
    j=get('commons.wikimedia.org',action='query',list='search',srsearch=q+' filetype:bitmap',srnamespace=6,srlimit=6)
    titles+=[x['title'][5:] for x in (j or {'query':{'search':[]}})['query']['search']]
    out[i]=list(dict.fromkeys(titles))[:8]
    json.dump(out,open('build/live/tripo/cand.json','w'),ensure_ascii=False)
F=info([t for v in out.values() for t in v],330)
os.makedirs('build/live/tripo/thumbs',exist_ok=True)
import hashlib
n=0
for i,v in out.items():
    for t in v:
        f=F.get(t)
        if not f or not f.get('thumb'): continue
        p='build/live/tripo/thumbs/'+hashlib.md5(t.encode()).hexdigest()[:10]+'.jpg'
        if os.path.exists(p): continue
        time.sleep(1.1)
        try: open(p,'wb').write(urllib.request.urlopen(urllib.request.Request(f['thumb'],headers=UA),timeout=60).read()); n+=1
        except Exception as e:
            if '429' in str(e): time.sleep(30)
print(len(out),n,[i for i,v in out.items() if not v])
