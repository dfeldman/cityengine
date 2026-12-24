// city_helpers.hpp — the top-level (non-class) geometry functions of src/render/city.ts (lines 172-2075 and 7277-end), line by line.
// Skipped (Babylon objects only, no geometry): courtGlassMaterial, markGroundStencil, setupGroundLayers, setRings, setBuildBudget,
// zcheck, the window debug hooks; groundOccluder (needs waterLookup/waterLevels/wholeWater, not ported). Module-level state
// (MODEL_MEMO, RIGID, LAMP_SINK, SKIPPED, distantChunks, offDeck, GROUND_STRIDE) is inline globals; WeakMaps keyed by builder address.
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"
#include "terrain.hpp"
#include "tile.hpp"

namespace geo {

// ---- constants (city.ts names) ----
TUNE(double, AREA_FINE_BELOW, 2); TUNE(double, AREA_FINE_EDGE, 1.5);                     // city.ts:194
TUNE(int, SUBDIVIDE_SLICE, 64);                                            // city.ts:197
TUNE(int, GROUND_PASS_SLICE, 256);                                         // city.ts:200
TUNE(double, OVERLAY_MAX_GRADE, 1.5);                                      // city.ts:235
TUNE(double, STREET_LAYER_MAX_GRADE, 0.6);                                 // city.ts:243
TUNE(double, ROAD_MAX_GRADE, 1.0);                                         // city.ts:245
TUNE(double, TRAIL_BOW_SPAN, 4); TUNE(double, TRAIL_BOW_GAIN, 1.25); TUNE(double, TRAIL_SLOPE_GAIN, 0.12); TUNE(double, TRAIL_LIFT_MAX, 0.6);  // city.ts:269
TUNE(double, COURT_FLAT_Y, 0.2);                                           // city.ts:361
TUNE(double, PLAZA_SLAB_M2, 1500); TUNE(double, PLAZA_SETT_ODDS, 0.45); TUNE(double, PLAZA_SEED_CELL, 150);  // city.ts:399
TUNE(double, KERB_FLAG, 0.25);                                             // city.ts:762
TUNE(double, KERB_PROBE, 0.7);                                             // city.ts:769
TUNE(double, KERB_INSIDE, 0.2);                                            // city.ts:771
TUNE(double, VIADUCT_CLEAR, 6.5);                                          // city.ts:575
TUNE(double, DISTANT_BANK_LIFT, 0);                                        // city.ts:1309
TUNE(bool, DISTANT_CUT, true);                                             // city.ts:1312
TUNE(double, DISTANT_CUT_MIN, 0.5); TUNE(double, DISTANT_CUT_REACH, 8); TUNE(double, DISTANT_CUT_SINK, 0.5);
TUNE(double, STAND_GAP_BIKE, 9); TUNE(double, STAND_GAP_MOTO, 7);                       // city.ts:2012
constexpr double PIECE = 120;                                                  // city.ts:2040
TUNE(double, ROOF_OVER_MIN, 2.2); TUNE(double, ROOF_OVER_MAX, 9); TUNE(double, ROOF_OVER_PAD, 0.5);  // city.ts:2072
#ifndef GEO_HAVE_BTP
#define GEO_HAVE_BTP
TUNE(double, BRIDGE_TREE_PAD, 4);
#endif
TUNE(double, BRIDGE_CROWN_REACH, 0.5);                // city.ts:7329
TUNE(double, WATER_DRY_RISE, 1.5); TUNE(double, WATER_LAWN_RISE, 0.05); TUNE(double, WATER_THIN_RISE, 1.1); TUNE(double, WATER_THIN, 0.35); TUNE(double, WATER_DECK_NEAR, 14); TUNE(double, WATER_DECK_FAR, 26);  // THIN: narrow water the coarse ground fills (less than this share of it lies free) and water by a bridge is shown under so much ground, or the bridge stands over a lawn (waterRise)
  // the second: inland water. The ground writes no depth inside a mapped water, so water left under a lawn is painted over it (Monceau: a flat green sheet)
                                        // city.ts:7352
TUNE(double, LID_GROW, 6); TUNE(double, LID_GROW_EDGE, 25); TUNE(double, LID_GROW_DH, 1);            // city.ts:7385
TUNE(double, WATER_SAMPLES, 5); TUNE(double, WATER_CLIP_EDGE, 2);                       // city.ts:7428
TUNE(int, WATER_CLIP_ITERS, 6);
TUNE(double, WATER_BED_WET, 0.8);                                          // city.ts:7432
TUNE(int, WATER_CLIP_SLICE, 64);                                           // city.ts:7447
TUNE(double, PLAZA_TYPE_slabs, 1); TUNE(double, PLAZA_TYPE_setts, 2); TUNE(double, PLAZA_TYPE_concrete, 3);  // plaza-glsl.ts:14
TUNE(double, GRASS_TYPE_manicured, 1); TUNE(double, GRASS_TYPE_lawn, 2); TUNE(double, GRASS_TYPE_unkempt, 3); TUNE(double, GRASS_TYPE_meadow, 4);  // grass-glsl.ts:118
TUNE(double, GRASS_CODE_BASE, 0.5); TUNE(double, GRASS_CODE_STEP, 0.05);                // grass-glsl.ts:120
inline double grassCode(double type) { return GRASS_CODE_BASE + GRASS_CODE_STEP * type; }

// ---- module state ----
inline int GRASS_DETAIL = 2;              // grass-glsl.ts:123 (getGrassDetail)
inline int FACADE_DETAIL = 2;             // facade-material.ts:1040
inline double GRASS_FORCE = 0;            // city.ts:359 ?grasstype=
inline double PLAZA_FORCE = 0;            // city.ts:401 ?plazatype=
inline int GROUND_STRIDE = 1;             // city.ts:169
inline std::function<bool(double, double)> offDeck;  // city.ts:577 (empty = null)

using CityPoint = P2;  // city.ts `Point` / `{x, z}`
using V3c = std::array<double, 3>;
inline double orEps6(double v) { return (v == 0 || std::isnan(v)) ? 1e-6 : v; }  // `v || 1e-6`

// city.ts:185 a point in a ring of flat x, z pairs
inline bool pointInFlatRing(const std::vector<double>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  }
  return o;
}

// city.ts:207 subdivideSteps: split every triangle of `out` whose longest edge exceeds maxEdge (longest-edge bisection), every attribute
// interpolated. The TS generator, as a stepper: step() runs to the next pause (true) or the end (false).
struct SubdivideSteps {
  MeshBuilder& out;
  double maxEdge;
  std::vector<uint32_t> I;
  size_t i = 0;
  long t = 0;
  SubdivideSteps(MeshBuilder& o, double m) : out(o), maxEdge(m), I(std::move(o.indices)) { o.indices.clear(); }
  uint32_t mid(uint32_t a, uint32_t b) {
    auto& P = out.positions; auto& N = out.normals; auto& U = out.uvs; auto& C = out.colors;
    const uint32_t k = (uint32_t)(P.size() / 3);
    for (int d = 0; d < 3; d++) { const double pv = (P[a * 3 + d] + P[b * 3 + d]) / 2; P.push_back(pv); const double nv = (N[a * 3 + d] + N[b * 3 + d]) / 2; N.push_back(nv); }
    for (int d = 0; d < 2; d++) { const double v = (U[a * 2 + d] + U[b * 2 + d]) / 2; U.push_back(v); }
    for (int d = 0; d < 4; d++) { const double v = (C[a * 4 + d] + C[b * 4 + d]) / 2; C.push_back(v); }
    return k;
  }
  double len(uint32_t a, uint32_t b) {
    const auto& P = out.positions;
    const double dx = P[a * 3] - P[b * 3], dz = P[a * 3 + 2] - P[b * 3 + 2];
    return std::sqrt(dx * dx + dz * dz);
  }
  void split(uint32_t a, uint32_t b, uint32_t c, int depth) {
    const double ab = len(a, b), bc = len(b, c), ca = len(c, a), m = jsMax(jsMax(ab, bc), ca);
    if (m <= maxEdge || depth > 10) { out.indices.insert(out.indices.end(), {a, b, c}); return; }
    if (m == ab) { const uint32_t q = mid(a, b); split(a, q, c, depth + 1); split(q, b, c, depth + 1); }
    else if (m == bc) { const uint32_t q = mid(b, c); split(b, q, a, depth + 1); split(q, c, a, depth + 1); }
    else { const uint32_t q = mid(c, a); split(c, q, b, depth + 1); split(q, a, b, depth + 1); }
  }
  bool step() {
    for (; i < I.size(); i += 3) {
      split(I[i], I[i + 1], I[i + 2], 0);
      if (++t % SUBDIVIDE_SLICE == 0) { i += 3; return true; }
    }
    return false;
  }
};
inline void subdivideSteps(MeshBuilder& out, double maxEdge) { SubdivideSteps s(out, maxEdge); while (s.step()) {} }

