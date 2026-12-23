#!/usr/bin/env python3
"""sign-scripts.py — the second line on shop signs in Chinese, Japanese, Korean, Thai, Arabic, Hebrew, Hindi, Tamil and Vietnamese. Two sources, in this order: what the place is called on the map (OpenStreetMap
name:zh, name:ja …, or the part of its name in that script), and WORDS, a short list of plain trade words chosen by what the map says it cooks. Nothing else is ever written.
  python3 tools/sign-scripts.py PARIS.geojsonl SF.geojsonl     (osmium export of the shops and eating places)
-> assets/signs/scripts.png  one page: signed distance, 0.5 the edge; a cell a character for Chinese, Japanese, Korean; a strip a phrase for the scripts whose letters join or stack (shaped by raqm/HarfBuzz here,
   so that the game needs no shaping and ships no font)     -> assets/signs/scripts.json  {cities: {id: [[x cm, z cm of the place in assets/poi, line, real?], …]}, lines: [[lang, text, width/height, [u v u v x0 x1 …] …]]}
Fonts: Noto (SIL OFL), build/live/fonts, not shipped."""
import collections, hashlib, json, math, os, re, struct, sys, unicodedata
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F = f'{P}/build/live/fonts'
CELL, UP, PAD, WIDE = 56, 4, 5, 2048        # a character's height on the page, how much finer it is drawn first, the rim of the distance, the page's width
NEAR = 70                                    # m between the map's place and the shop list's
SHARE = 0.6                                  # of the places without a name of their own in the script: how many get a trade word
FONT = {'zh': ('notoserifsc', 900), 'zhs': ('notosanssc', 800), 'ja': ('notosansjp', 800), 'ko': ('notosanskr', 800), 'th': ('notosansthai', 700), 'ar': ('notonaskharabic', 700), 'he': ('notosanshebrew', 800), 'hi': ('notosansdevanagari', 700), 'ta': ('notosanstamil', 700), 'vi': ('notosans', 700)}
RUN = {'zh': r'[\u3400-\u9fff\u3007]', 'ja': r'[\u3040-\u30ff\u3400-\u9fff\u30fc]', 'ko': r'[\uac00-\ud7af]', 'th': r'[\u0e00-\u0e7f]', 'ar': r'[\u0600-\u06ff]', 'he': r'[\u0590-\u05ff]', 'hi': r'[\u0900-\u097f]', 'ta': r'[\u0b80-\u0bff]'}
# plain trade words, each a common shop word of its language (meaning beside it)
WORDS = {
  'chinese': [('zh', '餐館'), ('zh', '飯店'), ('zh', '酒家')],                                     # restaurant, eating house, restaurant
  'noodle': [('zh', '麵館')], 'dumpling': [('zh', '餃子館')], 'fondue': [('zh', '火鍋')], 'cantonese': [('zh', '粵菜')], 'sichuan': [('zh', '川菜')],   # noodle house, dumpling house, hot pot, Cantonese, Sichuan cooking
  'bubble_tea': [('zh', '奶茶'), ('zh', '茶')],                                                    # milk tea, tea
  'japanese': [('ja', '日本料理'), ('ja', '和食')], 'sushi': [('ja', '寿司')], 'ramen': [('ja', 'ラーメン')], 'udon': [('ja', 'うどん')], 'izakaya': [('ja', '居酒屋')],
  'korean': [('ko', '한식'), ('ko', '식당')], 'barbecue_korean': [('ko', '불고기')],                  # Korean food, eating house, grilled beef
  'thai': [('th', 'อาหารไทย')],                                                                    # Thai food
  'vietnamese': [('vi', 'Phở'), ('vi', 'Quán ăn'), ('vi', 'Phở · Bún · Cơm')], 'pho': [('vi', 'Phở')], 'banh_mi': [('vi', 'Bánh mì')],     # noodle soup, eating house, soup noodles rice, sandwich
  'lebanese': [('ar', 'مطعم لبناني')], 'arab': [('ar', 'مطعم')], 'moroccan': [('ar', 'مطعم مغربي')], 'tunisian': [('ar', 'مطعم تونسي')], 'syrian': [('ar', 'مطعم سوري')],   # Lebanese … restaurant
  'halal': [('ar', 'حلال')], 'kosher': [('he', 'כשר')], 'halal_butcher': [('ar', 'ملحمة حلال')],    # halal, kosher, halal butcher
  'indian': [('hi', 'भारतीय भोजन'), ('hi', 'भोजनालय')], 'tamil': [('ta', 'உணவகம்')], 'sri_lankan': [('ta', 'உணவகம்')]}   # Indian food, eating house, restaurant
