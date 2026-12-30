#!/usr/bin/env python3
"""links.py: which part of the repository leans on which, from the paths written in the code. python3 tools/links.py > docs/DEPENDENCIES.md
Parts: runtime (the game), bakery (the bake), tools (one-off tools), src (the old browser game, to be deleted). Notes, comments and bakery/workshop (records of how
things were made) are left out. A file counts once for each path it names."""
import collections, os, re, subprocess
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CODE = ('.py', '.sh', '.mjs', '.js', '.ts', '.cpp', '.hpp', '.h', '.mm', '.json', '.txt'); PARTS = ('runtime', 'bakery', 'tools', 'src')
SKIP = ('bakery/workshop/', 'bakery/sources/trees/', 'bakery/tests/', 'runtime/golden/', 'runtime/engine/third_party/', 'tools/benchmark/')
PATH = re.compile(r'(?<![\w.$}~-])(?<!\w/)(?:repo:|(?:\.\./)+|/)?(runtime|bakery|tools|src)/([\w.*{}-]+(?:/[\w.*{}-]+)*)')
COMMENT = re.compile(r'^\s*(//|\*|/\*|#(?!include)|""").*$|\s(//|#) ?.*$')
NOTE = re.compile(r'"(_\w*|\w*[nN]ote|why|what|use|name|credit)": *"')
found = collections.defaultdict(lambda: collections.defaultdict(set))
for f in subprocess.run(['git', 'ls-files', '-z'], capture_output=True, text=True, check=True).stdout.split('\0'):
    a = f.split('/')[0]
    if a not in ('runtime', 'bakery', 'tools') or not f.endswith(CODE) or f.startswith(SKIP) or f == 'tools/links.py' or not os.path.isfile(f): continue
    for l in open(f, encoding='utf-8', errors='replace'):
        if len(l) > 5000: continue
        for m in PATH.finditer(COMMENT.sub('', l)):
            b, rest = m[1], m[2].rstrip('.')
            # `tools/x` or `src/x` said inside a part may mean its own folder: it counts when the top of the repository has it
            if b == a or NOTE.search(l) or not os.path.exists(b + '/' + rest.split('*')[0].split('{')[0]): continue
            if b in ('tools', 'src') and os.path.exists(f'{a}/{b}/{rest}'): continue
            found[a, b][b + '/' + rest].add(f)
print('# What leans on what\n\nWritten by `python3 tools/links.py > docs/DEPENDENCIES.md`; do not edit. Links between `bakery` and `runtime` are fine: this is where they are.')
print('Links to `src/` must be gone before it is deleted. Not seen: paths put together from pieces, and what a compiler finds by its include folders.\n')
print('| | ' + ' | '.join(PARTS) + ' |\n|---|' + '---|' * len(PARTS))
for a in PARTS[:3]: print(f'| **{a}** uses | ' + ' | '.join('' if a == b else str(len(found[a, b])) for b in PARTS) + ' |')
for (a, b), t in sorted(found.items(), key=lambda x: (PARTS.index(x[0][0]), PARTS.index(x[0][1]))):
    if not t: continue
    print(f'\n## {a} uses {b}\n\n| Path | Named in |\n|---|---|')
    for p, fs in sorted(t.items()): fs = sorted(fs); print(f'| `{p}` | ' + ', '.join(f'`{x[len(a)+1:]}`' for x in fs[:4]) + (f' and {len(fs) - 4} more' if len(fs) > 4 else '') + ' |')
