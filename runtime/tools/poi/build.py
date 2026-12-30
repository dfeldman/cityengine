#!/usr/bin/env python3
"""build.py — the real shops of a city with the public registers added: assets/poi/<city>.bin (the POIS file geo/pois.hpp reads).

  python3 -I tools/poi/build.py [--fetch] [city ...]      from runtime/; standard library only

Base: public/cities/<city>/pois.bin (OSM + Overture, tools/poi-bake.py; read, never written). Added:
  Paris          BDCOM 2023, the walked survey of every ground-floor shop by Apur, Ville de Paris, CCI Paris (ODbL 1.0): the sign, the activity, the address
  San Francisco  DataSF Registered Business Locations (PDDL 1.0): the trading name, only with a food, retail or bar licence or on a business corridor;
                 DataSF Taxable Commercial Spaces (PDDL 1.0): fronts filed as vacant (no name is read)
  only as a filter: INSEE first names 1900-2022 (Licence Ouverte 2.0)
Raw files go to build/poi (git-ignored). Nobody's private name may come out: see person(). The owner column of DataSF is compared while fetching and not kept.
Sources in the file: 0-4 as poi-bake.py, 5 BDCOM, 6 DataSF, 7 a vacancy filing (no name, trade
"closed": an empty shop, geo/poi_bays.hpp), 8 a register's shop whose sign is not known or not to be told: its name here is its true trade ("Coiffure").
"""
import argparse, collections, functools, glob, hashlib, importlib.util, io, json, math, os, random, re, struct, sys, time, urllib.parse, urllib.request, zipfile

PORT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RAW, OUT = os.path.join(PORT, 'build', 'poi'), os.path.join(PORT, 'assets', 'poi')
_s = importlib.util.spec_from_file_location('poi_bake', os.path.join(PORT, 'tools', 'poi-bake.py'))
pb = importlib.util.module_from_spec(_s); _s.loader.exec_module(pb)
fold = pb.fold

# ---------------------------------------------------------------- tunables
MATCH_M = 60.0       # one name, two sources: an address point may be this far from the surveyed one
RENAMED_M = 8.0      # an unmatched OSM place of the same trade this near a BDCOM one is the same premises under a newer name
SURVEYED_M = 40.0    # inside the survey's reach (a BDCOM row this near) a single-source Overture place it did not find is dropped
CHAIN_N, CHAIN_M = 3, 200.0  # a name at this many places, this far apart, is a brand, whatever it looks like
GIVEN_MIN, RARE_MIN = 500, 15      # births 1900-2022 that make a word a first name
OWNER_GIVEN_MIN = 6  # ... or this many registered owners in San Francisco

BDCOM = 'https://carto2.apur.org/apur/rest/services/BDCOM/bdcom2023/MapServer/0'
SF = 'https://data.sf.gov/resource/'
INSEE = 'https://www.insee.fr/fr/statistiques/fichier/7633685/nat2022_csv.zip'


# ---------------------------------------------------------------- fetching
def get(url, **q):
    for k in range(4):
        try:
            return urllib.request.urlopen(url + ('?' + urllib.parse.urlencode(q) if q else ''), timeout=120).read()
        except OSError:
            if k == 3: raise
            time.sleep(5 * (k + 1))


def save(name, v):
    with open(os.path.join(RAW, name + '.tmp'), 'w') as f: json.dump(v, f, ensure_ascii=False)
    os.replace(os.path.join(RAW, name + '.tmp'), os.path.join(RAW, name))


def load(name): return json.load(open(os.path.join(RAW, name)))


def fetch_bdcom():  # (a slow server: about ten minutes)
    meta = json.loads(get(BDCOM, f='json'))
    dom = {f['name']: {str(c['code']): c['name'] for c in f['domain']['codedValues']} for f in meta['fields'] if (f.get('domain') or {}).get('type') == 'codedValue'}
    rows = []
    while True:
        fs = json.loads(get(BDCOM + '/query', where='1=1', outFields='num,let,typ_voie,lib_voie,sit,type,codact,ens,cc_niv', outSR=4326, orderByFields='OBJECTID',
                            resultOffset=len(rows), resultRecordCount=1000, f='json')).get('features', [])
        if not fs: break
        rows += [dict(f['attributes'], lon=round(f['geometry']['x'], 7), lat=round(f['geometry']['y'], 7)) for f in fs]
    save('bdcom2023.json', {'domains': dom, 'rows': rows})


ORG = re.compile(r'\b(inc|llc|l l c|corp|corporation|company|co|ltd|lp|llp|partnership|partners|trust|assn|association|foundation|group|holdings|enterprises?|services?|'
                 r'the|of|and|san|francisco|sf|bank|stores?|market|restaurants?|cafe|properties|management|international|usa|america|church|city|school|pc|dds|md)\b')


def same_person(dba, owner):
    """the trading name is the registered owner's own (any order, initials left out)"""
    a, b = ({t for t in fold(s).split() if len(t) > 1} for s in (dba, owner))
    return bool(a) and len(a & b) >= 2 and not ORG.search(fold(owner))