ASIA = {'chinese', 'noodle', 'noodles', 'dumpling', 'dumplings', 'cantonese', 'sichuan', 'bubble_tea', 'fondue', 'asian', 'vietnamese', 'japanese', 'sushi', 'ramen', 'udon', 'korean', 'thai', 'taiwanese', 'dim_sum', 'hotpot', 'hot_pot'}
QUARTERS = {'san-francisco': [(37.7955, -122.4070, 420), (37.7826, -122.4650, 900), (37.7638, -122.4750, 1100), (37.7535, -122.4900, 1500), (37.7424, -122.4850, 1200), (37.7853, -122.4297, 260), (37.7240, -122.4350, 900)],     # Chinatown, Clement, Irving, Noriega, Taraval, Japantown, the outer Mission
            'paris-centre': [(48.8235, 2.3640, 750), (48.8718, 2.3785, 420), (48.8650, 2.3570, 260), (48.8672, 2.3355, 330), (48.8722, 2.3550, 380), (48.8835, 2.3590, 420), (48.8850, 2.3510, 420)]}       # Ivry and Choisy, Belleville, Arts et Métiers, Sainte-Anne, Faubourg Saint-Denis, la Chapelle, Goutte d'Or
# shops of the Chinese quarters that the map does not name in Chinese: a trade word where the Latin name itself reads as Chinese (traditional characters, as they stand there)
TRADE_ZH = {'chinese': ['酒家', '餐廳', '餐館'], 'asian': ['餐館'], 'diner': ['餐廳', '小食'], 'restaurant': ['餐館', '酒家'], 'corner': ['雜貨', '海味', '參茸海味'], 'epicerie': ['雜貨', '食品'], 'bakery': ['餅家'], 'patisserie': ['餅家'], 'pharmacy': ['藥房'], 'pharmacie': ['藥房'], 'boutique': ['禮品', '百貨'], 'gallery': ['藝術'],
  'books': ['書局'], 'laundromat': ['洗衣'], 'coffee': ['茶餐廳', '咖啡'], 'cafe': ['咖啡'], 'florist': ['花店'], 'fleuriste': ['花店'], 'mode': ['時裝'], 'optician': ['眼鏡'], 'liquor': ['酒莊'], 'salon-the': ['茶莊'], 'boutique/jewels': ['珠寶'], 'boutique/hair': ['髮型屋'], 'boutique/clothes': ['時裝'], 'boutique/gifts': ['禮品', '工藝品'], 'boutique/florist': ['花店'], 'corner/grocer': ['雜貨', '蔬果', '海味']}   # restaurant, dining hall, eating house, snacks, groceries, dried seafood, ginseng and dried seafood, foods, cakes, chemist, gifts, general goods, art, books, washing, tea-restaurant, coffee, flowers, clothes, glasses, wine, tea
