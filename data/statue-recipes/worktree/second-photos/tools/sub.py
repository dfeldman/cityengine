import json,sys,time,urllib.request,urllib.parse
C=sys.argv[1:]
for c in C:
    u='https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode(dict(format='json',action='query',list='categorymembers',cmtitle='Category:'+c,cmtype='subcat',cmlimit=500))
    for t in range(4):
        try: j=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'statue-check/1.0'}),timeout=60)); break
        except Exception as e: j={}; time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 20)+3)
    print('##',c,'|',' ; '.join(x['title'][9:] for x in j.get('query',{}).get('categorymembers',[])),flush=True); time.sleep(3)
