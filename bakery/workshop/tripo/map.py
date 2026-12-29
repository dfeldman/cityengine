import json,re
D='build/live/tripo/'
W=json.load(open(D+'want.json'))
def pick(key,rx): return [t for t in W.get(key,[]) if re.search(rx,t,re.I)]
C={k:W.get(k,[]) for k in ['ashurbanipal','balclutha','ca-thayer','blue-and-gold-ferry','golden-gate-ferry','eureka','pampanito','carnival-luminosa','queen-mary-2','miguel-hidalgo','japantown-peace-pagoda','philo-farnsworth','sun-yat-sen','lone-sailor-vista-point','willie-mays','exploratorium-buckyball','venus-trinity','genie-liberte','henri-iv','marianne','clemenceau','danton','jeanne-darc-pyramides','etienne-marcel','junipero-serra','joseph-strauss','yoda-fountain']}
C.update({'dewey-monument':W.get('dewey',[]),'dewey-victory':W.get('dewey',[]),'goddess-of-democracy-portsmouth':pick('goddess',r'SF|San Fr'),'marianne-lion':W.get('marianne',[]),
'bufano-peace':pick('sf-art','peace'),'goldsworthy-spire':pick('sf-art','spire'),'mckinley-memorial':pick('sf-art','mckinley'),'stevenson-galleon':pick('sf-art','stevenson'),'asawa-mermaid-fountain':pick('sf-art','mermaid|asawa|andrea'),'georgia-okeeffe':pick('sf-art','keeffe'),'naga-sea-serpent':pick('sf-art','naga|serpent'),'skygate':pick('sf-art','skygate'),'time-signature':pick('sf-art','signature'),
'tea-garden-pagoda':pick('tea-garden','pagoda'),'tea-garden-stone-pagoda':pick('tea-garden','pagoda'),'tea-garden-temple-gate':pick('tea-garden','gate(?!.*park)'),'tea-garden-main-gate':pick('tea-garden','entrance|main gate'),'tea-garden-tea-house':pick('tea-garden','tea ?house'),'tea-garden-stone-lantern':pick('tea-garden','lantern'),'tea-garden-cranes':pick('tea-garden','crane|heron')})
