// lmT9: sf/civic/sixth-street.ts (saintBoniface, oddFellowsTemple, b4_garage_387313434 = ucLawGarage). Line-by-line; `// sixth-street.ts:N` tags.
// The sign() call (signs side channel) is a documented no-op.
#pragma once
#include <set>
#include "sf_lmt9_common.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt9 {
namespace sixth_ts {

using V3 = geo::V3;
inline double T_stucco() { return surfaceTag("stucco"); }
inline double T_tile() { return surfaceTag("tile"); }
inline double T_brick() { return surfaceTag("brick"); }
inline double T_terracotta() { return surfaceTag("terracotta"); }
inline double T_metal() { return surfaceTag("metal"); }
inline double T_glass() { return surfaceTag("glass"); }
inline double T_concrete() { return surfaceTag("concrete"); }
inline double T_granite() { return surfaceTag("granite"); }

// sixth-street.ts:52
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frame(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Fr{a.x, a.z, tx, tz, tz, -tx, L};
}
inline Fr edgeFr(const Ring& ring, int i) { return frame(ring[i], ring[(i + 1) % ring.size()]); }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }  // :61
inline V3 P(const Fr& f, double u, double o, double y) { const P2 p = pt(f, u, o); return {p.x, y, p.z}; }  // :62
inline double headingOf(const Fr& f) { return jsAtan2(f.nx, f.nz); }  // :63

// :69
inline std::vector<Fr> sidesOf(const Fr& f, double u0, double u1, double o0, double o1) {
  auto mk = [](const P2& p, double tx, double tz, double L) { return Fr{p.x, p.z, tx, tz, tz, -tx, L}; };
  return {
    mk(pt(f, u0, o1), f.tx, f.tz, u1 - u0),
    mk(pt(f, u1, o1), -f.nx, -f.nz, o1 - o0),
    mk(pt(f, u1, o0), -f.tx, -f.tz, u1 - u0),
    mk(pt(f, u0, o0), f.nx, f.nz, o1 - o0),
  };
}

