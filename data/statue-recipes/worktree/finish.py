#!/usr/bin/env python3
"""From raw Trellis meshes to statues in the game (the second photo batch). Works on ml1 for Blender, on this Mac only for small file work.
  finish.py look  [NAME...]   raw -> one closed skin (solid.py) and eight views: second-photos/look-NAME.jpg. Judge it, then set yaw (degrees to turn so that the front looks to +z) in JOBS, or leave it out
  finish.py make  [NAME...]   scaled, thinned to two levels, crevices baked dark, WebP; into ~/assetkit/public/img2glb/webp/ID and tools/own-models.json
  finish.py place [NAME...]   rows in ../public/landmarks/paris-statues.json with pedestal and credit; then run tools/statue-index.py and tools/statue-credits.py
Heights are of the figure as cut out, in metres; those marked ~ in the note are judged from the photograph."""
import json, math, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); os.chdir(H); P = os.path.abspath('../..'); ROWS = P + '/../public/landmarks/paris-statues.json'; B = '/scratch/bh'; KIT = os.path.expanduser('~/assetkit/public/img2glb/webp'); BL = '~/apps/blender-4.5.15-linux-x64/blender'
CR = json.load(open('second-photos/credits.json')); OLD, GREEN, BROWN = ([.21, .20, .18], [.05, .05, .045]), ([.31, .38, .34], [.06, .09, .08]), ([.35, .25, .17], [.07, .05, .035]); WHITE, STONE, MARBLE = ([.60, .58, .53], [.22, .205, .18]), ([.57, .53, .45], [.20, .185, .15]), ([.62, .61, .58], [.25, .24, .225])   # the renderer brightens pictures by 1.6 (PIC_GAIN)
def box(*s): return [dict(h=h, base=[w, d], top=[w2, d2], colour=c) for h, w, d, w2, d2, c in s]
S1, S2, DK = '#cfc6b4', '#b9b2a4', '#3a3a36'
# name: (id, title, osm, lat, lon, bearing it faces, figure height, colours, pedestal stages from the ground up, note)
J = dict(
 montaigne=('montaigne-assis', 'Montaigne assis (Paul Landowski, 1934), square Samuel-Paty', 'n1904888793', 48.849933, 2.343998, 200, 1.95, OLD, box((.12, 1.75, 1.5, 1.75, 1.5, S2), (.98, 1.5, 1.3, 1.46, 1.26, S1), (.28, 1.34, 1.16, 1.34, 1.16, DK)), 'faces the Sorbonne over the rue des Ecoles; ~height'),
 edouard7=('edouard-vii', 'Édouard VII à cheval (Paul Landowski), place Édouard-VII', 'n4118826592', 48.871258, 2.329188, 261, 3.6, GREEN, box((.3, 1.9, 3.3, 1.9, 3.3, S2), (2.1, 1.35, 2.7, 1.25, 2.6, S1), (.3, 1.5, 2.9, 1.35, 2.75, S1)), '~height, ~bearing'),
 steinlen=('steinlen-monument', 'Monument à Steinlen (Paul Vannier), square Joël-Le Tac', 'n8092261891', 48.889077, 2.338107, 122, 2.6, STONE, box((.9, 2.4, 1.5, 2.3, 1.4, S2)), '~height'),
 papin=('papin-cnam', 'Denis Papin (Aimé Millet), Arts et Métiers', 'n14196698763', 48.867004, 2.355285, 206, 2.5, GREEN, box((1.5, 1.25, 1.1, 1.15, 1.0, S1)), 'against the north wall (OpenStreetMap outline); ~height'),
 leblanc=('leblanc-cnam', 'Nicolas Leblanc (Ernest-Eugène Hiolle), Arts et Métiers', 'n14196698764', 48.867042, 2.355151, 205, 2.5, GREEN, box((1.5, 1.25, 1.1, 1.15, 1.0, S1)), 'against the north wall (OpenStreetMap outline); ~height'),
 coulomb=('coulomb-cnam', 'Coulomb, bust, Arts et Métiers', 'n11889706763', 48.866843, 2.355214, 115, .85, MARBLE, box((2.2, .5, .45, .5, .45, S1)), 'on the wall in truth, in an oval frame; here on a pillar; ~height'),
 chaptal=('chaptal-cnam', 'Chaptal, bust, Arts et Métiers', 'n11889706764', 48.866768, 2.355162, 115, .85, MARBLE, box((2.2, .5, .45, .5, .45, S1)), 'as Coulomb'),
 gramme=('gramme-cnam', 'Zénobe Gramme (Mathurin Moreau), Arts et Métiers', 'n1202457766', 48.865965, 2.355606, 63, 2.2, BROWN, box((.7, 1.9, 1.9, 1.8, 1.8, S1), (.2, 1.7, 1.7, 1.7, 1.7, '#4a382a')), '~height, ~bearing'),
 santos=('santos-dumont-icare', 'Monument à Santos-Dumont: Icare, Saint-Cloud', 'n1370423879', 48.856797, 2.220021, 98, 2.6, GREEN, box((.4, 3.4, 2.8, 3.2, 2.6, S2), (3.9, 2.5, 2.0, 1.6, 1.3, '#aaa394')), '~height'),
 vulpian=('vulpian-statue', 'Alfred Vulpian (Paul Richer), rue Antoine-Dubois', 'n4225805594', 48.851082, 2.339664, 134, 2.5, MARBLE, box((.3, 1.9, 1.9, 1.9, 1.9, S2), (1.6, 1.5, 1.5, 1.4, 1.4, '#b4a598')), '~height'),
 godard=('godard-buste', 'Benjamin Godard (Jean-Baptiste Champeil), square Lamartine', 'n6137041421', 48.864976, 2.275121, 294, .95, STONE, box((.35, 1.5, 1.5, 1.4, 1.4, S2), (2.1, .95, .95, .7, .7, S2)), '~height, ~bearing'),
 gladiator=('gladiateur-cheval', 'Le Gladiateur à cheval (Isidore Bonheur), hôpital Sainte-Anne', 'n12547517080', 48.828482, 2.340153, 100, 3.4, GREEN, box((1.5, 1.5, 3.0, 1.4, 2.9, S1)), '~height, ~bearing'),
 ronsard=('ronsard-buste', 'Pierre de Ronsard, square Yves-Coppens', 'n3370212881', None, None, 22, .95, STONE, box((.25, .95, .95, .9, .9, S2), (1.75, .62, .62, .55, .55, S1)), '~height'),
 chevtchenko=('chevtchenko-buste', 'Taras Chevtchenko, bust, boulevard Saint-Germain', 'n9743275919', None, None, 195, .95, OLD, box((.15, 1.2, 1.2, 1.2, 1.2, S2), (2.1, .62, .62, .54, .54, '#8a5148')), '~height'),
 charite=('fontaine-charite', 'Fontaine de la Charité (Augustin-Félix Fortin)', 'n9123101146', None, None, 114, 1.9, STONE, box((1.7, .5, .3, .5, .3, S1)), 'a wall relief; ~height'),
 briand=('briand-monument', 'Monument à Aristide Briand (Landowski and Bouchard, 1937), quai d\'Orsay', 'n3837560057', 48.862685, 2.316718, 3, 3.7, OLD, box((.4, 6.4, 1.4, 6.4, 1.4, S1)), '~height'),
 molierem=('moliere-montrouge', 'Molière (Armand Toussaint), Montrouge', 'n3393895636', None, None, None, 2.3, WHITE, box((.2, 1.3, 1.3, 1.3, 1.3, S1), (1.9, 1.05, 1.05, 1.0, 1.0, S1)), '~height'),
 boileau=('boileau-montrouge', 'Boileau (Hippolyte Maindron), Montrouge', 'n3393895638', None, None, None, 2.3, WHITE, box((.2, 1.3, 1.3, 1.3, 1.3, S1), (1.9, 1.05, 1.05, 1.0, 1.0, S1)), '~height'),
 gill=('gill-buste', 'André Gill, bust, rue André-Gill', 'n1789318312', None, None, None, .95, STONE, box((.3, 1.0, 1.0, 1.0, 1.0, S1), (1.5, .75, .75, .6, .6, '#bda98a')), '~height'),
 pasteurb=('pasteur-marnes', 'Louis Pasteur, bust, Marnes-la-Coquette', 'n1786694885', None, None, None, 1.0, ([.42, .43, .42], [.12, .125, .125]), box((2.0, .95, .8, .85, .7, '#8f8c86')), '~height'),
 marianne=('marianne-chaville', 'Marianne, bust, Chaville', 'n10676888234', None, None, None, .9, ([.44, .27, .23], [.12, .07, .06]), box((1.6, .6, .5, .6, .5, S1)), '~height'),
 reuilly=('danse-malfray', 'La Danse (Charles Malfray), jardin de Reuilly', 'n2361728730', None, None, None, 1.35, STONE, box((.75, 2.0, 1.2, 2.0, 1.2, S2)), '~height'),
 sacy=('silvestre-sacy', 'Silvestre de Sacy, INALCO, rue de Lille', 'n13848453260', None, None, None, 2.1, OLD, box((.45, 1.7, 1.6, 1.7, 1.6, DK)), '~height'),
 verhaeren=('verhaeren-buste', 'Émile Verhaeren, bust, square André-Lefèvre', 'n7130414162', None, None, None, .7, OLD, box((.2, .8, .8, .7, .7, S1), (1.5, .5, .5, .5, .5, '#b9bfae'), (.45, .55, .5, .5, .45, S1)), '~height'),
 montmartroise=('montmartroise', 'La Montmartroise, square Carpeaux', 'n4905532704', None, None, None, 2.3, WHITE, box((.35, 1.9, 1.9, 1.9, 1.9, S2), (.4, 1.7, 1.7, 1.45, 1.45, S2), (.9, 1.35, 1.35, 1.3, 1.3, S2)), '~height'),
 patre=('patre-chevre', 'Le Pâtre et la Chèvre (Paul Lemoyne, 1830), jardin du Palais-Royal', 'n9188677174', None, None, None, 1.75, MARBLE, box((.2, 2.0, 1.3, 2.0, 1.3, S2), (1.2, 1.75, 1.05, 1.7, 1.0, S1)), '~height, ~bearing'),
 balzacf=('balzac-falguiere', 'Honoré de Balzac (Alexandre Falguière, 1902), place Georges-Guillaumin', 'n12183015085', None, None, None, 2.6, WHITE, box((1.1, 4.0, 3.4, 3.9, 3.3, S2), (.5, 3.4, 2.8, 2.9, 2.3, S2), (2.1, 2.3, 2.0, 2.0, 1.7, S2)), '~height, ~bearing'),
 epee=('abbe-epee', "Monument à l'abbé de l'Épée (Félix Martin), rue Saint-Jacques", 'n11984488408', None, None, None, 2.6, OLD, box((.5, 2.4, 2.4, 2.2, 2.2, S1), (2.2, 1.7, 1.7, 1.6, 1.6, '#c9ab93'), (.25, 1.8, 1.8, 1.8, 1.8, S1)), '~height, ~bearing'),
 papinm=('papin-montrouge', 'Denis Papin (Célestin-Anatole Calmels), Montrouge', 'n3393895640', None, None, 199, 2.3, WHITE, box((.2, 1.3, 1.3, 1.3, 1.3, S1), (1.9, 1.05, 1.05, 1.0, 1.0, S1)), '~height, ~bearing'),
 carptrav=('carpeaux-travail', 'Carpeaux au travail (Antoine Bourdelle)', 'n12783816386', None, None, None, 2.6, GREEN, box((.9, 1.2, 1.2, 1.15, 1.15, S2)), '~height, ~bearing'),
 dierx=('dierx-buste', 'Léon Dierx, bust, square des Batignolles', 'n7778236536', None, None, None, .85, MARBLE, box((.35, .95, .8, .9, .75, S2), (1.6, .6, .6, .58, .58, S2)), '~height, ~bearing'),
)
BAD = dict(briand='relief broken: a hole like a door in the wall, loose bars at its sides', charite='stepped slabs behind the figure, ragged edges', gramme='one leg is missing')   # judged 23 Dec
FEET = json.load(open('feet.json')) if os.path.exists('feet.json') else {}   # feet.py: the footprint; the figure stands with it over the middle of its pedestal
YAW = {n: None if n in BAD else 180 for n in J}     # Trellis's front came out at 180 every time (the preview at y180 shows it)
METAL = {id(OLD): .3, id(BROWN): .35, id(GREEN): .12}   # metallicFactor for the renderer (statue_lit.h); patina is mostly a painted skin
# name: degrees, after `look`; None: not good enough, stays a stand-in
SPOT = dict(montaigne=json.load(open('shoe.json'))) if os.path.exists('shoe.json') else {}    # name: gilded balls [x, y, z, radius] in metres in the finished frame (Montaigne's right shoe, rubbed bright)
R = {r['osm']: r for r in json.load(open('second-photos/places.json'))} if os.path.exists('second-photos/places.json') else {}


