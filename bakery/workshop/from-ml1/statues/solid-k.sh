# raw/*-trel-SEED.glb named on the command line -> closed skin and eight views (pic/NAME), processor only
cd /scratch/bh; export CUDA_VISIBLE_DEVICES=; mkdir -p pic log-solid
one(){ f=raw/$1.glb; n=$(echo $1 | sed -E 's/-trel-1234$//; s/-trel-7$/-7/'); [ -s pic/$n/y315.png ] && return
 nice -n 15 ~/apps/blender-4.5.15-linux-x64/blender -b -P solid.py -- $f raw/$n-solid.glb .003 2 45,90,135,180,225,270,315 pic/$n > log-solid/$n.txt 2>&1; echo $n $(grep PART log-solid/$n.txt | tail -1); }
export -f one; printf '%s\n' "$@" | xargs -P 4 -I{} bash -c 'one {}'; echo ALLDONE