// city.ts:246 a triangle of a draped overlay steeper than maxGrade is dropped; returns how many
inline std::vector<std::array<double, 10>>* DROPPED = nullptr;  // (tests only, tests/spikes.cpp: what dropSteep takes away, nine corners' numbers and the grade)
inline double dropSteep(MeshBuilder& out, double maxGrade = OVERLAY_MAX_GRADE) {
  const auto& P = out.positions;
  auto& I = out.indices;
  std::vector<uint32_t> keep;
  double n = 0;
  for (size_t t = 0; t < I.size(); t += 3) {
    bool steep = false;
    for (int q = 0; q < 3 && !steep; q++) {
      const uint32_t a = I[t + q], b = I[t + (q + 1) % 3];
      const double ex = P[a * 3] - P[b * 3], ez = P[a * 3 + 2] - P[b * 3 + 2], l = std::sqrt(ex * ex + ez * ez);
      if (std::fabs(P[a * 3 + 1] - P[b * 3 + 1]) > maxGrade * jsMax(l, 1e-3)) steep = true;
    }
    if (steep) { n++; if (DROPPED) { std::array<double, 10> d; for (int q = 0; q < 9; q++) d[q] = P[I[t + q / 3] * 3 + q % 3]; d[9] = maxGrade; DROPPED->push_back(d); } continue; }
    keep.push_back(I[t]); keep.push_back(I[t + 1]); keep.push_back(I[t + 2]);
  }
  if (n != 0) { I.clear(); for (uint32_t v : keep) I.push_back(v); }
  return n;
}

// city.ts:270 steep-slope lift for park trails: each vertex lifted by the grass chord's worst bow and the grade
inline void liftTrailsOnSlopes(std::vector<double>& P, Terrain& terrain) {
  auto g = [&](double x, double z) { return terrain.grassHeightAt(x, z); };
  const double s = TRAIL_BOW_SPAN, d = s * M_SQRT1_2;
  const double dirs[4][2] = {{s, 0}, {0, s}, {d, d}, {d, -d}};
  for (size_t i = 0; i < P.size(); i += 3) {
    const double x = P[i], z = P[i + 2], h = g(x, z);
    double bow = 0, slope = 0;
    for (const auto& dd : dirs) {
      const double dx = dd[0], dz = dd[1];
      const double a = g(x + dx, z + dz), b = g(x - dx, z - dz);
      bow = jsMax(bow, (a + b) / 2 - h);
      slope = jsMax(slope, std::fabs(a - b) / (2 * jsHypot({dx, dz})));
    }
    P[i + 1] += jsMin(TRAIL_LIFT_MAX, bow * TRAIL_BOW_GAIN + slope * TRAIL_SLOPE_GAIN);
  }
}

// city.ts:286
inline std::optional<PackedTerrain> groundGrid(const std::optional<PackedTerrain>& t) {
  if (!t || GROUND_STRIDE == 1) return t;
  const int k = GROUND_STRIDE;
  const double cols = std::floor((t->cols - 1) / k) + 1;
  const double rows = std::floor((t->rows - 1) / k) + 1;
  PackedTerrain o = *t;
  o.heights.assign((size_t)(cols * rows), 0.f);
  for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) o.heights[(size_t)(r * cols + c)] = t->heights[(size_t)(r * k * t->cols + c * k)];
  o.step = t->step * k; o.cols = cols; o.rows = rows;
  return o;
}
inline void setGroundStride(double n) { GROUND_STRIDE = (int)jsMax(1, jsRound(n)); }  // city.ts:170

// city.ts:364 a builder's triangles in two: those whose three corners all lie below y, and the rest
inline std::array<MeshBuilder, 2> splitFlat(const MeshBuilder& b, double y) {
  std::array<MeshBuilder, 2> r;
  MeshBuilder& lo = r[0]; MeshBuilder& hi = r[1];
  for (size_t t = 0; t < b.indices.size(); t += 3) {
    const uint32_t tri[3] = {b.indices[t], b.indices[t + 1], b.indices[t + 2]};
    const bool all = b.positions[tri[0] * 3 + 1] < y && b.positions[tri[1] * 3 + 1] < y && b.positions[tri[2] * 3 + 1] < y;
    MeshBuilder& to = all ? lo : hi;
    for (uint32_t i : tri) {
      to.indices.push_back((uint32_t)(to.positions.size() / 3));
      to.positions.insert(to.positions.end(), {b.positions[i * 3], b.positions[i * 3 + 1], b.positions[i * 3 + 2]});
      to.normals.insert(to.normals.end(), {b.normals[i * 3], b.normals[i * 3 + 1], b.normals[i * 3 + 2]});
      to.uvs.insert(to.uvs.end(), {b.uvs[i * 2], b.uvs[i * 2 + 1]});
      to.colors.insert(to.colors.end(), {b.colors[i * 4], b.colors[i * 4 + 1], b.colors[i * 4 + 2], b.colors[i * 4 + 3]});
    }
  }
  return r;
}

// city.ts:436 AREA_TINT by PackedArea kind (a stable address per kind: grassKind compares tint by identity)
inline const V3c* AREA_TINT(const std::string& kind) {
  static const std::map<std::string, V3c> T = {
    {"park", {0.33, 0.44, 0.26}}, {"grass", {0.36, 0.47, 0.28}}, {"wood", {0.27, 0.25, 0.17}}, {"sand", {0.80, 0.75, 0.62}},
    {"dirt", {0.34, 0.29, 0.21}}, {"pitch", {0.32, 0.45, 0.30}}, {"water", {0.20, 0.30, 0.38}}, {"paved", {0.62, 0.58, 0.51}},
    {"lot", {0.36, 0.36, 0.35}}};
  auto it = T.find(kind);
  return it == T.end() ? nullptr : &it->second;
}

// the PackedArea fields grassKind reads (tile.hpp TileArea has no garden/meadow)
struct GrassArea {
  std::string kind;
  bool beds = false, brick = false, garden = false, meadow = false;
  std::optional<std::string> surface;  // truthy when non-empty
};

// city.ts:381 the grass type a polygon is drawn as (alpha's fraction; 0 = not grass). `tint` is compared by address with AREA_TINT(kind).
inline double grassKind(const GrassArea& a, const V3c* tint) {
  if (GRASS_DETAIL == 0 || (a.kind != "grass" && a.kind != "park" && a.kind != "pitch") || a.beds || (a.surface && !a.surface->empty()) || a.brick || tint != AREA_TINT(a.kind)) return 0;
  if (GRASS_FORCE != 0) return grassCode(GRASS_FORCE);
  if (a.kind == "pitch" || (a.kind == "park" && a.garden)) return grassCode(GRASS_TYPE_manicured);
  return grassCode(a.kind == "park" && a.meadow ? GRASS_TYPE_meadow : GRASS_TYPE_lawn);
}

// city.ts:477 hashName
inline double hashName(const std::string& n) {
  uint32_t h = 7;
  // charCodeAt: UTF-16 code units (street names carry accents: decode the UTF-8)
  for (size_t i = 0; i < n.size();) {
    const unsigned char b = (unsigned char)n[i];
    uint32_t cp = b; size_t len = 1;
    if (b >= 0xf0 && i + 3 < n.size()) { cp = ((b & 7u) << 18) | (((unsigned char)n[i + 1] & 63u) << 12) | (((unsigned char)n[i + 2] & 63u) << 6) | ((unsigned char)n[i + 3] & 63u); len = 4; }
    else if (b >= 0xe0 && i + 2 < n.size()) { cp = ((b & 15u) << 12) | (((unsigned char)n[i + 1] & 63u) << 6) | ((unsigned char)n[i + 2] & 63u); len = 3; }
    else if (b >= 0xc0 && i + 1 < n.size()) { cp = ((b & 31u) << 6) | ((unsigned char)n[i + 1] & 63u); len = 2; }
    i += len;
    if (cp >= 0x10000) { cp -= 0x10000; h = h * 31u + (0xd800u + (cp >> 10)); h = h * 31u + (0xdc00u + (cp & 0x3ffu)); }
    else h = h * 31u + cp;
  }
  return (double)(int32_t)(h ^ (h >> 13));
}

// city.ts:402 a paved square's paving type
inline double plazaType(bool paris, const Ring& ring) {
  if (FACADE_DETAIL == 0) return 0;
  if (PLAZA_FORCE != 0) return jsMax(0, PLAZA_FORCE);
  if (!paris) return PLAZA_TYPE_concrete;
  double area = 0, cx = 0, cz = 0;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) { area += ring[j].x * ring[i].z - ring[i].x * ring[j].z; cx += ring[i].x; cz += ring[i].z; }
  if (std::fabs(area) / 2 >= PLAZA_SLAB_M2) return PLAZA_TYPE_slabs;
  const double n = (double)ring.size();
  const double h = hashName(jsNumberToString(std::floor(cx / n / PLAZA_SEED_CELL)) + "," + jsNumberToString(std::floor(cz / n / PLAZA_SEED_CELL)));
  return std::fmod(h, 1000) / 1000 < PLAZA_SETT_ODDS ? PLAZA_TYPE_setts : PLAZA_TYPE_slabs;
}

// city.ts:415 the paving's uvs from `base` on: metres along / across the ring's dominant direction
inline void layPlazaUvs(MeshBuilder& out, size_t base, const Ring& ring) {
  double sx = 0, sy = 0;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const double dx = ring[i].x - ring[j].x, dz = ring[i].z - ring[j].z;
    if (std::fabs(dx) < 1e-6 || std::fabs(dz) < 1e-6) continue;
    const double l = jsHypot({dx, dz}), t = std::atan2(dz, dx) * 4;
    sx += l * std::cos(t); sy += l * std::sin(t);
  }
  const double th = sx == 0 && sy == 0 ? 0 : std::atan2(sy, sx) / 4, c = std::cos(th), s = std::sin(th);
  for (size_t v = base, n = out.positions.size() / 3; v < n; v++) {
    const double x = out.positions[v * 3], z = out.positions[v * 3 + 2];
    out.uvs[v * 2] = x * c + z * s;
    out.uvs[v * 2 + 1] = -x * s + z * c;
  }
}

