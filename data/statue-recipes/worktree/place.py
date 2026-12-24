# the pieces' places, from the bridge's frame: axis bearing 326.8, piers of the 2026-12-06 probe (deck edges), the arch's middle from the old relief rows
import json,math
KN,KE=111320.,111320*math.cos(math.radians(48.8556)); B=56.8
def off(p,brg,d): return (p[0]+d*math.cos(math.radians(brg))/KN,p[1]+d*math.sin(math.radians(brg))/KE)
old={e['id']:e for e in json.load(open('/Users/dfeldman/cityengine/public/landmarks/paris-statues.json')) if e['id'].startswith('bh-')}
P=lambda i:(old[i]['lat'],old[i]['lon'])
def dist(a,b): return math.hypot((a[0]-b[0])*KN,(a[1]-b[1])*KE)
for k in (1,2,3,4):
    d=[i for i in old if i.endswith(f'{k}d')][0]; u=[i for i in old if i.endswith(f'{k}u')][0]; print(k,round(dist(P(d),P(u)),2),old[d]['y'])
e,c,r=P('bh-electricite'),P('bh-commerce'),P('bh-coutan-right'); mid=((e[0]+c[0])/2,(e[1]+c[1])/2); print('sep',dist(e,c),'mid',mid,'to right', dist(mid,r))
W='/Users/dfeldman/cityengine/.claude/worktrees/port-traced'
C=off(mid,B,3.94); FACE=4.5; AL=4.95; HW=27.66/2-.12+.0
IRON='Painted cast iron group on the iron web over the river pier, facing the water; places from render/bridge-structures.ts wetSpans (piers 50.65, 90.35, 170.6, 201.4 m along the outline). Four of each group (fr.wikipedia); piers 1 and 2 downstream from the photographs\' GPS, the others follow by alternation (not verified). '
STONE='High relief in the spandrel of the viaduct\'s stone arch over the Île aux Cygnes (bridge_structures.hpp MA_*). '
CR={'bh2-forgerons':'Figures from "Pont de Bir-Hakeim Sculpture.jpg" (Hispalois, CC BY-SA 3.0); shield, web and shoe procedural.','bh2-nautes':'Figures from "Paris 15e - pont de Bir-Hakeim - Nautes et armes de Paris.JPG" (Ordifana75, CC BY-SA 3.0); shield, ropes, web and shoe procedural.',
'bh2-electricite':'From "Jean-Antoine Injalbert, L\'Électricité, viaduc de Passy, pont de Bir-Hakeim, Paris.jpg" (Polymagou, CC BY-SA 4.0).','bh2-commerce':'From "Pont Bir Hakeim Paris 22.jpg" (Chabe01, CC BY-SA 4.0).','bh2-science':'From "Paris Viaduc de Passy (Pont de Bir-Hakeim) 20151119.jpg" (Guilhem Vellut, CC BY 2.0).','bh2-travail':'From "Statue France Renaissante Belvédère Susan Travers - Paris XV (FR75) - 2026-05-30 - 2.jpg" (Chabe01, CC BY-SA 4.0).','bh2-france':'From "La France renaissante-2026-06-msu-2615-.jpg" (Matthias Süßen, CC BY-SA 4.0).'}
N={'bh2-forgerons':'Les Forgerons-riveteurs (Gustave Michel)','bh2-nautes':'Les Nautes (Gustave Michel)'}
rows=[]
ll=lambda p:{'lat':round(p[0],7),'lon':round(p[1],7)}
rows.append({'id':'bh2-france','name':'Pont de Bir-Hakeim: La France renaissante (Holger Wederkinch, 1930)','asset':'bh2-france',**ll((48.8557606,2.2878413)),'y':3.4,'height':6.02,'bearing':57,'pylon':[{'h':.18,'base':[3.4,3.4],'top':[3.4,3.4],'sides':6,'colour':'#6f6c66'},{'h':.55,'base':[2.7,2.7],'top':[2.6,2.6],'sides':6,'colour':'#7c7973'}],'lodRanges':[90,450],'range':450,'note':'Bronze, 4.5 m (Musée d\'Orsay, À nos grands hommes) on its 1.5 m bronze socle and a granite block; faces up the river. '+CR['bh2-france']})
G={'1d':'bh2-forgerons','1u':'bh2-nautes','2d':'bh2-nautes','2u':'bh2-forgerons','3d':'bh2-forgerons','3u':'bh2-nautes','4d':'bh2-nautes','4u':'bh2-forgerons'}
for k in '1234':
    a=[P(i) for i in old if i.endswith(k+'d')][0]; b=[P(i) for i in old if i.endswith(k+'u')][0]; m=((a[0]+b[0])/2,(a[1]+b[1])/2)
    for f,brg in (('d',B+180),('u',B)):
        g=G[k+f]; rows.append({'id':f'{g}-{k}{f}','name':f'Pont de Bir-Hakeim: {N[g]}, pier {k} {"downstream" if f=="d" else "upstream"}','asset':g,**ll(off(m,brg,HW)),'y':round([old[i]['y'] for i in old if i.endswith(k+'d')][0]-.85,2),'height':5.05,'bearing':round(brg%360,1),'lodRanges':[70,380],'range':380,'note':IRON+CR[g]})
for i,nm,al,brg in (('electricite',"L'Électricité (Jean-Antoine Injalbert), downstream face",326.8,B+180),('commerce','Le Commerce (Jean-Antoine Injalbert), downstream face',146.8,B+180),('travail','Le Travail (Jules Coutan), upstream face',326.8,B),('science','La Science (Jules Coutan), upstream face',146.8,B)):
    rows.append({'id':'bh2-'+i,'name':'Pont de Bir-Hakeim, viaduct arch: '+nm,'asset':'bh2-'+i,**ll(off(off(C,al,AL),brg,FACE)),'y':6.6,'height':3.85,'bearing':round(brg%360,1),'lodRanges':[60,280],'range':280,'note':STONE+CR['bh2-'+i]})
import re
f=W+'/public/landmarks/paris-statues.json'; s=open(f).read(); j=json.loads(s); keep=[e for e in j if not re.match('bh2?-',e['id'])]
n=keep+rows; open(f,'w').write(json.dumps(n,ensure_ascii=False,indent=2)); print(len(j),'->',len(n))
# the C++ game's model index (tools/statue-index.py writes the same rows from the asset index)
H={'bh2-france':6.02,'bh2-forgerons':5.05,'bh2-nautes':5.05}; f=W+'/port/assets/statue-models-paris.json'; d=json.load(open(f))
for r in {r['asset'] for r in rows}: d['models'][r]={'front':'+z','axis':'y','metres':H.get(r,3.85),'material':'textured','lods':2,'path':f'public/img2glb/guided/{r}/{r}.lod{{lod}}.glb'}
json.dump(d,open(f,'w'),separators=(',',':')); print(len(rows),'rows')
