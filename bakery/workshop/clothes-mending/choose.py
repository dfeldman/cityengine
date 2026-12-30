# choose.py OLD_RANK.tsv NEW_RANK.tsv HANDS.txt [look.tsv] > choice.tsv   which people take the new outfit.  RANK: cloth_test rank; HANDS: hands_all NEW OLD (hands_test with every pose printed); look.tsv: person, ok|worse, words
# New only if holes+skin+layers+loose over the levels is LESS lower, no level is worse by more than LEVEL cm2, no hand shows more than HAND less in any pose at any level, no child or runner made of him gets worse, and the look says ok.
import csv, sys, re
LESS, LEVEL, HAND, CHILD, PEOPLE = .10, 5., .03, 1., 64      # PEOPLE: stored in the file; children and runners after them are made of these at load
def rank(f): return {(int(r['who']), int(r['lod'])): r for r in csv.DictReader(open(f), delimiter='\t', quoting=3)}
def tear(r): return sum(float(r[k]) for k in ('hole', 'skin', 'layer', 'loose'))
def hands(f):
    out = {}
    for line in open(f):
        m = re.match(r'\s*(\d+) .*?\|(.*)\|', line)
        if m: out[int(m[1])] = [(n, float(a), float(b)) for n, a, b in re.findall(r'(\S+?) (\d\.\d+)>(\d\.\d+)', m[2])]
    return out
if __name__ == '__main__':
    A, B, H = rank(sys.argv[1]), rank(sys.argv[2]), hands(sys.argv[3]); L = {}
    if len(sys.argv) > 4: L = {int(r[0]): r[1:] for r in csv.reader(open(sys.argv[4]), delimiter='\t') if r and r[0].isdigit()}
    print('person\tname\told0\told1\told2\tnew0\tnew1\tnew2\told_sum\tnew_sum\tchange%\thand_drop\thand_where\tchoice\treason')
    for w in range(PEOPLE):
        a, b = ([tear(R[w, l]) for l in range(3)] for R in (A, B)); s, t = sum(a), sum(b); drop, where = max(((y - x, n) for n, y, x in H[w]), default=(0, '-')); why = []
        if t >= s * (1 - LESS): why.append('sum not 10 % lower')
        for l in range(3):
            if b[l] > a[l] + LEVEL: why.append(f'level {l} worse by {b[l] - a[l]:.0f}')
        if drop > HAND + 1e-6: why.append(f'hand {drop:.2f} less in {where}')
        for k in sorted({q[0] for q in A if q[0] >= PEOPLE and A[q]['name'] == A[w, 0]['name']}):      # children and runners made of this one
            x, y = (sum(tear(R[k, l]) for l in range(3)) for R in (A, B))
            if y > x + CHILD or any(tear(B[k, l]) > tear(A[k, l]) + LEVEL for l in range(3)): why.append(f'its child or runner {k} worse: {x:.0f} > {y:.0f}')
        ok = not why
        if ok and L: ok = L.get(w, ['', ''])[0] == 'ok'; why.append(('look: ' if ok else 'looks worse: ') + (L[w][1] if w in L else 'not looked at'))
        print(w, A[w, 0]['name'], *(f'{x:.1f}' for x in a + b), f'{s:.1f}', f'{t:.1f}', f'{100 * (t / s - 1) if s else 0:.0f}', f'{drop:.2f}', where, 'new' if ok else 'old', '; '.join(why) or 'measures better', sep='\t')