def name_hash(s):
    """a person's name as a number that does not tell it: order and initials left out; '' for one word"""
    t = sorted({w for w in fold(s.replace('-', ' ')).split() if len(w) > 1})
    return hashlib.sha1(' '.join(t).encode()).hexdigest()[:14] if len(t) >= 2 else ''


def fetch_sf():
    def rows(ds, sel, where):
        out = []
        while True:
            d = json.loads(get(SF + ds + '.json', **{'$select': sel, '$where': where, '$order': ':id', '$limit': 25000, '$offset': len(out)}))
            out += d
            if len(d) < 25000: return out
    R = rows('g8m3-pdis', 'dba_name,ownership_name,full_business_address,self_reported_naics_code,lic_code_descriptions_list,business_corridor,location_start_date,location',
             'location_end_date is null and dba_end_date is null and location is not null')
    given, owners = collections.Counter(), set()
    for r in R:
        o = r.pop('ownership_name', '') or ''
        t = fold(o).split()
        if 2 <= len(t) <= 3 and not ORG.search(' '.join(t)): given[t[0]] += 1
        if 2 <= len(t) <= 4 and not ORG.search(' '.join(t)): owners.add(name_hash(o))
        r['own'] = same_person(r.get('dba_name', ''), o)
    save('datasf-businesses.json', R)
    save('datasf-given.json', sorted(k for k, v in given.items() if v >= OWNER_GIVEN_MIN and len(k) > 2))
    save('datasf-owners.json', sorted(owners - {''}))
    save('datasf-vacancy.json', rows('rzkk-54yv', 'parcelsitusaddress,linaddress,taxyear,vacant,longitude,latitude', "taxyear >= '2024'"))


def fetch_given():
    n = collections.Counter()
    for line in io.TextIOWrapper(zipfile.ZipFile(io.BytesIO(get(INSEE))).open('nat2022.csv'), 'utf-8'):
        c = line.rstrip('\n').split(';')
        if c[-1].isdigit() and not c[1].startswith('_'): n[fold(c[1])] += int(c[-1])
    save('insee-rare.json', sorted(k for k, v in n.items() if RARE_MIN <= v < GIVEN_MIN and len(k) > 2 and ' ' not in k))
    save('insee-given.json', sorted(k for k, v in n.items() if v >= GIVEN_MIN and len(k) > 2 and ' ' not in k))


# ---------------------------------------------------------------- names
SMALL = {'le', 'la', 'les', 'l', 'du', 'de', 'des', 'd', 'au', 'aux', 'a', 'et', 'en', 'sur', 'chez', 'o', 'un', 'une', 'the', 'and', 'of', 'at', 'on', 'by', 'for', 'in', 'el', 'los', 'las', 'il', 'da', 'my', 'mon', 'ma', 'n'}
WORDS = re.compile(r'(?i)boul|pati|caf|\bbars?\b|\bpubs?\b|brass|bistr|resta|pizz|sushi|grill|kitchen|hotel|\binn\b|shop|store|market|\bmart\b|epic|prim|bouch|from|trait|\bdeli|cav|vin|wine|liquor|'
                   r'phar|opti|coiff|hair|salon|beaut|nail|ongl|barb|\bspa\b|massage|institut|estheti|laver|laund|press|clean|retouch|cordon|serrur|atelier|studio|galer|galler|librair|book|livre|'
                   r'fleur|flor|bijou|jewel|joail|horlog|coutur|mode|fashion|boutiq|cloth|shoe|chauss|paris|agence|immo|banq|bank|assur|insur|voyage|travel|audi|tabac|smoke|tobac|presse|'
                   r'tatt|velo|bike|cycle|moto|auto|garage|phone|tel|info|comput|meubl|furnit|deco|design|cuisin|food|burger|kebab|tacos?\b|taqu|chicken|donut|coffee|\btea\b|thes?\b|choco|glac|cream|'
                   r'\bart|antiq|broc|music|sport|gym|yoga|fit|danc|danse|ecole|school|cent|serv|company|maison|villa|casa|house|palace|club|lounge|bakery|bake|cake|garden|jardin|traiteur|market|optic')
TITLE = re.compile(r'(?i)^(dr|docteur|me|maitre|mr|mrs|ms|mme|m)\b')


NOT_GIVEN = set('san saint sainte santa francisco golden black white king queen lord little new good sweet true urban happy west east north south lower upper bay bridge street france paris mission swedish '
                'pacific union western local royal grand petit petite super big red blue green star sun moon max candy curry noon lucky ocean sunset sea city gate family marine lotus ginger crystal cristal bon belle beau'.split())


class People:
    def __init__(self):
        self.given = (set(load('insee-given.json')) | set(load('datasf-given.json'))) - NOT_GIVEN
        self.owners, self.rare = set(load('datasf-owners.json')), set(load('insee-rare.json'))
        self.common = set()   # words many signs have (build): a rare first name counts only beside a word that is none of them

    def __call__(self, name):
        """could be a private person's name: two or three words, one a first name, none that says shop"""
        t = fold(name.replace('-', ' ')).split()
        if name_hash(name) in self.owners and not WORDS.search(fold(name)): return True
        if TITLE.search(fold(name)) and len(t) >= 2: return True
        full = [w for w in t if len(w) > 1]
        if not 2 <= len(t) <= 4 or not full or len(full) > 3 or '&' in name: return False
        if WORDS.search(fold(name)) or any(c.isdigit() for c in name): return False
        if t[0] in ('el', 'al', 'ben', 'bin', 'de', 'da', 'di', 'dos', 'van', 'von', 'ait') and len(t) >= 3 and (t[-1] in self.given or t[1] in self.given and not (set(t[1:]) & self.common)): return True   # (El ... Mohamed)
        if t[0] in SMALL or any(w in SMALL - {'de', 'du', 'd', 'da', 'a', 'o', 'n', 'l', 'le', 'la', 'el'} for w in t): return False
        return any(w in self.given for w in full) or len(full) >= 2 and any(w in self.rare for w in full) and not any(w in self.common for w in full)


