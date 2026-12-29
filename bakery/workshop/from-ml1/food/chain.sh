#!/bin/bash
# one redo run (24 Dec): the foods, their sheet, then the props of redo.sh; each half frees the card (mlmode off) at its end
PY=~/assetkit/tools/img2glb/.venv/bin/python; cd /scratch/bh/food
bash food.sh models lobster seafood-tower tacos macarons cookies dimsum pita breadbowl sushi escargots > log.txt 2>&1
for i in $(seq 40); do tail -1 skins.txt | grep -q SKINSDONE && break; sleep 10; done
$PY sheet.py > sheet.txt 2>&1; echo FOODDONE $(date) >> chain.txt
if [ $(df --output=avail -B1 /scratch | tail -1) -gt 4000000000 ]; then cd /scratch/bh/props; bash props.sh models 2 fruitstand-pa flowerstand-pa beehive-skep wheelbarrow log-1 rock-serpentine basin-tsukubai statue-owl statue-pelican statue-eagle rockgroup-2 rockgroup-3 topiary-dino topiary-peacock sphinx statue-boar rock-mossy-2 > log-redo.txt 2>&1; fi
[ -e /scratch/ce/game/gpu-busy ] || mlmode off > /dev/null 2>&1; echo ALLDONE $(date) >> /scratch/bh/food/chain.txt
