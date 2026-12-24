import json,urllib.request,time,os,re
S='/private/tmp/claude-501/s/488744139080/scratchpad/gen/'; P=json.load(open(S+'picked.json')); T={x['file'][5:]:x for x in json.load(open(S+'titles.json'))}
N=dict(coulomb='Charles-Augustin de Coulomb - CNAM.jpg',papin='Denis Papin - CNAM.jpg',leblanc='Nicolas Leblanc - CNAM.jpg',chaptal='Jean-Antoine Chaptal - CNAM.jpg',gramme='Zenobie Gramme Paris.jpg',santos='Monument Santos Dumont - Saint-Cloud (FR92) - 2023-09-02 - 1.jpg',vulpian='Statue Vulpian rue Antoine-Dubois.JPG',godard='Godard square Lamartine Paris.jpg',gladiator='Légionnaire à cheval Sainte-Anne Paris.jpg')
for k,t in N.items(): P[k]=T[t]
json.dump(P,open(S+'picked.json','w'),ensure_ascii=False,indent=1)
for k,r in P.items():
    o=S+f'full/{k}.jpg'
    if os.path.exists(o) and os.path.getsize(o): continue
    u=r['url'] if r['w']<=1280 else re.sub(r'/\d+px-','/1280px-',r['thumb'])
    for t in range(6):
        try:
            b=urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'statue-check/1.0'}),timeout=90).read(); open(o,'wb').write(b); print(k,len(b),flush=True); break
        except Exception as e: print(k,e,flush=True); time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 45)+5)
    time.sleep(8)
print('DLDONE',flush=True)