def ssh(c): return subprocess.run(['ssh', 'ml1.internal', c], capture_output=True, text=True).stdout
def raw(n):    # the newest raw of a name, wherever the batch ran; the seed can be fixed with NAME-7
    k, _, s = n.partition('-'); p = 'g' if k in ('montaigne', 'edouard7', 'steinlen') else 'h'
    return ssh(f'ls {B}/rent/raw/{p}-{k}-{s or "1234"}.glb {B}/raw/{p}-{k}-trel-{s or "1234"}.glb 2>/dev/null | head -1').strip()


what, names = sys.argv[1], sys.argv[2:] or list(J)
if what == 'look':
    subprocess.run(['rsync', '-a', 'solid.py', f'ml1.internal:{B}/'])
    for n in names:
        f = raw(n)
        if not f: print(n, 'no raw mesh yet'); continue
        print(n, ssh(f"cd {B}; rm -rf pic3; mkdir pic3; nice -n 15 {BL} -b -P solid.py -- {f} raw/{n.split('-')[0]}-solid.glb .003 2 45,90,135,180,225,270,315 2>&1 | grep PART | tail -1").strip(), flush=True); os.makedirs('pic3', exist_ok=True)
        subprocess.run(['rsync', '-a', '--delete', f'ml1.internal:{B}/pic3/', 'pic3/']); from PIL import Image, ImageDraw
        L = sorted(os.listdir('pic3')); s = Image.new('RGB', (8 * 130, 180))
        for i, x in enumerate(L): s.paste(Image.open('pic3/' + x).convert('RGB').resize((130, 180)), (i * 130, 0)); ImageDraw.Draw(s).text((i * 130 + 4, 4), x[1:4], fill='red')
        s.save(f'second-photos/look-{n}.jpg', quality=80)
