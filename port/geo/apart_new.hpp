// apart.hpp — no two faces fight for the same place (port only). The TypeScript game dropped such faces from its landmarks (render/landmarks/coplanar.ts, never ported until now) and drew the ground in groups, each over
// the last. One rule here, for houses and landmarks: of two faces that look the same way within GAP of one plane and overlap, the lesser gives way. It goes when the others hide it and it says nothing of its own (the same
// colour and stuff), else it steps out in front by STEP. And a model's paving (faces on the ground, looking up) keeps its order but lies over the street's own layers: settleGround. tests/flicker_check.cpp counts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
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
TUNE(double, MANY, 250000);      // a mesh of more faces than this (the Louvre: 1.2 million) is asked only about those larger than MANY_M2 (a hand's breadth; what is left so: tests/apart_left.cpp)
TUNE(double, MANY_M2, 0.01);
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
constexpr int GRIDS = 3; constexpr double GRID[GRIDS] = {1, 6, 36}, THIN = 0.05;

struct Face { uint32_t mesh, t, own, seen; float n[3], area, lo[3], hi[3]; };   // seen: the last one that looked at it
struct Count { double looks = 0; double fights = 0; long pairs = 0, faces = 0, gone = 0, moved = 0; double at[3] = {0, 0, 0}, worst = 0; };   // fights: m2 of overlap; at: the largest one
inline int64_t down(double v) { const int64_t i = (int64_t)v; return i - (v < (double)i); }
using Meshes = std::vector<MeshBuilder*>;

inline void corners(const MeshBuilder& m, uint32_t t, double* p) { const double* P = m.positions.data(); const uint32_t* v = &m.indices[t]; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) p[k * 3 + q] = P[(size_t)v[k] * 3 + q]; }
/** do they only touch? seen along the axis the plane faces most: an edge of one with all of the other beyond it (nearly every pair of neighbours in a wall ends here) */
inline bool beside(const double* a, const double* b, const float* n) {
  const int k = std::fabs(n[0]) > std::fabs(n[1]) ? (std::fabs(n[0]) > std::fabs(n[2]) ? 0 : 2) : (std::fabs(n[1]) > std::fabs(n[2]) ? 1 : 2), u = (k + 1) % 3, w = (k + 2) % 3;
  for (int s = 0; s < 2; s++) { const double *A = s ? b : a, *B = s ? a : b; for (int i = 0; i < 3; i++) { const double *p = A + 3 * i, *q = A + 3 * ((i + 1) % 3), *r = A + 3 * ((i + 2) % 3); const double dx = q[u] - p[u], dy = q[w] - p[w], e = 1e-5 * (std::fabs(dx) + std::fabs(dy)); const double in = dx * (r[w] - p[w]) - dy * (r[u] - p[u]), sg = in < 0 ? -1 : 1; bool out = true;
      for (int j = 0; j < 3 && out; j++) out = sg * (dx * (B[3 * j + w] - p[w]) - dy * (B[3 * j + u] - p[u])) <= e; if (out) return true; } }
  return false;
}
/** the overlap of b with a, seen along a's normal: its area, and how far apart the two planes are there */
inline double overlap(const double* a, const double* b, const float* nf, double& gap) {
  const double nl = std::sqrt((double)nf[0] * nf[0] + (double)nf[1] * nf[1] + (double)nf[2] * nf[2]), N[3] = {nf[0] / nl, nf[1] / nl, nf[2] / nl};
  const int k = std::fabs(N[0]) > .9 ? 1 : 0; double e[3] = {0, 0, 0}; e[k] = 1; double u[3] = {e[1] * N[2] - e[2] * N[1], e[2] * N[0] - e[0] * N[2], e[0] * N[1] - e[1] * N[0]}; const double l = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); for (double& v : u) v /= l;
  const double w[3] = {N[1] * u[2] - N[2] * u[1], N[2] * u[0] - N[0] * u[2], N[0] * u[1] - N[1] * u[0]};
  using Q = std::array<double, 3>; const auto flat = [&](const double* p) { const double d[3] = {p[0] - a[0], p[1] - a[1], p[2] - a[2]}; return Q{d[0] * u[0] + d[1] * u[1] + d[2] * u[2], d[0] * w[0] + d[1] * w[1] + d[2] * w[2], d[0] * N[0] + d[1] * N[1] + d[2] * N[2]}; };
  Q A[3], poly[2][10]; for (int i = 0; i < 3; i++) A[i] = flat(a + 3 * i), poly[0][i] = flat(b + 3 * i); int n = 3, cur = 0;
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