// city.ts:543
inline double polyLength(const std::vector<CityPoint>& points) {
  double t = 0;
  for (size_t i = 1; i < points.size(); i++) t += jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
  return t;
}

// city.ts:551
inline CityPoint pointOn(const std::vector<CityPoint>& points, double s) {
  if (s <= 0) return points[0];
  double acc = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const double dx = points[i].x - points[i - 1].x, dz = points[i].z - points[i - 1].z;
    const double d = jsHypot({dx, dz});
    if (acc + d >= s) {
      const double t = d == 0 ? 0 : (s - acc) / d;
      return {points[i - 1].x + dx * t, points[i - 1].z + dz * t};
    }
    acc += d;
  }
  return points.back();
}

// city.ts:526 a slice of a polyline, fromStart metres in from one end and fromEnd in from the other
inline std::vector<CityPoint> slice(const std::vector<CityPoint>& points, double fromStart, double fromEnd) {
  const double total = polyLength(points);
  const double a = jsMin(fromStart, total * 0.45);
  const double b = total - jsMin(fromEnd, total * 0.45);
  if (b <= a) return {};
  std::vector<CityPoint> out{pointOn(points, a)};
  double acc = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const double d = jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
    if (acc + d > a && acc + d < b) out.push_back(points[i]);
    acc += d;
  }
  out.push_back(pointOn(points, b));
  return out;
}

// ---- placeModel (city.ts:615) and what it keeps beside a builder: the TS WeakMaps / builder.affiches, keyed by builder address ----
struct AfficheFace {  // render/affiches.ts:25
  double x = 0, y = 0, z = 0, nx = 0, nz = 0, hw = 0, hh = 0;
  std::string family; bool lit = true; double seed = 0, k = 0;
  std::optional<std::string> kind; std::optional<double> tilt, ax, az;
};
struct LampLight { double x = 0, z = 0, h = 0; std::optional<double> r, warm; double part = 1; };  // lamp-glow.ts:23; part (port): how strong, of a street lamp
struct ModelLight { std::array<double, 3> at{}; std::optional<double> r, warm; }; // models.ts:173 LAMP_LIGHTS entry
// A model: `(b: MeshBuilder) => void` with its name and its LAMP_LIGHTS entry (hasLights = LAMP_LIGHTS.has(model))
struct Model { std::string name; std::function<void(MeshBuilder&)> build; bool hasLights = false; std::vector<ModelLight> lights; };
inline std::unordered_map<const MeshBuilder*, std::vector<AfficheFace>> AFFICHES;                    // builder.affiches
inline std::vector<AfficheFace>& affichesOf(const MeshBuilder& b) { return AFFICHES[&b]; }
inline std::unordered_map<const MeshBuilder*, std::vector<LampLight>> LAMP_SINK;                      // city.ts:594
inline std::unordered_map<const MeshBuilder*, std::vector<std::array<double, 4>>> RIGID;              // city.ts:661
// native-only: instance table for MultiMesh (the TS has no such table). Beside RIGID: the model identity and the exact placement of each call, keyed by builder address.
struct InstRec { const Model* model; double x, y, z, heading; size_t base, nv; bool affiches; };
inline std::unordered_map<const MeshBuilder*, std::vector<InstRec>> INSTANCES;
inline std::unordered_map<const Model*, MeshBuilder> MODEL_MEMO;                                      // city.ts:614
inline std::map<std::string, double> LAMPS_PLACED;                                                    // city.ts:611 (counts)
inline std::map<std::string, std::string> LAMPS_PLACED_AT;                                            // ...and `${name}@`

inline void placeModel(MeshBuilder& out, const Model& model, double x, double y, double z, double heading) {
  if (offDeck && offDeck(x, z)) return;
  auto mit = MODEL_MEMO.find(&model);
  if (mit == MODEL_MEMO.end()) { mit = MODEL_MEMO.emplace(&model, MeshBuilder()).first; model.build(mit->second); fine::built(mit->second); }
  const MeshBuilder& tmp = mit->second;
  fine::carry(tmp, out, x, y, z, heading);   // (port) furniture_marks.hpp
  const size_t base = out.positions.size() / 3;
  const double cos_ = std::cos(heading);
  const double sin_ = std::sin(heading);
  for (size_t i = 0; i < tmp.positions.size(); i += 3) {
    const double px = tmp.positions[i], py = tmp.positions[i + 1], pz = tmp.positions[i + 2];
    out.positions.insert(out.positions.end(), {x + px * cos_ + pz * sin_, y + py, z - px * sin_ + pz * cos_});
    const double nx = tmp.normals[i], nz = tmp.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * cos_ + nz * sin_, tmp.normals[i + 1], -nx * sin_ + nz * cos_});
  }
  for (double v : tmp.uvs) out.uvs.push_back(v);
  for (double v : tmp.colors) out.colors.push_back(v);
  for (uint32_t idx : tmp.indices) out.indices.push_back((uint32_t)base + idx);
  auto ta = AFFICHES.find(&tmp);
  { auto r = RIGID.find(&out); if (r != RIGID.end() && !tmp.positions.empty()) {
      r->second.push_back({(double)base, (double)(tmp.positions.size() / 3), x, z});
      INSTANCES[&out].push_back({&model, x, y, z, heading, base, tmp.positions.size() / 3, ta != AFFICHES.end() && !ta->second.empty()});  // native-only: instance table for MultiMesh
  } }
  if (ta != AFFICHES.end() && !ta->second.empty()) {
    const int32_t rx = toInt32(jsRound(x * 7)), rm = imul(jsRound(z * 13), 2654435761.0);  // 0x9e3779b1
    const double here = (double)(uint32_t)imul((double)(rx ^ rm), 2246822507.0);            // 0x85ebca6b
    for (const AfficheFace& f : ta->second) {
      AfficheFace g = f;
      g.x = x + f.x * cos_ + f.z * sin_; g.y = y + f.y; g.z = z - f.x * sin_ + f.z * cos_;
      g.nx = f.nx * cos_ + f.nz * sin_; g.nz = -f.nx * sin_ + f.nz * cos_;
      g.seed = (double)(uint32_t)(toInt32(f.seed) ^ toInt32(here)); g.ax = x; g.az = z;
      affichesOf(out).push_back(g);
    }
  }
  auto sk = LAMP_SINK.find(&out);
  const bool lights = sk != LAMP_SINK.end() && model.hasLights;
  if (lights) {
    LAMPS_PLACED[model.name] = (LAMPS_PLACED.count(model.name) ? LAMPS_PLACED[model.name] : 0) + 1;
    char buf[32]; std::snprintf(buf, sizeof buf, "%.2f", heading);  // (toFixed(2); ties differ, debug only)
    LAMPS_PLACED_AT[model.name + "@"] = jsNumberToString(jsRound(x)) + "," + jsNumberToString(jsRound(z)) + "," + buf;
    for (const ModelLight& l : model.lights)
      sk->second.push_back({x + l.at[0] * cos_ + l.at[2] * sin_, z - l.at[0] * sin_ + l.at[2] * cos_, y + l.at[1], l.r, l.warm});
  }
}

// city.ts:662 models placed rigidly lift by the ground under their anchor, not each vertex under itself
inline void drapeRigid(MeshBuilder& out, Terrain& terrain) {
  if (terrain.flat()) return;
  auto& pos = out.positions;
  std::vector<double> own(pos.size() / 3, NAN);
  auto r = RIGID.find(&out);
  if (r != RIGID.end()) for (const auto& e : r->second) {
    const double g = terrain.heightAt(e[2], e[3]);
    for (size_t v = (size_t)e[0]; v < (size_t)(e[0] + e[1]); v++) own[v] = g;
  }
  for (size_t v = 0; v < own.size(); v++) pos[v * 3 + 1] += std::isnan(own[v]) ? terrain.heightAt(pos[v * 3], pos[v * 3 + 2]) : own[v];
}

// city.ts:687 a polyline with no segment longer than `step`
inline std::vector<CityPoint> densify(const std::vector<CityPoint>& pts, double step = 4) {
  std::vector<CityPoint> out{pts[0]};
  for (size_t i = 1; i < pts.size(); i++) {
    const double L = jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
    const double n = jsMax(1, std::ceil(L / step));
    for (double k = 1; k <= n; k++) {
      out.push_back({pts[i - 1].x + ((pts[i].x - pts[i - 1].x) * k) / n, pts[i - 1].z + ((pts[i].z - pts[i - 1].z) * k) / n});
    }
  }
  return out;
}

