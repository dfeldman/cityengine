#!/bin/bash
# restart.sh (ml1): ends our own run and goes on with the models (what exists is skipped)
cd /scratch/bh/props; M=$(pgrep -f "bin/python models.py"); S=$(pgrep -f "bin/python skins.py"); [ -n "$M" ] && kill $M; for i in $(seq 60); do pgrep -f "bash props.sh" >/dev/null || break; sleep 2; done; [ -n "$S" ] && kill $S 2>/dev/null; sleep 2; cat log.txt >> log-old.txt
setsid nohup bash props.sh models "$@" > log.txt 2>&1 < /dev/null &
