# Modly: photos to GLBs on ml1

How the game turns photographs of sculpture into GLB models, using Modly running headless on ml1. Written down from
working notes, 2026-12-04. For the procedure an agent follows to model one monument, see
[MINOR-MONUMENT-BRIEF.md](../archive/landmarks/MINOR-MONUMENT-BRIEF.md). Its first step, choosing between procedural, GLB or both, is
summarised at the end of this file.

The tooling lives in **assetkit** (`~/assetkit` on the Mac), not in this repo:
- `tools/img2glb/README.md`: the commands.
- `tools/img2glb/PROCESS.md`: the full batch cycle, which machine holds the truth, the bugs met so far and the improvements wanted. Read it before any batch work.

## The machine

- **ml1:** VM 102 on the Proxmox host pve2.internal.
  - Ubuntu 24.04, RTX 3080 12 GB, ~113 GiB RAM, 24 cores.
  - 192.168.10.145 (DHCP); SSH as `dfeldman`.
  - It shares the GPU with the wingame (100) and winvr (107) VMs, so only one of them runs at a time.
- **Modly 0.4.3** runs headless as the systemd unit `modly.service`.
  - `modly on|off|status`, in /usr/local/bin/modly (copies are in assetkit tools/img2glb/ml1/).
  - The desktop app's autostart is parked in ~/.config/autostart-disabled/.
- **One GPU mode at a time:** `mlmode llm|image|tts|music|3d|off|status` switches ml1's GPU between the LLM, ComfyUI image generation, TTS, music and Modly (3d).
  - It stops everything else, then starts the target.
  - `modly on` stops the LLM, and `llm on` stops Modly.
  - The mode survives reboots.
- **Hub:** a web UI and API at http://192.168.10.145:9000.
  - `/api/3d` is for single Modly experiments only (turbo, ~70 s).
  - **Hazard:** any hub call for an image, speech or music switches the mode and kills a running img2glb batch mid-item. Do all images first, then all 3D.
- **Other tools on ml1:**
  - ~/assetkit is copied there by rsync; it is not a git clone.
  - Blender 4.5 and Node 22 are in ~/apps; KTX-Software comes from its deb package.
- **Never run Hunyuan3D 2.1 on the Mac.** On the 24 GB Mac it took 2 h 47 min and macOS killed processes for memory (2026-10-31). Turbo is the only model that is acceptable locally, if at all.

## Which Modly model

From the five-statue test (2026-11-02):

| Model | Speed | Result |
|---|---|---|
| Turbo | fast | rougher |
| Hunyuan3D 2.1 (patched) | ~2.5 min an item on ml1 | cleanest; the default |
| Trellis2 (`--model trellis2`) | slower | most detail, but often broken meshes; it crashed with a CUDA error on the Moncey statue |

**Output size:** about 5k triangles with 512 px KTX2 maps, 400–610 KB a model. The game decodes KTX2 offline (src/render/ktx2.ts).

## Two ways to run it

### Guided: one piece, from hand-picked crops

Use this for the sculpture on a monument: a fountain figure, a statue on a column, a vase, a mask. Run it on the Mac, from ~/assetkit:

```
tools/img2glb/guided <id> '<photo or Commons original URL>@x0,y0,x1,y1' ['<another>@…'] --height <m> --name "…" [--model trellis2] [--use N]
```

- **What it does:** it makes the model on ml1 straight away (2–6 min). It brings back `public/img2glb/guided/<id>/*.glb` and a look sheet `.img2glb/guided/<id>.jpg` (the cut-out, then three renders).
- **The crop:** fractions of the photo, tight round the one piece. You can give several crops; the cut-out stage keeps the cleanest, or the one named with `--use N`.
- **To try again,** rerun the same id with new photos or `--model trellis2`. `guided <id> --reject` moves a dead attempt into `_rejected/` on both machines.
- **Publish** with `guided <id> --publish --no-make`. This records it in the assetmgr index `assetkit-models-paris` and uploads that index to the shared bucket. The height travels in the index, so set `--height` right first.
- **Load it in the game** with an entry in public/landmarks/paris-statues.json (the statue pool, src/render/statues.ts): `"asset": "<id>"`, then either its own lat/lon or `"attach"` to a landmark.
- **Running beside other agents:**
  - Runs queue on a flock on ml1 (`.img2glb/gpu.lock`, which prints who holds it), and publishes take a lock on the Mac. Several agents can run guided at once.
  - It refuses while a batch holds the GPU: wait with an until-loop, not sleep.
  - In-game shots queue on tools/shot-lock.ts.