// city.ts:699 a flat ribbon of the given width along a polyline: one street, one layer. `pave` = the pavement's carriageway half-width
// (kind -1 - pave); `kerb(x, z, ox, oz, s)` flags a carriageway's corner as a real kerb.
inline void quadStrip(MeshBuilder& out, const std::vector<CityPoint>& pts0, double width, double y, const V3c& tint,
                      const std::function<double(double, double)>& ground = nullptr, bool carriage = false, std::optional<double> pave = std::nullopt,
                      const std::function<bool(double, double, double, double, double)>& kerb = nullptr) {
  const std::vector<CityPoint> pts = densify(pts0);
  const double h = width / 2;
  double s = 0;
  const double kind = carriage ? h : pave ? -1 - *pave : 0;
  for (size_t i = 1; i < pts.size(); i++, s += jsHypot({pts[i - 1].x - pts[i - 2].x, pts[i - 1].z - pts[i - 2].z})) {
    const CityPoint a = pts[i - 1], b = pts[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsHypot({dx, dz});
    if (len < 0.02) continue;
    const double nx = (-dz / len) * h, nz = (dx / len) * h;
    const double ex = (dx / len) * h * 0.55, ez = (dz / len) * h * 0.55;
    int cols = 1;
    if (ground) {
      const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
      double bow = -INFINITY;
      for (double f : {-0.5, 0.0, 0.5}) {
        const double v = std::fabs(ground(mx + nx * f * 2 * 0.5, mz + nz * f * 2 * 0.5)
          - (ground(mx + nx, mz + nz) * (0.5 + f * 0.5) + ground(mx - nx, mz - nz) * (0.5 - f * 0.5)));
        bow = jsMax(bow, v);
      }
      if (bow > 0.15) cols = (int)jsMax(2, std::ceil(width / 2.5));
    }
    for (int c = 0; c < cols; c++) {
      const double s0 = 1 - (2.0 * c) / cols;
      const double s1 = 1 - (2.0 * (c + 1)) / cols;
      out.quad({V3{a.x + nx * s0 - ex, y, a.z + nz * s0 - ez}, V3{a.x + nx * s1 - ex, y, a.z + nz * s1 - ez},
                V3{b.x + nx * s1 + ex, y, b.z + nz * s1 + ez}, V3{b.x + nx * s0 + ex, y, b.z + nz * s0 + ez}},
               {0, 1, 0},
               {V2{h * s0, s - h * 0.55}, V2{h * s1, s - h * 0.55}, V2{h * s1, s + len + h * 0.55}, V2{h * s0, s + len + h * 0.55}},
               tint, kind);
      if (kerb && cols == 1) {
        const size_t v = out.positions.size() / 3 - 4;
        const double ux = nx / h, uz = nz / h;
        const bool flags[4] = {kerb(a.x, a.z, ux, uz, s), kerb(a.x, a.z, -ux, -uz, s), kerb(b.x, b.z, -ux, -uz, s + len), kerb(b.x, b.z, ux, uz, s + len)};
        for (int q = 0; q < 4; q++) if (flags[q]) out.colors[(v + q) * 4 + 1] = tint[0] + KERB_FLAG;
      }
    }
  }
}

// city.ts:779 the kerb: a vertical face either side of the carriageway, from the road up to the pavement
inline void kerbStrip(MeshBuilder& out, const std::vector<CityPoint>& pts0, double width, double bottom, double top) {
  const V3c PAVEMENT{0.52, 0.51, 0.485};  // city.ts:475
  const std::vector<CityPoint> pts = densify(pts0);
  const double h = width / 2;
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint a = pts[i - 1], b = pts[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsHypot({dx, dz});
    if (len < 0.02) continue;
    const double ux = dx / len, uz = dz / len;
    for (double side : {1.0, -1.0}) {
      const double ox = -uz * h * side, oz = ux * h * side;
      const V3 p0{a.x + ox, bottom, a.z + oz}, p1{b.x + ox, bottom, b.z + oz}, q1{b.x + ox, top, b.z + oz}, q0{a.x + ox, top, a.z + oz};
      const std::array<V3, 4> order = side > 0 ? std::array<V3, 4>{p0, p1, q1, q0} : std::array<V3, 4>{q0, q1, p1, p0};
      out.quad(order, V3{-uz * side, 0, ux * side},
        {V2{0, 0}, V2{len / 2.4, 0}, V2{len / 2.4, (top - bottom) / 2.4}, V2{0, (top - bottom) / 2.4}}, PAVEMENT, 0);
    }
  }
}

// city.ts:815 a junction's arm (Junction['arms'])
struct JunctionArm { double ux = 0, uz = 0, half = 0; bool foot = false; std::string surface; bool raised = false; std::optional<double> edgeId; };

// city.ts:876 Andrew's monotone chain
inline std::vector<CityPoint> convexHull(const std::vector<CityPoint>& pts) {
  std::vector<CityPoint> p = pts;
  // (a.x - b.x) || (a.z - b.z) < 0, stable as Array.sort is
  std::stable_sort(p.begin(), p.end(), [](const CityPoint& a, const CityPoint& b) {
    double c = a.x - b.x;
    if (c == 0 || std::isnan(c)) c = a.z - b.z;
    return c < 0;
  });
  auto cross = [](const CityPoint& o, const CityPoint& a, const CityPoint& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  auto half = [&](const std::vector<CityPoint>& src) {
    std::vector<CityPoint> out;
    for (const CityPoint& q : src) {
      while (out.size() >= 2 && cross(out[out.size() - 2], out[out.size() - 1], q) <= 0) out.pop_back();
      out.push_back(q);
    }
    out.pop_back();
    return out;
  };
  std::vector<CityPoint> rev(p.rbegin(), p.rend());
  std::vector<CityPoint> r = half(p);
  std::vector<CityPoint> r2 = half(rev);
  r.insert(r.end(), r2.begin(), r2.end());
  return r;
}

// city.ts:815 the paved area where several streets meet: the convex hull of their mouths
inline std::vector<CityPoint> junctionHull(const std::vector<JunctionArm>& arms, const CityPoint& at, double widen) {
  std::vector<CityPoint> pts;
  double reach = 0;
  for (const auto& a : arms) reach = jsMax(reach, a.half);
  reach = reach * 1.35 + widen + 0.4;
  for (const auto& a : arms) {
    const double h = a.half + widen;
    const double cx = at.x + a.ux * reach, cz = at.z + a.uz * reach;
    pts.push_back({cx - a.uz * h, cz + a.ux * h});
    pts.push_back({cx + a.uz * h, cz - a.ux * h});
  }
  return convexHull(pts);
}

// city.ts:835 is the point inside this footprint (flat x, z ring), allowing a margin
inline bool withinRing(const std::vector<double>& ring, double x, double z, double margin) {
  double minx = INFINITY, maxx = -INFINITY, minz = INFINITY, maxz = -INFINITY;
  for (size_t i = 0; i < ring.size(); i += 2) {
    if (ring[i] < minx) minx = ring[i];
    if (ring[i] > maxx) maxx = ring[i];
    if (ring[i + 1] < minz) minz = ring[i + 1];
    if (ring[i + 1] > maxz) maxz = ring[i + 1];
  }
  if (x < minx - margin || x > maxx + margin || z < minz - margin || z > maxz + margin) return false;
  bool hit = false;
  const size_t n = ring.size() / 2;
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    const double xi = ring[2 * i], zi = ring[2 * i + 1], xj = ring[2 * j], zj = ring[2 * j + 1];
    if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) hit = !hit;
  }
  return hit;
}

// city.ts:860 distance from a point to a segment
inline double pointToSegment(const CityPoint& p, const CityPoint& a, const CityPoint& b) {
  const double dx = b.x - a.x, dz = b.z - a.z;
  const double len2 = dx * dx + dz * dz;
  const double t = len2 == 0 ? 0 : jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / len2));
  return jsHypot({p.x - (a.x + dx * t), p.z - (a.z + dz * t)});
}

// city.ts:869
inline double lengthOf(const std::vector<CityPoint>& pts) {
  double t = 0;
  for (size_t i = 1; i < pts.size(); i++) t += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
  return t;
}

// city.ts:893 the thick white line traffic stops at, painted across a junction arm
inline void stopBar(MeshBuilder& out, double x, double z, double ux, double uz, double width) {
  const V3c white{0.88, 0.87, 0.82};
  const double hx = (-uz * width) / 2, hz = (ux * width) / 2;
  const double t = 0.3;
  out.quad({V3{x + hx - ux * t, 0.064, z + hz - uz * t}, V3{x - hx - ux * t, 0.064, z - hz - uz * t},
            V3{x - hx + ux * t, 0.064, z - hz + uz * t}, V3{x + hx + ux * t, 0.064, z + hz + uz * t}},
           V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, white, 0);
}

// city.ts:917 the nearest carriageway to a crossing: how wide it is, and where its centre line runs
struct Carriageway { double span = 0; bool hasOn = false; CityPoint a{}, b{}; };

