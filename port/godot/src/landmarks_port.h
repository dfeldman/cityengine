// landmarks_port — the ported landmark builders (port/geo/landmarks) behind a plain-struct interface. Its own translation unit, because
// geo/landmarks/placement.hpp redefines geo::unpackPoints / geo::convexHull, which city_roads.hpp / package.hpp already define (a geo clash to report).
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace lmk {
struct Input {
  std::string proc;
  bool hasFront = false, exactFront = false, hasRotate = false, hasSize = false, hasHeight = false, hasInset = false, hasBaseY = false;
  double front = 0, rotateDeg = 0, sx = 0, sz = 0, height = 0, inset = 0, baseY = 0, scale = 1, offset[3] = {0, 0, 0};
  std::vector<double> bare;
  bool hasRing = false, atPoint = false;
  std::vector<double> ring;                 // x,z pairs, the building's footprint (city frame)
  std::vector<std::vector<double>> holes;
  double buildingHeight = 30, pointX = 0, pointZ = 0;
  std::string kitJson;                      // the entry's `kit` object (parisCivic), as JSON text; '' = none
  bool keepLocal = false;                   // fill Output::local (the model's own coordinates, for the shadow's corner joins)
  bool noShadow = false, hasDeckAbove = false;  // the entry's `shadow: false` / `deckAbove` (landmarks.ts:1879: such a model casts no baked shadow)
};
struct Output {
  std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; double cx = 0, cz = 0;
  /** landmarks.ts:1836 coversRaised: the box round the vertices the builder wrote, turned and placed (4 corners x,z in the city frame) and its height band: what City.coverRaised takes */
  /** landmarks.ts:1623 the footprint it stands on (x,z pairs, `under`), its height (modelHeight: the highest local vertex) and its datum y: what the shadow reads */
  std::vector<double> under, local; double modelH = 0, y = 0, rotation = 0;  // rotation: the placement's turn about y (landmarks.ts:1858 rec.rotation)  // local: the builder's own positions (landmarks.ts:140 modelShadowHullsSteps reads these), only with Input::keepLocal
  /** landmarks.ts:1854 the model's clock dials (parts.ts clockFace requests) placed like its vertices: 10 numbers each (x, y, z, nx, nz, r, hasHands, hands r g b), the city frame */
  std::vector<double> clocks;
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
  bool hasCover = false; double cover[8] = {0, 0, 0, 0, 0, 0, 0, 0}, coverY0 = 0, coverY1 = 0;
};
/** stairs.ts:167 a named landmark stairway (SF_STAIRWAYS by `name`) or, name '', a quay stair, built whole: `line` = x,z,y triples (the way's polyline with the ride profile's heights), `width` the way's own */
struct StairOut { std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices; };
void stairway(const std::string& name, const std::vector<double>& line, double width, StairOut& out);
using HeightAt = std::function<double(double, double)>;
/** the model's centre in the city frame (which tile owns it) */
bool owner(const Input& in, const HeightAt& h, double& cx, double& cz);
/** the model in WORLD coordinates (TS frame), ready to push as a mesh */
bool build(const Input& in, const HeightAt& h, Output& out);
/** landmarks.ts:1858 the placed-list record a statue attached to this landmark finds its host by: the model's origin (x, y, z) and its turn about y; no mesh is built */
bool host(const Input& in, const HeightAt& h, double& x, double& y, double& z, double& rotation);
/** a procedural name the port can build (the dispatch table in landmarks_port.cpp) */
bool isPorted(const std::string& name);
}  // namespace lmk
