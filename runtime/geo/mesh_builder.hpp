// geo::MeshBuilder — src/render/buildings.ts MeshBuilder (geometry streams only) and its caps:
// capPolygon, capPolygonWithHoles, subdivideLastTriangles, pushUpward. Line-by-line port; doubles throughout,
// as JS numbers are (narrowed to float only at upload, as toVertexData does). docs/archive/NATIVE-PORT-PLAN.md workstream A.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "earcut.hpp"
#include "jsnum.hpp"

namespace geo {

struct P2 { double x, z; };
using Ring = std::vector<P2>;
using V3 = std::array<double, 3>;
using V2 = std::array<double, 2>;

constexpr double WALL_PAGE_METRES = 2.4;

/** buildings.ts MeshBuilder.clocks entry: a dial's centre, its outward normal (x, z), its radius and its hands' colour (render/clocks.ts raises hands over it) */
struct ClockReq { double x = 0, y = 0, z = 0, nx = 0, nz = 0, r = 0; bool hasHands = false; std::array<double, 3> hands{0.08, 0.08, 0.08}; };

/** buildings.ts:98 MeshBuilder.decks entry: a raised deck the model plants (render/plants.ts), in its own frame; the optional fields as the TS leaves them undefined */
struct DeckReq {
  std::vector<P2> ring; double y = 0;
  bool hasKeepOff = false, hasTrees = false, hasShrubs = false, hasSpacing = false, hasForm = false;
  double keepOff = 0, spacing = 0; bool trees = true, shrubs = true;
  std::string form; double formH[2] = {0, 0};  // `form`: { form: TreeForm, h: [lo, hi] }
};
namespace water {
using V3w = std::array<double, 3>;
struct XZp { double x, z, dy = 0; };   // dy PORT-ONLY: this corner above the pool's y (a landmark draped over sloping ground)

struct Feature {  // water.ts:41 WaterFeature
  enum Kind { Jet, Sheet, Pool, Splash } kind = Jet;
  V3w at{}, v{};                 // jet: nozzle, velocity (m/s)
  double width = 0.08, spread = 0.25;  // jet (water.ts:210 defaults)
  bool hasLand = false; double land = 0;
  V3w a{}, b{};                  // sheet: the lip a -> b
  double out = 0.6, drop = 0;    // sheet (out defaults 0.6)
  std::vector<XZp> ring; double y = 0; V3w colour{0.18, 0.34, 0.38};  // pool
  double r = 0;                  // splash radius (at = centre)
};
// Constructors for the four WaterFeature literals a builder pushes (omitted optionals take water.ts's defaults, which is all the consumer reads)
inline Feature jetF(V3w at, V3w v, double width = 0.08, double spread = 0.25, bool hasLand = false, double land = 0) {
  Feature f; f.kind = Feature::Jet; f.at = at; f.v = v; f.width = width; f.spread = spread; f.hasLand = hasLand; f.land = land; return f;
}
inline Feature sheetF(V3w a, V3w b, double out, double drop) { Feature f; f.kind = Feature::Sheet; f.a = a; f.b = b; f.out = out; f.drop = drop; return f; }
inline Feature poolF(const std::vector<P2>& ring, double y) {
  Feature f; f.kind = Feature::Pool; f.y = y; for (const P2& p : ring) f.ring.push_back({p.x, p.z}); return f;
}
inline Feature poolF(const std::vector<P2>& ring, double y, V3w colour) { Feature f = poolF(ring, y); f.colour = colour; return f; }
inline Feature splashF(V3w at, double r) { Feature f; f.kind = Feature::Splash; f.at = at; f.r = r; return f; }
// Raises every feature from index w0 by `lift` (a pool's y; a jet's or splash's at.y; a sheet's two lip ends), as the builders do when a fountain stands on higher ground. `land` stays put (the TS leaves it).
inline void liftFrom(std::vector<Feature>& fs, size_t w0, double lift) {
  for (size_t i = w0; i < fs.size(); i++) {
    Feature& f = fs[i];
    if (f.kind == Feature::Pool) f.y += lift;
    else if (f.kind == Feature::Sheet) { f.a[1] += lift; f.b[1] += lift; }
    else f.at[1] += lift;
  }
}
}  // namespace water
/** landmarks/signage.ts SignSpec: what one sign asks for (the fields a builder sets; absent optionals stay empty / nullopt, as the TS leaves them undefined). Colours are V3 (models.hpp Rgb) */
struct SignSpec {
  std::string type, text, face, lit, weight, model;  // type 'flat' | 'extruded'; lit 'none' | 'front' | 'back' | 'self'; weight 'normal' | 'bold'; empty = absent
  double h = 0;
  std::optional<V3> colour, panel, halo;
  std::optional<double> standoff, w, tracking;
  std::optional<bool> italic, vertical, twoSided;
  bool hasRing = false; std::optional<std::string> ringBelow;  // ring?: { below?: string }
};
/** landmarks/signage.ts PlacedSign (buildings.ts:65 MeshBuilder.signs entry): the spec and its place in the model's local frame; `heading` is the way it FACES, 0 being +z. Not geometry */
struct PlacedSign { SignSpec spec; double x = 0, y = 0, z = 0, heading = 0; };
/** buildings.ts:109 plants entry: a library plant the landmark places itself, in its own frame (render/plants.ts addPlants); `dy` undefined unless a bed sits off the raw slope */
struct PlantReq { double x = 0, z = 0; std::string species; double h = 0, spin = 0; bool hasDy = false; double dy = 0; };
/** (port) a shop window of a landmark: the pane a -> b along the wall at the foot y, h high, facing (nx, nz); `kind`: the room behind it (shop_rooms.hpp). Drawn by ground_port.h with the shops' own glass */
struct ShopPane { double ax = 0, az = 0, bx = 0, bz = 0, y = 0, h = 0, nx = 0, nz = 0, foot = 0, top = 0; std::string kind; double seed = 0; std::string name; };   // name: the shop's (and what it says it sells); it decides the room, else kind
struct Rotor;  // buildings.ts:80 a turning part (render/rotors.ts); defined after MeshBuilder, which it holds

struct MeshBuilder {
  std::vector<double> positions, normals, uvs, colors;
  std::vector<ClockReq> clocks;  // parts.ts clockFace's hands request (render/clocks.ts); not geometry, not merged by append
  std::vector<Rotor> rotors;  // buildings.ts:80 the parts that TURN (render/rotors.ts): each its own builder about its hub; not geometry
  std::vector<std::vector<P2>> grounds;  // buildings.ts:97 ground paved at street level (render/city.ts paveGround), the model's frame; not geometry
  std::vector<DeckReq> decks;  // buildings.ts:98 raised decks the city plants (render/plants.ts); not geometry
  std::vector<water::Feature> water;  // buildings.ts:82 moving water (render/water.ts), the model's frame; not geometry
  std::vector<PlacedSign> signs;  // buildings.ts:65 the signs the model asked for (landmarks/signage.ts sign()), in the model's local frame; not geometry
  std::vector<ShopPane> shopPanes;  // (port) not geometry
  std::vector<PlantReq> plants;  // buildings.ts:109 single library plants the landmark places (render/plants.ts addPlants); not geometry
  /** the weathering channel (buildings.ts:99 uvs2): per vertex the building's foot and seed; written by buildBuilding, padded with NO_FOOT */
  std::vector<double> uvs2;
  std::vector<uint32_t> closed;  // (port) corners of panes too near a building's corner to show a room: the wall round the corner shows its own (buildings.hpp cornerPanes)
  std::vector<uint32_t> panes;   // (port) the first corner of every atlas quad: each gets a number of its own (buildings.hpp WINDOW_CODE)
  std::vector<std::array<uint32_t, 2>> rooms;   // (port) ... and of the panes with a room behind them: first corner, slot (room_slots.hpp)
  std::vector<uint32_t> indices;

