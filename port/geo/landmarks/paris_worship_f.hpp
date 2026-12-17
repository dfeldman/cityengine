// landmarks/paris/worship.ts — eglisesSaintsArchanges (:1096), synagogueChasseloup (:1217). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_e.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1082-1095 constants (SA_*)
constexpr double SA_WING_H = 8.6, SA_EAVES = 10.8, SA_RIDGE = 17.2, SA_NAVE_W = 11.0, SA_WALL_OVER = 0.0, SA_WIN_W = 4.4, SA_WIN_Y = 4.4,
                 SA_WIN_H = 7.6, SA_DOOR_W = 2.4, SA_DOOR_H = 3.6, SA_BUTT_W = 1.1, SA_BUTT_OUT = 0.8, SA_SPIRE_Z = 0.55, SA_SPIRE_TOP = 29.0,
                 SA_SPIRE_R = 1.3;
// worship.ts:1198-1216 constants (SCL_*)
constexpr double SCL_NAVE_H = 8.8, SCL_RIDGE = 13.9, SCL_SIDE_H = 5.4, SCL_NAVE_FRAC = 0.62, SCL_NAVE_LEN = 14, SCL_PIL_W = 0.9, SCL_RAKE_W = 0.5,
                 SCL_ARCH_W = 6.2, SCL_ARCH_Y0 = 3.7, SCL_ARCH_TOP = 10.4, SCL_ROSE_R = 2.0, SCL_ROSE_Y = 7.5, SCL_PORTAL_W = 1.8, SCL_PORTAL_H = 3.3,
                 SCL_FLANK_PITCH = 2.7, SCL_FLANK_W = 1.0, SCL_FLANK_H = 3.0, SCL_FLANK_Y = 1.5, SCL_FIRST_SEG = 3.6;
constexpr bool SCL_FACADE_LONGER = true;

// the `quad` every one of these builders defines: winding flipped to face `o`, normal o as given
struct OutQuad {
  MeshBuilder& out;
  void operator()(const std::array<V3, 4>& p, const V3& o, const Rgb& col, double tag) const {
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V3 c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V3, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V3, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, UVQ, col, tag);
  }
};
// the ring-simplification both Neuilly-style builders run (worship.ts:962 / :1248)
inline Ring swSimplifyRing(const Ring& ring) {
  Ring sr = ring;
  for (int guard = 0; guard < 60; guard++) {
    const int m = (int)sr.size();
    if (m <= 4) break;
    int hit = -1;
    for (int i = 0; i < m && hit < 0; i++) if (jsHypot({sr[(i + 1) % m].x - sr[i].x, sr[(i + 1) % m].z - sr[i].z}) < SNY_MIN_EDGE) hit = (i + 1) % m;
    for (int i = 0; i < m && hit < 0; i++) {
      const P2 A = sr[(i + m - 1) % m], B = sr[i], C = sr[(i + 1) % m];
      const double t = std::fabs(jsAtan2((B.x - A.x) * (C.z - B.z) - (B.z - A.z) * (C.x - B.x), (B.x - A.x) * (C.x - B.x) + (B.z - A.z) * (C.z - B.z)));
      if (t < SNY_STRAIGHT) hit = i;
    }
    if (hit < 0) break;
    sr.erase(sr.begin() + hit);
  }
  return sr;
}
inline Ring swOrientedRing(const Fit& fit) {
  const Ring ring0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < ring0.size(); i++) { const P2& p = ring0[i]; const P2& q = ring0[(i + 1) % ring0.size()]; area += p.x * q.z - q.x * p.z; }
  return area < 0 ? Ring(ring0.rbegin(), ring0.rend()) : ring0;
}
}  // namespace worship_more_ts

