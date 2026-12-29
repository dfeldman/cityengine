import json,re,html,time,urllib.request,urllib.parse,os
UA={'User-Agent':'credits-list/1.0 (read-only script)'}
def get(host,**q):
    q.update(format='json',formatversion='2')
    time.sleep(1.1)
    for t in range(4):
        try:
            j=json.load(urllib.request.urlopen(urllib.request.Request(f'https://{host}/w/api.php',urllib.parse.urlencode(q).encode(),UA),timeout=60))
            if 'query' in j: return j
            print("api",str(j)[:80],flush=True); time.sleep(10)
        except urllib.error.HTTPError as e:
            if e.code!=429: raise
            time.sleep(30)
def v(m,k): return re.sub(r'\s+',' ',html.unescape(re.sub(r'<[^>]+>',' ',str(m.get(k,{}).get('value',''))))).strip()
C='build/live/tripo/info.json'
def info(titles,width=330):
    facts=json.load(open(C)) if os.path.exists(C) else {}
    want=[t for t in dict.fromkeys(titles) if t not in facts]
    for i in range(0,len(want),40):
        j=get('commons.wikimedia.org',action='query',prop='imageinfo',iiprop='url|extmetadata',iiurlwidth=width,iiextmetadatafilter='Artist|LicenseShortName',titles='|'.join('File:'+w for w in want[i:i+40]))
        back={n['to']:n['from'] for n in j['query'].get('normalized',[])}
        for g in j['query']['pages']:
            k=back.get(g['title'],g['title']).removeprefix('File:')
            if not g.get('imageinfo'): facts[k]=None; continue
            x=g['imageinfo'][0]; m=x.get('extmetadata',{})
            facts[k]={'by':v(m,'Artist')[:150],'licence':v(m,'LicenseShortName'),'page':x['descriptionurl'],'thumb':x.get('thumburl'),'title':g['title'].removeprefix('File:')}
    json.dump(facts,open(C,'w'),ensure_ascii=False,indent=0)
    return facts
