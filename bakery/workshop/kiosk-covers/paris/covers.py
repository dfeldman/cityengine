# makes ../public/affiches/kiosk.webp (2560x3060) and kiosk-lo.webp (880x1056) from out/*.png: 10 x 9 cells, the numbers in geo/kiosk_racks.hpp. python3 -I covers.py
import os, random, colorsys
from PIL import Image, ImageDraw, ImageFont, ImageStat, ImageEnhance
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.realpath(H + '/../../..'); F = P + '/build/poi-src/fonts/'; W, HH = 256, 340; S = 2
def font(n, s): return ImageFont.truetype(f'{F}{n}/{n}.ttf', int(s))
# id | title | font | big line | small lines (/)     invented titles, all of them
T = '''hebdo1|La Semaine Claire|abrilfatface|Elle change l’hôpital|Logement : ce qui bouge/Notre enquête
hebdo2|Regards Neufs|oswald|Énergie : le grand tournant|Éolien, solaire, réseau/12 pages spéciales
hebdo3|Le Septième Jour|playfairdisplay|« J’ai tout recommencé »|Rencontre avec un maire/Retraites : le point
hebdo4|Paris Quartiers|bebasneue|Vivre sous les toits|Loyers rue par rue/Nos 30 adresses
hebdo5|La Semaine Claire|abrilfatface|École : la rentrée idéale|Cantines : le test/Jeux d’hiver
hebdo6|Regards Neufs|oswald|La ville à pied|Trottoirs, places, parcs/Le retour des bancs
mode1|Allure Douce|cormorantgaramond|Le grand manteau|80 idées pour l’hiver/Le camel en vedette
mode2|Mailles & Lainages|playfairdisplay|Osez le rouge|24 modèles à tricoter/Le col roulé
mode3|Monsieur Demain|josefinsans|Le costume se détend|Lunettes : le guide/Bien nouer sa cravate
mode4|Allure Douce|cormorantgaramond|Le style n’a pas d’âge|Cheveux courts/Vert sapin
mode5|Belle Averse|poiretone|Vive la pluie !|Cirés, bottes, chapeaux/Nos coups de cœur
mode6|Cuir & Soie|cormorantgaramond|Beaux objets|Le sac d’une vie/Entretenir le cuir
auto1|Pleins Phares|righteous|Coupés : le match|6 routes de montagne/Occasions sûres
auto2|Ma Petite Auto|poppins|Électrique : le vrai coût|Autonomie en hiver/Où recharger
auto3|Chromes d’Antan|lobster|La reine des nationales|Restaurer sa sellerie/Cote complète
auto4|Tout Chemin|alfaslabone|Dans la boue !|8 modèles à l’essai/Pneus : lesquels ?
auto5|Deux Roues Libres|oswald|L’art du virage|Casques : 12 tests/Balade en Ardèche
velo1|Le Grand Braquet|alfaslabone|Grimper sans souffrir|Plan sur 8 semaines/Les cols mythiques
velo2|Roue Libre|righteous|L’été en peloton|Bien rouler en groupe/20 maillots
velo3|Sacoches|lobster|La Loire à vélo|10 itinéraires/Freins : le guide
velo4|Tout Sentier|bebasneue|Prenez l’air !|Sauter sans tomber/Le Vercors
cuis1|À Table Chez Nous|lobster|La vraie tarte Tatin|50 recettes d’automne/Pâte maison
cuis2|Soupes & Bouillons|playfairdisplay|Réchauffez-vous|30 soupes à 2 €/Le bon pain
cuis3|Dimanche Midi|pacifico|Le poulet rôti parfait|Pommes de terre fondantes/Menus de fête
cuis4|Le Goûter|pacifico|Tout chocolat|25 gâteaux faciles/Glaçages brillants
cuis5|Vert Cuisine|poppins|Légumes grillés|Prêt en 20 minutes/De saison
cuis6|Terroirs de France|cinzel|60 fromages|Quel vin avec quoi ?/En Auvergne
voy1|Horizons Bleus|josefinsans|Îles grecques|Hors saison/Petits hôtels
voy2|Escales|poiretone|Lagons secrets|Où partir en janvier/12 cabanes
voy3|Grand Départ|bebasneue|Les nuits du désert|À dos de dromadaire/Nos cartes
voy4|Bout du Monde|abrilfatface|Bretagne sauvage|Le sentier des phares/Crêpes et cidre
voy5|Altitudes|oswald|La neige en silence|Raquettes : 15 balades/Refuges
voy6|Carnets d’Asie|playfairdisplay|Ruelles sous la pluie|Manger dans la rue/Trains de nuit
jard1|Mon Coin de Terre|lobster|Lavandes et rosiers|Tailler en mars/Sol sec
jard2|Le Potager Heureux|pacifico|Des tomates sans soucis|Semis : le calendrier/Purins
jard3|Fleurs & Saisons|cormorantgaramond|Dahlias géants|Bien les hiverner/Bouquets
jard4|Sous la Serre|josefinsans|La jungle chez soi|Bouturer/Arroser moins
sci1|Cosmos Curieux|righteous|Naissance d’une galaxie|Ciel du mois/Trous noirs
sci2|Neurones|poppins|Où loge la mémoire ?|Mieux dormir/Le rêve
sci3|Savoir Pourquoi|bebasneue|Dinosaures : la fin|Un site unique/Fossiles
sci4|Cosmos Curieux|righteous|Mars, prochain arrêt|Six mois de voyage/L’eau
sci5|Planète Vive|alfaslabone|Quand la terre gronde|40 volcans suivis/Séismes
hist1|Les Temps Passés|cinzel|Au temps des tournois|La vie au château/L’armure
hist2|Les Temps Passés|cinzel|L’or des pharaons|Dans le tombeau/Le Nil
hist3|Voiles d’Autrefois|playfairdisplay|Tempête sur la flotte|Corsaires/Cartes
hist4|Pierres Antiques|cormorantgaramond|Les maîtres de l’eau|Aqueducs de Gaule/Lyon romaine
hist5|Mémoire Vapeur|limelight|Paris, 1900|La vie du rail/Photos inédites
deco1|Chez Soi Demain|josefinsans|Le vert s’installe|Canapés : 40 idées/Plantes
deco2|Maisons d’Ici|playfairdisplay|Cuisines de campagne|Oser le bleu/Vieux cuivres
deco3|Petits Espaces|poppins|Dormir sous les combles|18 m² bien pensés/Lin
deco4|Bois & Lumière|oswald|Construire en bois|Prix au m²/Grandes baies
enf1|Pomme de Pin|pacifico|Une histoire à lire|Des jeux/Un bricolage
enf2|Zou !|alfaslabone|Le chat de l’espace|Un poster/Des autocollants
enf3|Tambour|caveatbrush|Huit bras, un orchestre|Coloriages/Comptines
bd1|Encre Noire|permanentmarker|La ruelle aux ombres|Épisode 7/48 planches
bd2|Cases d’Aventure|bebasneue|Le temple oublié|Récit complet/Tome 3
bd3|Boulon !|alfaslabone|Le géant gentil|Épisode 12/Concours
bd4|Vent d’Acier|permanentmarker|La falaise|Chapitre 21/Série originale
sport1|Mêlée Ouverte|oswald|Sous la pluie, ils passent|Le bilan/Calendrier
sport2|Plein But|alfaslabone|Le tir parfait|Mercato/Les jeunes
sport3|Balle de Match|righteous|La terre lui sourit|Mieux servir/Raquettes
mus1|Tempo Bleu|limelight|Le grave et le doux|Clubs de Paris/30 disques
mus2|Six Cordes|permanentmarker|Rouge, forte, électrique|Tablatures/Amplis
nat1|Bêtes Libres|oswald|Le loup nous regarde|Sur sa piste/Affût
nat2|Plumes|cormorantgaramond|L’éclair bleu|Nichoirs/Chants
nat3|Ronron|pacifico|Pourquoi dort-il tant ?|Bien le nourrir/Jeux
nat4|Truffe & Compagnie|lobster|À la plage !|Éduquer sans crier/Races
mer1|Grand Largue|josefinsans|Du vent dans les voiles|Nœuds utiles/Mouillages
photo1|Lumière Lente|poiretone|Le silence en noir et blanc|Portfolio/Trépieds
rail1|Voie Unique|bebasneue|Le train des viaducs|Lignes à sauver/Modélisme
sante1|Bon Pied|poppins|Bouger dès le matin|10 étirements/Dos
sante2|Santé Simple|josefinsans|L’hiver sans rhume|Citron, miel, thym/Sommeil'''.split('\n')
PRICE = ['2,90 €', '3,50 €', '4,20 €', '4,90 €', '5,50 €', '5,95 €', '6,90 €', '7,50 €']; NP = ['1,60 €', '2,20 €', '2,80 €', '3,20 €']
def fit(d, t, n, most, cap):   # the largest size at which t is at most `most` wide
    s = cap
    while s > 9 and d.textlength(t, font=font(n, s)) > most: s *= .94
    return font(n, s)