// :80
inline void rect(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  out.quad({{P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}}, {f.nx, 0, f.nz}, UVQ, c, tag);
}
// :84
inline void blk(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
  const P2 m = pt(f, (u0 + u1) / 2, (o0 + o1) / 2);
  boxAlong(out, m.x, (y0 + y1) / 2, m.z, std::fabs(u1 - u0) / 2, (y1 - y0) / 2, std::fabs(o1 - o0) / 2, headingOf(f), c, tag);
}
// :89
inline void arch(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h, double o, const Rgb& c, double tag = 0, int n = 6) {
  const double spring = y0 + h - w / 2;
  if (spring > y0) rect(out, f, u - w / 2, u + w / 2, y0, spring, o, c, tag);
  const V3 c0 = P(f, u, o, spring);
  for (int i = 0; i < n; i++) {
    const double a0 = M_PI - ((double)i / n) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / n) * M_PI;
    out.quad({{c0, P(f, u + jsCos(a0) * w / 2, o, spring + jsSin(a0) * w / 2), P(f, u + jsCos(a1) * w / 2, o, spring + jsSin(a1) * w / 2), c0}},
             {f.nx, 0, f.nz}, UVQ, c, tag);
  }
}
// :101
inline void roundel(MeshBuilder& out, const Fr& f, double u, double y, double r, double o, const Rgb& c, double tag = 0, int n = 10) {
  const V3 c0 = P(f, u, o, y);
  for (int i = 0; i < n; i += 2) {
    auto a = [&](int k) -> V3 { return P(f, u + jsCos(((double)k / n) * M_PI * 2) * r, o, y + jsSin(((double)k / n) * M_PI * 2) * r); };
    out.quad({{c0, a(i), a(i + 1), a(i + 2)}}, {f.nx, 0, f.nz}, UVQ, c, tag);
  }
}
// :109
inline void gable(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double h, double o, double depth, const Rgb& c, double tag = 0) {
  const double um = (u0 + u1) / 2;
  out.quad({{P(f, u0, o, y0), P(f, u1, o, y0), P(f, um, o, y0 + h), P(f, um, o, y0 + h)}}, {f.nx, 0, f.nz}, UVQ, c, tag);
  const double s = jsOr1(jsHypot({h, (u1 - u0) / 2}));
  const double up = (u1 - u0) / 2 / s;
  const double side = h / s;
  out.quad({{P(f, u0, o - depth, y0), P(f, u0, o, y0), P(f, um, o, y0 + h), P(f, um, o - depth, y0 + h)}}, {-f.tx * side, up, -f.tz * side}, UVQ, c, tag);
  out.quad({{P(f, u1, o, y0), P(f, u1, o - depth, y0), P(f, um, o - depth, y0 + h), P(f, um, o, y0 + h)}}, {f.tx * side, up, f.tz * side}, UVQ, c, tag);
}
// :122
inline void gableRoof(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double h, const Rgb& c, const Rgb& ends, double tag = 0, double endTag = 0) {
  const double om = (o0 + o1) / 2;
  const double half = (o1 - o0) / 2;
  const double s = jsOr1(jsHypot({h, half}));
  const double ny = half / s;
  const double nh = h / s;
  out.quad({{P(f, u1, o1, y0), P(f, u0, o1, y0), P(f, u0, om, y0 + h), P(f, u1, om, y0 + h)}}, {f.nx * nh, ny, f.nz * nh}, UVQ, c, tag);
  out.quad({{P(f, u0, o0, y0), P(f, u1, o0, y0), P(f, u1, om, y0 + h), P(f, u0, om, y0 + h)}}, {-f.nx * nh, ny, -f.nz * nh}, UVQ, c, tag);
  out.quad({{P(f, u0, o1, y0), P(f, u0, o0, y0), P(f, u0, om, y0 + h), P(f, u0, om, y0 + h)}}, {-f.tx, 0, -f.tz}, UVQ, ends, endTag);
  out.quad({{P(f, u1, o0, y0), P(f, u1, o1, y0), P(f, u1, om, y0 + h), P(f, u1, om, y0 + h)}}, {f.tx, 0, f.tz}, UVQ, ends, endTag);
}
// :137
inline void polyPrism(MeshBuilder& out, double cx, double cz, double y0, double y1, double r, int sides, double heading, const Rgb& c, double tag = 0, double r1 = -1, bool cap = true) {
  if (r1 < 0) r1 = r;
  auto ang = [&](int i) { return heading + (((double)i - 0.5) / sides) * M_PI * 2; };
  for (int i = 0; i < sides; i++) {
    const double a0 = ang(i);
    const double a1 = ang(i + 1);
    const double am = heading + ((double)i / sides) * M_PI * 2;
    out.quad({{{cx + jsSin(a0) * r, y0, cz + jsCos(a0) * r}, {cx + jsSin(a1) * r, y0, cz + jsCos(a1) * r},
               {cx + jsSin(a1) * r1, y1, cz + jsCos(a1) * r1}, {cx + jsSin(a0) * r1, y1, cz + jsCos(a0) * r1}}},
             {jsSin(am), (r - r1) / jsMax(0.01, y1 - y0), jsCos(am)}, UVQ, c, tag);
  }
  if (!cap || r1 < 0.01) return;
  for (int i = 0; i < sides; i += 2) {
    auto p = [&](int k) -> V3 { return {cx + jsSin(ang(k)) * r1, y1, cz + jsCos(ang(k)) * r1}; };
    out.quad({{p(i), p(i + 1), p(i + 2), {cx, y1, cz}}}, {0, 1, 0}, UVQ, c, tag);
  }
}
// :154
inline void cross(MeshBuilder& out, double x, double z, double y0, double h, double heading, const Rgb& c, double tag = 0) {
  const double w = h * 0.07;
  boxAlong(out, x, y0 + h / 2, z, w, h / 2, w, heading, c, tag);
  boxAlong(out, x, y0 + h * 0.7, z, h * 0.28, w, w, heading, c, tag);
}

// :163 — the real outline when the loader gave one (anticlockwise, lightly simplified), else the fitted box
inline Ring outline(const Fit& fit, double tol) {
  Ring r = (fit.ring && fit.ring->size() >= 3) ? lmt9::simplifyRing(*fit.ring, tol)
                                                : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  {
    Ring k;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i];
      const P2 q = r[(i + 1) % r.size()];
      if (jsHypot({q.x - p.x, q.z - p.z}) > 0.15) k.push_back(p);
    }
    r = k;
  }
  double area = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 a = r[i]; const P2 b = r[(i + 1) % r.size()]; area += a.x * b.z - b.x * a.z; }
  if (area >= 0) return r;
  Ring v = r;
  std::reverse(v.begin(), v.end());
  return v;
}
inline double lenOf(const Ring& ring, int i) {
  const int n = (int)ring.size();
  const P2 a = ring[((i % n) + n) % n];
  const P2 b = ring[(((i + 1) % n) + n) % n];
  return jsHypot({b.x - a.x, b.z - a.z});
}
inline int longestOf(const Ring& ring) {
  int best = 0;
  for (int i = 1; i < (int)ring.size(); i++) if (lenOf(ring, i) > lenOf(ring, best)) best = i;
  return best;
}
inline Ring skin(const Ring& ring, double d) { return offsetRing(ring, d); }  // :184

