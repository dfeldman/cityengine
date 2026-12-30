cd /scratch/rooms-sf; export PATH=/scratch/rooms-more/bin:$PATH; B=/scratch/blender/now/5.2/python/bin/python3.13; PP=$(echo ~/.cache/uv/archive-v0/QjI8CoZ5LhE2Zk2-*)
[ -d all ] || cp -al /scratch/rooms-more/all all; [ -d pk ] || cp -a /scratch/rooms-more/pk pk
rm -f all/sf.json; cp -f --remove-destination out/sf/*_?.png all/sf/
python3 - <<'P'
import json
o=json.load(open('/scratch/rooms-more/all/sf.json')); n=json.load(open('/scratch/rooms-sf/out/sf.json')); h={r[0] for r in o}; add=[r for r in n if r[0] not in h]
print(len(o),len(n),'added',len(add)); json.dump(o+add,open('/scratch/rooms-sf/all/sf.json','w'))
P
cp -f si/*.py pk/tools/shop-interiors/; mkdir -p old; cp -n pk/public/shop-interiors/*.webp pk/runtime/geo/shop_room*.hpp old/
PYTHONPATH=$PP nice python3 pk/tools/shop-interiors/pack.py /scratch/rooms-sf/all 2>&1 | grep -v Deprec | cut -c1-160 | tail -12
nice $B pk/tools/shop-interiors/look.py /scratch/rooms-sf/all 2>&1 | tail -3 | cut -c1-200
echo PKDONE