elif what == 'make':
    own = json.load(open(P + '/tools/own-models.json')); subprocess.run(['rsync', '-a', 'make.py', 'uvx.py', f'ml1.internal:{B}/']); names = [n for n in names if n in YAW and YAW[n] is not None]
    specs = {}
    for n in names:
        i, *_, h, (c, d), ped, note = J[n]; specs[n] = dict(id=i, colour=c, dark=d, ao_floor=.05, ao_pow=.9, ao=1.0, mottle=.14, lods=[[12000, 1024], [4000, 512]], parts=[dict(raw=f'{n}-solid', yaw=YAW[n], h=h, x=-FEET.get(n, {}).get('x', 0), y=FEET.get(n, {}).get('y', 0))], **({'gold': SPOT[n], 'goldc': [.70, .55, .28]} if n in SPOT else {}))
    W = 'mk'; os.makedirs(W, exist_ok=True)
    for n in names: json.dump([specs[n]], open(f'{W}/{n}.json', 'w'))
    subprocess.run(['rsync', '-a', W, f'ml1.internal:{B}/'])      # four at a time, each with its own unwrapping folder, processor only
    print(ssh(f"cd {B}; export CUDA_VISIBLE_DEVICES=; echo {' '.join(names)} | tr ' ' '\\n' | xargs -P 4 -I@ sh -c 'mkdir -p mk/@; UVDIR={B}/mk/@ nice -n 15 {BL} -b -P make.py -- mk/@.json > mk/@.txt 2>&1; echo @ $(grep -hE \"SIZE|rror\" mk/@.txt | head -2)'"), flush=True)
    lst = []
    for n in names:
        i, *_, h, (c, d), ped, note = J[n]; t = f'second-photos/out/{i}'; os.makedirs(t, exist_ok=True); subprocess.run(['rsync', '-a', f'ml1.internal:{B}/out/{i}/', t + '/'])
        lst += [f'{os.path.abspath(t)}/{i}.lod{k}.glb\t{KIT}/{i}/{i}.lod{k}.glb\t{METAL.get(id(J[n][7]), 0)}' for k in (0, 1)]
        own['paris'][i] = dict(front='+z', axis='y', metres=h, material='textured', lods=2, path=f'public/img2glb/webp/{i}/{i}.lod{{lod}}.glb', plinth=dict(state='none'))
    open(f'{W}/list.txt', 'w').write('\n'.join(lst)); subprocess.run(['node', 'ktx2webp.mjs', f'{W}/list.txt'])
    json.dump(own, open(P + '/tools/own-models.json', 'w'), ensure_ascii=False, indent=1)
