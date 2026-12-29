# Handover: words (language apart from region)
Rules, how to add a subject: CITY-MODULES.md ("Where a city's data lives" and the paragraph below Post-bake there). Lists of words and pictures still in code: CITY-NAMES.md b and c.

## Done
- `data/languages/{en,fr,zh}/`: writing, shop-names, shop-invented, shop-labels, sign-words. `data/cities/<city>/words/`: shop-grid, and in `<lang>/` the local words (Karl, metro), San Francisco's quarters and its wharf.
- `tools/postbake/language.py` -> `public/cities/<city>/post/words.json` (made for all cities; in both web start lists; no pack list names profile.json or words.json: build-packs.py not looked into).
- `geo/words/{words,shop_names,shop_labels}.hpp`; `profile.words`. Users: signs.hpp, poi_bays.hpp, shopfront.hpp (`plan`), shop_signs.hpp (`secondOf`, `build`), shop_names.hpp (new; replaces shop_names_sf, shop_names_wit).
- `tests/words_test.cpp`: San Francisco in French and Paris in English draw all names from the right lists.
- world-snap `check` (full): only the 33 known `region:` lines.
- Shops in the profile (`geo/profile/shops.hpp`, `signs.hpp`, `currency` in locale): shopfront, shop_signs, shop_display, shop_things, shop_goods, poi_bays, poi_fronts, shop_steps, shop_wish and signs.hpp take `const Profile&`. Values are those of tune/city.conf, which overrode the code (closed 0.12, stone 0.42).
- `geo/words/street_words.hpp`: window-words, vehicle-words, street-words (plaques, short forms), shouts (customers, walkers, dogs). `pictures.json` names the poster, board, graffiti and van sets; files are now sides-en.webp, tags-{en,fr}.png, boards-{en,fr}.png.
- `geo/shop_upright.hpp` is THE place for upright signs: a tall board with the letters stacked; characters by `sign_scripts::stack`. `tests/upright_test.cpp` proves the geometry; nobody has seen it in a picture.
- `languages/fr-CA` (extends fr) and `languages/ja` (starter: writing, shop-invented). shop_interiors `indexOf` finds the other room set's name of a trade.

## Not done
1. Room-name patterns (shop_interiors.hpp `words`, kindNamed ...) go by the room set (`shops.rooms.set`), not by the language: French shop names with the american rooms are not recognised by name, only by trade.
2. The magazine page (kiosk.webp, kiosk-sf.webp) follows the kiosk's furniture family (affiches_port.h `am.sf`): racks and page belong together. HOTEL and TABAC are still words in shop_signs.hpp and quickmarks.hpp.
3. Poster sets keep the names paris and sf: the TypeScript reads the same files, and ad plans name them.
4. shop props (goods_port.cpp `pr::here`) take `shops.outside.market` for "French piece".
5. ja has no window words, vans, shouts, labels, pictures: those stay empty. Its own characters reach a sign through a shopDistricts ring with `"lang": "ja"` (Name.han), as Chinatown's do; a whole city written in ja has not been tried. A character missing on scripts.png needs that page made again.
6. Pictures of the swapped languages, Montreal and the upright boards: not taken.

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
- ../port-b's `postbake.py all` writes the shared words.json WITHOUT the new subjects until it has this branch: vans, posters and litter then lose their pictures. Run `postbake.py all city_profile` and `all language` here right before a check, and see that `windowWords` is in words.json.
- A `TUNE` number may be overridden in tune/*.conf: take the value there when it moves to the profile, and drop the line.
- sides-*.webp are not in git (made by truck-sides.py): in another checkout rename sides-sf.webp to sides-en.webp by hand.
