# round 2's rows (runs again and again: its own rows are replaced)
import json,re,os,math
os.chdir(os.path.dirname(os.path.abspath(__file__)))   # its inputs lie beside it
LION='concrete'
W='/Users/dfeldman/cityengine/.claude/worktrees/port-traced'; KIT='/Users/dfeldman/assetkit'
def ll(x,z): return {'lat':round(z/111320+48.8605,7),'lon':round(x/73228+2.332,7)}
O=(-4055.87,-1589.25); u=(-.8435,.5371); v=(-u[1],u[0])
brg=lambda dx,dz: round(math.degrees(math.atan2(dx,dz))%360,1)
CC='Photograph by Romainbehar, CC0'
M=[('abondance',"L'Abondance",'prow of the 15e bank\'s boat, upstream',39.5,-1,"Paris 15e - Pont Mirabeau - L'Abondance (Jean-Antoine Injalbert) 01.jpg"),('commerce','Le Commerce','stern of the 15e bank\'s boat, downstream',39.5,1,'Paris 15e - Pont Mirabeau - Le Commerce (Jean-Antoine Injalbert) 02.jpg'),
('navigation','La Navigation','stern of the 16e bank\'s boat, upstream',139.3,-1,'Paris 16e - Pont Mirabeau - La Navigation (Jean-Antoine Injalbert) 01.jpg'),('ville','La Ville de Paris','prow of the 16e bank\'s boat, downstream',139.3,1,'Paris 16e - Pont Mirabeau - La Ville de Paris (Jean-Antoine Injalbert) 01.jpg')]
L2=json.load(open('dl/list2.json')); rows=[]
for k,n,where,s,side,photo in M:
    p=L2.get('File:'+photo,{}); o=side*(9.8 if k=='commerce' else 9.2); x,z=O[0]+u[0]*s+v[0]*o,O[1]+u[1]*s+v[1]*o
    if not os.path.exists(f'{KIT}/public/img2glb/guided/mir2-{k}'): print('no model yet',k); continue
    rows.append({'id':f'mir2-{k}','name':f'Pont Mirabeau: {n} (Jean-Antoine Injalbert, 1896), {where}','asset':f'mir2-{k}',**ll(x,z),'y':-6.4,'height':5.6,'bearing':brg(v[0]*side,v[1]*side),
      'pylon':[{'h':1.35,'base':[8.8,11.2],'top':[8.8,11.2],'sides':28,'colour':'#a9a393'},{'h':1.1,'base':[7.4,9.6],'top':[7.2,9.4],'sides':28,'colour':'#b4ae9e'}],'lodRanges':[90,450],'range':450,'note':f'Bronze on the round stepped stone of the river pier; place from the IGN 2018 aerial, height from photographs (up to the parapet). Trellis 2 from "{photo}" ({p.get("by","?")}, {p.get("lic","?")}).'})
if os.path.exists(f'{KIT}/public/img2glb/guided/alex3-lion-gardet'):
    A=json.load(open(W+'/public/landmarks/paris-statues.json')); 
    # the right-bank pair: OSM 48.8643778,2.3140792 (upstream); its twin by the bridge's axis
    ax=((2.3139283+2.3132603)/2-2.332)*73228,((48.8642502+48.8642334)/2-48.8605)*111320; e=((2.3140792-2.332)*73228,(48.8643778-48.8605)*111320); t=math.radians(4.4); d=(math.sin(t),math.cos(t)); r=(d[1],-d[0]); q=(e[0]-ax[0])*r[0]+(e[1]-ax[1])*r[1]; w=(e[0]-2*q*r[0],e[1]-2*q*r[1]); print('lion offset from the axis',round(q,1))
    for nm,pt,id_ in (('upstream',e,'ne'),('downstream',w,'nw')):
        rows.append({'id':f'alex3-lion-gardet-{id_}','name':f'Pont Alexandre III: Lion conduit par un enfant (Georges Gardet, 1900), right-bank {nm} corner','asset':'alex3-lion-gardet',**ll(*pt),'y':json.load(open('lion_y.json'))[id_],'height':3.3,'bearing':4.4,'pylon':[{'h':1.45,'base':[4.9,2.7],'top':[4.9,2.7]}],'plinth':[4.6,2.4,2.3],'plinthColour':'#d6cfc2','lodRanges':[90,400],'range':400,'clear':[[ll(*pt)['lat'],ll(*pt)['lon']]],'note':'Stone. '+('Place: OSM.' if id_=='ne' else 'Place by the bridge\'s symmetry.')+' From "Lion and child by Georges Gardet Pont Alexandre-III Paris.jpg" ('+L2['File:Lion and child by Georges Gardet Pont Alexandre-III Paris.jpg']['by']+', '+L2['File:Lion and child by Georges Gardet Pont Alexandre-III Paris.jpg']['lic']+'); one model for both corners (the two groups differ a little in truth).'})