// city.ts:930 the part of a crossing that is actually ON the road
inline std::vector<CityPoint> onCarriageway(const std::vector<CityPoint>& pts, const Carriageway& road) {
  const double len = lengthOf(pts);
  if (!road.hasOn) {
    const double trim = jsMax(0, (len - jsMin(len, road.span)) / 2);
    return slice(pts, trim, trim);
  }
  const CityPoint a = road.a, b = road.b;
  const double dx = b.x - a.x, dz = b.z - a.z;
  const double d = jsHypot({dx, dz});
  if (d < 1e-3) return slice(pts, 0, 0);
  const double cx = pts.back().x - pts[0].x, cz = pts.back().z - pts[0].z;
  const double cl = jsHypot({cx, cz});
  if (cl < 1e-3 || std::fabs((cx * dx + cz * dz) / (cl * d)) > 0.5) return {};
  const double nx = -dz / d, nz = dx / d;
  double best = INFINITY, cx0 = pts[0].x, cz0 = pts[0].z;
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint p = pts[i - 1], q = pts[i];
    const double op = (p.x - a.x) * nx + (p.z - a.z) * nz;
    const double oq = (q.x - a.x) * nx + (q.z - a.z) * nz;
    if (op == oq) continue;
    const double f = jsMax(0, jsMin(1, op / (op - oq)));
    const double x = p.x + (q.x - p.x) * f, z = p.z + (q.z - p.z) * f;
    const double off = std::fabs((x - a.x) * nx + (z - a.z) * nz);
    if (off < best) { best = off; cx0 = x; cz0 = z; }
  }
  if (best > road.span) return {};
  const double along = ((cx0 - a.x) * dx + (cz0 - a.z) * dz) / d;
  const double ox = a.x + (dx / d) * along, oz = a.z + (dz / d) * along;
  const double half = jsMax(0.8, road.span / 2 - 0.5);
  return {{ox - nx * half, oz - nz * half}, {ox + nx * half, oz + nz * half}};
}

// city.ts:984 a zebra crossing: bars across the direction of walking
inline void zebra(MeshBuilder& out, const std::vector<CityPoint>& pts, double width, double bar = 0.52, double gap = 0.48) {
  const V3c white{0.88, 0.87, 0.82};
  double travelled = 0;
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint a = pts[i - 1], b = pts[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsHypot({dx, dz});
    if (len < 0.05) continue;
    const double ux = dx / len, uz = dz / len;
    const double hx = (-uz * width) / 2, hz = (ux * width) / 2;
    double t = 0;
    while (t < len) {
      const double phase = std::fmod(travelled + t, bar + gap);
      if (phase < bar) {
        const double seg = jsMax(1e-3, jsMin(bar - phase, len - t));
        const double x0 = a.x + ux * t, z0 = a.z + uz * t, x1 = a.x + ux * (t + seg), z1 = a.z + uz * (t + seg);
        out.quad({V3{x0 + hx, 0.064, z0 + hz}, V3{x0 - hx, 0.064, z0 - hz}, V3{x1 - hx, 0.064, z1 - hz}, V3{x1 + hx, 0.064, z1 + hz}},
                 V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, white, 0);
        t += seg;
      } else {
        t += jsMax(1e-3, bar + gap - phase);
      }
    }
    travelled += len;
  }
}

// city.ts:1031
inline const V3c BUS_RED{0.46, 0.14, 0.12};
inline const V3c BIKE_GREEN{0.27, 0.52, 0.3};
inline const std::array<V3c, 6>& RAINBOW() {
  static const std::array<V3c, 6> v = {{{0.82, 0.12, 0.12}, {0.92, 0.48, 0.1}, {0.95, 0.85, 0.15}, {0.15, 0.6, 0.25}, {0.15, 0.35, 0.8}, {0.45, 0.2, 0.6}}};
  return v;
}

// city.ts:1041 the page a carriageway is drawn with
inline std::string drawnSurface(const PackedEdge& e) { return !e.foot && e.surface == "concrete" ? "asphalt" : e.surface; }

// city.ts:1046 a street's own height (its baked profile) at the point of it nearest (x, z)
inline std::optional<double> heightOnEdge(const PackedEdge& e, double x, double z) {
  if (!e.heights) return std::nullopt;
  const auto& h = *e.heights;
  const auto& p = e.points;
  double best = INFINITY;
  std::optional<double> y;
  for (size_t i = 1; i < p.size() / 2; i++) {
    const double ax = p[2 * i - 2], az = p[2 * i - 1], bx = p[2 * i], bz = p[2 * i + 1];
    const double dx = bx - ax, dz = bz - az, l2 = jsOr1Eps(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / l2));
    const double d = jsHypot({ax + dx * t - x, az + dz * t - z});
    if (d < best) { best = d; y = h[i - 1] + (h[i] - h[i - 1]) * t; }
  }
  return y;
}

// city.ts:1062 a point s metres along a polyline, and the unit direction there
struct LinePoint { double x, z, ux, uz; };
inline LinePoint alongLine(const std::vector<CityPoint>& pts, double s) {
  double left = jsMax(0, s);
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint a = pts[i - 1], b = pts[i];
    const double L = orEps6(jsHypot({b.x - a.x, b.z - a.z}));
    if (left <= L || i == pts.size() - 1) {
      const double t = jsMin(1, left / L);
      return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, (b.x - a.x) / L, (b.z - a.z) / L};
    }
    left -= L;
  }
  return {pts[0].x, pts[0].z, 1, 0};
}

// city.ts:1079 Paris's yellow ZIGZAG along the kerb at a bus stop
inline void zigzag(MeshBuilder& out, const std::vector<CityPoint>& pts, double s0, double s1, double offset, double y, double amp, double step, const V3c& colour) {
  const double w = 0.07;
  for (double s = s0, k = 0; s < s1 - 1e-6; s += step, k++) {
    const LinePoint a = alongLine(pts, s), b = alongLine(pts, jsMin(s1, s + step));
    const bool even = std::fmod(k, 2) == 0;
    const double oa = offset + (even ? -amp : amp), ob = offset + (even ? amp : -amp);
    const CityPoint pa{a.x - a.uz * oa, a.z + a.ux * oa}, pb{b.x - b.uz * ob, b.z + b.ux * ob};
    const double dx = pb.x - pa.x, dz = pb.z - pa.z, L = orEps6(jsHypot({dx, dz})), nx = -dz / L * w, nz = dx / L * w;
    out.quad({V3{pa.x - nx, y, pa.z - nz}, V3{pb.x - nx, y, pb.z - nz}, V3{pb.x + nx, y, pb.z + nz}, V3{pa.x + nx, y, pa.z + nz}},
             V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
  }
}

// city.ts:1096 BUS painted across a Paris bus lane: glyphs are lines in a unit box
inline const std::array<std::vector<std::array<double, 4>>, 3>& BUS_GLYPHS() {
  static const std::array<std::vector<std::array<double, 4>>, 3> g = {{
    {{0, 0, 0, 1}, {0, 1, 0.7, 1}, {0.7, 1, 0.9, 0.85}, {0.9, 0.85, 0.9, 0.65}, {0.9, 0.65, 0.7, 0.5}, {0, 0.5, 0.7, 0.5},
     {0.7, 0.5, 1, 0.35}, {1, 0.35, 1, 0.15}, {1, 0.15, 0.8, 0}, {0.8, 0, 0, 0}},
    {{0, 1, 0, 0.2}, {0, 0.2, 0.2, 0}, {0.2, 0, 0.8, 0}, {0.8, 0, 1, 0.2}, {1, 0.2, 1, 1}},
    {{1, 0.9, 0.8, 1}, {0.8, 1, 0.2, 1}, {0.2, 1, 0, 0.85}, {0, 0.85, 0, 0.62}, {0, 0.62, 0.2, 0.5}, {0.2, 0.5, 0.8, 0.5},
     {0.8, 0.5, 1, 0.38}, {1, 0.38, 1, 0.15}, {1, 0.15, 0.8, 0}, {0.8, 0, 0.2, 0}, {0.2, 0, 0, 0.1}}}};
  return g;
}
inline void busWord(MeshBuilder& out, const std::vector<CityPoint>& pts, double s, double offset, bool ahead) {
  const LinePoint m = alongLine(pts, s);
  const double dir = ahead ? 1 : -1;
  const double fx = m.ux * dir, fz = m.uz * dir;
  const double rx = fz, rz = -fx;
  const double cx = m.x - m.uz * offset, cz = m.z + m.ux * offset;
  auto at = [&](double letter, double gx, double gy) -> std::array<double, 2> {
    const double a = (letter - 1) * 0.95 + (gx - 0.5) * 0.7;
    const double f = gy * 2.4 - 1.2;
    return {cx + rx * a + fx * f, cz + rz * a + fz * f};
  };
  const double w = 0.07;
  const auto& G = BUS_GLYPHS();
  for (size_t letter = 0; letter < G.size(); letter++) {
    for (const auto& seg : G[letter]) {
      const auto A = at((double)letter, seg[0], seg[1]), B = at((double)letter, seg[2], seg[3]);
      const double ax = A[0], az = A[1], bx = B[0], bz = B[1];
      const double dx = bx - ax, dz = bz - az, L = orEps6(jsHypot({dx, dz})), nx = -dz / L * w, nz = dx / L * w;
      out.quad({V3{ax - nx, 0.065, az - nz}, V3{bx - nx, 0.065, bz - nz}, V3{bx + nx, 0.065, bz + nz}, V3{ax + nx, 0.065, az + nz}},
               V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.86, 0.85, 0.79}, 0);
    }
  }
}

