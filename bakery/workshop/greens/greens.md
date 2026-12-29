# READ FIRST: greens-5, 23 December, evening (greens-4 below; where they differ this holds). Not committed.
SEEN (build/live/greens-4.jpg, one view a city, stills by day): Paris 48.841742,2.347919 square iron grille round the trunk; San Francisco 37.7601,-122.4833 a row of brick-edged soil beds in the pavement. So the drawing was never at fault. Mark height is right in both.
- Lanes: settle() has the ride graph (feet::setLanes, called in ride_port.cpp after loadRide). Every 8th tile: beds in a ridden lane 101 -> 0 (Paris), 68 -> 0 (San Francisco); trees with a bed now 7,989 of 11,284 and 7,534 of 9,158.
- Round 1 showed the trunk half off its grille: beds stepped .35 m aside but trunks are about 1 m thick. PIT_SHIFT is .15 now, and a bed's corner may lie over a lawn (not its middle). Round 2: nearly centred. In San Francisco the trunk stands at the front rim, with a dark patch just outside the bricks (not looked into).
- Lawn borders thin out with distance: tune/city.conf [furniture_port] TURF_FULL 14, TURF_FAR 48, TURF_DENSITY 1, TURF_NEAR 9 (before: the whole tile within 70 m of its rim, blade by blade to 18 m). Drawing only, the marks stay.
- Triangles, reckoned from the shape, not measured: a far piece about 136, a near one about 1,036. Average tile 219 pieces (Paris) and 124 (San Francisco), so 30,000 and 17,000 if all were drawn far; the cap of 3,000 pieces would be 408,000. How many the thinning leaves is not counted.
- Frame time: NOT KNOWN. Two starts on the rented machine at 48.8418,2.3482: with borders 18.0 to 18.6 ms, without 28.4 to 29.0 ms. Backwards, so other games' load decides it.
NOT SEEN: the lawn border itself, in either city (the view meant for it was lost), so neither its look nor whether pieces pop while riding.
Next: 1. lawn border: "ll=48.841800,2.348112 bearing=270 dist=2.6 up=1.5 aim=0.1", then riding past it. 2. frame time in ONE running game, back and forth: TURF_DENSITY is read each frame, change it in the conf file beside the game. 3. city_furniture_test (golden) not run.
Trap: the first view after a start was lost in all three rounds (go3.sh, go5.sh): give the first view twice.
Tools: build/live/lawn/go5.sh (pictures and time), go6.sh (both cities); tree_feet "at" lists each bed's step aside (off) and the lawn's edge points (EDGE lat,lon).

