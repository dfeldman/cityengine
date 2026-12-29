# files of categories / by name with licence, author, size, thumb. key=cat:Name | key=file:Name.jpg
import json,re,sys,time,os,urllib.request,urllib.parse
O=sys.argv[1]; out=json.load(open(O)) if os.path.exists(O) else {}
def api(**k):
    k.update(format='json',action='query',prop='imageinfo',iiprop='extmetadata|url|size',iiurlwidth=330,iiextmetadatafilter='LicenseShortName|Artist'); u='https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode(k)
    for t in range(4):
        try: r=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'statue-check/1.0'}),timeout=60)); time.sleep(4); return r
        except Exception as e: print('wait',e,flush=True); time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 25)+3)
    return {}
for q in sys.argv[2:]:
    k,s=q.split('=',1); t,s=s.split(':',1); j=api(generator='categorymembers',gcmtitle='Category:'+s,gcmtype='file',gcmlimit=30) if t=='cat' else api(titles='|'.join('File:'+x for x in s.split('|')))
    print('##',k,s[:70],flush=True)
    for p in j.get('query',{}).get('pages',{}).values():
        if 'imageinfo' not in p: print('  none',p['title']); continue
        m=p['imageinfo'][0]; e=m['extmetadata']; r=dict(file=p['title'],lic=e.get('LicenseShortName',{}).get('value'),by=re.sub('<[^>]+>','',e.get('Artist',{}).get('value','')).strip()[:60],page=m['descriptionurl'],url=m['url'],thumb=m.get('thumburl'),w=m['width'],h=m['height']); L=out.setdefault(k,[])
        if r['page'] not in[x['page'] for x in L]: L.append(r); print(len(L)-1,r['file'][5:80],'|',r['lic'],'|',r['by'][:25],r['w'],r['h'],flush=True)
    json.dump(out,open(O,'w'),ensure_ascii=False,indent=0)
