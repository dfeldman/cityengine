# shot.sh out.png bin W H SC views "cars" [levels]
R=/scratch/cars-lod; o=$1; b=$2; shift 2; ssh ml1.internal "cd $R && GP=1 ./cars_view $b skins o.ppm $1 $2 $3 $4 '$5' ${6:-012}" && scp -q ml1.internal:$R/o.ppm build/cars/view/o.ppm && python3 -I -c "from PIL import Image;import sys;Image.open('build/cars/view/o.ppm').save('$o')"
