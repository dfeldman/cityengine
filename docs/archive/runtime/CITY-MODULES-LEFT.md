# City modules: what is left, and the traps (29 December 2026)
How it works: CITY-MODULES.md. A new city: NEW-CITY.md. The three handover files of that night are joined here; their long form is in git (`git log -- port/HANDOVER-FIELDS.md`).

(Open items are also in RUNTIME-LEFT.md, the one list; tick them there.)

## Left, small
- The app's own menus, help and tour texts are English only.
- Magazine pages: one is drawn for the news kiosk (French) and one for the round stand (English), so both languages name the same two in pictures.json. Poster sets are still called paris and sf (the TypeScript reads the same files).
- The finer kinds of a room (`kindNamed`, `refined`, `trayKind` in shop_interiors.hpp) are still patterns in code, both languages mixed. In `refined` the word "french" became `frenchSet` in a rename and finds nothing: putting it right changes rooms in San Francisco.
- No field yet: share of pots, house bins, covers, path lamps, how far a kiosk slides, a metro panel at every n-th entrance.
- far_clusters.hpp holds five towns' names and looks. The gate does not see bare positions in metres (search `x > -` in geo).
- Many locals are called `paris` though they hold a trait: rename when touched.
- `ja` has only a writing direction and made-up shop names (no thing-words.json, room-names.json: its taxis, bins and vans are blank, and shop names say nothing about the room); a whole city in it has not been tried. Upright signs are proven by numbers only, nobody has seen one.
- traffic.parked: four stalls in five are taken at 1, so from 1.5 upwards all are full.
- traffic.density at 2: new cars come only where the rider does not see them, so the count climbs slowly (San Francisco 142 to 229 in 100 s, Paris 187 to 229: the streets are full).

## Left, large
- The bake's own city checks: BAKE-CHOICES.md. On hold: the bake is redone as a whole, after the runtime is at 100 % (owner, 29 December).
- Plazas, holes, decks, tunnels: SURFACES.md. The plaza switch is off, it brought no clear gain.
- Driving on the left: TODO.md, "Driving on the left".
- Not tried at all: the iOS app after this work, a real window with menu bar and pad on the Mac, a phone's browser.

## Recipes
A field: CITY-MODULES.md, "How to add a field to the profile". A list of places: "Lists of places" there. Then
    python3 port/tools/postbake.py all
    J=4 bash port/tools/world-snap.sh check [--quick]      # or world-snap-far.sh, on builder.internal
    ONLY='regex' J=4 bash port/tools/check.sh | grep '^FAIL'      # compare with tests/known-fails.txt

A word on a model: `words::thing("bin.litter")`, the word in languages/<lang>/thing-words.json, or the city's words/thing-words.json. The gate `tools/city-words.py` (in check.sh) fails on a drawn word in code; a landmark's own inscription is excused there, with its reason.

## Traps
- `words::thing` speaks the language of the city loaded last; a test that loads none calls `words::speak(...)` first, or its models are blank.
- `port/tune/city.conf` overrides every TUNE default: the number in a header is not always the live one. When a number moves to the profile take the live one and drop its line.
- Lists: order and length decide random picks. Keep both. `{"insert": [[index, word]]}` puts a city's word back in its place.
- `places<T>()` gives a reference that lives as long as the profile: keep the ProfilePtr.
- A new list needs the profile made again too (it names the lists): run `postbake.py all`, not one step. `[postbake]` lines in the log tell what is missing or old.
- Two working copies: port-b has its own `post/` folders, so run the post-bake in each. Files git does not hold (cars/sides-*.webp) must be renamed by hand in every copy.
- A baseline of world-snap must be of the same time as the data. On Linux run the first one twice.
- Do not edit headers while a build runs. macOS sed knows no `\b`. Lines are long: cut every grep.
- When a test is deleted, look at check.sh after it: a whole line of 60 runs went with one test that night.
- The web version in `port/build/web-version` was built on 29 Dec, 10:38, after the cure of the missing statues, and starts in both cities (`web-start.mjs`). Not published.
- A check on Linux does not replace one on the Mac: the missing statues showed only there.
