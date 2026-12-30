// passage_solid.hpp — ways through buildings as solid things (port only; the TS render/passages.ts draws a thin vault). passages.hpp cuts the holes; here each hole gets its jambs, soffit,
// stone surround and the wall's inner face, each way its side walls, vault and closed ends, and a covered way that runs behind a street wall (OSM covered=yes, tunnel=building_passage) opens
// that wall in bays. All of it stands in the building's own mass: nothing comes nearer to the way than the hole's edge. In the house's mesh, in its wall's stuff.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "passages.hpp"
#include "tune.hpp"

namespace geo {
namespace through {
TUNE(double, REVEAL, 0.50);        // how thick a wall with a hole is
TUNE(double, BAND, 0.30);          // the stone surround: width, and how far it stands out
TUNE(double, BAND_OUT, 0.06);
TUNE(double, ROW_BAY, 4.4);        // a walk behind a street wall: from pier to pier
TUNE(double, ROW_PIER, 0.80);
TUNE(double, ROW_FAR, 5.0);        // ... and how far behind the wall its middle may run
TUNE(double, ROW_LEAST, 10.0);      // ... for at least this long
TUNE(double, SHADE, 0.80);         // the walls inside, of the front's colour
TUNE(double, CORNER, 0.35);         // a hole keeps this much of its wall at a corner
TUNE(double, HOLE_LEAST, 1.3);      // what is left narrower is no hole
TUNE(double, BESIDE, 0.90);        // a wall this parallel (cosine) to a way is beside it, not across it
constexpr int COURT = 1000;        // wall i of court k is number COURT * (k + 1) + i
constexpr int ARC = 10;

struct Way { std::vector<P2> p; double half = 0, top = 0; bool open0 = false, open1 = false; };   // open: another way goes on there
struct Row { int wall = 0; size_t way = 0; double t0 = 0, t1 = 0; bool fronted = false; };   // fronted: its far side is a front of its own (walk_fronts.hpp)
struct Plan { Ring ring; std::vector<Ring> courts; std::vector<Way> ways; std::map<int, std::vector<Arch>> holes; std::vector<Row> rows; };

inline bool in(const Ring& r, double x, double z) { bool o = false; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) o = !o; return o; }
inline bool within(const Plan& p, double x, double z) { if (!in(p.ring, x, z)) return false; for (const Ring& h : p.courts) if (in(h, x, z)) return false; return true; }
inline double toWay(const Way& w, double x, double z) {
  double d = INFINITY; for (size_t i = 1; i < w.p.size(); i++) { const P2 &a = w.p[i - 1], &b = w.p[i]; const double dx = b.x - a.x, dz = b.z - a.z, t = std::clamp(((x - a.x) * dx + (z - a.z) * dz) / std::max(1e-9, dx * dx + dz * dz), 0.0, 1.0); d = std::min(d, std::hypot(a.x + dx * t - x, a.z + dz * t - z)); }
  return d;
}

/** what goes through this house: null when nothing does. `street(i)`: outer wall i looks on a street. `modern`: square heads */
inline std::shared_ptr<Plan> plan(const Ring& ring, const std::vector<Ring>& courts, const std::vector<PassageEdge>& edges, double height, const std::function<bool(int)>& street, bool modern) {
  auto P = std::make_shared<Plan>(); P->ring = ring; P->courts = courts; if (ring.size() < 3 || edges.empty()) return nullptr;
  for (auto& kv : passageArches(ring, height, edges)) P->holes[kv.first] = kv.second;
  for (size_t k = 0; k < courts.size(); k++) for (auto& kv : passageArches(courts[k], height, edges)) P->holes[COURT * (int)(k + 1) + kv.first] = kv.second;
  for (auto it = P->holes.begin(); it != P->holes.end();) {   // a hole that runs past its wall's end ends before the corner; a way that only clips one makes none
    const Ring& r = it->first >= COURT ? courts[(size_t)(it->first / COURT - 1)] : ring; const size_t i = (size_t)(it->first % COURT); const double L = std::hypot(r[(i + 1) % r.size()].x - r[i].x, r[(i + 1) % r.size()].z - r[i].z); std::vector<Arch> k;
    for (Arch h : it->second) { const double lo = std::max(CORNER + 0.0, h.t - h.half), hi = std::min(L - CORNER, h.t + h.half); if (hi - lo < HOLE_LEAST) continue; h.t = (lo + hi) / 2; h.half = (hi - lo) / 2; k.push_back(h); }
    if (k.empty()) it = P->holes.erase(it); else { it->second = k; ++it; }
  }
  std::vector<std::pair<Way, bool>> all;
  for (const PassageEdge& e : edges) {
    std::vector<XZ> r = unpackPoints(e.points); std::vector<P2> q; for (const XZ& v : r) if (q.empty() || std::hypot(v.x - q.back().x, v.z - q.back().z) > 0.05) q.push_back({v.x, v.z}); if (q.size() < 2) continue;
    const auto ext = [](const P2& a, const P2& b) { const double l = std::hypot(a.x - b.x, a.z - b.z); return P2{a.x + (a.x - b.x) / l * 3, a.z + (a.z - b.z) / l * 3}; };
    Way w; const ArchSize s = archSize(e, height); w.half = s.half; w.top = s.top; const P2 e0 = q.front(), e1 = q.back(), x0 = ext(q[0], q[1]), x1 = ext(q[q.size() - 1], q[q.size() - 2]);
    for (const PassageEdge& o : edges) if (&o != &e) { const std::vector<XZ> v = unpackPoints(o.points); Way t; for (const XZ& c : v) t.p.push_back({c.x, c.z}); w.open0 |= toWay(t, e0.x, e0.z) < 0.6; w.open1 |= toWay(t, e1.x, e1.z) < 0.6; }
    if (!w.open0) q.insert(q.begin(), x0); if (!w.open1) q.push_back(x1); w.p = q;   // (carried on 3 m as the holes are; not into a way it joins)
    bool any = false; for (size_t i = 1; i < q.size() && !any; i++) { const double l = std::hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z); for (double t = 0; t <= l && !any; t += 0.5) any = within(*P, q[i - 1].x + (q[i].x - q[i - 1].x) * t / l, q[i - 1].z + (q[i].z - q[i - 1].z) * t / l); }
    if (any) all.push_back({w, e.foot});
  }
  // a pavement beside a street that goes through is in the street's own opening (passages.ts besideStreet)
  for (auto& s : all) { if (s.second || s.first.half < 3) continue; for (auto& f : all) if (f.second) { const P2 m = f.first.p[f.first.p.size() / 2]; const double d = toWay(s.first, m.x, m.z); if (d < s.first.half + 4.5) { s.first.half = std::max(s.first.half, d + f.first.half); f.first.half = 0; } } }
  for (auto& w : all) if (w.first.half > 0) P->ways.push_back(w.first);
  // walks behind a street wall: the wall opens in bays
  for (size_t i = 0; i < ring.size(); i++) {
    if (!street || !street((int)i)) continue; const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < ROW_LEAST) continue; const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    // (ways come in pieces of some 7 m: pieces one after another that run along this wall are one walk)
    for (size_t w = 0; w < P->ways.size(); w++) for (size_t k = 1; k < P->ways[w].p.size(); k++) {
      const auto& W = P->ways[w].p; const auto T = [&](const P2& v) { return (v.x - a.x) * ux + (v.z - a.z) * uz; }; const auto D = [&](const P2& v) { return -((v.x - a.x) * uz - (v.z - a.z) * ux); };   // (in from the wall)
      double t0 = 1e18, t1 = -1e18; for (; k < W.size(); k++) { const P2 &p = W[k - 1], &q = W[k]; const double l = std::hypot(q.x - p.x, q.z - p.z), d = (D(p) + D(q)) / 2, lo = std::max(0.4, std::min(T(p), T(q))), hi = std::min(L - 0.4, std::max(T(p), T(q))), m = (lo + hi) / 2;
        if (l < 1e-6 || hi - lo < 0.05 || std::fabs((q.x - p.x) * ux + (q.z - p.z) * uz) / l < 0.97 || d < REVEAL + 0.4 || d > ROW_FAR || !within(*P, a.x + ux * m - uz * d, a.z + uz * m + ux * d)) break; t0 = std::min(t0, lo); t1 = std::max(t1, hi); }
      if (t1 - t0 < ROW_LEAST) continue;
      auto& H = P->holes[(int)i]; const std::vector<Arch> had = H; const int n = std::max(1, (int)std::lround((t1 - t0) / ROW_BAY)); const double step = (t1 - t0) / n; bool some = false;
      for (int j = 0; j < n; j++) { Arch h; h.t = t0 + (j + 0.5) * step; h.half = (step - ROW_PIER) / 2; h.top = P->ways[w].top; h.flat = modern; bool ok = true; for (const Arch& o : had) ok = ok && std::fabs(o.t - h.t) > o.half + h.half + 0.5; if (ok) { H.push_back(h); some = true; } }
      if (some) P->rows.push_back({(int)i, w, t0, t1}); std::sort(H.begin(), H.end(), [](const Arch& x, const Arch& y) { return x.t < y.t; });
    }
  }
  if (P->holes.empty() && P->ways.empty()) return nullptr;
  return P;
}
inline ArchesFn arches(const std::shared_ptr<Plan>& p) { return [p](int i) { const auto it = p->holes.find(i); return it == p->holes.end() ? std::vector<Arch>() : it->second; }; }

