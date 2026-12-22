#!/usr/bin/env python3
"""embed.py <out.cpp> <name=file>... : files as C arrays (the fonts)"""
import sys
o = open(sys.argv[1], 'w')
for a in sys.argv[2:]:
    n, f = a.split('=', 1); d = open(f, 'rb').read()
    o.write('extern const unsigned char %s[]; extern const unsigned %sLen;\nconst unsigned char %s[] = {%s};\nconst unsigned %sLen = %d;\n' % (n, n, n, ','.join(map(str, d)), n, len(d)))
