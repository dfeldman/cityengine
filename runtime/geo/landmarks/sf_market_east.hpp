// landmarks/sf/districts/market-east.ts — the custom (non-tower-row) Market-east builders: oneMaritimePlaza crownZellerbach bushPlazaPavilion
// southernPacificBuilding hyattRegency hobartBuilding oneSansomeHall heinemanBuilding plazaKiosk. Line-by-line; `// market-east.ts:N`. (agent sfP20)
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_market_east_ts {

inline double hyp(double a, double b) { return jsHypot({a, b}); }
inline double T(const char* s) { return surfaceTag(s); }  // :37
inline TowerFace F(FaceKind kind, const char* material, Rgb wall, std::optional<Rgb> glass = std::nullopt, double pitch = NAN, double solid = NAN, double floor = NAN) {
  TowerFace f; f.kind = kind; f.material = material ? material : ""; f.wall = wall; f.glass = glass;
  if (!std::isnan(pitch)) f.pitch = pitch;
  if (!std::isnan(solid)) f.solid = solid;
  if (!std::isnan(floor)) f.floor = floor;
  return f;
}
inline Fit ringFit(const Ring& r, double height = 0) { Fit f; f.hx = 0; f.hz = 0; f.height = height; f.ring = r; return f; }

// :33
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) { out.quad(p, n, UVQ, c, tag); }
// :40
inline void triToward(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const Rgb& col, const V3& toward, double tag = 0) {
  const double e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  V3 n = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[0] * toward[0] + n[1] * toward[1] + n[2] * toward[2] < 0) n = {-n[0], -n[1], -n[2]};
  out.quad({a, b, c, c}, n, std::array<V2, 4>{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{1, 1}}, col, tag);
}
// :61
inline P2 centroid(const Ring& ring) {
  double x = 0, z = 0;
  for (const P2& p : ring) { x += p.x; z += p.z; }
  return {x / ring.size(), z / ring.size()};
}
// :52
inline void soffit(MeshBuilder& out, const Ring& ring, double y, const Rgb& c, double tag) {
  const P2 o = centroid(ring);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    quad(out, {V3{o.x, y, o.z}, V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{b.x, y, b.z}}, {0, -1, 0}, c, tag);
  }
}
// :72
struct Frame { P2 e, n, c; Ring uv; double angle; int edge; };
inline Frame frame(const Ring& ring, int axisEdge = -1) {
  double best = 0; int bi = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = hyp(b.x - a.x, b.z - a.z);
    if (L > best) { best = L; bi = (int)i; }
  }
  if (axisEdge >= 0) bi = axisEdge;
  const P2 a = ring[bi], b = ring[(bi + 1) % ring.size()];
  const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
  const P2 e{(b.x - a.x) / L, (b.z - a.z) / L};
  const P2 n{-e.z, e.x};
  const P2 c = centroid(ring);
  Ring uv;
  for (const P2& p : ring) uv.push_back({(p.x - c.x) * e.x + (p.z - c.z) * e.z, (p.x - c.x) * n.x + (p.z - c.z) * n.z});
  const double angle = jsAtan2(-e.z, e.x);
  return {e, n, c, uv, angle, bi};
}
// :96
inline void place(MeshBuilder& out, const MeshBuilder& part, const Frame& f) {
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double u = part.positions[i], v = part.positions[i + 2];
    out.positions.push_back(f.c.x + f.e.x * u + f.n.x * v); out.positions.push_back(part.positions[i + 1]); out.positions.push_back(f.c.z + f.e.z * u + f.n.z * v);
    const double nu = part.normals[i], nv = part.normals[i + 2];
    out.normals.push_back(f.e.x * nu + f.n.x * nv); out.normals.push_back(part.normals[i + 1]); out.normals.push_back(f.e.z * nu + f.n.z * nv);
  }
  out.uvs.insert(out.uvs.end(), part.uvs.begin(), part.uvs.end());
  out.colors.insert(out.colors.end(), part.colors.begin(), part.colors.end());
  for (auto idx : part.indices) out.indices.push_back(base + idx);
}
// :112
inline Ring rect(double u0, double u1, double v0, double v1) { return {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}; }
struct Bounds { double u0, u1, v0, v1; };
inline Bounds bounds(const Ring& r) {  // :115
  Bounds b{INFINITY, -INFINITY, INFINITY, -INFINITY};
  for (const P2& p : r) b.u0 = jsMin(b.u0, p.x);
  for (const P2& p : r) b.u1 = jsMax(b.u1, p.x);
  for (const P2& p : r) b.v0 = jsMin(b.v0, p.z);
  for (const P2& p : r) b.v1 = jsMax(b.v1, p.z);
  return b;
}
// :121
inline void obox(MeshBuilder& out, const Frame& f, double u, double v, double y0, double y1, double hu, double hv, const Rgb& c, double tag = -1) {
  if (tag < 0) tag = T("concrete");
  MeshBuilder part;
  box(part, u, (y0 + y1) / 2, v, hu, (y1 - y0) / 2, hv, c, tag);
  place(out, part, f);
}
// :128
inline void edgeFace(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, const TowerFace& face) {
  const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
  const P2 m{(a.x + b.x) / 2 - ((b.z - a.z) / L) * 0.6, (a.z + b.z) / 2 + ((b.x - a.x) / L) * 0.6};
  faceBand(out, Ring{a, b, m}, y0, y1, face);
}
// :137
inline Ring simplify(const Ring& ring, double degrees = 6) {
  Ring r = ring;
  bool changed = true;
  while (changed && r.size() > 3) {
    changed = false;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[(i + r.size() - 1) % r.size()], b = r[i], c = r[(i + 1) % r.size()];
      const double t1 = jsAtan2(b.z - a.z, b.x - a.x), t2 = jsAtan2(c.z - b.z, c.x - b.x);
      double d = std::fabs(t2 - t1);
      if (d > M_PI) d = 2 * M_PI - d;
      if (d < (degrees * M_PI) / 180 || hyp(c.x - b.x, c.z - b.z) < 0.3) { r.erase(r.begin() + i); changed = true; break; }
    }
  }
  return r;
}
// :157
inline Ring clipHalf(const Ring& ring, double dx, double dz, double c) {
  auto k = [&](const P2& p) { return dx * p.x + dz * p.z + c; };
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double ka = k(a), kb = k(b);
    if (ka >= 0) out.push_back(a);
    if ((ka >= 0) != (kb >= 0)) { const double t = ka / (ka - kb); out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}); }
  }
  return out;
}
typedef std::array<double, 3> H3;
// :175
inline H3 inside(const P2& a, const P2& b) {
  const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
  const double nx = -(b.z - a.z) / L, nz = (b.x - a.x) / L;
  return {nx, nz, -(nx * a.x + nz * a.z)};
}
// :183
inline double area(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; s = s + p.x * q.z - q.x * p.z; }
  return s / 2;
}
// :190
inline void quoins(MeshBuilder& out, const Ring& ring, double y0, double y1, double w, double d, const Rgb& c, double minEdge = 6, const char* material = "ashlar") {
  const Ring g = insetRing(ring, -d);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = g[i], b = g[(i + 1) % g.size()];
    const double L = hyp(b.x - a.x, b.z - a.z);
    if (L < minEdge) continue;
    const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
    const double k = jsMin(w, L / 3);
    const P2 pairs[2][2] = {{a, {a.x + t.x * k, a.z + t.z * k}}, {{b.x - t.x * k, b.z - t.z * k}, b}};
    for (const auto& pq : pairs) faceBand(out, Ring{pq[0], pq[1]}, y0, y1, F(FaceKind::blank, material, c));
  }
}
inline double heightOf(const Fit& fit, double h) { return fit.height > 0.6 * h && fit.height < 1.6 * h ? fit.height : h; }  // :206

