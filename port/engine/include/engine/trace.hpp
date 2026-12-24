#pragma once
// engine/trace.hpp — what the game tells the traced light (engine/src/trace.inl). TS frame: x east, y up, z north, metres. Colours: linear, "over a white wall" (pi divided out).
#include <vector>
namespace geo::trace { class TraceGrid; }
namespace eng {
struct Light {
  float toSun[3] = {0.42f, 0.72f, -0.55f}, sun[3] = {3.1f, 2.85f, 2.45f};           // toward the sun or moon; what it gives a wall that faces it
  float zenith[3] = {0.20f, 0.42f, 0.95f}, horizon[3] = {0.72f, 0.85f, 1.05f};      // the clear sky's radiance, overhead and low down
  float pour = 0;                                                                    // how hard the rain falls, 0..1
  float night = 0, cover = 0.35f, wet = 0, fog = 0.0009f, exposure = 0.42f;         // cover: of clouds, 0..1; fog: a metre; exposure: the hour's, the eye moves it a little
};
Light& light();                                   // set, read at the next frame
struct Lamp { float x, y, z, reach, r, g, b, globe = 0; };   // globe 0..1: a lantern that shines all round, up into the crowns too; 0: a street lamp, down only
void lamps(std::vector<Lamp> near);               // the nearest ones, at most MAX_LAMPS are used
constexpr int MAX_LAMPS = 30;
void traceHim(float x, float y, float z, bool on);   // the rider seen from behind (x, z as the tiles have them): leaves between the lens and him are not drawn; off: first person, free camera
void traceGrid(geo::trace::TraceGrid* g);         // main thread, after each TraceGrid::update (it keeps that frame's dirty rectangles); null: the grid is gone
// shadows: how many of the three rings (13, 52, 210 m) are drawn; shadowPx: each ring's picture (read once, at the start); mirrorReach: metres from the eye within which glass and lacquer show the city, further they show the sky; mirrorSteps: how far a mirror's ray looks
// glass (shaders/glass.gdshaderinc): 2 all, 1 no rooms and no depth of frames, 0 also only the sky in it; skyPx: how wide the sky's picture is, read once at the start
struct TraceOpts { int shadows = 3, shadowPx = 2048, mirrors = 1, mirrorSteps = 110; double mirrorReach = 1e4; bool probes = true, scans = true, lamps = true, on = true, lean = false; int lampsMost = 1000; int glass = 2, skyPx = 2048, grass = 2, scanPx = 1024; };   // scanPx: the scanned surfaces, read once at the start; grass (shaders/lawn.gdshaderinc): 0 one flat picture, 1 tufts, 2 blades too
//   // the graphics settings' part
TraceOpts& traceOpts();
}
