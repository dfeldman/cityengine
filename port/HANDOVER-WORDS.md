# Handover: words (language apart from region)
Rules, how to add a subject: CITY-MODULES.md ("Where a city's data lives" and the paragraph below Post-bake there). Lists of words and pictures still in code: CITY-NAMES.md b and c.

## Done
- `data/languages/{en,fr,zh}/`: writing, shop-names, shop-invented, shop-labels, sign-words. `data/cities/<city>/words/`: shop-grid, and in `<lang>/` the local words (Karl, metro), San Francisco's quarters and its wharf.
- `tools/postbake/language.py` -> `public/cities/<city>/post/words.json` (made for all cities; in both web start lists; no pack list names profile.json or words.json: build-packs.py not looked into).
- `geo/words/{words,shop_names,shop_labels}.hpp`; `profile.words`. Users: signs.hpp, poi_bays.hpp, shopfront.hpp (`plan`), shop_signs.hpp (`secondOf`, `build`), shop_names.hpp (new; replaces shop_names_sf, shop_names_wit).
- `tests/words_test.cpp`: San Francisco in French and Paris in English draw all names from the right lists.
- world-snap `check` (full): only the 33 known `region:` lines.

## Not done (goal's own numbers)
1. Subjects without a file: window words (shop_display.hpp: OUVERT, OPEN, notices, arrays F, D, FRN, SFN), street types (sign_letters.hpp:156, 251-270), room-name patterns (shop_interiors.hpp:86-255, wregex by Region), HOTEL and TABAC (quickmarks, signs.hpp `isPharmacie`, `hasTabac`), customers and shouts (game/rating.hpp, loop.hpp:99 `bumpBanner`, engine/app/ui/jobs.cpp:32, ride_port.cpp:1528), van sides (cars_port.cpp:86, 298, 446, 559), pictures.json (ground_port.h:462 and 933, goods_port.cpp:45-56, ride_port.cpp:1016, sign_scripts.hpp:31, affiches_port.h). `extends` works in the step but no language uses it (fr-CA is to be made).
2. `words.writing.upright` is parsed; it does not reach shop_signs.hpp `build` / sign_letters.hpp `drawShop` as the place for upright layout.
3. Shops fields in the profile: none. `bool paris` stays in shopfront, shop_signs (carotte, raised letters), shop_display, shop_things, shop_goods, poi_bays (CLOSED_*, SIGNED_*), poi_fronts, shop_interiors Region, signs.hpp:`french` (frenchSign, sources). Idea: hand these functions `const Profile&` in place of `bool paris`; it has both `shops` and `words`.
4. Pictures of the swapped languages: not taken.

## Commands
    python3 port/tools/postbake.py all language
    python3 port/tools/postbake/language.py san-francisco fr OUT      # another language, for a trial, in OUT
    J=4 bash port/tools/world-snap.sh check --quick
    ONLY='words_test|shop_names|poi_bays|pois_test|profile_test' J=4 bash port/tools/check.sh | grep FAIL
    python3 port/tools/city-names.py freeze

## Traps
- The order and length of every list decide who gets which name. A city's word goes back to its index with `{"insert": [[index, word]]}`, the index in the finished list.
- words/<lang>/ of a city is read only in that language: San Francisco in French has no quarters.
- Paris in English: `christen` renames listed places whose name is only an English trade word; seen in the code, not looked at in the game.
- Tables in headers convert by script (braces to brackets, then JSON); do not retype them.
- signs_test, road_signs_test, shop_interiors_test fail here for want of golden files in this worktree.
- public/cities is shared with ../port-b: words.json is new, that branch does not know it.
