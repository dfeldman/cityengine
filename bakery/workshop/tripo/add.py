exec(open('build/live/tripo/map.py').read())
F=json.load(open(D+'info.json')); p='../data/tripo-pictures.json'; o=json.load(open(p))
A={'ashurbanipal':(0,'The one close full view among the two usable pictures in the article.'),
'junipero-serra':(0,"The article's only picture of the statue, and the one saved with the model."),
'philo-farnsworth':(1,"The article's only picture of the statue; same stand and box as the model."),
'clemenceau':(3,"The article's only picture of the statue."),
'genie-liberte':(1,"The article's only close picture of the figure.")}
for i,(n,why) in A.items():
    f=F[C[i][n]]; o[i]={'file':f['title'],'page':f['page'],'by':'Richard Moch' if i=='genie-liberte' else f['by'],'licence':f['licence'],'grade':'likely','why':why}
o['philo-farnsworth']['by']=o['philo-farnsworth']['by']
json.dump(o,open(p,'w'),ensure_ascii=False,indent=1)
print(len(o), sum(v['grade']=='sure' for v in o.values()), o['philo-farnsworth']['by'])
