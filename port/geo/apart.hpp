// apart.hpp — no two faces fight for the same place (port only). The TypeScript game dropped such faces from its landmarks (render/landmarks/coplanar.ts, never ported until now) and drew the ground in groups, each over
// the last. One rule here, for houses and landmarks: of two faces that look the same way within GAP of one plane and overlap, the lesser gives way. It goes when the others hide it and it says nothing of its own (the same
// colour and stuff), else it steps out in front by STEP. And a model's paving (faces on the ground, looking up) keeps its order but lies over the street's own layers: settleGround. tests/flicker_check.cpp counts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo {
namespace apart {
TUNE(bool, ON, true);
TUNE(double, GAP, 0.012);        // nearer than this two faces fight
TUNE(double, STEP, 0.02);        // ... and so much the lesser one steps out
TUNE(double, LEAST_M2, 0.0008);  // an overlap smaller than this is nobody's business
TUNE(double, COVERED, 0.985);
TUNE(int, ROUNDS, 4);
TUNE(double, WORK, 12e6);         // so many looks at a neighbour one mesh may cost in all its rounds (about .1 microsecond each); past it only faces larger than WORK_M2 are still asked about
TUNE(double, WORK_M2, 0.25);
TUNE(double, MANY, 250000);      // a mesh of more faces than this (the Louvre: 1.2 million, 3.8 s on a busy machine) is asked only about those larger than MANY_M2
TUNE(double, MANY_M2, 0.03);
TUNE(double, SAME, 0.03);        // colours nearer than this are one
TUNE(double, PAVE_FROM, -0.06);  // a model's paving: what lies between this
TUNE(double, PAVE_TO, 0.45);     // ... and this over the ground
TUNE(double, PAVE_OVER, 0.18);   // is laid between here and PAVE_TO (the street's pavement lies .15 over the ground)
TUNE(double, PAVE_KNEE, 0.12);   // what lay up to here (nearly all of it)
TUNE(double, PAVE_NEAR, 0.27);   // ... comes no higher than this
TUNE(double, PAVE_EDGE, 2.5);    // long edges of it are cut where they leave the ground by more than PAVE_OFF
TUNE(double, PAVE_OFF, 0.02);
constexpr int PAVE_POLISHED = 3, PAVE_STONES = 22;   // surfaceTag granite, setts
constexpr double CELL = 5, SLAB = 0.1;

struct Face { uint32_t mesh, t; double n[3], p[9], area; double lo[3], hi[3]; uint32_t own; };
struct Count { double looks = 0; double fights = 0; long pairs = 0, faces = 0, gone = 0, moved = 0; double at[3] = {0, 0, 0}, worst = 0; };   // fights: m2 of overlap; at: the largest one

/** the overlap of b with a, seen along a's normal: its area, and how far apart the two planes are there */
inline double overlap(const Face& a, const Face& b, double& gap) {
  const int k = std::fabs(a.n[0]) > .9 ? 1 : 0; double e[3] = {0, 0, 0}; e[k] = 1; double u[3] = {e[1] * a.n[2] - e[2] * a.n[1], e[2] * a.n[0] - e[0] * a.n[2], e[0] * a.n[1] - e[1] * a.n[0]}; const double l = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); for (double& v : u) v /= l;
  const double w[3] = {a.n[1] * u[2] - a.n[2] * u[1], a.n[2] * u[0] - a.n[0] * u[2], a.n[0] * u[1] - a.n[1] * u[0]};
  using Q = std::array<double, 3>; const auto flat = [&](const double* p) { const double d[3] = {p[0] - a.p[0], p[1] - a.p[1], p[2] - a.p[2]}; return Q{d[0] * u[0] + d[1] * u[1] + d[2] * u[2], d[0] * w[0] + d[1] * w[1] + d[2] * w[2], d[0] * a.n[0] + d[1] * a.n[1] + d[2] * a.n[2]}; };
  Q A[3], poly[2][10]; for (int i = 0; i < 3; i++) A[i] = flat(a.p + 3 * i), poly[0][i] = flat(b.p + 3 * i); int n = 3, cur = 0;
  const double turn = (A[1][0] - A[0][0]) * (A[2][1] - A[0][1]) - (A[1][1] - A[0][1]) * (A[2][0] - A[0][0]) < 0 ? -1 : 1;
  for (int i = 0; i < 3 && n; i++) { const Q &p = A[i], &q = A[(i + 1) % 3]; const double dx = q[0] - p[0], dy = q[1] - p[1]; int m = 0; const auto side = [&](const Q& v) { return turn * (dx * (v[1] - p[1]) - dy * (v[0] - p[0])); };
    for (int j = 0; j < n; j++) { const Q &s = poly[cur][j], &t = poly[cur][(j + 1) % n]; const double ds = side(s), dt = side(t); if (ds >= 0) poly[1 - cur][m++] = s; if ((ds > 0 && dt < 0) || (ds < 0 && dt > 0)) { const double f = ds / (ds - dt); poly[1 - cur][m++] = {s[0] + (t[0] - s[0]) * f, s[1] + (t[1] - s[1]) * f, s[2] + (t[2] - s[2]) * f}; } }
    cur = 1 - cur; n = m; }
  if (n < 3) return 0; double S = 0; gap = 0; for (int j = 0; j < n; j++) { const Q &s = poly[cur][j], &t = poly[cur][(j + 1) % n]; S += s[0] * t[1] - t[0] * s[1]; gap += s[2] / n; }
  return std::fabs(S) / 2;
}

