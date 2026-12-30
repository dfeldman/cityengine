#!/bin/zsh
# bt.sh NAME CITY: the last crash of a game on ml1, with function names (engine/app/main.cpp writes the places into the log)
ssh ml1.internal "cd /scratch/ce/game/$1/runtime; grep -A24 '^CRASH' build/live/$2/log | grep -o '(+0x[0-9a-f]*' | python3 -c '
import subprocess,bisect,sys
s=sorted((int(p[0],16),p[2]) for p in (l.split(\" \",2) for l in subprocess.run([\"nm\",\"-C\",\"build/traced/cityride\"],capture_output=True,text=True).stdout.splitlines()) if len(p)==3 and p[0])
k=[x[0] for x in s]
for l in sys.stdin: a=int(l.strip()[2:],16); i=bisect.bisect(k,a)-1; print(s[i][1][:170])'"