class Spelling:
    """capitals to a sign's spelling, by how the base file writes the name, or its words (their accents)"""
    def __init__(self, names):
        self.full, words = {}, collections.defaultdict(collections.Counter)
        by = collections.defaultdict(collections.Counter)
        for n in names:
            by[fold(n)][n] += 1
            for w in re.findall(r"[^\W\d_]+", n):
                if not w.isupper(): words[fold(w)][w if w[:1].isupper() else w.capitalize()] += 1
        self.full = {k: c.most_common(1)[0][0] for k, c in by.items()}
        self.word = {k: c.most_common(1)[0][0] for k, c in words.items() if sum(c.values()) >= 3}

    def __call__(self, s):
        s = re.sub(r'\s+', ' ', s.strip())
        if fold(s) in self.full: return self.full[fold(s)]
        if s != s.upper(): return s
        def one(m):
            w = m.group(0); f = fold(w)
            if f in SMALL and m.start(): return w.lower()
            if f in self.word: return self.word[f]
            return w if len(w) <= 3 or not re.search('[AEIOUYÉÈ]', w) else w.capitalize()
        o = re.sub(r"[^\W\d_]+", one, s)
        return re.sub(r"(?<=\w)'S\b", "'s", o)


ARTICLE = {'de', 'du', 'des', 'la', 'le', 'les', 'l', 'd', 'au', 'aux', 'et'}
VOIE = dict(AV='avenue', BD='boulevard', PL='place', QU='quai', PAS='passage', CRS='cours', GAL='galerie', IMP='impasse', VLA='villa', SQ='square', ALL='allee', RTE='route',
            CHAU='chaussee', CAR='carrefour', RPT='rond point', ESPL='esplanade', CHEM='chemin', SEN='sente')


def street_key(s):
    f = re.sub(r"\b([dl]) ", ' ', fold(s.replace("'", ' ').replace('’', ' ').replace('-', ' ')))
    return ' '.join(w for w in pb.fold_street(f).split() if w not in ARTICLE)


def streets_of(d, idx):
    """the named streets of the city's tiles, by key: grids of segments, as pb.facing_byte wants them"""
    out, T, names = collections.defaultdict(pb.Grid_), idx['tile'], idx['dict']['names']
    keys = {}
    for t in idx['tiles']:
        p = os.path.join(d, 'v3', f"{t['tx']}_{t['ty']}.json")
        if not os.path.exists(p): continue
        m = json.load(open(p)); n = m['nodes']
        pt = lambda i: (n[3 * i] / 100 + m['tx'] * T, n[3 * i + 1] / 100 + m['ty'] * T)
        for w in m['ways']:
            if w.get('role') != 'street' or 'name' not in w: continue
            k = keys.setdefault(w['name'], street_key(names[w['name']]))
            q = [pt(i) for i in w['nodes']]
            for a, b in zip(q, q[1:]): out[k].add(a[0], a[1], (a, b))
    return out


# ---------------------------------------------------------------- trades
BD = [(r'CH103|CA102', 'asian'), (r'CH201', 'bistrot'), (r'CH202|CH402', 'cafe-zinc'), (r'CH401', 'salon-the'), (r'CH403', 'cafe'), (r'CH501|CI|SA408', 'hall-lobby'), (r'CH502|CG|CE104|CD402|SA504|SA516|SB202', None),
      (r'CH', 'restaurant'), (r'CA103', 'boulangerie'), (r'CA10[45]|CA113', 'patisserie'), (r'CA106', 'coffee-shop'), (r'CA111', 'caviste'), (r'CA', 'epicerie'), (r'CB|GM', 'mode'), (r'CC101|CC201', 'pharmacie'),
      (r'CC301', 'opticien'), (r'CD401|CE302', 'galerie'), (r'CE10[123]|CE304|CE405|CE601', 'librairie'), (r'CE501', 'tabac'), (r'CF20', 'fleuriste'), (r'SA50[5-79]|SA51[0-4]|SB', 'office'), (r'', 'boutique')]
# San Francisco: a licence that only a front has, and the trade it says; then the NAICS code
LIC = [(r'BARS/TAVERNS', 'bar'), (r'RETAIL BAKERIES', 'bakery'), (r'CANNABIS RETAILER', 'smoke'), (r'^RESTAURANT|; RESTAURANT|FAST FOOD|TAKE-OUTS', 'diner'), (r'RETAIL MKTS|SUPERMARKETS', 'corner'),
       (r'TOBACCO SALES', None), (r'MASSAGE ESTABLISHMENT|TATTOO & PIERCING FACILITIES', 'boutique'), (r'DRY CLEANING', 'laundromat')]