  size_t vertexCount() const { return positions.size() / 3; }

  // One quad, wound so its face points along n. uv is the four corners, bl, br, tr, tl.
  void quad(const std::array<V3, 4>& p, const V3& n, const std::array<V2, 4>& uv, const V3& tint, double kind) {
    const uint32_t base = (uint32_t)vertexCount(); if (kind > 0.5 && kind < 1.5) panes.push_back(base);
    for (int i = 0; i < 4; i++) {
      positions.insert(positions.end(), {p[i][0], p[i][1], p[i][2]});
      normals.insert(normals.end(), {n[0], n[1], n[2]});
      uvs.insert(uvs.end(), {uv[i][0], uv[i][1]});
      colors.insert(colors.end(), {tint[0], tint[1], tint[2], kind});
    }
    const double ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
    const double bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2];
    const double facing = (ay * bz - az * by) * n[0] + (az * bx - ax * bz) * n[1] + (ax * by - ay * bx) * n[2];
    if (facing > 0) indices.insert(indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
    else indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  }

  void capVertex(double x, double y, double z, double uvScale, const V3& tint, double kind) {
    positions.insert(positions.end(), {x, y, z});
    normals.insert(normals.end(), {0, 1, 0});
    uvs.insert(uvs.end(), {x / uvScale, z / uvScale});
    colors.insert(colors.end(), {tint[0], tint[1], tint[2], kind});
  }
};

/** buildings.ts:80 { x, y, z, nx, ny?, nz, mb, rpm }: drawn about its hub at the origin, placed at (x, y, z), spun about (nx, ny, nz) at rpm turns a minute */
struct Rotor { double x = 0, y = 0, z = 0, nx = 0, ny = 0, nz = 0; std::shared_ptr<MeshBuilder> mb = std::make_shared<MeshBuilder>(); double rpm = 0; };

// Each triangle wound to face UP, from its own corners (the y of (b − a) × (c − a); negative is drawn).
inline void pushUpward(MeshBuilder& out, uint32_t base, const std::vector<uint32_t>& tris, const std::vector<P2>& pts) {
  for (size_t i = 0; i + 2 < tris.size(); i += 3) {
    const P2 &a = pts[tris[i]], &b = pts[tris[i + 1]], &c = pts[tris[i + 2]];
    const double ny = (b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z);
    if (ny <= 0) out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 1], base + tris[i + 2]});
    else out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 2], base + tris[i + 1]});
  }
}

