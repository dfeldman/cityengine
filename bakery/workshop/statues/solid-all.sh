# every raw mesh of the batch -> raw/NAME-solid.glb and pic/NAME/yYYY.png, processor only, 4 at a time
cd /scratch/bh; export CUDA_VISIBLE_DEVICES=; mkdir -p pic log-solid
one(){ f=$1; b=$(basename $f .glb); n=$(echo $b | sed -E 's/^[gh]-//; s/-trel-1234$//; s/-trel-7$/-7/'); [ -s pic/$n/y315.png ] && return
 nice -n 15 ~/apps/blender-4.5.15-linux-x64/blender -b -P solid.py -- $f raw/$n-solid.glb .003 2 45,90,135,180,225,270,315 pic/$n > log-solid/$n.txt 2>&1; echo $n $(grep PART log-solid/$n.txt | tail -1); }
export -f one
awk '/glb/{print "raw/"$1}' photo-batch.txt | xargs -P 4 -I{} bash -c 'one {}'
echo ALLDONE
