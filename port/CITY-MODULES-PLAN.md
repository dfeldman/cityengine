# City Modules Plan — de-spghettifying the port for 10+ cities

*Read-only plan. No code changed. Written 2026-12-27.*
*Scope: `port/` only (the sole version going forward). The TS at repo root stays the data-pipeline source of truth and the golden reference; the TS BabylonJS game and the old worktrees are out of scope.*

## 0. Goal, in one paragraph

Today the engine draws Paris and San Francisco and little else, and the *name* of the city is a branching condition scattered across ~52 files and ~128 sites in `geo/`. We want to add at least ten more cities (more European, more US/Canada, plus Tokyo, which genuinely works differently) **without** adding a `regionId == "tokyo"` every time we touch a builder. This plan keeps the language (C++17, header-only `geo/`, the Sokol `engine/`) and the basic structure (the S0–S17 / J1–J9 build sections, the per-city golden discipline), and replaces city-identity branching with three things we mostly already have the raw material for: **one unified city Profile** (a fully-resolved data object), a **feature-module registry** that selects on *capability/trait* rather than *city name*, and a **data-extraction + locale program** that moves baked geometry, catalogs, textures, images and *language* out of headers and into per-city data loaded through `datafs`. The measure of success is simple and enforceable: **`paris`/`san-francisco`/`"sf"` string literals trending to zero in shared `geo/` files**, and **per-city literal arrays compiled into headers trending to zero**.

The governing rule, from the brief, that every rule below serves:

> All content that is language-specific MUST be in the right language.

Everything else is an implementation of that rule plus the mechanics of scale.

---

## 1. Diagnosis — where the city leaks in (evidence)

Three kinds of leak, in increasing severity.

### 1a. City identity as a runtime branch (the worst)
A builder that *should* be asking "what kind of road paint does this city use?" instead asks "is this city Paris?". Representative sites:
- `geo/tile_full.hpp:59` — `golfOn = index["region"] == "san-francisco"`. The golf feature is switched on by *city name*, not by "does this tile have a golf course".
- `geo/tile_full.hpp:63,67` — the `install()` `prepare` lambda: `const bool paris = index["region"] == "paris";` then `if (paris) front_styles::restyle(...)`, `extra_courts::add(r, tile, paris, ...)`, `if (golfOn) golf::conformGolf(...)`, `if (!paris) marin::trees(...)`. **This one lambda is the spine of the whole problem**: every city is an inline special case in the tile preprocessing pipeline.
- `geo/city_furniture.hpp:12-16` — the shared furniture header literally `#include`s `paris_furniture.hpp`, `sf_furniture.hpp`, `us_furniture.hpp` and dispatches to them by name.
- `geo/street_extras.hpp:369` — `regionId == "san-francisco" ? sf : none`.
- `engine transit.hpp:117` — `region == "san-francisco" ? SF : region == "paris" ? PARIS : NONE`.
- Scale: `grep -rlE '"paris"|"san-francisco"|== "sf"|regionId ==|region\['` matches **52 files in `geo/`, ~128 occurrences, plus 13 files in `engine/`**.

### 1b. Baked data compiled into headers
City-specific *data* (polygons, coordinates, embedded images) frozen into C++ at build time. Adding a city means editing and recompiling these headers, not adding a data file.
- `geo/golf.hpp` — `RING()` is the full lat/lon polygon of the single Presidio golf course (OSM `way/16650363`, `leisure=golf_course`). The brief's own example. Ten cities have many golf courses; none of them should need a header edit.
- `geo/ad_plan.hpp` — a hardcoded `Quarter{city, lat, lon, radius, topics}` table (ad-panel placement) for sf+paris only.
- `geo/game/viewpoints.hpp` — hardcoded lat/lon observation points per region.
- `geo/game/tours_data.hpp` — hardcoded tour routes; `toursFor(city)` returns sf / paris-centre / none.
- `geo/kiosk_spots.hpp` — `kiosk_spots::SF` array of kiosks with lat/lon/bearing.
- `geo/landmarks/sf_philharmonik_picture.hpp` — an image **embedded as a literal in a header**.
- Large literal-array headers to triage: `shop_room_look.hpp` (~7245 numbers), `extra_courts_data.hpp`, `moored.hpp`, `zoo_herds.hpp`, `models.hpp`, plus per-city generated arrays in `*_data.hpp` (`PARIS[]` etc.).

