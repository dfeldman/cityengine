# cars: dirt, dull paint, scratches, dents (24 Dec)
Goal (owner): the cars looked fake because they were all spotless. About 15 % clean, 60 % ordinary, 20 % dirty, 5 % shabby.
## Where
- shaders/car-wear.gdshaderinc: everything drawn. cw_skin (paint, dirt, knocks), cw_wheel (brake dust, tyres; the same all round, they turn), cw_pane (dust with the wipers' arcs). Works in the vehicle's own frame. Every const can be set as shader.car-wear.NAME in tune/shaders.conf; WEAR_ON = 0 is the master switch (then the code is not run at all).
- car-real.gdshaderinc and van.gdshaderinc include it. Vans take their wear from the phase (VAN_WEAR .. VAN_WEAR2), because custom.w is full there (second paint).
- godot/src/cars_port.cpp wearOf(): the wear number, from phase + paint + body, so the same for that car always. TUNE WEAR_CLEAN, WEAR_DIRTY, WEAR_SHABBY, WEAR_WORK_MIN/MAX (live, section cars_port). Taxis, police, buses: working-dirty, knocks reduced (care).
- godot/src/cars_real.h: custom.w = tint + 4 x (1 Paris + 2 x wear 0..63 + 128 looked after) + phase. Corners of the body that are no wheel's now carry in UV2 the ends and axles, in COLOR.a the wheel's radius (for spray, rust, bumper corners).
- Parked = nobody in it (no driver): only those get droppings.
## Pictures
bash-free: `python3 build/live/notes/cars-sheet.py OUT CITY "LL LL" GP_TIME=day [PAIR=1] [BENCH=1]` finds parked cars by the log (GP_CARLOG=1 prints PARKED x z heading body wear), picks one shabby, two dirty, two ordinary, one van; cameras are kept in build/live/cars-cams-CITY.json (delete for new ones). PAIR also takes them with the switch off.
San Francisco has parked cars ONLY on lots (no kerb bays): 37.8046,-122.4330. Paris: 48.8312,2.3854, 48.8800,2.3399.
## Seen (rented machine, small pictures)
Before and after, same cameras, day: a lot in San Francisco, two streets in Paris. Dusk (Paris) and later rounds: after only. Side, front three-quarter, rear.
Shabby white compact: rust at the arches, a dent low on the door, streaks. Dirty red cars and Jeep: brown sills, spray, dull roof. Ordinary cars: little dirt, less mirror. White paint hid dirt (tr_stone squeezes it): dirt is now mixed after the squeeze.
Counted: 100 cars in SF 18 clean / 58 ordinary / 20 dirty / 4 shabby (by tens of wear, so roughly); 104 in Paris had 11 at the shabby end: more than the 5 % meant, small sample, not looked into.
Vans: change is slight on white panels (clear on the bumper). VAN_WEAR raised from 0.34..0.66 to 0.46..0.80 after the last picture: NOT seen.
## Time (RTX 3070, 800x500, Paris dusk, camera on a near car; other games on the card)
Quiet runs: off 4.42 to 4.79 ms, on 4.56 to 4.58; two more ON pairs disturbed (5.7 to 6.0 and 10.5, CPU list time doubled too). No cost visible above the noise. The Mac not measured.
## Not seen / next
Moving cars (camera car=1 found none in SF), buses, taxis, police; droppings, tree specks, bumper scuffs, scratches, off-colour panel, wiper arcs (never recognised in a picture: too small at 768 px); shimmer in motion. Carkit's stand-ins and rare bodies (cars_port.cpp shader) have no wear.
## Traps
A uniform that a constant switches out breaks the baker (KeyError in bake_shaders.py): hence step(-1.0, wear_paris) in van.gdshaderinc. In the first three rounds the "before" pictures of VANS were therefore not off.