const Rgb DARK_BRONZE{0.2, 0.18, 0.16}, GRANITE_LIGHT{0.66, 0.64, 0.61}, SOFFIT{0.78, 0.78, 0.76};  // :211-213
const Rgb CZ_GLASS{0.3, 0.46, 0.47}, CZ_MULLION{0.2, 0.21, 0.21}, CZ_TILE{0.15, 0.17, 0.2}, CZ_MARBLE{0.19, 0.24, 0.22};  // :218-221

// ---- :231 crownZellerbach
inline void crownZellerbach(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Frame f = frame(ring);
  const double H = heightOf(fit, 99);
  const Ring& uv = f.uv;
  const Bounds b = bounds(uv);
  const double vLong = uv[f.edge].z;
  const double far = vLong > 0 ? b.v0 : b.v1;
  std::vector<double> ends;
  for (const P2& p : uv) if (p.x < b.u0 + 6 || p.x > b.u1 - 6) ends.push_back(p.z);
  double vSlab = vLong > 0 ? INFINITY : -INFINITY;
  for (double e : ends) vSlab = vLong > 0 ? jsMin(vSlab, e) : jsMax(vSlab, e);
  Ring coreP;
  for (const P2& p : uv) if (std::fabs(p.z - vLong) > std::fabs(vSlab - vLong) + 1.5) coreP.push_back(p);
  const Ring slab = rect(b.u0, b.u1, jsMin(vLong, vSlab), jsMax(vLong, vSlab));
  MeshBuilder part;
  const double lift = 6.8, top = H - 4;
  faceBand(part, slab, lift, top, F(FaceKind::curtain, nullptr, CZ_MULLION, CZ_GLASS, 1.75, NAN, 4.1));
  faceBand(part, slab, top, top + 1.2, F(FaceKind::blank, "metal", CZ_MULLION));
  capPolygon(part, slab, top + 1.2, {0.4, 0.4, 0.4}, 0);
  soffit(part, slab, lift, SOFFIT, T("concrete"));
  const Bounds sb = bounds(slab);
  const double bayU = (sb.u1 - sb.u0) / jsRound((sb.u1 - sb.u0) / 8.6);
  for (double u = sb.u0 + 1.2; u <= sb.u1 - 1.1; u += bayU) {
    for (double v : {sb.v0 + 1.4, sb.v1 - 1.4}) box(part, u, lift / 2, v, 0.65, lift / 2, 0.65, CZ_MARBLE, T("granite"));
  }
  const Ring lobby = rect(sb.u0 + 7, sb.u1 - 7, sb.v0 + 4.5, sb.v1 - 4.5);
  faceBand(part, lobby, 0, lift, F(FaceKind::curtain, nullptr, DARK_BRONZE, Rgb{0.42, 0.47, 0.46}, 3.4, NAN, lift));
  if (coreP.size() >= 2) {
    const Bounds cb = bounds(coreP);
    const Ring cr = vLong > 0 ? rect(cb.u0, cb.u1, far, vSlab + 0.5) : rect(cb.u0, cb.u1, vSlab - 0.5, far);
    faceBand(part, cr, 0, top + 3.5, F(FaceKind::blank, "tile", CZ_TILE));
    capPolygon(part, cr, top + 3.5, {0.3, 0.3, 0.31}, 0);
  }
  place(out, part, f);
}