inline const Rgb CREAM{0.97, 0.92, 0.72}, CREAM_SHADE{0.86, 0.8, 0.62}, SALMON{0.86, 0.6, 0.55}, SALMON_DEEP{0.74, 0.48, 0.45}, ROSE{0.78, 0.5, 0.48};
inline const Rgb SLATE{0.38, 0.37, 0.39}, CHURCH_GLASS{0.2, 0.17, 0.17}, IRON{0.2, 0.21, 0.22};

inline void prism8(MeshBuilder& out, double x, double z, double y0, double y1, double r, double heading, const Rgb& c) {  // :344
  polyPrism(out, x, z, y0, y1, r, 8, heading, c, T_stucco());
}
// :349
inline void gableRoofAcross(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double h, const Rgb& c, const Rgb& ends) {
  const Fr side = sidesOf(f, u0, u1, o0, o1)[3];
  gableRoof(out, side, 0, o1 - o0, -(u1 - u0), 0, y0, h, c, ends, T_tile(), T_stucco());
}

// :197
inline void saintBoniface(MeshBuilder& out, const Fit& fit) {
  const Ring ring = outline(fit, 0.35);
  const int n = (int)ring.size();
  const int bi = longestOf(ring);
  const Fr B = edgeFr(ring, bi);
  auto depth = [&](const P2& p) { return -((p.x - B.ox) * B.nx + (p.z - B.oz) * B.nz); };
  int fi = -1;
  double far = -INFINITY;
  for (int i = 0; i < n; i++) {
    const Fr e = edgeFr(ring, i);
    if (e.L < 9 || e.nx * B.nx + e.nz * B.nz > -0.9) continue;
    const double d = depth(pt(e, e.L / 2, 0));
    if (d > far) { far = d; fi = i; }
  }
  if (fi < 0) fi = (bi + (int)std::floor(n / 2.0)) % n;
  const Fr F = edgeFr(ring, fi);
  const double D = depth(pt(F, F.L / 2, 0));
  const double EAVES = 14;
  const double ROOF_H = 6.2;

  faceBand(out, ring, 1.1, EAVES, tface(FaceKind::blank, CREAM, "stucco"));
  faceBand(out, ring, 0, 1.1, tface(FaceKind::blank, Rgb{0.62, 0.6, 0.56}, "granite"));
  faceBand(out, skin(ring, 0.25), EAVES - 0.75, EAVES - 0.35, tface(FaceKind::blank, CREAM_SHADE, "stucco"));
  faceBand(out, skin(ring, 0.4), EAVES - 0.35, EAVES, tface(FaceKind::blank, CREAM, "stucco"));
  capPolygon(out, ring, EAVES, SLATE, T_tile());
  const double tower0 = D - 6.2;
  gableRoof(out, B, 0.4, B.L - 0.4, -jsMax(8, tower0 - 0.3), -0.4, EAVES, ROOF_H, SLATE, CREAM, T_tile(), T_stucco());

  for (int i = 0; i < n; i++) {
    if (i == fi) continue;
    const Fr e = edgeFr(ring, i);
    if (e.L < 4.5) continue;
    const double k = jsMax(1, std::floor(e.L / 4.6));
    const double step = e.L / k;
    for (int j = 0; j < k; j++) {
      const double u = step * (j + 0.5);
      arch(out, e, u, 5.2, 2.1, 6.6, 0.03, SALMON, T_stucco());
      arch(out, e, u, 5.5, 1.5, 6.0, 0.06, CHURCH_GLASS, T_glass());
      arch(out, e, u, 1.8, 0.9, 1.9, 0.04, CHURCH_GLASS, T_glass(), 4);
    }
  }

  const double uc = F.L / 2;
  const double hw = jsMin(3.5, F.L * 0.23);
  const double tf = 0.5;
  const double tb = -6.2;
  const double oc = (tf + tb) / 2;
  const P2 tc = pt(F, uc, oc);
  const double H = headingOf(F);
  blk(out, F, 0, F.L, -0.6, 0.05, 0, EAVES + 1.2, CREAM, T_stucco());
  blk(out, F, uc - hw, uc + hw, tb, tf, 0, 19.6, CREAM, T_stucco());
  for (const double s : {-1.0, 1.0}) blk(out, F, uc + s * (hw - 0.3) - 0.3, uc + s * (hw - 0.3) + 0.3, tf - 0.1, tf + 0.22, 0, 19.6, CREAM, T_stucco());
  for (const double y : {11.4, 15.8, 19.3}) {
    blk(out, F, uc - hw - 0.15, uc + hw + 0.15, tb - 0.15, tf + 0.35, y, y + 0.35, CREAM_SHADE, T_stucco());
    for (const Fr& side : sidesOf(F, uc - hw, uc + hw, tb, tf)) {
      if (side.nx * F.nx + side.nz * F.nz < -0.5) continue;
      const double k = std::floor((side.L - 0.6) / 0.75);
      for (int j = 0; j < k; j++) {
        const double u = 0.3 + (side.L - 0.6) * (j + 0.5) / k;
        blk(out, side, u - 0.13, u + 0.13, 0, 0.22, y - 0.38, y, CREAM_SHADE, T_stucco());
      }
    }
  }
  const Fr front = sidesOf(F, uc - hw, uc + hw, tb, tf)[0];
  auto fu = [&](double u) { return u - (uc - hw); };
  for (const double d : {-1.05, 0.0, 1.05}) arch(out, front, fu(uc + d), 9.1, 0.62, 1.9, 0.24, CHURCH_GLASS, T_glass(), 4);
  arch(out, front, fu(uc), 12.3, 1.3, 2.9, 0.24, CREAM_SHADE, T_stucco());
  arch(out, front, fu(uc), 12.5, 0.9, 2.4, 0.26, Rgb{0.3, 0.3, 0.3}, T_stucco());
  gable(out, front, fu(uc - 0.85), fu(uc + 0.85), 15.2, 0.6, 0.4, 0.2, CREAM_SHADE, T_stucco());
  for (const double s : {-1.0, 1.0}) arch(out, front, fu(uc + s * 2.1), 12.4, 0.52, 2.6, 0.24, CHURCH_GLASS, T_glass(), 4);
  roundel(out, front, fu(uc), 17.55, 1.3, 0.25, SALMON_DEEP, T_stucco(), 12);
  roundel(out, front, fu(uc), 17.55, 1.0, 0.27, Rgb{0.32, 0.18, 0.18}, T_glass(), 12);
  const double bw = hw - 0.3;
  blk(out, F, uc - bw, uc + bw, tb + 0.3, tf - 0.3, 19.65, 25.2, CREAM, T_stucco());
  blk(out, F, uc - bw - 0.25, uc + bw + 0.25, tb + 0.05, tf - 0.05, 25.0, 25.4, CREAM_SHADE, T_stucco());
  for (const Fr& side : sidesOf(F, uc - bw, uc + bw, tb + 0.3, tf - 0.3)) {
    for (const double s : {-1.0, 1.0}) {
      arch(out, side, side.L / 2 + s * 0.85, 20.9, 1.25, 3.2, 0.02, SALMON_DEEP, T_stucco());
      arch(out, side, side.L / 2 + s * 0.85, 21.1, 0.95, 2.85, 0.04, Rgb{0.24, 0.17, 0.15}, T_glass());
    }
    gable(out, side, -0.2, side.L + 0.2, 25.4, 2.9, 0.2, side.L / 2, CREAM, T_stucco());
    roundel(out, side, side.L / 2, 26.5, 0.32, 0.22, CHURCH_GLASS, T_glass(), 8);
  }
  const double rr = bw * 0.94;
  column_ts::lathe(out, tc.x, tc.z, LatheProfile{{rr * 0.92, 25.4}, {rr, 26.6}, {rr * 1.03, 27.7}, {rr * 0.92, 28.9}, {rr * 0.66, 30.1}, {rr * 0.36, 31.0}, {0.9, 31.3}}, 16, ROSE, T_tile());
  prism8(out, tc.x, tc.z, 31.3, 31.7, 1.05, H, CREAM);
  polyPrism(out, tc.x, tc.z, 31.7, 33.7, 0.7, 8, H, Rgb{0.22, 0.2, 0.2}, 0);
  for (int k = 0; k < 8; k++) {
    const double a = H + (((double)k + 0.5) / 8) * M_PI * 2;
    boxAlong(out, tc.x + jsSin(a) * 0.9, 32.7, tc.z + jsCos(a) * 0.9, 0.13, 1.0, 0.13, a, CREAM, T_stucco());
  }
  prism8(out, tc.x, tc.z, 33.7, 34.1, 1.08, H, CREAM);
  polyPrism(out, tc.x, tc.z, 34.1, 37.4, 1.0, 8, H, ROSE, T_tile(), 0.04);
  cross(out, tc.x, tc.z, 37.3, 1.9, H, IRON, T_metal());

  const double tr = jsMin(1.7, jsMax(1.1, (F.L / 2 - hw) / 2 - 0.05));
  for (const double s : {-1.0, 1.0}) {
    const double u = uc + s * (hw + tr + 0.05);
    const P2 c = pt(F, u, -tr + 0.3);
    polyPrism(out, c.x, c.z, 0, 20.0, tr, 8, H, CREAM, T_stucco());
    for (const double y : {11.4, 15.8}) polyPrism(out, c.x, c.z, y, y + 0.3, tr + 0.14, 8, H, CREAM_SHADE, T_stucco());
    polyPrism(out, c.x, c.z, 19.5, 20.0, tr + 0.22, 8, H, CREAM_SHADE, T_stucco());
    const double apothem = tr * jsCos(M_PI / 8);
    Fr tf8 = front;
    tf8.ox = c.x + F.nx * apothem - F.tx * 0.5;
    tf8.oz = c.z + F.nz * apothem - F.tz * 0.5;
    tf8.L = 1;
    for (const double y : {4.2, 8.0, 12.6, 16.6}) arch(out, tf8, 0.5, y, 0.5, y > 15 ? 2.3 : 2.0, 0.03, CHURCH_GLASS, T_glass(), 4);
    column_ts::lathe(out, c.x, c.z, LatheProfile{{tr * 1.05, 20.0}, {tr * 1.1, 20.8}, {tr * 0.95, 21.8}, {tr * 0.62, 22.8}, {tr * 0.32, 23.7}, {0.05, 24.6}}, 12, ROSE, T_tile());
    cross(out, c.x, c.z, 24.5, 1.5, H, IRON, T_metal());
  }

  const double pw = jsMin(3.4, hw - 0.3);
  const double p0 = tf;
  const double p1 = tf + 2.2;
  blk(out, F, uc - pw, uc + pw, p0 - 0.1, p1, 0, 6.0, SALMON, T_stucco());
  gableRoofAcross(out, F, uc - pw - 0.15, uc + pw + 0.15, p0 - 0.1, p1 + 0.15, 6.0, 4.4, SALMON_DEEP, SALMON);
  const Fr porch = sidesOf(F, uc - pw, uc + pw, p0, p1)[0];
  gable(out, porch, 0.9, porch.L - 0.9, 6.25, 3.1, 0.18, 0.05, Rgb{0.9, 0.7, 0.64}, T_stucco());
  for (const double s : {-1.0, 1.0}) {
    arch(out, porch, porch.L / 2 + s * 1.45, 0.2, 2.3, 4.9, 0.02, SALMON_DEEP, T_stucco());
    arch(out, porch, porch.L / 2 + s * 1.45, 0.2, 1.7, 4.2, 0.05, Rgb{0.14, 0.12, 0.11}, T_glass());
  }
  roundel(out, porch, porch.L / 2, 5.2, 0.45, 0.04, Rgb{0.3, 0.26, 0.24}, T_stucco(), 8);
  for (const double d : {-pw + 0.35, 0.0, pw - 0.35}) {
    const P2 c = pt(F, uc + d, p1 + 0.25);
    polyPrism(out, c.x, c.z, 0, 3.6, 0.18, 6, H, Rgb{0.26, 0.27, 0.28}, T_granite());
  }
  const P2 apex = pt(F, uc, p1 + 0.1);
  cross(out, apex.x, apex.z, 10.3, 1.3, H, IRON, T_metal());
}

