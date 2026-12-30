#!/usr/bin/env python3
"""same-names.py: a name that two files define in the same namespace.

The linker keeps ONE of two types, inline functions or inline variables with the same qualified name and throws the other
away without a word; whoever meant the other reads garbage (geo::clockFace, December 2026). Finds, over the headers and
sources that end in one program (runtime/geo, runtime/base, runtime/godot/src, runtime/engine):
  types (struct, class, union, enum), functions that are not static (by name and parameter types), inline variables (TUNE and GEO_MODEL too).
  same-names.py            faults only: exits 1 if there is one
  same-names.py --all      also the ones with equal text (no fault today, one tomorrow)
Not seen: names in an anonymous namespace, static functions, plain const/constexpr (each file has its own), names inside functions.
A pair that is proven harmless goes into ALLOW with its reason."""
import collections, os, re, sys

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIRS = ['geo', 'base', 'godot/src', 'engine']
SKIP = re.compile(r'/(third_party|build[^/]*|node_modules|bin|engine/tools|test)/')   # (tools and tests are programs of their own)
EITHER = [r'engine/src/(render|render_null)\.cpp', r'engine/src/(platform_\w+|render_null)\.cpp']   # of each group one file is in a program: CMakeLists.txt picks it
ALLOW = {   # qualified name: why it does no harm
}
TOKEN = re.compile(r'''\s+|//(?:\\\n|[^\n])*|/\*.*?\*/|(?P<raw>(?:u8|[uUL])?R"(?P<d>[^(\s]*)\(.*?\)(?P=d)")|(?P<str>(?:u8|[uUL])?"(?:\\.|[^"\\\n])*")|(?P<num>\.?\d(?:'?[\w.]|(?<=[eEpP])[+-])*)|(?P<chr>'(?:\\.|[^'\\\n])+')|(?P<id>[A-Za-z_$]\w*)|(?P<pp>\#(?:\\\n|/\*.*?\*/|[^\n])*)|(?P<op>::|->|\S)''', re.S)


def tokens(text):
    out = []
    for m in TOKEN.finditer(text):
        kind, s = m.lastgroup, m.group()
        if kind: out.append((s, m.start(), kind))
    return out


def close(t, i, a, b):
    """index after the bracket that closes t[i]"""
    n = 0
    while i < len(t):
        s = t[i][0]
        if t[i][2] in ('op',):
            if s == a: n += 1
            elif s == b:
                n -= 1
                if n == 0: return i + 1
        i += 1
    return i


def angle(d, i):
    """index after the <...> that begins at d[i] (list of strings)"""
    n = p = 0
    while i < len(d):
        s = d[i]
        if s in '([{': p += 1
        elif s in ')]}': p -= 1
        elif p == 0 and s == '<': n += 1
        elif p == 0 and s == '>':
            n -= 1
            if n == 0: return i + 1
        i += 1
    return i


def strip(d):
    """a declaration without template<...>, attributes, alignas(...) and the like"""
    out, i, tmpl = [], 0, False
    while i < len(d):
        if d[i] == 'template' and i + 1 < len(d) and d[i + 1] == '<': i = angle(d, i + 1); tmpl = True; continue
        if d[i] in ('alignas', '__attribute__', '__declspec', 'noexcept', 'requires') and i + 1 < len(d) and d[i + 1] == '(': i = shut(d, i + 1); continue
        if d[i] == '[' and i + 1 < len(d) and d[i + 1] == '[': i = shut(d, i); continue
        out.append(d[i]); i += 1
    return out, tmpl


def shut(d, i):
    n = 0
    while i < len(d):
        if d[i] in '([{': n += 1
        elif d[i] in ')]}':
            n -= 1
            if n == 0: return i + 1
        i += 1
    return i


def params(d):
    """the types of a parameter list, without names, defaults and namespaces"""
    parts, cur, n = [], [], 0
    for i, s in enumerate(d):
        if s in ('(', '[', '{', '<'): n += 1
        elif s in (')', ']', '}', '>'): n -= 1
        if s == ',' and n == 0: parts.append(cur); cur = []
        else: cur.append(s)
    if cur: parts.append(cur)
    out = []
    for p in parts:
        n = 0
        for i, s in enumerate(p):
            if s in '([{<': n += 1
            elif s in ')]}>': n -= 1
            elif s == '=' and n == 0: p = p[:i]; break
        q = [s for i, s in enumerate(p) if s != '::' and not (i + 1 < len(p) and p[i + 1] == '::')]
        arr = ''
        while q and q[-1] == ']':
            k = len(q) - 1 - q[::-1].index('[')
            arr += '*'; q = q[:k]
        if len(q) > 1 and re.match(r'[A-Za-z_]', q[-1]) and q[-1] not in ('const', 'int', 'char', 'double', 'float', 'long', 'short', 'unsigned', 'bool', 'auto') and q[-2] != 'const' or \
           len(q) > 2 and re.match(r'[A-Za-z_]', q[-1]) and q[-2] == 'const': q = q[:-1]
        if '&' not in q and '*' not in q: q = [s for s in q if s != 'const']
        out.append(''.join(sorted(q[:2]) + q[2:]) + arr if 'const' in q[:2] else ''.join(q) + arr)
    return ', '.join(o for o in out if o != 'void')