// ---- :271 bushPlazaPavilion
inline void bushPlazaPavilion(MeshBuilder& out, const Fit& fit) {
  const Rgb PAV_ROOF{0.33, 0.28, 0.25}, PAV_ROOF_TOP{0.4, 0.34, 0.3}, CURTAIN{0.9, 0.86, 0.76}, CURTAIN_FOLD{0.8, 0.75, 0.65};
  const Ring ring = towerRing(fit);
  const P2 c = centroid(ring);
  double sumR = 0;
  for (const P2& p : ring) sumR = sumR + hyp(p.x - c.x, p.z - c.z);
  const double R = jsMax(6, jsMin(14, sumR / ring.size()));
  const int N = 18;
  const double plinth = 1.1, eave = plinth + 3.9, rg = R - 1.3;
  prism(out, c.x, c.z, 0, plinth, R + 0.2, 32, GRANITE_LIGHT, T("granite"));
  prism(out, c.x, c.z, plinth - 0.05, plinth + 0.02, R + 0.35, 32, {0.58, 0.57, 0.55}, T("granite"));
  for (int k = 0; k < 3; k++) box(out, c.x, (k + 1) * plinth / 4, c.z - R - 0.5 - (2 - k) * 0.4, 1.6, (k + 1) * plinth / 8, 0.2, GRANITE_LIGHT, T("granite"));
  auto at = [&](double a, double r, double y) -> V3 { return {c.x + jsSin(a) * r, y, c.z + jsCos(a) * r}; };
  for (int i = 0; i < N; i++) {
    const double a0 = ((double)i / N) * M_PI * 2, a1 = ((double)(i + 1) / N) * M_PI * 2, am = (a0 + a1) / 2;
    const V3 n{jsSin(am), 0, jsCos(am)};
    auto panel = [&](double t0, double t1, double y0, double y1, const Rgb& col, double r, double tag) {
      const double A = a0 + (a1 - a0) * t0, B = a0 + (a1 - a0) * t1;
      quad(out, {at(A, r, y0), at(B, r, y0), at(B, r, y1), at(A, r, y1)}, n, col, tag);
    };
    panel(0, 1, plinth, eave, {0.24, 0.29, 0.31}, rg, T("glass"));
    if (i % 6 != 2) {
      panel(0.06, 0.5, plinth + 0.25, eave - 0.7, CURTAIN, rg + 0.02, T("stucco"));
      panel(0.5, 0.94, plinth + 0.25, eave - 0.7, CURTAIN_FOLD, rg + 0.02, T("stucco"));
    }
    const V3 m = at(a0, rg + 0.08, 0);
    box(out, m[0], (plinth + eave) / 2, m[2], 0.08, (eave - plinth) / 2, 0.08, DARK_BRONZE, T("metal"));
  }
  prism(out, c.x, c.z, eave - 0.35, eave, rg + 0.05, N, DARK_BRONZE, T("metal"), rg + 0.05, false);
  { Ring sr;
    for (int k = 0; k < N * 2; k++) sr.push_back({c.x + jsSin((((double)k) / (N * 2)) * M_PI * 2) * R, c.z + jsCos((((double)k) / (N * 2)) * M_PI * 2) * R});
    soffit(out, sr, eave, {0.72, 0.7, 0.66}, T("concrete")); }
  const double peak = eave + 2.0, ridge = eave + 1.1, rr = R * 0.45;
  for (int i = 0; i < N; i++) {
    const double a0 = ((double)i / N) * M_PI * 2, am = ((i + 0.5) / N) * M_PI * 2, a1 = ((double)(i + 1) / N) * M_PI * 2;
    const V3 P0 = at(a0, R, peak), V = at(am, R, eave), P1 = at(a1, R, peak), Q0 = at(a0, rr, ridge), Q1 = at(a1, rr, ridge), Qm = at(am, rr, ridge - 0.25);
    const V3 outward{jsSin(am), 0.35, jsCos(am)};
    const V3 up{outward[0], 1, outward[2]};
    triToward(out, P0, V, Qm, PAV_ROOF, up, T("copper"));
    triToward(out, V, P1, Qm, PAV_ROOF, up, T("copper"));
    triToward(out, P0, Qm, Q0, PAV_ROOF_TOP, {0, 1, 0}, T("copper"));
    triToward(out, P1, Q1, Qm, PAV_ROOF_TOP, {0, 1, 0}, T("copper"));
    triToward(out, P0, V, at(a0, R, eave), PAV_ROOF, outward, T("copper"));
    triToward(out, V, P1, at(a1, R, eave), PAV_ROOF, outward, T("copper"));
    triToward(out, Q0, Qm, {c.x, ridge, c.z}, PAV_ROOF_TOP, {0, 1, 0}, T("copper"));
    triToward(out, Qm, Q1, {c.x, ridge, c.z}, PAV_ROOF_TOP, {0, 1, 0}, T("copper"));
  }
  prism(out, c.x, c.z, ridge, ridge + 0.3, rr * 0.5, 12, {0.3, 0.34, 0.33}, T("glass"));
}

