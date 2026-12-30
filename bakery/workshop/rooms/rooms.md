# rooms: photographed rooms behind windows
Goal: a fitting room behind every kind of window; big halls only where they belong; a shop's inside in the shop's own colours.

## Done and seen in the game (build/live/rooms-game.jpg)
- Flats, day and night, Paris and SF; SF school classrooms; office lobby, mall hall, hotel lobby in Paris day and night; SF hotel and shop rooms by day.
- Night level of lit flats beside lit blinds is right. Black legs under restaurant and pizza tables gone (seen in the room pictures, not in the game).

## Written, not seen in the game
- shopTint (own wall, floor, seat, panelling colours): good in an offline test of 8 rooms; one bake of 428 shaders passed. In the game not checked close up.
- New rooms italian x2, butcher x2 (both cities): seen as renders only. Hanging sausages fixed after I looked: that render was not looked at.
- SHOP_HALL_NIGHT raised 1.7 -> 2.4 after the last night picture and after the last bake. SF at night with the new light: no picture.
- A theatre's lobby in a theatre: NEVER seen. GPU memory of the sheets: never read from a log.

## Next three steps
1. Blank ground floors: SF malls (37.784898,-122.430318), SF theatre (37.763444,-122.411402), Paris cinema Le Balzac (48.872881,2.299845). facade.hpp `grand` should give glass there; look whether `street` is null or plan.ground is "plain" (noShops). My harness said glass, the game shows none.
2. One close picture (--view=1) of a tinted shop, a pizzeria, a butcher, a theatre; tick LOOK-NOTES "Shop interior that belongs" if good.
3. SF night sheet; judge the halls at 2.4.

