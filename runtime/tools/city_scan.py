"""What counts as code that knows which city it is in. One hit is one line; its kind is the first that fits.

  compare   a region or city compared with a literal        id     a city's id as a string (a row of a table, a key)
  path      an id inside a longer string (files, styles)     flag   a variable, field or enum named after a city or its language
  tuned     a constant that exists once for each city        place  a latitude and longitude in one of the cities
  named     a function, type or constant called after a city, though it is only a look (PARIS_BENCH): name it by the look
  landmark  a landmark builder that switches on the city

EXCUSED below lists what may name a city, each with its reason. A line in it that excuses nothing any more is a hit itself."""
import glob, json, os, re
import cpp_text

FOLDERS = ['base', 'geo', 'godot/src', 'engine/app', 'engine/src', 'engine/include']
SHORT = {'sf', 'paris', 'nyc'}   # names in the code that are not ids
STYLES = {'chicago', 'japan', 'canada'}   # an id that is also an architectural style, or a flag and a kitchen; comparing a region with it still counts
BUILDERS = 'geo/landmarks/'      # one place each: a city's name is allowed there, switching on it is not
EXCUSED = [   # file, pattern on the line, reason
    ('engine/app/app.cpp', r'"cite-mini"|settings::get\("city", "paris-centre"\)', 'the city that opens when none was ever chosen'),
    ('godot/src/landmarks_port.cpp', r'landmarks/|ts::|[Pp]aris\w*|sf_\w+|goldenGate', 'the table of landmark builders: one line for each single building'),
    ('godot/src/eiffel_night_port.h', r'LAT = ', 'the lights of one single tower, behind its own module name'),
    ('godot/src/ground_port.h', r'"parisCivic"', 'the name of a landmark builder in public/landmarks/*.json'),
    ('godot/src/quality.h', r'"parisHouses"', 'an option people may have written in their own settings'),
    ('geo/sim/bridge_cars.hpp', r'sf_bridges::', 'asks one landmark for the height of its deck'),
]
INCLUDE = re.compile(r'^\s*#\s*include')
ID = r'(?:\w+(?:\.|->))*(?:regionId|cityId|region_?|city)(?:\["id"\])?(?:\.s|\.id)?'
# compared with a literal; two variables compared is a cache key or the lookup of a row, which knows no city
COMPARE = re.compile(rf'\b{ID}\s*[=!]=\s*"[^"]|"\s*[=!]=\s*{ID}\b|\b{ID}\.(?:r?find|compare)\([^"()]*"')
NAME = r'(?:paris|Paris|PARIS|sf|Sf|SF|french|american)'
FLAG = re.compile(rf'(?<![\w:"/.-])(?:(?:is|in|at|on|not|for)_?)?{NAME}_?(?![\w"/-]|::|\.\w+pp)|(?:\.|->|::){NAME}\b(?!::)')
TUNED = re.compile(r'\b[A-Z0-9_]+_(?:PARIS|SF)\b')              # a constant that exists once for each city
LOCAL_SF = re.compile(r'(?:auto|std::string|StreetFacing|optional<std::string>|float|double)>?&? sf\b')  # a surface, a signal...
BOOL_SF = re.compile(r'\bbool sf\b')
PAIR = re.compile(r'(-?\d{1,3}\.\d{3,}),\s*(-?\d{1,3}\.\d{3,})')   # latitude and longitude, in either order
ALONE = re.compile(r'\b\w*(?:LAT|LON|lat|lon)\w*\s*[-=(]\s*(-?\d{1,3}\.\d{2,})\b')   # one of the two by itself: LAT = 48.8605, p.lon - 2.3405
NAMED = re.compile(r'\b(?:\w*[a-z0-9_])?(?:Paris|SanFrancisco)(?:[A-Z_]\w*)?\b|\bparis[A-Z_]\w*|\bsf[A-Z_]\w*|\b\w*[a-z]Sf(?:[A-Z]\w*)?\b|\bSf[A-Z]\w*'
                   r'|\b(?:\w+_)?(?:SF|PARIS)(?:_\w+)?\b(?!::)')   # SF::foot: the flags of a street
