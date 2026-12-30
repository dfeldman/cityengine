"""Names of the pictures packed ahead for the browser (engine/tools/tex-pack.py): from the picture's key, size and kind."""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
INDEX = 'runtime/build/texweb/index.txt'


def _rules():
    text = open(HERE + '/../engine/tools/tex-pack.py').read()
    return eval(re.search(r'RULES = (\[.*?\])\ndef', text, re.S).group(1))


def ways(key):
    """PATH|WAY for each way the picture is read, as texweb/index.txt of the bake (steps/web-textures) and tex_compress.h say it."""
    return [f'{key}|{flip}|{fmt}|s{skip}' for folder, flip, fmt, skip in _rules() if key.startswith(folder) and '/' not in key[len(folder):]]


_index = {}


def packed_names(key):
    """runtime/build/texweb/astc/NAME.tex of a picture, one for each way: by the index of the bake, or (no index: a bake with names "asked") the name that tex_compress.h makes of path and size."""
    from files import bp
    path = bp.source(INDEX)
    if path not in _index:
        _index[path] = dict(reversed(l.rstrip('\n').split(' ', 1)) for l in open(path)) if os.path.isfile(path) else None
    index, out = _index[path], []
    for way in ways(key):
        if index is not None:
            if way in index:
                out.append(f'runtime/build/texweb/astc/{index[way]}.tex')
            continue
        _, flip, fmt, skip = way.rsplit('|', 3)
        name = '/repo/' + key.replace('kits/', 'kits/home/', 1) if key.startswith('kits/') else '/repo/' + key
        name += '|0|%d|%s|%s|mobile|%s' % (os.path.getsize(bp.source(key)), flip, fmt, skip)
        h = 1469598103934665603
        for c in name.encode():
            h = ((h ^ c) * 1099511628211) & (2**64 - 1)
        out.append('runtime/build/texweb/astc/%016x.tex' % h)
    return out
