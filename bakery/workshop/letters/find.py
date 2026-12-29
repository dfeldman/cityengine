import json,glob,re,sys
pat=sys.argv[1]
for f in glob.glob('public/landmarks/**/*.json',recursive=True):
    try: d=json.load(open(f))
    except Exception as e: continue
    L=d if isinstance(d,list) else d.get('landmarks') or d.get('entries') or [x for v in d.values() if isinstance(v,list) for x in v]
    for e in L:
        if not isinstance(e,dict): continue
        n=str(e.get('name',''))+' '+str(e.get('procedural',''))+' '+str(e.get('id',''))
        if re.search(pat,n,re.I): print(f.split('landmarks/')[1],'|',json.dumps({k:v for k,v in e.items() if k not in('note','notes','comment','credit','source','sources')},ensure_ascii=False)[:330])