elif what == 'place':
    s = open(ROWS).read(); have = {r['id'] for r in json.loads(s)}; new = []
    for n in names:
        i, title, osm, la, lo, b, h, _, ped, note = J[n]
        if YAW.get(n) is None or i in have or not os.path.exists(f'{KIT}/{i}/{i}.lod0.glb'): continue
        q = R.get(osm, {}); la, lo, b = la or q['lat'], lo or q['lon'], b if b is not None else q.get('bearing', 180); c = CR[n]
        f = FEET[n]; more = [max(0, f[k] + .1 - ped[-1]['top'][j]) for j, k in enumerate('wd')]; ped = [dict(g, base=[round(g['base'][j] + more[j], 2) for j in (0, 1)], top=[round(g['top'][j] + more[j], 2) for j in (0, 1)]) for g in ped]   # no foot over the edge
        new.append(dict(id=i, name=title, asset=i, lat=la, lon=lo, height=h, bearing=b, pylon=ped, range=300, clear=[[la, lo]], note=f"OSM node/{osm[1:]}; {note}. Trellis 2 from Commons '{c['file'][5:]}' ({c['by']}, {c['lic']})."))
    k = s.rstrip().rindex(']'); s = s[:k].rstrip() + ''.join(',\n  ' + json.dumps(r, ensure_ascii=False) for r in new) + '\n]\n'; json.loads(s); open(ROWS, 'w').write(s); print('placed', [r['id'] for r in new])
    ex = json.load(open(P + '/tools/statue-credits-extra.json'))      # statue-credits.py writes ../docs/credits from this
    for n in names:
        if YAW.get(n) is not None: c = CR[n]; ex['models'][J[n][0]] = [[c['file'][5:], c['lic'], c['by'], c['page']]]
    json.dump(ex, open(P + '/tools/statue-credits-extra.json', 'w'), ensure_ascii=False, indent=1)