// ---- :354 southernPacificBuilding
inline void southernPacificBuilding(MeshBuilder& out, const Fit& fit) {
  const Rgb SP_BRICK{0.4, 0.24, 0.19}, SP_STONE{0.83, 0.79, 0.7}, WINDOW{0.2, 0.22, 0.25};
  TowerSpec sp; sp.height = 60;
  BaseSpec b; b.height = 10.5; { TowerFace bf = F(FaceKind::punched, "ashlar", SP_STONE, Rgb{0.18, 0.2, 0.22}, 7.2, 0.3, 10.5); bf.arched = true; b.face = bf; } sp.base = b;
  auto tier = [](double to, const TowerFace& f, std::optional<TierCornice> c) { Tier t; t.to = to; t.face = f; t.cornice = c; return t; };
  TowerFace f2 = F(FaceKind::fins, "ashlar", SP_STONE, Rgb{0.24, 0.24, 0.25}, 2.2, 0.42, 4); f2.depth = 0.55;
  sp.tiers = {tier(12, F(FaceKind::blank, "ashlar", SP_STONE), TierCornice{0.7, 1.2, std::nullopt}),
              tier(0.83, F(FaceKind::punched, "brick", SP_BRICK, WINDOW, 1.85, 0.5, 3.9), TierCornice{0.35, 0.5, SP_STONE}),
              tier(0.97, f2, std::nullopt),
              tier(1, F(FaceKind::blank, "ashlar", SP_STONE), TierCornice{2.3, 1.8, SP_STONE})};
  sp.roof = Rgb{0.55, 0.53, 0.5}; sp.penthouse = 1;
  tower(out, fit, sp);
  const double H = heightOf(fit, 60);
  quoins(out, towerRing(fit), 12, H * 0.83, 3.2, 0.3, SP_STONE, 12);
}

