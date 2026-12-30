# Workshop: how made assets were made

Scripts, prompts and lists that made game files once, by hand or with an AI model. They stood only in git-ignored folders of `runtime/build` until 29 December 2026. **They are a record, not steps**: nothing here runs in a bake, and paths, hosts and working folders are those of the day. They still say `build/live/...`; that was `runtime/build/live/...`.

What came out stands in `indexes/asset-index-cityengine-*.json`; what went in and still exists stands in `bakery/sources/`. Home folders are written `/Users/OWNER` and `/home/OWNER`. The address of the rented machine is replaced by `RENTED_HOST` / `RENTED_PORT`.

The `.md` files beside each README are the working notes of the time, copied unchanged. They are the best account of what was judged good or bad, and why.

| Folder | Game files |
|---|---|
| food | `public/food` |
| props | `public/props` |
| statues | statues made or cut in this repo, bridge masks |
| generic-statues | the `gs-*` stand-in statues |
| people-clips, clothes-mending | `runtime/assets/people/cast.bin` |
| kiosk-covers | `public/affiches/kiosk*.webp` |
| greens | `runtime/assets/greens` |
| sign-fonts | the Noto fonts behind `runtime/assets/signs/scripts.*` |
| cars | checks on `runtime/assets/cars` (its real scripts are in `runtime/tools/cars`) |
| rooms | checks on `public/shop-interiors` (its real scripts are in `tools/shop-interiors`) |
| letters | choosing the places for large 3D lettering |
| trailer | `trailer.mp4`, `public/splash`, `og.jpg` |
| tripo | finding the reference pictures of the Tripo models, for the credits |
| gardens | the drawings behind `runtime/data/cities/paris-centre/fixes/gardens/plans.json` (`write.ts` writes it) |
