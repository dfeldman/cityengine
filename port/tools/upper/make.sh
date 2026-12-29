# make.sh [ids]: the levels beside every covered road of Paris made again after a new bake -> assets/upper/paris-centre.bin (builder.internal, IGN lidar from ../tools/cache/ign-mnt). NOBUILD=1; GO=1 only gen and judge again; DRY=1 leaves the asset alone; off.txt: places off by eye, by position; OFF="19 24" by number
cd "$(dirname $0)/../.." || exit 1; S=builder.internal; R=/scratch/ce/upper; C=paris-centre; O=build/live/upper2; mkdir -p $O/mnt
[ -n "$NOBUILD" ] || { ssh $S "mkdir -p $R/port/tools $R/port/bin"; rsync -azL --delete base geo tune $S:$R/port/
rsync -azL tools/upper $S:$R/port/tools/; ssh $S "cd $R; export PATH=/scratch/ce/tools/bin:\$PATH; clang++ -std=c++20 -O2 -w -include port/geo/kiosk_racks.hpp -fno-access-control -DENGINE_REPO='\"$R\"' -ffp-contract=off -DGEO_EXACT_FMA -mfma -Iport/base -Iport/geo -Iport/geo/ride -Iport/geo/sim -Iport/tests -Iport/engine/include port/tools/upper/dump.cpp -o port/bin/dump -lpthread -lz 2>&1 | grep -m5 error:"; }
rsync -azL tools/upper $S:$R/port/tools/
ssh $S "mkdir -p $R/w/mnt; cd $R; ENGINE_REPO=$R LIDLIST=1 GP_NOUPPER=1 port/bin/dump $C 2>/dev/null | grep ^LID > w/lids.txt; wc -l < w/lids.txt"; rsync -az $S:$R/w/lids.txt $O/; python3 tools/upper/mnt.py $O/lids.txt $O/mnt; rsync -az $O/mnt $S:$R/w/
B=$(python3 -c "import json;print(json.load(open('../public/cities/$C/v3/index.json')).get('bake',''))")
ssh $S "cd $R; BAKE=$B GO=$GO OFF='$OFF' bash port/tools/upper/all.sh $C '$*'"; rsync -az $S:$R/w/table.txt $S:$R/w/final.bin $S:$R/w/judge.txt $S:$R/w/check.txt $O/
[ -n "$DRY" ] || cp $O/final.bin assets/upper/$C.bin; ls -la assets/upper