inline thread_local double SPENT = 0;   // looks so far in this settle()
inline thread_local double CLOSE = 0;   // > 0: this instead of GAP, for the second look after the relief's carriers (12 mm before their walls on purpose)
struct Pair { uint32_t a, b; double m2; };
/** the cells (CELL wide) a face reaches: `go(key)` until it says true */
template <class Go> inline bool cells(const Face& f, const Go& go) {
  int a[3], b[3]; for (int q = 0; q < 3; q++) a[q] = (int)std::floor((f.lo[q] - .1) / CELL), b[q] = (int)std::floor((f.hi[q] + .1) / CELL);
  for (int x = a[0]; x <= b[0]; x++) for (int y = a[1]; y <= b[1]; y++) for (int z = a[2]; z <= b[2]; z++) if (go((uint64_t)(x & 0x1fffff) << 42 | (uint64_t)(y & 0x1fffff) << 21 | (uint64_t)(z & 0x1fffff))) return true;
  return false;
}
inline bool touches(const Face& f, const std::unordered_set<uint64_t>& hot) { return cells(f, [&](uint64_t k) { return hot.count(k) > 0; }); }
/** every pair of faces that fight. `own(mesh, corner)`: whose face it is */
inline std::vector<Pair> fights(const std::vector<MeshBuilder*>& ms, std::vector<Face>& F, Count& c, const std::function<uint32_t(uint32_t, uint32_t)>& own = {}, const std::unordered_set<uint64_t>* hot = nullptr) {
  const double GAP_ = CLOSE > 0 ? CLOSE : GAP; F.clear(); size_t total = 0; for (auto* m : ms) total += m->indices.size() / 3; F.reserve(total); std::unordered_map<uint64_t, uint32_t> first; first.reserve(total * 2); std::vector<uint32_t> face, next; face.reserve(total * 2); next.reserve(total * 2);
  std::vector<Pair> out; const auto mix = [](uint64_t h, int64_t v) { h ^= (uint64_t)v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdull; };
  for (uint32_t mi = 0; mi < ms.size(); mi++) { const MeshBuilder& m = *ms[mi];
    for (uint32_t t = 0; t + 2 < m.indices.size(); t += 3) {
      Face f; f.mesh = mi; f.t = t; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) f.p[k * 3 + q] = m.positions[m.indices[t + k] * 3 + q];
      const double ux = f.p[3] - f.p[0], uy = f.p[4] - f.p[1], uz = f.p[5] - f.p[2], vx = f.p[6] - f.p[0], vy = f.p[7] - f.p[1], vz = f.p[8] - f.p[2]; f.n[0] = uy * vz - uz * vy; f.n[1] = uz * vx - ux * vz; f.n[2] = ux * vy - uy * vx;
      const double L = std::sqrt(f.n[0] * f.n[0] + f.n[1] * f.n[1] + f.n[2] * f.n[2]); if (!(L > 2 * LEAST_M2)) continue; const double* dn = &m.normals[m.indices[t] * 3]; const double s = (f.n[0] * dn[0] + f.n[1] * dn[1] + f.n[2] * dn[2] < 0 ? -1 : 1) / L; for (double& v : f.n) v *= s; f.area = L / 2;
      for (int q = 0; q < 3; q++) f.lo[q] = std::min({f.p[q], f.p[3 + q], f.p[6 + q]}), f.hi[q] = std::max({f.p[q], f.p[3 + q], f.p[6 + q]}); f.own = own ? own(mi, m.indices[t]) : 0;
      const uint32_t id = (uint32_t)F.size(); F.push_back(f); c.faces++; if (hot && !touches(f, *hot)) continue; if ((SPENT > WORK && f.area < WORK_M2) || (SPENT >= 0 && (double)total > MANY && f.area < MANY_M2)) continue; uint64_t hn = 7; for (double v : f.n) hn = mix(hn, std::lround(v * 24)); std::array<uint32_t, 24> met; int nm = 0;
      const int a0 = (int)std::floor(f.lo[0] / CELL), a1 = (int)std::floor(f.hi[0] / CELL), b0 = (int)std::floor(f.lo[1] / CELL), b1 = (int)std::floor(f.hi[1] / CELL), c0 = (int)std::floor(f.lo[2] / CELL), c1 = (int)std::floor(f.hi[2] / CELL); if ((double)(a1 - a0 + 1) * (b1 - b0 + 1) * (c1 - c0 + 1) > 40000) continue;
      for (int a = a0; a <= a1; a++) for (int b = b0; b <= b1; b++) for (int e = c0; e <= c1; e++) {
        const double cx = (a + .5) * CELL, cy = (b + .5) * CELL, cz = (e + .5) * CELL, d = (f.p[0] - cx) * f.n[0] + (f.p[1] - cy) * f.n[1] + (f.p[2] - cz) * f.n[2]; if (std::fabs(d) > CELL * (std::fabs(f.n[0]) + std::fabs(f.n[1]) + std::fabs(f.n[2])) / 2 + .02) continue;
        const int64_t s0 = (int64_t)std::floor(d / SLAB); const int64_t s1 = d / SLAB - (double)s0 > .5 ? s0 + 1 : s0 - 1;   // (its own slab and the nearer neighbour: a pair within GAP meets in one of them)
        for (int64_t sl : {s0, s1}) { const uint64_t h = mix(mix(mix(mix(hn, a), b), e), sl); auto [it, fresh] = first.try_emplace(h, UINT32_MAX);
          for (uint32_t q = it->second; q != UINT32_MAX; q = next[q]) { SPENT++; const uint32_t o = face[q]; if (o == id) continue; const Face& g = F[o]; bool apart_ = false; for (int k = 0; k < 3; k++) apart_ = apart_ || g.lo[k] > f.hi[k] + GAP_ || g.hi[k] < f.lo[k] - GAP_; if (apart_) continue; if (g.n[0] * f.n[0] + g.n[1] * f.n[1] + g.n[2] * f.n[2] < .9995) continue;
            bool had = false; for (int k = 0; k < std::min(nm, 24) && !had; k++) had = met[(size_t)k] == o; if (had) continue; double gap = 0; const double m2 = overlap(f, g, gap); if (m2 < LEAST_M2 || std::fabs(gap) > GAP_) continue; if (nm >= 24) { bool d2 = false; for (size_t k = out.size(); k-- > 0 && out[k].b == id && !d2;) d2 = out[k].a == o; if (d2) continue; }
            met[(size_t)(nm++ % 24)] = o; if (nm > 24) nm = 24; out.push_back({o, id, m2}); c.pairs++; c.fights += m2; if (m2 > c.worst) { c.worst = m2; for (int k = 0; k < 3; k++) c.at[k] = (f.p[k] + f.p[3 + k] + f.p[6 + k]) / 3; } }
          face.push_back(id); next.push_back(it->second); it->second = (uint32_t)face.size() - 1; }
      }
    } }
  c.looks = SPENT; return out;
}

