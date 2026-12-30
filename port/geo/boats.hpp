// boats.hpp — src/render/boats.ts: the boats moored along the river, as a per-tile layer (boatsLayer.build). Line-by-line port, TS names kept, tagged `// boats.ts:N`.
// The OSM boats (building=boat|houseboat|ship) each fitted to their footprint, the hand-placed boats (render/paris/hand-boats.json, traced off aerials), gangways and shore huts.
// The TS layer's Babylon tail (new Mesh, cartoonMaterial 'cartoonBoat', renderingGroupId 3) is the caller's: build() returns the MeshBuilder and counters.
// Not ported: plainPeniche (the no-library fallback; both regions have a library).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "moored.hpp"
#include "tile.hpp"

namespace geo {
namespace boats {
using boatkit::Builder;
using boatkit::Rnd;
using boatkit::rnd;

// ── tunables (boats.ts:34) ──
TUNE(double, HAND_BANK, 60); TUNE(double, BEAM_TRUST, 0.4); TUNE(double, PUSH_MAX, 12); TUNE(double, PUSH_STEP, 0.5);
inline const std::array<std::array<double, 2>, 7> HULL_SAMPLES = {{{0, 0}, {0.47, 0.5}, {0.47, -0.5}, {-0.47, 0.5}, {-0.47, -0.5}, {0, 0.5}, {0, -0.5}}};
TUNE(double, HUT_RISE0, 0.4); TUNE(double, HUT_RISE1, 4.8); TUNE(double, HUT_SETBACK, 1.6); TUNE(double, GANGWAY_MAX_RISE, 5.5); TUNE(double, HAND_WALL_CLEAR, 1.5);

/** a hand-placed boat in local metres: stern (a) to bow (b), its beam, its kind, its seed (boats.ts:50) */
struct LocalHandBoat { double ax = 0, az = 0, bx = 0, bz = 0, w = 0; std::string kind; double seed = 0; };

struct Classified { Builder build; std::string kind; bool hasKind = false; std::optional<double> seed; };
/** A region's moored boats (boats.ts:53 BoatLibrary) */
struct BoatLibrary {
  const std::map<std::string, Builder>* build = nullptr;
  const std::map<std::string, boatkit::Size>* sizes = nullptr;
  /** an OSM boat's builder and kind, or false to leave it out (it is a landmark) */
  std::function<bool(double len, double beam, double id, const std::string* name, Classified& out)> classify;
  std::map<std::string, double> huts;
};

/** What an unnamed OSM boat is, from its size (and its id, for the share of each) (boats.ts:~131) */
inline std::string kindOf(double len, double beam, double id) {
  const double r = rnd(id)();
  if (len > 75) return beam > 13 ? "venue" : "hotel";
  if (beam > 8.5) return len > 45 && r > 0.5 ? "venue" : "floatHome";
  if (len < 13) return r > 0.85 ? "police" : "cruiser";
  if (len < 28) return r < 0.55 ? "dutch" : r < 0.7 ? "cruiser" : "peniche";
  if (len < 46) return r < 0.8 ? "peniche" : "venue";
  return r < 0.6 ? "venue" : "tourBoat";
}

/** Paris: the péniches, bars and homes of render/paris/moored.ts, the famous boats by name (boats.ts:~142 PARIS_BOATS) */
inline BoatLibrary riverBoats() {
  BoatLibrary l;
  l.build = &boatkit::MOORED(); l.sizes = &boatkit::MOORED_SIZES;
  l.huts = {{"peniche", 0.55}, {"dutch", 0.45}, {"floatHome", 0.4}, {"venue", 0.25}, {"cruiser", 0.15}};
  l.classify = [](double len, double beam, double id, const std::string* name, Classified& out) {
    const int ni = boatkit::namedBoatIndex(name);
    const boatkit::Named* named = ni >= 0 ? &boatkit::NAMED_BOATS()[(size_t)ni] : nullptr;
    if (named && named->skip) return false;
    if (named && named->build) { out.build = named->build; out.hasKind = false; out.kind.clear(); out.seed = named->seed; return true; }
    const std::string kind = named && !named->kind.empty() ? named->kind : kindOf(len, beam, id);
    out.build = boatkit::MOORED().at(kind); out.kind = kind; out.hasKind = true; out.seed = named ? named->seed : std::nullopt;
    return true;
  };
  return l;
}
/** San Francisco: OSM's boats are Sausalito's houseboats and a few yachts (sf/moored.ts SF_BOATS) */
inline BoatLibrary bayBoats() {
  BoatLibrary l;
  l.build = &sfmoored::BAY_MOORED(); l.sizes = &sfmoored::BAY_SIZES;
  l.classify = [](double len, double beam, double id, const std::string*, Classified& out) {
    const std::string kind = sfmoored::bayKindName(sfmoored::bayKindOf(len, beam, id));
    out.build = sfmoored::BAY_MOORED().at(kind); out.kind = kind; out.hasKind = true; out.seed = std::nullopt;
    return true;
  };
  return l;
}

/** boats.ts:63 point in a flat ring */
inline bool inside(const std::vector<double>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  }
  return o;
}

struct Fit { double cx, cz, len, beam, angle; };
/** The footprint's long axis, centre, length and beam (boats.ts:73) */
inline Fit fit(const std::vector<double>& ring) {
  double cx = 0, cz = 0;
  const double n = (double)ring.size() / 2;
  for (size_t i = 0; i < ring.size(); i += 2) { cx += ring[i]; cz += ring[i + 1]; }
  cx /= n; cz /= n;
  struct Best { double len = 0, beam = 0, angle = 0, area = INFINITY, ox = 0, oz = 0; } best;
  for (double a = 0; a < M_PI; a += M_PI / 90) {
    const double ux = jsSin(a), uz = jsCos(a);
    double u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
    for (size_t i = 0; i < ring.size(); i += 2) {
      const double dx = ring[i] - cx, dz = ring[i + 1] - cz;
      const double u = dx * ux + dz * uz, v = dx * uz - dz * ux;
      u0 = jsMin(u0, u); u1 = jsMax(u1, u); v0 = jsMin(v0, v); v1 = jsMax(v1, v);
    }
    const double area = (u1 - u0) * (v1 - v0);
    if (area < best.area) best = {u1 - u0, v1 - v0, a, area, (u0 + u1) / 2, (v0 + v1) / 2};
  }
  const double ux = jsSin(best.angle), uz = jsCos(best.angle);
  const double ccx = cx + best.ox * ux + best.oz * uz, ccz = cz + best.ox * uz - best.oz * ux;
  if (best.beam > best.len) return {ccx, ccz, best.beam, best.len, best.angle + M_PI / 2};
  return {ccx, ccz, best.len, best.beam, best.angle};
}

/** Copy a boat built in its own frame into the tile's builder: rotated by angle about y (local +z -> (sin, cos)), lifted to y (boats.ts:~170 place) */
inline void place(MeshBuilder& out, MeshBuilder& part, double cx, double y, double cz, double angle) {
  boatkit::marineFinish(part);
  const double c = jsCos(angle), s = jsSin(angle);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double x = part.positions[i], z = part.positions[i + 2];
    out.positions.push_back(cx + x * c + z * s); out.positions.push_back(y + part.positions[i + 1]); out.positions.push_back(cz - x * s + z * c);
    const double nx = part.normals[i], nz = part.normals[i + 2];
    out.normals.push_back(nx * c + nz * s); out.normals.push_back(part.normals[i + 1]); out.normals.push_back(-nx * s + nz * c);
  }
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t idx : part.indices) out.indices.push_back(base + idx);
}

