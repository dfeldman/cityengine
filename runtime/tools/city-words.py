#!/usr/bin/env python3
"""The gate on words: what is drawn in the world stands in runtime/data (languages/<lang>, cities/<city>/words), not in the code.

  city-words.py          fails and prints file:line for each string in geo or godot/src that looks drawn
A string looks drawn when it holds an accented letter or a sign of money, when it is given to one of the MAKERS of letters,
or when it is a word in capitals. A landmark's own inscription is part of the landmark: geo/landmarks, and EXCUSED."""
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_text

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANDMARKS = 'geo/landmarks/'
MAKERS = r'(?:b\.|c\.|m\.|p\.|pen\.)?(?:letters|letter|text|word|words|wordOn|write|board|line|sideText|textOr|signText|wallText|bladeSign|plaque|sign)'
EXCUSED = [   # file, pattern of the string, reason
    ('geo/boat_fleet3.hpp', r"BALCLUTHA|ALMA|C\.A\. THAYER|HERCULES|EUREKA|JEREMIAH O'BRIEN", "the historic ships of the Maritime Park and Pier 45: each hull's own name"),
    ('geo/cable_car.hpp', r'SAN FRANCISCO|CABLE CARS|POWELL & \w+|MUNICIPAL RAILWAY|CALIFORNIA ST\..*|VAN NESS & MARKET', 'the cable cars are a national historic landmark: the lettering of cars 26 and 56'),
    ('geo/rail_cars.hpp', r'SERVIZIO TRANVIARIO MILANO|MILANO', 'museum car 1814 keeps the lettering it had in Milan'),
    ('geo/park_cabin.hpp', r'SALESFORCE PARK', "the name on the park's own cabin"),
]
ACCENT = re.compile(r'[\u00c0-\u00d6\u00d8-\u00f6\u00f8-\u024f\u3040-\u9fff\u20ac\u00a2]|\\xc3\\x[89abAB]|\\u00[c-fC-F]')
MADE = re.compile(rf'(?<![\w:>]){MAKERS}\((?:[^"();]|\([^()"]*\))*$')
CAPITALS = re.compile(r"[A-Z][A-Z0-9 .,'&-]*[A-Z]{2}[A-Z .'&-]*")
UNITS = {'MPH', 'KM/H'}
FORMATS = {'POSITION', 'NORMAL', 'LINEAR', 'IHDR', 'IDAT', 'IEND', 'ABCD', 'VEG', 'NO-HOST'}   # chunks and fields of files, a first letter, logs
FIELD = re.compile(r'[a-z]\w*')   # text(row, "kind") reads a field
# not drawn: names the map gives, to find a thing by; settings, logs and the frame's own clocks; the game's own texts (menus, help) are English
FINDS = re.compile(r'(?:[!=]= ?|\bfind\(|\bcompare\([^"]*|\brfind\(|\bpat\(\{[^}]*|\bset<std::string>[^;]*|\bchar\* P\[\] = [^;]*|LR?|for \(const char\* x : \{[^}]*)(?:"[^"]*" )?$')
SPOKEN = re.compile(r'getenv\(|\benv\(|\bprint\(|printf\(|\badd\(|\bno_\(|\bbig\(|\bsay\(|SMALL_WORDS')
GAME = 'geo/game/'


def hits():
    used = set()
    for path in cpp_text.files(PORT, ('geo', 'godot/src')):
        if path.startswith((LANDMARKS, GAME)):
            continue
        before = ''   # a list goes on over several lines
        for i, text in enumerate(cpp_text.lines(PORT, path), 1):
            if text.lstrip().startswith('#'):
                continue
            for m in cpp_text.STRING.finditer(text):
                s, head = m.group(1), text[:m.start()]
                accent = bool(ACCENT.search(s))
                made = bool(MADE.search(head)) and bool(re.search(r'[A-Za-z]{2}', s)) and not FIELD.fullmatch(s)
                capital = bool(CAPITALS.fullmatch(s)) and s not in UNITS | FORMATS
                if not (accent or made or capital) or FINDS.search(before + head) or not accent and SPOKEN.search(head[-60:]):
                    continue
                excuse = next((e for e in EXCUSED if e[0] == path and re.fullmatch(e[1], s)), None)
                if excuse:
                    used.add(excuse)
                else:
                    yield path, i, 'accent' if accent else 'made' if made else 'capitals', s
            before = (before + text)[-600:]
    for e in EXCUSED:
        if e not in used:
            yield e[0], 0, 'excused', f'nothing to excuse any more: {e[1]}'


if __name__ == '__main__':
    found = list(hits())
    for path, line, kind, s in found[:40]:
        print(f'{path}:{line}: [{kind}] "{s}"')
    if found:
        print(f'city-words: {len(found)} strings drawn from the code: they belong in runtime/data/languages/<lang>/thing-words.json')
    sys.exit(1 if found else 0)