// worship.ts:1096 eglisesSaintsArchanges
inline void eglisesSaintsArchanges(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#cdc3a9"), dark = hex("#2b2f36"), slate = hex("#4a4e57"), glass = hex("#2e3a4a"), trim = hex("#b9ae90"), lead = hex("#5d6168");
  const double MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:1099
  const int n = (int)ring.size();
  OutQuad quad{out};
  auto zAt = [&](double x) -> std::array<double, 2> {  // worship.ts:1112
    double lo = INFINITY, hi = -INFINITY;
    for (int i = 0; i < n; i++) {
      const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
      if ((p.x - x) * (q.x - x) > 0 || p.x == q.x) continue;
      const double z = p.z + ((x - p.x) / (q.x - p.x)) * (q.z - p.z);
      lo = jsMin(lo, z); hi = jsMax(hi, z);
    }
    return lo == INFINITY ? std::array<double, 2>{-fit.hz, fit.hz} : std::array<double, 2>{lo, hi};
  };
  double fx0 = INFINITY, fx1 = -INFINITY;  // worship.ts:1123
  for (const P2& r : ring) if (r.z < -fit.hz + 3) { fx0 = jsMin(fx0, r.x); fx1 = jsMax(fx1, r.x); }
  if (fx0 == INFINITY) { fx0 = -fit.hx; fx1 = fit.hx; }
  const double nc = (fx0 + fx1) / 2, nx0 = nc - SA_NAVE_W / 2, nx1 = nc + SA_NAVE_W / 2;
  const double zf0 = zAt(nc)[0], zb = zAt(nc)[1];
  const double zf = zf0 - SA_WALL_OVER;
  for (int i = 0; i < n; i++) {  // worship.ts:1129
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, SA_WING_H, q.z}, {p.x, SA_WING_H, p.z}}}, o, stone, 0);
    const std::array<V, 4> v = {{{p.x, SA_WING_H - 0.3, p.z}, {q.x, SA_WING_H - 0.3, q.z}, {q.x, SA_WING_H, q.z}, {p.x, SA_WING_H, p.z}}};
    quad({{{v[0][0] + o[0] * 0.12, v[0][1], v[0][2] + o[2] * 0.12}, {v[1][0] + o[0] * 0.12, v[1][1], v[1][2] + o[2] * 0.12},
           {v[2][0] + o[0] * 0.12, v[2][1], v[2][2] + o[2] * 0.12}, {v[3][0] + o[0] * 0.12, v[3][1], v[3][2] + o[2] * 0.12}}}, o, trim, 0);
  }
  capPolygon(out, ring, SA_WING_H, slate, MET);  // worship.ts:1135
  auto wallQ = [&](double xx, const V& o) { quad({{{xx, 0, zf}, {xx, 0, zb}, {xx, SA_EAVES, zb}, {xx, SA_EAVES, zf}}}, o, stone, 0); };  // worship.ts:1138
  wallQ(nx0, {-1, 0, 0}); wallQ(nx1, {1, 0, 0});
  auto gable = [&](double z, const V& o, const Rgb& col, double tag) { quad({{{nx0, SA_EAVES, z}, {nx1, SA_EAVES, z}, {nc, SA_RIDGE, z}, {nc, SA_RIDGE, z}}}, o, col, tag); };
  gable(zf, {0, 0, -1}, stone, 0); gable(zb, {0, 0, 1}, stone, 0);
  quad({{{nx0 - 0.4, SA_EAVES - 0.05, zf - 0.2}, {nc, SA_RIDGE + 0.1, zf - 0.2}, {nc, SA_RIDGE + 0.1, zb + 0.2}, {nx0 - 0.4, SA_EAVES - 0.05, zb + 0.2}}}, {-0.8, 0.6, 0}, slate, MET);  // worship.ts:1144
  quad({{{nx1 + 0.4, SA_EAVES - 0.05, zf - 0.2}, {nc, SA_RIDGE + 0.1, zf - 0.2}, {nc, SA_RIDGE + 0.1, zb + 0.2}, {nx1 + 0.4, SA_EAVES - 0.05, zb + 0.2}}}, {0.8, 0.6, 0}, slate, MET);
  for (const double s : {-1.0, 1.0}) {  // worship.ts:1147
    const double xe = nc + s * (SA_NAVE_W / 2 + 0.25);
    quad({{{xe, SA_EAVES - 0.1, zf - 0.22}, {nc, SA_RIDGE + 0.3, zf - 0.22}, {nc, SA_RIDGE + 0.55, zf - 0.22}, {xe, SA_EAVES + 0.15, zf - 0.22}}}, {0, 0, -1}, trim, 0);
  }
  auto F = [&](double x0, double x1, double y0, double y1, double d, const Rgb& col, double tag = 0) {  // worship.ts:1152
    quad({{{x0, y0, zf - d}, {x1, y0, zf - d}, {x1, y1, zf - d}, {x0, y1, zf - d}}}, {0, 0, -1}, col, tag);
  };
  auto pointed = [&](double xc, double y0, double w, double h, double d, const Rgb& col, double tag = 0) {  // worship.ts:1156
    const double hh = w * 0.95, yb = y0 + h - hh;
    F(xc - w / 2, xc + w / 2, y0, yb, d, col, tag);
    quad({{{xc - w / 2, yb, zf - d}, {xc + w / 2, yb, zf - d}, {xc, y0 + h, zf - d}, {xc, y0 + h, zf - d}}}, {0, 0, -1}, col, tag);
  };
  pointed(nc, SA_WIN_Y - 0.35, SA_WIN_W + 0.7, SA_WIN_H + 0.55, 0.05, trim);  // worship.ts:1161
  pointed(nc, SA_WIN_Y, SA_WIN_W, SA_WIN_H, 0.1, glass);
  for (const double dx : {-SA_WIN_W / 6, SA_WIN_W / 6}) F(nc + dx - 0.07, nc + dx + 0.07, SA_WIN_Y, SA_WIN_Y + SA_WIN_H - SA_WIN_W * 0.5, 0.16, trim);
  F(nc - SA_WIN_W / 2, nc + SA_WIN_W / 2, SA_WIN_Y + 3.2, SA_WIN_Y + 3.35, 0.16, trim);
  pointed(nc, 0, SA_DOOR_W + 0.7, SA_DOOR_H + 0.5, 0.05, trim);
  pointed(nc, 0, SA_DOOR_W, SA_DOOR_H, 0.1, dark);
  F(nc - SA_NAVE_W / 2, nc + SA_NAVE_W / 2, SA_WIN_Y - 0.9, SA_WIN_Y - 0.75, 0.08, trim);
  {  // worship.ts:1169
    const double r = 0.75, cy = SA_RIDGE - 2.3; const int m = 12;
    for (int i = 0; i < m; i++) {
      const double a0 = ((double)i / m) * M_PI * 2, a1 = ((double)(i + 1) / m) * M_PI * 2;
      quad({{{nc, cy, zf - 0.1}, {nc + jsCos(a0) * r, cy + jsSin(a0) * r, zf - 0.1}, {nc + jsCos(a1) * r, cy + jsSin(a1) * r, zf - 0.1}, {nc, cy, zf - 0.1}}}, {0, 0, -1}, i % 2 ? trim : glass, 0);
    }
  }
  auto butt = [&](double x0, double x1, double z0, double z1, double h) {  // worship.ts:1176
    block(out, x0, x1, z0, z1, 0, h, stone);
    block(out, x0 + 0.1, x1 - 0.1, z0 + 0.1, z1 - 0.1, h, h + 0.35, trim);
  };
  for (const double s : {-1.0, 1.0}) {  // worship.ts:1180
    const double xs = s < 0 ? nx0 - SA_BUTT_OUT : nx1;
    butt(xs, xs + SA_BUTT_OUT, zf - SA_BUTT_OUT, zf + 0.5, SA_EAVES - 1.5);
    for (double z = zf + 3.5; z < zb - 2; z += 4) butt(xs, xs + SA_BUTT_OUT, z, z + SA_BUTT_W, SA_EAVES - 2.5);
  }
  const double sz = zf + (zb - zf) * SA_SPIRE_Z;  // worship.ts:1185
  prism(out, nc, sz, SA_RIDGE, SA_RIDGE + 2.0, SA_SPIRE_R * 1.1, 8, slate, MET, SA_SPIRE_R);
  prism(out, nc, sz, SA_RIDGE + 2.0, SA_SPIRE_TOP, SA_SPIRE_R, 8, lead, MET, 0.05);
}

