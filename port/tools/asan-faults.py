#!/usr/bin/env python3
"""asan-faults.py DIR: the reports of AddressSanitizer in DIR, each distinct fault once: how often, what kind, the first place
in our own code, where the memory came from and where it was freed, and the programs that met it. Ends with 1 if there is any."""
import collections, os, re, sys

HEAD = re.compile(r'==\d+==ERROR: AddressSanitizer:? (.*)')
FRAME = re.compile(r'^\s+#\d+ 0x[0-9a-f]+ (?:in (.*) )?(\S+)$')
PLACES_MOST = 3   # own frames shown for the fault itself


def own(path):
    """the path inside port/, or nothing when it is not our code"""
    if '/port/' not in path or '/third_party/' in path or '/sysroot/' in path:
        return ''
    return re.sub(r':\d+$', '', path.split('/port/', 1)[1])   # without the column


def read(path):
    """yields one (kind, access, stacks) per report; stacks: {title: [(function, place)]}"""
    kind, access, stacks, title = None, '', {}, ''
    for line in open(path, errors='replace'):
        head = HEAD.search(line)
        if head:
            if kind: yield kind, access, stacks
            kind, access, stacks, title = head.group(1).split(' on ')[0].split(' (')[0].strip(), '', {'fault': []}, 'fault'
        elif kind is None: continue
        elif re.match(r'(READ|WRITE) of size', line): access = line.split(' at ')[0]
        elif 'freed by' in line: title = 'freed'
        elif 'allocated by' in line: title = 'made'
        elif 'is located in stack' in line: title = 'stack of'
        elif line.startswith('Thread T'): title = 'thread'
        elif FRAME.match(line):
            what, where = FRAME.match(line).groups()
            stacks.setdefault(title, []).append((what or '?', where))
        elif re.match(r"\s+\[\d+, \d+\) '.*<== ", line): access += ', ' + line.split("'")[1]
    if kind: yield kind, access, stacks


def main(folder):
    faults = collections.OrderedDict()
    for name in sorted(os.listdir(folder)):
        for kind, access, stacks in read(os.path.join(folder, name)):
            mine = {t: [own(w) for _, w in s if own(w)] for t, s in stacks.items()}
            place = (mine['fault'] or [stacks['fault'][0][1] if stacks['fault'] else '?'])[0]
            f = faults.setdefault((kind, place), {'n': 0, 'by': set(), 'access': access, 'mine': mine})
            f['n'] += 1; f['by'].add(re.sub(r'^f\.|\.\d+$', '', name))
    for (kind, place), f in sorted(faults.items(), key=lambda x: x[0][1]):
        print('FAULT %s  %s  x%d  %s' % (kind, place, f['n'], f['access']))
        rest = ' < '.join(dict.fromkeys(f['mine']['fault'][1:1 + PLACES_MOST]))
        if rest: print('      from ' + rest)
        for t in ('stack of', 'freed', 'made'):
            if f['mine'].get(t): print('      %s %s' % (t, ' < '.join(dict.fromkeys(f['mine'][t][:PLACES_MOST]))))
        print('      in ' + ' '.join(sorted(f['by'])[:6]) + (' and %d more' % (len(f['by']) - 6) if len(f['by']) > 6 else ''))
    print('asan: %d distinct faults (full reports: %s)' % (len(faults), folder))
    return 1 if faults else 0


sys.exit(main(sys.argv[1]))
