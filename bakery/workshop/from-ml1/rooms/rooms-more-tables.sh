cd /scratch/rooms-more; export SHOP_SCANS=/scratch/rooms/traced; P=/scratch/blender/now/5.2/python/bin/python3.13
B='nice -n 15 /scratch/blender/now/blender -b --factory-startup -P si/render.py -- --out=/scratch/rooms-more/final3 --threads=6 --max=99 --size=640x432 --spp=128 --gpu=optix'
$B --city=paris --only=restaurant0,restaurant1,restaurant2; $B --city=sf --only=pizza0
for c in paris sf; do nice -n 15 $P si/tone.py --in=/scratch/rooms-more/final3 --city=$c; done; echo ALLDONE
