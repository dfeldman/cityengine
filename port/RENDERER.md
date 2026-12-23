# How the new renderer works

The city you see is still drawn the ordinary way: triangles for walls, roads, people and cars. What is new is where the **light** comes from. Shadows, bounced light and reflections are worked out by sending rays through a simplified copy of the city, while you ride. Nothing about light is stored in the city's files, so any hour and any weather work, and the baking step does not get longer.

## 1. The copy of the city: a height grid
Two square grids follow the rider (`geo/trace_grid.hpp`), each 1024 x 1024 cells:

| Grid | Cell | Covers |
|---|---|---|
| fine | 0.5 m | 512 m |
| coarse | 4 m | about 4 km |

Each cell holds a few numbers: height of the ground, top of what stands on it, top and underside of a deck, where the tree crown begins and ends and how dense it is, and two colours. Curved and odd-shaped buildings need nothing special: they are cells with heights like everything else. The deck layer is what makes bridges and overpasses throw light and shade correctly, above and below. Only cells that change are sent to the graphics chip as you ride.

What it cannot hold: more than one deck above another, lattices such as the Eiffel Tower's, holes in walls, anything smaller than half a metre. Those are drawn normally and get their shadow from step 3.

## 2. A ray
A ray steps through the grid cell by cell. To be quick it first asks a pyramid of "highest thing in this block": over open ground it leaps up to 128 cells at once and slows down only near something tall. Tree crowns do not stop a ray at once; they dim it a little for every metre of leaves.
Code: `tr_march` in `shaders/traced.gdshaderinc`.

## 3. The sun
- Near the rider: three ordinary shadow pictures (reaching 13, 52 and 210 m), drawn from the real triangles, so railings, spokes and leaves have exact shadows. The larger ones are redrawn only every second and fifth frame.
- Beyond them: one ray through the grid toward the sun. That is why buildings a kilometre away still have shadows.

## 4. Bounced light: most of the look
Light that comes off a sunny wall and fills a shady street is what makes a picture look like a photograph. Around the rider hang two boxes of measuring points, 64 x 64 across and 8 high, 3 m and 16 m apart. Each point has six sides (up, down, and the four compass sides) and remembers how much light arrives there.
Every frame a small share of them sends six rays, looks at what those hit (colour, sun, shade, lit windows, sky), and mixes the answer into what it remembers. Because what they hit is itself lit by the same points, light bounces on for as many turns as it likes. It settles in about a second and follows the sun.
Code: `engine/shaders/traceprobe.gdshader` writes them, `tr_ambient` reads them.

## 5. Reflections
Windows, car paint, water and wet roads send one ray through the grid and show what it meets. The grid has no windows, so a wall that is hit gets plausible ones painted on, floor by floor, lit at night. When a mirror is far away or its picture would flicker, windows blur into an average.

## 6. Finishing
Scanned materials (CC0) with their relief, rooms behind glass, lamps (the nearest 30 or so), haze in the colour of the sky, an eye that adapts to light and dark, a soft glow, and the film curve.

## Speed
Measured on the owner's MacBook (1512 x 982, central Paris, riding by itself, city fully loaded, 2026-12-23):

| | ms a frame | frames a second |
|---|---|---|
| Old C++ renderer | 4.1 | 245 |
| New, everything on | 24.1 | 41 |
| New, reflections of the city off | 20.1 | 50 |

So the new renderer is **not faster than the old C++ one**: on these runs it takes several times as long. The numbers are rough: runs differ by a few ms, and a faster build rides through a city that has loaded less, which flatters it.

Where the time goes is **not known yet**. An earlier version of this page blamed the bounced light, from a run with it switched off that took 3.6 ms. That was wrong: with the switch off most of the city was not drawn at all (a bug). With the bounced light's reading or writing taken out properly, the frame takes about as long as before. A fairer test (standing still, city loaded, time per drawing step) is being made. The target is under 8 ms.

**Why this method should be able to be fast.** The cost of a ray depends on how many cells it crosses, not on how many triangles the city has. Bounced light is spread over many frames and shared by all pixels near a point. And reflections and far shadows need no second drawing of the city.

**Why the old browser game was slow** is a different matter: there the processor was the limit, preparing thousands of draws in JavaScript. The C++ engine had solved that before this renderer.

## Switches
All in Settings > Graphics and on the command line (`godot/src/quality.h`):

| Switch | What it does |
|---|---|
| `--q.rayBounce=0` | meant to give flat sky light instead of bounced light; at present it empties the picture (bug) |
| `--q.rayMirrors=0` | mirrors show the sky only |
| `--q.rayMirrorFar=0` | mirrors show the city only within 30 m |
| `--q.rayShadows=0..3` | how many shadow pictures |
| `--q.rayFar=0` | at most two shadow pictures |
| `--q.rayScans=0` | plain colours instead of scanned materials |
| `--q.rayLamps=0` | no light from street lamps |
| `--q.shopInteriors`, `--q.msaa`, `--q.grass` | rooms, edge smoothing, grass |

## What was borrowed
The idea of tracing a height grid in this way comes from studying how bikenyc.netlify.app behaves. No code or files of it are used.
