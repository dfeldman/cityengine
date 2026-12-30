# Shop signs in Japanese and other scripts: the design

**Deferred by the owner, 30 December 2026.** Nothing is built; the decisions in section 7 are open. **[M]** measured today, **[C]** read in the code of `port-traced`, **[E]** estimate.

**In short.** All 30,043 Japanese shop names in central Tokyo use only 2,107 different characters [M]. So we draw each character once per city, on one picture, and the game writes any name from it. One plain lettering costs about 1.4 MB of download and 4.4 MB of memory for the whole city, however many shops it has.

The count is from OpenStreetMap, 193 km² from Shinjuku to Koto: 38,968 named shops, restaurants, clinics and banks.

## 1. How a sign is put together

- **Which characters:** those in the city's own shop names, plus those in the language's word lists (made-up names, trade words). In Tokyo that is 1,933 kanji and 174 kana [M]. The full kanji set of a font is several times larger and is not needed.
- **The picture:** 2048 x 1680 points, one byte each, characters 32 points high (45 today). It stores distances to the edge, as today, so letters stay sharp close up. At 32 even 龍 and 麺 stay readable; 24 is nearly as good [M, enlarged on a test sheet, not in the game].
- **The table:** character, place on the picture, width. About 25 KB [E]. The game looks each character up. No list of shops, no positions, no quarters in code.
- **Rare characters:** 476 of the 2,107 occur once [M]. They cost 32 points each, so all are drawn. If the main font lacks one (9 do, all in Chinese names [M]), a Chinese font supplies it. If a name still cannot be written, the board shows the trade word and the check reports it. Never a blank board.
- **Other scripts:** the same works for Chinese, Korean, Cyrillic and Greek. In Arabic, Hindi and Thai the letters join or stack, so the bake also stores, for each name, which shapes go where. The game draws both kinds alike.
- **Where it is baked:** a new step `city-letters` in `bakery/`, one result per city, after `shops`. It takes over from `script-letters` for new cities. Proposed to the bake session, not made here.
- **A fault to mend first:** the present shop step throws away every Japanese name that comes from Overture or is longer than 28 characters, because it keeps only letters found on the Latin picture (`clean` in `runtime/tools/poi-bake.py`) [C].

## 2. Memory, file size, draw calls

| | Download | Memory | Holds |
|---|---|---|---|
| Today, shared by all cities | 1.0 MB [M] | 3.1 MB | 388 lines |
| Tokyo, one lettering | 1.4 MB [M] | 4.4 MB | every name |
| each further lettering, 1,200 commonest characters | 0.7 to 0.8 MB [M] | 2.5 MB | 95 % of names whole [M] |
| **Native and desktop web: four letterings** | **3.8 MB** | **11.9 MB** | |
| **Phone, app or browser: two** | **2.2 MB** | **6.9 MB** | |

Memory is worked out from the picture's size, with its smaller copies. Tokyo would not load today's picture.

- **Draw calls:** as today, one more per tile that has such signs. All letterings share one picture, so more styles add none.
- **The real cost is the letters' geometry.** The densest 1 km² has 2,558 shops [M], so about 15,000 characters with one sign each and three times that with upright boards read from both sides. At about 200 bytes a character that is 3 to 9 MB [E], more than the picture on a phone. Step 2 measures it. If it is too much: a compact form per character, and no small letters on far tiles.

## 3. What the sign code can carry

| Wanted | There today [C] | Missing |
|---|---|---|
| Upright sign | one board per shop, up to 1.7 m and 8 characters; 83 % of names fit [M] | only made-up names are written upright, not real ones; ー and brackets must turn (24 % of names [M]); a long name loses its branch (渋谷店) first, then shrinks |
| Several shops in one house | nothing: a shop is a bay of the ground floor | a list of shops per storey, and a column with one board each. 3,778 shops are mapped on upper floors, and only 30 % of shops state a floor [M]. The tile V4 draft already has `floor` and `column` |
| Japanese and Latin together (5 % of names [M]) | Japanese left, Latin right, each in its part of the board | one running line in the name's own order |
| Night | lit boxes, neon and spotlights for Latin; one simple "lit" for other scripts | neon tubes from the same picture; letters that go dark when the shop closes (today they would shine on a dark board) |

Latin names (22 % of shops [M]) keep the present Latin letterings.

## 4. Names

1. **OpenStreetMap**, first: already 38,968 names here.
2. **Overture Maps**, for shops it lacks: the bake can read it already. How many it adds in Tokyo is not known.
3. **No name:** a made-up one from `runtime/data/languages/ja/shop-invented.json`, never the same twice within 500 m, as in Paris. Today it has 12 names and 12 trades; it needs about 60 and 30 [E], read by someone who knows Japanese.

Real chains are 20 % of the shops (181 names used ten times or more [M]). They appear by name in our letterings, without logos.

## 5. Letterings

Four, chosen by trade in the language's data. Boards, colours, stroke weight and width vary on top, so that a street does not look uniform. All are free under the SIL Open Font License: they may be shipped, with the licence text and a credit.

| Lettering | For | Lacks, of 2,107 [M] |
|---|---|---|
| Noto Sans JP, heavy (already in `bakery/`) | main; chemists, chains, offices | 9 |
| Yuji Boku, brush | sushi, noodles, izakaya | 36 |
| Shippori Mincho, with serifs | tea, sweets, old shops, books | 9 |
| Dela Gothic One, very heavy | ramen, bars, game halls | 26 |

A name with a character its lettering lacks is written whole in Noto Sans JP. Later, if wanted: M PLUS Rounded 1c or Potta One, 0.8 MB each.

## 6. Order of work

Test place: a new "Japanese street" case in AcidCity2 with about 20 shops, one four-storey house, a Latin name, a mixed name, a rare character, and one name that cannot be written.

1. **Picture and table** for that street. Test: every name is complete, or is reported.
2. **The game writes names from the table**, across the front. Test: no blank board; memory measured.
3. **Upright boards** with real names and turned marks. Test: one picture by day.
4. **Four letterings, mixed names, night.** Test: one picture by night, one closed shop dark.
5. **Several shops in one house.** Needs floors from the bake; hand-written ones do for the test.
6. **The bake step**, by the bake session, then 1 km² of Shinjuku, with memory read on a phone.

**Paris and San Francisco stay as they are:** same picture, same list, same signs. A city uses the new way only if its data says so. Check after each step: `runtime/tools/world-snap.sh` shows both unchanged.

Not included: taxis, vans, bins, street plaques, road markings and shouts in Japanese. They can use the same picture later.

## 7. Decisions for the owner

1. **Build it, and when?** Recommended: steps 1 to 3 before Tokyo is baked, because they repair a known gap; 4 to 6 with Tokyo.
2. **How many letterings?** Recommended: four on computers, two on phones (plain and brush).
3. **Real shop and chain names in Tokyo, without logos?** Recommended: yes, as in Paris.
4. **Move the Chinese signs of Paris and San Francisco to the new way too?** Recommended: not now. They work, and nothing is gained yet.