/** one round of the rule. `keep`: the index ranges must stay as they are (a model in pieces): a face that goes becomes a point */
inline Count round(const std::vector<MeshBuilder*>& ms, bool keep, const std::function<uint32_t(uint32_t, uint32_t)>& own, std::unordered_set<uint64_t>& hot, bool again) {
  Count c; if (!ON) return c; std::vector<Face> F; const std::vector<Pair> P = fights(ms, F, c, own, again ? &hot : nullptr); hot.clear(); if (P.empty()) return c;
  // faces that share corners in one plane move together
  std::vector<uint32_t> up(F.size()); std::iota(up.begin(), up.end(), 0u); const auto root = [&](uint32_t i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; };
  std::vector<size_t> base(ms.size() + 1, 0); for (size_t i = 0; i < ms.size(); i++) base[i + 1] = base[i] + ms[i]->positions.size() / 3; std::vector<uint32_t> head(base.back(), UINT32_MAX), nxt(F.size() * 3);   // corner -> its faces
  for (uint32_t i = 0; i < F.size(); i++) { const MeshBuilder& m = *ms[F[i].mesh]; for (uint32_t k = 0; k < 3; k++) { uint32_t& h = head[base[F[i].mesh] + m.indices[F[i].t + k]]; for (uint32_t q = h; q != UINT32_MAX; q = nxt[q]) { const uint32_t o = q / 3; if (F[o].n[0] * F[i].n[0] + F[o].n[1] * F[i].n[1] + F[o].n[2] * F[i].n[2] > .9999) up[root(i)] = root(o); } nxt[i * 3 + k] = h; h = i * 3 + k; } }
  std::vector<double> size(F.size(), 0); for (uint32_t i = 0; i < F.size(); i++) size[root(i)] += F[i].area;
  const auto lesser = [&](uint32_t a, uint32_t b) { if (F[a].own != F[b].own) return F[a].own > F[b].own ? a : b; const uint32_t ra = root(a), rb = root(b); if (ra == rb) return std::max(a, b); if (std::fabs(size[ra] - size[rb]) > 1e-4 * std::max(size[ra], size[rb])) return size[ra] < size[rb] ? a : b; return ra > rb ? a : b; };
  const auto same = [&](const Face& a, const Face& b) { if (a.mesh != b.mesh && ms.size() > 1 && !own) return false; const auto &A = *ms[a.mesh], &B = *ms[b.mesh]; const uint32_t i = A.indices[a.t], j = B.indices[b.t]; for (int k = 0; k < 4; k++) if (std::fabs(A.colors[i * 4 + k] - B.colors[j * 4 + k]) > (k == 3 ? .004 : SAME)) return false; const double u = A.uvs[i * 2], v = B.uvs[j * 2]; return (u < -90) == (v < -90) && (u > -90 || std::fabs(u - v) < .5); };
  std::vector<double> hid(F.size(), 0); std::vector<std::pair<uint32_t, uint32_t>> under; for (const Pair& p : P) { const uint32_t l = lesser(p.a, p.b), g = l == p.a ? p.b : p.a; under.push_back({l, g}); if (F[l].own != F[g].own || same(F[l], F[g])) hid[l] += p.m2; }
  std::vector<char> gone(F.size(), 0); for (uint32_t i = 0; i < F.size(); i++) if (hid[i] >= COVERED * F[i].area) gone[i] = 1, c.gone++;
  std::map<uint32_t, int> level; for (int pass = 0; pass < 4; pass++) for (auto& [l, g] : under) if (!gone[l] && !gone[g]) { const uint32_t a = root(l), b = root(g); if (a == b) continue; const int want = (level.count(b) ? level[b] : 0) + 1; if (want <= 4 && level[a] < want) level[a] = want; }
  // (a corner that moves with one plane may belong to another: it gives by a finger's breadth there)
  std::unordered_map<uint64_t, char> done; for (uint32_t i = 0; i < F.size(); i++) { const auto it = level.find(root(i)); if (gone[i] || it == level.end() || !it->second) continue; MeshBuilder& m = *ms[F[i].mesh]; c.moved++; cells(F[i], [&](uint64_t k) { hot.insert(k); return false; }); for (int k = 0; k < 3; k++) { const uint32_t v = m.indices[F[i].t + k]; if (!done.try_emplace((uint64_t)F[i].mesh << 32 | v, 1).second) continue; for (int q = 0; q < 3; q++) m.positions[v * 3 + q] += F[i].n[q] * STEP * it->second; } }
  if (c.gone) { for (uint32_t i = 0; i < F.size(); i++) if (gone[i]) { auto& x = ms[F[i].mesh]->indices; x[F[i].t + 1] = x[F[i].t + 2] = x[F[i].t]; }
    if (!keep) for (auto* m : ms) { size_t w = 0; auto& x = m->indices; for (size_t t = 0; t + 2 < x.size(); t += 3) if (x[t] != x[t + 1] || x[t] != x[t + 2]) { x[w] = x[t]; x[w + 1] = x[t + 1]; x[w + 2] = x[t + 2]; w += 3; } x.resize(w); } }
  return c;
}

