// landmarks_port — the ported landmark builders (runtime/geo/landmarks) behind a plain-struct interface. Its own translation unit, because
// geo/landmarks/placement.hpp redefines geo::unpackPoints / geo::convexHull, which city_roads.hpp / package.hpp already define (a geo clash to report).
#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace geo { struct MeshBuilder; }
namespace lmk {
struct Input {
  std::string proc;
  bool haussmann = false;                        // a Paris-region city: names both cities use (notreDameDesVictoires) take the Paris builder
  bool hasFront = false, exactFront = false, hasRotate = false, hasSize = false, hasHeight = false, hasInset = false, hasBaseY = false;
  double front = 0, rotateDeg = 0, sx = 0, sz = 0, height = 0, inset = 0, baseY = 0, scale = 1, offset[3] = {0, 0, 0};
  std::vector<double> bare;
  bool hasRing = false, atPoint = false;
  bool isUnion = false;                     // landmarks.ts:1572 `ring` is the convex hull of the parts of an outline the bake dropped (BUGS.md #100): fitMinArea, no courtyards
  std::vector<double> ring;                 // x,z pairs, the building's footprint (city frame)
  std::vector<std::vector<double>> holes;
  double buildingHeight = 30, pointX = 0, pointZ = 0;
  std::string kitJson;                      // the entry's `kit` object (parisCivic), as JSON text; '' = none
  bool keepLocal = false;                   // fill Output::local (the model's own coordinates, for the shadow's corner joins)
  bool drape = false, drapeRaw = false;      // landmarks.ts:1768 the entry's `drape` / `drapeRaw`: every vertex lifted by the ground under it (rawHeight when drapeRaw and set, else the HeightAt)
  std::function<double(double, double)> rawHeight;  // terrain.rawHeightAt, for drapeRaw
  bool noShadow = false, hasDeckAbove = false;  // the entry's `shadow: false` / `deckAbove` (landmarks.ts:1879: such a model casts no baked shadow)
};
struct Output {
  std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; double cx = 0, cz = 0;
  /** landmarks.ts:1836 coversRaised: the box round the vertices the builder wrote, turned and placed (4 corners x,z in the city frame) and its height band: what City.coverRaised takes */
  /** landmarks.ts:1623 the footprint it stands on (x,z pairs, `under`), its height (modelHeight: the highest local vertex) and its datum y: what the shadow reads */
  std::vector<double> under, local; double modelH = 0, y = 0, rotation = 0;  // rotation: the placement's turn about y (landmarks.ts:1858 rec.rotation)  // local: the builder's own positions (landmarks.ts:140 modelShadowHullsSteps reads these), only with Input::keepLocal
  /** landmarks.ts:1854 the model's clock dials (parts.ts clockFace requests) placed like its vertices: 10 numbers each (x, y, z, nx, nz, r, hasHands, hands r g b), the city frame */
  std::vector<double> clocks;
  std::shared_ptr<geo::MeshBuilder> close;   // (port) what is drawn near by only (geo/gallery.hpp LM_NEAR), the city frame; null: nothing
  std::vector<double> fine;   // the park furniture its builder noted (geo/furniture_marks.hpp), the city frame, 12 numbers each: kind, x, y, z, yaw, two colours, height
  /** landmarks.ts:1855 rotors.ts Rotors.raise: each turning part, its own mesh in its own frame (hub at the origin), the hub placed like a vertex
   *  (`pivot`, the city frame), the placement's turn and scale, the axis in the model's frame and turns a minute; `k` its index (the TS phase) */
  struct Rotor { std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; double pivot[3] = {0, 0, 0}, rotation = 0, scale = 1, axis[3] = {0, 1, 0}, rpm = 0; int k = 0; };
  std::vector<Rotor> rotors;
  /** landmarks.ts:1828 MeshBuilder.grounds: the street-level paving it asks for (city.ts paveGround), x,z pairs in the city frame, turned and scaled like the mesh */
  std::vector<std::vector<double>> grounds;
  /** landmarks.ts:1813 MeshBuilder.decks: its raised planted beds (game.ts:4183 trees.addDeck / plants.addDeck), the city frame: y = placement y + d.y * scale,
   *  spacing * scale (0 = none); trees/shrubs false only where the builder said so; bed = the builder gave keepOff (plants.ts bedPlanting) */
  struct Deck { std::vector<double> ring; double y = 0, keepOff = 6.5, spacing = 0; bool hasKeepOff = false, trees = true, shrubs = true, hasForm = false; std::string form; double formH[2] = {0, 0}; };
  std::vector<Deck> decks;
  /** landmarks.ts:1856 MeshBuilder.water: the features in the model's own frame (render/water.ts WaterFeature; kind 0 jet, 1 sheet, 2 pool, 3 splash), raised by Water.raise parented to the
   *  placed model: `waterAt` = its origin x, y, z (city frame), its turn about y and its scale. The consumer (extras_port.cpp appendWater) takes these as geo::water::Feature. */
  struct Water { int kind = 0; double at[3] = {0, 0, 0}, v[3] = {0, 0, 0}, a[3] = {0, 0, 0}, b[3] = {0, 0, 0}, width = 0.08, spread = 0.25, land = 0, out = 0.6, drop = 0, y = 0, r = 0, colour[3] = {0.18, 0.34, 0.38}; bool hasLand = false; std::vector<double> ring, ringUp; };
  std::vector<Water> water; double waterAt[5] = {0, 0, 0, 0, 1};
  /** landmarks.ts:1852 MeshBuilder.signs (raiseSigns): each sign the model asked for, placed like a vertex (x, y, z in the city frame; heading = the model's heading + its turn; `scale` the placement's),
   *  with the spec's fields the renderer draws (signs_port.cpp landmarkSigns builds the quads; geo/landmark_signs.hpp). has* = the optional was set */
  struct Sign {
    std::string type, text, face, weight, below, lit, model; double h = 0, x = 0, y = 0, z = 0, heading = 0, scale = 1;
    double colour[3] = {0.95, 0.94, 0.92}, panel[3] = {0, 0, 0}, halo[3] = {0, 0, 0}, standoff = 0.06, w = 0, tracking = 0;
    bool hasColour = false, hasPanel = false, hasHalo = false, hasStandoff = false, hasW = false, hasTracking = false, italic = false, vertical = false, twoSided = false, hasRing = false, hasBelow = false;
  };
  std::vector<Sign> signs;
  struct Pane { double a[3], b[3], h, n[2], foot, top; std::string kind; double seed; std::string name; };   // MeshBuilder.shopPanes, placed
  std::vector<Pane> shopPanes;
  /** landmarks.ts:1820 MeshBuilder.plants: library plants the landmark places itself, the city frame (x, z placed, h scaled, spin - rotation; dy scaled, hasDy false = on the terrain) */
  struct Plant { double x = 0, z = 0, h = 0, spin = 0, dy = 0; std::string species; bool hasDy = false; };
  std::vector<Plant> plants;
  bool hasCover = false; double cover[8] = {0, 0, 0, 0, 0, 0, 0, 0}, coverY0 = 0, coverY1 = 0;
};
/** stairs.ts:167 a named landmark stairway (SF_STAIRWAYS by `name`) or, name '', a quay stair, built whole: `line` = x,z,y triples (the way's polyline with the ride profile's heights), `width` the way's own */
struct StairOut { std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; };
void stairway(const std::string& name, const std::vector<double>& line, double width, StairOut& out);
using HeightAt = std::function<double(double, double)>;
/** landmarks.ts:1269 a skyline stand-in (pkg.skyline) built in its own frame with a bare Fit { hx, hz, height }; false: not in the dispatch table, or nothing drawn */
bool buildSkyline(const std::string& proc, double hx, double hz, double height, StairOut& out);
/** the model's centre in the city frame (which tile owns it) */
bool owner(const Input& in, const HeightAt& h, double& cx, double& cz);
/** the model in WORLD coordinates (TS frame), ready to push as a mesh */
bool build(const Input& in, const HeightAt& h, Output& out);
/** landmarks.ts:1858 the placed-list record a statue attached to this landmark finds its host by: the model's origin (x, y, z) and its turn about y; no mesh is built */
bool host(const Input& in, const HeightAt& h, double& x, double& y, double& z, double& rotation);
/** a procedural name the port can build (the dispatch table in landmarks_port.cpp) */
bool isPorted(const std::string& name);
/** landmarks.ts:826 partsUnion: the convex hull (x,z pairs) of the grounded parts of an outline the bake dropped, and their tallest height (BUGS.md #100);
 *  false where the TS returns null. A part: its packed ring, height and minHeight (NaN = none). For Input::ring with Input::isUnion. */
struct Part { std::vector<double> ring; double height = NAN, minHeight = NAN; };
bool partsUnion(const std::vector<Part>& parts, std::vector<double>& hull, double& height);
/** landmarks.ts:839 partsOutline: the outline (x,z pairs) of the grounded parts together, not their hull; false: `ring` is left as it was */
bool partsOutline(const std::vector<Part>& parts, std::vector<double>& ring);
}  // namespace lmk