### 1c. Three parallel representations of "the config" (drift hazard)
The same region config is materialised three ways, each knowing a different subset of the ~60 fields:
- `regionMerged()` — `geo/city_state.hpp:105`: a hand-written reimplementation of the TS `region()` merge (default ⊕ own over ~60 explicitly-enumerated keys via `scalar`/`spread`). Produces the build-time `City.region` (full `Json`). **This is the good seed.** It is also a correctness-critical duplicate of `src/city/region.ts` — the field list can silently drift out of sync with TS.
- `CityData.region` — `geo/city_data.hpp` `RegionLite`: only `{id, roadPaint, awnings, roofscape, palettes}`. A *second*, lossy view used by a subset of callers.
- `regionField(regions, id, field)` — `geo/terrain_tweaks.hpp:79`: a third, ad-hoc default-merge accessor for specific fields.
- And at the root of it all, `geo/city_data.hpp:239` reads `src/city/regions.json` **directly at runtime** — the shipped game reaching back into the TS source tree for its configuration.

**Already good — build on these, don't reinvent:**
- The merge in `regionMerged` / `region.ts` (default ⊕ own per key).
- The `TUNE` system (`base/tune.hpp` + `port/tune/*.conf`): hot-reloadable scalar/flag overrides.
- Generated `_data.hpp` headers via `port/tools/*.py` (`setts-data.py`, `extra-courts.py`, `masks-header.py`) — a working "OSM → header" pipeline, just aimed at compile-time instead of runtime.
- **Data packs** + `datafs.hpp` (`port/ASSETS.md`): per-city zips, downloaded at runtime, read by path with a loose-file fallback. This is the delivery mechanism for extracted data.
- **Externalised multilingual signs** (`geo/sign_scripts.hpp` reads `port/assets/signs/scripts.json` + `scripts.png` atlas, built by `tools/sign-scripts.py`, already handles zh/ja/ko/th/ar/he/hi/ta/vi) — the proven model for language correctness.
- **Per-city asset-by-naming** (`ad-plan-<city>.bin`, `statue-models-<city>.json`, `assets/poi/<city>.bin`, `assets/upper/<city>.bin`) — the naming convention to generalise.
- **`ParkStyle` is chosen by *area*, not city** (`region.ts` — the same style serves Golden Gate, Presidio, Central Park, Bois de Boulogne). This is the existing precedent for the whole redesign: **select features by a capability/style key, and let many cities share one.**

### 1d. The new cities are already stubbed (and stuck)
`src/city/regions.json` already carries `new-york` and `chicago` profiles, each annotated *"the rest of the … profile is item G"* — i.e. someone wrote the data and hit a wall where the *code* only understands paris/sf. That "item G" wall **is this plan's target.** The config half of a new city already works; the code half does not.

---

## 2. Design principles