// ---- :460 hyattRegency
inline const Ring& HYATT_RING() {
  static const Ring r = {{-0.6, -62.7}, {-1.7, -55.9}, {12.7, -42.0}, {66.9, 10.3}, {60.0, 17.4}, {50.5, 27.1}, {46.4, 26.5}, {42.5, 25.9}, {38.2, 25.2}, {34.3, 24.6}, {30.1, 24.0}, {26.3, 23.4}, {21.7, 22.6}, {18.2, 22.1}, {13.8, 21.4}, {9.4, 20.8}, {5.5, 20.2}, {2.0, 19.6}, {-2.8, 18.9}, {-6.3, 18.3}, {-10.7, 17.7}, {-18.8, 16.4}, {-40.4, 13.1}, {-44.8, 12.4}, {-50.6, 11.5}, {-49.0, 1.4}, {-53.2, 0.8}, {-51.7, -8.8}, {-47.7, -8.2}, {-38.4, -68.5}, {-31.7, -67.4}, {-28.4, -66.9}};
  return r;
}
inline void hyattRegency(MeshBuilder& out, const Fit& fit) {
  const Rgb HY_CONCRETE{0.75, 0.73, 0.68}, HY_TREAD{0.66, 0.64, 0.6}, HY_GLASS{0.2, 0.22, 0.24};
  const Ring ring = simplify(fit.ring && fit.ring->size() >= 3 ? towerRing(fit) : HYATT_RING());
  const double H = heightOf(fit, 83);
  const double fl = (H * 0.78) / 19;
  struct Ed { P2 a, b; double L, t; };
  std::vector<Ed> edges;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; edges.push_back({a, b, hyp(b.x - a.x, b.z - a.z), jsAtan2(b.z - a.z, b.x - a.x)}); }
  std::vector<int> byLen(edges.size());
  for (size_t i = 0; i < edges.size(); i++) byLen[i] = (int)i;
  std::stable_sort(byLen.begin(), byLen.end(), [&](int p, int q) { return (edges[q].L - edges[p].L) < 0; });
  const int northI = byLen[0];
  const Ed north = edges[northI];
  auto off = [&](int e) { double d = std::fmod(std::fabs(edges[e].t - north.t), M_PI); if (d > M_PI / 2) d = M_PI - d; return d; };
  int seI = byLen[1];
  for (int e : byLen) if (e != northI && off(e) > 0.26 && off(e) < 1.2) { seI = e; break; }
  int westI = byLen[2];
  for (int e : byLen) if (e != northI && e != seI && off(e) >= 1.2) { westI = e; break; }
  const Ed se = edges[seI], west = edges[westI];
  const H3 N3 = inside(north.a, north.b), S3 = inside(se.a, se.b), W3 = inside(west.a, west.b);
  const double nx = N3[0], nz = N3[1], nc = N3[2], sx = S3[0], sz = S3[1], sc = S3[2], wx = W3[0], wz = W3[1], wc = W3[2];
  auto dN = [&](const P2& p) { return nx * p.x + nz * p.z + nc; };
  auto dS = [&](const P2& p) { return sx * p.x + sz * p.z + sc; };
  auto dW = [&](const P2& p) { return wx * p.x + wz * p.z + wc; };
  double depth = -INFINITY;
  for (const P2& p : ring) depth = jsMax(depth, dN(p));
  const double WW = 11, SW = jsMin(21, depth * 0.23), CN = jsMin(48, depth * 0.55);
  auto nearer = [](bool lo, double x, double z, double c, double v) -> H3 { return lo ? H3{-x, -z, v - c} : H3{x, z, c - v}; };
  auto clip = [&](const Ring& r, std::initializer_list<H3> hs) { Ring q = r; for (const H3& h : hs) q = q.size() >= 3 ? clipHalf(q, h[0], h[1], h[2]) : q; return q; };
  TowerFace wing = F(FaceKind::bands, nullptr, HY_CONCRETE, Rgb{0.33, 0.33, 0.34}, NAN, 0.58, fl);
  const double hw = fl * 19;
  const Ring W = clip(ring, {nearer(true, wx, wz, wc, WW)});
  const Ring S = clip(ring, {nearer(false, wx, wz, wc, WW), nearer(true, sx, sz, sc, SW)});
  const Ring Cb = clip(ring, {nearer(false, wx, wz, wc, WW), nearer(false, sx, sz, sc, SW), nearer(false, nx, nz, nc, CN)});
  for (const Ring* rp : {&W, &S}) {
    const Ring& r = *rp;
    if (r.size() < 3 || std::fabs(area(r)) < 20) continue;
    faceBand(out, towerRing(ringFit(r)), 0, hw, wing);
    faceBand(out, towerRing(ringFit(r)), hw, hw + 1.2, F(FaceKind::blank, nullptr, HY_CONCRETE));
    capPolygon(out, r, hw + 1.2, {0.6, 0.58, 0.54}, 0);
  }
  auto aK = [&](double k) { return (CN / 16) * (k - 3); };
  auto bK = [&](double k) { return SW + 2.6 * (depth / 82) * (18 - k); };
  const Ring atrium = clip(ring, {nearer(false, wx, wz, wc, WW), nearer(false, sx, sz, sc, SW), nearer(true, nx, nz, nc, CN)});
  auto L = [&](double k) -> Ring { return k >= 19 ? atrium : clip(atrium, {nearer(true, nx, nz, nc, aK(k)), nearer(false, sx, sz, sc, bK(k))}); };
  auto on = [&](const P2& p, const P2& q, const std::function<double(const P2&)>& f, double v) { return std::fabs(f(p) - v) < 0.05 && std::fabs(f(q) - v) < 0.05; };
  const std::function<double(const P2&)> fN = dN, fS = dS, fW = dW;
  TowerFace riser = F(FaceKind::fins, nullptr, HY_CONCRETE, HY_GLASS, 3.2, 0.28, fl); riser.depth = 0.6;
  for (int k = 3; k <= 18; k++) {
    const double y = k * fl;
    const Ring hi = L(k + 1);
    const std::vector<Ring> pieces = {clip(hi, {nearer(false, nx, nz, nc, aK(k))}), clip(hi, {nearer(true, nx, nz, nc, aK(k)), nearer(true, sx, sz, sc, bK(k))})};
    for (const Ring& pc : pieces) {
      if (pc.size() < 3 || std::fabs(area(pc)) < 1) continue;
      capPolygon(out, pc, y, HY_TREAD, 0);
      for (size_t i = 0; i < pc.size(); i++) {
        const P2 p = pc[i], q = pc[(i + 1) % pc.size()];
        if (hyp(q.x - p.x, q.z - p.z) < 0.3) continue;
        bool interior = false;
        for (int j = 4; j <= 19 && !interior; j++) interior = on(p, q, fN, aK(j)) || on(p, q, fS, bK(j));
        interior = interior || on(p, q, fW, WW) || on(p, q, fS, SW) || on(p, q, fN, CN);
        if (!interior) faceBand(out, Ring{p, q}, 0, y, wing);
      }
    }
    const Ring lo = L(k);
    if (lo.size() >= 3 && k > 3) {
      for (size_t i = 0; i < lo.size(); i++) {
        const P2 p = lo[i], q = lo[(i + 1) % lo.size()];
        if (hyp(q.x - p.x, q.z - p.z) < 0.3) continue;
        if (on(p, q, fN, aK(k)) || on(p, q, fS, bK(k))) faceBand(out, Ring{p, q}, y - fl, y, riser);
      }
    }
  }
  if (Cb.size() >= 3) {
    const Ring cr = towerRing(ringFit(Cb));
    const double hc = H - 12;
    TowerFace sv = F(FaceKind::fins, nullptr, HY_CONCRETE, Rgb{0.3, 0.3, 0.3}, 2.4, 0.55, fl); sv.depth = 0.5;
    faceBand(out, cr, 0, hc, sv);
    capPolygon(out, cr, hc, {0.6, 0.58, 0.54}, 0);
    const P2 c = centroid(cr);
    const Frame f = frame(ring, northI);
    const double cu = (c.x - f.c.x) * f.e.x + (c.z - f.c.z) * f.e.z;
    const double cv = (c.x - f.c.x) * f.n.x + (c.z - f.c.z) * f.n.z;
    prism(out, c.x, c.z, hc, hc + 7.5, 8.5, 20, {0.24, 0.26, 0.28}, T("glass"));
    prism(out, c.x, c.z, hc + 7.5, hc + 8.3, 9, 20, HY_CONCRETE, T("concrete"));
    auto ring4 = [&](double y0, double y1, double half, double w) {
      const Rgb cc{0.88, 0.86, 0.8};
      obox(out, f, cu, cv - half + w / 2, y0, y1, half, w / 2, cc);
      obox(out, f, cu, cv + half - w / 2, y0, y1, half, w / 2, cc);
      obox(out, f, cu - half + w / 2, cv, y0, y1, w / 2, half - w, cc);
      obox(out, f, cu + half - w / 2, cv, y0, y1, w / 2, half - w, cc);
    };
    ring4(hc + 2.5, hc + 4, 10.5, 1.6);
    ring4(hc + 9, hc + 11, 13, 2.2);
    obox(out, f, cu, cv, hc + 8.3, hc + 9.6, 9.5, 9.5, HY_CONCRETE);
    obox(out, f, cu, cv, hc + 9.2, hc + 10.2, 12.5, 0.8, {0.88, 0.86, 0.8});
    obox(out, f, cu, cv, hc + 9.2, hc + 10.2, 0.8, 12.5, {0.88, 0.86, 0.8});
  }
}

