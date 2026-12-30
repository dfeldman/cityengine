cd /scratch/rooms-fast; [ -d all ] || cp -al /scratch/rooms-sf/all all; rm -f all/sf.json all/paris.json; for c in sf paris; do cp -f --remove-destination out/$c/*_?.png all/$c/; done
python3 - <<P
import json
for c in ("paris","sf"):
    o=json.load(open(f"/scratch/rooms-sf/all/{c}.json")); n=json.load(open(f"out/{c}.json")); h={r[0] for r in o}; add=[r for r in n if r[0] not in h]; print(c,len(o),"added",[r[0] for r in add]); json.dump(o+add,open(f"all/{c}.json","w"))
P
mkdir -p pk/tools/shop-interiors pk/runtime/geo; cp si/*.py pk/tools/shop-interiors/; export PATH=/scratch/rooms-more/bin:$PATH; PP=$(echo ~/.cache/uv/archive-v0/QjI8CoZ5LhE2Zk2-*); B=/scratch/blender/now/5.2/python/bin/python3.13
PYTHONPATH=$PP nice taskset -c 0-7 python3 pk/tools/shop-interiors/pack.py /scratch/rooms-fast/all 2>&1 | grep -v Deprec | cut -c1-160 | tail -12
nice $B pk/tools/shop-interiors/look.py 2>&1 | tail -3 | cut -c1-200; ls pk/runtime/geo; echo PKDONE
