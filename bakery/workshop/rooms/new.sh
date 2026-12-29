cd /scratch/rooms-more; export SHOP_SCANS=/scratch/rooms/traced; P=/scratch/blender/now/5.2/python/bin/python3.13
B='nice -n 15 /scratch/blender/now/blender -b --factory-startup -P si/render.py -- --out=/scratch/rooms-more/final4 --threads=6 --max=99 --size=640x432 --spp=128 --gpu=optix --force'
$B --city=paris --only=butcher0,butcher1,italian0,italian1,cheese0,cheese1; $B --city=sf --only=butcher0,butcher1,italian0,italian1
for c in paris sf; do nice -n 15 $P si/tone.py --in=/scratch/rooms-more/final4 --city=$c; done; echo ALLDONE