// ---- :736 hobartBuilding
inline void hobartBuilding(MeshBuilder& out, const Fit& fit) {
  const Rgb HOBART_TC{0.82, 0.77, 0.72}, WINDOW{0.2, 0.22, 0.25};
  const Ring ring = towerRing(fit);
  const double H = heightOf(fit, 86);
  const P2 c = centroid(ring);
  P2 far = ring[0];
  for (const P2& p : ring) if (hyp(p.x - c.x, p.z - c.z) > hyp(far.x - c.x, far.z - c.z)) far = p;
  const double L = jsOr1(hyp(c.x - far.x, c.z - far.z));
  const double dx = (c.x - far.x) / L, dz = (c.z - far.z) / L;
  const Ring towerRingTop = clipHalf(ring, -dx, -dz, dx * far.x + dz * far.z + 25);
  const TowerFace block = F(FaceKind::punched, "terracotta", HOBART_TC, WINDOW, 2.3, 0.45, 3.9);
  const TowerFace shop = F(FaceKind::curtain, nullptr, {0.3, 0.27, 0.25}, Rgb{0.26, 0.28, 0.3}, 3, NAN, 8);
  {
    TowerSpec sp; sp.height = H;
    BaseSpec b; b.height = 8; b.face = shop; sp.base = b;
    Tier t; t.to = 0.42; t.face = block; t.cornice = TierCornice{1.1, 1, std::nullopt}; sp.tiers = {t};
    sp.roof = Rgb{0.5, 0.48, 0.46};
    tower(out, fit, sp);
  }
  if (towerRingTop.size() >= 3) {
    const Ring t = towerRing(ringFit(towerRingTop));
    const double y0 = H * 0.42, arcade = H * 0.86;
    faceBand(out, t, y0, arcade, F(FaceKind::punched, "terracotta", HOBART_TC, WINDOW, 2.2, 0.44, 3.9));
    { TowerFace a = F(FaceKind::punched, "terracotta", HOBART_TC, Rgb{0.2, 0.22, 0.24}, 2.2, 0.4, 4.2); a.arched = true; faceBand(out, t, arcade, H - 3.5, a); }
    quoins(out, t, y0, H - 3.5, 1.6, 0.35, HOBART_TC, 4, "terracotta");
    TowerSpec sp; sp.height = H - 3.4;
    Tier tt; tt.to = 1; tt.face = F(FaceKind::blank, "terracotta", HOBART_TC); tt.cornice = TierCornice{1.9, 1.6, HOBART_TC}; sp.tiers = {tt};
    sp.roof = Rgb{0.55, 0.55, 0.5};
    Crown cr; cr.kind = "hip"; cr.height = 3.4; cr.inset = 2.6; cr.colour = Rgb{0.62, 0.64, 0.58}; sp.crown = cr;
    tower(out, ringFit(towerRingTop, H - 3.4), sp);
  }
}