# READ FIRST: greens-4, 23 December (older text below; it is wrong about the cause of the missing beds)
Tree beds and lawn borders are rewritten and counted without a window. NO PICTURE has been seen. Not committed by this helper, but commit efcc5cac (garden kit) took these files in with it. No sheet greens-4.jpg. Nothing ticked.
## Tree beds
- Cause, San Francisco, proven by count: geo/tile.hpp:268 writes the tree's fifth number as park + 2 * form; "tree pits" in geo/city_furniture.hpp skipped every number but 0, so every tree with a known species (8,681 of 9,158). Only the park bit is tested now (goldens keep the old test).
- Paris: NOT that cause (no tree there carries a form). The marks were already made: 2,618 beds for 11,284 trees with the old rule, 7,605 with greens-3's. Two trees at 48.8418,2.3482 were refused because the map has a lawn under the paving that is drawn over it; one of the two has its bed now, the other stands on drawn lawn. Why greens-3 saw none by 8 trees is therefore NOT explained in Paris: perhaps those trees had none, perhaps the drawing. Only a picture tells.
- Ruled out by reading, not by picture: the kinds are in furniture_port's distance tables. Height: beds were y .17 while the paving is drawn at .15 to .23 there, so some lay under it; they now lie .02 over the drawn surface.
- New geo/green_feet.hpp settle(), called in godot/src/ground_port.h before clearFurniture: a grid of the ground as drawn (0.25 m). No bed on lawn, road or ridden path; near one it shrinks (to .62) or steps .35 m aside. The 2.6 m reach into the road is gone (parking strips get none either).
- Counts, every 8th tile of each city (1,600 and 1,152 tiles; not all of them), trees outside parks: Paris 2,618 -> 8,054 of 11,284; San Francisco 41 -> 7,669 of 9,158. "Before" is GP_PLANTOLD=1.
- NOT 0 YET, against the ride graph: 101 beds in Paris and 68 in San Francisco touch a ridden lane (old rule in Paris: 63). Most (84 and 59) are ride edges whose id is not in the tiles read, the nearest tile edge 2 to 7 m away; the test does not explain why. settle() only knows the tiles' edges.
## Lawn borders
- They follow the drawn green's outline (same grid), not the map's ring; the old code is taken out of city_furniture.hpp. 350,158 pieces in the 1,600 Paris tiles, 143,282 in San Francisco's 1,152. greens-3's rule laid 137,199 and 22,507: cost in triangles and frame time NOT measured.
## Next
1. Lane = 0: give settle() the ride graph's segments (tests/tree_feet.cpp shows how), or drop those beds from a list; run feet.sh again.
2. Pictures: `python3 tools/job.py run feetp 'zsh build/live/lawn/go3.sh paris-centre f3p "" VIEWS'` (rented machine). Paris: "ll=48.841742,2.347919 bearing=60 dist=4 up=1.7 aim=0.2" (grille with guard), "ll=48.841837,2.348025 bearing=60 dist=3 up=1.6 aim=0.1" (the cured tree), "ll=48.8418,2.3482 bearing=250 dist=6 up=1.7 aim=0.1" (lawn). San Francisco: ll=37.760085,-122.483411 and 37.760159,-122.483294.
3. If a Paris grille is still missing in the first view, the fault is in the drawing: look there, not at the rules.
4. Frame time with the new borders; the golden test city_furniture_test (not run); part 3, the ready-made crowns (not begun).
## Tools
- tests/tree_feet.cpp: `tools/ml1.sh build tree_feet`, then `run 'ENGINE_REPO=/scratch/ce bin/tree_feet CITY at LAT LON 2>/dev/null'` (TOPS=1: the ground after the cut) lists each tree within 25 m, its bed and the layers under it. `zsh build/live/lawn/feet.sh 8`: the sums, about 3 minutes.
- tune/city.conf: four dead lines removed (BED_IN_ROAD, TURF_PUSH, TURF_Y, TURF_MOST).

# READ FIRST: greens-3, 23 December (older text below)
None of the three worst plants is cured in a picture. Code is written, builds and runs in both cities; nothing committed. Sheet build/live/greens-3.jpg (all AFTER; 4 Paris, 4 San Francisco; older views: g2/p1.jpg, g2/s1.jpg). GP_PLANTOLD=1 = old plants (never run). Two of three picture rounds used.
## 1 Tree beds: NOT DRAWN anywhere
- geo/city_furniture.hpp "tree pits": now any tree on hard ground (squares, San Francisco, up to BED_IN_ROAD 2.6 m into the road, there with setts/brick at BED_ROAD_Y); only grass etc. refuses, a park ring only when more than BED_PARK 4 m off the paving.
- Seen: no bed under some 8 trees in two rounds, San Francisco's on plain pavement too. The old rule should have accepted those, so the cause is probably BEFORE this rule or in the drawing, not known which. First steps: count per tile the trees read, refused by (*pl)[i+4] != 0 (what is that number?), and beds marked; print x, z of one bed and photograph it from 2.5 m.
- Not judged: whether a bed 2.6 m into the road is in the bicycle's way.
## 2 Turf edge: drawn once, in the wrong place; not seen since
- geo/furniture_fine2.hpp turfEdge (kinds TURF_EDGE, TURF_EDGE_B; near ~480 blades a metre, far 28), placed after the tree pits, at most TURF_MOST 3000 m a tile.
- Round 1 (rings of park, grass, garden): a brown strip ran across open paving at 48.8418,2.3482: a park's ring is not where the green ends. Round 2 (grass and garden only): that line is gone, but the lawn there still has its bare sharp edge. The drawn green's own outline is needed (city_ground.hpp), not the area's ring.
## 3 Leaves: no change seen
- foliage_lit.h: uniform leaf_cut (small leaves cut into the cards within 15 to 24 m, own tone, rounder normals, more light through). Set only in veg_port.h for GENERATED trees. At 48.8418,2.3482 the leaves are still large and dark (crop, round 2). Guess: those trees take the shipped GLB path, or leaf_cut does not arrive; check which, first.
## Not done
Triangles and frame time, before or after (build/live/lawn/time.py shows how: `do "frames N"`); bushes on pitches (not looked at; steps in people.md); a yardstick view 37.772021,-122.437934 dist 5.2 now lands between a fence and a wall. `log` gave no TURF or COURTPLANTS line (it returns only the tail).

