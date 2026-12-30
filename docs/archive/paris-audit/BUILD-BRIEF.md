# Brief: build one audit gap (docs/paris-audit/README.md)

You are one of up to five agents building the Paris coverage-audit gaps at once, in the one shared checkout
/Users/dfeldman/cityengine (BabylonJS bicycling game). Your job (one building, garden or structure, or a small group)
is in your prompt. Read CLAUDE.md first and obey it: minimal tokens, tail long output, tinyres to find a shot, lowres to
judge, tunable constants at the top of the builder.

**Read before starting:**
- **docs/landmarks/MINOR-MONUMENT-BRIEF.md**: sections "Working beside other agents", "0. Is it already there?", "4. Check it" and "5. Finish". All of them apply to you. The exception is file locations, which are given below.
- **Churches only:** also read docs/landmarks/CATHOLIC-BRIEF.md and use `churchKit` from src/render/landmarks/paris/catholic/common.ts.
- **Memory notes** in /Users/dfeldman/.claude/projects/-Users-dfeldman-cityengine/memory/: landmark-model-routes, headless-model-checks, shoot-landmark-dist, pale-faces-go-stone, osm-parts-from-local-pbf, ign-lidar-surface-model, en-frame-registration, photos-via-chrome.

## Where your work goes (this campaign's own files)
- **Builder:** src/render/landmarks/paris/audit/<slug>.ts.
  - It exports camelCase builder function(s) `(out: MeshBuilder, fit: Fit) => void`. Copy the imports and patterns from a similar existing builder.
  - Register it in src/render/landmarks/paris/audit/index.ts: one import line plus your names inside `PARIS_AUDIT`. Use the Edit tool, and re-read the file just before editing, because others edit it too.
- **Manifest entry:** public/landmarks/paris/audit.json.
  - Insert your object(s) with Edit, never by re-serialising the file. Fields: name, osm, procedural, front/height as needed, note (sources; what is measured vs guessed), `"madeBy": "<your model id>"`.
  - audit.json is included FIRST in paris.json, so your entry wins the OSM way over any older generic entry.
  - Still **delete the superseded generic entry**: the `parisCivic` object in civic.json, or a `restyle` object in palaces.json or museums.json. Remove only that one object with Edit, and keep the JSON valid (commas). The reason: tools/paris-civic.ts skips claimed ways, so the generic entry won't come back.
- **Existing custom builder that is merely weak** (e.g. the Pagode de Vincennes): improve it in place in its own file and keep its manifest entry. Don't move it to audit/.
- **Reusing shared kits:** reuse kits (catholic/common.ts, monuments/minor/monument-kit.ts, kit.ts, museums/enframe.ts) rather than copying them. Add to a shared kit only at its end, and never change an existing routine's output.

## Rules
- **Photos are required**: no photo means no build. Use tools/commons.ts geosearch, the Commons API (`iiurlwidth=400` thumbs), or Panoramax (tools/panoramax.py). See photos-via-chrome. Model from what you see, not from memory.
- **The shot queue is long**: each shot can wait 30–45 minutes behind other agents. Plan for 3–4 shots in all: one tinyres to frame, one lowres three-quarter, and one more if needed. Do the photo, lidar and code work while a shot waits. A shot that comes back black is a load failure: retry once with a larger SHOTS_SETTLE.
- **Check first.** The audit had false positives: the Comédie-Française, the Grandes Serres and others already existed. Grep the name words and the OSM ids in public/landmarks and src/render/landmarks before building. If the thing already exists and is decent, report "already modelled by X" and stop.
- **Size matters most.** Large buildings and things seen from the street at bike speed come first. Get the massing, the roofline, the colour and the one or two signature elements right before any small ornament. Budget about 25k triangles per landmark.
- **Sources:**
  - Real dimensions from the IGN lidar MNS (heights) and the OSM parts (local pbf via osmium).
  - Photos from Commons or Panoramax. Look at 2–4 small thumbs.
  - Sculpture in the round: draw a stand-in, or queue a guided Modly job as MINOR-MONUMENT-BRIEF §3 describes. Don't block on the GPU.
- **Syntax check, not tsc.** Your file is imported by the index every agent shares, so one syntax error breaks everyone's shots. After every edit run `npx esbuild <your file> --log-level=error > /dev/null && echo OK` (2 s, almost no memory). Run the full `npx tsc --noEmit -p . 2>&1 | grep <your file>` only ONCE, at the end. Whole-project tsc runs from several agents at once filled the machine's swap (2026-12-07).
- **Shots.**
  - One at a time, each with run_in_background (they queue on tools/shot-lock.ts), and always CITY=paris-centre.
  - Tinyres first to find the frame. Then lowres three-quarter and straight-on views, plus a top-down for placement.
  - At least one in-city lowres shot before you report. Shots go in your scratchpad, never in the repo.
  - x,z from lat/lon: origin 48.8605, 2.332; x = (lon − 2.332)·73343, z = (lat − 48.8605)·111200.
- **Git.** Never run git checkout, restore, stash, add, commit or reset; the coordinator commits.
- **Evidence.** Refs go in docs/landmarks/refs/<slug>/ (small files only; delete raw tifs). Write a short docs/landmarks/MODEL-<SLUG>.md.
- **Turn limit.** Stay within about 40 turns per building. If you are stuck, report what you have.

## Report (under 150 words)
- Done, improved or skipped (and why).
- Exact files changed, including any superseded entry you removed.
- Builder function names.
- Path of your best lowres shot.
- What is guessed, and the main remaining weaknesses.
