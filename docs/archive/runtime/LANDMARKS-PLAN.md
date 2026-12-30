# Landmarks: plan for porting all of them (2026-12-13)

How big the job is: PROCEDURAL registers 4151 builder keys, and 3881 of them are named by at least one of the 7336
manifest entries. They come from 995 TS source files totalling about 190k lines, before counting helpers. Many keys share a
single function: 593 `d3g_*` keys are one generic builder over a data table, and the tower presets and `beachTownhouse_*`
keys work the same way. So the unit of work is the **source file**, not the key.

## Tracking (in place)
- `npx vite-node port/tools/lm-status.ts` takes about 30 s and only reads `src/`. It regenerates:
  - `port/LANDMARKS-STATUS.md`: totals, helper modules ranked by how many builders depend on them, unported helper symbols
    ranked, and a greedy helper port order.
  - `port/landmarks-status.csv`: one row per key, with its owner file, function, use count, V/ready/blocked, and missing
    helper symbols.
  - `port/landmarks-files.csv`: one row per source file, which is the claim unit.
- `port/landmarks-claims.tsv` is edited by hand: `file<TAB>owner<TAB>date<TAB>wip|done|skip<TAB>note`. An agent claims its
  files here before starting and marks them done at the end. The tracker merges the claims in.
- Status definitions:
  - **V** means the key is dispatched in Godot.
  - **ready** means every helper symbol the file imports already has a C++ port. A helper is a symbol of module M defined in
    a header that carries `// M.ts:N` tags.
  - **blocked** means at least one imported helper symbol has no C++ port yet.

## Helper modules first (the groundwork)
Greedy order taken from LANDMARKS-STATUS.md. "Cumulative" counts the manifest-used builders that become ready or V.

| step | module | lines | cumulative |
|---|---|---:|---:|
| 1 | tower.ts | 691 | ~920 |
| 2 | the rest of parts.ts | 1629 | ~1580 |
| 3 | paris/defense3/kit.ts | 70 | ~1890 |
| 4 | signage.ts | 233 | ~2050 |
| 5 | paris/defense3/small2.ts and generic-data.ts (593 `d3g_*` keys) | 770 | ~2640 |
| 6 | paris/palaces/common.ts, museums/enframe.ts, venues/bowl.ts, palaces/showfront.ts | ~1370 | ~2900 |
| 7 | the monuments kits (plaza-common, minor/monument-kit, common), church.ts, catholic/common.ts, defense3/passages.ts | ~2200 | ~3260 |

Once about 6k lines of helpers are ported, roughly 75% of the used builders need only their own file ported.

## Plumbing still to build, so per-builder work is mechanical
1. **C++ registry.** Add `geo/landmarks/registry.hpp` with
   `using Builder = void(*)(MeshBuilder&, const Fit&, const KitArgs*)` and an `inline` name→builder map. Each builder
   header registers itself through an `inline const bool` initialiser (`GEO_LANDMARK("key", fn)`). Generated
   `all_*.hpp` include lists are split across a few .cpp translation units to keep compile time down.
   `landmarks_port.cpp` and `landmarks_test.cpp` then look builders up by name, which replaces the if-chains.
2. **Data-driven golden.** Generate goldens from a list (claims marked done, plus V), calling `PROCEDURAL[key]`
   directly. Each builder is run on three standard rectangular fits sized from the manifest entry's `size`/`height`
   hints. Agents then write no golden code.
3. **Generic test.** It reads every `k:'landmark'` row and builds it through the registry, so agents write no test code.
4. **Per-family agents.** Each agent claims about 5–15 ready files from one family folder. It ports them line by line with
   tags and registers them, then regenerates goldens, runs check.sh and the smoke test, and marks the claims done.
5. Leave out for now: `file` (GLB) entries, signage text rendering, side channels (clocks, rotors, water, decks), and the
   camera-relative skyline. See LANDMARKS-PORT.md.

## Decision 2026-12-13 (owner)
- The plumbing above can wait. The current goal is the 50 selected landmarks only.
- **parisCivic** counts as one of the 50 and goes first after rows 6–17. It is a single key used by 2526 manifest entries
  (paris/civic.json): ecole 880, hopital 438, hotel 241, fac/eglise 221 each, and so on. It needs:
  - its own code: paris/kit/recipes.ts, civic.ts, hotel.ts (about 900 lines);
  - helpers: facade.ts, church.ts, tower.ts, signage.ts, and the parts.ts pieces arcade, colonnade, quoins, dentilCourse,
    friezeFor, stair and cupola (about 4.4k lines).
  Porting it also covers greedy steps 1, 2 and 4 in large part, so it doubles as the groundwork.

## Model routing and exit ramp (owner, 2026-12-14)
Haiku is the default porter, because it is close to free and speed doesn't matter. Every Haiku brief carries this exit ramp:
- **Budget per builder:** 3 full compile-and-test cycles after the first complete draft. If it still fails, stop working on that
  builder. Do not keep tweaking numbers until the output happens to match.
- **Stop at once** if the builder needs any of these:
  - a shared helper that isn't ported yet and is longer than about 80 lines;
  - a side channel or system the port doesn't have;
  - a TS construct it can't translate faithfully.
- **Never** hard-code outputs or special-case the test fits, and never edit shared headers outside its own assignment.
- **Record each escape** in port/landmarks-claims.tsv: state `escalate`, with a one-line reason in the note column, such as
  "needs monuments/gothic.ts#flank (210 lines)" or "U[] mismatch after 3 cycles: <first diff>". Leave the partial code in
  place, but don't wire it into the Godot dispatch. Then carry on with the next builder.
- **End with a list** of escalations in the final report.
The lead sends `escalate` rows to Sonnet. A shared helper that blocks several builders gets ported once, by Sonnet (or Opus
for architecture), and the blocked rows go back to Haiku. A row that Sonnet can't finish either goes to the owner.
