# ph-get.py <folder> id…: Poly Haven models (CC0), glTF with 1k pictures, each in its own folder
import json,urllib.request,sys,os,concurrent.futures as F
D=sys.argv[1]; H={'User-Agent':'asset-fetch/1.0'}
get=lambda u: urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=180).read()
A=json.load(open(D+'/list.json'))
def one(i):
    f=json.loads(get('https://api.polyhaven.com/files/'+i))['gltf']['1k']['gltf']; d=f'{D}/{i}'; n=0
    L=[(i+'.gltf',f['url'])]+[(k,v['url']) for k,v in f.get('include',{}).items()]
    for k,u in L:
        p=os.path.normpath(os.path.join(d,k)); assert p.startswith(d+'/') and u.startswith('https://dl.polyhaven.org/')
        os.makedirs(os.path.dirname(p),exist_ok=True); b=get(u); open(p,'wb').write(b); n+=len(b)
    return f"{i}\t{A[i]['name']}\t{', '.join(A[i]['authors'])}\t{A[i]['polycount']}\t{n>>10} KB"
with F.ThreadPoolExecutor(4) as e:
    for i,r in zip(sys.argv[2:],[e.submit(one,i) for i in sys.argv[2:]]):
        try: print(r.result(),flush=True)
        except Exception as x: print(i,'FAILED',x)
