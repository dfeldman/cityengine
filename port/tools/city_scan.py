"""What counts as code that knows which city it is in. One hit is one line; its kind is the first that fits.

  compare   a region or city compared with a literal        id     a city's id as a string (a row of a table, a key)
  path      an id inside a longer string (files, styles)     flag   a variable, field or enum named after a city or its language
  tuned     a constant that exists once for each city        place  a latitude and longitude in one of the cities
  landmark  a landmark builder that switches on the city"""
import json, os, re
import cpp_text

FOLDERS = ['geo', 'godot/src', 'engine/app', 'engine/src', 'engine/include']
SHORT = {'sf', 'paris', 'nyc'}   # names in the code that are not ids
STYLES = {'chicago'}             # an id that is also the name of an architectural style; comparing a region with it still counts
BUILDERS = 'geo/landmarks/'      # one place each: a city's name is allowed there, switching on it is not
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
LIMIT = re.compile(r'\b(?:lat|lon|la|lo)\s*[<>]=?\s*-?\d{2,}\.')

def source(port, name):
    with open(os.path.join(os.path.dirname(port), 'src', name)) as f:
        return json.load(f)


def ids(port):
    """Every city and region id there is data for, and the short names."""
    out = SHORT | {c['id'] for c in source(port, 'cities.json')} | {k for k in source(port, 'city/regions.json') if k != 'default'}
    return {i for i in out if not i.startswith('_')} - STYLES


def name_pattern(port):
    """A city's id as a whole word of a string: "paris", "ad-plan-paris-centre.bin", "landmarks/sf/", "cite-mini"."""
    words = '|'.join(sorted(map(re.escape, ids(port)), key=len, reverse=True))
    return re.compile(rf'(?<![a-zA-Z0-9])(?:{words}|[a-z0-9]+-mini)(?![a-zA-Z0-9_])')


def in_a_city(text, centres):
    """Does the line hold a position in one of the cities?"""
    pairs = [(float(a), float(b)) for a, b in PAIR.findall(text)]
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
    return 'place' if in_a_city(text, centres) else None


def hits(port):
    name, out = name_pattern(port), []
    centres = [(c['lat'], c['lon']) for c in source(port, 'cities.json')]
    for path in cpp_text.files(port, FOLDERS):
        local_sf = False
        for i, text in enumerate(cpp_text.lines(port, path), 1):
            local_sf = not BOOL_SF.search(text) and (bool(LOCAL_SF.search(text)) or local_sf and not text.startswith('}'))
            k = kind(text, name, centres, local_sf)
            if k and path.startswith(BUILDERS):
                k = 'landmark' if k in ('compare', 'id') else None
            if k:
                out.append((path, i, k, ' '.join(text.split())[:240]))
    return out
