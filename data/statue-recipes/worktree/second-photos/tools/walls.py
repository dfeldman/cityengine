import json,sys,urllib.request,urllib.parse,math
R={r['osm']:r for r in json.load(open('/private/tmp/claude-501/s/488744139080/scratchpad/ranked.json'))}; ids=sys.argv[1:]
q='[out:json][timeout:60];('+''.join(f"way(around:30,{R[i]['lat']},{R[i]['lon']})[building];way(around:30,{R[i]['lat']},{R[i]['lon']})[highway];" for i in ids)+');out geom tags;'
d=json.load(urllib.request.urlopen(urllib.request.Request('https://overpass-api.de/api/interpreter',data=urllib.parse.urlencode({'data':q}).encode(),headers={'User-Agent':'statue-check/1.0'}),timeout=90)); json.dump(d,open('/private/tmp/claude-501/s/488744139080/scratchpad/gen/walls.json','w'))
def near(i,key):
    o=R[i]; kx=111320*math.cos(math.radians(o['lat'])); best=None
    for w in d['elements']:
        if key not in w['tags']: continue
        P=[((p['lon']-o['lon'])*kx,(p['lat']-o['lat'])*111320) for p in w['geometry']]
        for a,b in zip(P,P[1:]):
            dx,dy=b[0]-a[0],b[1]-a[1]; L=dx*dx+dy*dy or 1; t=max(0,min(1,-(a[0]*dx+a[1]*dy)/L)); x,y=a[0]+t*dx,a[1]+t*dy; r=math.hypot(x,y)
            if best is None or r<best[0]: best=(r,round(math.degrees(math.atan2(x,y))%360),w['tags'].get('name') or w['tags'][key])
    return best and (round(best[0],1),best[1],best[2])
for i in ids: print(i,R[i]['name'],'| wall',near(i,'building'),'| way',near(i,'highway'))