MODEL = re.compile(r'(?:paris|sf)[A-Z]')   # the name of a model: "parisBench"
LIMIT = re.compile(r'\b(?:lat|lon|la|lo)\s*[<>]=?\s*-?\d{2,}\.')

def data(port, pattern):
    """The JSON files of runtime/data that match, by the name of the file or of its folder."""
    out = {}
    for path in glob.glob(os.path.join(port, 'data', pattern)):
        with open(path) as f:
            folder, name = os.path.split(path)
            out[os.path.basename(folder) if name == 'city.json' else name[:-5]] = json.load(f)
    return out


def ids(port):
    """Every city and region id there is data for, and the short names. A region that others extend is a family, not a city."""
    regions = data(port, 'regions/*.json')
    places = set(regions) - {r.get('extends') for r in regions.values()} - {'default'}
    return (SHORT | set(data(port, 'cities/*/city.json')) | places) - STYLES


def name_pattern(port):
    """A city's id as a whole word of a string: "paris", "ad-plan-paris-centre.bin", "landmarks/sf/", "cite-mini"."""
    words = '|'.join(sorted(map(re.escape, ids(port)), key=len, reverse=True))
    return re.compile(rf'(?<![a-zA-Z0-9])(?:{words}|[a-z0-9]+-mini)(?![a-zA-Z0-9_])')


def in_a_city(text, centres):
    """Does the line hold a position in one of the cities?"""
    pairs = [(float(a), float(b)) for a, b in PAIR.findall(text)]
    alone = [float(v) for v in ALONE.findall(text)]
    if any(abs(v - c) < .5 for v in alone for centre in centres for c in centre):
        return True
    return bool(LIMIT.search(text)) or any(abs(a - la) < .5 and abs(b - lo) < .7 or abs(b - la) < .5 and abs(a - lo) < .7
                                           for a, b in pairs for la, lo in centres)


def kind(text, name, centres, local_sf):
    if INCLUDE.match(text):
        return None
    named = [s for s in cpp_text.STRING.findall(text) if name.search(s)]
    if COMPARE.search(text):
        return 'compare'
    if any(name.fullmatch(s) for s in named):
        return 'id'
    if named:
        return 'path'
    code = re.sub(r'namespace \w+', '', cpp_text.STRING.sub('""', text))
    if local_sf:
        code = re.sub(r'\bsf\b', '', code)
    if FLAG.search(code):
        return 'flag'
    if TUNED.search(code):
        return 'tuned'
    if in_a_city(text, centres):
        return 'place'
    return 'named' if NAMED.search(code) or any(MODEL.match(s) for s in cpp_text.STRING.findall(text)) else None


def hits(port):
    name, out, used = name_pattern(port), [], set()
    centres = [(c['lat'], c['lon']) for c in data(port, 'cities/*/city.json').values()]
    for path in cpp_text.files(port, FOLDERS):
        local_sf = False
        for i, text in enumerate(cpp_text.lines(port, path), 1):
            local_sf = not BOOL_SF.search(text) and (bool(LOCAL_SF.search(text)) or local_sf and not text.startswith('}'))
            k = kind(text, name, centres, local_sf)
            if k and path.startswith(BUILDERS):
                k = 'landmark' if k in ('compare', 'id') else None
            excuse = next((e for e in EXCUSED if k and e[0] == path and re.search(e[1], text)), None)
            if excuse:
                used.add(excuse)
            elif k:
                out.append((path, i, k, ' '.join(text.split())[:240]))
    out += [(e[0], 0, 'excused', f'nothing to excuse any more: {e[1]}') for e in EXCUSED if e not in used]
    return out