READS_ZH = re.compile(r"\\b(china|chinese|chinatown|golden|dragon|jade|lucky|hong|kong|canton\\w*|lee|li|wong|wang|wing|wah|fat|lai|sun|fung|yee|ming|tai|shing|cheng|chan|chang|chow|chin|chung|dim|sum|ginseng|herbs?|oriental|orient\\w*|asian?|pearl|bamboo|phoenix|lotus|panda|peking|beijing|shanghai|taiwan|wo|ho|hing|hang|kee|sang|yuen|yin|fong|kwong|man|mow|kwan|lung|tung|ping|king|great wall|new hop|hop|sing|tong|tang|chen|yi|wei|loi|went|sam|ying|mei|hua|fook|fu|tsing|trading|import\\w*|gem|empress|imperial|pagoda|wok|noodle\\w*|dumpling\\w*|tea house|teas|co)\\b".replace('\\\\', '\\'), re.I)
MIXED = 0.4                                  # of the other shops in Chinatown itself
CHAIN = re.compile(r'7-eleven|walgreens|cvs|starbucks|city lights|at&t|t-mobile|subway|whole|trader|ups|fedex|hotel|gallery|italian|pizza|saint|church|cafe|bank', re.I)
ZH_QUARTERS = {'san-francisco': [(0, .9), (1, .6), (2, .6), (3, .6), (4, .5)], 'paris-centre': [(0, .75), (1, .5)]}   # (which of QUARTERS, what share)
def norm(s): s = unicodedata.normalize('NFKD', s.lower()); return re.sub(r'[^a-z0-9]', '', ''.join(c for c in s if not unicodedata.combining(c)))
def chance(*k): return int(hashlib.md5('|'.join(map(str, k)).encode()).hexdigest()[:8], 16) / 2**32
def shops(f):
    d = open(f, 'rb').read(); at = 8; la, lo, tile = struct.unpack_from('<ddd', d, at); at += 24; n, = struct.unpack_from('<I', d, at); at += 4; T = []
    for _ in range(n): k = d[at]; T.append(d[at + 1:at + 1 + k].decode()); at += 1 + k
    n, = struct.unpack_from('<I', d, at); at += 4; rows = [struct.unpack_from('<iiII', d, at + 16 * i) for i in range(n)]; base = at + 16 * n; out = []
    for _, _, off, m in rows:
        at = base + off
        for _ in range(m): x, z, t, s, fa, k = struct.unpack_from('<iiBBBB', d, at); at += 12; out.append((x, z, T[t], d[at:at + k].decode('utf8', 'replace'))); at += k
    return la, lo, out
def places(f):
    for l in open(f):
        try: o = json.loads(l.strip().lstrip('\x1e'))
        except ValueError: continue
        q, g = o['properties'], o['geometry']['coordinates']
        while isinstance(g[0], list): g = g[0]
        if q.get('name') and ('shop' in q or q.get('amenity') in ('restaurant', 'cafe', 'fast_food', 'bar', 'pharmacy', 'ice_cream', 'pub')): yield q, g[0], g[1]
def tidy(t): return re.sub(r'\s+', ' ', re.sub(r'[()（）\[\]【】]', ' ', t)).strip()
def own(q, city, inq):       # the place's own name in the script it goes with
    cu = set(re.split(r'[;,]\s*', q.get('cuisine', '').lower())); n = q['name']; west = not (cu & ASIA)
    for lang in ('ko', 'ja', 'zh', 'ar', 'th', 'he', 'hi', 'ta'):
        m = re.findall(f'{RUN[lang]}[{RUN[lang][1:-1]} ·・]*', n)
        if m and (lang != 'ja' or re.search(r'[\u3040-\u30ff]', n) or 'japanese' in cu or 'ramen' in cu): return lang, tidy(' '.join(m)), 2
    for lang in ('zh', 'ja', 'ko', 'ar', 'th', 'he', 'hi', 'ta'):
        ks = [k for k in ('name:' + lang, 'name:zh-Hant' if lang == 'zh' else '', 'name:zh-Hans' if lang == 'zh' else '') if q.get(k)]
        if not ks: continue
        if lang in ('zh', 'ja', 'ko') and west and not inq and not (lang == 'ja' and re.search('japon|japan', n.lower())): continue      # (a café's name put into Chinese for travellers is not on its sign)
        if lang == 'ja' and not (cu & {'japanese', 'sushi', 'ramen', 'udon'} or (inq and west)): continue
        t = tidy(q[ks[0]]); t = re.split(r'\s*[;/]\s*', t)[0]
        if re.search(RUN[lang], t): return lang, t, 2