struct Edge { double ax, az, bx, bz, level; };
struct Bank { double px, pz, tx, tz, nx, nz, level, d; };

/** an edge along a tile's border is where the water was cut, not a bank (boats.ts:~187) */
inline bool onGrid(double a, double b, double TILE) { return std::fabs(a - jsRound(a / TILE) * TILE) < 0.05 && std::fabs(b - jsRound(b / TILE) * TILE) < 0.05; }
inline std::vector<Edge> banksOf(const std::vector<const TileArea*>& water, double TILE) {
  std::vector<Edge> out;
  for (const TileArea* w : water) {
    std::vector<const std::vector<double>*> rings{&w->ring};
    for (const auto& h : w->holes) rings.push_back(&h);
    for (const auto* rp : rings) {
      const std::vector<double>& r = *rp;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
        const double ax = r[j], az = r[j + 1], bx = r[i], bz = r[i + 1];
        if ((ax == bx && onGrid(ax, bx, TILE)) || (az == bz && onGrid(az, bz, TILE)) || (onGrid(ax, bx, TILE) && std::fabs(ax - bx) < 0.05) || (onGrid(az, bz, TILE) && std::fabs(az - bz) < 0.05)) continue;
        out.push_back({ax, az, bx, bz, *w->level});
      }
    }
  }
  return out;
}

