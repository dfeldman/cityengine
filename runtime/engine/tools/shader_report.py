#!/usr/bin/env python3
"""shader_report.py — adds up what ENGINE_SHADERLOG=FILE wrote (engine/src/shader_log.inl): programs and pipelines made, by material, and the ten dearest.

  ENGINE_SHADERLOG=/tmp/ride.txt build/engine/cityride --offscreen --ride --city=... --measure=60
  python3 -I runtime/engine/tools/shader_report.py /tmp/ride.txt [families]

A family is the first file a variant includes; S: its shadow form, W: its form without holes.
"""
import collections, os, re, sys

VARIANTS = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/shaders/variants/'


def family(key):
    try:
        text = open(VARIANTS + key + '.gdshader').read()
    except OSError:
        return '?'
    files = re.findall(r'#include "[^"]*/([^/".]+)', text)
    name = files[0] if files else re.sub(r'\s+', ' ', text)[:50]
    return name + ' S' * ('ENGINE_SHADOW' in text) + ' W' * ('ENGINE_WHOLE' in text)


def main():
    made = collections.defaultdict(lambda: {'shader': [0, 0.0], 'pipeline': [0, 0.0]})
    each = []
    for line in open(sys.argv[1]):
        what, key, ms, _, letters = (line.split() + ['0'])[:5]
        q = made[family(key)][what]
        q[0] += 1
        q[1] += float(ms)
        if what == 'shader':
            each.append((float(ms), key, family(key), int(letters) // 1000))
    for what in ('shader', 'pipeline'):
        print('%s: %d made, %.0f ms' % (what, sum(q[what][0] for q in made.values()), sum(q[what][1] for q in made.values())))
    most = int(sys.argv[2]) if len(sys.argv) > 2 else 15
    for name, q in sorted(made.items(), key=lambda x: -x[1]['shader'][1])[:most]:
        print('%-52s %3d programs %6.0f ms, %3d pipelines %6.0f ms' % (name, *q['shader'], *q['pipeline']))
    for ms, key, name, kb in sorted(each, reverse=True)[:10]:
        print('dearest %6.0f ms %4d KB %s %s' % (ms, kb, key, name))


if __name__ == '__main__':
    main()
