#!/usr/bin/env python3
"""files.py : the files the game reads, from runtime/data/files/*.json, without running the game (ASSETS.md, Declared files).

  files.py lists [OUT]          the pack lists: shared, <city>-basic, <city>-advanced (default runtime/build/packs/lists)
  files.py start [--check]      runtime/web-site/start-<city>.txt: what the page fetches before the first picture (to look at; the bake asks start_list())
  files.py guard CITY QUALITY OUT   every declared file, for GP_DECLARED (the game then reports a read that nobody declared)
  files.py cities               city, pack name, title: a line for each city with a map (packs.sh)
  files.py holes LOG QUALITY    what a ride from packs alone missed though the repo has it (pack-verify.sh)
  files.py check                each declaration names files that exist; each path in the sources is declared
  files.py why KEY              which declaration covers a file
  files.py sizes                megabytes per feature and pack

A pack is `shared`, `city` (with level basic or advanced), `web` (only the browser asks), `program` (comes with the
program), or `page` (the splash page round the browser game, tools/web-pack.py). City names come from runtime/data/cities/*/city.json: a new city needs no change here."""
import fnmatch, glob, importlib.util, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import files_rules

_spec = importlib.util.spec_from_file_location('build_packs', HERE + '/build-packs.py')
bp = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(bp)
REPO = os.path.abspath(HERE + '/../..')
BLOCKED = set(json.load(open(HERE + '/not-free-models.json'))['blocked'])
_text, _json = {}, {}


def not_free(key):
    """A file of a model made from a photograph that is not free: in no pack, whatever asks for it."""
    return not BLOCKED.isdisjoint(p.split('.lod')[0].removesuffix('.glb') for p in key.split('/'))


def cities():
    out = subprocess.run([sys.executable, HERE + '/postbake/city_list.py', '--ids'], capture_output=True, text=True, check=True).stdout
    return out.split()


def declarations():
    out = []
    for f in sorted(glob.glob(REPO + '/runtime/data/files/*.json')):
        for e in json.load(open(f)).get('files', []):
            e['feature'] = os.path.basename(f)[:-5]
            out.append(e)
    return out


class Ctx:
    """One city, its profile and words, and reading by pack key."""
    repo = REPO

    def __init__(self, city, errors):
        self.city, self.errors = city, errors
        post = f'public/cities/{city}/post/'
        self.profile, self.words = self.json(post + 'profile.json'), self.json(post + 'words.json')
        self.region, self.modules = self.profile['id'], self.profile.get('modules', [])

    def error(self, text):
        self.errors.append(f'{self.city}: {text}')

    def path(self, key):
        return bp.source(key)

    def bytes(self, key):
        return open(bp.source(key), 'rb').read()

    def text(self, key):
        if key not in _text:
            _text[key] = self.bytes(key).decode('utf-8', 'replace')
        return _text[key]

    def json(self, key):
        if key not in _json:
            _json[key] = json.loads(self.bytes(key))
        return _json[key]

    def exists(self, key):
        return os.path.isfile(bp.source(key))

    def box(self):
        return bp.city_bbox(self.city)

    def fill(self, path, default=''):
        """{city}, {region}, {profile:a.b}, {words:a.b}; '' when the profile leaves the name empty."""
        gone = []

        def one(m):
            kind, _, name = m.group(1).partition(':')
            if kind in ('city', 'region'):
                return getattr(self, kind)
            v = {'profile': self.profile, 'words': self.words}[kind]
            for part in name.split('.'):
                v = v.get(part, '') if isinstance(v, dict) else ''
            if not v and not default:
                gone.append(name)
            return str(v or default)
        out = re.sub(r'\{([\w:.-]+)\}', one, path)
        return '' if gone else out

    def first(self, paths, optional=False):
        for p in paths:
            if self.exists(self.fill(p)):
                return self.fill(p)
        if not optional:
            self.error('none of these exists: ' + ' '.join(self.fill(p) for p in paths))
        return ''


def expand(ctx, e):
    """The files of one declaration for one city: {key: (pack, level)}."""
    if e.get('if') and e['if'] not in ctx.modules:
        return {}
    home, keys = (e['pack'], e.get('level', 'basic')), {}
    if 'rule' in e:
        for k in files_rules.RULES[e['rule']](ctx, e):
            name = k if isinstance(k, str) else k[0]
            if fnmatch.fnmatch(name, e.get('only', '*')):
                keys[name] = home if isinstance(k, str) else k[1:]
    elif 'first' in e:
        k = ctx.first(e['first'], e.get('optional'))
        if k:
            keys[k] = home
    else:
        for path in [e['path']] if isinstance(e['path'], str) else e['path']:
            k = ctx.fill(path, e.get('default', ''))
            if '*' in k:
                found = glob.glob(bp.source(k))
                root = len(bp.source(k)) - len(k)
                if bp.source(k)[root:] != k:   # a kit: its folder has another name than its key
                    root = None
                names = [k.rsplit('/', 1)[0] + '/' + os.path.basename(f) if root is None else f[root:] for f in found if os.path.isfile(f)]
                names = [n for n in names if not any(fnmatch.fnmatch(os.path.basename(n), x) for x in e.get('not', []))]
                if not names and not e.get('optional') and not e.get('made'):
                    ctx.error(f"{e['feature']}/{e['name']}: nothing at {k}")
                keys.update({n: home for n in names})
            elif k:
                keys[k] = home
    if e.get('images'):   # pictures beside the models, named inside each GLB
        for k in [k for k in keys if k.endswith('.glb') and ctx.exists(k)]:
            keys.update({i: keys[k] for i in files_rules.glb_images(ctx, k)})
    out = {}
    for k, h in keys.items():
        if not_free(k):
            continue
        if ctx.exists(k) or e.get('made'):
            out[k] = h
        elif not e.get('optional'):
            ctx.error(f"{e['feature']}/{e['name']}: declared, but not there: {k}")
    return out