f=W+'/public/landmarks/paris-statues.json'; j=json.load(open(f)); keep=[r for r in j if not re.match('mir2-|alex3-lion-gardet',r['id'])]
for r in keep:   # finishes
    if 'renommee' in r['id']: r['shader']='gilt'
    if r['id'].startswith('alex3-lion-dalou'): r['shader']=LION
open(f,'w').write(json.dumps(keep+rows,ensure_ascii=False,indent=2)); print(len(j),'->',len(keep+rows),'bh2',sum(r['id'].startswith('bh2-') for r in keep),'bh',sum(r['id'].startswith('bh-') for r in keep))
f=W+'/public/landmarks/paris-statues-img2glb.json'; raw=open(f).read(); j=json.loads(raw); out=[]
have={r['id'] for r in rows}
OLD={'la-navigation':'mir2-navigation','la-ville-de-paris-injalbert':'mir2-ville','le-commerce':'mir2-commerce'}
for r in j:
    if OLD.get(r['id']) in have: continue
    if r['id'].startswith('cavalier-'):   # heads in towards the bridge, warriors on the bank's side: photographs with known camera places; pedestals from the IGN 2024 aerial
        k=r['id'][9:]; right=k in('arabe','grec'); r.update({'y':-3.0,'bearing':{'arabe':314,'grec':17,'gaulois':134,'romain':134}[k],'pedestalBearing':134,'height':{'gaulois':4.0}.get(k,4.4),'plinth':[5.4,3.4,4.4],'pylon':[{'h':7.15 if right else 6.5,'base':[5.7,3.7],'top':[5.6,3.6]}]})
        if k=='arabe': r.update(lat=48.8604251,lon=2.2914796)
        if k=='gaulois': r['asset']='cavalier-gaulois-cut'
    if r['id']=='le-zouave': x,z=-2219.97+.0644*31.6+.9979*20.9,400.74-.9979*31.6+.0644*20.9; r.update({**ll(x,z),'y':-6.4,'height':5.2,'bearing':86,'pylon':[{'h':2.1,'base':[5.2,5.4],'top':[4.3,4.5],'sides':20},{'h':.35,'base':[4.4,4.6],'top':[4.4,4.6],'sides':20}],'parts':[{'at':[0,0,-4],'h':2.0,'base':[3.8,7],'top':[3.4,7]}],'range':400,'lodRanges':[60,250]})
    out.append(r)
ind=re.match(r'\[\n( *)',raw); open(f,'w').write(json.dumps(out,ensure_ascii=False,indent=len(ind.group(1)) if ind else None)+('\n' if raw.endswith('\n') else '')); print('img2glb',len(j),'->',len(out))
f=W+'/port/assets/statue-models-paris.json'; d=json.load(open(f))
for r in rows: d['models'][r['asset']]={'front':'+z','axis':'y','metres':r['height'],'material':'textured','lods':2,'path':f'public/img2glb/guided/{r["asset"]}/{r["asset"]}.lod{{lod}}.glb'}
d['models']['cavalier-gaulois-cut']={**d['models']['cavalier-gaulois'],'path':'public/img2glb/guided/cavalier-gaulois-cut/cavalier-gaulois-cut.lod{lod}.glb'}
json.dump(d,open(f,'w'),separators=(',',':'))
