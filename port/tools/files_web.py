"""Names of the pictures packed ahead for the browser (engine/tools/tex-pack.py): from the picture's key, size and kind."""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))


def _rules():
    text = open(HERE + '/../engine/tools/tex-pack.py').read()
    return eval(re.search(r'RULES = (\[.*?\])\ndef', text, re.S).group(1))


def packed_names(key):
    """port/build/texweb/astc/<hash>.tex of a picture, one for each kind it is asked for; as platform_web.cpp makes the name."""
    from files import bp
    out = []
    for folder, flip, fmt, skip in _rules():
        if key.startswith(folder) and '/' not in key[len(folder):]:
            name = '/repo/' + key.replace('kits/', 'kits/home/', 1) if key.startswith('kits/') else '/repo/' + key
            name += '|0|%d|%s|%s|mobile|s%d' % (os.path.getsize(bp.source(key)), flip, fmt, skip)
            h = 1469598103934665603
            for c in name.encode():
                h = ((h ^ c) * 1099511628211) & (2**64 - 1)
            out.append('port/build/texweb/astc/%016x.tex' % h)
    return out