// worship.ts:1217 synagogueChasseloup
inline void synagogueChasseloup(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#d9c8a0"), brick = hex("#c9a860"), dark = hex("#2e2a28"), glass = hex("#3a3f4a"), slate = hex("#5c5f66"),
            door = hex("#6a3f24"), band = hex("#e6dab8"), iron = hex("#26262a");
  const double BRK = surfaceTag("brick"), MET = surfaceTag("metal");
  using V = V3;
  using Fn = std::function<V(double, double, double)>;
  const Ring ring = swOrientedRing(fit);  // worship.ts:1221
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  OutQuad quad{out};
  for (int i = 0; i < n; i++) {  // worship.ts:1236
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, SCL_SIDE_H, q.z}, {p.x, SCL_SIDE_H, p.z}}}, o, stone, 0);
    const double k = 0.15;
    quad({{{p.x + o[0] * k, SCL_SIDE_H - 0.3, p.z + o[2] * k}, {q.x + o[0] * k, SCL_SIDE_H - 0.3, q.z + o[2] * k}, {q.x + o[0] * k, SCL_SIDE_H + 0.05, q.z + o[2] * k}, {p.x + o[0] * k, SCL_SIDE_H + 0.05, p.z + o[2] * k}}}, o, band, 0);
  }
  capPolygon(out, ring, SCL_SIDE_H + 0.05, slate, MET);  // worship.ts:1244
  const Ring sr = swSimplifyRing(ring);  // worship.ts:1246
  const int sn = (int)sr.size();
  auto el = [&](int i) -> double { return jsHypot({sr[(i + 1) % sn].x - sr[i].x, sr[(i + 1) % sn].z - sr[i].z}); };  // worship.ts:1260
  int bi = 0;
  for (int i = 0; i < sn; i++) if (el(i) > el(bi)) bi = i;
  const int nextI = (bi + 1) % sn, prevI = (bi + sn - 1) % sn;
  const bool useNext = SCL_FACADE_LONGER ? el(nextI) >= el(prevI) : el(nextI) <= el(prevI);
  const int fi = useNext ? nextI : prevI;
  const P2 a = sr[fi], b = sr[(fi + 1) % sn];
  const double W = el(fi), ux = (b.x - a.x) / W, uz = (b.z - a.z) / W;
  double nx = -uz, nz = ux;
  if ((a.x - cx) * nx + (a.z - cz) * nz < 0) { nx = -nx; nz = -nz; }
  const Fn P = [&](double s, double y, double d) -> V { return {a.x + ux * s + nx * d, y, a.z + uz * s + nz * d}; };  // worship.ts:1271
  const V O = {nx, 0, nz};
  auto F = [&](double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag) {
    quad({P(s0, y0, d), P(s1, y0, d), P(s1, y1, d), P(s0, y1, d)}, O, col, tag);
  };
  auto archF = [&](double sc, double y0, double w, double h, double d, const Rgb& col, double tag, const V& o, const Fn& fr) {  // worship.ts:1276
    const double yb = y0 + h - w / 2, r = w / 2;
    quad({fr(sc - r, y0, d), fr(sc + r, y0, d), fr(sc + r, yb, d), fr(sc - r, yb, d)}, o, col, tag);
    const int N = 8;
    for (int k = 0; k < N; k++) {
      const double a0 = ((double)k / N) * M_PI, a1 = ((double)(k + 1) / N) * M_PI;
      quad({fr(sc + jsCos(a0) * r, yb + jsSin(a0) * r, d), fr(sc + jsCos(a1) * r, yb + jsSin(a1) * r, d), fr(sc, yb, d), fr(sc, yb, d)}, o, col, tag);
    }
  };
  const double nw = jsMin(W - 2, W * SCL_NAVE_FRAC), s0 = (W - nw) / 2, s1 = s0 + nw, sm = W / 2;  // worship.ts:1286
  const double depth = SCL_NAVE_LEN;
  quad({P(s0, 0, 0), P(s1, 0, 0), P(s1, SCL_NAVE_H, 0), P(s0, SCL_NAVE_H, 0)}, O, brick, BRK);  // worship.ts:1289
  quad({P(s0, SCL_NAVE_H, 0), P(s1, SCL_NAVE_H, 0), P(sm, SCL_RIDGE, 0), P(sm, SCL_RIDGE, 0)}, O, brick, BRK);
  const V Ob = {-nx, 0, -nz}, Ou = {ux, 0, uz}, Ou2 = {-ux, 0, -uz};
  quad({P(s0, 0, -depth), P(s1, 0, -depth), P(s1, SCL_NAVE_H, -depth), P(s0, SCL_NAVE_H, -depth)}, Ob, stone, 0);
  quad({P(s0, SCL_NAVE_H, -depth), P(s1, SCL_NAVE_H, -depth), P(sm, SCL_RIDGE, -depth), P(sm, SCL_RIDGE, -depth)}, Ob, stone, 0);
  for (int pass = 0; pass < 2; pass++) {  // worship.ts:1294
    const double s = pass == 0 ? s0 : s1;
    const V& o = pass == 0 ? Ou2 : Ou;
    const bool isU = pass == 1;
    quad({P(s, SCL_SIDE_H, 0), P(s, SCL_SIDE_H, -depth), P(s, SCL_NAVE_H, -depth), P(s, SCL_NAVE_H, 0)}, o, stone, 0);
    const double e = isU ? 0.04 : -0.04;
    for (double d = 1.6; d < depth - 1; d += 2.6) quad({P(s + o[0] * 0 + e, SCL_SIDE_H + 0.5, -d), P(s + e, SCL_SIDE_H + 0.5, -d - 1.0), P(s + e, SCL_NAVE_H - 0.5, -d - 1.0), P(s + e, SCL_NAVE_H - 0.5, -d)}, o, glass, 0);
  }
  const double rise = SCL_RIDGE - SCL_NAVE_H, ov = 0.35;  // worship.ts:1298
  for (const double t : {-1.0, 1.0}) {
    const double se = t < 0 ? s0 - ov : s1 + ov, ye = SCL_NAVE_H - ov * (rise / (nw / 2));
    const double slope = jsHypot({nw / 2, rise});
    const V oo = {ux * t * rise / slope, (nw / 2) / slope, uz * t * rise / slope};
    quad({P(se, ye, 0.3), P(sm, SCL_RIDGE + 0.1, 0.3), P(sm, SCL_RIDGE + 0.1, -depth - 0.3), P(se, ye, -depth - 0.3)}, oo, slate, MET);
  }
  F(s0, s0 + SCL_PIL_W, 0, SCL_NAVE_H, 0.1, stone, 0);  // worship.ts:1306
  F(s1 - SCL_PIL_W, s1, 0, SCL_NAVE_H, 0.1, stone, 0);
  for (const double t : {-1.0, 1.0}) {
    const double sA = t < 0 ? s0 : s1, sB = sm;
    quad({P(sA, SCL_NAVE_H, 0.12), P(sB, SCL_RIDGE, 0.12), P(sB, SCL_RIDGE - SCL_RAKE_W * 1.4, 0.12), P(sA, SCL_NAVE_H - SCL_RAKE_W * 1.4, 0.12)}, O, stone, 0);
  }
  const double aw = SCL_ARCH_W, ah = SCL_ARCH_TOP - SCL_ARCH_Y0;  // worship.ts:1313
  archF(sm, SCL_ARCH_Y0, aw + 1.2, ah + 0.6, 0.14, band, 0, O, P);
  archF(sm, SCL_ARCH_Y0, aw, ah, 0.18, stone, 0, O, P);
  const int rN = 16; const double R = SCL_ROSE_R;
  auto discR = [&](double r, double d, const Rgb& col, double tag) {  // worship.ts:1318
    for (int k = 0; k < rN; k++) {
      const double a0 = ((double)k / rN) * M_PI * 2, a1 = ((double)(k + 1) / rN) * M_PI * 2;
      quad({P(sm + jsCos(a0) * r, SCL_ROSE_Y + jsSin(a0) * r, d), P(sm + jsCos(a1) * r, SCL_ROSE_Y + jsSin(a1) * r, d), P(sm, SCL_ROSE_Y, d), P(sm, SCL_ROSE_Y, d)}, O, col, tag);
    }
  };
  discR(R * 1.12, 0.22, band, 0);
  discR(R, 0.26, glass, 0);
  for (int k = 0; k < 8; k++) {  // worship.ts:1326
    const double ang = ((double)k / 8) * M_PI * 2, c = jsCos(ang), s = jsSin(ang), hw = 0.07;
    quad({P(sm + c * R * 0.2 - s * hw, SCL_ROSE_Y + s * R * 0.2 + c * hw, 0.3), P(sm + c * R - s * hw, SCL_ROSE_Y + s * R + c * hw, 0.3), P(sm + c * R + s * hw, SCL_ROSE_Y + s * R - c * hw, 0.3), P(sm + c * R * 0.2 + s * hw, SCL_ROSE_Y + s * R * 0.2 - c * hw, 0.3)}, O, band, 0);
  }
  discR(R * 0.78, 0.28, glass, 0);
  discR(R * 0.2, 0.32, band, 0);
  for (int k = 0; k < 8; k++) {  // worship.ts:1333
    const double ang = (((double)k + 0.5) / 8) * M_PI * 2, px = sm + jsCos(ang) * R * 0.74, py = SCL_ROSE_Y + jsSin(ang) * R * 0.74;
    for (int j = 0; j < 8; j++) {
      const double a0 = ((double)j / 8) * M_PI * 2, a1 = ((double)(j + 1) / 8) * M_PI * 2, rr = R * 0.07;
      quad({P(px + jsCos(a0) * rr, py + jsSin(a0) * rr, 0.34), P(px + jsCos(a1) * rr, py + jsSin(a1) * rr, 0.34), P(px, py, 0.34), P(px, py, 0.34)}, O, band, 0);
    }
  }
  for (const double t : {-1.0, 0.0, 1.0}) {  // worship.ts:1340
    const double sc = sm + t * (SCL_PORTAL_W + 0.4);
    archF(sc, 0, SCL_PORTAL_W + 0.5, SCL_PORTAL_H + 0.4, 0.14, band, 0, O, P);
    archF(sc, 0, SCL_PORTAL_W, SCL_PORTAL_H, 0.2, t == 0 ? door : dark, 0, O, P);
  }
  for (const double sc : {s0 / 2, (s1 + W) / 2}) archF(sc, 1.6, 0.8, 2.9, 0.06, dark, 0, O, P);  // worship.ts:1346
  for (int i = 0; i < sn; i++) {  // worship.ts:1348
    if (i == fi) continue;
    const P2& p = sr[i]; const P2& q = sr[(i + 1) % sn];
    const double L = el(i);
    if (L < 5) continue;
    double fx = (q.x - p.x) / L, fz = (q.z - p.z) / L;
    const double ox = fz, oz = -fx;
    const double dA = jsHypot({p.x - a.x, p.z - a.z}), dB = jsHypot({p.x - b.x, p.z - b.z}), dC = jsHypot({q.x - a.x, q.z - a.z}), dD = jsHypot({q.x - b.x, q.z - b.z});
    double sx = p.x, sz = p.z;
    if (jsMin(dC, dD) < jsMin(dA, dB)) { sx = q.x; sz = q.z; fx = -fx; fz = -fz; }
    const Fn Q = [&](double s, double y, double d) -> V { return {sx + fx * s + ox * d, y, sz + fz * s + oz * d}; };
    const double mx = (p.x + q.x) / 2 - cx, mz = (p.z + q.z) / 2 - cz;
    const double flip = mx * ox + mz * oz < 0 ? -1 : 1;
    const Fn Qf = [&](double s, double y, double d) -> V { return Q(s, y, d * flip); };
    const V of = {ox * flip, 0, oz * flip};
    for (double s = SCL_FIRST_SEG; s + SCL_FLANK_W < L - 1.0; s += SCL_FLANK_PITCH) {
      archF(s + SCL_FLANK_W / 2, SCL_FLANK_Y - 0.15, SCL_FLANK_W + 0.3, SCL_FLANK_H + 0.3, 0.05, band, 0, of, Qf);
      archF(s + SCL_FLANK_W / 2, SCL_FLANK_Y, SCL_FLANK_W, SCL_FLANK_H, 0.09, dark, 0, of, Qf);
    }
  }
  const double rh = 1.2;  // worship.ts:1375
  F(0, W, rh - 0.06, rh, 0.9, iron, MET);
  for (double s = 0.2; s < W; s += 0.45) F(s, s + 0.05, 0, rh, 0.9, iron, MET);
}

}  // namespace geo
