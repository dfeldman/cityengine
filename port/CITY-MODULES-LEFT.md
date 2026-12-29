# City modules: what is left, and the traps (29 December 2026)
How it works: CITY-MODULES.md. A new city: NEW-CITY.md. The three handover files of that night are joined here; their long form is in git (`git log -- port/HANDOVER-FIELDS.md`).

(Open items are also in RUNTIME-LEFT.md, the one list; tick them there.)

## Left, small
- Words still in code: HOTEL and TABAC (shop_signs.hpp, quickmarks.hpp), `TAXI PARISIEN` (carkit/body.hpp). The app's own menus are English only.
- `locale.language == "fr"` still picks the van trades' picture and POMPIERS in places: ask `profile.words`.
- Room-name patterns go by the room set, not the language; the magazine page goes by the kiosk's family; poster sets are still called paris and sf (the TypeScript reads the same files).
- No field yet: share of pots, house bins, covers, path lamps, how far a kiosk slides, a metro panel at every n-th entrance.
- far_clusters.hpp holds five towns' names and looks. The gate does not see bare positions in metres (search `x > -` in geo).
- Many locals are called `paris` though they hold a trait: rename when touched.
- `ja` has only a writing direction and made-up shop names; a whole city in it has not been tried. Upright signs are proven by numbers only, nobody has seen one.
- Untried values: traffic.density, traffic.parked and people.warmShare were checked at their defaults only.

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

## Traps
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
