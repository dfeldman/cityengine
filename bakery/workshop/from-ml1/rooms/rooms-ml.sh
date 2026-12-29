cd /scratch/rooms; export CYCLES_CONCURRENT_STATES_FACTOR=0.3;  export SHOP_SCANS=/scratch/rooms/traced BLENDER=/scratch/blender/now/blender BPY=$(ls /scratch/blender/now/*/python/bin/python3.??)
nohup bash si/make.sh /scratch/rooms/out --gpu=optix --threads=8 --spp=256 --max=8 "$@" > log.txt 2>&1 < /dev/null &
echo $! > pid
