#!/usr/bin/env python3
"""asan-faults.py DIR [KNOWN]: the reports of AddressSanitizer in DIR, each distinct fault once: how often, what kind, the first
place in our own code, where the memory came from and where it was freed, and the programs that met it. Ends with 1 if there is any.
The reports hold addresses only (symbolize=0): the names are looked up here, once each, with llvm-symbolizer ($ASAN_SYMBOLIZER_PATH).
KNOWN: a list of faults that stay, "text of the first place: reason" per line; they are only counted."""
import collections, os, re, subprocess, sys

HEAD = re.compile(r'==\d+==ERROR: AddressSanitizer:? (.*)')
FRAME = re.compile(r'^\s+#\d+ 0x[0-9a-f]+ .*\((/\S+)\+(0x[0-9a-f]+)\)')
OBJECT = re.compile(r"^\s+\[\d+, \d+\) '([^']*)'.*<== ")
TITLES = (('freed by', 'freed'), ('allocated by', 'made'), ('is located in stack', 'stack of'), ('Thread T', 'thread'))
PLACES_MOST = 4   # own places shown per stack


def read(path):
    """one report after the other: {'kind', 'access', 'stacks': {title: [(program, address)]}}"""
    report = None; title = ''
    for line in open(path, errors='replace'):
        head = HEAD.search(line)
        if head:
            if report: yield report
            report = {'kind': head.group(1).split(' on ')[0].split(' (')[0].strip(), 'access': '', 'stacks': {'fault': []}}; title = 'fault'
        if not report or head: continue
        if re.match(r'(READ|WRITE) of size', line): report['access'] = line.split(' at ')[0]
        elif FRAME.match(line): report['stacks'].setdefault(title, []).append(FRAME.match(line).groups())
        elif OBJECT.match(line): report['access'] += " of '%s'" % OBJECT.match(line).group(1)
        else: title = next((t for text, t in TITLES if text in line), title)
    if report: yield report


def names(frames):
    """{(program, address): [place, inlined ones first]} for every frame"""
    known = {}
    for program in {p for p, _ in frames if '/runtime/' in p}:
        at = sorted(a for p, a in frames if p == program)
        tool = os.environ.get('ASAN_SYMBOLIZER_PATH', 'llvm-symbolizer')
        text = subprocess.run([tool, '--obj=' + program, '--functions=none'], input='\n'.join(at) + '\n', capture_output=True, text=True).stdout
        blocks = text.rstrip('\n').split('\n\n')
        if len(blocks) != len(at): sys.exit('asan-faults: %s names %d of %d places in %s' % (tool, len(blocks), len(at), program))
        for a, block in zip(at, blocks): known[program, a] = block.split('\n')
    return known


def own(place):
    """the path inside runtime/ with its line, or nothing when it is not our code"""
    if '/runtime/' not in place or '/third_party/' in place or '/sysroot/' in place: return ''
    return re.sub(r':\d+$', '', place.split('/runtime/', 1)[1])   # without the column


def main(folder, known_file=None):
    reports = [(re.sub(r'^f\.|\.\d+$', '', n), r) for n in sorted(os.listdir(folder)) for r in read(os.path.join(folder, n))]
    place_of = names({f for _, r in reports for s in r['stacks'].values() for f in s})
    leave = [l.split(': ')[0] for l in open(known_file) if l.strip() and l[0] != '#'] if known_file else []
    faults, left = collections.OrderedDict(), 0
    for name, r in reports:
        full = {t: [p for f in s for p in place_of.get(f, [])] for t, s in r['stacks'].items()}
        mine = {t: list(dict.fromkeys(own(p) for p in s if own(p))) for t, s in full.items()}
        place = (mine['fault'] or full['fault'] or ['?'])[0]
        if any(k in p for k in leave for p in full['fault'][:3]): left += 1; continue
        f = faults.setdefault((r['kind'], place), {'n': 0, 'by': set(), 'access': r['access'], 'mine': mine})
        f['n'] += 1; f['by'].add(name)
    for (kind, place), f in sorted(faults.items(), key=lambda x: x[0][1]):
        print('FAULT %s  %s  x%d  %s' % (kind, place, f['n'], f['access']))
        for title, label in (('fault', 'from'), ('stack of', 'stack of'), ('freed', 'freed'), ('made', 'made')):
            at = f['mine'].get(title, [])[title == 'fault':]
            if at: print('      %s %s' % (label, ' < '.join(at[:PLACES_MOST])))
        by = sorted(f['by']); print('      in ' + ' '.join(by[:6]) + (' and %d more' % (len(by) - 6) if len(by) > 6 else ''))
    print('asan: %d distinct faults, %d reports of known ones left out (full reports: %s)' % (len(faults), left, folder))
    return 1 if faults else 0


sys.exit(main(*sys.argv[1:]))