def everything(errors):
    """[(city, declaration, {key: (pack, level)})]: the whole expansion, once."""
    out = []
    for city in cities():
        ctx = Ctx(city, errors)
        out += [(city, e, expand(ctx, e)) for e in declarations()]
    return out


def pack_lists(errors):
    lists = {}
    for city, e, keys in everything(errors):
        lists.setdefault('shared', set())
        for level in ('basic', 'advanced'):
            lists.setdefault(f'{city}-{level}', set())
        for k, (pack, level) in keys.items():
            if pack in ('shared', 'city'):
                lists['shared' if pack == 'shared' else f'{city}-{level}'].add(k)
    for name in lists:   # a file goes into one pack only: shared before basic before advanced
        if name != 'shared':
            lists[name] -= lists['shared']
        if name.endswith('-advanced'):
            lists[name] -= lists[name[:-8] + 'basic']
    return lists


def start_list(city, errors, as_ways=False):
    """When-start files in the order of the declarations; a `web` texture-start goes as its packed picture (as_ways: as PATH|WAY, which no bake changes)."""
    from files_web import packed_names, ways
    names = ways if as_ways else packed_names
    ctx, out = Ctx(city, errors), {}
    for e in sorted(declarations(), key=lambda e: e['feature'] != 'app'):
        web = e.get('web') == 'texture-start'
        if e.get('when') == 'start' or web:
            keys = [k for k in expand(ctx, e)]
            for k in sorted(keys):
                for name in names(k) if web else [k]:
                    if e.get('pack') not in ('program', 'page') and not e.get('level') == 'advanced':
                        out[name] = 1
    return list(out)


def web_files(errors):
    """All that the browser game may ask for: every pack of every city, and what is declared for the web alone."""
    return {k for _, _, keys in everything(errors) for k, (pack, _) in keys.items() if pack not in ('program', 'page')}


def write(path, lines):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write(''.join(l + '\n' for l in lines))


def size(keys):
    return sum(os.path.getsize(bp.source(k)) for k in keys if os.path.isfile(bp.source(k))) / 1e6


def main():
    a, errors = sys.argv[1:] or ['help'], []
    if a[0] == 'lists':
        out = a[1] if len(a) > 1 else REPO + '/runtime/build/packs/lists'
        for name, keys in sorted(pack_lists(errors).items()):
            write(f'{out}/{name}.txt', sorted(keys))
            print(f'{name}: {len(keys)} files, {size(keys):.1f} MB')
    elif a[0] == 'start':
        for city in cities():
            path, lines = f'{REPO}/runtime/web-site/start-{city}.txt', start_list(city, errors, as_ways=True)
            if '--check' in a and open(path).read().split() != lines:
                errors.append(f'{city}: web-site/start-{city}.txt is not what the declarations say: run files.py start')
            elif '--check' not in a:
                write(path, lines)
            print(f'start-{city}: {len(lines)} files')
    elif a[0] == 'guard':
        city, quality, out = a[1:4]   # (a phone has no advanced pack: a read of it there is a hole as well)
        write(out, sorted({k for c, e, ks in everything(errors) if c == city for k, h in ks.items() if quality == 'desktop' or h[1] != 'advanced'}))
    elif a[0] == 'cities':
        for city in cities():
            c = json.load(open(f'{REPO}/runtime/data/cities/{city}/city.json'))
            print(city, c.get('shot', city), c.get('title', c['name']), sep='\t')
    elif a[0] == 'holes':
        rows = [l.split() for l in open(a[1], errors='replace') if l.startswith('GP_FILE ')]
        program = {k for _, _, ks in everything(errors) for k, h in ks.items() if h[0] in ('program', 'page') or (h[1] == 'advanced' and a[2] == 'mobile')}
        print('\n'.join(sorted({f'{r[2]} {r[1]}' for r in rows if r[2] in ('outside', 'corrupt') or
                                (r[2] == 'missing' and r[1] not in program and os.path.isfile(bp.source(r[1])))})))
    elif a[0] == 'check':
        from files_check import uncovered
        errors += uncovered(everything(errors))
    elif a[0] == 'why':
        for city, e, keys in everything(errors):
            if a[1] in keys:
                print(city, f"{e['feature']}/{e['name']}", *keys[a[1]], e.get('why', ''))
    elif a[0] == 'sizes':
        for city, e, keys in everything(errors):
            print(f"{size(keys):8.1f} MB {len(keys):6d}  {city}  {e['feature']}/{e['name']} ({e['pack']})")
    else:
        print(__doc__)
    for x in dict.fromkeys(errors):
        print('FILES:', x, file=sys.stderr)
    sys.exit(1 if errors else 0)


if __name__ == '__main__':
    main()
