"""Reading C++ sources for the gates: finds the files and blanks their comments."""
import os, re

EXT = ('.hpp', '.cpp', '.h', '.c', '.mm', '.m', '.inl')
SKIP = {'third_party', 'golden', 'tests', 'test', 'build'}
TOKEN = re.compile(r'R"(\w*)\((?:.|\n)*?\)\1"'          # a raw string
                   r'|"(?:\\.|[^"\\\n])*"'              # a string
                   r"|(?<![0-9a-fA-F])'(?:\\.|[^'\\\n])+'"  # a character (not a digit separator)
                   r'|//[^\n]*|/\*(?:.|\n)*?\*/')
STRING = re.compile(r'"((?:\\.|[^"\\\n])*)"')


def files(port, folders):
    for folder in folders:
        for base, dirs, names in os.walk(os.path.join(port, folder)):
            dirs[:] = sorted(d for d in dirs if d not in SKIP)
            for name in sorted(names):
                if name.endswith(EXT):
                    yield os.path.relpath(os.path.join(base, name), port)


def lines(port, path):
    """The file's lines without comments; line numbers stay right."""
    def keep(m):
        t = m.group(0)
        return re.sub(r'[^\n]', ' ', t) if t.startswith(('//', '/*')) else t
    with open(os.path.join(port, path), encoding='utf-8', errors='replace') as f:
        return TOKEN.sub(keep, f.read()).split('\n')
