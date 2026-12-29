cd /scratch/rooms-sf; export SHOP_SCANS=/scratch/rooms/traced
nice -n 15 /scratch/blender/now/blender -b --factory-startup -P si/render.py -- --out=/scratch/rooms-sf/out --threads=6 --max=99 --size=640x432 --spp=96 --city=sf --only=hotelbar0,hotelbar1,cocktail0,cocktail1,dive0,dive1,sportsbar0,sportsbar1,winebar0,winebar1,dimsum0,dimsum1,sushi0,sushi1,whitecloth0,whitecloth1,inn0,inn1,inn2,gallery2,gallery3,hotel1,mhotel0,mhotel1,tower0,tower1,tower2,musehall0,musehall1
echo ALLDONE
