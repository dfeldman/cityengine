import json,urllib.request,sys
r=urllib.request.Request('https://api.polyhaven.com/assets?t=models',headers={'User-Agent':'asset-fetch/1.0'})
A=json.load(urllib.request.urlopen(r,timeout=60)); json.dump(A,open(sys.argv[1]+'/list.json','w'))
import re
for k,v in sorted(A.items()):
    t=' '.join([k,v['name']]+v.get('categories',[])+v.get('tags',[])).lower()
    if re.search(r'plant|pot|planter|shrub|bush|ivy|weed|fern|flower|grass|bench|bin|trash|hydrant|lamp|bollard|cafe|chair|table|street|leaf|leaves|barrel|crate|sign|door|bicycle',t): print(k,v.get('polycount'),'|',','.join(v.get('categories',[]))[:50])
