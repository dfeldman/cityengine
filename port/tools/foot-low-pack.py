"""foot-low-pack.py DIR OUT.hpp: the two tables of foot_low_make as a header (tools/foot-low.sh runs it)."""
import os, sys
d, o = sys.argv[1:]
s = '// Made by tools/foot-low.sh from the tiles and data/bridges-sf.txt: do not edit. Rows: edge id, on the ground (1), length, baked height at both ends, x z of both ends, kind, width, rail, distance:height ...\n#pragma once\nnamespace geo {\nnamespace footlow {\n'
for n, f in (('SF', 'san-francisco'), ('PARIS', 'paris-centre')):
    rows = open(f'{d}/{f}.tsv').read().splitlines()
    assert rows, f
    s += f'inline const char* const {n}[] = {{\n' + ''.join(f'"{r}",\n' for r in rows) + 'nullptr};\n'
    print(f, len(rows), 'ways')
open(o + '.new', 'w').write(s + '}  // namespace footlow\n}  // namespace geo\n')
os.replace(o + '.new', o)