inline uint64_t turnKey(const float* n) { return (uint64_t)(int)(n[0] * 24.f + 64.5f) << 16 | (uint64_t)(int)(n[1] * 24.f + 64.5f) << 8 | (uint64_t)(int)(n[2] * 24.f + 64.5f); }
inline uint64_t mix(uint64_t h, uint64_t v) { h = (h ^ v) * 0xff51afd7ed558ccdull; return h ^ (h >> 32); }
inline uint64_t cellKey(int64_t x, int64_t y, int64_t z, int g) { return (uint64_t)(x & 0xfffff) << 44 | (uint64_t)(y & 0xfffff) << 24 | (uint64_t)(z & 0xfffff) << 4 | (uint64_t)g; }
/** normal, size and box of a face; false: too small to ask about */
inline bool measure(const MeshBuilder& m, Face& f) {
  double p[9]; corners(m, f.t, p); const double ux = p[3] - p[0], uy = p[4] - p[1], uz = p[5] - p[2], vx = p[6] - p[0], vy = p[7] - p[1], vz = p[8] - p[2], n[3] = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx}, L2 = n[0] * n[0] + n[1] * n[1] + n[2] * n[2]; if (!(L2 > 4 * LEAST_M2 * LEAST_M2)) return false;
  const double L = std::sqrt(L2), *dn = &m.normals[(size_t)m.indices[f.t] * 3], s = (n[0] * dn[0] + n[1] * dn[1] + n[2] * dn[2] < 0 ? -1 : 1) / L; for (int q = 0; q < 3; q++) { f.n[q] = (float)(n[q] * s); f.lo[q] = (float)std::min({p[q], p[3 + q], p[6 + q]}); f.hi[q] = (float)std::max({p[q], p[3 + q], p[6 + q]}); } f.area = (float)(L / 2); return true;
}
/** `own(mesh, corner)`: whose face it is */
inline void scan(const Meshes& ms, std::vector<Face>& F, const std::function<uint32_t(uint32_t, uint32_t)>& own) {
  F.clear(); size_t total = 0; for (auto* m : ms) total += m->indices.size() / 3; F.reserve(total);
  for (uint32_t mi = 0; mi < ms.size(); mi++) { const MeshBuilder& m = *ms[mi]; for (uint32_t t = 0; t + 2 < m.indices.size(); t += 3) { Face f; f.mesh = mi; f.t = t; f.seen = UINT32_MAX; if (!measure(m, f)) continue; f.own = own ? own(mi, m.indices[t]) : 0; F.push_back(f); } }
}
/** the planes and CELLs something moved in (hashed: a few too many are asked again, none too few) */
struct Hot { std::vector<uint64_t> bit = std::vector<uint64_t>(16384, 0);
  template <class Go> static bool cells(const Meshes& ms, const Face& f, const Go& go) { const MeshBuilder& m = *ms[f.mesh]; const double* p = &m.positions[(size_t)m.indices[f.t] * 3]; const int64_t s = down((p[0] * f.n[0] + p[1] * f.n[1] + p[2] * f.n[2]) / .25); int a[3], b[3]; for (int q = 0; q < 3; q++) a[q] = (int)down((f.lo[q] - .1) / CELL), b[q] = (int)down((f.hi[q] + .1) / CELL);
    for (int x = a[0]; x <= b[0]; x++) for (int y = a[1]; y <= b[1]; y++) for (int z = a[2]; z <= b[2]; z++) if (go(mix(turnKey(f.n) << 32 | 7, cellKey(x, y, z, 3)), s)) return true; return false; }
  void add(const Meshes& ms, const Face& f) { cells(ms, f, [&](uint64_t h, int64_t s) { for (int64_t k = s - 1; k <= s + 1; k++) { const uint64_t v = mix(h, (uint64_t)k); bit[v >> 6 & 16383] |= 1ull << (v & 63); } return false; }); }
  bool has(const Meshes& ms, const Face& f) const { return cells(ms, f, [&](uint64_t h, int64_t s) { const uint64_t v = mix(h, (uint64_t)s); return (bit[v >> 6 & 16383] >> (v & 63) & 1) != 0; }); } };