/** the rule: what stepped out may meet what stood in front already, so it is asked again while anything fights */
inline Count settle(const std::vector<MeshBuilder*>& ms, bool keep = false, const std::function<uint32_t(uint32_t, uint32_t)>& own = {}) {
  SPENT = 0; std::unordered_set<uint64_t> hot; Count c = round(ms, keep, own, hot, false); for (int i = 1; i < ROUNDS; i++) { if (!c.gone && !c.moved) break; const Count d = round(ms, keep, own, hot, true); c.gone += d.gone; c.moved += d.moved; c.looks = d.looks; if (d.pairs == 0 || (!d.gone && !d.moved)) break; }
  return c;
}

/** once more when finish and relief have laid their thin carriers: what lies within 4 mm there */
TUNE(double, GAP_CARRIERS, 0.004);
inline Count settleCarriers(MeshBuilder& m, bool keep) { CLOSE = GAP_CARRIERS; const Count c = settle({&m}, keep); CLOSE = 0; return c; }

/** the houses of a tile, all styles together: whose a face is, its foot and seed say (uvs2) */
inline Count houses(std::map<std::string, MeshBuilder>& by, bool count = false) {
  std::vector<MeshBuilder*> ms; for (auto& kv : by) if (!kv.second.indices.empty()) ms.push_back(&kv.second); const auto own = [&](uint32_t m, uint32_t v) -> uint32_t { const auto& u = ms[m]->uvs2; if (u.size() < v * 2 + 2) return m; const uint64_t a = (uint64_t)(int64_t)std::llround(u[v * 2] * 512) * 0x9e3779b97f4a7c15ull ^ (uint64_t)(int64_t)std::llround((u[v * 2 + 1] - std::floor(u[v * 2 + 1])) * 65536) * 0xc2b2ae3d27d4eb4full; return (uint32_t)(a >> 32) | 1; };
  if (!count) return settle(ms, false, own); Count c; std::vector<Face> F; fights(ms, F, c, own); return c;
}

