# Which model ports landmark builders (eval 2026-12-14)

## Setup
- **Builders:** "ready" builders, meaning every shared helper they import already has a C++ port. Each model ported them into
  its own scratch directory under the same brief: line-by-line, `// file.ts:N` tags, V8-faithful math, no hard-coding.
- **Reference:** TS meshes from `PROCEDURAL[key]` on 3 fits each (two rectangles and one skewed quad).
- **Check:** compared at 1e-9 by a stand-alone harness (`eval_test.cpp`). I re-ran each result myself and grepped it for
  hard-coded fits; every literal I checked is also in the TS.
- **Locations:** harness, briefs and outputs are in the session scratchpad
  (`/private/tmp/claude-501/s/252194635435/scratchpad/eval`).

| set | builders (TS lines) | model | pass | time | tool calls | tokens |
|---|---|---|---|---|---|---|
| A (easy) | 9 builders, 37–158 lines per file (gustaveRouanet, geode, glassAtrium, burenColumns, sainteTrinite, synagogueBoulogne, jeuDePaume, orangerie, ecoleMilitairePortico) | Haiku | 27/27 | 4.1 min | 28 | 190k |
| A (easy) | same | Sonnet | 27/27 | 2.4 min | 13 | 152k |
| B (harder) | 10 builders, 200–330 lines per file (hennebique, bercyMinistry, liszt3, chapelle/mausolee/tombe Père-Lachaise, cnitVault, hotelLandolfoCarcano, palaceOfFineArts, bankOfItaly) | Haiku | 30/30 | 8.3 min | 57 | 309k |

## Code quality
- Both models wrote faithful translations: the same names, file-local helpers in per-file namespaces, and reuse of ported
  helpers instead of re-implementing them.
- Haiku tags more densely (300 tags in 777 lines on set A, against Sonnet's 129 in 643). Its tags are the short
  `// :N` form, and on set B they sit on each function, not each block.
- Haiku's B output is split into one header per builder.

## Verdict
**Haiku is adequate for routine builder ports when goldens exist.** It needs roughly twice the tool calls of Sonnet, but it
costs far less. Default to Haiku with the exit ramp in LANDMARKS-PLAN.md. Use Sonnet for new shared helpers, for
escalations, and for anything with no golden to check against.

Not tested:
- **Blocked builders:** ones that need new shared helpers ported first. That is where models are most likely to differ;
  route it to Sonnet.
- **Shaders:** only about 12 modules remain, generated through glsl2gd.mjs; one Sonnet pass.

## Port defects the eval surfaced
- **`insetRing` collision:** there are two different `insetRing` functions, tower.ts (centroid) in landmarks/tower.hpp and
  roofs.ts (bisector) in roofs.hpp. Both are `geo::insetRing`, so including both headers breaks. Haiku worked around it with
  a macro rename. Fix it properly with a module namespace or a renamed C++ symbol that keeps a `// roofs.ts` note.
- **FIXED 2026-12-14 (agent-sonnet-esc), `insetRing`/`hydrant` collisions:** roofs.ts's insetRing is `geo::roofs::insetRing` (callers in roofs.hpp, buildings.hpp and
  roofs_test.cpp updated; tower.ts keeps `geo::insetRing`), and golden-hydrant.ts's file-local names moved from `namespace hydrant` to `geo::golden_hydrant_ts`, so
  models.ts `hydrant()` and the landmark headers now co-exist. No macro workaround remains in port/.
- **FIXED, the three escalated builders:** showfront.ts, enframe.ts and the Golden Gate profile (sf_bridges.hpp) were ported whole; moulinRouge, operaBastille and
  goldenGateBridgeNear pass their golden cases and are in the Godot table.
- **No `jsPow`:** cnitVault and salesforceTower call `std::pow`. They pass at 1e-9, but nothing guarantees V8's pow matches.

## Reusable output
These 19 builders are real, passing ports, and palaceOfFineArts_3301_lyon is in LANDMARKS-50. They can move into
`port/geo/landmarks/` with golden cases, test dispatch and Godot dispatch.

## First production run (Haiku, LANDMARKS-50 rows 31–40, 2026-12-14)
- **Results:** 7 of the 10 rows were ported and pass their golden cases. The exit ramp fired correctly 3 times, each with a
  clear reason:
  - moulinRouge needs showfront.ts;
  - operaBastille needs enframe.ts;
  - goldenGateBridgeNear needs models.hpp boxSubdivided/slopedSlab, and `hydrant` collides between models.hpp and
    sf_golden_hydrant.hpp.
- **Process hygiene was weak:**
  - 155 tool calls;
  - it left about 7 polling shells waiting on the same marker file;
  - it reported before reading its own check.sh and scons results.
- **What the lead does after a Haiku run:** run verification itself.
- **Change to future Haiku briefs:** run check.sh/scons in the foreground (with timeout 600000), one at a time, and read
  the result before reporting. No background pollers.