**Lessons:**
- **Water:** crop away running water, or the jets become slabs.
- **Pale stone against a pale sky** defeats the cut-out. Paint the sky out of a local crop (PIL) and give guided that file.
- **Portrait photos:** guided ignores EXIF rotation, so turn them upright first.
- **Commons originals:** download with curl, not Python urllib (it gets 429s).
- **Identical pieces** (four lions) are one model placed several times.
- **A long group is several pieces, not one strip.** A 6:1 crop of a whole group (the Apollo chariot, 2026-12-04) came back
  as a flat plate with stumps: Hunyuan fills the base like a dish and loses legs and bodies. Crop each figure (or a tight
  cluster) near square from a close-up photo, make them separately and place them by hand in the builder's frame.
- **Several crops:** the cut-out keeps the *cleanest*, which may be a grey glass-plate slide over a colour photo. Give one
  crop, or `--use N`, when colour matters.
- **Hunyuan or Trellis2:** Hunyuan gives smooth surfaces but loses limbs in multi-figure bronzes; Trellis2 keeps legs and
  separates figures, with crumpled low-poly surfaces and stray holes. Try Hunyuan on a single figure first.
- **Commons API search:** `generator=search&gsrnamespace=6`; send a User-Agent with thumb requests.
- **Timing:** a run takes 3–4 min; in a Claude Bash call it goes to the background after 180 s, so wait on its output.
- **Attached statues' y:** `attach.at` y is measured from the host's `host.y` (the terrain height under its centre), NOT the builder's `fit.grade`; they differ by metres (Bassin d'Apollon: grade = host.y + 3.1). Read the world y of the target surface (e.g. a `water:*` mesh bbox via look-at `--eval`) and subtract host.y. Statues draw in group 3 over the water, so hide a model's grey base slab under an opaque cap (the builder's island at water level), not under the water.
- **Attempts:** at most 3 per piece. A flat procedural stand-in for sculpture is a last resort, and must be reported as one.

### Batch: hundreds of statues

Use this for the statue list (docs/landmarks/PARIS-STATUES.md, about 1,100 Paris works). A folder is one item: its photos plus an `about.md` with name, artist, place and height. The best photo is chosen automatically, weighted by the order in about.md.

```
img2glb dir 'statues_to_model/paris/*' --name paris --chunk 100
```

- **Unattended on ml1:** `modly on && setsid nohup sh -c '…; modly off' &`. Each item takes about 2.5 min and about 35 MB of working space.
- **Around the clock:** `tools/img2glb/ml1/keep-going models/img2glb/paris.json` runs batches of 50 (log in .img2glb/keep-going.log).
  - On the Mac, cityengine `tools/statue-photos.sh` downloads photos and copies finished folders to ml1 (log /tmp/statue-photos.log). Rerun it after a Mac restart.
  - After any restart, check `pgrep -af ml1/[k]eep-going` on ml1, and that statue-photos.sh is running on the Mac.
- **The cycle:** one review batch of 50, then the review page, then a `redo --reviewed` round, then tick it reviewed, then the next batch. Each new batch also needs `img2glb sizes` and the Haiku readers (PROCESS.md step 9).
- `tools/paris-statues.ts --photos=N` fills the folders, keeping the ones already there.
- **Heights:** the Paris about.md files have none, so those models are scaled to 1 m.
- **San Francisco is done with Tripo.** Every SF folder already has a Tripo model in public/landmarks/san-francisco-statues.json under another id; never img2glb them.

## Placing the models in the game (lessons from the Versailles round, 2026-12-04)

