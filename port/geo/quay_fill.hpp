// quay_fill.hpp — PORT-ONLY (24 December): the drawn ground beside a street's quay parapet comes up to the pavement. It lay 0.3 to 0.4 m low along the wall, and where a street's level ends short of the wall a strip up to 3.4 m
// wide was sunk by metres. No slab over it: the tile's own ground and pavement meshes are raised there, so stone, colour and joints run on to the parapet. A vertex goes by its place alone (no cracks); the triangles before the wall's
// line, on the low side, keep theirs. Where a stair or a lower way runs nothing is raised. Run last (ground_conform.hpp). Drawing only: heightAt is as it was. GP_NOQUAYFILL=1: off.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include "layer_cover.hpp"
#include "quay_cut.hpp"
namespace geo {
namespace quayfill {
TUNE(bool, ON, true);
TUNE(double, MOST, 3.6);     // metres behind the wall's line the fill may reach
TUNE(double, SUNK, 0.2);     // ground this much under the wall's top is a sunk strip, if the pavement stands behind it
TUNE(double, LEAST, 0.03);
TUNE(double, ROOM, 0.5);     // round a stair
struct W { double ax, az, ux, uz, len, ta, tb; bool strip; };
struct Way { double ax, az, bx, bz, r; };
struct Set {
  std::vector<W> f; std::vector<Way> steps; std::unordered_map<int64_t, std::vector<uint32_t>> at; static constexpr double C = 8;
  static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  /** a stair on w's high side at x, z (one along the wall itself, or before it, goes down on the river's side) */
  bool stair(double x, double z, const W& w) const { for (const Way& s : steps) { if (((s.ax + s.bx) / 2 - w.ax) * w.uz - ((s.az + s.bz) / 2 - w.az) * w.ux < .9) continue; const double dx = s.bx - s.ax, dz = s.bz - s.az, t = std::clamp(((x - s.ax) * dx + (z - s.az) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.); if (std::hypot(s.ax + dx * t - x, s.az + dz * t - z) < s.r) return true; } return false; }
  /** the height the ground at x, z should have; NAN: leave it */
  template <class H, class L> double want(double x, double z, const H& height, const L& low) const {
    auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); if (it == at.end()) return NAN; double best = NAN;
    for (uint32_t k : it->second) { const W& w = f[k]; const double nx = w.uz, nz = -w.ux, d = (x - w.ax) * nx + (z - w.az) * nz, s = (x - w.ax) * w.ux + (z - w.az) * w.uz; if (d < 0 || d > MOST || s < -.05 || s > w.len + .05) continue;
      const double t = w.ta + (w.tb - w.ta) * std::clamp(s / w.len, 0., 1.), px = x - nx * d, pz = z - nz * d, d0 = std::max(d, .3); const auto h = [&](double q) { return (double)height(px + nx * q, pz + nz * q); };
      double v = h(d0); if (v > t + 1) continue;
      if (v <= t - SUNK) { double q = d0; while (q <= MOST && h(q) <= t - SUNK) q += .2; if (q > MOST || h(q + .4) < t - SUNK - .1) continue; bool no = false; for (double p = .3; p < q && !no; p += .4) no = stair(px + nx * p, pz + nz * p, w) || low(px + nx * p, pz + nz * p, t); if (no) continue; v = t + (h(q) - t) * std::min(1., d / q); }
      else if (stair(x, z, w)) continue;
      if (std::isnan(best) || v > best) best = v; }
    return best;
  }
};
template <class HT, class LW> size_t mesh(MeshBuilder& m, const Set& S, bool base, const HT& H, const LW& low) {
  const size_t nv = m.positions.size() / 3; const bool uv = m.uvs.size() == nv * 2, col = m.colors.size() == nv * 4, uv2 = m.uvs2.size() == nv * 2, nor = m.normals.size() == nv * 3; if (!m.uvs2.empty() && !uv2) return 0;
  const auto mix = [&](uint32_t a, uint32_t b, double t) { const uint32_t n = (uint32_t)(m.positions.size() / 3); const auto go = [&](auto& v, int k) { for (int i = 0; i < k; i++) { const auto q = v[a * k + i] + (v[b * k + i] - v[a * k + i]) * t; v.push_back(q); } }; go(m.positions, 3); if (nor) go(m.normals, 3); if (uv) go(m.uvs, 2); if (col) go(m.colors, 4); if (uv2) go(m.uvs2, 2); return n; };
  const auto covered = [](double x, double z) { const auto& g = cover::here(); return g.at(x, z) && g.at(x - .6, z) && g.at(x + .6, z) && g.at(x, z - .6) && g.at(x, z + .6); };   // well under a layer: at its rim the ground is seen
  struct T3 { uint32_t v[3]; int depth; }; std::vector<uint32_t> out, by; out.reserve(m.indices.size()); std::unordered_map<uint32_t, uint32_t> up; std::vector<T3> todo; std::vector<double> offs; size_t n = 0; std::vector<uint32_t> mine;
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { const T3 t0{{(uint32_t)m.indices[i], (uint32_t)m.indices[i + 1], (uint32_t)m.indices[i + 2]}, 0}; double lo[2] = {1e18, 1e18}, hi[2] = {-1e18, -1e18}; for (uint32_t v : t0.v) for (int k = 0; k < 2; k++) { lo[k] = std::min(lo[k], (double)m.positions[v * 3 + k * 2]); hi[k] = std::max(hi[k], (double)m.positions[v * 3 + k * 2]); }
    by.clear(); for (int a = (int)std::floor(lo[0] / Set::C); a <= (int)std::floor(hi[0] / Set::C); a++) for (int b = (int)std::floor(lo[1] / Set::C); b <= (int)std::floor(hi[1] / Set::C); b++) if (auto it = S.at.find(Set::key(a, b)); it != S.at.end()) by.insert(by.end(), it->second.begin(), it->second.end());
    if (by.empty()) { out.insert(out.end(), t0.v, t0.v + 3); continue; } std::sort(by.begin(), by.end()); by.erase(std::unique(by.begin(), by.end()), by.end());
    if (!base && offs.size() < 300) for (uint32_t v : t0.v) { const double o = m.positions[v * 3 + 1] - H(m.positions[v * 3], m.positions[v * 3 + 2]); if (o > -.05 && o < .25) offs.push_back(o); }
    todo.assign(1, t0);
    while (!todo.empty()) { const T3 t = todo.back(); todo.pop_back(); bool split = false;
      if (t.depth < 26) for (uint32_t k : by) { const W& w = S.f[k]; const double nx = w.uz, nz = -w.ux; for (double line : {0., 1.2, .6, 1.8, 2.4, 3., 3.6, -1., -2.}) { if (!w.strip && line > 0 && line != 1.2 && line != 2.4) continue; const double end = line == -1 ? 0 : w.len;   // the last two: the wall's ends, across
            const auto off = [&](double x, double z) { return line < 0 ? (x - w.ax) * w.ux + (z - w.az) * w.uz - end : (x - w.ax) * nx + (z - w.az) * nz - line; };
            for (int e = 0; e < 3 && !split; e++) { const uint32_t a = t.v[e], b = t.v[(e + 1) % 3], c = t.v[(e + 2) % 3]; const double ax = m.positions[a * 3], az = m.positions[a * 3 + 2], bx = m.positions[b * 3], bz = m.positions[b * 3 + 2], da = off(ax, az), db = off(bx, bz); if ((da > 0) == (db > 0) || std::min(std::fabs(da), std::fabs(db)) < .03) continue;
              const double r = da / (da - db), x = ax + (bx - ax) * r - w.ax, z = az + (bz - az) * r - w.az, g = line < 0 ? x * nx + z * nz : x * w.ux + z * w.uz; if (line < 0 ? (g < -.02 || g > MOST) : (g < -.05 || g > w.len + .05)) continue;
              const uint32_t p = mix(a, b, r); todo.push_back({{a, p, c}, t.depth + 1}); todo.push_back({{p, b, c}, t.depth + 1}); split = true; } if (split) break; } if (split) break; }
      if (!split) { mine.insert(mine.end(), t.v, t.v + 3); } } }
  std::nth_element(offs.begin(), offs.begin() + offs.size() / 2, offs.end()); const double lift = base || offs.empty() ? 0 : std::max(0., offs[offs.size() / 2]);
  for (size_t i = 0; i + 2 < mine.size(); i += 3) { double cx = 0, cz = 0; for (int e = 0; e < 3; e++) { cx += m.positions[mine[i + e] * 3] / 3; cz += m.positions[mine[i + e] * 3 + 2] / 3; } uint32_t r[3];
    for (int e = 0; e < 3; e++) { const uint32_t v = r[e] = mine[i + e]; const double x = m.positions[v * 3], z = m.positions[v * 3 + 2], y = m.positions[v * 3 + 1], l = std::max(1e-6, std::hypot(cx - x, cz - z)), k = std::min(.04, l) / l; double g = S.want(x + (cx - x) * k, z + (cz - z) * k, H, low); if (std::isnan(g)) continue;
      g += base ? (covered(x, z) ? -.04 : 0) : lift; if (g - y < LEAST) continue; auto it = up.find(v); if (it == up.end()) { const uint32_t q = mix(v, v, 0); m.positions[q * 3 + 1] = g; if (nor) { m.normals[q * 3] = 0; m.normals[q * 3 + 1] = 1; m.normals[q * 3 + 2] = 0; } it = up.emplace(v, q).first; n++; } r[e] = it->second; }
    out.insert(out.end(), r, r + 3); }
  m.indices.assign(out.begin(), out.end()); return n;
}
template <class TB, class CT, class L, class B> void tile(TB& T, CT& c, const L& lies, const B& bare) {
  static const bool off = std::getenv("GP_NOQUAYFILL") != nullptr; if (!ON || off || !quaycut::on()) return; Set S; const double x0 = T.tx * c.TILE, z0 = T.tz * c.TILE, r = MOST + 1; auto& t = *c.terrain; const auto H = [&](double x, double z) { return t.heightAt(x, z); };
  for (const QuayWall& w : c.quayWalls) { if (w.found || !w.parapet || *w.parapet <= 0 || std::max(w.ax, w.bx) < x0 - r || std::min(w.ax, w.bx) > x0 + c.TILE + r || std::max(w.az, w.bz) < z0 - r || std::min(w.az, w.bz) > z0 + c.TILE + r) continue; const double l = std::hypot(w.bx - w.ax, w.bz - w.az); if (l < .2) continue;
    const double ux = (w.bx - w.ax) / l, uz = (w.bz - w.az) / l, nx = uz, nz = -ux; const bool street = w.top - w.low >= quaycut::LOW_MOST; const double e = std::min(.3, l / 3);
    W q{w.ax, w.az, ux, uz, l, quaycut::topAt(H, w.top, w.ax + ux * e, w.az + uz * e, nx, nz, street), quaycut::topAt(H, w.top, w.bx - ux * e, w.bz - uz * e, nx, nz, street), false}; if (std::max(q.ta, q.tb) < w.low + quaycut::HOLDS) continue;
    for (double s : {.05, .35, .65, .95}) for (double d : {.4, 1., 1.6}) q.strip |= H(w.ax + ux * l * s + nx * d, w.az + uz * l * s + nz * d) < q.ta + (q.tb - q.ta) * s - SUNK;
    const uint32_t k = (uint32_t)S.f.size(); S.f.push_back(q); for (int a = (int)std::floor((std::min(w.ax, w.bx) - r) / Set::C); a <= (int)std::floor((std::max(w.ax, w.bx) + r) / Set::C); a++) for (int b = (int)std::floor((std::min(w.az, w.bz) - r) / Set::C); b <= (int)std::floor((std::max(w.az, w.bz) + r) / Set::C); b++) S.at[Set::key(a, b)].push_back(k); }
  if (S.f.empty()) return;
  for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (auto* l = c.edgesIn.find(CT::key(T.tx + a, T.tz + b))) for (const auto& e : *l) if (e.kind == "steps") for (size_t i = 0; i + 3 < e.points.size(); i += 2) S.steps.push_back({(double)e.points[i], (double)e.points[i + 1], (double)e.points[i + 2], (double)e.points[i + 3], std::max(e.width, 2.4) / 2 + ROOM});
  const auto low = [&](double x, double z, double top) { const auto g = c.grade.deckAt(x, z); return g && *g < top - .5; };   // (the carriageway itself: its level reaches a metre or two beyond it)
  size_t n = 0;
  for (auto& m : T.meshes) if (lies(m) && !m.b.indices.empty() && m.mat.find(":layer:corridor") == std::string::npos) n += mesh(m.b, S, bare(m), H, low);
  static const bool say = std::getenv("QUAYFILL_LOG") != nullptr; if (say) { size_t st = 0; for (const W& w : S.f) st += w.strip; std::printf("[quayfill] %s: %zu walls, %zu with a strip, %zu corners raised\n", T.k.c_str(), S.f.size(), st, n); }
}
}  // namespace quayfill
}  // namespace geo