# READ FIRST: state 23 December, 17:35 (greens-2; older text below)
Done: E4 wires only. NOT done: the three worst plants, and all of the street furniture (bins, benches, bollards, racks, letter boxes, hydrants, cabinets, stickers): no code changed for them.
## Wires
- geo/wires.hpp (radii, sag, drops to houses: TUNE), shaders/wires.gdshaderinc (least width WR_DOTS, fade WR_FADE 110..190 m). Filled in geo/city_clutter.hpp at the wooden poles, geo/overhead.hpp for the tram's contact wire; part "wires" in godot/src/ground_port.h, cemeteries_port.cpp. Goldens keep the old boxes (WIRES_ON is set by the game).
- Seen (still pictures by day, San Francisco, build/live/g2/s1.jpg): three lines on the cross arms, thick and thin telephone cable below, sag, whole and thin into the distance, some lines to houses.
- Not seen: shimmer in motion, night, the tram's contact wire for certain, tile borders, wires against walls (blending), frame time and triangle count. Wires do not run on from one street's poles to the next.
- The bake failure 'b_tr' (variant 17018de8053ceb74) is cured: a vertex shader has no tr_eye; it takes CAMERA_POSITION_WORLD * (1, 1, -1). The key stays, since the variant only includes the file.
## Seen in four Paris streets (build/live/g2/p1.jpg, code from before; hedges and potted plants were in none of them)
- Crowns near the eye: large leaves, flat, yellow against near black. San Francisco's the same: dark, cut-out leaves.
- Trunks come straight out of tarmac or paving: no pit, grille or root flare (48.8418,2.3482 and 48.8418,2.3472).
- Grass: a flat green sheet with a sharp edge, no blades over the kerb (48.8418,2.3482).
- A torn-edged red patch of pavement at the same place; a wide pavement almost empty at 48.8482,2.3000.
## Next
1. Tree feet: why does geo/city_furniture.hpp "tree pits" skip these trees (onPavement false in squares and wide paving?); give every street tree on hard ground a pit. San Francisco: check 37.7601,-122.4834.
2. Grass edge: a fringe of blades along lawn borders near the rider. 3. Leaves of crowns near the eye: smaller, less contrast.
4. Look at hedges and shop pots (round.py aims at kinds 116 and up), then the furniture from 2 to 3 m, kinds in geo/furniture_marks.hpp.
5. Ride under the wires (video or a few pictures 0.3 m apart) for shimmer; once by night.
## Trap
Never send two `shot`s to one game: live.py then answers one command too early and the pictures are missing. Cure: wait till the log's last DO is "wait 0.05", then ask once. Views: build/live/g2/p.sh, s.sh.

