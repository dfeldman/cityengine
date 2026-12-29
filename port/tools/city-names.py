#!/usr/bin/env python3
"""The gate on city names and on layers in the C++ code (CITY-MODULES.md, step 0).

  city-names.py list [names|layers] [path part]   every hit, file:line, kind and text
  city-names.py check                             fails if a file has more hits than city-names.allow
  city-names.py freeze [--force]                  rewrites the allowlist; a count may only go down without --force

names: code that knows which city it is in (city_scan.py says what counts).
layers: an include that goes upwards (layer_scan.py)."""
import collections, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import city_scan, layer_scan

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOW = os.path.join(PORT, 'tools', 'city-names.allow')
RULES = {'names': city_scan.hits, 'layers': layer_scan.hits}
HEAD = '# Frozen by tools/city-names.py freeze: rule, file, hits today. A count may only go down.\n'


def counts():
    return collections.Counter((rule, h[0]) for rule, scan in RULES.items() for h in scan(PORT))


def frozen():
    out = {}
    if os.path.exists(ALLOW):
        for line in open(ALLOW):
            if line.strip() and not line.startswith('#'):
                rule, path, n = line.split()
                out[rule, path] = int(n)
    return out


def raised(now, old):
    return [(k, old.get(k, 0), n) for k, n in sorted(now.items()) if n > old.get(k, 0)]


def show(args):
    rules = [args.pop(0)] if args and args[0] in RULES else list(RULES)
    part = args[0] if args else ''
    for rule in rules:
        found = [h for h in RULES[rule](PORT) if part in h[0]]
        for path, line, kind, text in found:
            print(f'{path}:{line}: [{kind}] {text}')
        kinds = collections.Counter(h[2] for h in found)
        print(f'{rule}: {len(found)} hits in {len({h[0] for h in found})} files', dict(kinds))


def check():
    now, old = counts(), frozen()
    bad = raised(now, old)
    for (rule, path), was, n in bad:
        print(f'{rule}: {path} has {n} hits, {was} allowed (see: city-names.py list {rule} {path})')
    fewer = sum(1 for k, n in old.items() if now.get(k, 0) < n)
    if fewer:
        print(f'{fewer} files are below their allowance: run city-names.py freeze to keep the gain')
    for rule in RULES:
        print(f'{rule}: {sum(n for (r, _), n in now.items() if r == rule)} hits,'
              f' {sum(n for (r, _), n in old.items() if r == rule)} allowed')
    return 1 if bad else 0


def freeze(force):
    now, old = counts(), frozen()
    up = raised(now, old)
    if up and os.path.exists(ALLOW) and not force:
        for (rule, path), was, n in up:
            print(f'{rule}: {path} would go up from {was} to {n}')
        print('not written: remove the new hits, or use --force')
        return 1
    with open(ALLOW, 'w') as f:
        f.write(HEAD + ''.join(f'{rule} {path} {n}\n' for (rule, path), n in sorted(now.items())))
    print(f'{len(now)} rows, {sum(now.values())} hits')
    return 0


if __name__ == '__main__':
    mode, args = (sys.argv[1] if len(sys.argv) > 1 else ''), sys.argv[2:]
    if mode == 'list':
        show(args)
    elif mode == 'check':
        sys.exit(check())
    elif mode == 'freeze':
        sys.exit(freeze('--force' in args))
    else:
        sys.exit(__doc__)
