import json,os,struct
os.chdir(os.path.dirname(os.path.abspath(__file__)))   # its inputs lie beside it
K='/Users/dfeldman/assetkit/public/img2glb/guided/'; L2=json.load(open('dl/list2.json')); S={x['id']:x for x in json.load(open('spec4.json'))}
P={'abondance':("L'Abondance (Jean-Antoine Injalbert, 1896), bronze, Pont Mirabeau","Paris 15e - Pont Mirabeau - L'Abondance (Jean-Antoine Injalbert) 01.jpg"),'commerce':('Le Commerce (Jean-Antoine Injalbert, 1896), bronze, Pont Mirabeau','Paris 15e - Pont Mirabeau - Le Commerce (Jean-Antoine Injalbert) 02.jpg'),'navigation':('La Navigation (Jean-Antoine Injalbert, 1896), bronze, Pont Mirabeau','Paris 16e - Pont Mirabeau - La Navigation (Jean-Antoine Injalbert) 01.jpg'),'ville':('La Ville de Paris (Jean-Antoine Injalbert, 1896), bronze, Pont Mirabeau','Paris 16e - Pont Mirabeau - La Ville de Paris (Jean-Antoine Injalbert) 01.jpg')}
def files(i):
    out=[]
    for lod in (0,1):
        f=f'{i}.lod{lod}.glb'; b=open(K+i+'/'+f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); pr=j['meshes'][0]['primitives']
        out.append(dict(path=f,lod=lod,triangles=sum(j['accessors'][p['indices']]['count']//3 for p in pr),vertices=sum(j['accessors'][p['attributes']['POSITION']]['count'] for p in pr),kB=len(b)//1024))
    return out
D={'abondance':(3.6,4.4),'commerce':(3.7,3.0),'navigation':(2.9,4.6),'ville':(3.7,3.5)}
for k,(name,t) in P.items():
    i='mir2-'+k; s=L2.get('File:'+t); 
    if not s: print('NO CREDIT',t); continue
    im=dict(imageTitle=t,sourceUrl=s['page'],imageUrl=s['url'],author=s['by'],license=s['lic']); fs=files(i); w,l=D[k]
    json.dump({'id':i,'name':name,'notes':f'Commons: {t}, {s["lic"]}, {s["by"]}; patina and gilding painted by hand','license':s['lic'].replace(' ','-'),'attribution':f'Made from "{t}" by {s["by"]} ({s["page"]}), {s["lic"]}','sourceUrl':s['page'],'type':'3d','subtype':'sculpture','width':w,'height':5.6,'length':l,'isAi':True,'aiSourceUrls':[s['page']],'aiModel':'trellis2/generate','aiSeed':1234,'aiTool':'Modly','generator':{'script':'runtime/build/statues-recipe make.py (Blender)','params':{'parts':S[i]['parts']}},'assetKeywords':[i],'files':fs,'extra':{'model':{'kind':'statue','front':'+z','scale':{'axis':'y','metres':5.6},'material':'textured','lods':[dict(lod=f['lod'],triangles=f['triangles']) for f in fs]},'img2glb':{'version':'1','batch':'guided','subject':{},'image':im,'warnings':[]}}},open(K+i+'/meta.json','w'),ensure_ascii=False,indent=1); print(i,fs[0]['triangles'],fs[0]['kB'],s['by'],s['lic'])
m=json.load(open('/Users/dfeldman/assetkit/public/img2glb/paris/cavalier-gaulois/meta.json')); i='cavalier-gaulois-cut'; m.update(id=i,files=files(i),assetKeywords=[i]); m['notes']=str(m.get('notes') or '')+'; the false round base cut off (Blender)'; m.get('extra',{}).get('model',{}).pop('plinth',None); json.dump(m,open(K+i+'/meta.json','w'),ensure_ascii=False,indent=1); print(m.get('attribution'))