# Greens: leaves, tree feet, pots, grass (state 23 December, about 12:35)
Goal (order): 1 fallen leaves near the rider; 2 tree feet; 3 pots and planters; 4 grass at the rider's distance, then bushes and beds. Sheet build/live/greens.jpg, before/after, at the yardstick streets of both cities.
## Seen in a picture (Paris, g1.jpg and g2.jpg in build/live/lawn/)
- Leaves: rue Mouffetard right: dense band of curled leaves in the gutter, few in the lane. Bd Saint-Germain: a band along the kerb, seen from far only. Rue des Rosiers: few trees, few leaves.
- The game with all code below builds and runs on ml1. Its log counts pots, weeds and balcony boxes per tile (GP_TERDEBUG=1), but NONE of them is in a picture yet.
## Written, not seen
- Leaves kicked by the bike, gusts, falling from crowns: godot/src/leaves_port.cpp step(). The leaves' shade close up. All of San Francisco.
- Scanned pots, plants, weeds (Poly Haven, CC0, credited): does the picture array arrive in the shader? Look first at one pot from 2 m.
- Open tree beds (treeBed, fine::BED_*): two plane trees on bd Saint-Germain (g2 views 1, 2) showed neither grille nor bed: is kerbside.onPavement false there?
- Bark scans over the trunks: veg_port.h barkMaterial, foliage_lit.h `bark`. Trunks in g2 look like plane bark, not judged close up.
- From before: bushes, flower beds, trunk foot (Paris, by day and night), Luxembourg shards (geo/ground_conform.hpp inGarden). Agent a8564d1da483b824c waits for word on the shards.
- Count in 294 Paris tiles: 1,551 pots, 8,926 weeds, 29,275 balcony boxes (5 pieces each: too many, frame time not measured). BALCONY_GREEN lowered from 0.16 to 0.05 after that; not built since, syntax checked.
## Next three steps
1. One Paris game, cameras from places in the log/data: a pot 2 m, a weed at a wall, a balcony box, a tree bed 2.5 m, the kerb on bd Saint-Germain from 3 m, Luxembourg gravel, par.sh views. Fix what is missing.
2. San Francisco: `zsh build/live/lawn/gs.sh h2`. Then a ride to see leaves fly up.
3. The straw-yellow strip, quai de la Tournelle (x 1643, z -1149; g2 view 3: a sharp-edged straw patch at the wall's foot). Guess, not checked: shaders/road-material.gdshaderinc ~440 `dry_` reads a negative vHalf as "dry hill" (city_ground.hpp buildBase writes alpha -0.3 there), and another strip carries a negative vHalf too. Then greens.jpg, bushes.jpg, lawns.jpg.
## Files
- geo/leaf_fall.hpp scatter(), kindOf(); godot/src/leaves_port.{h,cpp}; shaders/leaf-ground*.gdshader*; hooks in veg_port.h tile(), litter_port.h leafSeason(), ride_port.cpp (m.leaves).
- tools/greens-bake.py -> assets/greens/*; geo/greens.hpp put(), enum Green (order = ITEMS in the script: add at the END only); geo/green_places.hpp potted(), onBalconies(), places(); geo/balcony_spots.hpp (filled in buildings.hpp feature()); godot/src/terraces_port.cpp calls it; godot/src/furniture_port.cpp greenMesh/greenMaterial; shaders/greens.gdshader*.
- Tree beds: geo/furniture_fine2.hpp treeBed(), geo/city_furniture.hpp "tree pits". Door pots (DOOR_POT, DOOR_BUSH) are the furniture helper's (ab1547cee30a90064), who also waits to hear when greens draw right.
## Commands
- `zsh build/live/lawn/gp.sh TAG "ENV"` Paris, `gs.sh TAG "ENV"` San Francisco: build, wait for a place, 6 views, stop. Before pictures: ENV "GP_NOLEAVES=1 GP_NOGREENS=1". `python3 build/live/lawn/street.py CITY LAT LON [DIST]` finds a kerb camera by a row of trees. `sheet.py OUT COLS W FILE:INDEX:LABEL` makes a sheet.
- Plants again: scp tools/greens-bake.py to ml1:/scratch/greens; there: `/scratch/blender/blender-5.2.3-linux-x64/blender --background --factory-startup --disable-autoexec --python greens-bake.py -- /scratch/greens/ph /scratch/greens/out`; copy out/greens* to assets/greens.
- Good view: `ll=48.841827,2.348209 bearing=163 dist=5.2 up=1.6 aim=0.2` (Mouffetard). Bad ones in gp.sh: 1, 2 (camera across the road), 5 (against a wall).
## Traps
- tr_lay() on a round trunk swims (it uses world place times the tangent): bark uses UV and tr_picFree. Greens are drawn to 75 m, in full to 9 m; the third level is packed but unused.
- `ml1-live.py start` can hang after "open after": go2.sh watches for it. Waiting for a place took 5 to 25 minutes: prepare all cameras first.
- San Francisco has no formal garden in its data; lawn gold there (LW_GOLD) is a guess. Lawn pictures before 10:55 are in the old, lighter light.