struct Tool {
  MeshBuilder& out; V3 wall, stone; double base;
  /** a quad seen from the side n points to, whatever its corners' order */
  void q(std::array<V3, 4> v, V3 n, const V3& c, bool page = true) const {
    const double ax = v[1][0] - v[0][0], ay = v[1][1] - v[0][1], az = v[1][2] - v[0][2], bx = v[2][0] - v[0][0], by = v[2][1] - v[0][1], bz = v[2][2] - v[0][2], cx = v[3][0] - v[0][0], cy = v[3][1] - v[0][1], cz = v[3][2] - v[0][2];
    const double kx = (ay * bz - az * by) + (by * cz - bz * cy), ky = (az * bx - ax * bz) + (bz * cx - bx * cz), kz = (ax * by - ay * bx) + (bx * cy - by * cx); if (kx * kx + ky * ky + kz * kz < 1e-10) return;
    if (kx * n[0] + ky * n[1] + kz * n[2] > 0) std::swap(v[1], v[3]);
    const double l = std::hypot(std::hypot(n[0], n[1]), n[2]); n = {n[0] / l, n[1] / l, n[2] / l}; const double s = WALL_PAGE_METRES; std::array<V2, 4> uv; const bool level = std::fabs(n[1]) > 0.8, alongX = std::fabs(n[2]) > std::fabs(n[0]);
    for (int i = 0; i < 4; i++) uv[(size_t)i] = level ? V2{v[(size_t)i][0] / s, v[(size_t)i][2] / s} : V2{(alongX ? v[(size_t)i][0] : v[(size_t)i][2]) / s, (v[(size_t)i][1] - base) / s};
    (void)page; out.quad({v[0], v[1], v[2], v[3]}, n, {{uv[0], uv[1], uv[2], uv[3]}}, c, KIND_WALL);
  }
};
/** the outline of a hole, foot to foot */
inline std::vector<V2> outline(const Arch& h, double more = 0) {
  std::vector<V2> o; const double sp = h.flat ? h.top : h.top * 0.7, H = h.half + more; o.push_back({h.t - H, -0.4});
  if (h.flat) { o.push_back({h.t - H, sp + more}); o.push_back({h.t + H, sp + more}); } else for (int i = 0; i <= ARC; i++) { const double a = M_PI * i / ARC; o.push_back({h.t - std::cos(a) * H, sp + std::sin(a) * (h.top * 0.3 + more)}); }
  o.push_back({h.t + H, -0.4}); return o;
}
inline void mouth(const Tool& T, const P2& a, const P2& b, const Arch& h, bool band) {
  const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, nx = uz, nz = -ux; const auto at = [&](double t, double d, double y) { return V3{a.x + ux * t + nx * d, T.base + y, a.z + uz * t + nz * d}; };
  const V3 in = shadeRgb(T.wall, SHADE); const auto o = outline(h); band = band && h.t - h.half - BAND > 0.02 && h.t + h.half + BAND < L - 0.02; const double f = band ? BAND_OUT : 0;
  for (size_t i = 1; i < o.size(); i++) {   // jambs and soffit
    const V2 &p = o[i - 1], &q = o[i]; const double dt = q[0] - p[0], dy = q[1] - p[1], sy = -dt, st = dy;   // (into the opening)
    T.q({at(p[0], f, p[1]), at(q[0], f, q[1]), at(q[0], -REVEAL, q[1]), at(p[0], -REVEAL, p[1])}, {ux * st, sy, uz * st}, in);
  }
  if (band) { const auto w = outline(h, BAND); for (size_t i = 1; i < o.size(); i++) {
    T.q({at(o[i - 1][0], f, o[i - 1][1]), at(o[i][0], f, o[i][1]), at(w[i][0], f, w[i][1]), at(w[i - 1][0], f, w[i - 1][1])}, {nx, 0, nz}, T.stone);
    const double dt = w[i][0] - w[i - 1][0], dy = w[i][1] - w[i - 1][1]; T.q({at(w[i - 1][0], f, w[i - 1][1]), at(w[i][0], f, w[i][1]), at(w[i][0], 0, w[i][1]), at(w[i - 1][0], 0, w[i - 1][1])}, {-ux * dy, dt, -uz * dy}, T.stone); } }
  // the wall's inner face round the hole
  const double l = std::max(0.02, h.t - h.half - 1.2), r = std::min(L - 0.02, h.t + h.half + 1.2), up = h.top + 0.6; const V3 back{-nx, 0, -nz};
  T.q({at(l, -REVEAL, -0.4), at(h.t - h.half, -REVEAL, -0.4), at(h.t - h.half, -REVEAL, up), at(l, -REVEAL, up)}, back, in); T.q({at(h.t + h.half, -REVEAL, -0.4), at(r, -REVEAL, -0.4), at(r, -REVEAL, up), at(h.t + h.half, -REVEAL, up)}, back, in);
  for (size_t i = 2; i + 1 < o.size(); i++) T.q({at(o[i - 1][0], -REVEAL, o[i - 1][1]), at(o[i][0], -REVEAL, o[i][1]), at(o[i][0], -REVEAL, up), at(o[i - 1][0], -REVEAL, up)}, back, in);
}
/** a way that runs along a wall nearer than its own half width: how far the wall is to that side of `c` (n: the unit normal to that side), INFINITY when none is; a wall open there does not count */
inline double wallBeside(const Plan& P, const P2& c, const P2& n, double half) {
  double best = INFINITY; for (int k = -1; k < (int)P.courts.size(); k++) { const Ring& r = k < 0 ? P.ring : P.courts[(size_t)k];
    for (size_t i = 0; i < r.size(); i++) { const P2 &a = r[i], &b = r[(i + 1) % r.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < 0.05) continue; const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, across = n.x * uz - n.z * ux; if (std::fabs(across) < BESIDE) continue;
      const double o = ((a.x - c.x) * uz - (a.z - c.z) * ux) / across, t = (c.x + n.x * o - a.x) * ux + (c.z + n.z * o - a.z) * uz; if (o <= 0 || o > half || t < -0.01 || t > L + 0.01) continue;
      bool open = false; if (const auto h = P.holes.find(k < 0 ? (int)i : COURT * (k + 1) + (int)i); h != P.holes.end()) for (const Arch& q : h->second) open = open || std::fabs(q.t - t) < q.half + 0.1; if (!open) best = std::min(best, o); } }
  return best;
}
/** all of it; `heightAt`: the ground */
template <class H> inline void build(MeshBuilder& out, const Plan& P, double baseY, const V3& wall, const V3& trim, H&& heightAt) {
  const Tool T{out, wall, trim, baseY}; const V3 inside = shadeRgb(wall, SHADE), ceil = shadeRgb(wall, 0.5 + SHADE / 2);
  for (const auto& kv : P.holes) { const Ring& r = kv.first >= COURT ? P.courts[(size_t)(kv.first / COURT - 1)] : P.ring; const size_t i = (size_t)(kv.first % COURT); for (const Arch& h : kv.second) mouth(T, r[i], r[(i + 1) % r.size()], h, !h.flat); }
  for (size_t wi = 0; wi < P.ways.size(); wi++) {
    const Way& w = P.ways[wi]; struct S { P2 c, n; bool in; double lo, hi; bool row; bool by[2] = {false, false}; bool fronted = false; }; std::vector<S> s;
    const auto put = [&](const P2& c, const P2& n) { S q{c, n, within(P, c.x, c.z), w.half, w.half, false};
      for (const Row& r : P.rows) { if (r.way != wi) continue; const P2 &a = P.ring[(size_t)r.wall], &b = P.ring[((size_t)r.wall + 1) % P.ring.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, t = (c.x - a.x) * ux + (c.z - a.z) * uz, d = -((c.x - a.x) * uz - (c.z - a.z) * ux); if (t < r.t0 - 0.3 || t > r.t1 + 0.3 || d < 0) continue;
        q.row = true; q.fronted = r.fronted && t > r.t0 - 0.01 && t < r.t1 + 0.01; (n.x * uz - n.z * ux > 0 ? q.hi : q.lo) = std::max(0.2, d - REVEAL); }
      // the house's own wall stands nearer than the way is wide: the inner face stays CORNER behind it (where the hole in the end wall ends too), else that wall would be a sheet
      if (!q.row && q.in) for (int sd : {-1, 1}) { const double l = std::hypot(n.x, n.z), o = wallBeside(P, c, {n.x / l * sd, n.z / l * sd}, w.half) / l; if (o < INFINITY) { (sd > 0 ? q.hi : q.lo) = std::min(w.half, std::max(0.1, o - CORNER)); q.by[sd > 0] = true; } }
      s.push_back(q); };
    const auto arc = [&](const S& v, double a) { return (v.hi - v.lo) / 2 - std::cos(a) * (v.hi + v.lo) / 2; };   // (the vault springs from side to side)
    for (size_t i = 1; i < w.p.size(); i++) { const P2 &a = w.p[i - 1], &b = w.p[i]; const double l = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / l, uz = (b.z - a.z) / l; const int n = std::max(1, (int)std::ceil(l / 0.75));
      for (int k = i == 1 ? 0 : 1; k <= n; k++) { P2 nn{-uz, ux}; if (k == n && i + 1 < w.p.size()) { const P2& c = w.p[i + 1]; const double m = std::hypot(c.x - b.x, c.z - b.z); P2 v{-uz - (c.z - b.z) / m, ux + (c.x - b.x) / m}; const double g = v.x * v.x + v.z * v.z; if (g > 0.5) nn = {v.x * 2 / g, v.z * 2 / g}; } put({a.x + (b.x - a.x) * k / n, a.z + (b.z - a.z) * k / n}, nn); } }
    // the vault ends at the house's wall, as wide there as just inside: a station where the way's middle goes through it
    for (size_t k = 1; k < s.size(); k++) if (s[k].in != s[k - 1].in) { const S &i = s[k].in ? s[k] : s[k - 1], &o = s[k].in ? s[k - 1] : s[k]; double a = 0, b = 1; for (int j = 0; j < 14; j++) { const double m = (a + b) / 2; (within(P, i.c.x + (o.c.x - i.c.x) * m, i.c.z + (o.c.z - i.c.z) * m) ? a : b) = m; }
      S x = i; x.c = {i.c.x + (o.c.x - i.c.x) * a, i.c.z + (o.c.z - i.c.z) * a}; s.insert(s.begin() + (long)k, x); k++; }
    const auto at = [&](const S& q, double o, double y) { return V3{q.c.x + q.n.x * o, y, q.c.z + q.n.z * o}; }; const auto other = [&](double x, double z) { for (size_t k = 0; k < P.ways.size(); k++) if (k != wi && toWay(P.ways[k], x, z) < P.ways[k].half - 0.05) return true; return false; };
    for (size_t k = 1; k < s.size(); k++) {
      const S &p = s[k - 1], &q = s[k]; if (!p.in || !q.in) continue; const bool row = p.row && q.row; const double sp = baseY + (row ? w.top + 0.15 : w.top * 0.7), rise = row ? 0 : w.top * 0.3 + 0.02;
      const auto lies = [&](double op, double oq) { return within(P, (p.c.x + q.c.x + p.n.x * op + q.n.x * oq) / 2, (p.c.z + q.c.z + p.n.z * op + q.n.z * oq) / 2); };
      for (int sd : {-1, 1}) { const double op = sd * (sd > 0 ? p.hi : p.lo), oq = sd * (sd > 0 ? q.hi : q.lo); if (row && (sd > 0 ? p.hi != w.half : p.lo != w.half)) continue;   // (the piers' side)
        if (p.fronted && q.fronted) continue;
        const V3 A = at(p, op, 0), B = at(q, oq, 0); if (!lies(op, oq) || (!(p.by[sd > 0] && q.by[sd > 0]) && other((A[0] + B[0]) / 2, (A[2] + B[2]) / 2))) continue;   // (a wall stays though a second way runs along it too)
        const double ya = std::min(heightAt(A[0], A[2]), baseY) - 0.3, yb = std::min(heightAt(B[0], B[2]), baseY) - 0.3;
        T.q({V3{A[0], ya, A[2]}, V3{B[0], yb, B[2]}, V3{B[0], sp, B[2]}, V3{A[0], sp, A[2]}}, {-sd * p.n.x, 0, -sd * p.n.z}, inside); }
      const int n = row ? 1 : ARC; for (int i = 0; i < n; i++) { const auto f = [&](const S& v, int j, double& o, double& y) { if (row) { o = j ? v.hi : -v.lo; y = sp; return; } const double a = M_PI * j / ARC; o = arc(v, a); y = sp + std::sin(a) * rise; }; double o0, y0, o1, y1, u0, v0, u1, v1; f(p, i, o0, y0); f(p, i + 1, o1, y1); f(q, i, u0, v0); f(q, i + 1, u1, v1);
        if (!lies((o0 + o1) / 2, (u0 + u1) / 2)) continue; const double c = row ? 0 : std::clamp(((p.hi - p.lo) / 2 - (o0 + o1) / 2) / ((p.hi + p.lo) / 2), -1.0, 1.0); T.q({at(p, o0, y0), at(p, o1, y1), at(q, u1, v1), at(q, u0, v0)}, {p.n.x * c, -1 + std::fabs(c) * 0.6, p.n.z * c}, ceil); }
    }
    for (int e : {0, 1}) { if (s.empty() || (e ? w.open1 : w.open0)) continue; const S& q = e ? s.back() : s.front(); if (!q.in) continue;   // ends inside the house: a wall across
      const double sp = w.top * 0.7; const double g = std::min(heightAt(q.c.x, q.c.z), baseY) - 0.3; const V3 n = e ? V3{-q.n.z, 0, q.n.x} : V3{q.n.z, 0, -q.n.x};
      T.q({at(q, -q.lo, g), at(q, q.hi, g), at(q, q.hi, baseY + (q.row ? w.top + 0.15 : sp)), at(q, -q.lo, baseY + (q.row ? w.top + 0.15 : sp))}, n, inside);
      if (!q.row) for (int i = 0; i < ARC; i++) { const double a0 = M_PI * i / ARC, a1 = M_PI * (i + 1) / ARC; T.q({at(q, arc(q, a0), baseY + sp), at(q, arc(q, a1), baseY + sp), at(q, arc(q, a1), baseY + sp + std::sin(a1) * w.top * 0.3), at(q, arc(q, a0), baseY + sp + std::sin(a0) * w.top * 0.3)}, n, inside); } }
  }
}
}  // namespace through
}  // namespace geo