// ---- :825 oneSansomeHall
inline void oneSansomeHall(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = heightOf(fit, 14);
  { TowerFace a = F(FaceKind::fins, "ashlar", {0.84, 0.82, 0.76}, Rgb{0.22, 0.24, 0.25}, 4.2, 0.34, H - 3.4); a.depth = 0.85; faceBand(out, ring, 0, H - 3.4, a); }
  faceBand(out, ring, H - 3.4, H - 0.8, F(FaceKind::blank, "ashlar", {0.84, 0.82, 0.76}));
  faceBand(out, insetRing(ring, -0.5), H - 0.8, H, F(FaceKind::blank, "ashlar", {0.86, 0.84, 0.78}));
  const Ring inner = insetRing(ring, 2.6);
  capPolygon(out, inner, H - 1.6, {0.3, 0.42, 0.45}, T("glass"));
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], A = inner[i], B = inner[(i + 1) % inner.size()];
    quad(out, {V3{a.x, H, a.z}, V3{b.x, H, b.z}, V3{B.x, H, B.z}, V3{A.x, H, A.z}}, {0, 1, 0}, {0.6, 0.58, 0.55}, T("ashlar"));
  }
}

// ---- :957 heinemanBuilding
inline void heinemanBuilding(MeshBuilder& out, const Fit& fit) {
  const Rgb WINDOW{0.2, 0.22, 0.25};
  const Ring ring = towerRing(fit);
  const double H = heightOf(fit, 34);
  const Rgb stone{0.78, 0.76, 0.72}, bay{0.55, 0.47, 0.25};
  faceBand(out, ring, 0, H, F(FaceKind::blank, "terracotta", stone));
  capPolygon(out, ring, H, {0.45, 0.44, 0.42}, 0);
  int front = 0; double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = hyp(b.x - a.x, b.z - a.z), m = (a.z + b.z) / 2;
    if (L > 14) continue;
    if (m < best) { best = m; front = (int)i; }
  }
  const P2 a = ring[front], b = ring[(front + 1) % ring.size()];
  const double L = jsOr1(hyp(b.x - a.x, b.z - a.z));
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
  edgeFace(out, a, b, 0, 6, F(FaceKind::curtain, nullptr, {0.3, 0.28, 0.24}, Rgb{0.24, 0.26, 0.28}, 2.4, NAN, 6));
  edgeFace(out, a, b, 6, H, F(FaceKind::punched, "terracotta", stone, WINDOW, 2.4, 0.5, 3.3));
  auto P = [&](double u, double o) -> P2 { return {a.x + tx * u + nx * o, a.z + tz * u + nz * o}; };
  const Ring bayRing = {P(L * 0.18, 0.05), P(L * 0.82, 0.05), P(L * 0.78, 0.85), P(L * 0.22, 0.85)};
  { TowerFace bf = F(FaceKind::punched, "metal", bay, Rgb{0.26, 0.3, 0.3}, 1.5, 0.22, 3.3); bf.arched = false; faceBand(out, towerRing(ringFit(bayRing)), 6.2, H - 4.5, bf); }
  capPolygon(out, bayRing, H - 4.5, bay, T("metal"));
  const P2 g0 = P(L * 0.12, 0.6), g1 = P(L * 0.88, 0.6), gm = P(L * 0.5, 0.6);
  triToward(out, {g0.x, H - 4.5, g0.z}, {g1.x, H - 4.5, g1.z}, {gm.x, H + 1.2, gm.z}, stone, {nx, 0, nz}, T("terracotta"));
  for (double u : {L * 0.1, L * 0.9}) {
    const P2 p = P(u, 0.35);
    box(out, p.x, H - 2, p.z, 0.5, 3.4, 0.5, stone, T("terracotta"));
    box(out, p.x, H + 1.6, p.z, 0.25, 1.2, 0.25, stone, T("terracotta"));
  }
}

// ---- :1009 plazaKiosk
inline void plazaKiosk(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Frame f = frame(ring);
  const Bounds b = bounds(f.uv);
  const double h0 = 3.2, h1 = 4.4;
  MeshBuilder part;
  const Rgb GL{0.28, 0.4, 0.42};
  auto wall = [&](double u0, double u1, double v, double y1a, double y1b, const V3& n) {
    quad(part, {V3{u0, 0, v}, V3{u1, 0, v}, V3{u1, y1a, v}, V3{u0, y1b, v}}, n, GL, T("glass"));
  };
  wall(b.u0, b.u1, b.v0, h0, h0, {0, 0, -1});
  wall(b.u1, b.u0, b.v1, h1, h1, {0, 0, 1});
  quad(part, {V3{b.u0, 0, b.v1}, V3{b.u0, 0, b.v0}, V3{b.u0, h0, b.v0}, V3{b.u0, h1, b.v1}}, {-1, 0, 0}, GL, T("glass"));
  quad(part, {V3{b.u1, 0, b.v0}, V3{b.u1, 0, b.v1}, V3{b.u1, h1, b.v1}, V3{b.u1, h0, b.v0}}, {1, 0, 0}, GL, T("glass"));
  const Rgb R{0.35, 0.36, 0.37};
  quad(part, {V3{b.u0 - 0.4, h0 + 0.5, b.v0 - 0.4}, V3{b.u1 + 0.4, h0 + 0.5, b.v0 - 0.4}, V3{b.u1 + 0.4, h1 + 0.5, b.v1 + 0.4}, V3{b.u0 - 0.4, h1 + 0.5, b.v1 + 0.4}}, {0, 1, 0}, R, T("metal"));
  quad(part, {V3{b.u1 + 0.4, h0, b.v0 - 0.4}, V3{b.u0 - 0.4, h0, b.v0 - 0.4}, V3{b.u0 - 0.4, h0 + 0.5, b.v0 - 0.4}, V3{b.u1 + 0.4, h0 + 0.5, b.v0 - 0.4}}, {0, 0, -1}, R, T("metal"));
  quad(part, {V3{b.u0 - 0.4, h1, b.v1 + 0.4}, V3{b.u1 + 0.4, h1, b.v1 + 0.4}, V3{b.u1 + 0.4, h1 + 0.5, b.v1 + 0.4}, V3{b.u0 - 0.4, h1 + 0.5, b.v1 + 0.4}}, {0, 0, 1}, R, T("metal"));
  place(out, part, f);
}

