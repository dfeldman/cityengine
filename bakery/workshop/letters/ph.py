import urllib.request,urllib.parse,json,time,sys,io
from PIL import Image,ImageDraw
UA={'User-Agent':'photo-lookup/1.0'}
def get(u):
    for k in range(3):
        try: return urllib.request.urlopen(urllib.request.Request(u,headers=UA),timeout=20).read()
        except Exception as e: err=e; time.sleep(8)
    print('  fail',err); return None
out=sys.argv[1]; T=[]
for q in sys.argv[2:]:
    U=('https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode({'action':'query','format':'json','generator':'search','gsrnamespace':6,'gsrsearch':q+' filetype:bitmap','gsrlimit':3,'prop':'imageinfo','iiprop':'url|timestamp|extmetadata','iiurlwidth':330})); r=get(U)
    for w in range(8):
        if r and b'too-busy' in r[:200]: time.sleep(20); r=get(U)
    if not r: continue
    P=sorted(json.loads(r).get('query',{}).get('pages',{}).values(),key=lambda p:p['index'])
    print('##',q,len(P))
    for p in P:
        i=p['imageinfo'][0]; m=i.get('extmetadata',{}); print('  ',p['title'][:80],'|',m.get('DateTimeOriginal',{}).get('value','')[:16],'|',m.get('LicenseShortName',{}).get('value',''))
        b=get(i['thumburl']); time.sleep(1.2)
        if b:
            im=Image.open(io.BytesIO(b)).convert('RGB'); im.thumbnail((250,250)); c=Image.new('RGB',(250,264)); c.paste(im,(0,14)); ImageDraw.Draw(c).text((2,1),p['title'][5:45],fill='white'); T.append(c)
    time.sleep(1.2)
n=6; S=Image.new('RGB',(250*n,264*((len(T)+n-1)//n or 1)))
for k,c in enumerate(T): S.paste(c,(k%n*250,k//n*264))
S.save(out,quality=80)