1. **Behavior-preserving until the very last phase.** Phases 0–4 must keep every existing golden byte-identical. A refactor that changes output is a bug, not progress. New cities (phase 6+) are the only thing that *adds* outputs.
2. **Select on capability, never on identity.** `roadPaint == "paris"` is a *style key* and is acceptable. `regionId == "paris"` is *identity* and is the thing we delete. A builder asks the Profile "what is your road paint / metro furniture / crossing style / language?", never "are you Paris?".
3. **Data over code, data-loaded over compiled-in.** Per-city polygons, coordinate tables, catalogs, textures and images live in per-city files read through `datafs` (and shipped in packs), generated by `tools/`. No new city edits a `.hpp`.
4. **One source, one merge, one view.** The merged Profile is produced once (baked into the city output) and consumed as one typed-ish accessor everywhere. Retire `RegionLite` and the ad-hoc `regionField`.
5. **Language is a first-class, mandatory dimension.** Every text-producing subsystem resolves through the locale; a build/test gate enforces it.
6. **Modules are additive and declarative.** "One / several / all cities" is a manifest entry, not a code change. Base builders are "all"; a shared *family* module is "several"; a genuinely unique one declares a single region — the exception, and still data-selected.
7. **Keep the golden contract sacred.** Every new mechanism gets a golden; the TS stays the oracle. Numeric bit-exactness rules (`js_trig.hpp`, FMA pragma, `-ffp-contract=off`, `-DGEO_EXACT_FMA` on x86) still apply to anything moved.
8. **No big bang.** Ship per-section, per-file, behind the existing per-city test matrix. The paris/sf-literal allowlist shrinks monotonically.

---

## 3. Target architecture

Three new/clarified pillars, sitting inside the existing structure (not replacing it).

```
                       authored (TS/data)                     baked (per city)            consumed (C++)
  ┌───────────────────────────────────────────────┐   ┌───────────────────────────┐   ┌────────────────────────┐
  │ regions.json  (profile, default ⊕ own)         │   │ public/cities/<id>/v3/     │   │ geo/profile.hpp          │
  │ cities.json   (id, box, lat/lon, radius)       │──▶│  index.json                │──▶│  one merged CityProfile    │──▶ builders read
  │ features/*    (golf rings, ad quarters,        │   │  profile.json  (NEW baked) │   │  (typed accessors)        │    ONLY traits
  │   tours, viewpoints, kiosks, districts)        │   │  features/*.{json,bin}     │   │ geo/modules.hpp registry   │    & locale,
  │ catalogs/*    (furniture, clutter, signs,      │   │  catalogs/<locale>.*       │   │ geo/locale.hpp           │    never "paris"
  │   liveries, posters, magazines — by locale)    │   │  textures/… images/…       │   │ datafs (unchanged)       │
  └───────────────────────────────────────────────┘   └─────────── tools/bake ──────┘   └────────────────────────┘
```

### 3.1 The City Profile (unify 1c)
- **One definition.** A single `geo/profile.hpp` with a `CityProfile` that owns the *fully-merged* region `Json` plus typed accessors (`roadPaint()`, `crossings()`, `signals()`, `viaduct()`, `pointFurniture().metro()`, `language()`, …). It wraps exactly the merged object `regionMerged` already produces — so it is a superset view, not a new merge.
- **Bake the merge, stop reading TS at runtime.** Move the default ⊕ own resolution into the **bake step** (TS) so each city ships `public/cities/<id>/v3/profile.json` already merged. `geo/city_data.hpp:239` no longer opens `src/city/regions.json`. The build-time `City` loads `profile.json`.
  - *Keep TS as oracle:* `regionMerged`/`region.ts` stay, and a golden asserts baked `profile.json` == `regionMerged(regions.json, id)` so the C++ and TS merges can't drift (directly addresses the correctness hazard in 1c).
- **Retire the lossy twins.** `RegionLite` becomes a thin typedef/accessor over `CityProfile` (or is deleted; callers migrate to `CityProfile`). `regionField` becomes `CityProfile::field()`. Net: **one** config object in the process.
- **Generalise "item G".** The `new-york`/`chicago` stubs are blocked only by code that hardcodes paris/sf. Once phases 2–5 land, "complete the New York profile" is: finish `regions.json.new-york`, author its `features/` and `catalogs/`, run bake, add goldens. No C++ edits.

### 3.2 The Feature-Module registry (replace 1a)
A *module* = a named unit of city-dependent behavior that hooks a build/prep step. Selection is data-driven.

