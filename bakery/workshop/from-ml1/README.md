# Found on the render machine, 29 December 2026

Scripts and lists that stood only there, and what they say about gaps in the other folders of the workshop. A record, like the rest: nothing here runs. Home folders are written `/home/OWNER`.

## People (`runtime/assets/people/cast.bin`)
The chain from the dressed people on is whole now, each step compared by hash:
1. `cast-dressed.bin` + `cast-run-clips.bin` (source `cityengine-cast-bakes`), `../people-clips/addclips.py` -> `cast-before.bin` (source `cityengine-cast-before`). Done again on 29 December: the same bytes.
2. `../clothes-mending` -> `cast-before-hands.bin` -> `cast.bin` of the game.

`cast-run-clips.bin`: a bake of 23 December, 18:27, with a `people-bake-run.cpp` that is `runtime/tools/people/people-bake.cpp` as it was in commit `d064a14c`; its `dress-bake.cpp` is that of `77c78916`. Still not known: with which files `cast-dressed.bin` was baked. `people/one.sh` is a test of single outfits.

## Shop rooms (`public/shop-interiors`)
- `rooms/rooms-ml.sh`: first round. `rooms-more-*.sh`: second (`draft2`, `d3` are trials; `final2`, `tables` = final3; final4 is `../rooms/new.sh`). `rooms-sf-go.sh`, `rooms-sf-pk.sh`: bars and hotels. `rooms-fast-pk.sh`: joins all with the fast-food rooms and packs. Its eight sheets are byte for byte the game's (`paris` is now `french`, `sf` is `american`).
- `rooms-more-near.py`: an older `near.py`.
- The `-web` and `-web-s` sheets are made by `tools/shop-interiors/flat.py` (in git) from the `-m` sheets.
- Renders: source `cityengine-shop-room-renders`.

## Statues, props, food
- `statues/`: `evening.sh`, `photo-batch.txt` the runs; `solid-k.sh` closed skins of the second batch; `foch-run.sh`, `foch-sabre.py` Foch (shape: foch-a, seed 1234); `own/` Briand's relief; `spec1.json`, `spec3.json`, `spec5.json` inputs of `../statues/make.py` for the bridge figures; the small `.py` make sheets and cut-outs.
- `food/`, `props/`, `generic-statues/`: the queue scripts, and the copies of the props scripts that ran for the generic statues.
- Shapes and pictures: sources `statue-shapes-raw`, `hunyuan-generic-statues-raw`, `flux-props`, `flux-food`, `commons-statue-photos-paris`, `statue-photos-guided`.

## Trailer and splash
`trailer/fin.sh` is the last script of the December takes. The game does not have what it made: `trailer.mp4` (5 December) and `og.jpg` (7 October) are older than the takes, and the eight splash pictures are other pictures than those `../trailer/pics2.py` makes from the takes. How the ones in the game were made is still not known.