NOT_FRONT = re.compile(r'CATER(ER|ING)|MOBILE FOOD|COTTAGE FOOD|CAFETERIA|STADIUM|COMMISSAR|WHOLESALE FOOD|OUTCALL|SCHOOL|PRACTITIONER')
NAICS = [(r'4453|44532', 'liquor'), (r'445', 'corner'), (r'44611|45611', 'pharmacy'), (r'44613|45613', 'optician'), (r'311811', 'bakery'), (r'7224', 'bar'), (r'722515', 'coffee'), (r'72251|7225$|722$|7220', 'diner'),
         (r'45121|45921', 'books'), (r'45392|45992', 'gallery'), (r'453991|459991', 'smoke'), (r'8123', 'laundromat'), (r'8121', 'boutique'), (r'441|447|454|457|4539[389]', None), (r'44|45', 'boutique')]
BY_NAME = [(r'taco|taquer|burrito|mexic|cantina|pupus', 'taqueria'), (r'pizz', 'pizza'), (r'chinese|dim sum|noodle|dumpling|sushi|ramen|thai|\bpho\b|viet|korea|asian|\bwok\b|izakaya|teriyaki|szechuan|hunan', 'chinese'),
           (r'coffee|cafe|espresso|roaster|\btea\b|boba', 'coffee'), (r'baker|bagel|donut|doughnut|pastr|patisser', 'bakery'), (r'liquor|wine|spirits', 'liquor'), (r'smoke|tobacco|vape|cannabis|dispensary', 'smoke'),
           (r'laund|cleaners|wash', 'laundromat'), (r'\bbooks?\b', 'books'), (r'\bbar\b|pub\b|tavern|saloon|brew', 'bar'), (r'market|grocer|\bdeli\b|mart\b|produce', 'corner'), (r'optic|optom|eyewear', 'optician'), (r'galler', 'gallery')]


# what a shop with no name to show has over its door: the survey's activity, else the trade
LABEL = dict(SA201='Coiffure', SA202='Institut de beauté', SA203='Onglerie', SA205='Massages', SA101='Cordonnerie', SA102='Retouches', SA104='Pressing', SA105='Laverie', SA303='Plomberie Électricité', SA305='Serrurerie',
             SA301='Encadrement', SA302='Tapissier', SA304='Vitrerie', SA306='Réparations', SA501='Photocopies', SA505='Voyages', SA507='Intérim', SA509='Auto-école', SA510='Pompes funèbres', SB101='Agence immobilière', SB201='Banque',
             SB203='Assurances', SB204='Change', SB301='La Poste', SB303='Téléphonie', CE403='Téléphonie', CE402='Téléphonie', CE407='Informatique', CE504='Souvenirs', CE503='Jouets', CE203='Cycles', CE102='Papeterie', CE103='Presse',
             CE302="Galerie d'art", CD401='Antiquités', CD403='Brocante', CD501='Bazar', CD203='Tissus Mercerie', CD204='Luminaires', CF101='Quincaillerie', CF102='Bricolage', CF103='Revêtements', CC202='Parfumerie', CC201='Parapharmacie',
             CC103='Audition', CC203='CBD', CE508='Cigarettes électroniques', CA101='Charcuterie Traiteur', CA102='Traiteur asiatique', CA105='Chocolaterie', CA107='Surgelés', CA108='Primeurs', CA109='Boucherie', CA110='Poissonnerie',
             CA111='Vins et spiritueux', CA112='Fromagerie', CA113='Glacier', CA301='Alimentation générale', CB302='Horlogerie Bijouterie', CB301='Joaillerie', CB205='Maroquinerie', CB102='Tailleur', CB109='Friperie', CH201='Brasserie',
             CH202='Brasserie Tabac', CH402='Café Tabac', CH108='Restaurant oriental', CH104='Couscous', CH302='Sandwicherie', CB201='Chaussures', CB202='Chaussures', CB204='Chaussures', CB304='Accessoires', CB106='Vêtements enfants')
LABEL_BY = dict(boulangerie='Boulangerie Pâtisserie', patisserie='Pâtisserie', asian='Restaurant asiatique', restaurant='Restaurant', epicerie='Alimentation', mode='Prêt-à-porter', pharmacie='Pharmacie', opticien='Opticien',
                galerie='Galerie', librairie='Librairie', tabac='Tabac', fleuriste='Fleuriste', caviste='Cave à vins', cafe='Café', bistrot='Brasserie', office='Agence', boutique='Boutique'); LABEL_BY.update({'salon-the': 'Salon de thé', 'hall-lobby': 'Hôtel', 'coffee-shop': 'Café', 'cafe-zinc': 'Café Tabac'})
LABEL_SF = dict(diner='Restaurant', corner='Market', bar='Bar', bakery='Bakery', liquor='Liquor', laundromat='Laundry', pharmacy='Pharmacy', optician='Optometry', chinese='Restaurant', taqueria='Taqueria', pizza='Pizza', coffee='Coffee',
                books='Books', gallery='Gallery', smoke='Smoke Shop', boutique='Salon')