/** a model's paving over the street's layers. `over(x, z)`: the ground there in the model's own height. Returns the square metres laid higher */
/** is this place a carriageway? nothing is laid higher there: the wheels go by the road's own height. Set by who builds the models (godot/src/ground_port.h) */
inline thread_local std::function<bool(double, double)> ROAD;
inline double settleGround(MeshBuilder& m, const std::function<double(double, double)>& over, const std::function<bool(double, double)>& road = {}, bool cuts = true) {
  if (!ON) return 0; const auto low = [&](uint32_t v, double& o) { o = m.positions[v * 3 + 1] - over(m.positions[v * 3], m.positions[v * 3 + 2]); return o > PAVE_FROM && o < PAVE_TO && !(road && road(m.positions[v * 3], m.positions[v * 3 + 2])); }; const auto flat = [&](size_t t) { for (int k = 0; k < 3; k++) if (m.normals[m.indices[t + k] * 3 + 1] < .9) return false; return true; };
  std::vector<uint32_t> pave, rest; double m2 = 0; bool lies = false; for (size_t t = 0; t + 2 < m.indices.size(); t += 3) { double o[3]; bool p = flat(t); for (int k = 0; k < 3 && p; k++) p = low(m.indices[t + k], o[k]); auto& to = p ? pave : rest; to.insert(to.end(), m.indices.begin() + t, m.indices.begin() + t + 3); if (!p) continue;
    const double *a = &m.positions[m.indices[t] * 3], *b = &m.positions[m.indices[t + 1] * 3], *c = &m.positions[m.indices[t + 2] * 3]; const double s = std::fabs((b[0] - a[0]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[0] - a[0])) / 2; if (std::min({o[0], o[1], o[2]}) < PAVE_OVER - .01) m2 += s, lies = true; }
  if (!lies) return 0;
  const auto lift = [&](double o) { return o < PAVE_KNEE ? PAVE_OVER + (o - PAVE_FROM) * (PAVE_NEAR - PAVE_OVER) / (PAVE_KNEE - PAVE_FROM) : PAVE_NEAR + (o - PAVE_KNEE) * (PAVE_TO - PAVE_NEAR) / (PAVE_TO - PAVE_KNEE); };
  std::vector<char> seen(m.positions.size() / 3, 0); std::vector<double> off(m.positions.size() / 3, 0);
  // what stands on the paving or carries it goes with it: every corner a little off the ground; a wall's foot stays
  // (builders say granite for paving; the polished kind mirrors the sky, and nobody saw it while the street's pavement hid it: out of doors on the ground it is setts)
  for (uint32_t v : pave) if (std::lround(m.colors[v * 4 + 3] * 64) == PAVE_POLISHED) m.colors[v * 4 + 3] = PAVE_STONES / 64.0;
  for (uint32_t v : pave) if (!seen[v]) { double o; if (low(v, o)) { seen[v] = 1; off[v] = lift(o); m.positions[v * 3 + 1] += off[v] - o; } }
  for (uint32_t v : rest) if (!seen[v]) { double o; if (low(v, o) && o > .02) { seen[v] = 1; m.positions[v * 3 + 1] += lift(o) - o; } }
  if (!cuts) return m2;   // (a model in pieces: its index ranges stay)
  { std::unordered_map<uint64_t, int64_t> mid; const auto cut = [&](uint32_t i, uint32_t j) -> int64_t { const uint64_t k = i < j ? (uint64_t)i << 32 | j : (uint64_t)j << 32 | i; if (auto it = mid.find(k); it != mid.end()) return it->second; int64_t r = -1; const double x = (m.positions[i * 3] + m.positions[j * 3]) / 2, z = (m.positions[i * 3 + 2] + m.positions[j * 3 + 2]) / 2, L = std::hypot(m.positions[i * 3] - m.positions[j * 3], m.positions[i * 3 + 2] - m.positions[j * 3 + 2]);
      if (L > PAVE_EDGE) { const double y = over(x, z) + (off[i] + off[j]) / 2; bool leaves = std::fabs(y - (m.positions[i * 3 + 1] + m.positions[j * 3 + 1]) / 2) > PAVE_OFF; for (double u : {.25, .75}) leaves = leaves || std::fabs(over(m.positions[i * 3] + (m.positions[j * 3] - m.positions[i * 3]) * u, m.positions[i * 3 + 2] + (m.positions[j * 3 + 2] - m.positions[i * 3 + 2]) * u) + off[i] + (off[j] - off[i]) * u - m.positions[i * 3 + 1] - (m.positions[j * 3 + 1] - m.positions[i * 3 + 1]) * u) > PAVE_OFF;
        if (leaves) { r = (int64_t)(m.positions.size() / 3); const auto mean = [&](std::vector<double>& v, size_t n) { if (v.size() < (size_t)r * n) return; for (size_t q = 0; q < n; q++) { const double a = v[i * n + q], b = v[j * n + q]; v.push_back((a + b) / 2); } }; mean(m.positions, 3); mean(m.normals, 3); mean(m.uvs, 2); mean(m.colors, 4); if (!m.uvs2.empty()) mean(m.uvs2, 2); m.positions[(size_t)r * 3 + 1] = y; off.push_back((off[i] + off[j]) / 2); } }
      mid[k] = r; return r; };
    for (int pass = 0; pass < 4; pass++) { std::vector<uint32_t> nx; bool any = false; for (size_t t = 0; t + 2 < pave.size(); t += 3) { const uint32_t v[3] = {pave[t], pave[t + 1], pave[t + 2]}; int64_t e[3]; int n = 0; for (int k = 0; k < 3; k++) n += (e[k] = cut(v[k], v[(k + 1) % 3])) >= 0; const auto put = [&](int64_t a, int64_t b, int64_t c) { nx.push_back((uint32_t)a); nx.push_back((uint32_t)b); nx.push_back((uint32_t)c); };
        if (!n) { put(v[0], v[1], v[2]); continue; } any = true; if (n == 3) { put(v[0], e[0], e[2]); put(e[0], v[1], e[1]); put(e[2], e[1], v[2]); put(e[0], e[1], e[2]); continue; }
        for (int k = 0; k < 3; k++) { const int a = k, b = (k + 1) % 3, c = (k + 2) % 3; if (n == 1 && e[a] >= 0) { put(v[a], e[a], v[c]); put(e[a], v[b], v[c]); break; } if (n == 2 && e[a] >= 0 && e[b] >= 0) { put(e[a], v[b], e[b]); put(v[a], e[a], e[b]); put(v[a], e[b], v[c]); break; } } }
      pave.swap(nx); if (!any) break; } }
  // an apron's open edge gets a side down to the ground (corners compared by place: each quad has its own)
  { const auto pl = [&](uint32_t v) { return ((uint64_t)(int64_t)std::llround(m.positions[v * 3] * 200) * 0x9e3779b97f4a7c15ull) ^ ((uint64_t)(int64_t)std::llround(m.positions[v * 3 + 2] * 200) * 0xc2b2ae3d27d4eb4full); }; std::map<std::pair<uint64_t, uint64_t>, std::pair<int, std::array<uint32_t, 3>>> ed;
    for (size_t t = 0; t + 2 < pave.size(); t += 3) for (int k = 0; k < 3; k++) { const uint32_t a = pave[t + k], b = pave[t + (k + 1) % 3]; const uint64_t p = pl(a), q = pl(b); if (p == q) continue; auto& e = ed[{std::min(p, q), std::max(p, q)}]; e.first++; e.second = {a, b, pave[t + (k + 2) % 3]}; }
    const bool u2 = !m.uvs2.empty(); for (auto& [k, e] : ed) { if (e.first != 1) continue; const uint32_t a = e.second[0], b = e.second[1], c = e.second[2]; const V3 A{m.positions[a * 3], m.positions[a * 3 + 1], m.positions[a * 3 + 2]}, B{m.positions[b * 3], m.positions[b * 3 + 1], m.positions[b * 3 + 2]}; const double L = std::hypot(B[0] - A[0], B[2] - A[2]); if (L < .05) continue; double nx = (B[2] - A[2]) / L, nz = -(B[0] - A[0]) / L; const bool flip = nx * (m.positions[c * 3] - A[0]) + nz * (m.positions[c * 3 + 2] - A[2]) > 0; if (flip) nx = -nx, nz = -nz;
      const uint32_t s = (uint32_t)(m.positions.size() / 3); for (int i = 0; i < 4; i++) { const uint32_t f = i == 0 || i == 3 ? a : b; const V3& P = f == a ? A : B; m.positions.insert(m.positions.end(), {P[0], i < 2 ? P[1] : std::min(P[1] - .02, over(P[0], P[2]) - .05), P[2]}); m.normals.insert(m.normals.end(), {nx, 0, nz}); for (int q = 0; q < 2; q++) { const double v = m.uvs[f * 2 + q]; m.uvs.push_back(v); } for (int q = 0; q < 4; q++) { const double v = m.colors[f * 4 + q]; m.colors.push_back(v); } if (u2) for (int q = 0; q < 2; q++) { const double v = m.uvs2[f * 2 + q]; m.uvs2.push_back(v); } }
      // (backs are culled: wound against the normal, as every builder's quad is)
      const double w = (B[0] - A[0]) * nz - (B[2] - A[2]) * nx; if (w > 0) rest.insert(rest.end(), {s, s + 1, s + 2, s, s + 2, s + 3}); else rest.insert(rest.end(), {s, s + 2, s + 1, s, s + 3, s + 2}); } }
  rest.insert(rest.end(), pave.begin(), pave.end()); m.indices.swap(rest); return m2;
}
}  // namespace apart
}  // namespace geo
