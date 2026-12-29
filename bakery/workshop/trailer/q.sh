#!/bin/bash
# on the rented machine: q.sh a|b : one of two lanes, full takes (hd2 with sound, then v2)
cd /scratch/ce/game/trailer
if [ $1 = a ]; then H=gg2,powell2,truck,gg,lombard,california,calfly,alamo; else H=latin,troca2,martyrs,germain,montmartre,opera,universite,troca3; fi
nice python3 rec.py hd2 1920x1080 30 $H sound > hd2-$1.log 2>&1
nice python3 rec.py v2 1080x1920 30 $H > v2-$1.log 2>&1
echo DONE >> v2-$1.log