- **Rescaling without the GPU:** `guided <id> --publish --no-make --height N` does NOT change the published height. Edit
  `height`, `width`, `length` and `extra.model.scale.metres` in `~/assetkit/public/img2glb/guided/<id>/meta.json`, then
  `guided <id> --no-make --publish`. A statue entry's own `"height"` also overrides the index scale.
- **Plate bases inflate the bounding box** (a reclining Cérès: 4.5 × 5.5 m box for a 2 × 3.4 m figure): judge size by the figure.
- **Shots:** look-at `--bearing=0` puts the camera north of the target looking south. Statues load after the camera: use
  `--waitfor` on `statue:<id>`. Use your own scratchpad subfolder; agents overwrite each other's files.
- **`attach.at` y is the model's base** (it is placed at `at.y` minus the model's min y), measured from the host's y as the
  statue pool sees it, which is NOT the builder's grade (0.5–3 m off). Find it by ray-picking the landmark mesh in the page, or
  from the landmark mesh's bounding-box min y (= grade − 0.2); per piece on a slope (the Allée d'Eau falls 17 m). The values
  are tuned to the bake: re-check them after a rebake.
- **Base slabs:** pieces that stood in water come back on a grey slab. Hide it under an opaque cap at the water line: statues
  draw in render group 3, over the water, so water hides nothing.
- **Colour:** Modly's photo colours come back brown or near-black. A statue entry's `"shader": "gilt" | "marble" | "bronze"`
  (src/render/statues.ts SHADERS) draws it in a shared material instead. White marble photos can also be darkened before the
  run (brightness ~0.72, contrast ~1.15) to keep a usable texture.
- **The fountain jets** (tools/versailles-fountains.py → paris-fountains.json) are drawn through any sculpture in their path:
  move the jet origins onto the figures' mouths.
- **Repeats are cheap:** the statue pool loads each (file, LOD, shader) once and instances it per entry. `MAX_LOADED` (24)
  counts distinct files, `MAX_PLACED` (200) counts copies, so 26 identical frogs cost one file (2026-12-04).
- **Debugging a missing statue:** validate public/landmarks/paris-statues.json first (one bad entry hides every statue);
  statues are TransformNodes `statue:<id>`: look-at `--waitfor="!!window.__scene.getNodeByName('statue:<id>')"`.
- **Shots:** look-at's HEIGHT/PITCH form puts the camera height/tan(pitch) back from the target and aims `--aimh` (default
  8 m) above the ground; `--dist` is ignored there. Landmark centres from lat/lon can be ~8 m off: read the bbox with `--eval`.
- **Shared JSON:** edit paris-statues.json only with a script that re-reads it just before writing and parses its output.
- **Queues:** with five agents the GPU lock waited up to 40 min and the shot lock 25 min. Never run `--model trellis2`
  unattended: it hung the GPU for 35 min. Killing a local `guided` leaves its ml1 `flock -n 9` waiter: kill that too.
- **No photo on Commons** for minor pieces (the Enfants dorés putti, the Amour sur un dauphin): look on Flickr, Panoramax or
  the château's press images, or ask the owner; don't substitute another work.

## Tripo, the other GLB source

Tripo is a paid service: about 100 models a month on the owner's plan.

- **Good for:** statues, sculpture with complex curves, finials, complex domes and fountains, boats seen from a distance.
- **Poor for:** anything building-sized you can ride up to (low resolution, imperfect surfaces), transparency, and repetitive geometric architecture.
- **Candidates** go in docs/landmarks/PARIS-TRIPO-NOTES.md, ranked.

## Procedural, GLB, or both: when each

The full rule is in [MINOR-MONUMENT-BRIEF.md](../archive/landmarks/MINOR-MONUMENT-BRIEF.md), section "Choose the route". In short:
- **GLB only:** the whole monument is sculpture on a plain base, such as a statue, a bust, a sculpted group or an abstract piece. Use a statue-pool entry with its own lat/lon and a procedural `plinth`, and no builder.
- **Procedural only:** architecture with no sculpture in the round, such as basins, obelisks, columns, walls, steps, pavilions and memorial slabs.
- **Both:** architecture that carries sculpture. Build the architecture procedurally and `attach` the guided GLBs to it.
