"""Includes that go upwards. Layers, lowest first: engine/src + engine/include, geo, godot/src, engine/app.
Found by the file the name leads to, since the build puts every folder on the search path."""
import os, re
import cpp_text

LAYERS = [('engine/include', 0), ('engine/src', 0), ('geo', 1), ('godot/src', 2), ('engine/app', 3)]
# Which layers a layer may include. geo stands on its own: it is also built without the engine (tests, bake checks).
MAY = {0: {0}, 1: {1}, 2: {0, 1, 2}, 3: {0, 1, 2, 3}}
INCLUDE = re.compile(r'^\s*#\s*include\s*["<]([^">]+)[">]')


def layer(path):
    return next((n for folder, n in LAYERS if path.startswith(folder + '/')), None)


def target(port, path, name):
    """The included file, looked for beside the includer, then in every layer."""
    for base in [os.path.dirname(path)] + [folder for folder, _ in LAYERS]:
        p = os.path.normpath(os.path.join(base, name))
        if os.path.isfile(os.path.join(port, p)):
            return p
    return None


def hits(port):
    out = []
    for path in cpp_text.files(port, [folder for folder, _ in LAYERS]):
        for i, text in enumerate(cpp_text.lines(port, path), 1):
            m = INCLUDE.match(text)
            to = m and target(port, path, m.group(1))
            if to and layer(to) is not None and layer(to) not in MAY[layer(path)]:
                out.append((path, i, 'upwards', f'{m.group(1)} -> {to}'))
    return out
