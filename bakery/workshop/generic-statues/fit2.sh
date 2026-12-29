cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port || exit 1
python3 build/live/genstat/genfit.py $(awk -F'|' '{o=$1; sub(/^gs-/,"",o); t=$5; if(t>6500)t=6500; if(o ~ /bust/)t=5000; printf "genstat:%s:huny:180:%d:%s:%s ",$1,t,$4,o}' build/live/genstat/list.txt)
rsync -a assets/statue-models-generic.json ml1.internal:/scratch/bh/genstat/look/assets/; rsync -a ~/assetkit/public/img2glb/webp/gs-* ml1.internal:/scratch/bh/genstat/look/kit/
ssh ml1.internal 'cd /scratch/bh/genstat/look && nice -n 15 ~/assetkit/tools/img2glb/.venv/bin/python sheet-ml1.py 2>&1 | tail -1'; rsync -a ml1.internal:/scratch/bh/genstat/look/build/live/genstat.jpg build/live/genstat.jpg; echo FITDONE