// city.ts:1126 painted markings: dashes `on` m of every `period` m, offset from the centre line
inline void dashedLine(MeshBuilder& out, const std::vector<CityPoint>& pts, double offset, double y, double width, double on, double period,
                       const V3c& white = {0.86, 0.85, 0.79}) {
  double travelled = 0;
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint a = pts[i - 1], b = pts[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsHypot({dx, dz});
    if (len < 0.02) continue;
    const double ux = dx / len, uz = dz / len;
    const double ox = (-dz / len) * offset, oz = (dx / len) * offset;
    double t = 0;
    while (t < len) {
      const double phase = std::fmod(travelled + t, period);
      if (phase < on) {
        const double seg = jsMax(1e-3, jsMin(on - phase, len - t));
        const double x0 = a.x + ux * t + ox, z0 = a.z + uz * t + oz;
        const double x1 = a.x + ux * (t + seg) + ox, z1 = a.z + uz * (t + seg) + oz;
        const double strips = jsMax(1, std::ceil(width / 1.2));
        for (double k = 0; k < strips; k++) {
          const double f0 = -0.5 + k / strips, f1 = -0.5 + (k + 1) / strips;
          const double a0x = -uz * width * f0, a0z = ux * width * f0, a1x = -uz * width * f1, a1z = ux * width * f1;
          out.quad({V3{x0 + a1x, y, z0 + a1z}, V3{x0 + a0x, y, z0 + a0z}, V3{x1 + a0x, y, z1 + a0z}, V3{x1 + a1x, y, z1 + a1z}},
                   V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, white, 0);
        }
        t += seg;
      } else {
        t += jsMax(1e-3, period - phase);
      }
    }
    travelled += len;
  }
}

// ---- contentBounds / distantSea / distantGround / sinkDistantUnder (city.ts:1253-1545), geometry only ----
struct Box { double x0 = 0, x1 = 0, z0 = 0, z1 = 0; };
// city.ts:1253 where the city's content is (pkg.box + the index's contentBox); nullopt = no bounds
inline std::optional<Box> contentBounds(const std::optional<Box>& B, const std::optional<Box>& contentBox) {
  const double BOX = 1500;
  std::optional<Box> box;
  if (B) box = Box{B->x0 - BOX, B->x1 + BOX, B->z0 - BOX, B->z1 + BOX};
  if (!contentBox) return box;
  const double PAD = 400;
  const Box c = *contentBox, grown{c.x0 - PAD, c.x1 + PAD, c.z0 - PAD, c.z1 + PAD};
  if (!box) return grown;
  return Box{jsMin(grown.x0, box->x0), jsMax(grown.x1, box->x1), jsMin(grown.z0, box->z0), jsMax(grown.z1, box->z1)};
}

// city.ts:1276 the sea beyond the tiles: the flat plane's positions, normals, indices (nullopt = no sea drawn)
struct SeaPlane { std::vector<double> pos, nrm; std::vector<uint32_t> idx; };
inline std::optional<SeaPlane> distantSea(const std::optional<PackedTerrain>& t, std::optional<double> sea) {
  if (!t || !sea) return std::nullopt;
  const double PAD = 3000, SIZE = 2000;
  const double x0 = t->x0 - PAD, z0 = t->z0 - PAD;
  const double x1 = t->x0 + (t->cols - 1) * t->step + PAD, z1 = t->z0 + (t->rows - 1) * t->step + PAD;
  const double y = *sea - 0.3;
  SeaPlane o;
  for (double z = z0; z < z1; z += SIZE) {
    for (double x = x0; x < x1; x += SIZE) {
      const uint32_t n = (uint32_t)(o.pos.size() / 3);
      const double xa = jsMin(x + SIZE, x1), za = jsMin(z + SIZE, z1);
      o.pos.insert(o.pos.end(), {x, y, z, xa, y, z, xa, y, za, x, y, za});
      o.nrm.insert(o.nrm.end(), {0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0});
      o.idx.insert(o.idx.end(), {n, n + 1, n + 2, n, n + 2, n + 3});
    }
  }
  return o;
}

// city.ts:1314 the distant ground's chunks (a Mesh in the TS: here its post vertices `pos` (Float32Array) and triangles), for sinkDistantUnder
struct DistantChunk { double c0 = 0, r0 = 0, W = 0; std::vector<int32_t> id; std::vector<float> pos; std::vector<uint32_t> idx; };
struct DistantChunks { PackedTerrain t; double per = 1; std::map<std::string, DistantChunk> chunks; };
inline std::optional<DistantChunks> distantChunks;

// city.ts:1323 UNDER A CUT: every way running DISTANT_CUT_MIN m under the coarse surface takes the posts within DISTANT_CUT_REACH m of it
// down to DISTANT_CUT_SINK m under its own level. Returns the keys of the chunks changed (the TS `dirty` set, in insertion order).
inline std::vector<std::string> sinkDistantUnder(const std::vector<PackedEdge>& edges) {
  std::vector<std::string> dirty;
  if (!DISTANT_CUT || !distantChunks) return dirty;
  DistantChunks& D = *distantChunks;
  const PackedTerrain& t = D.t;
  const double per = D.per;
  const auto& H = t.heights;
  auto coarse = [&](double x, double z) {
    const double fc = jsMax(0, jsMin(t.cols - 1.001, (x - t.x0) / t.step)), fr = jsMax(0, jsMin(t.rows - 1.001, (z - t.z0) / t.step));
    const double c = std::floor(fc), r = std::floor(fr), u = fc - c, v = fr - r;
    const size_t i = (size_t)(r * t.cols + c);
    return ((double)H[i] * (1 - u) + (double)H[i + 1] * u) * (1 - v) + ((double)H[i + (size_t)t.cols] * (1 - u) + (double)H[i + (size_t)t.cols + 1] * u) * v;
  };
  const double R = std::ceil(DISTANT_CUT_REACH / t.step);
  std::set<std::string> seen;
  for (const PackedEdge& e : edges) {
    if (!e.heights || e.heights->empty() || e.bridge || (e.tunnel && !e.cut)) continue;
    const auto pts = unpackPoints(e.points);
    const auto& eh = *e.heights;
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ a = pts[i - 1], b = pts[i];
      const double n = jsMax(1, std::ceil(jsHypot({b.x - a.x, b.z - a.z}) / (t.step / 2)));
      for (double j = 0; j <= n; j++) {
        const double f = j / n, x = a.x + (b.x - a.x) * f, z = a.z + (b.z - a.z) * f, h = eh[i - 1] + (eh[i] - eh[i - 1]) * f;
        if (h > coarse(x, z) - DISTANT_CUT_MIN) continue;
        const double c0 = std::floor((x - t.x0) / t.step), r0 = std::floor((z - t.z0) / t.step);
        for (double r = r0 - R + 1; r <= r0 + R; r++) for (double c = c0 - R + 1; c <= c0 + R; c++) {
          const double kcs[4][2] = {{std::floor(c / per), std::floor(r / per)}, {std::floor(c / per) - 1, std::floor(r / per)},
                                    {std::floor(c / per), std::floor(r / per) - 1}, {std::floor(c / per) - 1, std::floor(r / per) - 1}};
          for (const auto& kk : kcs) {
            const std::string key = jsNumberToString(kk[0]) + "," + jsNumberToString(kk[1]);
            auto it = D.chunks.find(key);
            if (it == D.chunks.end()) continue;
            DistantChunk& ch = it->second;
            if (c < ch.c0 || r < ch.r0 || c - ch.c0 >= ch.W || r > ch.r0 + per) continue;
            const double ix = (r - ch.r0) * ch.W + (c - ch.c0);
            if (ix < 0 || ix >= (double)ch.id.size()) continue;
            const int32_t vi = ch.id[(size_t)ix];
            if (vi < 0 || (double)ch.pos[(size_t)vi * 3 + 1] <= h - DISTANT_CUT_SINK) continue;
            ch.pos[(size_t)vi * 3 + 1] = (float)(h - DISTANT_CUT_SINK);
            if (seen.insert(key).second) dirty.push_back(key);
          }
        }
      }
    }
  }
  return dirty;
}