struct Rect { double x0, z0, x1, z1; };
/** what boatsLayer.build reads (the tile `near` of the TS) */
struct LayerIn {
  Rect rect{0, 0, 200, 200};
  double TILE = 200;
  std::vector<const PackedBoat*> boats;        // near.tile.boats
  std::vector<const PackedBoat*> aroundBoats;  // near.around.boats
  std::vector<const TileArea*> water;          // near.around.areas: kind water with a level
  std::vector<const PackedLandmark*> landmarks;
  std::vector<const PackedBuilding*> buildings;
  std::function<std::optional<double>(double, double)> ground;  // terrain.heightAt (empty: no terrain)
  /** (the port's own boats, boat_fleet.hpp) takes a boat of this kind off the mesh and answers how high its deck is; empty: all are laid here, as in the TypeScript */
  struct Berth { std::string kind; double L, B, x, level, z, angle, seed; bool quay; double qx, qz, rise; };   // qx, qz: from the boat to the bank
  std::function<std::optional<double>(const Berth&)> take;
  std::function<bool(double, double)> wallLandSide;             // terrain.walls.side(x, z, step) === 1 (empty: no walls)
};
struct Result {
  MeshBuilder mesh;
  int osm = 0, hand = 0, gangways = 0, huts = 0;
  double minHutRise = 1e9, maxGangRise = -1e9;
};

inline bool wetIn(const std::vector<const TileArea*>& water, double x, double z) {
  for (const TileArea* w : water) {
    if (!inside(w->ring, x, z)) continue;
    bool inHole = false;
    for (const auto& h : w->holes) if (inside(h, x, z)) { inHole = true; break; }
    if (!inHole) return true;
  }
  return false;
}

