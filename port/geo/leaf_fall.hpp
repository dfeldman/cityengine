// leaf_fall.hpp — where the fallen leaves of a tile lie (2026-12-23): real little leaves near the rider (godot/src/leaves_port.h draws them; beyond, litter-glsl's painted ones). They fall round the trees that stand
// there and are of their kind; wind and wheels clear the middle of the road and sweep them into the gutters, against walls, round the trees' feet. Pure: a worker calls it once a tile.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "tile.hpp"
#include "tune.hpp"
namespace geo { namespace leaffall {
TUNE(double, PER_TREE, 170);      // leaves a street tree has on the ground, at the height of the season
TUNE(double, GUTTER, 22);         // leaves a metre of kerb, where trees stand near
TUNE(double, GUTTER_BARE, 0.05);  // ... the share of that where none does
TUNE(double, WALLS, 2.5);         // leaves a metre of house foot, where trees stand near
TUNE(double, FOOT, 34);           // leaves round a trunk
TUNE(double, LANE_KEPT, 0.09);    // of what falls on the carriageway: stays there; the rest goes to the gutter
TUNE(double, WALK_KEPT, 0.30);    // of what falls on the pavement: stays where it fell
TUNE(double, GUTTER_W, 0.12);     // the band along the kerb, m (two in three lie within it, few beyond three times that)
TUNE(double, ROAD_UP, 0.045); TUNE(double, WALK_UP, 0.172); TUNE(double, GROUND_UP, 0.035);   // the drawn surfaces over heightAt (ground_port.h LIFT_*)
TUNE(int, MOST, 18000);           // a tile's leaves at most
constexpr double CELL = 8;        // m: the drawing's cells
enum Kind : uint8_t { PLANE = 0, OVAL = 1, OAK = 2, LONG = 3, LAUREL = 4, NONE = 255 };
struct Tree { float x, z, r, fall; uint8_t kind; };
struct Leaf { float x, y, z; int8_t nx, nz; uint8_t kind, hue, spin, curl, size, pad; };   // nx, nz: the ground's lean, 1/100
struct Tile { std::vector<Leaf> leaves; std::unordered_map<int64_t, std::pair<uint32_t, uint32_t>> cells; };   // cell -> first, end
inline int64_t cellKey(double x, double z) { return ((int64_t)std::floor(x / CELL) << 32) ^ (int64_t)(uint32_t)(int32_t)std::floor(z / CELL); }
/** the leaf a tree drops, by the name of its model (or a form's) */
inline Kind kindOf(const std::string& n) {
  const auto has = [&](std::initializer_list<const char*> w) { for (const char* s : w) if (n.find(s) != std::string::npos) return true; return false; };
  if (has({"pine", "fir_", "spruce", "larch", "conifer", "cypress", "palm", "canary", "queen", "windmill", "spiky", "fern"})) return NONE;
  if (has({"plane", "maple"})) return PLANE;
  if (has({"oak"})) return OAK;
  if (has({"willow", "gum", "eucal", "olive", "pepper", "bottlebrush", "mayten"})) return LONG;
  if (has({"laurel", "ficus", "myrtle", "brisbane", "evergreen"})) return LAUREL;
  return OVAL;
}
struct Rnd { uint32_t s; double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.0; } };
inline Rnd seeded(double a) { const uint32_t q = (uint32_t)(int32_t)a * 2654435761u; return {(q ^ (q >> 15)) | 1u}; }
struct Seg { float ax, az, bx, bz, half, walk; bool foot; };
struct Wall { float ax, az, bx, bz, nx, nz; };   // n: outward
struct Index {   // things by cells of 16 m
  static constexpr double C = 16; std::unordered_map<int64_t, std::vector<uint32_t>> at; static int64_t k(int i, int j) { return ((int64_t)i << 32) ^ (int64_t)(uint32_t)j; }
  void put(uint32_t id, double ax, double az, double bx, double bz, double r) { for (int i = (int)std::floor((std::min(ax, bx) - r) / C); i <= (int)std::floor((std::max(ax, bx) + r) / C); i++) for (int j = (int)std::floor((std::min(az, bz) - r) / C); j <= (int)std::floor((std::max(az, bz) + r) / C); j++) at[k(i, j)].push_back(id); }
  const std::vector<uint32_t>& of(double x, double z) const { static const std::vector<uint32_t> none; auto it = at.find(k((int)std::floor(x / C), (int)std::floor(z / C))); return it == at.end() ? none : it->second; }
};
inline double toSeg(double x, double z, double ax, double az, double bx, double bz, double& t) { const double dx = bx - ax, dz = bz - az, L = dx * dx + dz * dz; t = L < 1e-9 ? 0 : std::clamp(((x - ax) * dx + (z - az) * dz) / L, 0.0, 1.0); return std::hypot(x - ax - dx * t, z - az - dz * t); }

inline Tile scatter(const TileData& td, const std::vector<Tree>& trees, double x0, double z0, double T, double season, const std::function<double(double, double)>& h, const std::function<bool(double, double)>& no = {}) {   // no: nothing lies there
  Tile out; if (season <= 0.02) return out; std::vector<Seg> S; std::vector<Wall> W; Index si, wi, ti, ri; std::vector<std::pair<std::array<float, 4>, const Flat*>> rings;
  for (const PackedEdge& e : td.edges) {
    if (e.bridge || e.tunnel || e.bore || e.passage || e.ramp) continue; const double half = std::max(0.8, e.width / 2), walk = e.foot ? 0 : std::max(0.0, e.walk);
    for (size_t i = 3; i < e.points.size(); i += 2) { S.push_back({(float)e.points[i - 3], (float)e.points[i - 2], (float)e.points[i - 1], (float)e.points[i], (float)half, (float)walk, e.foot}); const Seg& s = S.back(); si.put((uint32_t)S.size() - 1, s.ax, s.az, s.bx, s.bz, half + std::max(walk, 0.5)); }
  }
  for (const auto* bs : {&td.buildings, &td.claimedBuildings}) for (const PackedBuilding& b : *bs) {
    const size_t n = b.ring.size() / 2; if (n < 3 || b.minHeight.value_or(0) > 1.5) continue; std::array<float, 4> q{1e9f, 1e9f, -1e9f, -1e9f}; double A = 0;
    for (size_t i = 0, j = n - 1; i < n; j = i++) { const double px = b.ring[2 * i], pz = b.ring[2 * i + 1]; q = {std::min(q[0], (float)px), std::min(q[1], (float)pz), std::max(q[2], (float)px), std::max(q[3], (float)pz)}; A += b.ring[2 * j] * pz - px * b.ring[2 * j + 1]; }
    rings.push_back({q, &b.ring}); ri.put((uint32_t)rings.size() - 1, q[0], q[1], q[2], q[3], 0);
    for (size_t i = 0, j = n - 1; i < n; j = i++) { const double ax = b.ring[2 * j], az = b.ring[2 * j + 1], bx = b.ring[2 * i], bz = b.ring[2 * i + 1], L = std::hypot(bx - ax, bz - az), s = A > 0 ? 1 : -1; if (L < 0.3) continue; W.push_back({(float)ax, (float)az, (float)bx, (float)bz, (float)(s * (bz - az) / L), (float)(-s * (bx - ax) / L)}); wi.put((uint32_t)W.size() - 1, ax, az, bx, bz, 3); }
  }
  const auto inside = [&](double x, double z) {
    for (uint32_t id : ri.of(x, z)) { const auto& [q, r] = rings[id]; if (x < q[0] || z < q[1] || x > q[2] || z > q[3]) continue; bool in = false; const Flat& p = *r; for (size_t i = 0, j = p.size() / 2 - 1; i < p.size() / 2; j = i++) if ((p[2 * i + 1] > z) != (p[2 * j + 1] > z) && x < (p[2 * j] - p[2 * i]) * (z - p[2 * i + 1]) / (p[2 * j + 1] - p[2 * i + 1]) + p[2 * i]) in = !in; if (in) return true; }
    return false;
  };
  constexpr double BLOWN = 14; for (uint32_t i = 0; i < trees.size(); i++) if (trees[i].kind != NONE) ti.put(i, trees[i].x, trees[i].z, trees[i].x, trees[i].z, trees[i].r + BLOWN);
  // how leafy a place is, and one of the trees that gave
  const auto from = [&](double x, double z, Rnd& r, double& amount) -> int { amount = 0; int best = -1; for (uint32_t i : ti.of(x, z)) { const Tree& t = trees[i]; const double q = 1 - std::hypot(x - t.x, z - t.z) / (t.r + BLOWN); if (q <= 0) continue; const double w = t.fall * q; amount += w; if (r() * amount < w) best = (int)i; } amount = std::min(1.0, amount * 1.3); return best; };
  struct Spot { double deep = -1e9, walk = -1e9; const Seg* s = nullptr; double sx = 0, sz = 0; };   // deep: metres inside the carriageway's edge; walk: inside the pavement's outer edge; sx, sz: away from the middle
  const auto where = [&](double x, double z) { Spot o; for (uint32_t i : si.of(x, z)) { const Seg& s = S[i]; double t; const double d = toSeg(x, z, s.ax, s.az, s.bx, s.bz, t); if (s.half - d > o.deep && !(s.foot && o.deep > 0)) { o.deep = s.half - d; o.s = &s; const double k = 1 / std::max(d, 1e-6); o.sx = (x - s.ax - (s.bx - s.ax) * t) * k; o.sz = (z - s.az - (s.bz - s.az) * t) * k; } o.walk = std::max(o.walk, s.half + s.walk - d); } return o; };
  std::vector<std::pair<int64_t, Leaf>> L; L.reserve(8000);
  const auto lay = [&](double x, double z, uint8_t kind, Rnd& r) {
    if ((int)L.size() >= MOST || x < x0 || z < z0 || x >= x0 + T || z >= z0 + T || inside(x, z) || (no && no(x, z))) return;
    const Spot s = where(x, z); const double up = s.deep > 0 ? (s.s->foot ? GROUND_UP : ROAD_UP) : s.walk > 0 ? WALK_UP : GROUND_UP, y = h(x, z), gx = (h(x + 0.4, z) - y) / 0.4, gz = (h(x, z + 0.4) - y) / 0.4; if (std::fabs(gx) > 0.8 || std::fabs(gz) > 0.8) return;
    const auto b = [&] { return (uint8_t)(r() * 255.99); }; Leaf q{(float)x, (float)(y + up + 0.010 * r()), (float)z, (int8_t)(-gx * 100), (int8_t)(-gz * 100), kind, 0, 0, 0, 0, 0}; q.hue = b(); q.spin = b(); q.curl = b(); q.size = b(); L.push_back({cellKey(x, z), q});
  };
  const auto toWall = [&](double& x, double& z, double most, Rnd& r) { const Wall* b = nullptr; double bd = most, bt = 0; for (uint32_t i : wi.of(x, z)) { double t; const double d = toSeg(x, z, W[i].ax, W[i].az, W[i].bx, W[i].bz, t); if (d < bd) { bd = d; b = &W[i]; bt = t; } } if (!b) return false; const double q = 0.03 + 0.22 * r() * r(); x = b->ax + (b->bx - b->ax) * bt + b->nx * q; z = b->az + (b->bz - b->az) * bt + b->nz * q; return true; };
  const auto across = [&](Rnd& r) { return -GUTTER_W * std::log(std::max(0.02, r())) + 0.02; };   // from the kerb
  for (const Tree& t : trees) {
    if (t.kind == NONE || t.fall <= 0) continue; Rnd r = seeded(t.x * 73.1 + t.z * 911.7); const int n = (int)(PER_TREE * t.fall * season), foot = (int)(FOOT * std::min(1.0, (double)t.fall) * season);
    for (int k = 0; k < foot; k++) { const double a = r() * 6.2832, d = 0.24 + 0.55 * std::sqrt(r()) * r(); lay(t.x + std::cos(a) * d, t.z + std::sin(a) * d, t.kind, r); }
    for (int k = 0; k < n; k++) {
      const double a = r() * 6.2832, d = t.r * std::sqrt(r()) * (0.35 + 0.65 * r()); double x = t.x + std::cos(a) * d, z = t.z + std::sin(a) * d; const Spot s = where(x, z);
      if (s.deep > 0) { if (s.deep > 0.35 && r() > LANE_KEPT * (s.s->foot ? 3 : 1)) { const double q = s.deep - across(r); x += s.sx * q; z += s.sz * q; if (!s.s->foot && where(x, z).deep > 0.5) continue; } }
      else if (s.walk > 0) { if (r() > WALK_KEPT) { const double u = r(); double wx = x, wz = z; if (u < 0.45 && toWall(wx, wz, 3, r)) { x = wx; z = wz; } else { const double q = s.deep - across(r) * (u < 0.8 ? 1 : -1); x += s.sx * q; z += s.sz * q; if (where(x, z).deep > 0.5) continue; } } }
      else if (inside(x, z) && !toWall(x, z, 3, r)) continue;
      lay(x, z, t.kind, r);
    }
  }
  const auto clump = [](double x, double z) { const auto v = [](double a, double b) { const double q = std::sin(a * 127.1 + b * 311.7) * 43758.5453; return q - std::floor(q); }; const double i = std::floor(x), j = std::floor(z), f = x - i, g = z - j, u = f * f * (3 - 2 * f), w = g * g * (3 - 2 * g); return (v(i, j) * (1 - u) + v(i + 1, j) * u) * (1 - w) + (v(i, j + 1) * (1 - u) + v(i + 1, j + 1) * u) * w; };
  const auto along = [&](double ax, double az, double bx, double bz, double per, bool gutter, double nx, double nz) {   // a kerb or a house foot, 0.5 m at a time
    const double len = std::hypot(bx - ax, bz - az); const int m = std::max(1, (int)std::ceil(len / 0.5)); Rnd r = seeded(ax * 131.3 + bz * 517.9 + az * 77 + nx * 91);
    for (int k = 0; k < m; k++) {
      const double u = (k + 0.5) / m, x = ax + (bx - ax) * u, z = az + (bz - az) * u; if (x < x0 - 1 || z < z0 - 1 || x > x0 + T + 1 || z > z0 + T + 1) continue; double amount; const int tr = from(x, z, r, amount); if (tr < 0 && !gutter) continue;
      const double n = per * season * len / m * ((gutter ? GUTTER_BARE : 0) + amount) * std::max(0.0, clump(x / 2.3, z / 2.3) * 2.4 - 0.45); int q = (int)n + (r() < n - std::floor(n));
      while (q-- > 0) { const double v = (k + r()) / m, d = gutter ? across(r) : 0.03 + 0.2 * r() * r(), px = ax + (bx - ax) * v + nx * d, pz = az + (bz - az) * v + nz * d; if (gutter && where(px, pz).deep > 0.7) continue; lay(px, pz, tr >= 0 ? trees[(size_t)tr].kind : (uint8_t)OVAL, r); }
    } };
  for (const Seg& s : S) { if (s.foot) continue; const double q = std::hypot(s.bx - s.ax, s.bz - s.az); if (q < 0.2) continue; const double nx = -(s.bz - s.az) / q * s.half, nz = (s.bx - s.ax) / q * s.half; for (int k : {-1, 1}) along(s.ax + nx * k, s.az + nz * k, s.bx + nx * k, s.bz + nz * k, GUTTER, true, -nx * k / s.half, -nz * k / s.half); }
  for (const Wall& w : W) along(w.ax, w.az, w.bx, w.bz, WALLS, false, w.nx, w.nz);
  std::stable_sort(L.begin(), L.end(), [](const auto& a, const auto& b) { return a.first < b.first; }); out.leaves.reserve(L.size());
  for (size_t i = 0; i < L.size(); i++) { auto& c = out.cells[L[i].first]; if (!i || L[i].first != L[i - 1].first) c.first = (uint32_t)i; c.second = (uint32_t)i + 1; out.leaves.push_back(L[i].second); }
  return out;
}
} }
