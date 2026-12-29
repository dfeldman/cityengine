# covers_sf.py — the page of San Francisco's news kiosks, public/affiches/kiosk-round.webp: covers.py with English titles, dollars and other goods. Pictures: tools/flux.py --prompts build/live/kiosk2/p.jsonl --out build/live/kiosk2/out
import os, re
H0 = os.path.dirname(os.path.abspath(__file__)); L = [l.rstrip('\n').split('|') for l in open(H0 + '/covers_sf.txt')]; PICS = os.path.realpath(H0 + '/../../build/live/kiosk2')
s = open(H0 + '/covers.py').read()
TT = [f'{r[0]}|{r[2]}|{r[3]}|{r[4]}|{r[5]}' for r in L]
MORE = ['surf2|Offshore|oswald|Winter Swells|Tide tables', 'cyc1|Valley to Bay|poppins|Ride It All|42 loops', 'hike1|Ridge Walker|abrilfatface|Fog Below|Quiet trails', 'gard2|Bloom Hill|lobster|Wild Color|Bees', 'nat1|Kelp|bebasneue|Who Barks?|Tides', 'dog1|Fetch|pacifico|Sandy Paws|Parks', 'food1|Crumb|oswald|Burnt on Purpose|Rye', 'car1|Coast Cruiser|lobster|Top Down Days|Chrome', 'wine1|Slow Vine|poiretone|Gold Hills|Tastings', 'mus3|Side B|pacifico|Lost Singles|Sleeves', 'trav1|Mile Marker|playfairdisplay|Red Rock Road|Pie']
TT = (TT + MORE)[:60]; TT += [t.replace('|', ' Extra|', 2).replace(' Extra|', '|', 1) for t in TT[:60 - len(TT)]]
NN = '''The Bay Courier|playfairdisplay|Fog Closes In, Ferries Run Late|Commuters wait at the pier
The Hill Daily|abrilfatface|New Ferry Line Opens in Spring|Three stops still to be built
The Morning Gull|playfairdisplay|Street Rails Get a Winter Repair|Crews work nights until March
The Weekly Fog|oswald|Best Markets of the Bay|FREE every Thursday
The Pacific Evening|cormorantgaramond|Rain Returns to the Hills|Reservoirs are filling
The Ballpark News|bebasneue|Home Team Wins in Extra Innings|Crowd stays past midnight
The Side Street|oswald|Free Concerts All Month|FREE - music, food, film
The Harbor Ledger|playfairdisplay|Crab Season Starts on Time|Boats leave before dawn'''
s = s.replace('H = os.path.dirname(os.path.abspath(__file__))', f'H = {PICS!r}').replace("P = os.path.realpath(H + '/../../..')", f'P = {os.path.realpath(H0 + "/../..")!r}')
s = re.sub(r"T = '''.*?'''\.split\('\\n'\)", lambda m: 'T = ' + repr(TT), s, flags=re.S); s = re.sub(r"N = '''.*?'''\.split\('\\n'\)", lambda m: 'N = ' + repr(NN.split('\n')), s, flags=re.S)
s = re.sub(r"'(\d),(\d\d) €'", lambda m: f"'${int(m[1]) + 3}.{m[2][0]}9'", s); s = s.replace('Mensuel', 'Monthly').replace('Bimestriel', 'Quarterly').replace('Hebdomadaire', 'Weekly').replace('N° ', 'No. ').replace('Quotidien', 'Daily').replace('Décembre', 'December').replace('Janvier', 'January').replace('Hiver', 'Winter')
s = s.replace("'greatvibes' if k in (0, 2) else 'cinzel', 430, 92 if k in (0, 2) else 60", "'playfairdisplay', 430, 80")   # plain serif signs: a script NEWS was hard to read
s = re.sub(r"Jeudi 24 déc\w*", 'Thursday, December 24', s); s = s.replace("('Presse', 'Journaux', 'Presse', 'Revues', 'Cartes postales', 'Plans de Paris')", "('NEWS', 'FLOWERS', 'COFFEE', 'SOUVENIRS', 'MAGAZINES', 'MAPS')")
s = re.sub(r"src = \(\[.*?\]\)\[k\]", "src = (['br1', 'vic1', 'br2', 'cable1', 'pier1', 'nat1', 'nat2', 'rail1', 'gard2', 'sail1', 'surf1', 'hike1'], ['br2', 'pier1', 'cable1', 'br1', 'wine1', 'vic1', 'surf2', 'hike2', 'trav1', 'cyc2', 'dog1', 'news3'])[k]", s, flags=re.S)
GO = ['flo1', 'flo2', 'flo3', 'flo4', 'sna1', 'sna2', 'cof1', 'cof2', 'sou1', 'sou2', 'sou3', 'br1', 'br2', 'vic1', 'pier1']
s = s.replace("[puzzle(k) for k in range(3)]", f"[crop(Image.open(f'{{H}}/out/{{g}}.png').convert('RGB'), W, HH) for g in {GO!r}]").replace('/kiosk{x}', '/kiosk-round{x}').replace("'/kiosk.webp'", "'/kiosk-round.webp'").replace("'/kiosk-lo.webp'", "'/kiosk-round-lo.webp'")
s = s.replace("('Économie', 'Culture', 'Régions', 'Météo')", "('Business', 'Culture', 'Region', 'Weather')").replace('n_{k + 1}', 'n_{k}')
s = s.replace('Spécial', 'Holiday').replace('fêtes', 'special').replace('Hors', 'Extra').replace('série', 'issue')
print('left in French:', sorted(set(re.findall(r"[\"'][^\"']*[éèêàçÉ€][^\"']*[\"']", s)))[:12]); exec(compile(s, 'covers_sf', 'exec'))
