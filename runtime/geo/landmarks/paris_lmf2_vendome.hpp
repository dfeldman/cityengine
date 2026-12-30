// lmF2: paris/place-vendome.ts (placeVendome). `// place-vendome.ts:N` tags. Plan data from paris_lmf2_plans.hpp (generated). Names in geo::lmf2::vendome_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "paris_louvre_palace.hpp"
#include "paris_lmf2_plans.hpp"

namespace geo {
namespace lmf2 {
namespace vendome_ts {
using geo::block; using geo::hex; using geo::shade; using geo::box; using geo::prism;
using louvre_palace_ts::cornice;
constexpr double FIXED_ = 0;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
using V2d = std::array<double, 2>;
// place-vendome.ts:32
inline const double ROT = (57 * M_PI) / 180;
inline const V2d OCT[8] = {{53.9, -65}, {68.8, -50.1}, {68.8, 45.1}, {54.4, 59.5}, {-55.5, 59.5}, {-70.5, 44.5}, {-70.5, -50.5}, {-56, -65}};
constexpr double SNAP = 1.7, JOIN = 1.6, CORNER = 1.8, BAY = 3.7, PIL_W = 0.62, PIL_D = 0.3, G = 5.8, EAVES = 18.5, TOP = 25.0, BRISIS_H = 3.6, BRISIS_T = 0.33, INSET = 5.6;
constexpr double ARCH_W = 0.62, ARCH_H = 4.5;
constexpr int ARCH_N = 5;
constexpr double F1[2] = {6.9, 10.9}, F2[2] = {12.1, 15.0};
constexpr double WIN1 = 0.33, WIN2 = 0.3, CAP0 = 15.4, ENT0 = 16.2, FRIEZE0 = 16.9, CORN0 = 17.65, CORN_D = 0.85, PAV_D = 0.8;
constexpr int PAV_BAYS = 3;
constexpr double PED_RISE = 2.1;
constexpr int DORMER_BAY = 1;
constexpr double DORMER_Z = 0.5, DORMER_Y = 0.9, DORMER_W = 0.8, DORMER_BACK = 1.4;
constexpr int STACK_BAY = 3;
constexpr double BACK_BAY = 4.4;
constexpr double BACK_ROWS[4] = {4.6, 8.3, 11.9, 15.4};
inline const Rgb STONE = hex("#cdc3b0");
inline const Rgb TRIM = shade(STONE, 1.06);
inline const Rgb DEEP = shade(STONE, 0.84);
inline const Rgb WALL = shade(STONE, 0.97);
inline const Rgb SLATE = hex("#4b5059");
inline const Rgb SLATE_HI = hex("#5a606a");
inline const Rgb GLASS = {0.2, 0.23, 0.27};
inline const Rgb ARCADE_BACK = {0.09, 0.1, 0.12};
inline const Rgb IRON = {0.12, 0.12, 0.13};
inline const Rgb BRICK = hex("#8a5a46");
inline const double c57 = jsCos(ROT), s57 = jsSin(ROT);
inline V2d toUV(double x, double z) { return {x * c57 + z * s57, -x * s57 + z * c57}; }
inline V2d toXZ(double u, double v) { return {u * c57 - v * s57, u * s57 + v * c57}; }

struct Side { V2d a, t, n; double L; std::vector<V2d> runs; };
// place-vendome.ts:91
inline std::vector<Side> sides() {
  std::vector<Side> r;
  for (int i = 0; i < 8; i++) {
    const V2d& a = OCT[i]; const V2d& b = OCT[(i + 1) % 8];
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const V2d t = {(b[0] - a[0]) / L, (b[1] - a[1]) / L};
    r.push_back({a, t, {t[1], -t[0]}, L, {}});
  }
  return r;
}
// place-vendome.ts:100
inline double area(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); s += r[i].x * r[j].z - r[j].x * r[i].z; }
  return s / 2;
}
struct VRing { Ring pts; std::vector<int> side; std::vector<bool> party; };

// place-vendome.ts:109
inline std::vector<std::vector<VRing>> prepare(std::vector<Side>& S) {
  std::vector<std::vector<VRing>> all;
  for (const plan_ts::PlanRing& h : plan_ts::VENDOME_HOTELS) {
    std::vector<VRing> rs;
    for (size_t k = 0; k < h.rings.size(); k++) {
      const std::vector<double>& flat = h.rings[k];
      Ring pts;
      for (size_t i = 0; i < flat.size(); i += 2) pts.push_back({flat[i], flat[i + 1]});
      if ((area(pts) > 0) != (k == 0)) std::reverse(pts.begin(), pts.end());
      VRing r; r.pts = pts; r.side.assign(pts.size(), -1); r.party.assign(pts.size(), false);
      rs.push_back(r);
    }
    all.push_back(rs);
  }
  auto along1 = [](const Side& s, double u, double v) { return (u - s.a[0]) * s.t[0] + (v - s.a[1]) * s.t[1]; };
  auto dist = [](const Side& s, double u, double v) { return (u - s.a[0]) * s.n[0] + (v - s.a[1]) * s.n[1]; };
  for (auto& rings : all) {
    VRing& ring = rings[0];
    const int n = (int)ring.pts.size();
    for (int i = 0; i < n; i++) {
      const P2 p = ring.pts[i], q = ring.pts[(i + 1) % n];
      const V2d pq = toUV(p.x, p.z), qq = toUV(q.x, q.z);
      const double pu = pq[0], pv = pq[1], qu = qq[0], qv = qq[1];
      if (jsHypot({qu - pu, qv - pv}) < 1.2) continue;
      for (int k = 0; k < (int)S.size(); k++) {
        const Side& s = S[k];
        const double mid = along1(s, (pu + qu) / 2, (pv + qv) / 2);
        const double dir = ((qu - pu) * s.t[0] + (qv - pv) * s.t[1]) / jsHypot({qu - pu, qv - pv});
        if (std::abs(dist(s, pu, pv)) < SNAP && std::abs(dist(s, qu, qv)) < SNAP && dir < -0.9 && mid > -SNAP && mid < s.L + SNAP) ring.side[i] = k;
      }
    }
    for (int i = 0; i < n; i++) {
      const int sa = ring.side[(i + n - 1) % n], sb = ring.side[i];
      const V2d uv = toUV(ring.pts[i].x, ring.pts[i].z);
      const double u = uv[0], v = uv[1];
      double nu = u, nv = v;
      if (sa >= 0 && sb >= 0 && sa != sb) {
        const Side& A = S[sa]; const Side& B = S[sb];
        const double da = A.n[0] * A.a[0] + A.n[1] * A.a[1], db = B.n[0] * B.a[0] + B.n[1] * B.a[1];
        const double det = A.n[0] * B.n[1] - A.n[1] * B.n[0];
        if (std::abs(det) > 1e-3) { nu = (da * B.n[1] - db * A.n[1]) / det; nv = (A.n[0] * db - B.n[0] * da) / det; }
      } else if (sa >= 0 || sb >= 0) {
        const Side& s = S[sa >= 0 ? sa : sb];
        const double d = dist(s, u, v);
        nu = u - d * s.n[0]; nv = v - d * s.n[1];
      }
      const V2d xz = toXZ(nu, nv);
      ring.pts[i] = {xz[0], xz[1]};
    }
    for (int i = 0; i < n; i++) {
      const int k = ring.side[i];
      if (k < 0) continue;
      Side& s = S[k];
      const V2d pq = toUV(ring.pts[i].x, ring.pts[i].z), qq = toUV(ring.pts[(i + 1) % n].x, ring.pts[(i + 1) % n].z);
      const double a = along1(s, pq[0], pq[1]), b = along1(s, qq[0], qq[1]);
      s.runs.push_back({std::max(0.0, std::min(a, b)), std::min(s.L, std::max(a, b))});
    }
  }
  struct Edg { int ri, i; P2 a, b; };
  std::vector<Edg> edges;
  for (int ri = 0; ri < (int)all.size(); ri++) {
    const VRing& r = all[ri][0];
    for (int i = 0; i < (int)r.pts.size(); i++) edges.push_back({ri, i, r.pts[i], r.pts[(i + 1) % r.pts.size()]});
  }
  for (const Edg& e : edges) {
    const double L = jsHypot({e.b.x - e.a.x, e.b.z - e.a.z});
    if (L < 1) continue;
    const double tx = (e.b.x - e.a.x) / L, tz = (e.b.z - e.a.z) / L;
    for (const Edg& f : edges) {
      if (f.ri == e.ri) continue;
      const double L2 = jsHypot({f.b.x - f.a.x, f.b.z - f.a.z});
      if (L2 < 1) continue;
      const double ux = (f.b.x - f.a.x) / L2, uz = (f.b.z - f.a.z) / L2;
      if (tx * ux + tz * uz > -0.97) continue;
      const double off = (f.a.x - e.a.x) * tz - (f.a.z - e.a.z) * tx;
      const double off2 = (f.b.x - e.a.x) * tz - (f.b.z - e.a.z) * tx;
      if (std::abs(off) > 1.1 || std::abs(off2) > 1.1) continue;
      const double s0 = (f.b.x - e.a.x) * tx + (f.b.z - e.a.z) * tz, s1 = (f.a.x - e.a.x) * tx + (f.a.z - e.a.z) * tz;
      const double ov = std::min(L, s1) - std::max(0.0, s0);
      if (ov > 0.55 * std::min(L, L2)) { all[e.ri][0].party[e.i] = true; break; }
    }
  }
  for (Side& s : S) {
    std::vector<V2d> r = s.runs;
    std::stable_sort(r.begin(), r.end(), [](const V2d& a, const V2d& b) { return a[0] < b[0]; });
    std::vector<V2d> joined;
    for (const V2d& q : r) {
      if (!joined.empty() && q[0] - joined.back()[1] < JOIN) joined.back()[1] = std::max(joined.back()[1], q[1]);
      else joined.push_back({q[0], q[1]});
    }
    for (V2d& q : joined) { if (q[0] < CORNER) q[0] = 0; if (s.L - q[1] < CORNER) q[1] = s.L; }
    s.runs.clear();
    for (const V2d& q : joined) if (q[1] - q[0] > 3) s.runs.push_back(q);
  }
  return all;
}

// place-vendome.ts:198
inline Ring inset(const Ring& pts, const std::vector<double>& d) {
  const int n = (int)pts.size();
  struct Ln { double px, pz, tx, tz; };
  std::vector<Ln> lines;
  for (int i = 0; i < n; i++) {
    const EdgeAt e = edgeAt(pts, i);
    lines.push_back({e.a.x + e.nx * d[i], e.a.z + e.nz * d[i], e.tx, e.tz});
  }
  Ring r;
  for (int i = 0; i < n; i++) {
    const P2& p = pts[i];
    const Ln& l0 = lines[(i + n - 1) % n]; const Ln& l1 = lines[i];
    const double det = l0.tx * l1.tz - l0.tz * l1.tx;
    if (std::abs(det) < 1e-6) { r.push_back({l1.px, l1.pz}); continue; }
    const double s = ((l1.px - l0.px) * l1.tz - (l1.pz - l0.pz) * l1.tx) / det;
    const P2 q = {l0.px + l0.tx * s, l0.pz + l0.tz * s};
    r.push_back(jsHypot({q.x - p.x, q.z - p.z}) > std::abs(d[i]) * 5 + 2 ? p : q);
  }
  return r;
}

// place-vendome.ts:217
inline std::vector<Ring> offsets(const std::vector<VRing>& rings) {
  for (double front : {INSET, 3.6, 2.4, 1.5}) for (double back : {INSET, 3.6, 2.4, 1.5, 0.8, 0.3}) {
    if (back > front) continue;
    std::vector<Ring> out;
    for (const VRing& r : rings) {
      std::vector<double> d;
      for (size_t i = 0; i < r.pts.size(); i++) d.push_back(r.party[i] ? 0 : -(r.side[i] >= 0 ? front : back));
      out.push_back(inset(r.pts, d));
    }
    bool ok = true;
    for (size_t k = 0; k < out.size() && ok; k++) {
      const Ring& o = out[k]; const Ring& r = rings[k].pts;
      if (std::abs(area(o)) < 0.08 * std::abs(area(r)) || (area(o) > 0) != (area(r) > 0)) { ok = false; break; }
      for (size_t i = 0; i < r.size(); i++) {
        const EdgeAt e = edgeAt(r, (int)i), f = edgeAt(o, (int)i);
        if (!(e.L < 3 || e.tx * f.tx + e.tz * f.tz > 0.3)) { ok = false; break; }
      }
    }
    if (ok) return out;
  }
  std::vector<Ring> out;
  for (const VRing& r : rings) out.push_back(r.pts);
  return out;
}

inline double lerp(double a, double b, double t) { return a + (b - a) * t; }

// place-vendome.ts:238
inline void mass(MeshBuilder& out, const std::vector<VRing>& rings) {
  const std::vector<Ring> inner = offsets(rings);
  for (size_t k = 0; k < rings.size(); k++) {
    const VRing& r = rings[k];
    const int n = (int)r.pts.size();
    for (int i = 0; i < n; i++) {
      if (r.party[i]) continue;
      const EdgeAt e = edgeAt(r.pts, i);
      const P2& a = r.pts[i]; const P2& b = r.pts[(i + 1) % n]; const P2& ia = inner[k][i]; const P2& ib = inner[k][(i + 1) % n];
      const V3 N = {e.nx, 0, e.nz};
      const bool front = r.side[i] >= 0;
      if (!front) {
        out.quad({{V3{a.x, -0.5, a.z}, V3{b.x, -0.5, b.z}, V3{b.x, EAVES, b.z}, V3{a.x, EAVES, a.z}}}, N, UVQ, WALL, FIXED_);
        if (e.L >= 3) {
          const int nb = (int)jsMax(1, jsRound((e.L - 1) / BACK_BAY));
          const double step = (e.L - 1) / nb;
          for (int j = 0; j < nb; j++) {
            const double u = 0.5 + step * (j + 0.5);
            for (double y : BACK_ROWS) {
              const double w = 0.85;
              auto P = [&](double uu, double yy) -> V3 { return {a.x + e.tx * uu + e.nx * 0.05, yy, a.z + e.tz * uu + e.nz * 0.05}; };
              out.quad({{P(u - w, y), P(u + w, y), P(u + w, y + 1.9), P(u - w, y + 1.9)}}, N, UVQ, GLASS, FIXED_);
            }
          }
        }
        out.quad({{V3{a.x + e.nx * 0.4, EAVES - 0.35, a.z + e.nz * 0.4}, V3{b.x + e.nx * 0.4, EAVES - 0.35, b.z + e.nz * 0.4}, V3{b.x + e.nx * 0.4, EAVES, b.z + e.nz * 0.4}, V3{a.x + e.nx * 0.4, EAVES, a.z + e.nz * 0.4}}}, N, UVQ, TRIM, FIXED_);
      }
      const double ax = lerp(a.x, ia.x, BRISIS_T), az = lerp(a.z, ia.z, BRISIS_T);
      const double bx = lerp(b.x, ib.x, BRISIS_T), bz = lerp(b.z, ib.z, BRISIS_T);
      out.quad({{V3{a.x, EAVES, a.z}, V3{b.x, EAVES, b.z}, V3{bx, EAVES + BRISIS_H, bz}, V3{ax, EAVES + BRISIS_H, az}}}, {e.nx * 0.85, 0.5, e.nz * 0.85}, UVQ, SLATE, FIXED_);
      out.quad({{V3{ax, EAVES + BRISIS_H, az}, V3{bx, EAVES + BRISIS_H, bz}, V3{ib.x, TOP, ib.z}, V3{ia.x, TOP, ia.z}}}, {e.nx * 0.3, 0.95, e.nz * 0.3}, UVQ, SLATE_HI, FIXED_);
    }
  }
  capPolygonWithHoles(out, inner, TOP, shade(SLATE, 0.9), FIXED_);
}

// place-vendome.ts:275
inline void face(MeshBuilder& q, double x0, double x1, double y0, double y1, double d, const Rgb& c) {
  q.quad({{V3{x0, y0, -d}, V3{x1, y0, -d}, V3{x1, y1, -d}, V3{x0, y1, -d}}}, {0, 0, -1}, UVQ, c, FIXED_);
}

// place-vendome.ts:279
inline void dormer(MeshBuilder& q, double x) {
  const double z = DORMER_Z, y0 = EAVES + DORMER_Y, w = DORMER_W;
  const double cy = y0 + 0.9;
  q.quad({{V3{x - w, y0, z}, V3{x + w, y0, z}, V3{x + w, cy, z}, V3{x - w, cy, z}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
  const int N = 6;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * ((double)i / N), a1 = M_PI * ((double)(i + 1) / N);
    q.quad({{V3{x, cy, z}, V3{x + jsCos(a0) * w, cy + jsSin(a0) * w, z}, V3{x + jsCos(a1) * w, cy + jsSin(a1) * w, z}, V3{x, cy, z}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
  }
  for (int i = 0; i < N; i++) {
    const double a0 = ((double)i / N) * M_PI * 2, a1 = ((double)(i + 1) / N) * M_PI * 2;
    q.quad({{V3{x, cy - 0.05, z - 0.05}, V3{x + jsCos(a0) * 0.5, cy - 0.05 + jsSin(a0) * 0.5, z - 0.05}, V3{x + jsCos(a1) * 0.5, cy - 0.05 + jsSin(a1) * 0.5, z - 0.05}, V3{x, cy - 0.05, z - 0.05}}}, {0, 0, -1}, UVQ, GLASS, FIXED_);
  }
  for (double s : {-1.0, 1.0}) q.quad({{V3{x + s * w, y0, z}, V3{x + s * w, y0, z + DORMER_BACK}, V3{x + s * w, cy + 0.2, z + DORMER_BACK}, V3{x + s * w, cy + 0.2, z}}}, {s, 0, 0}, UVQ, DEEP, FIXED_);
}

// place-vendome.ts:298
inline void pavilionFront(MeshBuilder& q, double x0, double x1) {
  block(q, x0, x1, -PAV_D, 0.1, G, EAVES, WALL);
  const double w = x1 - x0;
  const double bay = w / PAV_BAYS;
  for (int i = 0; i <= PAV_BAYS; i++) {
    const double x = x0 + i * bay;
    const double cx = std::min(std::max(x, x0 + 0.5), x1 - 0.5);
    prism(q, cx, -PAV_D - 0.1, G + 0.4, CAP0, 0.42, 8, TRIM, FIXED_, 0.38);
    box(q, cx, G + 0.35, -PAV_D - 0.1, 0.62, 0.2, 0.62, TRIM, FIXED_);
    box(q, cx, (CAP0 + ENT0) / 2, -PAV_D - 0.1, 0.62, (ENT0 - CAP0) / 2, 0.62, shade(TRIM, 1.03), FIXED_);
  }
  face(q, x0 - 0.1, x1 + 0.1, ENT0, FRIEZE0, PAV_D + 0.5, shade(TRIM, 0.97));
  face(q, x0 - 0.1, x1 + 0.1, FRIEZE0, CORN0, PAV_D + 0.45, DEEP);
  cornice(q, x0 - 0.2, x1 + 0.2, CORN0, EAVES, PAV_D + CORN_D, TRIM);
  const double xm = (x0 + x1) / 2;
  const double zf = -PAV_D - CORN_D;
  q.quad({{V3{x0 - 0.2, EAVES, zf + 0.02}, V3{x1 + 0.2, EAVES, zf + 0.02}, V3{xm, EAVES + PED_RISE, zf + 0.02}, V3{xm, EAVES + PED_RISE, zf + 0.02}}}, {0, 0, -1}, UVQ, DEEP, FIXED_);
  for (double s : {-1.0, 1.0}) {
    const double xa = xm + s * (w / 2 + 0.2);
    const double t = 0.4;
    q.quad({{V3{xa, EAVES, zf - 0.15}, V3{xm, EAVES + PED_RISE, zf - 0.15}, V3{xm, EAVES + PED_RISE + t, zf - 0.15}, V3{xa, EAVES + t * 0.6, zf - 0.15}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
  }
  for (int i = 0; i < 8; i++) {
    const double a0 = ((double)i / 8) * M_PI * 2, a1 = ((double)(i + 1) / 8) * M_PI * 2;
    q.quad({{V3{xm, EAVES + 0.85, zf - 0.04}, V3{xm + jsCos(a0) * 0.5, EAVES + 0.85 + jsSin(a0) * 0.5, zf - 0.04}, V3{xm + jsCos(a1) * 0.5, EAVES + 0.85 + jsSin(a1) * 0.5, zf - 0.04}, V3{xm, EAVES + 0.85, zf - 0.04}}}, {0, 0, -1}, UVQ, TRIM, FIXED_);
  }
  for (double s : {-1.0, 1.0}) {
    const double xa = xm + s * (w / 2 + 0.2);
    q.quad({{V3{xa, EAVES, zf}, V3{xm, EAVES + PED_RISE, zf}, V3{xm, EAVES + PED_RISE, 0.6}, V3{xa, EAVES, 0.6}}}, {s * 0.3, 0.9, -0.2}, UVQ, SLATE, FIXED_);
  }
}

// place-vendome.ts:334
inline void facade(MeshBuilder& q, double L, bool pavilion) {
  const int n = (int)jsMax(1, jsRound((L - PIL_W) / BAY));
  const double b = (L - PIL_W) / n;
  auto cx = [&](int i) { return PIL_W / 2 + i * b; };
  int p0 = -1;
  if (pavilion && n >= PAV_BAYS + 2) p0 = (int)jsRound((double)(n - PAV_BAYS) / 2);
  auto inPav = [&](int j) { return p0 >= 0 && j >= p0 && j < p0 + PAV_BAYS; };

  std::vector<double> centres;
  for (int j = 0; j < n; j++) centres.push_back(cx(j) + b / 2);
  palaces::arcade(q, 0, 0, L, -0.5, G, centres, b * ARCH_W, ARCH_H, 0.8, WALL, DEEP, ARCADE_BACK, ARCH_N);
  for (double y = 0.6; y < ARCH_H - 1.4; y += 0.85) for (int j = 0; j <= n; j++) {
    const double xm = cx(j), w2 = (b * (1 - ARCH_W)) / 2;
    face(q, std::max(0.0, xm - w2 + 0.04), std::min(L, xm + w2 - 0.04), y, y + 0.06, 0.03, DEEP);
  }
  for (double y = ARCH_H + 0.2; y < G - 0.3; y += 0.7) face(q, 0, L, y, y + 0.06, 0.03, DEEP);
  cornice(q, 0, L, G - 0.05, G + 0.3, 0.25, TRIM);

  face(q, 0, L, G + 0.3, EAVES, 0, WALL);
  for (int j = 0; j < n; j++) {
    const double x = cx(j) + b / 2;
    const double d = inPav(j) ? PAV_D : 0;
    const double w1 = b * WIN1, w2 = b * WIN2;
    face(q, x - w1 - 0.18, x + w1 + 0.18, F1[0] - 0.12, F1[1] + 0.25, d + 0.05, TRIM);
    face(q, x - w1, x + w1, F1[0], F1[1], d + 0.09, GLASS);
    face(q, x - 0.035, x + 0.035, F1[0], F1[1], d + 0.12, TRIM);
    face(q, x - w1 - 0.22, x + w1 + 0.22, F1[0] - 0.2, F1[0] + 0.6, d + 0.4, IRON);
    q.quad({{V3{x - w1 - 0.6, F1[0] - 0.35, -d}, V3{x + w1 + 0.6, F1[0] - 0.35, -d}, V3{x + w1 + 0.6, F1[0] - 0.35, -d - 0.5}, V3{x - w1 - 0.6, F1[0] - 0.35, -d - 0.5}}}, {0, 1, 0}, UVQ, TRIM, FIXED_);
    face(q, x - w2 - 0.16, x + w2 + 0.16, F2[0] - 0.12, F2[1] + 0.2, d + 0.05, TRIM);
    face(q, x - w2, x + w2, F2[0], F2[1], d + 0.09, GLASS);
    face(q, x - 0.03, x + 0.03, F2[0], F2[1], d + 0.12, TRIM);
    face(q, x - w2 - 0.12, x + w2 + 0.12, F2[0] - 0.3, F2[0] + 0.15, d + 0.2, IRON);
  }
  for (int i = 0; i <= n; i++) {
    const double x = cx(i);
    if (p0 >= 0 && i >= p0 && i <= p0 + PAV_BAYS) continue;
    box(q, x, (G + 0.3 + CAP0) / 2, -PIL_D / 2, PIL_W / 2, (CAP0 - G - 0.3) / 2, PIL_D / 2, TRIM, FIXED_);
    box(q, x, (CAP0 + ENT0) / 2, -PIL_D / 2 - 0.05, PIL_W / 2 + 0.12, (ENT0 - CAP0) / 2, PIL_D / 2 + 0.05, shade(TRIM, 1.04), FIXED_);
  }
  if (p0 >= 0) pavilionFront(q, cx(p0), cx(p0 + PAV_BAYS));

  std::vector<V2d> segs;
  if (p0 >= 0) segs = {{0, cx(p0) - 0.05}, {cx(p0 + PAV_BAYS) + 0.05, L}};
  else segs = {{0, L}};
  for (const V2d& sg : segs) {
    const double s0 = sg[0], s1 = sg[1];
    if (s1 - s0 < 0.3) continue;
    face(q, s0, s1, ENT0, FRIEZE0, 0.1, shade(TRIM, 0.97));
    face(q, s0, s1, FRIEZE0, CORN0, 0.05, DEEP);
    cornice(q, s0, s1, CORN0, EAVES, CORN_D, TRIM);
  }

  for (int j = 0; j < n; j += DORMER_BAY) dormer(q, cx(j) + b / 2);
  for (int j = 1; j < n; j += STACK_BAY) {
    const double x = cx(j);
    block(q, x - 0.5, x + 0.5, 2.6, 3.4, TOP - 3, TOP + 1.9, shade(STONE, 0.95));
    block(q, x - 0.6, x + 0.6, 2.5, 3.5, TOP + 1.9, TOP + 2.35, BRICK);
  }
}
}  // namespace vendome_ts

// place-vendome.ts:402
inline void placeVendome(MeshBuilder& out, const Fit&) {
  using namespace vendome_ts;
  std::vector<Side> S = sides();
  const std::vector<std::vector<VRing>> all = prepare(S);
  for (const auto& rings : all) mass(out, rings);
  for (int k = 0; k < (int)S.size(); k++) {
    const Side& s = S[k];
    for (const V2d& r : s.runs) {
      const V2d A = toXZ(s.a[0] + s.t[0] * r[1], s.a[1] + s.t[1] * r[1]);
      const V2d B = toXZ(s.a[0] + s.t[0] * r[0], s.a[1] + s.t[1] * r[0]);
      const bool chamfer = k % 2 == 0;
      const bool pavilion = chamfer || k == 3 || k == 7;
      louvre_palace_ts::along(out, A, B, [&](MeshBuilder& q, double L) { facade(q, L, pavilion); });
    }
  }
}
}  // namespace lmf2
}  // namespace geo
