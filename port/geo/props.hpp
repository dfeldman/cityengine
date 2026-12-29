// props.hpp — the props of public/props (made by us: FLUX.2 klein picture -> Hunyuan 2.1 / Trellis 2, thinned; build/live/props/pack.py): the library's list, and where they stand in parks and before shops.
// PORT-ONLY. They are drawn with the boulders (godot/src/veg_port.h: three levels in one GLB). A US piece never stands in Paris, nor a French one in San Francisco: here() gives only the city's own and the common ones.
#pragma once
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "boulders.hpp"
#include "json.hpp"
#include "tile.hpp"
#include "tune.hpp"
namespace geo { namespace props {
TUNE(double, PROP_STEP, 34);        // m of a park's path from one place that may take something to the next
TUNE(double, PROP_SHARE, 0.24);     // how many of these places take something
TUNE(double, PROP_FIGURE, 0.10);    // of those: a garden figure, a lantern, a sundial (each at most once a tile)
TUNE(double, PROP_ROCKS, 0.62);     // rocks up to here, in ones to threes; pots and urns the rest
TUNE(double, PROP_TAP, 0.15);       // crossings of park paths that have a drinking fountain (at most one a tile)
TUNE(double, PROP_SIDE, 0.55);      // m from the path's edge to the piece's own edge
TUNE(double, PROP_STREET, 4.5);     // m kept from a street's kerb: its pavement is no lawn
TUNE(double, PROP_CELL, 50);        // m: the same model at most once in such a square, and never in the next one: 50 m or more from its twin, over tile borders too
TUNE(double, PROP_SHOP, 0.022);     // shops without goods outside that have a pair of pots at the door
TUNE(double, PROP_CRATES, 0.33);    // fruit and flower shops with a crate or a pail of ours in front
enum Kind : int { ROCK = 0, POT, FIGURE, BENCH, TAP, CRATE, FLOWERS, LAMP, BASE, RIPRAP, BED, KINDS };
enum { OLD_WORLD = 1, NEW_WORLD = 2 };   // the sets of things only one kind of place has
inline int setNamed(const std::string& s) { return s == "old-world" ? OLD_WORLD : NEW_WORLD; }
struct Model { std::string file; Kind kind = ROCK; int city = 0; double top = 1, radius = 0.5; bool open = false; };   // city: its set: 0 every one, else OLD_WORLD or NEW_WORLD
struct Lib { std::vector<Model> all; std::map<std::string, const Model*> by; };
inline Lib& lib() { static Lib L; return L; }
/** once, before the first tile */
inline void read(const Json& j) { static const char* N[KINDS] = {"rock", "pot", "figure", "bench", "tap", "crate", "flowers", "lamp", "base", "riprap", "bed"}; Lib& L = lib(); L.all.clear(); L.by.clear();
  for (const Json& q : j["props"].a) for (int k = 0; k < KINDS; k++) if (q["kind"].s == N[k]) L.all.push_back({q["file"].s, (Kind)k, q["city"].s == "pa" ? OLD_WORLD : q["city"].s == "sf" ? NEW_WORLD : 0, q["top"].num(1), q["radius"].num(.5), q["open"].b});
  for (const Model& m : L.all) L.by[m.file] = &m; }
inline std::vector<const Model*> here(Kind k, int set) { std::vector<const Model*> r; for (const Model& m : lib().all) if (m.kind == k && (m.city == 0 || m.city == set)) r.push_back(&m); return r; }
/** San Francisco's stones by the ground they lie on (x east, z north, metres): red chert only where the hills are made of it (Twin Peaks, Corona Heights, Buena Vista, Glen Canyon, Strawberry Hill; the
 *  Marin headlands), green serpentine from Fort Point through the Presidio and on Potrero Hill, brown and grey sandstone everywhere else (Lands End). A model and its tint "~tone,r,g,b": few tints, each is a mesh of its own. */
inline bool chertAt(double x, double z) { return z > 3300 || (x > -6300 && x < -1700 && z < -2350 && z > -6900); }
inline bool serpentineAt(double x, double z) { return (x > -6000 && x < -3300 && z > -300 && z < 2300) || (x > 700 && x < 1900 && z < -3300 && z > -4700); }
inline std::vector<std::pair<const Model*, std::string>> stones(double x, double z) {
  std::vector<std::pair<const Model*, std::string>> r; const bool red = chertAt(x, z), green = !red && serpentineAt(x, z);
  for (const Model& m : lib().all) if (m.kind == ROCK) {
    const auto is = [&](const char* n) { return m.file.rfind(n, 0) == 0; };
    if (is("prop-rock-chert")) { if (red) { r.push_back({&m, ""}); r.push_back({&m, "~0.80,1,1,1"}); } }
    else if (is("prop-rock-sandstone")) r.push_back({&m, green ? "~0.80,0.78,1,0.88" : red ? "~0.80,1.05,0.88,0.80" : "~0.80,1,0.97,0.90"});
    else if (is("prop-rockgroup")) r.push_back({&m, green ? "~0.80,0.78,1,0.88" : ""});
    else if (is("prop-rock-meuliere")) r.push_back({&m, green ? "~0.80,0.78,1,0.88" : "~0.75,0.95,0.97,1"});
    else if (is("prop-rock-mossy-1") && !red) r.push_back({&m, ""});
  }
  return r;
}
/** one of `v` for this square of PROP_CELL m: every fourth model of the list by the square's place in a 2 x 2 pattern, each once (`used`: of one tile and one user, PROP_CELL divides the tile) */
inline const Model* once(const std::vector<const Model*>& v, double x, double z, double h, std::map<std::string, int>& used) { const long cx = (long)std::floor(x / PROP_CELL), cz = (long)std::floor(z / PROP_CELL); const size_t c = (size_t)((cx & 1) + 2 * (cz & 1)); std::vector<const Model*> r; for (size_t i = c; i < v.size(); i += 4) r.push_back(v[i]);
  for (size_t k = 0; k < r.size(); k++) { const Model* m = r[((size_t)(h * r.size()) + k) % r.size()]; if (!used.count(m->file + std::to_string(cx) + "," + std::to_string(cz))) return m; } return nullptr; }
inline void taken(const Model& m, double x, double z, std::map<std::string, int>& used) { used[m.file + std::to_string((long)std::floor(x / PROP_CELL)) + "," + std::to_string((long)std::floor(z / PROP_CELL))] = 1; }
using Out = std::vector<std::pair<std::string, boulders::Placed>>;
inline void put(Out& o, const Model& m, double x, double y, double z, double yaw, double k = 1, double sink = 0) { boulders::Placed p; p.x = x; p.y = y - sink * m.top * k; p.z = z; p.sx = p.sy = k; p.yaw = yaw + 3.141592653589793; o.push_back({m.file, p}); }   // (the models' fronts are drawn towards -z: seen on the sheet, 24 Dec)
/** beside the paths of the parks, in x0..x1, z0..z1. ground: its height; blocked(x, z, r): water, a building, a tree, anything else */
inline void park(Out& o, const std::vector<PackedEdge>& edges, int set, double x0, double z0, double x1, double z1, const std::function<double(double, double)>& ground, const std::function<bool(double, double, double)>& blocked) {
  const auto H = [](double a, double b, double k) { return boulders::hash(std::floor(a * 2), std::floor(b * 2), k); }; const auto in = [&](double x, double z) { return x >= x0 && x < x1 && z >= z0 && z < z1; };
  const auto allRocks = here(ROCK, set), pots = here(POT, set), figs = here(FIGURE, set), taps = here(TAP, set), benches = here(BENCH, set); std::vector<std::array<double, 3>> laid; std::map<std::string, int> used;
  const auto free = [&](double x, double z, double r) { if (!in(x, z) || blocked(x, z, r)) return false; for (const auto& q : laid) if (std::hypot(q[0] - x, q[1] - z) < r + q[2] + 0.3) return false;
    for (const PackedEdge& e : edges) for (size_t i = 0; i + 3 < e.points.size(); i += 2) { const double ax = e.points[i], az = e.points[i + 1], dx = e.points[i + 2] - ax, dz = e.points[i + 3] - az, L = dx * dx + dz * dz, t = L > 0 ? std::min(1., std::max(0., ((x - ax) * dx + (z - az) * dz) / L)) : 0; if (std::hypot(ax + t * dx - x, az + t * dz - z) < std::max(1.5, e.width) / 2 + r + (e.foot ? 0.25 : PROP_STREET + e.walk)) return false; }
    return std::fabs(ground(x + r, z) - ground(x - r, z)) + std::fabs(ground(x, z + r) - ground(x, z - r)) < 1.0 * std::max(.5, r); };
  std::map<std::string, int> seen; const auto pick = [&](const std::vector<const Model*>& v, double h, double x, double z) { const Model* m = once(v, x, z, h, seen); if (m) taken(*m, x, z, seen); return m; };
  std::map<std::pair<long, long>, int> ends; for (const PackedEdge& e : edges) if (e.park && e.foot && !e.bridge && !e.tunnel && e.points.size() >= 4) for (size_t i : {(size_t)0, e.points.size() - 2}) ends[{std::lround(e.points[i] * 2), std::lround(e.points[i + 1] * 2)}]++;
  if (!taps.empty()) for (const auto& q : ends) { if (q.second < 3) continue; const double x = q.first.first / 2., z = q.first.second / 2.; if (!in(x, z) || H(x, z, 1) > PROP_TAP) continue; const Model& m = *taps[0]; bool ok = false; for (int k = 0; k < 8 && !ok; k++) { const double a = k * .785 + .4, r = 2.6 + .3 * k, px = x + r * std::sin(a), pz = z + r * std::cos(a); if (!free(px, pz, .4)) continue; put(o, m, px, ground(px, pz), pz, a + M_PI); laid.push_back({px, pz, .6}); ok = true; } if (ok) break; }
  for (const PackedEdge& e : edges) { if (!e.park || !e.foot || e.bridge || e.tunnel || e.onModel) continue; double run = PROP_STEP * H(e.points[0], e.points[1], 2);
    for (size_t i = 0; i + 3 < e.points.size(); i += 2) { const double ax = e.points[i], az = e.points[i + 1], dx = e.points[i + 2] - ax, dz = e.points[i + 3] - az, L = std::hypot(dx, dz); if (L < .01) continue;
      for (; run < L; run += PROP_STEP) { const double x = ax + dx * run / L, z = az + dz * run / L; if (!in(x, z) || H(x, z, 3) > PROP_SHARE) continue; const double side = H(x, z, 4) < .5 ? -1 : 1, nx = side * dz / L, nz = -side * dx / L, w = std::max(1.5, e.width) / 2, what = H(x, z, 5), h = H(x, z, 6);
        const auto stand = [&](const Model& m, double along, double out, double k, double yaw, double sink) { const double r = m.radius * k, px = x + nx * (w + PROP_SIDE + r + out) + dx / L * along, pz = z + nz * (w + PROP_SIDE + r + out) + dz / L * along; if (!free(px, pz, r)) return false; double y = ground(px, pz); if (m.file.rfind("prop-bust", 0) == 0) { const auto b = lib().by.find("prop-pedestal-round.glb"); if (b == lib().by.end()) return false; put(o, *b->second, px, y, pz, yaw); y += b->second->top; } put(o, m, px, y, pz, yaw, k, sink); laid.push_back({px, pz, r}); used[m.file]++; return true; };
        const double toPath = std::atan2(-nx, -nz);
        if (what < PROP_FIGURE) { if (const Model* m = pick(figs, h, x, z)) stand(*m, 0, .4, 1, toPath, 0); }
        else if (what < PROP_ROCKS) { std::vector<const Model*> rocks; for (const Model* m : allRocks) if (m->file.rfind("prop-rock-chert", 0) != 0 || chertAt(x, z)) rocks.push_back(m); const int n = 1 + (int)(H(x, z, 7) * 3); double along = 0; for (int k = 0; k < n; k++) { const Model* m = pick(rocks, h, x, z); if (!m) break; const double s = (k ? .45 : .8) + .4 * H(x + k, z, 8); if (k) along += m->radius * s + .5; stand(*m, along, .3 + .5 * H(x, z + k, 9), s, 6.283 * H(x + k, z, 10), .16); along += m->radius * s; } }   // different stones side by side
        else if (what < PROP_ROCKS + .1) { if (const Model* m = pick(benches, h, x, z)) stand(*m, 0, 0, 1, toPath, 0); }
        else if (const Model* m = pick(pots, h, x, z)) stand(*m, 0, 0, 1, toPath, 0); }
      run -= L; } }
}
} }