LEGAL_LEFT = re.compile(r'(?i)\b(llc|inc|corp|bldg|operations|holdings|enterprises?|concepts|ventures|group|www)\b|llc$|[@/]|\.com\b|\d{4,}|^\d+-\d+')


# which shop of its trade it is, for the room behind its glass (geo/shop_interiors.hpp, a kind of shop_rooms.hpp): the file's trade is then "trade/kind"; none: nobody said, a neutral room
KIND_BD = [(r'CH303', 'fastfood'), (r'CH302', 'sandwich'), (r'CA10[17]|CA114|CA30[14]', 'grocer'), (r'CA108', 'grocer'), (r'CA109', 'butcher'), (r'CA110', 'fish'), (r'CA112', 'cheese'), (r'CA2|CA30[23]', 'supermarket'), (r'CB20[1-4]', 'shoes'), (r'CB30', 'jewels'), (r'CB', 'clothes'),
           (r'SA20', 'hair'), (r'SA10[45]', 'laundry'), (r'CF10[12]|SA101|SA30[3-7]', 'hardware'), (r'CE40[2347]|CD30|SB303|SA512', 'phone'), (r'CE503', 'toys'), (r'CC202|CD|CE50[245]|CE105|CF103|SA30[12]|CE40[16]|CE20|CE508', 'gifts'), (r'CH403', 'cafe'), (r'SA408|CH501', 'theatre')]
KIND_TAG = [(r'amenity=(cinema|theatre)', 'theatre'), (r'amenity=fast_food|shop=fast_food', 'fastfood'), (r'shop=butcher', 'butcher'), (r'shop=(cheese|dairy)', 'cheese'), (r'shop=(seafood|fishmonger)', 'fish'), (r'shop=(greengrocer|farm|health_food|deli|spices|pasta|frozen_food|organic)', 'grocer'), (r'shop=supermarket', 'supermarket'),
            (r'shop=(shoes)', 'shoes'), (r'shop=(jewel|watches)', 'jewels'), (r'shop=(second_hand|charity)', 'thrift'), (r'shop=(clothes|boutique|bag|leather|fashion|fashion_accessories)$', 'clothes'),
            (r'shop=(hairdresser|beauty|massage|tattoo)', 'hair'), (r'shop=(laundry|dry_cleaning)', 'laundry'), (r'shop=(hardware|doityourself|paint|locksmith|trade|electrical|shoe_repair)', 'hardware'), (r'shop=(mobile_phone|electronics|computer|telecommunication|hifi)', 'phone'),
            (r'shop=(toys|games|video_games|model)', 'toys'), (r'shop=(florist|garden_centre)', 'florist'), (r'shop=(music|records?)$', 'records'), (r'amenity=(bar|pub|nightclub)', 'bar'), (r'shop=(chocolate|confectionery|pastry)|amenity=ice_cream', 'sweets'),
            (r'shop=(gift|houseware|interior_decoration|furniture|craft|variety_store|perfumery|cosmetics|kitchen|bed|curtain|fabric|candles|art|frame|sports|bicycle|pet|e-cigarette|outdoor|lighting|antiques)$', 'gifts')]
KIND_OF = {'theatre': 'hall-lobby', 'fastfood': 'restaurant bistrot diner', 'sandwich': 'restaurant bistrot diner', 'grocer': 'epicerie corner', 'butcher': 'epicerie corner', 'fish': 'epicerie corner', 'cheese': 'epicerie corner', 'supermarket': 'epicerie corner', 'cafe': 'cafe', 'bar': 'cafe bar', 'sweets': 'bakery', 'records': 'books librairie boutique'}   # (the rest: of a boutique or a clothes shop)
NAMED = [(r'conserverie|sardin', ('epicerie', 'corner'), 'grocer'), (r'boucherie|charcuterie|triperie', ('epicerie', 'corner'), 'butcher'), (r'fromager', ('epicerie', 'corner'), 'cheese'), (r'poissonnerie', ('epicerie', 'corner'), 'fish'),
         (r'primeur', ('epicerie', 'corner'), 'grocer'), (r'coiffure|coiffeur|barber ?shop|hair salon|onglerie|nail (salon|spa|bar)', ('boutique', 'boutique'), 'hair'), (r'pressing|laverie', ('boutique', 'laundromat'), 'laundry'),
         (r'librairie|bookstore', ('librairie', 'books'), ''), (r'pharmacie|pharmacy', ('pharmacie', 'pharmacy'), ''), (r'fleuriste|florist', ('fleuriste', 'boutique'), 'florist'), (r'opticien|optometr', ('opticien', 'optician'), ''),
         (r'boulangerie|\bbakery', ('boulangerie', 'bakery'), ''), (r'cordonnerie|quincaillerie|\bhardware', ('boutique', 'boutique'), 'hardware')]
SURE_N, SURE_SHARE = 2, 0.7   # a chain's name: what so many of the mapped or surveyed shops of that name are, so are the guessed ones


def kind_fits(trade, kind): return trade in KIND_OF.get(kind, 'boutique mode' + (' fleuriste' if kind == 'florist' else '') + (' laundromat' if kind == 'laundry' else '')).split()


