#!/usr/bin/env python3
"""world_snap_diff.py BASE NOW — compares two folders of world_snap lines ("place name count hash"); used by world-snap.sh.
A quick run holds fewer places than the baseline: only the places of NOW are compared."""
import sys
from pathlib import Path

MOST = 30   # lines printed


def read(path):
    rows = {}
    for line in path.read_text().splitlines():
        part = line.split(' ')
        if len(part) == 4:
            rows[part[0], part[1]] = (part[2], part[3])
    return rows


def compare(base, now):
    places = {place for place, _ in now}
    for key in sorted(base.keys() | now.keys()):
        if key[0] not in places:
            continue
        a, b = base.get(key), now.get(key)
        if a == b:
            continue
        what = 'NEW' if a is None else 'GONE' if b is None else 'changed'
        count = f'{a[0]} -> {b[0]}' if a and b and a[0] != b[0] else (a or b)[0]
        yield f'{what:8}{key[0]}  {key[1]}  {count}'


def main():
    base, now = Path(sys.argv[1]), Path(sys.argv[2])
    found, same = [], 0
    for file in sorted(now.glob('*.txt')):
        old = base / file.name
        if not old.exists():
            found.append(f'no baseline for {file.name}')
            continue
        a, b = read(old), read(file)
        if not b:
            found.append(f'{file.name} is empty')
        diffs = [f'{file.stem}: {d}' for d in compare(a, b)]
        found += diffs
        same += len(b) - len(diffs)
    if not any(now.glob("*.txt")):
        found.append('nothing was run')
    for line in found[:MOST]:
        print(line)
    if len(found) > MOST:
        print(f'... and {len(found) - MOST} more')
    print(f'world-snap: {len(found)} differ' if found else f'world-snap: identical ({same} lines)')
    return 1 if found else 0


sys.exit(main())