// city.ts:1358 the coarse ground in 800 m chunks (kept in `distantChunks`) plus the skirt beyond the grid, returned as a builder.
// `box` = contentBounds(pkg); `terrain` supplies the river's clamp. nullopt when there is no coarse grid.
inline std::optional<MeshBuilder> distantGround(Terrain& terrain, const std::optional<PackedTerrain>& pkgTerrain, const std::optional<Box>& box) {
  const std::optional<PackedTerrain> tt = groundGrid(pkgTerrain);
  if (!tt) return std::nullopt;
  const PackedTerrain& t = *tt;
  MeshBuilder out;
  const double stride = 1;
  const double step = t.step * stride;
  const double boxMargin = 0;
  const double CHUNK = 800;
  const double per = jsMax(1, jsRound(CHUNK / step));
  auto inBox = [&](double c, double r) {
    const double x = t.x0 + c * t.step, z = t.z0 + r * t.step;
    return !(box && (x + step < box->x0 - boxMargin || x > box->x1 + boxMargin || z + step < box->z0 - boxMargin || z > box->z1 + boxMargin));
  };
  const auto& rc = terrain.river();
  auto clampAt = [&](double c, double r) {
    const double h = t.heights[(size_t)(r * t.cols + c)];
    return rc ? rc(t.x0 + c * t.step, t.z0 + r * t.step, h) : h;
  };
  auto distantY0 = [&](double c, double r) {
    const double own = clampAt(c, r);
    if (!rc) return own;
    double y = own;
    for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
      if ((!dr && !dc) || c + dc < 0 || r + dr < 0 || c + dc >= t.cols || r + dr >= t.rows) continue;
      const double raw = t.heights[(size_t)((r + dr) * t.cols + c + dc)], cl = clampAt(c + dc, r + dr);
      if (cl < raw - 0.01) y = jsMin(y, cl + DISTANT_BANK_LIFT);
    }
    return y;
  };
  distantChunks = DistantChunks{t, per, {}};
  for (double r0 = 0; r0 + stride < t.rows; r0 += per * stride) {
    for (double c0 = 0; c0 + stride < t.cols; c0 += per * stride) {
      const double r1 = jsMin(r0 + per * stride, t.rows - 1), c1 = jsMin(c0 + per * stride, t.cols - 1);
      const double W = c1 - c0 + 1;
      std::vector<int32_t> id((size_t)(W * (r1 - r0 + 1)), -1);
      std::vector<double> pos;
      std::vector<uint32_t> idx;
      auto v = [&](double c, double r) -> uint32_t {
        const size_t k = (size_t)((r - r0) * W + (c - c0));
        if (id[k] < 0) { id[k] = (int32_t)(pos.size() / 3); pos.insert(pos.end(), {t.x0 + c * t.step, distantY0(c, r), t.z0 + r * t.step}); }
        return (uint32_t)id[k];
      };
      for (double r = r0; r < r1; r += stride) {
        for (double c = c0; c < c1; c += stride) {
          if (!inBox(c, r)) continue;
          const uint32_t a = v(c, r), b = v(c + stride, r), cc = v(c + stride, r + stride), d = v(c, r + stride);
          idx.insert(idx.end(), {a, b, cc, a, cc, d});
        }
      }
      if (idx.empty()) continue;
      DistantChunk ch; ch.c0 = c0; ch.r0 = r0; ch.W = W; ch.id = std::move(id); ch.idx = std::move(idx);
      for (double p : pos) ch.pos.push_back((float)p);
      distantChunks->chunks[jsNumberToString(c0 / per) + "," + jsNumberToString(r0 / per)] = std::move(ch);
    }
  }
  const double far = 3000;
  const double x1 = t.x0 + (t.cols - 1) * t.step, z1 = t.z0 + (t.rows - 1) * t.step;
  auto hAt = [&](double c, double r) { return (double)t.heights[(size_t)(r * t.cols + c)]; };
  auto skirt = [&](V3 a, V3 b, double ox, double oz) {
    out.quad({a, b, V3{b[0] + ox, b[1], b[2] + oz}, V3{a[0] + ox, a[1], a[2] + oz}}, V3{0, 1, 0},
             {V2{0, 0}, V2{step, 0}, V2{step, far}, V2{0, far}}, V3{0.5, 0.5, 0.5}, 0);
  };
  for (double c = 0; c + 1 < t.cols; c++) {
    const double xa = t.x0 + c * t.step, xb = xa + t.step;
    skirt({xa, hAt(c, 0), t.z0}, {xb, hAt(c + 1, 0), t.z0}, 0, -far);
    skirt({xa, hAt(c, t.rows - 1), z1}, {xb, hAt(c + 1, t.rows - 1), z1}, 0, far);
  }
  for (double r = 0; r + 1 < t.rows; r++) {
    const double za = t.z0 + r * t.step, zb = za + t.step;
    skirt({t.x0, hAt(0, r), za}, {t.x0, hAt(0, r + 1), zb}, -far, 0);
    skirt({x1, hAt(t.cols - 1, r), za}, {x1, hAt(t.cols - 1, r + 1), zb}, far, 0);
  }
  const double corners[4][6] = {{t.x0, t.z0, 0, 0, -1, -1}, {x1, t.z0, t.cols - 1, 0, 1, -1}, {t.x0, z1, 0, t.rows - 1, -1, 1}, {x1, z1, t.cols - 1, t.rows - 1, 1, 1}};
  for (const auto& k : corners) {
    const double cx = k[0], cz = k[1], c = k[2], r = k[3], sx = k[4], sz = k[5];
    const double h = hAt(c, r);
    out.quad({V3{cx, h, cz}, V3{cx + sx * far, h, cz}, V3{cx + sx * far, h, cz + sz * far}, V3{cx, h, cz + sz * far}}, V3{0, 1, 0},
             {V2{0, 0}, V2{far, 0}, V2{far, far}, V2{0, far}}, V3{0.5, 0.5, 0.5}, 0);
  }
  return out;
}

// city.ts:2006 furniture kept off the road, counted (window.__furnitureSkipped)
struct SkippedLog { double n = 0; std::vector<std::tuple<double, double, std::string>> at; };
inline SkippedLog SKIPPED;
// city.ts:2014
inline bool skippedIf(const std::optional<std::string>& why, double x, double z, const std::string& what) {
  if (!why) return false;
  SKIPPED.n++;
  if (SKIPPED.at.size() < 200) SKIPPED.at.emplace_back(jsRound(x), jsRound(z), what + " (" + *why + ")");
  return true;
}

// city.ts:2022 even-odd point in polygon
inline bool insideRing(const std::vector<CityPoint>& ring, double x, double z) {
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const CityPoint a = ring[i], b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}

// city.ts:2041 a long ground way in pieces of about PIECE m that share their cut points
#ifndef GEO_HAVE_SPLITLONG
#define GEO_HAVE_SPLITLONG
inline std::vector<PackedEdge> splitLong(const PackedEdge& e) {
  const size_t n = e.points.size() / 2;
  if (n < 3) return {e};
  double total = 0;
  for (size_t i = 1; i < n; i++) total += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
  if (total <= PIECE * 1.6) return {e};
  std::vector<PackedEdge> out;
  size_t start = 0;
  double acc = 0, k = 0;
  auto cut = [&](size_t end, bool last) {
    PackedEdge p = e;
    p.points.assign(e.points.begin() + 2 * start, e.points.begin() + std::min(e.points.size(), 2 * end + 2));
    if (e.heights) p.heights = std::vector<double>(e.heights->begin() + start, e.heights->begin() + std::min(e.heights->size(), end + 1));
    p.a = start == 0 ? e.a : -(e.id * 1000 + k);
    p.b = last ? e.b : -(e.id * 1000 + k + 1);
    out.push_back(std::move(p));
    k++;
    start = end;
    acc = 0;
  };
  for (size_t i = 1; i < n; i++) {
    acc += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
    if (acc >= PIECE && i < n - 1) cut(i, false);
  }
  cut(n - 1, true);
  return out;
}
#endif

// city.ts:7277
inline std::array<double, 3> hexRgb(const std::string& hex) {
  auto hx = [&](size_t from) -> double {  // parseInt(hex.slice(from, from + 2), 16)
    const std::string s = hex.substr(std::min(from, hex.size()), 2);
    double v = 0; size_t n = 0;
    for (char ch : s) {
      int d = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
      if (d < 0) break;
      v = v * 16 + d; n++;
    }
    return n == 0 ? NAN : v;
  };
  return {hx(1) / 255, hx(3) / 255, hx(5) / 255};
}

// city.ts:7304 a ring clipped to an axis-aligned box (Sutherland-Hodgman, one side at a time)
inline std::vector<CityPoint> clipToBox(const std::vector<CityPoint>& ring, double x0, double z0, double x1, double z1) {
  using P = CityPoint;
  auto side = [](const std::vector<P>& pts, const std::function<bool(const P&)>& inside, const std::function<P(const P&, const P&)>& cut) {
    std::vector<P> out;
    for (size_t i = 0; i < pts.size(); i++) {
      const P a = pts[i], b = pts[(i + 1) % pts.size()];
      const bool ia = inside(a), ib = inside(b);
      if (ia) out.push_back(a);
      if (ia != ib) out.push_back(cut(a, b));
    }
    return out;
  };
  auto atX = [](double x) { return [x](const P& a, const P& b) { return P{x, a.z + ((x - a.x) / (b.x - a.x)) * (b.z - a.z)}; }; };
  auto atZ = [](double z) { return [z](const P& a, const P& b) { return P{a.x + ((z - a.z) / (b.z - a.z)) * (b.x - a.x), z}; }; };
  std::vector<P> r = ring;
  r = side(r, [&](const P& p) { return p.x >= x0; }, atX(x0));
  r = side(r, [&](const P& p) { return p.x <= x1; }, atX(x1));
  r = side(r, [&](const P& p) { return p.z >= z0; }, atZ(z0));
  r = side(r, [&](const P& p) { return p.z <= z1; }, atZ(z1));
  return r;
}

// city.ts:7333 a ring grown by `pad` metres: each vertex moved out along its two edges' outward normals (mitred, capped at 3x pad)
inline std::vector<CityPoint> padRing(const std::vector<CityPoint>& r, double pad) {
  const size_t n = r.size();
  if (n < 3) return r;
  double a2 = 0;
  for (size_t i = 0; i < n; i++) { const CityPoint p = r[i], q = r[(i + 1) % n]; a2 += p.x * q.z - q.x * p.z; }
  const double sgn = a2 > 0 ? 1 : -1;
  std::vector<CityPoint> out;
  for (size_t i = 0; i < n; i++) {
    const CityPoint p = r[i], pr = r[(i + n - 1) % n], nx = r[(i + 1) % n];
    auto nrm = [&](double dx, double dz) { const double l = jsOr1(jsHypot({dx, dz})); return CityPoint{sgn * dz / l, -sgn * dx / l}; };
    const CityPoint n1 = nrm(p.x - pr.x, p.z - pr.z), n2 = nrm(nx.x - p.x, nx.z - p.z);
    double bx = n1.x + n2.x, bz = n1.z + n2.z;
    const double bl = jsOr1(jsHypot({bx, bz}));
    bx /= bl; bz /= bl;
    const double k = jsMin(3, 1 / jsMax(0.2, bx * n1.x + bz * n1.z));
    out.push_back({p.x + bx * pad * k, p.z + bz * pad * k});
  }
  return out;
}