def chain_key(name):
    w = [q for q in re.sub(r'\d+', ' ', fold(name)).replace('-', ' ').split() if q not in pb.GENERIC and q not in ('conserverie', 'paris', 'francisco', 'san')]
    k = ' '.join(w); return k if len(k) >= 5 else ''


@functools.lru_cache(None)
def marquees():
    """the theatres and cinemas whose fronts, with their signs, are modelled (public/landmarks, geo/landmarks)"""
    t = [open(f, encoding='utf8').read() for f in glob.glob(os.path.join(os.path.dirname(PORT), 'public/landmarks/*/*.json')) + glob.glob(os.path.join(PORT, 'geo/landmarks/*venues*.hpp')) + [os.path.join(PORT, 'assets/signs/letters.json')]]
    return sorted({m for q in t for m in re.findall(r'"([^"\\]{3,40})"', q) if re.search(r'theat|cinema|playhouse|roxie|castro$|cin[eé]', m, re.I)})


def kinds(rec, osm, paris, st):
    """the finer kind of each shop, and the trade of a guessed one whose name or chain says better"""
    tags = pb.Grid(12.0); osm = list(osm)
    halls = [p for p in osm if re.search(r'amenity=(cinema|theatre)', p['key'])]   # (a register's second entry for a theatre by the way in: gone)
    rec[:] = [r for r in rec if not (r['trade'] == 'hall-lobby' and r['src'] != 0 and any(math.hypot(p['x'] - r['x'], p['z'] - r['z']) < 60 and chain_key(r['name']) and chain_key(r['name']) in chain_key(p['name']) for p in halls))]
    for p in osm: tags.add(p['x'], p['z'], p)
    for r in rec:
        if r['src'] not in (0, 5) and r.get('seen') and 'code' in r: r['sure'] = True
        if r['src'] == 0:
            key = min(((math.hypot(px - r['x'], pz - r['z']), p['key']) for px, pz, p in tags.near(r['x'], r['z'], 6.0) if pb.similar(r['name'], p['name'])), default=(0, ''))[1]
            r['sure'] = bool(key); k = first(KIND_TAG, key)
            if k == 'theatre' and any(pb.similar(r['name'], m) for m in marquees()): k = ''   # (its marquee is modelled by hand)
            if k: r['kind'] = k
        if r.get('code') and not r.get('kind'): r['kind'] = next((v for rx, v in KIND_BD if re.match(rx, r['code'])), '')
        if r['src'] == 5: r['sure'] = True
        if re.search(r'(?i)conserverie|iloise', r['name']) and r.get('kind') == 'fish': r['kind'] = 'grocer'
    votes = collections.defaultdict(collections.Counter)
    for r in rec:
        if r.get('sure') and r['name'] and r['src'] != 8 and chain_key(r['name']): votes[chain_key(r['name'])][(r['trade'], r.get('kind') or '')] += 1
    for r in rec:
        if r['src'] not in (7, 8) and r['name'] and not r.get('sure'):
            v = votes.get(chain_key(r['name'])); hit = v.most_common(1)[0] if v else None
            if hit and hit[1] >= SURE_N and hit[1] >= SURE_SHARE * sum(v.values()):
                if hit[0][0] != r['trade']: st['trade: as the rest of its chain'] += 1
                r['trade'], r['kind'] = hit[0]
            else:
                n = next(((t, k) for rx, t, k in NAMED if re.search(rx, fold(r['name']))), None)
                if n and n[0][not paris] != r['trade']: st['trade: as its name says'] += 1
                if n: r['trade'], r['kind'] = n[0][not paris], n[1]
        k = r.get('kind') or ''
        if k and kind_fits(r['trade'], k): r['trade'] += '/' + k; st['kind known'] += 1
        elif r['trade'] in ('boutique', 'mode', 'epicerie', 'corner'): st['kind not known'] += 1


def first(table, s):
    for rx, v in table:
        if re.search(rx, s): return v
    return None


def sf_trade(r):
    lic, code, name = r.get('lic_code_descriptions_list') or '', r.get('self_reported_naics_code') or '', fold(r.get('dba_name') or '')
    front = [v for rx, v in LIC if re.search(rx, lic)]
    if not front and NOT_FRONT.search(lic): return None, 'licence not of a front'
    n = next((v for rx, v in NAICS if re.match(rx, code)), None)
    if not front and not (n and r.get('business_corridor')): return None, 'no front known'
    t = next((v for v in front if v), None) or n or 'corner'
    h = first(BY_NAME, name)
    if h and (t in ('diner', 'corner', 'coffee') or t == 'boutique' and h in ('optician', 'gallery', 'books', 'laundromat', 'smoke')): t = h
    return t, ''


# ---------------------------------------------------------------- the file
def read(path):
    d = open(path, 'rb').read(); at = 32
    _, lat, lon, T, n = struct.unpack_from('<IdddI', d, 4); at = 36
    tr = []
    for _ in range(n): tr.append(d[at + 1:at + 1 + d[at]].decode()); at += 1 + d[at]
    m, = struct.unpack_from('<I', d, at); at += 4
    base, out = at + 16 * m, []
    for i in range(m):
        _, _, off, c = struct.unpack_from('<iiII', d, at + 16 * i); q = base + off
        for _ in range(c):
            x, z, t, s, f, l = struct.unpack_from('<iiBBBB', d, q); q += 12
            out.append(dict(x=x / 100, z=z / 100, name=d[q:q + l].decode(), trade=tr[t], src=s, face=f)); q += l
    return (lat, lon, T), out