## Files
- ../tools/shop-interiors: rooms*.py, props*.py (rooms), render.py, tone.py, pack.py (sheets + geo/shop_rooms.hpp), look.py (geo/shop_room_look.hpp; --list prints every room's colours, lamps, free depth).
- geo/shop_theme.hpp: RoomTheme, WALLS/FLOORS/SEATS, nearest(), themedWide() (theme sits in the pane's uv.x), lampsAt(). Palettes are repeated in the shader.
- geo/room_slots.hpp: fitting() (mall/store 900 m2, theatre 200 m2), grand(), hall(), window(); geo/building_use.hpp; tools/building-use.py.
- geo/facade.hpp planWall `grand`; geo/shop_interiors.hpp roomFor() (mall/store never in a shop bay), kindNamed() (italian).
- shaders/shop-interiors.gdshaderinc: shopTint, shopRoomRayN, shopTold, shopHall; godot/src/shop_interiors_port.h binds shopLooks, shopSlots.
- Shops helper a4f60ea1aa20c9ac8 owns shopfront.hpp, shop_display.hpp, near.py; it left the shader and shop_theme.hpp to us.

## Commands (all on ml1, nothing on the Mac)
- Pictures: `python3 build/live/rooms-tools/shoot.py paris-centre NAME day|night build/live/rooms-tools/vp.txt [--build]` (SF: san-francisco, vs.txt). Sheet and log land in build/live/rooms-tools.
- Render: rsync ../tools/shop-interiors/*.py to ml1:/scratch/rooms-more/si, then like rooms-tools/new.sh (~8 s a room). All room pictures: ml1:/scratch/rooms-more/all.
- Pack: ml1:/scratch/rooms-more/pk, PATH=/scratch/rooms-more/bin (cwebp stand-in), PYTHONPATH=~/.cache/uv/archive-v0/QjI8CoZ5LhE2Zk2-, `pack.py /scratch/rooms-more/all` (2.5 min), then look.py with /scratch/blender/now/5.2/python/bin/python3.13. Copy webp + both headers back TOGETHER.

## Traps
- Paris has 112 rooms: the limit of shopLooks[224] (shader) and the 112 in shop_interiors_port.h. More rooms: raise both.
- Room numbers move with each pack: use kind names. Add new kinds at the END of the lists in rooms.py (seeds go by position).
- Buildings with a landmark model never get these rooms: rooms-tools/modelled.json lists them; pick.py skips them.
- shoot.py has GP_TIME at start only. Paris glass shows moire rings and speckle at night (reflections, also on panes without rooms): not ours. Black door-like slabs stand before glazed ground floors: another helper's.

# Rooms behind glass: brightness (24 Dec)
Cause: a room's lamps were given x tr_unexpose (1 / the hour's exposure): as painted, whatever the daylight; the eye (up to 3.2 x in shade) then lifted them again. Its daylight was 2.4 to 2.6 x the sky's light on the wall outside, the sun came in through shadows, and no pane took anything but Fresnel.
RULE: a room's light by tr_room() / tr_sheet(), to the screen by tr_window() (or tr_behind() where a shader has its own mirror): shaders/traced.gdshaderinc, "rooms behind glass"; numbers TR_ROOM_*, TR_GLASS* in tune/shaders.conf. Lamps have one strength at every hour; by day nothing behind glass gets brighter than 0.85 of the wall beside it.
Check: python3 tools/check-rooms.py (reads the shaders, a second; run it after adding a room kind). In the game: TR_ROOM_DEBUG = 1 paints all that goes through the glass magenta (never looked at).
Paths moved to it: facade-material (painted panes, photographed shops, halls, flats, offices, paper on the pane, open entrances), signs-port modes 13 and 16 (goods and clutter in the window), glass.gdshaderinc (rooms, lobby, entrance lamp), landmark-surface, cartoon-material. Vehicles keep tr_pane.
Variety: SHOP_LIT_MIN/MAX 0.35 to 1.6 (was 0.65 to 1.15).
Pictures: `bakery/workshop/rooms/rooms-shots.sh TAG [times] [cities]`; numbers: `rooms-measure.py TAG…` beside it.
Room / wall beside it, before -> after (linear): noon Valencia St (sunny) 1.19 -> 0.19, Chinatown (shade) 4.12 -> 0.31, Paris 2.33 -> 0.20, 1.50 -> 0.14, 0.54 -> 0.11; dusk Valencia 2.09 -> 1.13, Chinatown 0.74 -> 0.52, Paris 0.30 -> 0.20, 3.39 -> 2.07; night unchanged within a tenth. Dusk has its own lamp level (TR_ROOM_DUSK).
Bakes: glsl430 and glsl300es, 646 variants: only 2 failed that are real, both rain.gdshaderinc (another helper's edit in progress). --phone=low, noon, Chinatown: 0.42.
Sheet build/live/rooms.jpg: rows SF downtown, Valencia, Chinatown, Paris x 2; columns noon, dusk, night, each before | after.
Not seen: the debug colour, a real phone or browser, theatres and malls, an office front close up from the street (the downtown row also holds other helpers' changes).

# San Francisco rooms by POI (24 Dec)
SF has 124 rooms (was 95): 29 in ../tools/shop-interiors/rooms_sf.py. All looked at in build/live/rooms-new.jpg; winebar0, winebar1, whitecloth1 redone (props.winerack runs from 0 to w, not centred).
Packed and in the tree: public/shop-interiors/sf.webp, sf-depth.webp, geo/shop_rooms.hpp, geo/shop_room_look.hpp (all four go together). The -m sheets and Paris came out byte for byte the same. Old ones: ml1:/scratch/rooms-sf/old. Pack again: ml1:/scratch/rooms-sf/pk.sh (pictures in out/, all rooms in all/).
Limits: shopLooks[320] (shop-interiors.gdshaderinc) and 160 rooms (shop_interiors_port.h). Slots 62 of 80 in SF, 54 Paris, 33 on a phone.
Who gets what: refined() in geo/shop_interiors.hpp (bars, kitchens, hotels by name; a bar with a mute name draws one); turns in geo/poi_fronts.hpp Decider (12 turns, neighbours of one trade within TURN_REACH get different rooms).
Halls: foyer() in geo/room_slots.hpp: SF offices from 8 storeys, hotels from 5, museums from 2 have their hall whatever ground floor the style drew; tower rooms for high offices only; walls round a corner take two different ones.
Check: tests/rooms_sf_count.cpp (counts, slots, cameras "CAM"), tests/rooms_only.cpp (the room checks without a golden file).
MB on the GPU (game log, SF): 140.2 -> 183.0 on a computer (+42.8). Phone sheets (-m) byte for byte the same: +0 (not run on one).
Seen in the game (build/live/rooms-street.jpg: vn.txt, left day, right dusk, by rooms-tools/daydusk.sh): Bar 333 shows its room, day and dusk. NOT seen: inn, sushi, whitecloth (the cameras missed the shop).
OPEN, the important one: the tall glass at the foot of the downtown towers (views 2 and 5) does NOT show the tower rooms, though tests/rooms_sf_count.cpp counts 4514 such panes with a tower slot. What shows is a made-up office: a strip-lit ceiling per pane row. Not found why. Known: facade.hpp's "curtain" (one quad, KIND_CURTAIN) is drawn by gw_wall (glass.gdshaderinc), which has its own made-up "foot" lobby (gw.sheet, GL_HALL) and never asks shopSlot(); buildings.hpp:794 starts it above the ground storey, so either these buildings have none (storeys[0].kind != "ground"), or they are landmark models (rooms-tools/modelled.json), or shopHall() returns 0 (shopFits needs 11 m of depth). First step: print style, storeys[0].kind and depth for the building at 37.790363,-122.401449; TR_ROOM_DEBUG = 1 shows what goes through the shared glass. A pane without a slot at a tower's foot is still open too (1790 at corners, 349 on narrow walls).
Cameras: use "ll=WALL from=CAMERA". bearing= is the side the camera stands on, not where it looks.
Also open: only 3 bars are in a hotel by name; 1006 of 4811 downtown places still have one of the very same room within 20 m (1174 on the phone's sheet), mostly gift shops (2 rooms for 917 places).


# Towers' lobbies and twins (24 Dec, later)
Why the downtown fronts showed a strip-lit office: they are landmark MODELS (geo/landmarks/tower.hpp glassCode with lobby), drawn by lmTower -> gw_wall (glass.gdshaderinc), which has no numbered rooms and no room pictures. Now gw_lobby() there: large stone slabs (4 stones by house), round lamps, lift doors or one picture, a desk or turnstiles; GL_LOBBY_W, _D, _LOW, _LIT. No texture. Facade's own curtain (facade-material:689) never comes there (hall false, up 99). Work in cells, not metres from the wall's corner: uv x size is noisy far along a wall.
The 4514 panes of the last section do not hold: tests/rooms_sf_count.cpp today counts 21 tower panes in the 5 x 5 tiles at the Financial District (nothing failed to build). Most towers there are models.
No pane of a foyer goes without: room_slots.hpp hall() (narrow walls), buildings.hpp (corners); shopHall draws a given hall less deep where the building is shallow or the pane is at a corner.
Twins: poi_fronts.hpp unlike(): SF places take the room their neighbours of ANY trade have least; own kind first, then nearKinds() (shop_interiors.hpp), then mirror image and walls (Span.look: openNumber, roomTheme). The turn is now 16 bits: % 12 room, / 12 % 8 near kind, / 128 look; use roomByTurn.
Same room within 20 m, downtown: 1006 -> 415 of 4811 (phone's sheet 1174 -> 596); same room and same way round 218; and same wall look 31. Left: hair 162, jewels 44, gifts 43 (too few rooms of the kind). Paris keeps its old turns.
Cameras: the test prints "HALL kind ..." and "CAM kind ..." lines ready for shot (ll=WALL from=CAMERA).
Phone (--phone=middle): sheets sf-m* are the same files as before (md5); two starts ran, but the log had no line on the rooms memory.
Seen in build/live/rooms-street.jpg (left day, right dusk): model tower and small office lobby, inn, white cloth, sushi, gallery (shut at dusk), museum windows. Not run: the other tests; twins and tints not looked at in a picture.
