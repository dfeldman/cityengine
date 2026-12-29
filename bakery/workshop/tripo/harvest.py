import json,os,re,glob
K=os.path.expanduser('~/assetkit')
j={m['id']:m for m in json.load(open(K+'/models/sf-models.json'))['models']}
R=json.load(open('build/live/tripo/list.json'))
out={}
for i in R:
    ref=(j.get(i) or {}).get('reference') or ''
    d=None
    for base in (K,K+'/statues_to_model',K+'/items_to_model',K+'/models'):
        p=os.path.join(base,ref.split('/about.md')[0]) if ref else ''
        if p and os.path.isdir(p): d=p; break
    if not d:
        for base in ('statues_to_model','items_to_model','statues_to_model/paris'):
            if os.path.isdir(f'{K}/{base}/{i}'): d=f'{K}/{base}/{i}'; break
    ph=[]; imgs=[]
    if d:
        a=open(d+'/about.md').read() if os.path.exists(d+'/about.md') else ''
        imgs=sorted(f for f in os.listdir(d) if f.lower().endswith(('.jpg','.png','.jpeg','.webp')))
        for l in a.splitlines():
            m=re.search(r'\b(\d-[\w-]+\.(?:jpe?g|png))',l)
            if m:
                t=re.search(r'commons\.wikimedia\.org/wiki/(File:[^\s)\]>`|]+)',l) or re.search(r'[`"“](File:[^`"”]+)[`"”]',l) or re.search(r'["“]([^"”]+\.(?:jpe?g|png|tiff?))["”]',l,re.I) or re.search(r'(File:[^,`"]+\.(?:jpe?g|png|tiff?))',l,re.I)
                ph.append([m[1],t[1].replace('File:','') if t else None,l[:250]])
    out[i]={'ref':ref,'dir':d and d.replace(K+'/',''),'imgs':imgs,'photos':ph}
json.dump(out,open('build/live/tripo/harvest.json','w'),ensure_ascii=False,indent=1)
