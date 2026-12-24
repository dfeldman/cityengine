// wall_cut.hpp: the ground kept behind the walls that hold it. The ground is cut along each quay's and retaining wall's face and along the stone's back; what stands before the face, up to `REACH` out, comes down to the level
// it has at REACH, so no earth sticks out through the stone. Run last (ground_conform.hpp). Port only; counted by tests/wall_poke.cpp. An edge is cut by its two ends alone and a corner sinks by its place alone: no cracks.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <vector>
#include "tune.hpp"
#include "wall_ground.hpp"
namespace geo {
namespace wallcut {
TUNE(bool, ON, false);     // off since 23 December: seen in pictures, what stands in the strip (grass tufts, San Francisco x -6558 z 5141) hangs over the sunk ground, and little is won (notes/bridges.md)
TUNE(double, REACH, 2.5);   // metres before the face
TUNE(double, BACK, 0.45);   // metres behind it, inside the stone, where the ground is at its own height again
TUNE(double, TOE, 1.1);     // the foot of a deck zone's wall stands this much before its line (quays.hpp QW_DECK_TOE)
TUNE(double, LEAST, 0.25);  // a rise smaller than this stays
TUNE(double, RIM, 1.0);     // metres from the tile's border over which the cut fades (the next tile does not know this wall)
struct Face { double ax, az, bx, bz, nx, nz, len, foot, foot2; };   // n: outwards, to the low side
struct Set {
  std::vector<Face> f; std::unordered_map<int64_t, std::vector<uint32_t>> at; static constexpr double C = 8;
  static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  void add(double ax, double az, double bx, double bz, double nx, double nz, double foot, double foot2) {
    const double l = std::hypot(bx - ax, bz - az); if (l < 0.2) return; const uint32_t k = (uint32_t)f.size(); f.push_back({ax, az, bx, bz, nx, nz, l, foot, foot2}); const double r = REACH + 0.5;
    for (int a = (int)std::floor((std::min(ax, bx) - r) / C); a <= (int)std::floor((std::max(ax, bx) + r) / C); a++) for (int b = (int)std::floor((std::min(az, bz) - r) / C); b <= (int)std::floor((std::max(az, bz) + r) / C); b++) at[key(a, b)].push_back(k);
  }
  static double off(const Face& q, double x, double z) { return (x - q.ax) * q.nx + (z - q.az) * q.nz; }
  static double along(const Face& q, double x, double z) { return ((x - q.ax) * (q.bx - q.ax) + (z - q.az) * (q.bz - q.az)) / q.len; }
  const std::vector<uint32_t>* near(double x, double z) const { auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); return it == at.end() ? nullptr : &it->second; }
  /** the height the ground may have at x, z (its own: y); H: the ground everything stands on */
  template <class G> double low(double x, double z, double y, const G& H) const {
    const auto* l = near(x, z); if (!l) return y; double best = y, own = NAN;
    for (uint32_t k : *l) { const Face& q = f[k]; const double d = off(q, x, z), s = along(q, x, z); if (d < -0.02 || d >= REACH || s < -0.05 || s > q.len + 0.05) continue;
      double reach = REACH; for (uint32_t j : *l) if (j != k) { const Face& o = f[j]; const double d0 = off(o, x, z), d1 = off(o, x + q.nx * (REACH - d), z + q.nz * (REACH - d)); if (d0 >= -0.02 || d1 <= 0) continue; const double t = d0 / (d0 - d1), s1 = along(o, x + q.nx * (REACH - d) * t, z + q.nz * (REACH - d) * t); if (s1 > 0 && s1 < o.len) reach = std::min(reach, d + (REACH - d) * t - BACK - 0.1); }   // a second wall lower down: the terrace between them stays
      if (reach <= d + 0.1) continue; if (std::isnan(own)) own = H(x, z); const double t = std::clamp(s / q.len, 0.0, 1.0), out = std::max(H(x + q.nx * (reach - d), z + q.nz * (reach - d)), q.foot + (q.foot2 - q.foot) * t + 0.1) + std::clamp(y - own, -0.2, 0.2);
      if (y - out > LEAST) best = std::min(best, out); }
    return best;
  }
};
template <class G> size_t mesh(MeshBuilder& m, const Set& S, double x0, double z0, double T, const G& H) {
  const size_t nv = m.positions.size() / 3; const bool uv = m.uvs.size() == nv * 2, col = m.colors.size() == nv * 4, uv2 = m.uvs2.size() == nv * 2, nor = m.normals.size() == nv * 3; if (!m.uvs2.empty() && !uv2) return 0;
  const auto cut = [&](uint32_t a, uint32_t b, double t) { const uint32_t n = (uint32_t)(m.positions.size() / 3); const auto mix = [&](auto& v, int k) { for (int i = 0; i < k; i++) { const auto q = v[a * k + i] + (v[b * k + i] - v[a * k + i]) * t; v.push_back(q); } }; mix(m.positions, 3); if (nor) mix(m.normals, 3); if (uv) mix(m.uvs, 2); if (col) mix(m.colors, 4); if (uv2) mix(m.uvs2, 2); return n; };
  std::vector<uint32_t> out; out.reserve(m.indices.size()); std::vector<uint32_t> by; std::vector<char> hit; size_t n = 0; struct T3 { uint32_t v[3]; int depth; };
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { const T3 t0{{(uint32_t)m.indices[i], (uint32_t)m.indices[i + 1], (uint32_t)m.indices[i + 2]}, 0}; double lo[2] = {1e18, 1e18}, hi[2] = {-1e18, -1e18}; for (uint32_t v : t0.v) for (int k = 0; k < 2; k++) { lo[k] = std::min(lo[k], (double)m.positions[v * 3 + k * 2]); hi[k] = std::max(hi[k], (double)m.positions[v * 3 + k * 2]); }
    by.clear(); for (int a = (int)std::floor(lo[0] / Set::C); a <= (int)std::floor(hi[0] / Set::C); a++) for (int b = (int)std::floor(lo[1] / Set::C); b <= (int)std::floor(hi[1] / Set::C); b++) if (auto it = S.at.find(Set::key(a, b)); it != S.at.end()) by.insert(by.end(), it->second.begin(), it->second.end());
    if (by.empty()) { out.insert(out.end(), t0.v, t0.v + 3); continue; } std::sort(by.begin(), by.end()); by.erase(std::unique(by.begin(), by.end()), by.end());
    std::vector<T3> todo{t0};
    while (!todo.empty()) { const T3 t = todo.back(); todo.pop_back(); bool split = false;
      if (t.depth < 24) for (uint32_t k : by) { const Face& q = S.f[k]; for (double line : {-(double)BACK, 0.0, (double)REACH}) { for (int e = 0; e < 3 && !split; e++) { const uint32_t a = t.v[e], b = t.v[(e + 1) % 3], c = t.v[(e + 2) % 3];
              const double ax = m.positions[a * 3], az = m.positions[a * 3 + 2], bx = m.positions[b * 3], bz = m.positions[b * 3 + 2], da = Set::off(q, ax, az) - line, db = Set::off(q, bx, bz) - line; if ((da > 0) == (db > 0) || std::min(std::fabs(da), std::fabs(db)) < 0.015) continue;
              const double r = da / (da - db), s = Set::along(q, ax + (bx - ax) * r, az + (bz - az) * r); if (s < -0.05 || s > q.len + 0.05) continue; const uint32_t p = cut(a, b, r); todo.push_back({{a, p, c}, t.depth + 1}); todo.push_back({{p, b, c}, t.depth + 1}); split = true; } if (split) break; } if (split) break; }
      if (!split) out.insert(out.end(), t.v, t.v + 3); } }
  m.indices.assign(out.begin(), out.end());
  for (size_t v = 0; v + 2 < m.positions.size(); v += 3) { const double x = m.positions[v], z = m.positions[v + 2], y = m.positions[v + 1], w = S.low(x, z, y, H); if (w >= y) continue; const double rim = std::min({x - x0, x0 + T - x, z - z0, z0 + T - z}), k = std::clamp(rim / RIM, 0.0, 1.0); m.positions[v + 1] = y + (w - y) * k; n++; }
  return n;
}
template <class TB, class CT, class L> void tile(TB& T, CT& c, const L& lies) {
  if (!ON || std::getenv("GP_NOWALLCUT")) return; Set S; const double x0 = T.tx * c.TILE, z0 = T.tz * c.TILE, r = REACH + 1;
  for (const QuayWall& w : c.quayWalls) { if (std::max(w.ax, w.bx) < x0 - r || std::min(w.ax, w.bx) > x0 + c.TILE + r || std::max(w.az, w.bz) < z0 - r || std::min(w.az, w.bz) > z0 + c.TILE + r) continue; const double l = std::hypot(w.bx - w.ax, w.bz - w.az); if (l < 0.2) continue; const double nx = -(w.bz - w.az) / l, nz = (w.bx - w.ax) / l, t = w.parapet ? TOE : 0; S.add(w.ax + nx * t, w.az + nz * t, w.bx + nx * t, w.bz + nz * t, nx, nz, w.low - 0.3, w.low - 0.3); }
  for (const auto& m : T.meshes) { if (m.name.find("retaining") == std::string::npos || m.b.uvs.empty()) continue; const MeshBuilder& b = m.b;
    for (size_t i = 0; i + 2 < b.indices.size(); i += 3) { uint32_t v[3] = {(uint32_t)b.indices[i], (uint32_t)b.indices[i + 1], (uint32_t)b.indices[i + 2]}; const double u = b.uvs[v[0] * 2]; if (u < 150 || u > 300 || std::fabs(b.normals[v[0] * 3 + 1]) > 0.1) continue; const double nx = b.normals[v[0] * 3], nz = b.normals[v[0] * 3 + 2];
      std::sort(v, v + 3, [&](uint32_t p, uint32_t q) { return b.positions[p * 3 + 1] < b.positions[q * 3 + 1]; }); const auto P = [&](int k, int d) { return (double)b.positions[v[k] * 3 + d]; }; S.add(P(0, 0), P(0, 2), P(1, 0), P(1, 2), nx, nz, P(0, 1), P(1, 1)); } }
  if (S.f.empty()) return; auto& t = *c.terrain; const auto H = [&](double x, double z) { return t.heightAt(x, z); };
  for (auto& m : T.meshes) if (lies(m) && !m.b.indices.empty() && m.name.rfind("markings:", 0) != 0 && m.mat.find(":layer:corridor") == std::string::npos) mesh(m.b, S, x0, z0, c.TILE, H);
}
}  // namespace wallcut
}  // namespace geo