def word(q):
    cu = re.split(r'[;,]\s*', q.get('cuisine', '').lower()); s = q.get('shop', '')
    if s == 'butcher' and q.get('diet:halal') in ('yes', 'only') or s == 'butcher' and 'halal' in q['name'].lower(): cu = ['halal_butcher']
    elif q.get('diet:kosher') in ('yes', 'only') or 'jewish' in cu or 'kosher' in cu: cu = ['kosher']
    elif s: return None
    for a, b in (('hotpot', 'fondue'), ('hot_pot', 'fondue'), ('noodles', 'noodle'), ('dumplings', 'dumpling')): cu = [b if c == a else c for c in cu]
    if 'noodle' in cu and not ('chinese' in cu): cu = [c for c in cu if c != 'noodle']
    if 'fondue' in cu and 'chinese' not in cu: cu = [c for c in cu if c != 'fondue']
    if 'korean' in cu and ('barbecue' in cu or 'bbq' in cu): cu = ['barbecue_korean']
    hit = [c for c in cu if c in WORDS]; special = [c for c in hit if c not in ('chinese', 'japanese', 'vietnamese', 'arab')]; hit = special or hit
    if not hit: return ('ar', 'حلال', 1) if q.get('diet:halal') in ('yes', 'only') and chance(q['name'], 'h') < .5 else None
    if chance(q['name'], 'w') > (0.95 if hit[0] in ('kosher', 'halal_butcher') else SHARE): return None
    W = WORDS[hit[0]]; return (*W[int(chance(q['name'], 'k') * len(W))], 1)

