import json,urllib.request,sys,os
D=sys.argv[1]; H={'User-Agent':'asset-fetch/1.0'}
get=lambda u: urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=120).read()
for i in sys.argv[2:]:
    f=json.loads(get('https://api.polyhaven.com/files/'+i)); K=[k for k in f if 'alpha' in k.lower() or 'opacity' in k.lower() or 'mask' in k.lower()]
    if not K: print(i,'NONE; has',list(f)); continue
    for k in K:
        r=f[k].get('1k') or f[k][sorted(f[k])[0]]; u=(r.get('png') or r.get('jpg') or next(iter(r.values())))['url']; assert u.startswith('https://dl.polyhaven.org/')
        b=get(u); n=os.path.basename(u); os.makedirs(f'{D}/{i}/textures',exist_ok=True); open(f'{D}/{i}/textures/{n}','wb').write(b); print(i,k,n,len(b)>>10,'KB')