/** every pair of faces that fight. A grid by plane in three sizes: the large faces first, each face asks the grids of its own size and up, so a small one never meets a large one twice and a large one never looks through the small */
inline std::vector<Pair> match(const Meshes& ms, std::vector<Face>& F, Count& c, const std::vector<char>* dead = nullptr, const Hot* hot = nullptr) {
  const double GAP_ = CLOSE > 0 ? CLOSE : GAP; std::vector<Pair> out; const uint32_t N = (uint32_t)F.size(); if (!N) return out; for (Face& f : F) f.seen = UINT32_MAX;
  struct Slot { uint32_t key, head; }; std::vector<Slot> tab; size_t mask = 0, used = 0; std::vector<uint32_t> face, next;
  const auto resize = [&](size_t n) { std::vector<Slot> old; old.swap(tab); tab.assign(n, {0, UINT32_MAX}); mask = n - 1; for (const Slot& s : old) if (s.head != UINT32_MAX) { size_t i = s.key & mask; while (tab[i].head != UINT32_MAX) i = (i + 1) & mask; tab[i] = s; } };
  { size_t n = 1024; const size_t w = hot ? N / 8 : (size_t)N * 2; while (n < w) n *= 2; resize(n); face.reserve(hot ? N / 8 : N + N / 4); next.reserve(hot ? N / 8 : N + N / 4); }
  const float least = SPENT >= 0 && N > MANY ? (float)MANY_M2 : 0.f; c.faces += N; std::vector<uint8_t> size(N); std::vector<uint32_t> many(GRIDS, 0); for (uint32_t i = 0; i < N; i++) { const Face& f = F[i]; if ((dead && (*dead)[i]) || f.area < least || (hot && !hot->has(ms, f))) { size[i] = 255; continue; } const float x = std::max({f.hi[0] - f.lo[0], f.hi[1] - f.lo[1], f.hi[2] - f.lo[2]}); int g = 0; while (g < GRIDS - 1 && x > GRID[g]) g++; size[i] = (uint8_t)g; many[(size_t)g]++; }
  std::vector<uint64_t> plane[GRIDS]; for (int g = 1; g < GRIDS; g++) plane[g].assign(1 << 14, 0);   // is there anything of that size in this plane at all? (hashed)
  // who can meet anybody at all? how many pieces (a quad is one) lie in the same plane of the same block; most ornament is alone there and is not asked further
  { std::vector<uint8_t> n(1 << 22, 0); const double S = GRID[1]; const auto each = [&](const Face& f, bool ask, const auto& go) { const double* p = &ms[f.mesh]->positions[(size_t)ms[f.mesh]->indices[f.t] * 3]; const uint64_t hn = turnKey(f.n) << 32 | 7; int a[3], b[3]; for (int q = 0; q < 3; q++) a[q] = (int)down((f.lo[q] - GAP_) / S), b[q] = (int)down((f.hi[q] + GAP_) / S);
      for (int x = a[0]; x <= b[0]; x++) for (int y = a[1]; y <= b[1]; y++) for (int z = a[2]; z <= b[2]; z++) { const double sl = ((p[0] - (x + .5) * S) * f.n[0] + (p[1] - (y + .5) * S) * f.n[1] + (p[2] - (z + .5) * S) * f.n[2]) / THIN; const int64_t s0 = down(sl); const double r = (sl - (double)s0) * THIN, eps = GAP_ + .002; const uint64_t hc = mix(hn, cellKey(x, y, z, 1)); if (go((mix(hc, (uint64_t)s0)) >> 20 & 0x3fffff)) return true; if (ask && (r < eps || r > THIN - eps) && go(mix(hc, (uint64_t)(r < eps ? s0 - 1 : s0 + 1)) >> 20 & 0x3fffff)) return true; } return false; };
    const auto plane0 = [&](const Face& f) { const double* p = &ms[f.mesh]->positions[(size_t)ms[f.mesh]->indices[f.t] * 3]; return (p[0] * f.n[0] + p[1] * f.n[1] + p[2] * f.n[2]) / 4; };
    for (uint32_t i = 0; i < N; i++) { const Face& f = F[i]; if (size[i] == 255) continue; if (size[i] >= 2) { const uint64_t h = mix(turnKey(f.n) << 32 | 7, (uint64_t)down(plane0(f))); plane[2][h >> 6 & 16383] |= 1ull << (h & 63); continue; }
      if (i && F[i - 1].mesh == f.mesh && F[i - 1].t + 3 == f.t && size[i - 1] < 2 && F[i - 1].n[0] * f.n[0] + F[i - 1].n[1] * f.n[1] + F[i - 1].n[2] * f.n[2] > .99999f) { const uint32_t *v = &ms[f.mesh]->indices[f.t]; if (v[0] == v[-3] && (v[1] == v[-1] || v[2] == v[-2])) continue; }   // (the other half of the quad before it)
      each(f, false, [&](uint64_t k) { if (n[k] < 2) n[k]++; return false; }); }
    for (uint32_t i = 0; i < N; i++) { const Face& f = F[i]; if (size[i] >= 2) continue; const double d = plane0(f); const int64_t w = down(d); const uint64_t hn = turnKey(f.n) << 32 | 7; bool some = false; for (int64_t s : {w, d - (double)w < .5 ? w - 1 : w + 1}) { const uint64_t h = mix(hn, (uint64_t)s); some = some || (plane[2][h >> 6 & 16383] >> (h & 63) & 1); }
      if (!some && !each(f, true, [&](uint64_t k) { return n[k] > 1; })) { many[size[i]]--; size[i] = 254; } } }
  double looks = 0;
  for (int own_ = GRIDS - 1; own_ >= 0; own_--) { if (!many[(size_t)own_]) continue; for (uint32_t id = 0; id < N; id++) {
    if (size[id] != own_) continue; Face& f = F[id]; if (SPENT + looks > WORK && f.area < WORK_M2) continue; f.seen = id; double P[9]; corners(*ms[f.mesh], f.t, P); const uint64_t hn = turnKey(f.n) << 32 | 7;
    const double d0 = P[0] * f.n[0] + P[1] * f.n[1] + P[2] * f.n[2]; const int64_t wide = down(d0 / 4);
    for (int g = own_; g < GRIDS; g++) { if (!many[(size_t)g]) continue;
      if (g > own_) { bool some = false; for (int64_t s : {wide, d0 / 4 - (double)wide < .5 ? wide - 1 : wide + 1}) { const uint64_t h = mix(hn, (uint64_t)s); some = some || (plane[g][h >> 6 & 16383] >> (h & 63) & 1); } if (!some) continue; }
      const double S = GRID[g]; int a[3], b[3]; double cells = 1; for (int q = 0; q < 3; q++) a[q] = (int)down((f.lo[q] - GAP_) / S), b[q] = (int)down((f.hi[q] + GAP_) / S), cells *= b[q] - a[q] + 1; if (cells > 40000) continue;
      const double reach = S * (std::fabs(f.n[0]) + std::fabs(f.n[1]) + std::fabs(f.n[2])) / 2 + .02;
      for (int x = a[0]; x <= b[0]; x++) for (int y = a[1]; y <= b[1]; y++) for (int z = a[2]; z <= b[2]; z++) {
        const double d = (P[0] - (x + .5) * S) * f.n[0] + (P[1] - (y + .5) * S) * f.n[1] + (P[2] - (z + .5) * S) * f.n[2]; if (std::fabs(d) > reach) continue;
        const double sl = d / SLAB; const int64_t s0 = down(sl); const double r = (sl - (double)s0) * SLAB, eps = GAP_ + .002; const uint64_t hc = mix(hn, cellKey(x, y, z, g)); const int64_t s1 = r < eps ? s0 - 1 : r > SLAB - eps ? s0 + 1 : s0;
        for (int two = 0; two < (s1 == s0 ? 1 : 2); two++) { const uint32_t key = (uint32_t)mix(hc, two ? s1 : s0); size_t i = key & mask; while (tab[i].head != UINT32_MAX && tab[i].key != key) i = (i + 1) & mask;
          for (uint32_t q = tab[i].head; q != UINT32_MAX; q = next[q]) { looks++; const uint32_t o = face[q]; Face& G = F[o]; if (G.seen == id) continue; G.seen = id; if (G.lo[0] > f.hi[0] + GAP_ || G.hi[0] < f.lo[0] - GAP_ || G.lo[1] > f.hi[1] + GAP_ || G.hi[1] < f.lo[1] - GAP_ || G.lo[2] > f.hi[2] + GAP_ || G.hi[2] < f.lo[2] - GAP_) continue;
            if (G.n[0] * f.n[0] + G.n[1] * f.n[1] + G.n[2] * f.n[2] < .9995f) continue; double B[9]; corners(*ms[G.mesh], G.t, B); if (beside(P, B, f.n)) continue; double gap = 0; const double m2 = overlap(P, B, f.n, gap); if (m2 < LEAST_M2 || std::fabs(gap) > GAP_) continue;
            out.push_back({std::min(o, id), std::max(o, id), m2}); c.pairs++; c.fights += m2; if (m2 > c.worst) { c.worst = m2; for (int k = 0; k < 3; k++) c.at[k] = (P[k] + P[3 + k] + P[6 + k]) / 3; } }
          if (!two && g == own_) { if (tab[i].head == UINT32_MAX) { tab[i].key = key; used++; } face.push_back(id); next.push_back(tab[i].head); tab[i].head = (uint32_t)face.size() - 1; if (used * 10 > tab.size() * 7) resize(tab.size() * 2); } }
      } }
    if (own_) { const uint64_t h = mix(hn, (uint64_t)wide); plane[own_][h >> 6 & 16383] |= 1ull << (h & 63); }
  } }
  SPENT += looks; c.looks = SPENT; return out;
}
inline std::vector<Pair> fights(const Meshes& ms, std::vector<Face>& F, Count& c, const std::function<uint32_t(uint32_t, uint32_t)>& own = {}) { scan(ms, F, own); return match(ms, F, c); }