def edge(im):                # signed distance in page points, from a picture drawn UP times finer: grown and shrunk step by step (a square and a cross in turn: an octagon), the steps summed
    n = PAD * UP // 2; w, h = im.size; W, H_ = w // UP, h // UP
    def step(a, k, grow):
        pick = ImageChops.lighter if grow else ImageChops.darker
        if k % 2: return a.filter(ImageFilter.MaxFilter(3) if grow else ImageFilter.MinFilter(3)).filter(ImageFilter.MaxFilter(3) if grow else ImageFilter.MinFilter(3))
        b = a
        for dx, dy in ((2, 0), (-2, 0), (0, 2), (0, -2), (1, 1), (-1, 1), (1, -1), (-1, -1)): b = pick(b, ImageChops.offset(a, dx, dy))
        return b
    layers = []; a = im
    for k in range(n): layers.append(a); a = step(a, k, True)
    a = im
    for k in range(n): a = step(a, k, False); layers.append(a)
    small = [l.reduce(UP).tobytes() for l in layers]; return Image.frombytes('L', (W, H_), bytes(sum(c) // len(small) for c in zip(*small)))
_f = {}
def font(lang):
    if lang not in _f: d, w = FONT[lang]; f = ImageFont.truetype(f'{F}/{d}/f.ttf', CELL * UP * 0.80, layout_engine=ImageFont.Layout.RAQM); ax = f.get_variation_axes(); f.set_variation_by_axes([w if b'eight' in (a['name'] if isinstance(a['name'], bytes) else a['name'].encode()) else a['default'] for a in ax]); _f[lang] = f
    return _f[lang]
def drawn(lang, t):          # (picture, its ink's width in heights of a line)
    f = font(lang); rtl = lang in ('ar', 'he'); x0, y0, x1, y1 = f.getbbox(t, direction='rtl' if rtl else 'ltr', anchor='ls'); m = PAD * UP; w, h = x1 - x0 + 2 * m, y1 - y0 + 2 * m; w += -w % UP; h += -h % UP
    im = Image.new('L', (w, h), 0); ImageDraw.Draw(im).text((m - x0, m - y0), t, 255, font=f, direction='rtl' if rtl else 'ltr', anchor='ls'); return edge(im), y0 / UP, y1 / UP
def main():
    lines, cities, stats = {}, {}, collections.Counter(); listing = []
    for city, geo in (('paris-centre', sys.argv[1]), ('san-francisco', sys.argv[2])):
        la, lo, S = shops(f'{P}/assets/poi/{city}.bin'); grid = collections.defaultdict(list); kx, kz = 111320 * math.cos(math.radians(la)), 111195
        for s in S: grid[s[0] // 10000, s[1] // 10000].append(s)
        got = {}
        for q, x, y in places(geo):
            X, Z = (x - lo) * kx * 100, (y - la) * kz * 100; inq = any(math.hypot((x - b) * kx, (y - a) * kz) < r for a, b, r in QUARTERS[city]); t = own(q, city, inq) or word(q)
            if not t: continue
            stats[city, 'map' if t[2] == 2 else 'word', t[0]] += 1; a = norm(q['name']); c = []
            for i in (-1, 0, 1):
                for j in (-1, 0, 1):
                    for s in grid[int(X // 10000) + i, int(Z // 10000) + j]:
                        b = norm(s[3]); d = math.hypot(s[0] - X, s[1] - Z) / 100
                        if d < NEAR and (a == b or len(a) > 4 < len(b) and (a in b or b in a) or not a and d < 6 and not b): c.append((d, s))
            if not c: stats[city, 'not in the shop list', ''] += 1; continue
            s = min(c)[1]; k = (s[0], s[1]); lang = 'zhs' if t[0] == 'zh' and chance(q['name'], 's') < .45 else t[0]
            if k in got and got[k][1] >= t[2]: continue
            got[k] = ((lang, t[1]), t[2]); listing.append((city, q['name'], *t))
        for sx, sz, trade, name in S:       # (after the map's: only who has no line yet)
            if (sx, sz) in got or trade not in TRADE_ZH and trade.split('/')[0] not in TRADE_ZH: continue
            reads = bool(name and READS_ZH.search(name))
            x, y = sx / 100 / kx + lo, la + sz / 100 / kz
            for qi, share in ZH_QUARTERS[city]:
                a, b, r = QUARTERS[city][qi]
                if math.hypot((x - b) * kx, (y - a) * kz) < r and chance(name, sx, sz, 'zh') < (share if reads else MIXED if qi == 0 and (trade.split('/')[0] in ('corner', 'bakery', 'pharmacy') or trade in ('boutique/gifts', 'boutique/jewels', 'boutique/hair', 'boutique/florist')) and not CHAIN.search(name) else 0): W = TRADE_ZH.get(trade) or TRADE_ZH[trade.split('/')[0]]; t = W[int(chance(name, sx, 'tw') * len(W))]; got[sx, sz] = (('zh', t), 1); listing.append((city, name, 'zh', t, 1)); stats[city, 'by its Latin name', 'zh'] += 1; break
        cities[city] = [[*k, lines.setdefault(v[0], len(lines)), v[1]] for k, v in sorted(got.items())]
    # the page: single characters, then strips; rows by height
    pics, need = {}, {}
    for (lang, t) in lines: need[lang, t] = [(lang, c) for c in t if c != ' '] if lang in ('zh', 'zhs', 'ja', 'ko') else [(lang, t)]
    for v in need.values():
        for k in v:
            if k not in pics: pics[k] = drawn(*k)
    page = Image.new('L', (WIDE, 8192)); x = y = row = 0; at = {}
    for k in sorted(pics, key=lambda k: -pics[k][0].size[1]):
        a = pics[k][0]; w, h = a.size
        if w > WIDE: print('too long', k); continue
        if x + w > WIDE: x = 0; y += row; row = 0
        page.paste(a, (x, y)); at[k] = (x, y, w, h); x += w; row = max(row, h)
    H = y + row; H += -H % 4; page.crop((0, 0, WIDE, H)).save(f'{P}/assets/signs/scripts.png', optimize=True); out = []
    for (lang, t), i in lines.items():      # quads: page x y w h, then where it stands: left, bottom (up), in heights of the line; the whole's width
        q, cx, em = [], 0.0, CELL * .80
        for c in (t if lang in ('zh', 'zhs', 'ja', 'ko') else [t]):
            if c == ' ': cx += .35; continue
            X, Y, w, h = at[lang, c]; _, y0, y1 = pics[lang, c]; iw = (w - 2 * PAD) / em; full = 1.0 if lang in ('zh', 'zhs', 'ja', 'ko') and c not in '·・' else iw; left = cx + (full - iw) / 2 - PAD / em; q += [X, Y, w, h, round(left, 3), round((-y1 - PAD) / em, 3)]; cx += full + (.04 if len(t) > 1 else 0)
        out.append([lang, t, round(cx - .04, 3), q])
    json.dump({'page': [WIDE, H], 'em': round(CELL * .80, 2), 'pad': PAD, 'cities': cities, 'lines': out}, open(f'{P}/assets/signs/scripts.json', 'w'), ensure_ascii=False, separators=(',', ':'))
    print('page', WIDE, H, os.path.getsize(f'{P}/assets/signs/scripts.png') // 1024, 'KB;', len(lines), 'lines;', {c: (len(v), sum(e[3] == 2 for e in v)) for c, v in cities.items()}); print(*(f'{k}: {v}' for k, v in sorted(stats.items())), sep='\n'); open(f'{P}/build/live/fonts/list.txt', 'w').write('\n'.join('\t'.join(map(str, l)) for l in listing))
main()