**Classification decision-tree — apply to all ~128 sites:**
| If the difference is… | Make it… | Example |
|---|---|---|
| A **parameter** (a number/bool/enum the builder already consumes) | a Profile field; delete the `if` | road paint, crossing style, hydrant on/off, awnings density |
| A **style variant** chosen from a small known set | a Profile *style key* + a `switch` on that key (never on city id) | `metro ∈ {guimard, nyc, cta, bart, generic}`, `viaduct ∈ {bent, paris}` |
| A **behavior** shared by a *family* of cities | a **family trait** in the profile + one module bound to the trait | `haussmann`, `usGrid`, `europeanMedieval`, `japanese`, `cableTrams` |
| A **behavior unique to one city** | a module declaring `region: "<id>"` in the manifest (exception, still declarative) | a one-off landmark plate |
| A **feature with no city dependency at all** | a module with no selector ("all") | base geometry sections |

**Mechanism:**
- A `ModuleManifest` (authored, then baked into `profile.json`) lists enabled modules for the city, each with: `id`, a *selector* (`all` | `traits: [...]` | `regions: [...]`), and which *hooks* it subscribes to.
- A `geo/modules.hpp` registry maps module id → the hook functions. At build time (and per tile in `TilePrep::install`), the engine asks the Profile "which modules are active?" once and gets a resolved list — no `regionId` checks downstream.
- **Hook points = the existing sections.** `BUILDSTEPS-MAP.md` already defines S0–S17 / J1–J9 with per-section `off` flags. Modules attach to these hooks (`onPrep`, `onGroundEdge`, `onFurniture`, `onMarkings`, …). We are *not* inventing a pipeline; we are routing the inline `if (paris)` bodies into the hook they already belong to.
- **Kill the spine special-case.** `tile_full.hpp:install()` `prepare` lambda (1a) is rewritten to: build the active-module list from the Profile, then run each module's `onPrep`/`onTile` hook. `front_styles::restyle`, `extra_courts::add`, `golf::conformGolf`, `marin::trees` become modules selected by traits (`frontStyles`, `extraCourts`, `hasGolfCourses`, `marinGreen`) — `golf` turns on because the tile has a golf-course ring, not because `region == san-francisco`.
- **Break the header include coupling.** `city_furniture.hpp` must stop `#include`ing `paris_/sf_/us_furniture.hpp` and calling them by name. Those become *furniture modules* registered by id; the shared header calls the active module through the registry. (Header-only is preserved — the registry is function-pointer/`std::function` based, `constinit`, no runtime cost concerns.)

### 3.3 Data extraction program (fix 1b)
Every hardcoded coordinate table / polygon / image becomes a per-city data file, generated by a `tools/` script and read via `datafs` (loose-file fallback preserved; shipped in packs).

