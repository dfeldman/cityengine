// landmarks/paris/worship.ts — templeAntoiniste (:1795). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_f.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1779-1793 constants (ATN_*)
constexpr double ATN_EAVES = 7.2, ATN_RIDGE = 10.2, ATN_OVER = 0.35, ATN_LOW_EAVES = 3.4, ATN_JOIN = 4.4, ATN_NAVE_HW = 4.4, ATN_SPIRE_Z = 0.35,
                 ATN_SPIRE_TOP = 16.5, ATN_SPIRE_R = 0.7, ATN_DOOR_W = 2.3, ATN_DOOR_H = 3.6, ATN_RINGS = 4, ATN_RING_STEP = 0.2, ATN_WIN_PITCH = 3.2,
                 ATN_WIN_W = 0.85, ATN_WIN_H = 1.95, ATN_WIN_Y = 4.85;

// the rotated-frame `quad` of the antoiniste builders: points built in the nave frame, turned to the world by toW (worship.ts:1822)
struct RotQuad {
  MeshBuilder& out;
  double ct, st;
  std::array<double, 2> toW(double a, double b) const { return {a * ct - b * st, a * st + b * ct}; }
  void operator()(const std::array<V3, 4>& p, const V3& o, const Rgb& col, double tag) const {
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V3 c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V3, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V3, 4>{p[3], p[2], p[1], p[0]} : p;
    auto W = [&](const V3& v) -> V3 { const auto t = toW(v[0], v[2]); return {t[0], v[1], t[1]}; };
    const auto ow = toW(o[0], o[2]);
    out.quad({W(pts[0]), W(pts[1]), W(pts[2]), W(pts[3])}, V3{ow[0], o[1], ow[1]}, UVQ, col, tag);
  }
};
}  // namespace worship_more_ts

