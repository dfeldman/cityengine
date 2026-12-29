#!/usr/bin/env python3
"""web-index.py : port/build/web/index.txt, "size key" a line: what datafs.hpp's stat and list answer from in the browser.
The declared files of every city (port/data/files, tools/files.py) but for the tiles, which are only ever read."""
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../../tools')
import files

errors, keys = [], set()
for _, _, found in files.everything(errors):
    keys |= {k for k, (pack, _) in found.items() if pack != 'program' and not re.search(r'/v3/-?\d+_-?\d+\.', k)}
if errors:
    sys.exit('\n'.join('FILES: ' + e for e in dict.fromkeys(errors)))
keys.discard('port/build/web/index.txt')
sized = [(os.path.getsize(files.bp.source(k)), k) for k in sorted(keys) if os.path.isfile(files.bp.source(k))]
files.write(files.REPO + '/port/build/web/index.txt', ['%d %s' % x for x in sized])
print('web index: %d files' % len(sized))