def barcode(d, r, x, y, w, h):
    d.rectangle((x, y, x + w, y + h), fill='white'); q = x + 4
    while q < x + w - 5: b = r.choice((1, 1, 2, 3)); d.rectangle((q, y + 3, q + b - 1, y + h - 9), fill=(15, 15, 15)); q += b + r.choice((1, 2, 2, 3))
    d.text((x + 5, y + h - 9), ' '.join(str(r.randrange(10)) for _ in range(9)), font=font('poppins', 7), fill=(20, 20, 20))
def crop(im, w, h, top=.35):
    k = max(w / im.width, h / im.height); im = im.resize((round(im.width * k + .5), round(im.height * k + .5)), Image.LANCZOS); x = (im.width - w) // 2; y = int((im.height - h) * top); return im.crop((x, y, x + w, y + h))
def lum(im): m = ImageStat.Stat(im).mean; return .3 * m[0] + .59 * m[1] + .11 * m[2]
def accent(im, r):
    best = max((im.resize((12, 16)).getpixel((x, y)) for x in range(12) for y in range(16)), key=lambda c: (max(c) - min(c)) * (.4 + max(c) / 255)); h, s, v = colorsys.rgb_to_hsv(*[q / 255 for q in best])
    if s < .25: h, s = r.choice((.0, .58, .12, .95)), .8
    return h, s