// worship.ts:1795 templeAntoiniste
inline void templeAntoiniste(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb wall = hex("#e6e0cf"), trim = hex("#f0ece0"), tile = hex("#9a4a35"), slate = hex("#4b4f58"), wood = hex("#7a4a22"),
            glass = hex("#3a4650"), iron = hex("#1f1f22"), plinth = hex("#bdb6a3");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:1800-1805
  const int n = (int)wring.size();
  int li = 0; double ll = 0;  // worship.ts:1807
  for (int i = 0; i < n; i++) { const double L = jsHypot({wring[(i + 1) % n].x - wring[i].x, wring[(i + 1) % n].z - wring[i].z}); if (L > ll) { ll = L; li = i; } }
  const double th = jsAtan2(wring[(li + 1) % n].z - wring[li].z, wring[(li + 1) % n].x - wring[li].x), ct = jsCos(th), st = jsSin(th);
  Ring ring;
  for (const P2& r : wring) ring.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct});
  RotQuad quad{out, ct, st};
  const auto toW = [&](double a, double b) { return quad.toW(a, b); };
  double xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;  // worship.ts:1813
  for (const P2& r : ring) { xmin = jsMin(xmin, r.x); xmax = jsMax(xmax, r.x); zmin = jsMin(zmin, r.z); zmax = jsMax(zmax, r.z); }
  const double zc = (zmin + zmax) / 2;
  int pe = -1; double pl = 0;  // worship.ts:1827
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (std::fabs(q.z - p.z) > std::fabs(q.x - p.x) && L > pl) { pl = L; pe = i; }
  }
  double portalSign = -1;
  if (pe >= 0) { double m = (ring[pe].x + ring[(pe + 1) % n].x) / 2; if (m == 0 || std::isnan(m)) m = 1; portalSign = m > 0 ? 1 : m < 0 ? -1 : 0; }
  for (int i = 0; i < n; i++) {  // worship.ts:1833
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L}; const double k = 0.06;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, ATN_LOW_EAVES, q.z}, V{p.x, ATN_LOW_EAVES, p.z}}, o, wall, STU);
    quad({V{p.x + o[0] * k, 0, p.z + o[2] * k}, V{q.x + o[0] * k, 0, q.z + o[2] * k}, V{q.x + o[0] * k, 0.6, q.z + o[2] * k}, V{p.x + o[0] * k, 0.6, p.z + o[2] * k}}, o, plinth, STU);
  }
  capPolygon(out, wring, ATN_LOW_EAVES, tile, MET);  // worship.ts:1841
  const double nhw = jsMin(ATN_NAVE_HW, (zmax - zmin) * 0.4);  // worship.ts:1843
  const std::vector<std::array<double, 2>> prof = {{zmin, 0}, {zmax, 0}, {zmax, ATN_LOW_EAVES}, {nhw, ATN_JOIN}, {nhw, ATN_EAVES}, {zc, ATN_RIDGE}, {-nhw, ATN_EAVES}, {-nhw, ATN_JOIN}, {zmin, ATN_LOW_EAVES}};
  auto endWall = [&](double xe, double nx) {  // worship.ts:1845
    for (size_t i = 0; i < prof.size(); i++) {
      const std::array<double, 2> A = {zc, 0}, B = prof[i], C = prof[(i + 1) % prof.size()];
      quad({V{xe, A[1], A[0]}, V{xe, B[1], B[0]}, V{xe, C[1], C[0]}, V{xe, C[1], C[0]}}, V{nx, 0, 0}, wall, STU);
    }
  };
  endWall(xmax + 0.02, 1); endWall(xmin - 0.02, -1);
  for (const double sg : {-1.0, 1.0}) {  // worship.ts:1852
    const double zb = sg * nhw; const V o = {0, 0, sg};
    quad({V{xmin, ATN_JOIN, zb}, V{xmax, ATN_JOIN, zb}, V{xmax, ATN_EAVES, zb}, V{xmin, ATN_EAVES, zb}}, o, wall, STU);
    auto F = [&](double s0, double s1, double y0, double y1, double d, const Rgb& col) {
      quad({V{s0, y0, zb + sg * d}, V{s1, y0, zb + sg * d}, V{s1, y1, zb + sg * d}, V{s0, y1, zb + sg * d}}, o, col, 0);
    };
    const double cnt = jsMax(2, std::floor((xmax - xmin - 3) / ATN_WIN_PITCH));
    for (int j = 0; j < cnt; j++) {
      const double sc = xmin + 1.5 + ((xmax - xmin - 3) * (j + 0.5)) / cnt;
      for (const double dx : {-ATN_WIN_W * 0.62, ATN_WIN_W * 0.62}) {
        const double cx2 = sc + dx, r = ATN_WIN_W / 2, yb = ATN_WIN_Y + ATN_WIN_H - r;
        F(cx2 - r - 0.08, cx2 + r + 0.08, ATN_WIN_Y - 0.08, yb, 0.03, trim);
        F(cx2 - r, cx2 + r, ATN_WIN_Y, yb, 0.07, glass);
        for (int m = 0; m < 6; m++) {
          const double x0 = -r + (2 * r * m) / 6, x1 = -r + (2 * r * (m + 1)) / 6, xm = std::fabs((x0 + x1) / 2);
          F(cx2 + x0, cx2 + x1, yb, yb + std::sqrt(jsMax(r * r - xm * xm, 0)), 0.07, glass);
        }
        F(cx2 - 0.03, cx2 + 0.03, ATN_WIN_Y, yb + r * 0.9, 0.1, trim);
      }
    }
  }
  const double rx0 = xmin - ATN_OVER, rx1 = xmax + ATN_OVER, hwid = nhw + ATN_OVER;  // worship.ts:1876
  const double slopeN = jsHypot({ATN_RIDGE - ATN_EAVES, hwid});
  const double sy = hwid / slopeN, sz = (ATN_RIDGE - ATN_EAVES) / slopeN;
  quad({V{rx0, ATN_EAVES - 0.2, zc - hwid}, V{rx1, ATN_EAVES - 0.2, zc - hwid}, V{rx1, ATN_RIDGE, zc}, V{rx0, ATN_RIDGE, zc}}, V{0, sy, -sz}, tile, MET);
  quad({V{rx0, ATN_EAVES - 0.2, zc + hwid}, V{rx1, ATN_EAVES - 0.2, zc + hwid}, V{rx1, ATN_RIDGE, zc}, V{rx0, ATN_RIDGE, zc}}, V{0, sy, sz}, tile, MET);
  {
    const double run = zmax + ATN_OVER - nhw, rise = ATN_JOIN - ATN_LOW_EAVES, ln = jsHypot({run, rise});
    quad({V{rx0, ATN_LOW_EAVES - 0.1, zmax + ATN_OVER}, V{rx1, ATN_LOW_EAVES - 0.1, zmax + ATN_OVER}, V{rx1, ATN_JOIN, nhw}, V{rx0, ATN_JOIN, nhw}}, V{0, run / ln, rise / ln}, tile, MET);
    quad({V{rx0, ATN_LOW_EAVES - 0.1, zmin - ATN_OVER}, V{rx1, ATN_LOW_EAVES - 0.1, zmin - ATN_OVER}, V{rx1, ATN_JOIN, -nhw}, V{rx0, ATN_JOIN, -nhw}}, V{0, run / ln, -rise / ln}, tile, MET);
  }
  if (pe >= 0) {  // worship.ts:1888
    const P2& p = ring[pe]; const P2& q = ring[(pe + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L}; const double ux = (q.x - p.x) / L, uz = (q.z - p.z) / L, sc = L / 2;
    auto P = [&](double s, double y, double d) -> V { return {p.x + ux * s + o[0] * d, y, p.z + uz * s + o[2] * d}; };
    auto F = [&](double s0, double s1, double y0, double y1, double d, const Rgb& col) { quad({P(s0, y0, d), P(s1, y0, d), P(s1, y1, d), P(s0, y1, d)}, o, col, 0); };
    auto arch = [&](double w, double h, double d, const Rgb& col) {
      const double r = w / 2, yb = h - r;
      F(sc - r, sc + r, 0, yb, d, col);
      const int m = 10;
      for (int i = 0; i < m; i++) {
        const double x0 = -r + (2 * r * i) / m, x1 = -r + (2 * r * (i + 1)) / m, xm = std::fabs((x0 + x1) / 2);
        F(sc + x0, sc + x1, yb, yb + std::sqrt(jsMax(r * r - xm * xm, 0)), d, col);
      }
    };
    for (int k = (int)ATN_RINGS; k >= 1; k--) arch(ATN_DOOR_W + 2 * k * ATN_RING_STEP * 2, ATN_DOOR_H + k * ATN_RING_STEP * 2, 0.05 + (ATN_RINGS - k) * 0.025, k % 2 ? trim : wall);
    arch(ATN_DOOR_W, ATN_DOOR_H, 0.14, wood);
    const double yb = ATN_DOOR_H - ATN_DOOR_W / 2;
    F(sc - ATN_DOOR_W / 2, sc + ATN_DOOR_W / 2, yb - 0.55, yb - 0.45, 0.17, iron);
    F(sc - 0.03, sc + 0.03, 0, yb - 0.5, 0.17, iron);
    for (const double yy : {0.5, 1.7, yb - 1.0}) { F(sc - ATN_DOOR_W / 2, sc + ATN_DOOR_W / 2, yy, yy + 0.1, 0.18, iron); }
    F(sc - ATN_DOOR_W / 2 + 0.1, sc + ATN_DOOR_W / 2 - 0.1, yb - 0.4, yb + 0.5, 0.17, glass);
  }
  const double sx = portalSign > 0 ? xmax - ATN_SPIRE_Z * (xmax - xmin) : xmin + ATN_SPIRE_Z * (xmax - xmin);  // worship.ts:1919
  const auto w2 = toW(sx, zc); const double wx = w2[0], wz = w2[1];
  prism(out, wx, wz, ATN_RIDGE - 0.3, ATN_RIDGE + 1.6, ATN_SPIRE_R * 1.6, 8, wall, STU, ATN_SPIRE_R * 1.3);
  prism(out, wx, wz, ATN_RIDGE + 1.6, ATN_RIDGE + 2.8, ATN_SPIRE_R * 1.3, 8, slate, MET, ATN_SPIRE_R);
  prism(out, wx, wz, ATN_RIDGE + 2.8, ATN_SPIRE_TOP, ATN_SPIRE_R, 8, slate, MET, 0.04);
}
}  // namespace geo