// city.ts:7387 a ring with its edges minEdge m or longer moved d m outward (each corner where its two edges' moved lines cross)
inline std::vector<CityPoint> growRing(const std::vector<CityPoint>& ring, double d, double minEdge) {
  const size_t n = ring.size();
  double a2 = 0;
  for (size_t i = 0; i < n; i++) { const CityPoint p = ring[i], q = ring[(i + 1) % n]; a2 += p.x * q.z - q.x * p.z; }
  const double sgn = a2 > 0 ? 1 : -1;
  struct L { double x, z, dx, dz; };
  std::vector<L> lines;
  for (size_t i = 0; i < n; i++) {
    const CityPoint p = ring[i], q = ring[(i + 1) % n];
    const double dx = q.x - p.x, dz = q.z - p.z, l = jsOr1(jsHypot({dx, dz}));
    const double off = l >= minEdge ? d : 0, nx = (sgn * dz) / l, nz = (-sgn * dx) / l;
    lines.push_back({p.x + nx * off, p.z + nz * off, dx / l, dz / l});
  }
  std::vector<CityPoint> out;
  for (size_t i = 0; i < n; i++) {
    const L A = lines[(i + n - 1) % n], B = lines[i];
    const double den = A.dx * B.dz - A.dz * B.dx;
    if (std::fabs(den) < 0.2) { out.push_back({B.x, B.z}); continue; }
    const double t = ((B.x - A.x) * B.dz - (B.z - A.z) * B.dx) / den;
    out.push_back({A.x + A.dx * t, A.z + A.dz * t});
  }
  return out;
}

// city.ts:7410 the height at (x, z) of a polyline with heights: its nearest point's
inline double lineLevel(const std::vector<CityPoint>& pts, const std::vector<double>& h, double x, double z) {
  double best = INFINITY, y = h[0];
  for (size_t i = 1; i < pts.size(); i++) {
    const CityPoint a = pts[i - 1];
    const double dx = pts[i].x - a.x, dz = pts[i].z - a.z;
    const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz)));
    const double d = jsHypot({a.x + dx * t - x, a.z + dz * t - z});
    if (d < best) { best = d; y = h[i - 1] + (h[i] - h[i - 1]) * t; }
  }
  return y;
}

// city.ts:7449 dropDryWater in steps: cut the water triangles from `i0` on to the wet part. `wallSide` may be empty (null).
// step() runs to the next pause (true) or the end (false); the TS generator, the same triangles in the same order.
struct DropDryWaterSteps {
  MeshBuilder& out;
  double y;
  std::function<double(double, double)> heightAt;
  std::function<std::optional<double>(double, double)> wallSide;
  double rise = WATER_DRY_RISE;
  std::vector<uint32_t> tris;
  double tint[4];
  double uvS;
  std::vector<uint32_t> stack;  // a, b, c, depth per entry
  size_t t = 0;
  long n = 0;
  DropDryWaterSteps(MeshBuilder& o, size_t i0, double y_, std::function<double(double, double)> h,
                    std::function<std::optional<double>(double, double)> w = nullptr)
      : out(o), y(y_), heightAt(std::move(h)), wallSide(std::move(w)) {
    const size_t from = std::min(i0, o.indices.size());
    tris.assign(o.indices.begin() + from, o.indices.end());
    o.indices.resize(from);
    for (int k = 0; k < 4; k++) tint[k] = k < (int)o.colors.size() ? o.colors[k] : 0;
    uvS = 2.4;
    const auto& P = out.positions;
    for (size_t v = 0; v < P.size() / 3; v++) if (std::fabs(P[3 * v]) > 1e-3) { uvS = P[3 * v] / (out.uvs[2 * v] == 0 ? 1 : out.uvs[2 * v]); break; }
  }
  std::function<double(double, double)> riseAt;   // (port) the rise by place
  // f < 0 wet, > 0 dry, near-linear across the shore so its zero can be found along an edge
  double f(double x, double z) {
    std::optional<double> w;
    if (wallSide) w = wallSide(x, z);
    const double h = heightAt(x, z);
    return w && h > y - WATER_BED_WET ? *w : h - y - (riseAt ? riseAt(x, z) : rise);
  }
  uint32_t vert(double x, double z) {
    const uint32_t v = (uint32_t)(out.positions.size() / 3);
    out.positions.insert(out.positions.end(), {x, y, z}); out.normals.insert(out.normals.end(), {0, 1, 0});
    out.uvs.push_back(x / uvS); out.uvs.push_back(z / uvS);
    out.colors.insert(out.colors.end(), {tint[0], tint[1], tint[2], tint[3]});
    return v;
  }
  std::array<double, 2> zero(double ax, double az, double fa, double bx, double bz) {
    double lo = 0, hi = 1;
    for (int k = 0; k < WATER_CLIP_ITERS; k++) { const double tt = (lo + hi) / 2, v = f(ax + (bx - ax) * tt, az + (bz - az) * tt); if ((v > 0) == (fa > 0)) lo = tt; else hi = tt; }
    const double tt = (lo + hi) / 2;
    return {ax + (bx - ax) * tt, az + (bz - az) * tt};
  }
  void clip(uint32_t a, uint32_t b, uint32_t c) {
    const uint32_t vs[3] = {a, b, c};
    double fs[3];
    for (int i = 0; i < 3; i++) fs[i] = f(out.positions[3 * vs[i]], out.positions[3 * vs[i] + 2]);
    if (fs[0] <= 0 && fs[1] <= 0 && fs[2] <= 0) { out.indices.insert(out.indices.end(), {a, b, c}); return; }
    if (fs[0] > 0 && fs[1] > 0 && fs[2] > 0) return;
    std::vector<uint32_t> poly;
    for (int i = 0; i < 3; i++) {
      const int j = (i + 1) % 3;
      const uint32_t p = vs[i], q = vs[j];
      if (fs[i] <= 0) poly.push_back(p);
      if ((fs[i] <= 0) != (fs[j] <= 0)) {
        const auto xz = zero(out.positions[3 * p], out.positions[3 * p + 2], fs[i], out.positions[3 * q], out.positions[3 * q + 2]);
        poly.push_back(vert(xz[0], xz[1]));
      }
    }
    for (size_t i = 1; i + 1 < poly.size(); i++) out.indices.insert(out.indices.end(), {poly[0], poly[i], poly[i + 1]});
  }
  void walk(uint32_t a, uint32_t b, uint32_t c, uint32_t depth) {
    const double ax = out.positions[3 * a], az = out.positions[3 * a + 2], bx = out.positions[3 * b], bz = out.positions[3 * b + 2],
                 cx = out.positions[3 * c], cz = out.positions[3 * c + 2];
    const double lng = jsMax(jsMax(jsHypot({bx - ax, bz - az}), jsHypot({cx - bx, cz - bz})), jsHypot({ax - cx, az - cz}));
    if (lng <= WATER_CLIP_EDGE || depth > 9) { clip(a, b, c); return; }
    bool wet = false, dry = false;
    const double nn = WATER_SAMPLES;
    for (double i = 0; i <= nn && !(wet && dry); i++) for (double j = 0; i + j <= nn; j++) {
      const double u = i / nn, v = j / nn, x = ax + (bx - ax) * u + (cx - ax) * v, z = az + (bz - az) * u + (cz - az) * v;
      if (f(x, z) > 0) dry = true; else wet = true;
      if (wet && dry) break;
    }
    if (!dry) { out.indices.insert(out.indices.end(), {a, b, c}); return; }
    if (!wet && lng <= 4 * WATER_CLIP_EDGE) return;
    const uint32_t ab = vert((ax + bx) / 2, (az + bz) / 2), bc = vert((bx + cx) / 2, (bz + cz) / 2), ca = vert((cx + ax) / 2, (cz + az) / 2);
    // (pushed last first, so they are walked first to last, as the recursion did)
    for (uint32_t e : {ab, bc, ca, depth + 1, ca, bc, c, depth + 1, ab, b, bc, depth + 1, a, ab, ca, depth + 1}) stack.push_back(e);
  }
  bool step() {
    for (;;) {
      if (stack.empty()) {
        if (t >= tris.size()) return false;
        stack.insert(stack.end(), {tris[t], tris[t + 1], tris[t + 2], 0});
        t += 3;
      }
      while (!stack.empty()) {
        const uint32_t depth = stack.back(); stack.pop_back();
        const uint32_t c = stack.back(); stack.pop_back();
        const uint32_t b = stack.back(); stack.pop_back();
        const uint32_t a = stack.back(); stack.pop_back();
        walk(a, b, c, depth);
        if (++n % WATER_CLIP_SLICE == 0) return true;
      }
    }
  }
};
inline void dropDryWater(MeshBuilder& out, size_t i0, double y, std::function<double(double, double)> heightAt,
                         std::function<std::optional<double>(double, double)> wallSide = nullptr, double rise = WATER_DRY_RISE, std::function<double(double, double)> riseAt = nullptr) {
  DropDryWaterSteps g(out, i0, y, std::move(heightAt), std::move(wallSide)); g.rise = rise; g.riseAt = std::move(riseAt);
  while (g.step()) {}
}

}  // namespace geo