def scan(path, found):
    text = open(path, encoding='utf8', errors='replace').read()
    t = tokens(text)
    line = lambda pos: text.count('\n', 0, pos) + 1
    rel = os.path.relpath(path, PORT)
    # directives out; of #if/#else only the first branch, so that the braces balance (an #if 0 loses its first)
    out, stack = [], []
    for s, pos, kind in t:
        if kind == 'pp':
            w = re.match(r'#\s*(\w+)\s*(.*)', s, re.S)
            w, arg = (w.group(1), w.group(2).strip()) if w else ('', '')
            if w in ('if', 'ifdef', 'ifndef'): stack.append([not (w == 'if' and arg == '0')] * 2)
            elif w in ('else', 'elif') and stack: stack[-1] = [not stack[-1][1], True]
            elif w == 'endif' and stack: stack.pop()
            continue
        if all(b[0] for b in stack): out.append((s, pos, kind))
    t, i, spaces, d, start = out, 0, [], [], 0

    def add(kind, name, sig, a, b):
        if None in spaces: return
        body = ' '.join(x[0] for x in t[a:b])
        found['::'.join(spaces + [name]) + sig].append((rel, line(t[a][1]), kind, body))

    while i < len(t):
        s, pos, kind = t[i]
        if not d: start = i
        if s == ';' and kind == 'op':
            c, tmpl = strip(d)
            if c[:1] == ['TUNE'] and len(c) > 5: add('tunable', c[c.index(',') + 1], '', start, i); d = []; i += 1; continue   # base/tune.hpp
            if re.fullmatch(r'GEO_(\w+_)?MODEL', c[0] if c else '') and len(c) > 2: add('model', c[2] + 'M', '', start, i); d = []; i += 1; continue   # geo/models.hpp and its like
            if 'inline' in c and 'using' not in c and 'namespace' not in c:   # an inline variable without braces
                k = c.index('=') if '=' in c else len(c)
                if '(' not in c[:k] and k and 'static' not in c[:k]:
                    n = next((c[j - 1] for j in range(k) if c[j] == '['), c[k - 1]); add('variable', n, '', start, i)
            d = []; i += 1; continue
        if s == '}' and kind == 'op':
            if spaces: spaces.pop()
            d = []; i += 1; continue
        if s == '(' and kind == 'op':
            j = close(t, i, '(', ')'); d += [x[0] if x[2] != 'str' else '""' for x in t[i:j]]; i = j; continue
        if s != '{' or kind != 'op': d.append(s); i += 1; continue
        c, tmpl = strip(d)
        end = close(t, i, '{', '}')
        if 'namespace' in c[:2]:
            names = [x for x in c[c.index('namespace') + 1:] if x != '::']
            spaces.append('::'.join(names) if names else None); d = []; i += 1; continue
        if c[:1] == ['extern'] and len(c) == 2: spaces.append('extern C'); d = []; i += 1; continue
        k = c.index('=') if '=' in c and 'operator' not in c else -1
        key = next((j for j, x in enumerate(c) if x in ('struct', 'class', 'union', 'enum')), -1)
        if '(' not in c and k < 0 and key >= 0:
            r = c[key + 1:]
            if r[:1] in (['class'], ['struct']): r = r[1:]
            stop = next((j for j, x in enumerate(r) if x in (':', 'final')), len(r))
            # a variable of an elaborated type (struct X x{..}) does not occur here
            if stop: add('type', ''.join(r[:stop]), '', start, end)
            d = ['type']; i = end
            if i < len(t) and t[i][0] == ';': d = []; i += 1
            continue
        if '(' in c and (k < 0 or k > c.index('(')) and not (k >= 0 and k > shut(c, c.index('('))):
            p = c.index('(')
            if c[p - 1] == 'operator': p = p + 2
            if ':' in c[shut(c, p):] and t[i - 1][2] == 'id' or t[i - 1][0] == '>' and ':' in c[shut(c, p):]:   # member initialiser x{...}
                d.append('0'); i = end; continue
            q = p - 1
            if 'operator' in c[:p]: q = c.index('operator')
            elif c[q] == '>':   # a specialisation
                n = 0
                while q >= 0:
                    n += (c[q] == '>') - (c[q] == '<')
                    if n == 0: break
                    q -= 1
                q -= 1
            while q >= 2 and c[q - 1] == '::': q -= 2
            name = ''.join(c[q:p])
            if 'static' not in c[:q]: add('template' if tmpl else 'function', name, '(' + params(c[p + 1:shut(c, p) - 1]) + ')', start, end)
            d = []; i = end; continue
        if 'inline' in c and 'static' not in c:   # a variable with braces
            e = k if k >= 0 else len(c)
            n = next((c[j - 1] for j in range(e) if c[j] == '['), c[e - 1]); add('variable', n, '', start, end)
        d = ['=', '0']; i = end
    if spaces: print(f'same-names: {rel}: braces do not balance, {spaces} open', file=sys.stderr)


def main():
    found = collections.defaultdict(list)
    n = 0
    for base in DIRS:
        for root, dirs, files in os.walk(os.path.join(PORT, base)):
            if SKIP.search(root + '/'): dirs[:] = []; continue
            for f in sorted(files):
                if f.endswith(('.hpp', '.h', '.cpp')): scan(os.path.join(root, f), found); n += 1
    bad = same = 0
    for name, at in sorted(found.items()):
        if len({a[0] for a in at}) < 2 or name in ALLOW: continue
        meet = [(a, b) for i, a in enumerate(at) for b in at[i + 1:] if a[0] != b[0] and not any(re.fullmatch(e, a[0]) and re.fullmatch(e, b[0]) for e in EITHER)]
        if not meet: continue
        diff = any(a[3] != b[3] for a, b in meet)
        bad += diff; same += not diff
        if diff or '--all' in sys.argv: print(f"{'FAULT' if diff else 'equal'} {at[0][2]:8} {name[:140]}  " + '  '.join(f'{a[0]}:{a[1]}' for a in at))
    print(f'same-names: {n} files, {len(found)} names, {bad} defined twice and differently, {same} twice with equal text')
    sys.exit(bad > 0)


if __name__ == '__main__': main()