// ---- :1059 oneMaritimePlaza
inline void oneMaritimePlaza(MeshBuilder& out, const Fit& fit) {
  const Rgb OMP_STEEL{0.16, 0.14, 0.12}, OMP_GLASS{0.47, 0.54, 0.62}, OMP_SPANDREL{0.3, 0.31, 0.33};
  const Ring ring = towerRing(fit);
  const double H = heightOf(fit, 121);
  const double PODIUM = 9, PARAPET = 2.4;
  const double top = H - 0.9;
  {
    TowerSpec sp; sp.height = 121;
    BaseSpec b; b.height = PODIUM; b.face = F(FaceKind::blank, "concrete", {0.22, 0.21, 0.2}); sp.base = b;
    sp.tiers = {[&] { Tier t; t.to = 1; t.face = F(FaceKind::curtain, "metal", OMP_SPANDREL, OMP_GLASS, 3.4, NAN, 4.1); return t; }()};
    sp.roof = Rgb{0.3, 0.3, 0.31};
    Crown cr; cr.kind = "parapet"; cr.height = PARAPET; cr.colour = OMP_STEEL; cr.material = "metal"; sp.crown = cr;
    tower(out, fit, sp);
  }
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size(); cz /= ring.size();
  box(out, cx, top + 2.4, cz, 7, 2.4, 5, {0.26, 0.25, 0.25}, T("metal"));
  double longest = 0;
  for (size_t i = 0; i < ring.size(); i++) longest = jsMax(longest, edgeAt(ring, (int)i).L);
  const double module = longest / 3;
  const int BANDS = 5;
  const double span = (top - PODIUM) / BANDS;
  const double OUT = 0.75, DEEP = 0.45, WIDE = 0.55;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 6) continue;
    const double n = jsMax(1, jsRound(e.L / module));
    const double bw = e.L / n;
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * OUT, y, e.a.z + e.tz * u + e.nz * OUT}; };
    for (int k = 0; k <= BANDS; k++) {
      const double y = PODIUM + k * span;
      beam(out, P(0, y), P(e.L, y), DEEP, OMP_STEEL, k == 0 || k == BANDS ? 0.75 : 0.5);
    }
    for (int k = 0; k <= n; k++) {
      const double r = k == 0 || k == n ? 0.6 : 0.38;
      beam(out, P(k * bw, PODIUM), P(k * bw, top), r, OMP_STEEL);
    }
    for (int b = 0; b < BANDS; b++) {
      const double y0 = PODIUM + b * span, y1 = y0 + span;
      for (int k = 0; k < n; k++) {
        const double u0 = k * bw, u1 = u0 + bw;
        beam(out, P(u0, y0), P(u1, y1), DEEP, OMP_STEEL, WIDE);
        beam(out, P(u1, y0), P(u0, y1), DEEP, OMP_STEEL, WIDE);
      }
    }
  }
}

// ---- dispatch
inline bool has(const std::string& key) {
  static const char* K[] = {"oneMaritimePlaza", "crownZellerbach", "bushPlazaPavilion", "southernPacificBuilding", "hyattRegency", "hobartBuilding", "oneSansomeHall", "heinemanBuilding", "plazaKiosk"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "oneMaritimePlaza") oneMaritimePlaza(out, fit);
  else if (key == "crownZellerbach") crownZellerbach(out, fit);
  else if (key == "bushPlazaPavilion") bushPlazaPavilion(out, fit);
  else if (key == "southernPacificBuilding") southernPacificBuilding(out, fit);
  else if (key == "hyattRegency") hyattRegency(out, fit);
  else if (key == "hobartBuilding") hobartBuilding(out, fit);
  else if (key == "oneSansomeHall") oneSansomeHall(out, fit);
  else if (key == "heinemanBuilding") heinemanBuilding(out, fit);
  else if (key == "plazaKiosk") plazaKiosk(out, fit);
  else return false;
  return true;
}

}  // namespace sf_market_east_ts
}  // namespace geo
