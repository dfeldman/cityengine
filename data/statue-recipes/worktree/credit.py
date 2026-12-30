import json,re,os,struct,hashlib,html
D=json.load(open('dl/list.json')); L=D if isinstance(D,list) else list(D.values())
def src(key):
    x=next(x for x in L if key in html.unescape(x['descriptionurl']) or key in __import__('urllib.parse').parse.unquote(x['descriptionurl'])); m=x['extmetadata']
    return dict(imageTitle=__import__('urllib.parse').parse.unquote(x['descriptionurl'].split('File:')[-1]).replace('_',' '),sourceUrl=x['descriptionurl'],imageUrl=x['url'].split('?')[0],author=html.unescape(re.sub('<[^>]+>','',m.get('Artist',{}).get('value','unknown'))).strip(),license=m['LicenseShortName']['value'])
K='/Users/dfeldman/assetkit/public/img2glb/guided/'
P={'forgerons':('Les Forgerons-riveteurs (Gustave Michel), cast-iron pier group, Pont de Bir-Hakeim','Pont_de_Bir-Hakeim_Sculpture.jpg',['forgL','forgR'],5.05,7.44,1.31),
'nautes':('Les Nautes (Gustave Michel), cast-iron pier group, Pont de Bir-Hakeim','Nautes_et_armes_de_Paris',['nau3L','nau5R'],5.05,7.44,1.31),
'electricite':("L'Électricité (Jean-Antoine Injalbert), high relief, Pont de Bir-Hakeim",'Injalbert,_L',['elec'],3.85,3.76,1.05),
'commerce':('Le Commerce (Jean-Antoine Injalbert), high relief, Pont de Bir-Hakeim','Pont_Bir_Hakeim_Paris_22',['comm'],3.85,3.84,1.1),
'science':('La Science (Jules Coutan), high relief, Pont de Bir-Hakeim','Paris_Viaduc_de_Passy_(Pont_de_Bir-Hakeim)_20151119',['sci'],3.85,3.7,1.03),
'travail':('Le Travail (Jules Coutan), high relief, Pont de Bir-Hakeim','Susan_Travers_-_Paris_XV_(FR75)_-_2026-05-30_-_2',['trav'],3.85,3.9,1.12),
'france':('La France renaissante (Holger Wederkinch, 1930), Pont de Bir-Hakeim','La_France_renaissante-2026-06-msu-2615',['fr2'],6.02,1.7,5.6)}
S={x['id']:x for x in json.load(open('spec2.json'))}
for k,(name,key,cuts,h,w,l) in P.items():
    i='bh2-'+k; s=src(key); files=[]
    for lod in (0,1):
        f=f'{i}.lod{lod}.glb'; b=open(K+i+'/'+f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); pr=j['meshes'][0]['primitives']
        files.append(dict(path=f,lod=lod,triangles=sum(j['accessors'][p['indices']]['count']//3 for p in pr),vertices=sum(j['accessors'][p['attributes']['POSITION']]['count'] for p in pr),kB=len(b)//1024))
    raws=[{'nau6L-solid-1':'nau5L-trel-1234','nau6R-solid-1':'nau5R-trel-1234'}.get(p['raw'],p['raw']) for p in S[i]['parts']]; models=sorted({'trellis2/generate' if 'trel' in r else 'hunyuan3d-2.1/generate' for r in raws}); lic=s['license'].replace(' ','-')
    cr=f'Made from "{s["imageTitle"]}" by {s["author"]} ({s["sourceUrl"]}), {s["license"]}'
    note={'forgerons':'the shield, garland, web and shoe are procedural','nautes':'the shield, ropes, sail, nets, web and shoe are procedural','france':'the bronze socle is procedural'}.get(k,'')
    json.dump({'id':i,'name':name,'notes':f'Commons: {s["imageTitle"]}, {s["license"]}, {s["author"]}'+('; '+note if note else ''),'license':lic,'attribution':cr,'sourceUrl':s['sourceUrl'],'type':'3d','subtype':'sculpture','width':w,'height':h,'length':l,'isAi':True,'aiSourceUrls':[s['sourceUrl']],'aiModel':' + '.join(models),'aiSeed':int(raws[0].split('-')[-1]),'aiTool':'Modly','generator':{'script':'runtime/build statues make.py (Blender)','params':{'parts':S[i]['parts']}},'assetKeywords':[i],'files':files,
      'extra':{'model':{'kind':'statue','front':'+z','scale':{'axis':'y','metres':h},'material':'textured','lods':[dict(lod=f['lod'],triangles=f['triangles']) for f in files]},'img2glb':{'version':'1','batch':'guided','subject':{},'image':s,'warnings':[]}}},open(K+i+'/meta.json','w'),ensure_ascii=False,indent=1)
    print(i,files[0]['triangles'],files[1]['triangles'],files[0]['kB'],'|',s['imageTitle'],'|',s['author'],'|',s['license'])
