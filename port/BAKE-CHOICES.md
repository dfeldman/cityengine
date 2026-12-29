# The bake's city checks, choice by choice
**On hold (owner, 29 December 2026): the whole bake system will be redone, but only after the runtime is at 100 %. Until then nobody works on the bake.** This page is input for the redo. Two bake commits that port-traced lacks were picked onto the local branch `bake-commits`, neither tested nor merged.

Lines of `tools/bake.ts` in this branch (29 Dec 2026). "Field" is what should decide instead, a new top-level field of `port/data/regions/*.json` or of `city.json`, which `bake_regions.py` hands on in `src/city/regions.json`; the bake reads it as `streetRegion.<field>`. "Plain" = only a switch, a lookup is enough. "Source" = the code behind it reads one country's files, so the field names the source and a new city needs a reader of its own.

**Not replaced yet, on purpose.** The bake that is worked on is the main checkout's (`/Users/dfeldman/cityengine/tools/bake.ts`), some 310 lines longer than this one, with changes of others not committed. Do it there, or after the two are joined. It has two more such choices: `ARCADE_CUT` (cut arcades out of house fronts; field `arcades`, plain) and a second use of the building record for heights. Proof for each step: bake `sausalito-mini` and one of the Paris -minis before and after in a copy of the tree. **Trap:** `tools/cache` in a worktree is a link to the one shared cache; a copy made with `rsync -a` keeps the link, and the bake then writes over `tools/cache/bake/<city>` for everybody. Give the copy a real folder first.

| Line | Decides | Field | Kind |
|---|---|---|---|
| 629 | disused railways are drawn (Petite Ceinture) | `disusedRails: true` | plain |
| 904 | port service roads and paving stones count as cobbles | `cobbles: {ports, pavingStones}` | plain, from `roadPaint` |
| 995, 999 | which building record is read (SF parcel rolls, Paris APUR) | `buildingRecord: "sf-rolls" / "apur"` | source |
| 1055 | stated storeys to true heights | `storeyHeight: 3.1`, `heightLimit: 37` | plain, needs the record for towers |
| 1075 | storeys from the record's height | `buildingRecord` | source |
| 1268 | roof material from the record | `buildingRecord` | source |
| 1292 | parking lanes along the kerb | `parkingLanes: "paris"` | plain, from `roadPaint` |
| 1599 | outlines of houses from the record | `buildingRecord` | source |
| 1660 | walls of steep lean-to roofs stop at the eaves | none: right everywhere | drop the test, then look at SF |
| 1735 | what became of a railway (own list) | `railRecord` | source |
| 1928 | ground from IGN lidar | `groundSource: "ign"` | source |
| 2479 | the raised plaza of La Defense from BD TOPO | `places/raised-plazas.json` of the city | source |
| 2684 | tiles with a railway ship the fine ground | `fineGround: {rails: true}` | plain, needs a fine source |
| 2709 | quay walls and lower quays | `lowerQuays` (is there already) | plain: ask the field |
| 3136 | ground at the ends of river bridges is laid, not measured | `riverLevel` is there; add `laidBridgeEnds: true` | plain |
| 3211 | a funicular's track is a straight deck | `straightFunicular`; SF has cable cars on streets, no funicular | plain |
| 3591 | parallel lanes over a bridge become one road | `mergeBridgeLanes: true` | plain |
| 3618 | one level where a bridge lands (plates) | `bridgePlates: true` | plain |
| 3765 | roads over a cut that OSM calls no bridge become one | `unmarkedOverpasses: true` | plain |
| 3864 | bridge ends lifted to the street | goes with `bridgePlates` | plain |
| 3867 | rails under bridges are not asked for clearance | `railSource: "own-levels"` | plain, from `roadPaint` |
| 3874 | heights of foot bridges from BD TOPO | `deckSource: "bdtopo"` | source |
| 3891 | walkways of La Defense | `places/raised-plazas.json` | source |
| 3900 | stairs where a foot deck ends in the air | `deckStairs: true` | plain |
| 3914 | room under decks for what passes | `deckClearance: true` | plain |
| 4034, 6581 | foot bridges end in ramps, humped or not | `footBridgeRamps: true` | plain, one field for both lines |
| 4092 | tunnels get a lid of ground | `tunnelLids: true` | plain |
| 4175, 5053 | roads meet decks only upwards, ramps too | `meetDecksUp: true` | plain, one field for both lines |
| 4478 | railways' heights from the fine ground | `railSource: "own-levels"` | source |
| 5102 | foot ways lying on tracks are taken off | `footWaysOffTracks: true` | plain |
| 5170 | public buildings have no shops, old mansions are stone | `buildingRecord` | source |
| 5462 | houses under a deck are cut to fit | `capUnderDecks: true` | plain |
| 5567 | fences round parks | `parkFences: true` | plain, one more download |
| 5622 | gardens traced by hand | none: use them if the city has a file | plain |
| 5682 | houses standing inside a river bridge's outline go | goes with `riverLevel` | plain |
| 5711, 6632 | most trees a map may have | `treeCap` | plain number |
| 7114, `tools/rides.ts` 22 | paths of gardens can be ridden | `gardenPaths: true` | plain |

Outside `bake.ts`: `src/city/plantings.ts` 268 (tall street trees: `matureTrees`), `src/city/ridefile.ts` 58 (`oneDeck`), `tools/devmaps-prep.ts` 272 and 504 (only the debug map).

First to do: 5711/6632, 7114, 629, 5102, 5462, 3591, 3900 and 3914 (plain, nothing around them). Then `bridgePlates` with 3136, 3618, 3765 and 3864 in one go: they lean on each other. The sources last; without one a new city has OSM's own heights and the coarse ground, which is what San Francisco has for most of these.

## State of the main checkout, looked at on 29 December 2026, 11:15 (nothing changed there)
- `tools/bake.ts` there was last saved on 18 December, and no code file after 19 December: old unfinished work, not a session at work. 80 files, +2431 -609, not committed; 61 more untracked.
- None of the added lines in its bake.ts compares a city's name, so the table above holds; line numbers move.
- Its branch `versailles-detail-regions` has 100 commits that port-traced lacks, among them two of the bake: afe6e284 (sea bed under open sea) and 3fe03c8e (fine ground on San Francisco's Bay shore). The maps we ride were baked with that line of work.
- So, in this order: commit that work on its branch (the owner's word is needed), bring the bake's commits into port-traced, then replace the checks one by one, each proven on a -mini map with identical output.