/** do two faces look alike? (where they do, their fight shows nothing) */
inline bool alike(const Meshes& ms, const Face& a, const Face& b, bool owned) {
  if (a.mesh != b.mesh && ms.size() > 1 && !owned) return false; const auto &A = *ms[a.mesh], &B = *ms[b.mesh]; const uint32_t i = A.indices[a.t], j = B.indices[b.t]; for (int k = 0; k < 4; k++) if (std::fabs(A.colors[i * 4 + k] - B.colors[j * 4 + k]) > (k == 3 ? .004 : SAME)) return false; const double u = A.uvs[i * 2], v = B.uvs[j * 2]; return (u < -90) == (v < -90) && (u > -90 || std::fabs(u - v) < .5);
}

/** a mesh as settle() left it: what was only added to since is asked about where it was added */
struct Settled { size_t v = 0, t = 0; uint64_t sum = 0;
  static uint64_t add(const MeshBuilder& m, size_t v, size_t t) { uint64_t h = 1469598103934665603ull; for (size_t i = 0; i < v; i++) { uint64_t x; std::memcpy(&x, &m.positions[i], 8); h = (h ^ x) * 0x9e3779b97f4a7c15ull; h ^= h >> 29; } for (size_t i = 0; i < t; i++) h = (h ^ m.indices[i]) * 0x100000001b3ull; return h; }
  void take(const MeshBuilder& m) { v = m.positions.size(); t = m.indices.size(); sum = add(m, v, t); }
  bool holds(const MeshBuilder& m) const { return v && m.positions.size() >= v && m.indices.size() >= t && add(m, v, t) == sum; } };