inline const Rgb TAN{0.68, 0.6, 0.48}, PILASTER{0.79, 0.73, 0.61}, OF_GREEN{0.17, 0.25, 0.23}, OF_GLASS{0.16, 0.18, 0.21};

// :363
inline void oddFellowsTemple(MeshBuilder& out, const Fit& fit) {
  const Ring ring = outline(fit, 0.3);
  const int n = (int)ring.size();
  int seventh = -1;
  bool hasJog = false;
  P2 jog{0, 0};
  const Ring raw = outline(fit, 0);
  for (int i = 0; i < (int)raw.size() && fit.ring; i++) {
    const Fr a = edgeFr(raw, i);
    const Fr b = edgeFr(raw, (i + 1) % raw.size());
    if (a.tx * b.tx + a.tz * b.tz < 0.995) continue;
    if ((a.L < 6 && b.L > 25) || (b.L < 6 && a.L > 25)) { jog = raw[(i + 1) % raw.size()]; hasJog = true; }
  }
  if (hasJog) {
    double best = INFINITY;
    for (int i = 0; i < n; i++) {
      const Fr e = edgeFr(ring, i);
      if (e.L < 25) continue;
      const double d = std::fabs((jog.x - e.ox) * e.nx + (jog.z - e.oz) * e.nz);
      if (d < best) { best = d; seventh = i; }
    }
  }
  int market;
  if (seventh >= 0) {
    const Fr e = edgeFr(ring, seventh);
    const double along = (jog.x - e.ox) * e.tx + (jog.z - e.oz) * e.tz;
    market = along > e.L / 2 ? (seventh - 1 + n) % n : (seventh + 1) % n;
  } else { seventh = longestOf(ring); market = (seventh + 1) % n; }
  std::vector<int> streets{seventh};
  if (market != seventh) streets.push_back(market);
  const double GROUND = 5.2, MEZZ = 9.4, ARCH0 = 18.2, FRIEZE = 24.4, CORNICE = 25.0, TOP = 26.3;

  std::vector<int> rest;
  for (int i = 0; i < n; i++) if (std::find(streets.begin(), streets.end(), i) == streets.end()) rest.push_back(i);
  faceBand(out, ring, 0, GROUND, tface(FaceKind::blank, Rgb{0.5, 0.45, 0.38}, "brick"), &rest);
  faceBand(out, ring, GROUND, CORNICE, pface(TAN, OF_GLASS, 4.2, 4.6, 0.6, "brick"), &rest);
  faceBand(out, ring, GROUND, CORNICE, tface(FaceKind::blank, TAN, "brick"), &streets);
  capPolygon(out, ring, TOP, Rgb{0.42, 0.42, 0.4}, T_concrete());

  for (const int i : streets) {
    const Fr e = edgeFr(ring, i);
    rect(out, e, 0, e.L, 0, GROUND, 0, Rgb{0.12, 0.17, 0.16}, T_metal());
    const double shops = jsMax(2, jsRound(e.L / 4.5));
    for (int k = 0; k < shops; k++) {
      const double a = (e.L * k) / shops;
      const double b = (e.L * (k + 1)) / shops;
      rect(out, e, a + 0.35, b - 0.35, 0.4, GROUND - 1.0, 0.04, Rgb{0.2, 0.24, 0.27}, T_glass());
    }
    blk(out, e, -0.1, e.L + 0.1, 0, 0.25, GROUND - 0.8, GROUND, OF_GREEN, T_metal());
    const double bays = jsMax(2, jsRound(e.L / 5.3));
    const double bw = e.L / bays;
    for (int k = 0; k <= bays; k++) {
      const double u = bw * k;
      const double w = k == 0 || k == bays ? 0.75 : 0.5;
      blk(out, e, jsMax(0, u - w), jsMin(e.L, u + w), 0, 0.28, MEZZ, FRIEZE, PILASTER, T_terracotta());
    }
    blk(out, e, 0, e.L, 0, 0.3, MEZZ - 0.1, MEZZ + 0.35, Rgb{0.72, 0.66, 0.54}, T_terracotta());
    blk(out, e, 0, e.L, 0, 0.32, FRIEZE, CORNICE, PILASTER, T_terracotta());
    for (int k = 0; k < bays; k++) {
      const double u = bw * (k + 0.5);
      const double inner = bw - 1.2;
      rect(out, e, u - inner / 2, u + inner / 2, GROUND + 0.6, MEZZ - 0.5, 0.03, OF_GLASS, T_glass());
      for (const double d : {-inner / 6, inner / 6}) rect(out, e, u + d - 0.07, u + d + 0.07, GROUND + 0.6, MEZZ - 0.5, 0.05, TAN, T_brick());
      const double aw = jsMin(2.8, bw * 0.56);
      rect(out, e, u - aw / 2 - 0.15, u + aw / 2 + 0.15, 10.2, ARCH0 + 0.3, 0.02, Rgb{0.27, 0.26, 0.23}, T_metal());
      for (const double y : {10.6, 14.3}) {
        rect(out, e, u - aw / 2, u + aw / 2, y, y + 2.9, 0.04, OF_GLASS, T_glass());
        rect(out, e, u - 0.06, u + 0.06, y, y + 2.9, 0.06, Rgb{0.27, 0.26, 0.23}, T_metal());
        rect(out, e, u - aw / 2 - 0.3, u + aw / 2 + 0.3, y - 0.25, y - 0.05, 0.07, PILASTER, T_terracotta());
      }
      arch(out, e, u, ARCH0, aw + 0.5, FRIEZE - ARCH0 - 0.25, 0.03, PILASTER, T_terracotta());
      arch(out, e, u, ARCH0 + 0.2, aw, FRIEZE - ARCH0 - 0.6, 0.06, OF_GLASS, T_glass());
      rect(out, e, u - aw / 2, u + aw / 2, ARCH0 + 2.4, ARCH0 + 2.6, 0.08, OF_GREEN, T_metal());
      if (k > 0) rect(out, e, bw * k - 0.4, bw * k + 0.4, 22.3, 23.1, 0.3, TAN, T_brick());
    }
    blk(out, e, -0.8, e.L + 0.8, 0, 1.55, CORNICE + 0.35, TOP, OF_GREEN, T_metal());
    blk(out, e, -0.3, e.L + 0.3, 0, 0.55, CORNICE, CORNICE + 0.35, OF_GREEN, T_metal());
    const double nb = jsRound(e.L / 1.3);
    for (int k = 0; k <= nb; k++) {
      const double u = (e.L * k) / nb;
      blk(out, e, u - 0.16, u + 0.16, 0.32, 1.35, CORNICE - 0.5, CORNICE + 0.35, OF_GREEN, T_metal());
    }
    blk(out, e, -0.4, e.L + 0.4, 0.5, 0.75, TOP, TOP + 0.75, OF_GREEN, T_metal());
    for (int k = 0; k <= bays; k++) blk(out, e, bw * k - 0.35, bw * k + 0.35, 0.4, 0.85, TOP, TOP + 1.15, OF_GREEN, T_metal());
  }

  const Fr e = edgeFr(ring, seventh);
  const bool atStart = (market + 1) % n == seventh;
  const double u = atStart ? 1.3 : e.L - 1.3;
  const double y0 = GROUND + 1.0;
  const double y1 = 21.5;
  const double depth = 1.25;
  const double t = 0.38;
  blk(out, e, u - t / 2, u + t / 2, 0.3, 0.3 + depth, y0, y1, Rgb{0.1, 0.19, 0.42}, T_metal());
  blk(out, e, u - 0.06, u + 0.06, 0, 0.32, y0 + 0.5, y0 + 0.7, IRON, T_metal());
  blk(out, e, u - 0.06, u + 0.06, 0, 0.32, y1 - 0.7, y1 - 0.5, IRON, T_metal());
  for (const double s : {-1.0, 1.0}) {  // :480
    const P2 p = pt(e, u + s * (t / 2 + 0.02), 0.3 + depth / 2);
    SignSpec ss; ss.type = "flat"; ss.text = "ODD FELLOWS"; ss.h = jsMin(depth * 0.7, (y1 - y0 - 1.2) / (11 * 1.35)); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.94, 0.94, 0.96}; ss.vertical = true; ss.lit = "self";
    sign(out, ss, signPoint(p.x, (y0 + y1) / 2, p.z, jsAtan2(e.tx * s, e.tz * s)));
  }
}

