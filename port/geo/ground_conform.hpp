// ground_conform.hpp — the drawn ground follows the ground everything stands on. Terrain::heightAt has creases (a street's level against the raw ground beside it, the elevation posts' own cells) and the
// meshes draped on it only touch it at their corners: a base triangle 4 to 8 m long stood up to 1 m over the road at the crests and dips of San Francisco's crossings (tests/hills_check.cpp), and buried wheels, feet
// and paint, while road, pavement and paint, each cut its own way, lay apart like loose sheets. Here every draped layer is cut finer only where its straight edges leave heightAt; each keeps its own small offset.
// An edge is judged by its two ends alone, so neighbouring triangles cut it alike and no crack opens. Port only (the TypeScript drew the layers in groups, each over the last, and never saw it).
#pragma once
#include <array>
#include <cmath>
#include <unordered_map>
#include "tune.hpp"
#include "city_roads.hpp"
#include "ground_thin.hpp"
#include "bore_cut.hpp"
#include "wall_cut.hpp"
#include "quay_fill.hpp"
#include "backing.hpp"
#include "layer_cover.hpp"
#include "surfaces/hole_cut.hpp"

namespace geo {
namespace conform {
TUNE(bool, ON, true);
TUNE(double, NEAR, 0.05);    // metres a layer may leave the ground beside and on a street
TUNE(double, WIDE, 0.2);     // the same away from streets
TUNE(double, PAVED, 0.05);    // and the pavement, whose layer is wide and lies .17 over it
TUNE(double, LEAST, 1.5);     // no edge shorter than this is cut (the crease of an embankment would be cut for ever)
TUNE(int, PASSES, 5);
TUNE(double, STEEP, 1.6);     // an edge steeper than this is a bank's or a wall's face (refine_walls.hpp made it): left alone
TUNE(double, SINK, 0.12);     // the bare ground under a carriageway lies this much lower: it is never seen there, so it need not be cut to follow the road
TUNE(double, SINK_GARDEN, 0.3);   // and under a formal garden, whose flats may dip by NEAR twice (here and in ground_thin.hpp)
TUNE(bool, LEVEL_PARKS, true);
TUNE(double, TRAIL_OVER, 0.18);  // m a park path lies over the ground it is walked on
TUNE(bool, LEVEL_BOTH, true);     // also down where the ground is cut lower than the raw one, and up under a carriageway, SINK short of it (a square's paving where no road is drawn over it)
TUNE(bool, UNDER_LAYERS, true);   // the bare ground is lowered under lawns, paving and corridors too (layer_cover.hpp)
TUNE(double, SINK_LAYER, 0.2);     // by this much
TUNE(double, AREA, 0.12);          // and those layers may leave the ground by this away from streets
TUNE(double, OFF_MOST, 1.0);  // a corner this far off the ground is not lying on it (a deck, a lid)

inline bool lies(const TileMesh& m) {
  if (m.mat == "facade:brutalist:pavement" || m.mat == "facade:brutalist:ground") return true;
  if (m.name.rfind("markings:", 0) == 0) return true;
  return m.mat.rfind("road:", 0) == 0 && m.name.rfind("flatroad:", 0) != 0 && m.name.rfind("lid", 0) != 0;
}

inline double nearOf(const TileMesh& m) { return m.mat.find(":layer:corridor") != std::string::npos ? PAVED : NEAR; }
struct Counts { size_t before = 0, after = 0; };
// under a formal garden's gravel and lawns (garden_tiles.hpp) the bare ground is hidden as it is under a road: the same closeness and SINK, or its grass comes through the gravel in shards (Luxembourg, Tuileries)
inline bool inGarden(City& c, double x, double z) {
  GardenTiles* g = c.gardenTiles(); if (!g) return false; struct Near { const City* c = nullptr; double tx = 0, tz = 0; std::vector<std::pair<std::array<double, 4>, Ring>> rings; }; static thread_local Near N; const double tx = std::floor(x / c.TILE), tz = std::floor(z / c.TILE);
  if (N.c != &c || N.tx != tx || N.tz != tz) { N.c = &c; N.tx = tx; N.tz = tz; N.rings.clear(); for (GardenFlat& f : g->flatsIn(tx, tz)) { std::array<double, 4> b{INFINITY, INFINITY, -INFINITY, -INFINITY}; for (const auto& q : f.ring) b = {std::min(b[0], q.x), std::min(b[1], q.z), std::max(b[2], q.x), std::max(b[3], q.z)}; N.rings.push_back({b, std::move(f.ring)}); } }
  for (const auto& [b, q] : N.rings) { if (x < b[0] || z < b[1] || x > b[2] || z > b[3]) continue; bool in = false; for (size_t i = 0, j = q.size() - 1; i < q.size(); j = i++) if ((q[i].z > z) != (q[j].z > z) && x < (q[j].x - q[i].x) * (z - q[i].z) / (q[j].z - q[i].z) + q[i].x) in = !in; if (in) return true; }
  return false;
}
inline bool bare(const TileMesh& m) { return m.mat.rfind("road:", 0) == 0 && m.mat.find(":layer:") == std::string::npos && m.name.rfind("markings:", 0) != 0; }   // the tile's own ground, under everything
inline Counts mesh(MeshBuilder& b, City& c, double near = NEAR, bool base = false) {
  Counts n{b.indices.size() / 3, 0}; Terrain& t = *c.terrain; std::vector<double> off; const auto offsets = [&](size_t from) { off.resize(b.positions.size() / 3); for (size_t i = from; i < off.size(); i++) off[i] = b.positions[i * 3 + 1] - t.heightAt(b.positions[i * 3], b.positions[i * 3 + 2]); };
  const auto under = [&](double x, double z) { return base && (c.grade.deckAt(x, z).has_value() || inGarden(c, x, z) || cover::here().at(x, z)); };   // (beneath a carriageway)
  if (base) for (size_t i = 0; i < b.positions.size(); i += 3) { const double x = b.positions[i], z = b.positions[i + 2], y = b.positions[i + 1], g = t.heightAt(x, z); if (std::fabs(y - g) > 0.05) continue; bool in = true; for (int k = 0; k < 4 && in; k++) in = under(x + (k == 0 ? .7 : k == 1 ? -.7 : 0), z + (k == 2 ? .7 : k == 3 ? -.7 : 0)); if (in) b.positions[i + 1] = y - (inGarden(c, x, z) ? SINK_GARDEN : cover::here().at(x, z) ? SINK_LAYER : SINK); }
  offsets(0); const auto wall = [&](double x, double z) { return t.walls() && t.walls()->side(x, z, t.stepAt(x, z)) != 0; };   // (beside a quay wall refine_walls.hpp has cut the step already)
  const auto tol = [&](double x, double z) { return base && cover::here().at(x, z) && !c.grade.deckAt(x, z) && !inGarden(c, x, z) ? WIDE : under(x, z) ? near + SINK * 0.6 : c.gradeAt(x, z) || inGarden(c, x, z) ? near : base || !UNDER_LAYERS ? WIDE : AREA; };
  std::unordered_map<uint64_t, int64_t> cut;   // the edge -> the new corner in its middle, -1: stays whole
  const auto blend = [&](std::initializer_list<uint32_t> from) -> uint32_t {   // a corner between others: everything it carries is their mean, its height the ground's plus their offset
    const double w = 1.0 / from.size(); const uint32_t at = (uint32_t)(b.positions.size() / 3); const auto mean = [&](std::vector<double>& v, size_t k) { if (v.size() < at * k) return; std::array<double, 4> s{}; for (uint32_t i : from) for (size_t q = 0; q < k; q++) s[q] += v[i * k + q] * w; v.insert(v.end(), s.begin(), s.begin() + k); };
    const bool u2 = !b.uvs2.empty(); mean(b.positions, 3); mean(b.normals, 3); mean(b.uvs, 2); mean(b.colors, 4); if (u2) mean(b.uvs2, 2);
    double o = 0; for (uint32_t i : from) o += off[i] * w; off.push_back(o); b.positions[at * 3 + 1] = t.heightAt(b.positions[at * 3], b.positions[at * 3 + 2]) + o; return at;
  };
  const auto edge = [&](uint32_t i, uint32_t j) -> int64_t {
    const uint64_t k = i < j ? ((uint64_t)i << 32 | j) : ((uint64_t)j << 32 | i); if (auto it = cut.find(k); it != cut.end()) return it->second; int64_t r = -1;
    const double *A = &b.positions[i * 3], *B = &b.positions[j * 3]; const double ax = A[0], ay = A[1], az = A[2], bx = B[0], by = B[1], bz = B[2], L = std::hypot(bx - ax, bz - az);
    if (L > LEAST && std::fabs(by - ay) < STEEP * L && std::fabs(off[i]) < OFF_MOST && std::fabs(off[j]) < OFF_MOST) {
      const int m = std::max(2, std::min(8, (int)std::ceil(L / 0.6))) & ~1;   // (even: the middle is among them, and either way round the same points)
      for (int q = 1; q < m && r < 0; q++) { const double u = (double)q / m, x = ax + (bx - ax) * u, z = az + (bz - az) * u; if (std::fabs(t.heightAt(x, z) + off[i] + (off[j] - off[i]) * u - (ay + (by - ay) * u)) > tol(x, z)) r = 0; }
      if (r == 0 && wall((ax + bx) / 2, (az + bz) / 2)) r = -1; if (r == 0) r = blend({i, j});
    }
    cut[k] = r; return r;
  };
  std::vector<uint32_t> todo = std::move(b.indices), done, next; b.indices.clear();
  for (int pass = 0; pass < PASSES && !todo.empty(); pass++) {
    next.clear();
    for (size_t q = 0; q + 2 < todo.size(); q += 3) {
      const uint32_t v[3] = {todo[q], todo[q + 1], todo[q + 2]}; const int64_t e[3] = {edge(v[0], v[1]), edge(v[1], v[2]), edge(v[2], v[0])}; const int k = (e[0] >= 0) + (e[1] >= 0) + (e[2] >= 0); const auto tri = [&](uint32_t x, uint32_t y, uint32_t z) { next.insert(next.end(), {x, y, z}); };
      if (k == 3) { tri(v[0], (uint32_t)e[0], (uint32_t)e[2]); tri((uint32_t)e[0], v[1], (uint32_t)e[1]); tri((uint32_t)e[2], (uint32_t)e[1], v[2]); tri((uint32_t)e[0], (uint32_t)e[1], (uint32_t)e[2]); continue; }
      if (k == 2) { int o = 0; while (e[o] >= 0) o++; const uint32_t A = v[o], B = v[(o + 1) % 3], C = v[(o + 2) % 3], f = (uint32_t)e[(o + 1) % 3], g = (uint32_t)e[(o + 2) % 3]; tri(f, C, g); tri(A, B, f); tri(A, f, g); continue; }   // (A-B whole; f on B-C, g on C-A)
      if (k == 1) { int o = 0; while (e[o] < 0) o++; const uint32_t A = v[o], B = v[(o + 1) % 3], C = v[(o + 2) % 3], f = (uint32_t)e[o]; tri(A, f, C); tri(f, B, C); continue; }
      const double *P = &b.positions[v[0] * 3], *Q = &b.positions[v[1] * 3], *R = &b.positions[v[2] * 3]; const double x = (P[0] + Q[0] + R[0]) / 3, y = (P[1] + Q[1] + R[1]) / 3, z = (P[2] + Q[2] + R[2]) / 3, area = std::fabs((Q[0] - P[0]) * (R[2] - P[2]) - (Q[2] - P[2]) * (R[0] - P[0])) / 2;
      if (area > LEAST && std::max({std::fabs(off[v[0]]), std::fabs(off[v[1]]), std::fabs(off[v[2]])}) < OFF_MOST && std::fabs(t.heightAt(x, z) + (off[v[0]] + off[v[1]] + off[v[2]]) / 3 - y) > tol(x, z) && !wall(x, z)) { const uint32_t m = blend({v[0], v[1], v[2]}); tri(v[0], v[1], m); tri(v[1], v[2], m); tri(v[2], v[0], m); }
      else done.insert(done.end(), {v[0], v[1], v[2]});
    }
    todo.swap(next);
  }
  done.insert(done.end(), todo.begin(), todo.end()); b.indices = std::move(done); n.after = b.indices.size() / 3; return n;
}
/** the holes of the city, open: no layer over them, a wall round them, a floor (surfaces/hole_cut.hpp) */
inline void openHoles(TileBuild& T, City& c) {
  constexpr double REACH = 60;   // m a tile's areas may lie over its border
  const double L = c.TILE, x0 = T.tx * L, z0 = T.tz * L;
  const auto cuts = holecut::cutsIn(c.rules.holes, x0 - REACH, z0 - REACH, x0 + L + REACH, z0 + L + REACH); if (cuts.empty()) return;
  std::vector<holecut::Rim> rims;
  for (TileMesh& m : T.meshes) if (lies(m) || m.name.rfind("lidroad:pit", 0) == 0) holecut::mesh(m.b, cuts, m.name.rfind("markings:", 0) == 0 ? nullptr : &rims);
    else holecut::drop(m.b, cuts);   // (loose street things and walls; what is placed as a whole never came here: offDeck in city_furniture.hpp)
  MeshBuilder b; holecut::walls(b, rims, {1, 1, 1}, 0); holecut::floors(b, cuts, x0, z0, x0 + L, z0 + L, {1, 1, 1}, 0);
  if (!b.indices.empty()) T.push("hole:" + T.k, GROUP::areas, "facade:brutalist:ground", std::move(b));
}
inline Counts tile(TileBuild& T, City& c) {
  Counts n; static const bool off = std::getenv("GP_NOCONFORM"); if (!ON || off || c.terrain->flat()) return n;
  static const bool whole = std::getenv("GP_NOTHIN"); Terrain& t = *c.terrain; thin::Rules R; R.tile = c.TILE; R.ground = [&](double x, double z) { return t.heightAt(x, z); }; R.keep = [&](double x, double z) { return t.walls() && t.walls()->side(x, z, t.stepAt(x, z)) != 0; };
  // paths and lawns in parks come draped on the raw ground (the TypeScript drew them over everything); here the bare ground is levelled under every path and would hide them in shards on a slope (Mount Sutro)
  if (LEVEL_PARKS) for (TileMesh& m : T.meshes) { const bool trail = m.name.rfind("trail:", 0) == 0; if (!trail && m.name.rfind("areas:", 0) != 0) continue; auto& P = m.b.positions;
    for (size_t i = 0; i + 2 < P.size(); i += 3) { const double x = P[i], z = P[i + 2], raw = trail ? t.rawHeightAt(x, z) : t.grassHeightAt(x, z), up = t.heightAt(x, z) - raw; if (LEVEL_BOTH && std::fabs(P[i + 1] - raw) < OFF_MOST && (up < -0.02 || (up > 0.02 && !trail && c.grade.deckAt(x, z)))) { P[i + 1] += up < 0 ? up : std::max(0., up - SINK); continue; }
      if (up > 0.02 && std::fabs(P[i + 1] - raw) < OFF_MOST && (trail || !c.grade.deckAt(x, z))) P[i + 1] = trail ? std::min(P[i + 1] + up, std::max(P[i + 1], raw + up + 0.18)) : P[i + 1] + up; } }
  // the TypeScript lifted paths on slopes up to .6 m so that no coarse grass came through; here both are cut to the ground, and the path was a slab over the wheels and feet on it
  if (LEVEL_BOTH) for (TileMesh& m : T.meshes) if (m.name.rfind("trail:", 0) == 0) { auto& P = m.b.positions; for (size_t i = 0; i + 2 < P.size(); i += 3) { const double h = t.heightAt(P[i], P[i + 2]); if (P[i + 1] > h + TRAIL_OVER && P[i + 1] < h + OFF_MOST) P[i + 1] = h + TRAIL_OVER; } }
  { cover::Grid& g = cover::here(); g.n = 0; if (UNDER_LAYERS) { g.x0 = T.tx * c.TILE; g.z0 = T.tz * c.TILE; g.n = (int)std::ceil(c.TILE / cover::CELL); g.on.assign((size_t)g.n * g.n, 0); for (const TileMesh& m : T.meshes) if (lies(m) && !bare(m) && m.name.rfind("markings:", 0) != 0) g.add(m.b); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const auto* l = c.buildingsIn.find(City::key(T.tx + i, T.tz + j))) for (const PackedBuilding& b : *l) g.house({b.ring.begin(), b.ring.end()}); } }
  for (TileMesh& m : T.meshes) if (lies(m) && !m.b.indices.empty()) {
    const double near = nearOf(m); const bool base = bare(m); const Counts q = mesh(m.b, c, near, base); n.before += q.before; if (whole) { n.after += q.after; continue; }
    R.tol = [&, near, base](double x, double z) { const bool g = inGarden(c, x, z); return base && !g && !c.grade.deckAt(x, z) && cover::here().at(x, z) ? WIDE : base && (g || c.grade.deckAt(x, z)) ? near + SINK * 0.6 : g || c.gradeAt(x, z) ? near : base || !UNDER_LAYERS ? WIDE : AREA; }; n.after += thin::mesh(m.b, R); }
  if (borecut::ON) if (const auto bores = borecut::around(c.boresSeen, T.tx * c.TILE, T.tz * c.TILE, c.TILE, *c.profile); !bores.empty()) for (TileMesh& m : T.meshes) if (lies(m)) { const size_t k = borecut::mesh(m.b, bores, bare(m) || m.mat.rfind("facade:", 0) == 0 ? -borecut::BELOW : 0.4); static const bool say = std::getenv("BORE_LOG"); if (say && k) std::printf("[bore] %s %s: %zu triangles opened, %zu tubes\n", T.k.c_str(), m.name.c_str(), k, bores.size()); }   // (the pavement before the mouth runs in a little way)
  wallcut::tile(T, c, [](const TileMesh& m) { return lies(m); });   // no earth through a wall's face (wall_cut.hpp)
  quayfill::tile(T, c, [](const TileMesh& m) { return lies(m); }, [](const TileMesh& m) { return bare(m); });   // the ground beside a quay's parapet up to the pavement (quay_fill.hpp)
  backing::tile(T, c, [](const TileMesh& m) { return lies(m) || m.name.rfind("lidroad", 0) == 0 || m.name.rfind("lidtop", 0) == 0 || m.name.rfind("decks", 0) == 0 || m.name.rfind("ramp", 0) == 0; });   // a lid over what is missing between decks (backing.hpp)
  // nothing solid in the clear room of a tube, floor to vault, wall to wall: walls (bank, quay, retaining), flat-laid roads, decks and street things that stood in one, whatever made them (tests/tunnel_room_test.cpp)
  if (borecut::ON) if (const auto bores = borecut::around(c.boresSeen, T.tx * c.TILE, T.tz * c.TILE, c.TILE, *c.profile); !bores.empty()) for (TileMesh& m : T.meshes) if (m.mat != "occluder") borecut::mesh(m.b, bores, lies(m) && !bare(m) && m.mat.rfind("facade:", 0) != 0 ? 0.4 : -borecut::BELOW);
  openHoles(T, c);
  return n;
}
}  // namespace conform
}  // namespace geo
