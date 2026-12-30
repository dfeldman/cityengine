#!/usr/bin/env python3
"""cold.py TAG | restore : gives every function of the baked browser shaders a new name, so that no cache knows them (a first visit). restore: the true files again. Works on the build beside it (…/build/shaders)."""
import os, re, sys
D = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/build/shaders/'; tag = sys.argv[1]
for n in ('glsl300es', 'glsl300es-first', 'glsl300es-rest'):
    P, K = D + n + '.json', D + n + '.keep'
    if not os.path.exists(P) and not os.path.exists(K): continue
    if not os.path.exists(K):
        if tag == 'restore': continue
        os.rename(P, K)
    if tag == 'restore': os.replace(K, P); continue
    open(P + '.tmp', 'w').write(re.sub(r'\b(vertex|fragment)\(\)', r'\1_' + tag + '()', open(K).read())); os.replace(P + '.tmp', P)
