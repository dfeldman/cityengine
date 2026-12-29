
import csv,sys
def rd(n): return {(int(r['who']),int(r['lod'])):r for r in csv.DictReader(open(n),delimiter='\t',quoting=3)}
a,b=rd('r_before.tsv'),rd('r_new.tsv'); F=lambda x,w,l,k: float(x[w,l][k]); ok=[];no=[]
for w in range(80):
    A=[F(a,w,l,'mean') for l in (0,1,2)]; B=[F(b,w,l,'mean') for l in (0,1,2)]
    if max(A[:2])<15: continue
    good=B[0]<A[0]+1 and B[1]<A[1]+1 and B[2]<A[2]+10 and all(F(b,w,l,'hole')<F(a,w,l,'hole')+2 for l in (0,1))
    (ok if good else no).append(w)
open('only.txt','w').write(','.join(map(str,ok)))
print('mended',len(ok),'| refused',[(w,b[w,0]['name'],a[w,0]['mean'],b[w,0]['mean']) for w in no],'| untouched',80-len(ok)-len(no))
n=lambda w: b if w in ok else a
for k in ('mean','loose','shard%','pull','hole'): print(k,*(f"{sum(F(a,w,l,k) for w in range(80))/80:.1f}>{sum(F(n(w),w,l,k) for w in range(80))/80:.1f}" for l in (0,1,2)))
print('worst left',[(w,n(w)[w,0]['name'][:16],F(n(w),w,0,'mean')) for w in sorted(range(80),key=lambda w:-F(n(w),w,0,'mean'))[:8]])
for w in (20,3,6,2): print(w,a[w,0]['mean'],b[w,0]['mean'],'loose',b[w,0]['loose'],'pull',a[w,0]['pull'],b[w,0]['pull'])
