"""IGN orthophoto (no key, ~20 cm/px) over each pair's spot, framed like shoot.ts --aerial: north up, HALF_W x HALF_W/1.75.

  python3 -I tools/pmx-pairs/aerial.py <dir>     -> <dir>/aerial/<id>.jpg (700x400)
Centre: AHEAD_M along the photo's heading from its camera (the street the photo looks down).
"""
import json, math, os, sys, urllib.request
HALF_W, AHEAD_M, ASPECT = 105, 30, 1.75   # metres; keep in step with shoot.ts AERIAL_*
WMS = 'https://data.geopf.fr/wms-r/wms?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap&LAYERS=ORTHOIMAGERY.ORTHOPHOTOS&STYLES=&CRS=EPSG:4326&FORMAT=image/jpeg'
d = sys.argv[1]; os.makedirs(f"{d}/aerial", exist_ok=True)
for p in json.load(open(f"{d}/pairs.json")):
    o = f"{d}/aerial/{p['id']}.jpg"
    if os.path.exists(o): continue
    b = math.radians(p['az']); kx = 111320 * math.cos(math.radians(p['lat']))
    la = p['lat'] + math.cos(b) * AHEAD_M / 110574; lo = p['lon'] + math.sin(b) * AHEAD_M / kx
    dla, dlo = HALF_W / ASPECT / 110574, HALF_W / kx
    u = f"{WMS}&BBOX={la-dla},{lo-dlo},{la+dla},{lo+dlo}&WIDTH=700&HEIGHT=400"
    try: urllib.request.urlretrieve(u, o)
    except Exception as e: print('fail', p['id'], e)
print(len(os.listdir(f"{d}/aerial")))
