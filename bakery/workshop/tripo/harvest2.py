import json,os,re
K=os.path.expanduser('~/assetkit'); h=json.load(open('build/live/tripo/harvest.json'))
EXT=r'\.(?:jpe?g|png|tiff?)'
for i,v in h.items():
    v['map']={}
    if not v['dir']: continue
    p=f"{K}/{v['dir']}/about.md"
    if not os.path.exists(p): continue
    for l in open(p).read().splitlines():
        t=re.findall(r'`(?:File:)?([^`]+?'+EXT+r')`',l,re.I)+re.findall(r'["“](?:File:)?([^"”`]+?'+EXT+r')["”]',l,re.I)
        t=[x for x in t if not re.match(r'\d-[\w-]+'+EXT,x,re.I)]
        if not t: continue
        m=re.search(r'\b(\d)-[\w-]+\.(?:jpe?g|png)',l) or re.search(r'\bimage (\d)',l,re.I)
        n=m[1] if m else None
        if n and n not in v['map']: v['map'][n]=t[0]
json.dump(h,open('build/live/tripo/harvest.json','w'),ensure_ascii=False,indent=1)
seen=set()
for i,v in h.items():
    d=v['dir']
    if d and d not in seen:
        seen.add(d); n=sorted({f[0] for f in v['imgs'] if f[0].isdigit()})
        if set(n)-set(v['map']): print('MISSING',i,n,v['map'])
