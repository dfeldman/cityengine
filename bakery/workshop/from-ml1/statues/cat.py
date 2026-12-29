import subprocess,json,sys,time,urllib.parse
UA="photo-research-script/0.1"
def api(**k):
    k.update(format='json',action='query'); u="https://commons.wikimedia.org/w/api.php?"+urllib.parse.urlencode(k)
    for n in range(4):
        r=subprocess.run(["curl","-sfL","--max-time","60","-A",UA,u],capture_output=True); time.sleep(1.0)
        try: return json.loads(r.stdout)
        except ValueError: time.sleep(6*2**n)
    return {}
seen={}
def files(gen,**k):
    c={}
    while True:
        d=api(generator=gen,prop='imageinfo',iiprop='url|size|extmetadata',iiextmetadatafilter='LicenseShortName|Artist|GPSLatitude|GPSLongitude',iiurlwidth=330,**k,**c)
        for p in d.get('query',{}).get('pages',{}).values():
            if 'imageinfo' in p: seen.setdefault(p['title'],p['imageinfo'][0])
        if 'continue' not in d or len(seen)>700: break
        c=d['continue']
def subcats(t):
    d=api(list='categorymembers',cmtitle=t,cmtype='subcat',cmlimit=100); return [x['title'] for x in d.get('query',{}).get('categorymembers',[])]
todo=['Category:Pont de Bir-Hakeim','Category:La France renaissante']; done=set()
while todo and len(done)<30:
    c=todo.pop(0)
    if c in done: continue
    done.add(c); n0=len(seen)
    files('categorymembers',gcmtitle=c,gcmtype='file',gcmlimit=50); s=subcats(c); print(c,len(seen)-n0,s); todo+=s
for q in ['"France renaissante" Wederkinch','Bir-Hakeim Nautes','Bir-Hakeim Forgerons','Bir-Hakeim sculpture Gustave Michel','viaduc de Passy Coutan','viaduc de Passy Injalbert','Bir-Hakeim statue pont','Wederkinch']:
    n0=len(seen); files('search',gsrsearch=q,gsrnamespace=6,gsrlimit=50) if False else None
    d=api(generator='search',gsrsearch=q,gsrnamespace=6,gsrlimit=50,prop='imageinfo',iiprop='url|size|extmetadata',iiextmetadatafilter='LicenseShortName|Artist|GPSLatitude|GPSLongitude',iiurlwidth=330)
    for p in d.get('query',{}).get('pages',{}).values():
        if 'imageinfo' in p: seen.setdefault(p['title'],p['imageinfo'][0])
    print(q,len(seen)-n0)
json.dump(seen,open('dl/list.json','w'))