def magazine(row):
    i, title, fn, big, small = row.split('|'); r = random.Random(i); w, h = W * S, HH * S; im = crop(Image.open(f'{H}/out/{i}.png').convert('RGB'), w, h); hue, sat = accent(im, r); m = 20; low = small.split('/'); vivid = tuple(int(q * 255) for q in colorsys.hsv_to_rgb(hue, min(1, sat + .25), .86)); d = ImageDraw.Draw(im)
    style = r.choice(('plain', 'plain', 'band', 'band', 'box')) if fn not in ('cormorantgaramond', 'poiretone') else 'plain'
    t = title.upper() if fn in ('oswald', 'josefinsans', 'bebasneue', 'cinzel', 'poiretone') else title; words = t.split(' '); lines = [t] if len(t) < 12 else [' '.join(words[:len(words) // 2 + (len(words) % 2 and len(words[0]) < 5)]), ' '.join(words[len(words) // 2 + (len(words) % 2 and len(words[0]) < 5):])]; lines = [l for l in lines if l]
    fs = [fit(d, l, fn, w - 2 * m, 150 if len(lines) == 1 else 108) for l in lines]; tall = sum(f.size * 1.04 for f in fs) + 34
    top = lum(im.crop((0, 0, w, int(tall)))); ink = (255, 255, 255) if top < 150 else (tuple(int(q * .55) for q in vivid) if r.random() < .6 else (22, 22, 26))
    if style == 'band': d.rectangle((0, 0, w, tall + 8), fill=vivid); ink = (255, 255, 255) if lum(Image.new('RGB', (1, 1), vivid)) < 165 else (20, 20, 24)
    elif style == 'plain':   # a soft shade under the title, so that it reads on any picture
        g = Image.new('L', (1, h), 0); [g.putpixel((0, y), int(max(0, 1 - y / (tall * 1.5)) * 120)) for y in range(h)]; im.paste(Image.new('RGB', (w, h), (0, 0, 0) if ink[0] == 255 else (255, 255, 255)), (0, 0), g.resize((w, h))); d = ImageDraw.Draw(im)
    if style == 'box': d.rectangle((0, 0, w, 14), fill=vivid)
    y = 26; d.text((m, 6 if style != 'box' else 16), f'N° {r.randrange(18, 940)}  ·  {r.choice(("Mensuel", "Bimestriel", "Hebdomadaire") if i[:4] != "hebd" else ("Hebdomadaire",))}  ·  {r.choice(("Décembre", "Janvier", "Hiver"))}  ·  {r.choice(PRICE)}', font=font('poppins', 15), fill=ink)
    for l, f in zip(lines, fs): b = d.textbbox((0, 0), l, font=f); d.text(((w - (b[2] - b[0])) / 2 - b[0], y - b[1] * .55), l, font=f, fill=ink); y += f.size * 1.04
    body = r.choice(('oswald', 'poppins', 'playfairdisplay')) if fn not in ('pacifico', 'caveatbrush') else 'poppins'; f = fit(d, big, body, w - 2 * m, 66); y0 = h - 150 - f.size; dark = lum(im.crop((0, int(y0), w, h))) < 140
    g = Image.new('L', (1, h), 0); [g.putpixel((0, y), int(min(1, max(0, (y - y0 + 90) / 110)) * 150)) for y in range(h)]; im.paste(Image.new('RGB', (w, h), (8, 8, 12) if dark else (250, 248, 244)), (0, 0), g.resize((w, h))); d = ImageDraw.Draw(im); c = (255, 255, 255) if dark else (20, 20, 26)
    d.text((m, y0), big, font=f, fill=c if r.random() < .5 or not dark else (255, 224, 90)); y = y0 + f.size * 1.35
    for l in low: d.text((m, y), l, font=font(body, 27), fill=c); y += 38
    barcode(d, r, w - 128, h - 74, 110, 58)
    if r.random() < .3: x, yy = w - 95, int(tall + 70); d.ellipse((x - 62, yy - 62, x + 62, yy + 62), fill=vivid); [d.text((x, yy - 20 + 36 * k), s, font=font('poppins', 26), fill='white' if lum(Image.new('RGB', (1, 1), vivid)) < 170 else 'black', anchor='mm') for k, s in enumerate(r.choice((('Hors', 'série'), ('Spécial', 'fêtes'), ('+ 16', 'pages'))))]
    return ImageEnhance.Color(im).enhance(.95).resize((W, HH), Image.LANCZOS)
def puzzle(k):
    r = random.Random(k + 70); w, h = W * S, HH * S; bg = ((244, 200, 40), (60, 150, 200), (225, 90, 110))[k]; im = Image.new('RGB', (w, h), bg); d = ImageDraw.Draw(im); t = (('Cases', '& Mots'), ('Chiffres', 'Malins'), ('Mots', 'en Croix'))[k]; y = 22
    for l in t: f = fit(d, l, 'alfaslabone', w - 40, 78); d.text((w / 2, y), l, font=f, fill=(25, 25, 40) if k == 0 else 'white', anchor='ma'); y += f.size * 1.02
    d.text((w / 2, y + 12), ('80 grilles faciles', '120 grilles, 4 niveaux', 'Force 1 à 3')[k], font=font('poppins', 30), fill=(25, 25, 40) if k == 0 else 'white', anchor='ma'); n = 9; q = 42; x0 = (w - n * q) // 2; y0 = h - n * q - 40
    for a in range(n):
        for b in range(n):
            blk = k != 1 and r.random() < .16; d.rectangle((x0 + a * q, y0 + b * q, x0 + a * q + q, y0 + b * q + q), fill=(20, 20, 24) if blk else 'white', outline=(60, 60, 60), width=2)
            if not blk and r.random() < .4: d.text((x0 + a * q + q / 2, y0 + b * q + q / 2), str(r.randrange(1, 10)) if k == 1 else r.choice('AEIOURSTLNMPC'), font=font('poppins', 26), fill=(30, 50, 120), anchor='mm')
    return im.resize((W, HH), Image.LANCZOS)
N = '''Le Courrier de la Seine|playfairdisplay|Les agriculteurs attendent des réponses|Le maire promet une réunion avant la fin du mois
La Gazette des Faubourgs|abrilfatface|Tramway : la ligne ouvrira au printemps|Trois stations restent à terminer
L’Écho du Matin|playfairdisplay|Crue : les villages s’organisent|Les secours restent mobilisés ce week-end
Le Fil du Jour|oswald|Quarante mille coureurs dans la ville|Les rues fermées et les horaires
Le Phare du Littoral|cinzel|La pêche reprend des couleurs|Reportage au port, à l’aube
Les Nouvelles du Soir|abrilfatface|Le nouveau pont prend forme|Ouverture prévue dans deux ans
Tribune Sportive|alfaslabone|Quel arrêt !|Le gardien sauve les siens à la dernière minute
La Chronique des Ponts|playfairdisplay|Le vieux théâtre renaît|Un an de travaux pour retrouver sa façade'''.split('\n')
def paper(k):
    title, fn, big, sub = N[k].split('|'); r = random.Random(k); w, h = W * S, HH * S; tone = ((236, 233, 224), (240, 238, 232), (244, 226, 206))[k % 3 if k != 6 else 1]; im = Image.new('RGB', (w, h), tone); d = ImageDraw.Draw(im); ink = (28, 28, 30); col = (170, 30, 30) if k in (3, 6) else ink
    if k == 6: d.rectangle((0, 0, w, 96), fill=(200, 30, 34)); col = (255, 255, 255)
    f = fit(d, title, fn, w - 36, 76); d.text((w / 2, 52), title, font=f, fill=col, anchor='mm'); d.line((18, 100, w - 18, 100), fill=ink, width=3); d.text((w / 2, 112), f'Quotidien  ·  Jeudi 24 décembre  ·  N° {r.randrange(4000, 22000)}  ·  {NP[k % 4]}', font=font('poppins', 14), fill=ink, anchor='mm'); d.line((18, 124, w - 18, 124), fill=ink, width=1)
    hf = 'playfairdisplay' if k not in (3, 6) else 'oswald'; words = big.split(' '); lines = [big] if len(big) < 20 else [' '.join(words[:(len(words) + 1) // 2]), ' '.join(words[(len(words) + 1) // 2:])]; f = min((fit(d, l, hf, w - 40, 60) for l in lines), key=lambda q: q.size); y = 130
    for l in lines: d.text((20, y), l, font=f, fill=ink); y += f.size * 1.14
    y += 8; d.text((20, y), sub, font=fit(d, sub, 'poppins', w - 40, 19), fill=(60, 60, 60)); y += 32; ph = 230; pic = crop(Image.open(f'{H}/out/n_{k + 1}.png').convert('RGB'), w - 40 if k % 2 else 330, ph); im.paste(pic, (20, int(y)))
    def column(x, y0, x1, y1):
        while y0 < y1 - 5:
            e = x1 if r.random() > .14 else x + (x1 - x) * r.uniform(.3, .8); q = x
            while q < e - 4: l = min(r.uniform(6, 26), e - q); d.rectangle((q, y0, q + l, y0 + 3), fill=(98, 96, 94)); q += l + 4
            y0 += 9
    if not k % 2: column(362, y + 4, w - 20, y + ph)
    y += ph + 12
    for c in range(4): x = 20 + c * 120; d.text((x, y), ('Économie', 'Culture', 'Régions', 'Météo')[c], font=font(hf, 20), fill=(150, 30, 30) if k % 2 else ink); column(x, y + 32, x + 106, h - 18)
    return im.resize((W, HH), Image.LANCZOS)
def signs():   # six strips, gilt on black
    im = Image.new('RGB', (W * S, HH * S), (8, 9, 9)); d = ImageDraw.Draw(im); q = HH * S / 6
    for k, t in enumerate(('Presse', 'Journaux', 'Presse', 'Revues', 'Cartes postales', 'Plans de Paris')): y = k * q; d.rounded_rectangle((8, y + 10, W * S - 8, y + q - 10), 8, outline=(150, 118, 60), width=3); d.text((W * S / 2, y + q / 2), t, font=fit(d, t, 'greatvibes' if k in (0, 2) else 'cinzel', 430, 92 if k in (0, 2) else 60), fill=(236, 206, 140), anchor='mm')
    return im.resize((W, HH), Image.LANCZOS)
def cards(k):   # 3 x 4 postcards
    im = Image.new('RGB', (W * S, HH * S), (245, 244, 240)); d = ImageDraw.Draw(im); src = (['voy1', 'voy4', 'voy5', 'hebdo4', 'jard1', 'nat3', 'mer1', 'cuis6', 'velo3', 'rail1', 'hist4', 'jard3'], ['hebdo4', 'photo1', 'mode5', 'nat2', 'hist5', 'voy2', 'sci1', 'voy3', 'hebdo6', 'jard4', 'nat4', 'hebdo2'])[k]
    for i, s in enumerate(src): im.paste(crop(Image.open(f'{H}/out/{s}.png').convert('RGB'), 154, 154, .6), (8 + i % 3 * 170, 8 + i // 3 * 170))
    return im.resize((W, HH), Image.LANCZOS)
def edge():
    im = Image.new('RGB', (W, HH)); d = ImageDraw.Draw(im); r = random.Random(3)
    for y in range(HH): c = r.randrange(120, 215); d.line((0, y, W, y), fill=(c, c - 3, c - 10))
    return im
cells = [magazine(l) for l in T] + [puzzle(k) for k in range(3)] + [paper(k) for k in range(8)] + [Image.new('RGB', (W, HH), (255, 238, 205)), signs(), cards(0), cards(1), edge()]
print(len(T), 'magazines,', len(cells), 'cells'); assert len(cells) <= 90
S_ = Image.new('RGB', (2560, 3060), (30, 32, 32))
for k, c in enumerate(cells): S_.paste(c, (k % 10 * W, k // 10 * HH))
O = os.path.realpath(P + '/../public/affiches'); S_.save(O + '/kiosk.webp', quality=82, method=6); S_.resize((880, 1056), Image.LANCZOS).save(O + '/kiosk-lo.webp', quality=78, method=6)
S_.resize((1150, 1374), Image.LANCZOS).save(H + '/sheet.jpg', quality=82); print([os.path.getsize(O + f'/kiosk{x}.webp') // 1024 for x in ('', '-lo')], 'kB')