// Longest-edge bisection of every triangle from indexStart on (subdivideLastTrianglesSteps, run to the end).
inline void subdivideLastTriangles(MeshBuilder& out, size_t indexStart, double y, const V3& tint, double kind,
                                   double uvScale, double maxEdge) {
  std::vector<uint32_t> old(out.indices.begin() + indexStart, out.indices.end());
  out.indices.resize(indexStart);
  auto get = [&](uint32_t i) { return P2{out.positions[i * 3], out.positions[i * 3 + 2]}; };
  struct T { P2 a, b, c; int depth; };
  std::vector<T> stack;
  for (size_t i = 0; i + 2 < old.size(); i += 3) {
    stack.push_back({get(old[i]), get(old[i + 1]), get(old[i + 2]), 0});
    while (!stack.empty()) {
      const T t = stack.back();
      stack.pop_back();
      const P2 &a = t.a, &b = t.b, &c = t.c;
      const double dAB = jsHypot({a.x - b.x, a.z - b.z});
      const double dBC = jsHypot({b.x - c.x, b.z - c.z});
      const double dCA = jsHypot({c.x - a.x, c.z - a.z});
      const double m = std::max({dAB, dBC, dCA});
      if (m <= maxEdge || t.depth > 12) {
        const uint32_t nbase = (uint32_t)out.vertexCount();
        for (const P2* p : {&a, &b, &c}) out.capVertex(p->x, y, p->z, uvScale, tint, kind);
        out.indices.insert(out.indices.end(), {nbase, nbase + 1, nbase + 2});
        continue;
      }
      if (m == dAB) {
        const P2 mid{(a.x + b.x) / 2, (a.z + b.z) / 2};
        stack.push_back({mid, b, c, t.depth + 1});
        stack.push_back({a, mid, c, t.depth + 1});
      } else if (m == dBC) {
        const P2 mid{(b.x + c.x) / 2, (b.z + c.z) / 2};
        stack.push_back({mid, c, a, t.depth + 1});
        stack.push_back({b, mid, a, t.depth + 1});
      } else {
        const P2 mid{(c.x + a.x) / 2, (c.z + a.z) / 2};
        stack.push_back({mid, a, b, t.depth + 1});
        stack.push_back({c, mid, b, t.depth + 1});
      }
    }
  }
}

inline void capPolygonWithHoles(MeshBuilder& out, const std::vector<Ring>& rings, double y, const V3& tint, double kind,
                                double uvScale = WALL_PAGE_METRES, double maxEdge = 0) {
  if (rings.empty() || rings[0].size() < 3) return;
  std::vector<double> flat;
  std::vector<uint32_t> holes;
  std::vector<P2> all;
  for (size_t r = 0; r < rings.size(); r++) {
    if (r > 0) holes.push_back((uint32_t)all.size());
    for (const P2& p : rings[r]) { flat.push_back(p.x); flat.push_back(p.z); all.push_back(p); }
  }
  const auto tris = earcut(flat, holes);
  const uint32_t base = (uint32_t)out.vertexCount();
  for (const P2& p : all) out.capVertex(p.x, y, p.z, uvScale, tint, kind);
  const size_t indexStart = out.indices.size();
  pushUpward(out, base, tris, all);
  if (maxEdge > 0) subdivideLastTriangles(out, indexStart, y, tint, kind, uvScale, maxEdge);
}

inline void capPolygon(MeshBuilder& out, const Ring& ring, double y, const V3& tint, double kind,
                       double uvScale = WALL_PAGE_METRES) {
  if (ring.size() < 3) return;
  std::vector<double> flat;
  for (const P2& p : ring) { flat.push_back(p.x); flat.push_back(p.z); }
  const auto tris = earcut(flat, {});
  const uint32_t base = (uint32_t)out.vertexCount();
  for (const P2& p : ring) out.capVertex(p.x, y, p.z, uvScale, tint, kind);
  pushUpward(out, base, tris, ring);
}

}  // namespace geo
