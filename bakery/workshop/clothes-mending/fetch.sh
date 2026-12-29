P=/Users/OWNER/cityengine/.claude/worktrees/port-traced/port; B=$P/build/live/clothes-tools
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
