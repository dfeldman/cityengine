# Brief: Modly sculpture for one Versailles group

You make the sculpture for ONE group of Versailles basins in the cityengine bicycling game (~/cityengine; read its CLAUDE.md
and obey it: minimal tokens, tail long output, tinyres shots to frame, lowres/medres to judge). The basins are already
modelled procedurally with stand-ins; you replace the stand-ins with Modly GLBs. Up to five agents do this at once, each on
its own group, in one shared checkout: touch only your group's files.

Read first: docs/landmarks/MODLY.md (all of it, especially the lessons), docs/landmarks/MINOR-MONUMENT-BRIEF.md section 3
(make, publish, attach) and its "Versailles" section, your builder file's header, and docs/landmarks/VERSAILLES_MINOR_MONUMENTS.md
("Sculpture queue" table: your group's row).

What worked on the Bassin d'Apollon (the first group, 2026-12-04):
- ONE figure per guided run, cropped near square from a close-up colour photo (jets off). A whole group in one long crop
  failed (flat plate with stumps). Pick the photo from a contact sheet of ~12 Commons thumbs in ONE image (Commons API
  `generator=search&gsrnamespace=6`, width > 1500, User-Agent header); crop a little inside the piece's silhouette or
  neighbours get baked in. Hunyuan (default) first; `--model trellis2` only if limbs vanish. Max 3 attempts per piece.
- Identical/near-identical pieces (four horses, eight putti, 22 Marmousets) are ONE model placed several times with varied
  bearings.
- Pieces standing in water come back with a grey slab base (painted-out water): put that slab AT the basin's water surface
  so the water hides it. A procedural island/plinth must not stand as a dark platform above the water where the real
  sculpture rises from the water.
- Statue `attach.at` y is measured from the host's y as the statue pool sees it, which was NOT the builder's grade (~3 m
  different at Apollon): find the ground/water height by trial shots, and note the values are tuned to this bake.
- White marble comes back near-black: darken the crop first (local PIL copy, brightness ~0.72, contrast ~1.15) and patch
  the Commons attribution into meta.json by hand, since a local file loses it.
- A missing statue: look-at `--waitfor="!!window.__scene.getNodeByName('statue:<id>')"`; the host's y is the landmark mesh's
  bounding-box min y + 0.2.
- Gilded lead: put `"shader": "gilt"` on the statue entry (white marble: `"marble"`) — src/render/statues.ts SHADERS;
  Modly's photo colours come back brown.
- Never `--model trellis2` unattended: it can hang ml1's GPU for 35+ min. Kill a run past 12 min, and its ml1 flock
  waiter (`pgrep -f 'flock -n 9'`).
- Read each look sheet yourself; publish (`--publish --no-make`) only pieces that clearly read as what they are.

Steps per piece: photos → crop → `tools/img2glb/guided <id> '<URL>@x0,y0,x1,y1' --height <m> --name "…"` (from ~/assetkit) →
look sheet → publish → entries in public/landmarks/paris-statues.json with `"attach": {"to": "<your basin's manifest name in
public/landmarks/paris/monuments.json>", "at": [x,y,z], "bearing": deg}`, `range` ~250–400, a `note` → turn the builder's
stand-in off for that piece (its STANDIN flag / CFG.standin / stand-in call) → in-city check.

Shared files: public/landmarks/paris-statues.json is edited by every agent. Edit it ONLY with a small script that re-reads
the file immediately before writing and appends/updates your own entries (ids prefixed with your group), never by writing back
a copy read earlier. The script must parse its output as JSON before writing it (one unvalidated write broke every statue load for 30 minutes). Do not edit VERSAILLES_MINOR_MONUMENTS.md or MODLY.md: put lessons in your report.

GPU: guided waits on ml1's GPU lock by itself. If it reports a batch busy, WAIT (background until-loop, `sleep 60` inside,
loops under 170 s per Bash call) and retry; never skip the GPU; give up only after 45 min continuously busy. A run takes
3–5 min; in a Bash call it moves to the background after 180 s — wait on its output.

Shots: CITY=versailles-mini, SHOTS_SETTLE=40000 (statues load after the camera), tools/shoot-landmark.sh (it queues on the
shot lock). Final judging shots at medres (SHOTS_MEDRES=1) from two sides at rider height.

Typecheck: `npx tsc --noEmit -p .` (slow: background it). Errors in tools/rider-traffic-soak.ts are not yours.

Do not commit. Report: per piece the photo/crop, height, attempts, look-sheet path, published or not and why; your edits;
absolute paths of the final medres shots; an honest verdict; lessons for MODLY.md.