/** boatsLayer(...).build (boats.ts:~207): the tile's boats as one mesh; empty (no triangles) when there are none to draw */
inline Result build(const BoatLibrary* lib, const std::vector<LocalHandBoat>& hand, const LayerIn& in) {
  Result res;
  MeshBuilder& out = res.mesh;
  std::vector<const LocalHandBoat*> myHand;
  if (lib) for (const LocalHandBoat& h : hand) { const double x = (h.ax + h.bx) / 2, z = (h.az + h.bz) / 2; if (x >= in.rect.x0 && x < in.rect.x1 && z >= in.rect.z0 && z < in.rect.z1) myHand.push_back(&h); }
  if (in.boats.empty() && myHand.empty()) return res;
  const auto& water = in.water;
  if (water.empty()) return res;
  auto wet = [&](double x, double z) { return wetIn(water, x, z); };
  std::optional<std::vector<Edge>> edges;
  auto bankNear = [&](double x, double z, double max) -> std::optional<Bank> {
    if (!edges) edges = banksOf(water, in.TILE);
    std::optional<Bank> best;
    for (const Edge& e : *edges) {
      const double dx = e.bx - e.ax, dz = e.bz - e.az;
      const double L2 = dx * dx + dz * dz;
      if (L2 < 1e-6) continue;
      const double t = jsMax(0, jsMin(1, ((x - e.ax) * dx + (z - e.az) * dz) / L2));
      const double px = e.ax + dx * t, pz = e.az + dz * t;
      const double d = jsHypot({x - px, z - pz});
      if (d > max || (best && d >= best->d)) continue;
      const double L = std::sqrt(L2);
      Bank c{px, pz, dx / L, dz / L, -dz / L, dx / L, e.level, d};
      if (!wet(px + c.nx * 1.5, pz + c.nz * 1.5)) { c.nx = -c.nx; c.nz = -c.nz; }  // the normal points INTO the water
      best = c;
    }
    return best;
  };
  auto ground = [&](double x, double z) -> std::optional<double> { return in.ground ? in.ground(x, z) : std::nullopt; };

  /** the gangway and maybe the hut, from a boat's bank side to the quay (boats.ts:~235) */
  auto ashore = [&](const Bank& bank, double cx, double cz, double B, double L, double deck, double level, const std::string* kind, double seed) {
    Rnd r = rnd(seed * 13 + 5);
    const double along = (cx - bank.px) * bank.tx + (cz - bank.pz) * bank.tz;
    const double ox = (r() - 0.5) * L * 0.4;
    const double bx = bank.px + bank.tx * (along + ox), bz = bank.pz + bank.tz * (along + ox);
    const double qx = bx - bank.nx * 0.8, qz = bz - bank.nz * 0.8;
    const std::optional<double> g = ground(qx, qz);
    if (!g || wet(qx, qz)) return;
    const double rise = *g - level;
    const double side = (cx - bx) * bank.nx + (cz - bz) * bank.nz - B / 2;
    if (rise - deck < GANGWAY_MAX_RISE && side < 4) {
      const size_t u0 = out.uvs.size();
      boatkit::gangway(out, {bx + bank.nx * (side + 0.2), level + deck, bz + bank.nz * (side + 0.2)}, {qx, *g, qz});
      for (size_t i = u0 + 1; i < out.uvs.size(); i += 2) out.uvs[i] = 9;  // well above any waterline for the MARINE look: no grime band
      res.gangways++; res.maxGangRise = std::max(res.maxGangRise, rise - deck);
    }
    double hutChance = 0;
    if (kind && lib) { auto it = lib->huts.find(*kind); if (it != lib->huts.end()) hutChance = it->second; }
    if (!kind || r() > hutChance || rise < HUT_RISE0 || rise > HUT_RISE1) return;
    const double d = boatkit::HUT.d[1];
    const double sg1 = r() > 0.5 ? 3 : -3;
    const double hx = bx - bank.nx * (HUT_SETBACK + d / 2) + bank.tx * sg1;
    const double sg2 = r() > 0.5 ? 3 : -3;
    const double hz = bz - bank.nz * (HUT_SETBACK + d / 2) + bank.tz * sg2;
    const std::optional<double> hg = ground(hx, hz);
    if (!hg || wet(hx, hz) || std::fabs(*hg - *g) > 0.8) return;
    for (const PackedBuilding* b : in.buildings) if (std::fabs(b->ring[0] - hx) < 80 && std::fabs(b->ring[1] - hz) < 80 && inside(b->ring, hx, hz)) return;
    MeshBuilder part;
    boatkit::shoreHut(part, seed);
    place(out, part, hx, *hg, hz, jsAtan2(-bank.nz, bank.nx));
    res.huts++; res.minHutRise = std::min(res.minHutRise, rise);
  };

  auto taken = [&](const std::string& kind, const std::optional<Bank>& bank, double L, double B, double cx, double level, double cz, double angle, double seed) -> std::optional<double> {
    if (!in.take || kind.empty()) return std::nullopt;
    LayerIn::Berth q{kind, L, B, cx, level, cz, angle, seed, false, 0, 0, 0};
    if (bank) { q.quay = true; q.qx = bank->px - cx; q.qz = bank->pz - cz; const std::optional<double> g = ground(bank->px - bank->nx * 0.8, bank->pz - bank->nz * 0.8); q.rise = g ? *g - level : -99; }
    return in.take(q);
  };

  // ── the OSM boats ──
  for (const PackedBoat* b : in.boats) {
    const Fit f = fit(b->ring);
    bool landmark = false;
    if (lib) for (const PackedLandmark* lm : in.landmarks) if (std::fabs(lm->x - f.cx) < 60 && std::fabs(lm->z - f.cz) < 60 && inside(b->ring, lm->x, lm->z)) { landmark = true; break; }
    if (landmark) continue;
    const std::optional<Bank> bank = bankNear(f.cx, f.cz, 60);
    const TileArea* w = nullptr;
    for (const TileArea* a : water) if (inside(a->ring, f.cx, f.cz)) { w = a; break; }
    std::optional<double> level = w ? w->level : (bank ? std::optional<double>(bank->level) : std::nullopt);
    if (!level) continue;
    MeshBuilder part;
    double deck = 1.1;
    std::string kind; bool hasKind = false;
    const double bid = b->id.n;
    if (!lib) continue;  // (plainPeniche not ported: both regions have a library)
    const std::string* nm = b->name.type == Json::Str ? &b->name.s : nullptr;
    Classified c;
    if (!lib->classify(f.len, f.beam, bid, nm, c)) continue;
    kind = c.kind; hasKind = c.hasKind;
    deck = c.build(part, jsMax(6, jsMin(f.len, 140)), jsMax(2.5, jsMin(f.beam, 24)), c.seed ? *c.seed : bid);
    if (const auto own = taken(kind, bank, f.len, f.beam, f.cx, *level, f.cz, f.angle, bid)) deck = *own; else
    place(out, part, f.cx, *level + 0.05, f.cz, f.angle);
    res.osm++;
    if (bank && bank->d < 25) ashore(*bank, f.cx, f.cz, f.beam, f.len, deck, *level, hasKind ? &kind : nullptr, bid);
  }

  // ── the hand-placed boats ──
  for (const LocalHandBoat* hp : myHand) {
    const LocalHandBoat& h = *hp;
    const double cx0 = (h.ax + h.bx) / 2, cz0 = (h.az + h.bz) / 2;
    const double L0 = jsHypot({h.bx - h.ax, h.bz - h.az});
    if (L0 < 3) continue;
    const double ux = (h.bx - h.ax) / L0, uz = (h.bz - h.az) / L0;
    bool osmHere = false;
    for (const PackedBoat* ob : in.aroundBoats) if (std::fabs(ob->ring[0] - cx0) < 150 && std::fabs(ob->ring[1] - cz0) < 150 && inside(ob->ring, cx0, cz0)) { osmHere = true; break; }
    if (osmHere) continue;
    bool lmHere = false;
    for (const PackedLandmark* lm : in.landmarks) if (std::fabs((lm->x - cx0) * ux + (lm->z - cz0) * uz) < L0 / 2 && std::fabs((lm->x - cx0) * uz - (lm->z - cz0) * ux) < h.w / 2 + 2) { lmHere = true; break; }
    if (lmHere) continue;
    if (!wet(cx0, cz0)) continue;
    const std::optional<Bank> bank = bankNear(cx0, cz0, HAND_BANK);
    // (a hand-placed boat may be of any kind there is: the city's own set first, then the river's)
    auto make = lib->build->find(h.kind); const bool own = make != lib->build->end();
    if (!own && (make = boatkit::MOORED().find(h.kind)) == boatkit::MOORED().end()) continue;
    const auto& sizes = own ? *lib->sizes : boatkit::MOORED_SIZES;
    const auto sz = sizes.find(h.kind);
    const bool hasSize = sz != sizes.end();
    const double B = hasSize && std::fabs(h.w / sz->second.B - 1) > BEAM_TRUST ? sz->second.B : h.w;
    auto clear = [&](double x, double z) { return !in.wallLandSide || !in.wallLandSide(x, z); };
    auto afloat = [&](double x, double z) {
      for (const auto& s : HULL_SAMPLES) {
        const double u = s[0], v = s[1];
        const double px = x + ux * u * L0 + uz * v * B, pz = z + uz * u * L0 - ux * v * B;
        if (!wet(px, pz)) return false;
        const double m = v == 0 ? 0 : jsSign(v) * HAND_WALL_CLEAR;
        if (!clear(px + uz * m, pz - ux * m)) return false;
      }
      return true;
    };
    double cx = cx0, cz = cz0;
    if (bank && !afloat(cx, cz)) {
      for (double d = PUSH_STEP; d <= PUSH_MAX; d += PUSH_STEP) {
        if (afloat(cx0 + bank->nx * d, cz0 + bank->nz * d)) { cx = cx0 + bank->nx * d; cz = cz0 + bank->nz * d; break; }
      }
    }
    const TileArea* w = nullptr;
    for (const TileArea* a : water) if (inside(a->ring, cx, cz)) { w = a; break; }
    std::optional<double> level = w ? w->level : (bank ? std::optional<double>(bank->level) : std::nullopt);
    if (!level) continue;
    const double L = jsMax(6, jsMin(L0, 140));
    MeshBuilder part;
    double deck = make->second(part, L, jsMax(2.2, jsMin(B, 24)), h.seed);
    if (const auto own = taken(h.kind, bank, L, B, cx, *level, cz, jsAtan2(ux, uz), h.seed)) deck = *own; else
    place(out, part, cx, *level + 0.05, cz, jsAtan2(ux, uz));
    res.hand++;
    if (bank && bank->d < 25) ashore(*bank, cx, cz, B, L, deck, *level, &h.kind, h.seed);
  }
  return res;
}

/** tiles.ts:356 nearOf over the loaded tiles (a tile that is not loaded is just absent), reduced to what the boats layer reads; the pointers stay valid while the tiles do */
inline LayerIn assemble(const std::function<const TileData*(const std::string&)>& tileAt, int tx, int tz, double TILE) {
  LayerIn in; in.TILE = TILE;
  in.rect = {tx * TILE, tz * TILE, (tx + 1) * TILE, (tz + 1) * TILE};
  const TileData* own = tileAt(jsNumberToString(tx) + "," + jsNumberToString(tz));
  if (own) for (const PackedBoat& b : own->boats) in.boats.push_back(&b);
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const TileData* t = tileAt(jsNumberToString(tx + dx) + "," + jsNumberToString(tz + dz));
    if (!t) continue;
    for (const TileArea& a : t->areas) if (a.kind == "water" && a.level) in.water.push_back(&a);
    for (const PackedLandmark& l : t->landmarks) in.landmarks.push_back(&l);
    for (const PackedBuilding& b : t->buildings) in.buildings.push_back(&b);
    for (const PackedBoat& b : t->boats) in.aroundBoats.push_back(&b);
  }
  return in;
}

}  // namespace boats
}  // namespace geo