- **Formats:** small structured tables → JSON via the existing `Json` reader (mirrors how `regions.json`/`index.json` already load). Bulk numeric arrays (masks, big coordinate buffers) → compact `.bin` (the existing `assets/*/…<city>.bin` precedent). Images → files under `textures/`/`images/` in the pack (the `scripts.png` atlas precedent).
- **Concrete extractions:**
  - `golf.hpp` `RING()` → `features/golf-courses.json`: a **list** of rings per city (each with its OSM ref, matching the TS `leisure=golf_course` discovery). `conformGolf` iterates whatever rings the tile falls in. Zero headers touched per new course/city.
  - `ad_plan.hpp` `Quarter[]` → `features/ad-quarters.json` (per city).
  - `viewpoints.hpp`, `tours_data.hpp`, `kiosk_spots.hpp` → `features/{viewpoints,tours,kiosks}.json`. `toursFor(city)`/`viewpointsFor(city)` become generic loaders keyed off the Profile, returning empty when absent.
  - `sf_philharmonik_picture.hpp` embedded image → a texture file in the SF pack; the landmark references it by path.
  - Generated per-city `*_data.hpp` arrays (`extra_courts`, `setts`, masks, `moored`, `zoo_herds`) → **keep the Python generators but emit `.json`/`.bin` under `public/cities/<id>/v3/features/` instead of headers**, consumed at runtime. (Big-bang numeric headers like `shop_room_look.hpp` are *catalog* data — move to §3.5; triage by whether they're per-city, per-locale, or genuinely global.)
- **Rule going forward:** a new city adds files under `public/cities/<id>/v3/`, never a `.hpp` edit. CI can assert no `.hpp` under `geo/` changes when adding a city's data.

### 3.4 The Locale system (the mandatory rule)
Language is currently implicit (`ShopLanguage = 'fr'|'en'|'zh'|'wharf'`, `shopNames`, `shopDistricts` lang-by-ring, the `scripts.json` atlas). We promote it to a first-class, always-resolved dimension.

- **`geo/locale.hpp`**: the Profile exposes `language()` (default) and `languageAt(lat, lon)` (per-district, generalising `shopDistricts`). ISO-ish codes (`fr`, `en`, `zh`, `ja`, `ko`, `de`, `it`, `es`, `ar`, `he`, …) — not ad-hoc words. `wharf` becomes a *register/style* attribute layered on a base language, not a language itself.
- **One text path.** Every subsystem that draws glyphs — shop names, street plaques, road signs, posters, magazines, truck sides, ad panels, transit boards, landmark plates — MUST obtain its text and glyph atlas from the locale + its catalog. No subsystem may hardcode a French or English string or pick an atlas by city.
- **Scripts atlas generalised.** `sign_scripts.hpp` already covers CJK/Arabic/Hebrew/etc. Extend the same `scripts.json`/`scripts.png` generator to be requested *by language*, and require it before build (it already is: `sign_scripts::Where{root, city}` is set pre-build).
- **Enforcement gate (this is the teeth):**
  - *Static:* a CI grep fails if `geo/` shared files contain literal accented strings or language-selection by `regionId`. (Same mechanism as §3.6, one rule for "no city strings," one for "no hardcoded localized text.")
  - *Golden:* a dedicated locale test builds the same block under two profiles (e.g. `fr` vs `ja`) and asserts shop/plaque/poster text and atlas selection differ correctly; a `zh`-ring district test asserts the ring override wins. Tokyo can't pass if kanji isn't actually wired end-to-end.
- **Non-Latin / RTL:** Arabic/Hebrew need shaping+RTL; Japanese needs vertical text in places. The atlas model handles glyph availability; shaping/RTL is a scoped sub-project noted for cities that need it, gated behind the same locale API so it's invisible to builders.

### 3.5 Asset catalogs — dedup the similarities
Furniture, clutter, signs, shop fronts, tram/car liveries, truck sides, posters, magazines are city-specific but *heavily overlapping*. Model them as **keyed catalogs with layered defaults**, not per-city copies.

- A **catalog** = `id → geometry/texture/text recipe`, authored with a shared default set + per-family/per-city overrides (exactly the `default ⊕ own` pattern already used in `regions.json`, applied to assets). Selection into a city = the Profile's trait set + locale.
- This is how "many similarities" is exploited: `lampPosts` are already a `furniture.*` field; generalise that to every asset family. `paris_furniture`/`sf_furniture`/`us_furniture` become: a *base catalog* (shared) + `european`/`us`/… *family catalogs* + a small `paris`/`sf` override table. A new US/Canada city reuses `us` family + tweaks; a European city reuses `european` variants.
- **Language-tied catalogs stay locale-keyed:** shop-name pools, poster/magazine content, ad copy, truck-side text are indexed by **locale** (and register by district), never bundled with a city's geometry — so Tokyo's posters are Japanese even where its geometry reuses a generic family.

### 3.6 The "no city strings" gate (keeps it fixed)
- Add a CI check (alongside `check.sh`) that greps shared `geo/` for `paris`, `san-francisco`, `"sf"`, `regionId ==`, and **fails**. Ship it with today's ~128 hits as a **frozen allowlist that may only shrink** — so the migration is provably monotone and nobody reintroduces a leak.
- Per-file cleanup removes entries from the allowlist as that file migrates to Profile/traits/modules. `engine/` (13 files) gets the same treatment after `geo/`.
- The two localized-text and city-string greps are both CI red-lines; they are cheap and they are what make the invariant durable past this project.

---

## 4. Migration phases

Each phase is independently shippable, keeps goldens green (except phase 6+, which only *adds* goldens), and maps to a shrink in the allowlist.

**Phase 0 — Guardrails & inventory (no behavior change).**
Land the §3.6 greps with the frozen allowlist. Add a golden asserting `regionMerged(regions.json,id)` is stable (locks TS/C++ merge parity). Produce a machine-readable inventory: every `paris`/`sf` site tagged by the §3.2 classification (parameter / style-variant / family / unique / data). This inventory *is* the work queue and the estimate.

**Phase 1 — Unify config (§3.1).**
Introduce `geo/profile.hpp` over the existing merged `Json`. Bake `profile.json`; make `city_data.hpp` load it and drop the runtime `src/city/regions.json` read. Fold `RegionLite` + `regionField` into `CityProfile`. Parity golden (baked == TS merge). *No builder logic changes.* Removes leak 1c and the runtime source-tree dependency.

**Phase 2 — Extract data (§3.3), file by file.**
`golf` first (the brief's example → `features/golf-courses.json`, driven by tile content not city name). Then ad-quarters, viewpoints, tours, kiosks. Then the embedded image. Then convert the generated `*_data.hpp` generators to emit `features/*.json/.bin`. Each extraction: same output on existing goldens (they *are* the regression test), allowlist unchanged or smaller.

**Phase 3 — Module registry + kill the spine (§3.2).**
Stand up `modules.hpp` + `ModuleManifest` (from `profile.json`). Rewrite `tile_full.hpp:install()` `prepare` lambda to dispatch to module hooks. Migrate sections in order of blast radius: leaf furniture/clutter/markings first, then `city_furniture.hpp` include-coupling → furniture modules, then the prep lambda itself. Delete `regionId == "…"` at each migrated site. This is the bulk of the 128.

**Phase 4 — Locale system (§3.4).**
`geo/locale.hpp`, `language()`/`languageAt()`. Route every text subsystem through it; generalize the scripts atlas to language-keyed requests. Turn on the localized-text CI grep. Add the two-profile locale golden. This is where the *mandatory* rule becomes mechanical.

**Phase 5 — Asset catalogs (§3.5).**
Factor `paris_/sf_/us_furniture` (and clutter, liveries, truck sides, posters, magazines, shop fronts) into base + family + override catalogs selected by trait/locale. This is the step that makes the next ten cities cheap instead of linear.

**Phase 6 — First new cities (prove it).**
Start with the cheapest to de-risk, escalating: (1) **complete `new-york`** (stub exists) — proves "item G" is now just data; (2) a **US/Canada** city (reuses `us` family); (3) a **European** city (reuses `european` variants, e.g. a Haussmann-adjacent or medieval-grid city). Each = author `regions.json` entry + `features/` + pick catalogs → bake → add per-city goldens to `check.sh`. **Target: adding these requires zero `geo/` code edits.** Any code edit here is a gap in phases 1–5 and must be closed generically, not patched for that city.

**Phase 7 — Tokyo (the one that works differently).**
Treat Tokyo as the design stress-test, ideally *after* 1–5 but *budgeted for early* since it exposes the model's limits. Its deltas (validate each against the trait/catalog mechanism, extend it where it can't express them — generically):
- **Morphology:** dense irregular low-rise mixed with grid; different `defaultLevels`/`levelInference`; far narrower/organic street widths; extensive elevated rail with ground-level streets beneath.
- **Language:** kanji/kana signage everywhere — the locale system (§3.4) is the make-or-break; posters, vending machines, shop signs, plaques, transit boards all Japanese.
- **Distinct street furniture families:** vending machines, specific pole/lamp styles, bicycle parking norms, distinct crossings (wide "scramble"), distinct road paint — new `japanese` family modules + catalog entries, selected by trait, not by `region == "tokyo"`.
- **Trains:** dense private-rail/JR network, distinct rolling stock → a `japanese` train family (the §1a `transit.hpp` switch must already be trait-driven by now).
If Tokyo needs a new *kind* of Profile field or hook, that's expected — add it once, data-driven, so the *other* nine benefit too. Do not special-case Tokyo by id.

**Phase 8 — Port the unported landmarks (§ from LANDMARKS-PORT.md).**
`paris-unported.txt` (544), `sf-unported.txt`/`sf-unported-placed.txt`, and the never-ported less-important landmarks from TS `render/paris/`, `render/sf/`. Do this *after* the module system so each landmark is a module/catalog entry with correct locale, not another `if`. Batch it per LANDMARKS-PORT discipline (per-landmark golden vs TS).

**Phase 9 — Scale to 10+.**
Remaining cities are pure authoring. Track a burn-down: "cities added with 0 `geo/` edits."

---

## 5. New-city playbook (the deliverable that matters)
When this is done, adding a city is:
1. `cities.json`: add `{id, name, lat, lon, radius, box}`.
2. `regions.json`: add a profile (default ⊕ own), choosing trait keys (`roadPaint`, `crossings`, `signals`, `viaduct`, `pointFurniture`, family traits) and `language`.
3. `features/`: golf rings, ad quarters, viewpoints, tours, kiosks for the city (or omit — modules self-disable when absent).
4. `catalogs`: reuse base + family, add only genuine overrides.
5. Bake → `public/cities/<id>/v3/` (index + profile + features + catalogs + textures).
6. `check.sh`: add the city's golden rows (per-section, per the existing matrix form).
7. **Expectation: no `.hpp` in `geo/` changes.** CI greps stay green (no city strings, no localized-text literals).

---

## 6. Risks & mitigations
- **Golden churn / bit-exactness.** Moved data recomputed in a different order must not change floats. Keep the TS oracle; run the full per-city matrix per phase; anything numeric re-verified under the FMA/`-ffp-contract=off`/`-DGEO_EXACT_FMA` rules. Extract data as *values*, don't recompute them.
- **TS/C++ merge drift (§3.1).** The baked-profile-parity golden (phase 0/1) makes drift a hard test failure, not a silent visual bug.
- **Registry indirection hurting the header-only/zero-cost model.** Use `constinit` function-pointer tables resolved once per city; keep it inlinable. Measure; fall back to a generated per-city dispatch table if needed (still data-driven at authoring time).
- **The 128-site migration is large.** Mitigated by the frozen-shrinking allowlist + inventory-driven queue + per-file PRs; it never regresses.
- **Tokyo doesn't fit the trait model.** Budget it as the exploratory phase; extend the model generically when it doesn't fit — the whole point is the extension is reusable by the next eight cities.
- **Language correctness slips.** The localized-text CI grep + two-profile locale golden are non-negotiable gates; nothing that renders wrong-language text merges.
- **Data-pipeline rewrite (TS → ?) collides with this.** Keep the *bake contract* (`v3/` layout: index, profile, features, catalogs) stable as the interface; the pipeline can be rewritten behind that contract without touching `geo/`.

## 7. Metrics of done
- `grep '"paris"|"san-francisco"|"sf"|regionId ==' port/geo/**` → empty (allowlist fully drained); then same for `engine/`.
- Zero per-city literal coordinate/image arrays compiled into `geo/` headers; all city data loaded via `datafs`.
- `geo/` never reads `src/cities.json`/`regions.json` at runtime (only baked `v3/profile.json`).
- `new-york` renders from data alone (the "item G" wall closed).
- ≥1 non-Latin, non-English city renders with correct-language signage (Tokyo) with all text via the locale path.
- The last three cities added with **0 `geo/` source edits**.
- Full per-city golden matrix green throughout (only additions after phase 5).

---
*Next step (still read-only, on approval): Phase 0 — add the CI greps + frozen allowlist and generate the tagged 128-site inventory, which turns this plan into a concrete work queue without changing any behavior.*
