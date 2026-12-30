# totals.py TODAY.tsv NEW.tsv MIXED.tsv   cloth_test rank of three casts: means a measure and level over the 64 people stored (children and runners after them apart), and everybody in MIXED worse than in TODAY
import sys; import choose as c
R = [c.rank(f) for f in sys.argv[1:4]]; K = ('hole', 'skin', 'layer', 'loose', 'poke', 'pull', 'shard%'); n = c.PEOPLE; last = max(q[0] for q in R[0]) + 1
for t, a, b in (('people', 0, n), ('children and runners', n, last)):
    print(f'{t} ({b - a}), mean a person: today > new > mixed')
    for l in range(3): print(f'  level {l}: sum ' + ' > '.join(f'{sum(c.tear(r[w, l]) for w in range(a, b)) / (b - a):.1f}' for r in R) + ' | ' + ', '.join(k + ' ' + ' > '.join(f'{sum(float(r[w, l][k]) for w in range(a, b)) / (b - a):.1f}' for r in R) for k in K))
A, M = R[0], R[2]; bad = []
for w in range(last):
    x, y = ([c.tear(r[w, l]) for l in range(3)] for r in (A, M))
    if sum(y) > sum(x) + .05 or any(b > a + .05 for a, b in zip(x, y)): bad.append(f'{w} {A[w, 0]["name"]} ' + ' '.join(f'{a:.1f}>{b:.1f}' for a, b in zip(x, y)) + f' sum {sum(x):.1f}>{sum(y):.1f}')
print('any level or the sum higher than today:', *(bad or ['nobody']), sep='\n  ')
