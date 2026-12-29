import sys,json,hashlib; sys.path.insert(0,'build/live/tripo'); from api import info
h=json.load(open('build/live/tripo/harvest.json')); C=json.load(open('build/live/tripo/cand.json'))
single='The only reference picture saved for this model.'
same='The folder saved for this model holds pictures by this one photographer under one licence; this is the front one.'
cut='The saved front picture is a cut-out on a plain ground, as prepared for modelling.'
P={}  # id: (folder picture number or file name, grade, why)
for i in 'beethoven-bust gandhi'.split(): P[i]=(1,'likely',single)
for i in 'bufano-st-francis pershing-golden-gate-park hercules mechanics-monument puddle-jumpers cider-press thomas-starr-king volunteer-firemen admission-day-miner'.split(): P[i]=(1,'likely',same)
for i in 'franklin-washington-square cervantes-monument'.split(): P[i]=(1,'likely',cut)
P.update({'bufano-penguins':(2,'sure','The model has the red beak tip that only this picture of the two shows.'),
'sutro-heights-lion':(1,'sure','Same view and same light on the face and mane as the model.'),
'verdi-monument':(1,'sure','Same front view, with the gilded bust that the other picture does not show.'),
'alma':(1,'likely','The only saved picture showing her under sail, as the model is.'),
'jeremiah-obrien':(1,'likely','The saved picture with the same red flag as the model.'),
'tea-garden-buddha':(1,'likely','The only saved picture with the whole figure and its halo.'),
'tea-garden-lantern-of-peace':(1,'likely','Its pale grey-blue bronze and base are closest to the model.'),
'lottas-fountain':(1,'likely','The saved picture showing the whole column, with colour like the model.'),
'tea-garden-drum-bridge':(1,'likely','One of two matching views of the arch by the same photographer.'),
'roman-gladiator':(1,'likely','Both saved pictures are by this photographer; this is the front one.'),
'lincoln-city-hall':(1,'likely','The front one of two saved pictures, showing the seated figure alone and clear.'),
'francis-scott-key-monument':(1,'likely','The front one of a series of views saved for modelling.'),
'sphinx-de-young':(1,'likely','The front one of two views saved for modelling.'),
'la-chiffonniere':(C['la-chiffonniere'][0],'likely','The only picture of the work found on Commons.'),
})
w=[t for t in C.get('presidio-spanish-cannon',[])][3:4]; o=C.get('ordonez-gun',[])[2:3]
if w: P['presidio-spanish-cannon']=(w[0],'likely','The candidate showing the gun on the same tapered block as the model.')
if o: P['ordonez-gun']=(o[0],'likely','The one candidate showing the whole gun and its carriage.')
T={}
for i,(n,g,why) in P.items(): T[i]=n if isinstance(n,str) else h[i]['map'].get(str(n))
import re
for i,t in T.items():
    if t and '...' in t:
        sp='Sphinx' in t
        cands=[c for c in C['sphinx-de-young'] if 'DSC00129' in c] if sp else []
        T[i]=cands[0] if cands else None
        if not T[i]: print('unresolved',i,t, C.get('sphinx-de-young')[:8] if sp else '')
F=info([t for t in T.values() if t])
out={}
for i,(n,g,why) in P.items():
    f=F.get(T[i]) if T[i] else None
    if not f or not f['by'] or not f['licence']: print('skip',i,T[i],f and (f['by'],f['licence'])); continue
    out[i]={'file':T[i],'page':f['page'],'by':f['by'],'licence':f['licence'],'grade':g,'why':why}
json.dump(out,open('../data/tripo-pictures.json','w'),ensure_ascii=False,indent=1)
R=json.load(open('build/live/tripo/list.json'))
print(len(out),sum(v['grade']=='sure' for v in out.values()),len(R))
import collections; print(collections.Counter(v['licence'] for v in out.values()))
print([ (i,v['by']) for i,v in out.items() if i in('lone','roman-gladiator','alma','francis-scott-key-monument','lincoln-city-hall')])
