# mendall.sh [who:pose:level,…] — build, mend the backed-up cast, rank before and after, strip of both rows (run through tools/job.py)
P=/Users/OWNER/cityengine/.claude/worktrees/port-traced/port; B=$P/build/live/clothes-tools; W=${1:-20:plaina1:0,3:plaina1:0,6:run1:0,1:plaina1:0,18:rusheda0:0,2:run1:0,32:rusheda0:0,10:plaina1:0}
zsh $B/r.sh build "tests/cloth_test tools/people/cast-mend" 2>&1 | tail -8
scp -q $B/cast-before.bin ml1.internal:/scratch/ce/cloth/before.bin
ssh ml1.internal "cd /scratch/ce/cloth; nice port/build/cast-mend before.bin new.bin > mend.log; tail -1 mend.log; for f in before new; do CAST=\$f.bin nice port/build/cloth_test rank r_\$f.tsv | head -1 & done; wait; CAST=before.bin CASTB=new.bin port/build/cloth_test strip=a.jpg what=$W"
for f in a.jpg new.bin r_before.tsv r_new.tsv mend.log; do scp -q ml1.internal:/scratch/ce/cloth/$f $B/; done
python3 -I - $B <<'Y'
import sys,csv; B=sys.argv[1]
def rd(n): return {(int(r['who']),int(r['lod'])):r for r in csv.DictReader(open(f'{B}/{n}.tsv'),delimiter='\t',quoting=3)}
a,b=rd('r_before'),rd('r_new'); ks='mean poke layer pull hole loose shard%'.split()
for k in ks: print(k, *(f"{sum(float(x[q][k]) for q in x if l is None or q[1]==l)/len([q for q in x if l is None or q[1]==l]):.1f}" for l in (0,1,2) for x in (a,b)))
print('worst after'); 
for q in sorted(b,key=lambda q:-float(b[q]['mean']))[:12]: print(q,b[q]['name'],b[q]['tags'],*(k+' '+a[q][k]+'>'+b[q][k] for k in ks))
for w in (20,3,6): print(w,*(k+' '+a[w,0][k]+'>'+b[w,0][k] for k in ks))
print('worse:',[q for q in b if float(b[q]['mean'])>float(a[q]['mean'])+3 or float(b[q]['hole'])>float(a[q]['hole'])+3 or float(b[q]['pull'])>float(a[q]['pull'])+40])
Y
grep -v 'loose 0 ' $B/mend.log | sed 's/hidden.*through,//' | head -40