def write(path, frame, rec):
    trades = sorted({r['trade'] for r in rec}); tid = {t: i for i, t in enumerate(trades)}; T = frame[2]
    tiles, body, table = collections.defaultdict(list), bytearray(), []
    for r in rec: tiles[(math.floor(r['x'] / T), math.floor(r['z'] / T))].append(r)
    for k in sorted(tiles):
        table.append((*k, len(body), len(tiles[k])))
        for r in sorted(tiles[k], key=lambda r: (r['x'], r['z'], r['name'], r['trade'])):
            b = r['name'].encode(); body += struct.pack('<iiBBBB', round(r['x'] * 100), round(r['z'] * 100), tid[r['trade']], r['src'], r['face'], len(b)) + b
    head = bytearray(b'POIS') + struct.pack('<IdddI', 1, *frame, len(trades))
    for t in trades: head += struct.pack('<B', len(t)) + t.encode()
    head += struct.pack('<I', len(table)) + b''.join(struct.pack('<iiII', *t) for t in table)
    with open(path + '.tmp', 'wb') as f: f.write(head + body)
    os.replace(path + '.tmp', path)
    return len(head) + len(body)


def build(city):
    d, idx, built, bbox, local = pb.city_frame(os.path.dirname(PORT), city)
    paris, T = idx['region'] == 'paris', idx['tile']
    frame, base = read(os.path.join(d, 'pois.bin'))
    glyphs, person, st, dist = pb.glyph_set(None), People(), collections.Counter(), collections.defaultdict(list)
    at = collections.defaultdict(list)   # where each name is
    for r in base: at[fold(r['name'])].append((r['x'], r['z']))
    chains = {}
    def chain(k):
        if k not in chains:
            far = []
            for p in at[k]:
                if all(math.dist(p, q) > CHAIN_M for q in far): far.append(p)
            chains[k] = len(far) >= CHAIN_N
        return chains[k]
    trusted = {fold(r['name']) for r in base if r['src'] < 2}   # on the map, or a chain's own list
    spell = Spelling(r['name'] for r in base if r['src'] < 3)
    streets = streets_of(d, idx)
    words = collections.Counter(w for k in {fold(r['name']) for r in base} for w in set(k.split())); person.common = {w for w, n in words.items() if n >= 4}
    inside = lambda x, z: (math.floor(x / T), math.floor(z / T)) in built
    private = lambda n: fold(n) not in trusted and not chain(fold(n)) and person(n)

    # ---- the register's rows
    rows = []   # x, z, name ('' = trade only), trade, face, source, trade sign
    if paris:
        for a in load('bdcom2023.json')['rows']:
            if a['type'] != 'C' or a['sit'] not in ('R', 'A') or (a['cc_niv'] or '0') != '0': st['bdcom: not on a street'] += 1; continue
            t = next(v for rx, v in BD if re.match(rx, a['codact']))
            if not t: st['bdcom: not a shop front'] += 1; continue
            x, z = local(a['lon'], a['lat'])
            if not inside(x, z): st['bdcom: outside the city'] += 1; continue
            raw = a['ens'] or ''
            for _ in range(2): raw = raw.replace('  ', ' ')
            raw = '' if '***' in raw or raw.startswith('(') or 'VACANT' in raw or re.fullmatch(r'[\d\W]*\w?\d*', raw) else re.sub(r'\bMC DONALD', 'MCDONALD', raw)
            name = pb.clean(spell(raw), glyphs) if raw else ''
            if name: at[fold(name)].append((x, z))
            key = street_key(VOIE.get(a['typ_voie'].upper(), a['typ_voie']) + ' ' + a['lib_voie'])
            rows.append([x, z, name or '', t, pb.facing_byte((x, z), key, streets), 5, LABEL.get(a['codact']) or LABEL_BY[t], a['codact']])
    else:
        for a in load('datasf-businesses.json'):
            if a['own']: st["datasf: the owner's own name"] += 1; continue
            ad = a.get('full_business_address') or ''
            t, why = sf_trade(a)
            if not t: st['datasf: ' + why] += 1; continue
            if re.search(r'(?i)\b(apt|unit|ste|suite|fl|rm|bsmt|floor)\b|#', ad): st['datasf: a flat or a suite'] += 1; continue
            x, z = local(*a['location']['coordinates'])
            if not inside(x, z): st['datasf: outside the city'] += 1; continue
            name = pb.clean(re.sub(r'\s*(#|No\.?\s*)\s*\d+\s*$', '', a.get('dba_name') or ''), glyphs) or ''
            if LEGAL_LEFT.search(name): name = ''
            if name and fold(name) in spell.full: name = spell.full[fold(name)]
            key = street_key(re.sub(r'^\s*\d+\w*\s+', '', ad))
            rows.append([x, z, name, t, pb.facing_byte((x, z), key, streets), 6, LABEL_SF[t], ''])
    # ---- the base, cleaned
    rec = []
    for r in base:
        if r['src'] >= 3 and r['trade'] == 'office': st['base: office of one source, not a street front'] += 1; continue
        if r['src'] >= 2 and r['trade'] != 'hall-lobby' and private(r['name']): st["base: a person's name"] += 1; continue
        rec.append(dict(r, seen=False))
    grid = pb.Grid(30.0)
    for i, r in enumerate(rec): grid.add(r['x'], r['z'], i)

    near = pb.Grid(30.0)
    for r in rows: near.add(r[0], r[1], 0)
    seen, left = pb.Grid(30.0), []
    for r in rows:
        x, z, name, t, face, src, label, code = r
        if name and private(name):
            st["register: a person's name, its trade kept"] += 1; name = r[2] = ''
        if name:
            hit = min(((math.hypot(px - x, pz - z), i) for px, pz, i in grid.near(x, z, MATCH_M) if not rec[i]['seen'] and pb.similar(name, rec[i]['name'])), default=None)
            if hit:
                b = rec[hit[1]]; b['seen'] = True; b['code'] = code; st['register: known already'] += 1; dist[b['src']].append(hit[0])
                if b['face'] == 255: b['face'] = face
                if b['src'] >= 2: b['x'], b['z'] = x, z; b['trade'] = t if paris else b['trade']   # (the survey stood there; an Overture point is a guess)
                seen.add(x, z, name); continue
            if any(pb.similar(name, n) for _, _, n in seen.near(x, z, 25.0)): st['register: twice'] += 1; continue
        left.append(r)
    for x, z, name, t, face, src, label, code in left:
        old = [i for px, pz, i in grid.near(x, z, RENAMED_M) if not rec[i]['seen'] and rec[i]['src'] < 3 and rec[i]['trade'] == t]
        if old: rec[old[0]]['seen'] = True; rec[old[0]]['code'] = code; st['register: renamed since'] += 1; continue
        if name: seen.add(x, z, name)
        rec.append(dict(x=x, z=z, name=name or label, trade=t, src=src if name else 8, face=face, seen=True, code=code)); st['register: new' + ('' if name else ', trade only')] += 1
    if paris:
        n = len(rec); rec = [r for r in rec if r['src'] not in (3, 4) or r['seen'] or not any(True for _ in near.near(r['x'], r['z'], SURVEYED_M))]
        st['base: one source, and the survey did not find it'] = n - len(rec)
    else:
        shut = {}
        for a in load('datasf-vacancy.json'):   # the last filing of an address says; an occupied one the same year wins
            if a.get('vacant') and a.get('longitude'):
                k = fold(a.get('linaddress') or a.get('parcelsitusaddress') or ''); v = (a['taxyear'], a['vacant'] == 'NO')
                if k and v > shut.get(k, (('', False),))[0]: shut[k] = (v, a)
        for k, ((_, taken), a) in sorted(shut.items()):
            x, z = local(float(a['longitude']), float(a['latitude']))
            if taken or not inside(x, z): continue
            rec.append(dict(x=x, z=z, name='', trade='closed', src=7, face=pb.facing_byte((x, z), street_key(re.sub(r'^\s*\d+\w*\s+', '', k)), streets))); st['vacancy filings: closed'] += 1

    main = os.path.realpath(os.path.join(d, '..', '..', '..'))   # (the checkout with the OSM extracts; the tiles are linked from it)
    kinds(rec, pb.read_osm(pb.osm_export(main, city, bbox), local)[0], paris, st)
    os.makedirs(OUT, exist_ok=True)
    size = write(os.path.join(OUT, city + '.bin'), frame, rec)
    print(f'{city}: {len(base)} -> {len(rec)} places, {size} bytes, by source', dict(sorted(collections.Counter(r['src'] for r in rec).items())), 'with a side', sum(r['face'] != 255 for r in rec))
    for k, v in sorted(st.items()): print(f'  {v:6d}  {k}')
    for s, v in sorted(dist.items()): v.sort(); print(f'  register to source {s}: {len(v)} matches, median {v[len(v) // 2]:.1f} m, 90 % {v[len(v) * 9 // 10]:.1f} m')
    mix = collections.Counter(r['trade'] for r in rec if r['src'] in (0, 5, 6, 8)); print('  trades', dict(mix.most_common()))
    return rec


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('cities', nargs='*', default=['paris-centre', 'san-francisco'])
    ap.add_argument('--fetch', action='store_true'); ap.add_argument('--sample', type=int, default=0, help='print this many random register names')
    a = ap.parse_args(); os.makedirs(RAW, exist_ok=True)
    for name, f in (('insee-rare.json', fetch_given), ('datasf-owners.json', fetch_sf), ('bdcom2023.json', fetch_bdcom)):
        if a.fetch or not os.path.exists(os.path.join(RAW, name)): f()
    for c in a.cities:
        rec = build(c); random.seed(7)
        for s in ((5, 6), (3, 4)) if a.sample else ():
            v = [r for r in rec if r['src'] in s and r['name']]
            print('  sample', s, '; '.join(f"{r['name']} ({r['trade']})" for r in random.sample(v, min(len(v), a.sample))))


if __name__ == '__main__': main()