inline thread_local Settled LAST;

/** the rule: what stepped out may meet what stood in front already, so it is asked again while anything fights. `keep`: the index ranges must stay as they are (a model in pieces): a face that goes becomes a point */
inline Count settle(const Meshes& ms, bool keep = false, const std::function<uint32_t(uint32_t, uint32_t)>& own = {}, const Settled* was = nullptr) {
  SPENT = 0; Count c; if (!ON) return c; std::vector<Face> F; scan(ms, F, own); std::unique_ptr<Hot> fresh; if (was) { fresh.reset(new Hot()); for (const Face& f : F) if (f.t >= was->t) fresh->add(ms, f); }
  std::vector<Pair> P = match(ms, F, c, nullptr, fresh.get()); if (P.empty()) return c; const uint32_t N = (uint32_t)F.size();
  // faces that share corners in one plane move together
  std::vector<uint32_t> up(N); std::iota(up.begin(), up.end(), 0u); const auto root = [&](uint32_t i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; };
  { std::vector<size_t> base(ms.size() + 1, 0); for (size_t i = 0; i < ms.size(); i++) base[i + 1] = base[i] + ms[i]->positions.size() / 3; std::vector<uint32_t> head(base.back(), UINT32_MAX), nxt((size_t)N * 3);   // corner -> its faces
    for (uint32_t i = 0; i < N; i++) { const MeshBuilder& m = *ms[F[i].mesh]; for (uint32_t k = 0; k < 3; k++) { uint32_t& h = head[base[F[i].mesh] + m.indices[F[i].t + k]]; for (uint32_t q = h; q != UINT32_MAX; q = nxt[q]) { const uint32_t o = q / 3; if (F[o].n[0] * F[i].n[0] + F[o].n[1] * F[i].n[1] + F[o].n[2] * F[i].n[2] > .9999f) up[root(i)] = root(o); } nxt[(size_t)i * 3 + k] = h; h = i * 3 + k; } } }
  std::vector<double> size(N, 0); for (uint32_t i = 0; i < N; i++) size[root(i)] += F[i].area; std::vector<char> gone(N, 0); std::vector<double> hid(N, 0);
  const auto lesser = [&](uint32_t a, uint32_t b) { if (F[a].own != F[b].own) return F[a].own > F[b].own ? a : b; const uint32_t ra = root(a), rb = root(b); if (ra == rb) return std::max(a, b); if (std::fabs(size[ra] - size[rb]) > 1e-4 * std::max(size[ra], size[rb])) return size[ra] < size[rb] ? a : b; return ra > rb ? a : b; };
  Hot hot; for (int r = 0; r < ROUNDS; r++) {
    if (r) { Count d; P = match(ms, F, d, &gone, &hot); hot = Hot(); if (P.empty()) break; c.looks = d.looks; }
    std::vector<std::pair<uint32_t, uint32_t>> under; std::vector<uint32_t> hit; for (const Pair& p : P) { const uint32_t l = lesser(p.a, p.b), g = l == p.a ? p.b : p.a; under.push_back({l, g}); if (F[l].own != F[g].own || alike(ms, F[l], F[g], (bool)own)) { if (hid[l] == 0) hit.push_back(l); hid[l] += p.m2; } }
    long went = 0, moved = 0; for (uint32_t i : hit) { if (hid[i] >= COVERED * F[i].area) gone[i] = 1, went++; hid[i] = 0; }
    std::map<uint32_t, int> level; for (int pass = 0; pass < 4; pass++) for (auto& [l, g] : under) if (!gone[l] && !gone[g]) { const uint32_t a = root(l), b = root(g); if (a == b) continue; const int want = (level.count(b) ? level[b] : 0) + 1; if (want <= 4 && level[a] < want) level[a] = want; }
    // (a corner that moves with one plane may belong to another: it gives by a finger's breadth there)
    if (!level.empty()) { std::vector<uint8_t> lev(N, 0); for (auto& kv : level) lev[kv.first] = (uint8_t)kv.second; std::unordered_map<uint64_t, char> done; std::vector<uint32_t> mv; for (uint32_t i = 0; i < N; i++) { if (gone[i]) continue; const int by = lev[root(i)]; if (!by) continue; MeshBuilder& m = *ms[F[i].mesh]; moved++; mv.push_back(i); hot.add(ms, F[i]); for (int k = 0; k < 3; k++) { const uint32_t v = m.indices[F[i].t + k]; if (!done.try_emplace((uint64_t)F[i].mesh << 32 | v, 1).second) continue; for (int q = 0; q < 3; q++) m.positions[(size_t)v * 3 + q] += F[i].n[q] * STEP * by; } }
      for (uint32_t i : mv) { measure(*ms[F[i].mesh], F[i]); hot.add(ms, F[i]); } }
    c.gone += went; c.moved += moved; if (!moved) break;
  }
  if (c.gone) { for (uint32_t i = 0; i < N; i++) if (gone[i]) { auto& x = ms[F[i].mesh]->indices; x[F[i].t + 1] = x[F[i].t + 2] = x[F[i].t]; }
    if (!keep) for (auto* m : ms) { size_t w = 0; auto& x = m->indices; for (size_t t = 0; t + 2 < x.size(); t += 3) if (x[t] != x[t + 1] || x[t] != x[t + 2]) { x[w] = x[t]; x[w + 1] = x[t + 1]; x[w + 2] = x[t + 2]; w += 3; } x.resize(w); } }
  return c;
}

/** once more when finish and relief have laid their thin carriers: what lies within 4 mm there */
TUNE(double, GAP_CARRIERS, 0.004);
inline Count settleCarriers(MeshBuilder& m, bool keep) { const bool same = LAST.holds(m); if (same && m.indices.size() == LAST.t) return Count(); CLOSE = GAP_CARRIERS; const Count c = settle({&m}, keep, {}, same ? &LAST : nullptr); CLOSE = 0; return c; }
/** a landmark, before finish and relief: remembers what it left for settleCarriers */
inline Count settleModel(MeshBuilder& m, bool keep) { const Count c = settle({&m}, keep); LAST.take(m); return c; }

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