inline const Rgb PRECAST{0.86, 0.79, 0.65}, PRECAST_SHADE{0.72, 0.67, 0.56}, DECK_DARK{0.2, 0.2, 0.2}, STAIR_GLASS{0.72, 0.84, 0.82};

// :494
inline void ucLawGarage(MeshBuilder& out, const Fit& fit) {
  const Ring ring = outline(fit, 0.4);
  const int n = (int)ring.size();
  int stair = -1;
  for (int i = 0; i < n; i++) {
    const double L = lenOf(ring, i);
    if (L > 4 && L < 9.5 && lenOf(ring, i - 1) > 15 && lenOf(ring, i + 1) > 15) stair = i;
  }
  const double GROUND = 4.6;
  const double DECK = 3.15;
  const int DECKS = 6;
  const double ROOF = GROUND + DECK * DECKS;
  const double PARAPET = ROOF + 1.0;
  std::vector<int> walls;
  for (int i = 0; i < n; i++) if (i != stair) walls.push_back(i);

  faceBand(out, ring, 0, GROUND, cface(PRECAST, Rgb{0.24, 0.27, 0.29}, 4.2, GROUND, "concrete"), &walls);
  faceBand(out, offsetRing(ring, -0.45), GROUND, PARAPET, tface(FaceKind::blank, DECK_DARK, "concrete"), &walls);
  capPolygon(out, ring, ROOF, Rgb{0.5, 0.5, 0.49}, T_concrete());
  for (const int i : walls) {
    const Fr e = edgeFr(ring, i);
    if (e.L < 1) continue;
    const double k = std::floor(e.L / 0.8);
    for (int j = 1; j < k; j++) {
      const double u = (e.L * j) / k;
      rect(out, e, u - 0.09, u + 0.09, GROUND, ROOF, -0.25, Rgb{0.62, 0.6, 0.55}, T_metal());
    }
    for (int d = 1; d <= DECKS; d++) {
      const double y = GROUND + DECK * d;
      blk(out, e, 0, e.L, -0.4, 0.05, y - 1.0, d == DECKS ? PARAPET : y + 0.05, PRECAST, T_concrete());
    }
    blk(out, e, 0, e.L, -0.45, 0.08, GROUND - 0.5, GROUND + 0.15, PRECAST, T_concrete());
    const double piers = jsMax(1, jsRound(e.L / 8.5));
    for (int j = 0; j <= piers; j++) {
      const double u = jsMin(e.L - 0.5, jsMax(0.5, (e.L * j) / piers));
      blk(out, e, u - 0.5, u + 0.5, -0.45, 0.4, GROUND - 0.5, PARAPET + 0.9, PRECAST, T_concrete());
      blk(out, e, u - 0.32, u + 0.32, -0.45, 0.25, PARAPET + 0.9, PARAPET + 1.5, PRECAST, T_concrete());
    }
  }
  const int li = longestOf(ring);
  if (li != stair) {
    const Fr e = edgeFr(ring, li);
    rect(out, e, e.L * 0.62, e.L * 0.62 + 7, 0, GROUND - 0.6, 0.06, Rgb{0.1, 0.1, 0.11}, T_concrete());
  }
  if (stair >= 0) {
    const Fr e = edgeFr(ring, stair);
    const double top = PARAPET + 2.2;
    blk(out, e, -0.8, e.L + 0.8, -1.0, 1.6, GROUND - 0.6, top, STAIR_GLASS, T_glass());
    const double k = jsMax(2, jsRound(e.L / 1.5));
    for (int j = 0; j <= k; j++) {
      const double u = -0.8 + ((e.L + 1.6) * j) / k;
      rect(out, e, u - 0.05, u + 0.05, GROUND - 0.6, top, 1.63, Rgb{0.78, 0.8, 0.78}, T_metal());
    }
    for (double y = GROUND + DECK * 0.5; y < top; y += DECK) rect(out, e, -0.8, e.L + 0.8, y - 0.06, y + 0.06, 1.63, Rgb{0.78, 0.8, 0.78}, T_metal());
    blk(out, e, -0.95, e.L + 0.95, -1.1, 1.75, top, top + 0.35, PRECAST, T_concrete());
    blk(out, e, -0.6, e.L + 0.6, 0, 2.2, 3.4, 3.65, Rgb{0.75, 0.76, 0.75}, T_metal());
    rect(out, e, -0.8, e.L + 0.8, 0, GROUND - 0.5, 0, PRECAST_SHADE, T_concrete());
    rect(out, e, 0.6, e.L - 0.6, 0, 3.3, 0.04, Rgb{0.22, 0.26, 0.28}, T_glass());
  }
}

}  // namespace sixth_ts

inline bool hasSixth(const std::string& k) { return k == "saintBoniface" || k == "oddFellowsTemple" || k == "b4_garage_387313434"; }
inline bool buildSixth(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "saintBoniface") { sixth_ts::saintBoniface(out, fit); return true; }
  if (k == "oddFellowsTemple") { sixth_ts::oddFellowsTemple(out, fit); return true; }
  if (k == "b4_garage_387313434") { sixth_ts::ucLawGarage(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
