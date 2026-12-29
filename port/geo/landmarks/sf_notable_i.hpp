// landmarks/sf/districts/notable.ts — the last notable builders (lmT20): pack-frame ones and the big blocks. Line-by-line; `// notable.ts:N` tags.
// sign() is a documented no-op (signage.hpp): omitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <optional>
#include <map>
#include <set>
#include <functional>
#include "../js_tan.hpp"
#include "sf_notable_h.hpp"
#include "sf_notable_e.hpp"

namespace geo {
namespace sf_notable_i_ts {
using sf_notable_b_ts::UVN;
using sf_notable_h_ts::jsHypot2;
using std::array;
using sf_ec4_ts::walls;
using sf_notable_b_ts::ecInset;
using sf_notable_b_ts::ecSoffit;
using sf_notable_e_ts::ecOnEdge;

// notable.ts:132 emanuElCopy
inline void copyPlaced(MeshBuilder& out, const MeshBuilder& m, double c, double s, double tx, double tz) {
  const size_t base = out.positions.size() / 3;
  for (size_t i = 0; i < m.positions.size(); i += 3) {
    const double x = m.positions[i], z = m.positions[i + 2];
    out.positions.push_back(x * c - z * s + tx); out.positions.push_back(m.positions[i + 1]); out.positions.push_back(x * s + z * c + tz);
    const double nx = m.normals[i], nz = m.normals[i + 2];
    out.normals.push_back(nx * c - nz * s); out.normals.push_back(m.normals[i + 1]); out.normals.push_back(nx * s + nz * c);
  }
  out.uvs.insert(out.uvs.end(), m.uvs.begin(), m.uvs.end());
  out.colors.insert(out.colors.end(), m.colors.begin(), m.colors.end());
  for (uint32_t idx : m.indices) out.indices.push_back((uint32_t)base + idx);
}

// notable.ts:800
inline const Ring& P43_RING() { static const Ring r{{-5.5, -4.6}, {0.1, -7.3}, {1.4, -4.7}, {2.3, -5.2}, {11.6, 13.2}, {4.5, 16.8}, {-4.8, -1.6}, {-4.1, -1.9}}; return r; }
inline const Rgb P43_WALL{0.925, 0.92, 0.9}, P43_TRIM{0.84, 0.84, 0.82}, P43_LINE{0.72, 0.72, 0.7}, P43_SHADE{0.6, 0.58, 0.54}, P43_ROOF{0.6, 0.6, 0.6}, P43_GLASS{0.3, 0.36, 0.42};

// notable.ts:829
inline void pier43FerryArch(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass"), RZ_CN = surfaceTag("concrete");
  MeshBuilder m;
  const Ring& ring = (fit.ring && fit.ring->size() >= 4) ? *fit.ring : P43_RING();
  int ei = 0; double el = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot2(b.x - a.x, b.z - a.z);
    if (l > el + 0.05) { el = l; ei = (int)i; }
  }
  const P2 a = ring[ei], b = ring[(ei + 1) % ring.size()];
  const double L = el;
  const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
  P2 n{-t.z, t.x};
  double sx = 0, sz = 0;
  for (const P2& p : ring) { sx += p.x; sz += p.z; }
  const P2 cen{sx / ring.size(), sz / ring.size()};
  if ((cen.x - a.x) * n.x + (cen.z - a.z) * n.z < 0) n = P2{-n.x, -n.z};
  struct UV { double u, v; };
  std::vector<UV> loc;
  for (const P2& p : ring) loc.push_back({(p.x - a.x) * t.x + (p.z - a.z) * t.z, (p.x - a.x) * n.x + (p.z - a.z) * n.z});
  double D = 0;
  for (const UV& p : loc) if (p.u > -0.3 && p.u < L + 0.3) D = jsMax(D, p.v);
  D = jsMax(5, jsMin(D, 12));
  double umin = INFINITY, umax = -INFINITY;
  for (const UV& p : loc) { umin = std::min(umin, p.u); umax = std::max(umax, p.u); }
  double su = 0, annexLen = 0;
  if (umin < -0.8 && -umin >= umax - L) { su = -1; annexLen = -umin; } else if (umax > L + 0.8) { su = 1; annexLen = umax - L; }
  double av0 = INFINITY, av1 = -INFINITY; bool any = false;
  for (const UV& p : loc) if (su < 0 ? p.u < -0.3 : p.u > L + 0.3) { any = true; av0 = std::min(av0, p.v); av1 = std::max(av1, p.v); }
  if (!any) { av0 = 0; av1 = 0; }

  const P2 M{a.x + t.x * L / 2 + n.x * D / 2, a.z + t.z * L / 2 + n.z * D / 2};
  auto W = [&](double u, double v, double y) -> V3 { return {M.x + t.x * u + n.x * v, y, M.z + t.z * u + n.z * v}; };
  const double head = jsAtan2(n.x, n.z);
  auto q = [&](const array<V3, 4>& p, double nu, double nv, double ny, const Rgb& c, double tag) {
    m.quad(p, V3{t.x * nu + n.x * nv, ny, t.z * nu + n.z * nv}, UVN, c, tag);
  };
  auto bx = [&](double u, double v, double y, double hu, double hv, double hy, const Rgb& c, double tag) {
    const V3 p = W(u, v, y);
    boxAlong(m, p[0], p[1], p[2], hu, hy, hv, head, c, tag);
  };

  const double HW = L / 2 - 0.5, BD = D / 2 - 0.4;
  const double TOP = 11.0, CORN = 11.7, APEX = jsMax(13.5, jsMin(15.2, fit.height != 0 ? fit.height : 14.8));
  const double R = 4.8, YS = 4.5, BAND = 1.2;
  const int N = 14;
  auto arc = [&](int k, double r) -> std::pair<double, double> {
    const double th = M_PI - ((double)k / N) * M_PI;
    return {r * jsCos(th), YS + r * jsSin(th)};
  };

  for (int f : {-1, 1}) {
    const double vf = f * BD;
    for (int s : {-1, 1}) q({{W(s * HW, vf, 0), W(s * R, vf, 0), W(s * R, vf, TOP), W(s * HW, vf, TOP)}}, 0, f, 0, P43_WALL, ST);
    for (int k = 0; k < N; k++) {
      const auto [u0, y0] = arc(k, R); const auto [u1, y1] = arc(k + 1, R);
      q({{W(u0, vf, y0), W(u1, vf, y1), W(u1, vf, TOP), W(u0, vf, TOP)}}, 0, f, 0, P43_WALL, ST);
    }
    const double pv = vf + f * 0.18;
    for (int k = 0; k < N; k++) {
      const auto [u0, y0] = arc(k, R); const auto [u1, y1] = arc(k + 1, R);
      const auto [w0, z0] = arc(k, R + BAND); const auto [w1, z1] = arc(k + 1, R + BAND);
      q({{W(u0, pv, y0), W(u1, pv, y1), W(w1, pv, z1), W(w0, pv, z0)}}, 0, f, 0, P43_TRIM, ST);
    }
    for (int s : {-1, 1}) {
      q({{W(s * R, pv, 0), W(s * (R + BAND), pv, 0), W(s * (R + BAND), pv, YS), W(s * R, pv, YS)}}, 0, f, 0, P43_TRIM, ST);
      q({{W(s * (R + BAND), vf, 0), W(s * (R + BAND), pv, 0), W(s * (R + BAND), pv, YS), W(s * (R + BAND), vf, YS)}}, s, 0, 0, P43_LINE, ST);
    }
    for (int s : {-1, 1}) {
      for (double y = 0.9; y < TOP - 0.4; y += 0.9) {
        q({{W(s * (HW - 2.3), vf + f * 0.03, y), W(s * HW, vf + f * 0.03, y), W(s * HW, vf + f * 0.03, y + 0.09), W(s * (HW - 2.3), vf + f * 0.03, y + 0.09)}}, 0, f, 0, P43_LINE, ST);
      }
      q({{W(s * (HW - 1.2) - 0.5, vf + f * 0.03, 8.0), W(s * (HW - 1.2) + 0.5, vf + f * 0.03, 8.0), W(s * (HW - 1.2) + 0.5, vf + f * 0.03, 9.8), W(s * (HW - 1.2) - 0.5, vf + f * 0.03, 9.8)}}, 0, f, 0, P43_LINE, ST);
    }
    q({{W(-HW, vf + f * 0.04, TOP - 0.55), W(HW, vf + f * 0.04, TOP - 0.55), W(HW, vf + f * 0.04, TOP), W(-HW, vf + f * 0.04, TOP)}}, 0, f, 0, P43_LINE, ST);
    for (double u = -HW + 0.4; u < HW; u += 0.8) bx(u, f * (BD + 0.1), TOP + 0.05, 0.22, 0.12, 0.2, P43_TRIM, ST);
    const double E = L / 2 - 0.2, cv = f * (D / 2);
    q({{W(-E, cv, CORN), W(E, cv, CORN), W(0, cv, APEX), W(0, cv, APEX)}}, 0, f, 0, P43_WALL, ST);
    for (int s : {-1, 1}) {
      const double cv2 = cv + f * 0.12;
      q({{W(s * E, cv2, CORN), W(0, cv2, APEX), W(0, cv2, APEX - 0.75), W(s * (E - 0.1), cv2, CORN + 0.0 + 0.0)}}, 0, f, 0, P43_TRIM, ST);
      q({{W(s * E, cv2, CORN), W(s * E, cv2, CORN + 0.5), W(0, cv2, APEX), W(0, cv2, APEX - 0.7)}}, s * 0.3, f, 0.9, P43_TRIM, ST);
    }
  }
  for (int s : {-1, 1}) {
    q({{W(s * HW, -BD, 0), W(s * HW, BD, 0), W(s * HW, BD, TOP), W(s * HW, -BD, TOP)}}, s, 0, 0, P43_WALL, ST);
    for (double y = 0.9; y < TOP - 0.4; y += 0.9) {
      q({{W(s * (HW + 0.03), -BD, y), W(s * (HW + 0.03), BD, y), W(s * (HW + 0.03), BD, y + 0.09), W(s * (HW + 0.03), -BD, y + 0.09)}}, s, 0, 0, P43_LINE, ST);
    }
  }
  for (int k = 0; k < N; k++) {
    const auto [u0, y0] = arc(k, R); const auto [u1, y1] = arc(k + 1, R);
    const double th = M_PI - ((k + 0.5) / N) * M_PI;
    q({{W(u0, -BD, y0), W(u1, -BD, y1), W(u1, BD, y1), W(u0, BD, y0)}}, -jsCos(th), 0, -jsSin(th), P43_SHADE, ST);
  }
  for (int s : {-1, 1}) q({{W(s * R, -BD, 0), W(s * R, BD, 0), W(s * R, BD, YS), W(s * R, -BD, YS)}}, -s, 0, 0, P43_SHADE, ST);
  bx(0, 0, TOP + 0.35, L / 2, D / 2, 0.35, P43_TRIM, ST);
  bx(0, 0, CORN + 0.04, L / 2 - 0.05, D / 2 - 0.05, 0.05, P43_LINE, ST);
  {
    const double E = L / 2 - 0.2, RV = D / 2 - 0.1;
    for (int s : {-1, 1}) {
      const double nu = s * (APEX - CORN), nyy = E;
      const double nl = jsHypot2(nu, nyy);
      q({{W(s * E, -RV, CORN), W(s * E, RV, CORN), W(0, RV, APEX), W(0, -RV, APEX)}}, nu / nl, 0, nyy / nl, P43_ROOF, RZ_CN);
    }
  }
  if (su != 0 && annexLen > 0.8) {
    const double AH = 4.9;
    const double u0 = su < 0 ? -L / 2 - annexLen : L / 2, u1 = su < 0 ? -L / 2 : L / 2 + annexLen;
    const double vA0 = av0 - D / 2, vA1 = av1 - D / 2;
    const double cu = (u0 + u1) / 2, cv = (vA0 + vA1) / 2, hu = (u1 - u0) / 2, hv = (vA1 - vA0) / 2;
    bx(cu, cv, AH / 2, hu - 0.05, hv - 0.05, AH / 2, P43_WALL, ST);
    bx(cu, cv, AH + 0.17, hu + 0.15, hv + 0.15, 0.17, P43_TRIM, ST);
    bx(cu, cv, AH + 0.38, hu + 0.05, hv + 0.05, 0.05, P43_LINE, ST);
    const double wu = cu + su * 0, wv0 = vA0 - 0.03, wv1 = vA1 + 0.03;
    q({{W(wu - 0.6, wv0, 1.6), W(wu + 0.6, wv0, 1.6), W(wu + 0.6, wv0, 3.5), W(wu - 0.6, wv0, 3.5)}}, 0, -1, 0, P43_GLASS, GL);
    q({{W(wu - 0.6, wv1, 1.6), W(wu + 0.6, wv1, 1.6), W(wu + 0.6, wv1, 3.5), W(wu - 0.6, wv1, 3.5)}}, 0, 1, 0, P43_GLASS, GL);
  }
  copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:111 emanuElCentroid
inline P2 emanuElCentroid(const Ring& r) {
  double a = 0, x = 0, z = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double k = p.x * q.z - q.x * p.z;
    a += k; x += (p.x + q.x) * k; z += (p.z + q.z) * k;
  }
  return {x / (3 * a), z / (3 * a)};
}

// ---------------------------------------------------------------------------------------------------------------
// The Pacific, 2121 Webster Street (notable.ts:4449)
// ---------------------------------------------------------------------------------------------------------------
inline Ring pacPoly(std::initializer_list<std::array<double, 2>> a) { Ring r; for (const auto& p : a) r.push_back({p[0], p[1]}); return r; }
// notable.ts:4455
inline const Ring& PAC_RING() { static const Ring r = pacPoly({{-40.8, 19.0}, {-39.5, 11.0}, {-34.8, -17.8}, {-34.7, -18.5}, {-25.3, -17.0}, {-17.8, -15.8}, {15.7, -10.5}, {15.6, -10.1}, {33.0, -7.3}, {34.2, -7.1}, {34.1, -6.4}, {37.1, 0.1}, {32.1, 30.7}, {31.9, 30.7}}); return r; }
inline const Ring& PAC_MAIN() { static const Ring r = pacPoly({{-31.55, -18.00}, {-25.30, -17.00}, {-17.80, -15.80}, {15.70, -10.50}, {15.60, -10.10}, {33.00, -7.30}, {34.20, -7.10}, {34.10, -6.40}, {37.10, 0.10}, {33.85, 20.01}, {-35.82, 8.97}}); return r; }
inline const Ring& PAC_WING() { static const Ring r = pacPoly({{33.85, 20.01}, {32.10, 30.70}, {31.90, 30.70}, {-37.49, 19.53}, {-35.82, 8.97}}); return r; }
inline const Ring& PAC_STRIP() { static const Ring r = pacPoly({{-40.80, 19.00}, {-39.50, 11.00}, {-34.80, -17.80}, {-34.70, -18.50}, {-31.55, -18.00}, {-37.49, 19.53}}); return r; }
inline const Ring& PAC_UP1() { static const Ring r = pacPoly({{-28.71, -11.30}, {29.73, -1.90}, {31.04, 0.92}, {28.69, 15.29}, {-31.42, 5.77}}); return r; }
inline const Ring& PAC_UP2() { static const Ring r = pacPoly({{-27.05, -9.01}, {28.36, -0.09}, {28.96, 1.21}, {27.04, 13.00}, {-29.13, 4.11}}); return r; }
inline const Rgb PAC_PANEL{0.66, 0.65, 0.62}, PAC_FRAME{0.82, 0.81, 0.78}, PAC_WHITE{0.945, 0.94, 0.925}, PAC_GLASS{0.427, 0.529, 0.588}, PAC_GLASS_B{0.36, 0.5, 0.56}, PAC_MULL{0.2, 0.27, 0.31}, PAC_STONE{0.784, 0.761, 0.706}, PAC_PIER{0.52, 0.48, 0.43}, PAC_ROOF{0.6, 0.6, 0.58}, PAC_HEDGE{0.3, 0.42, 0.24};

struct PacFace { P2 a; double tx, tz, nx, nz, L; };
// notable.ts:4486
inline PacFace pacFace(const P2& a, const P2& b) {
  const double dx = b.x - a.x, dz = b.z - a.z, L = jsHypot2(dx, dz);
  return {a, dx / L, dz / L, dz / L, -dx / L, L};
}
inline V3 pacAt(const PacFace& F, double s, double y, double o) { return {F.a.x + F.tx * s + F.nx * o, y, F.a.z + F.tz * s + F.nz * o}; }
// notable.ts:4492 one triangle wound to face n
inline void pacTri(MeshBuilder& m, const std::array<V3, 3>& p, const V3& n, const Rgb& c, double tag) {
  const uint32_t base = (uint32_t)(m.positions.size() / 3);
  for (int i = 0; i < 3; i++) {
    m.positions.insert(m.positions.end(), {p[i][0], p[i][1], p[i][2]});
    m.normals.insert(m.normals.end(), {n[0], n[1], n[2]});
    m.uvs.insert(m.uvs.end(), {UVN[i][0], UVN[i][1]});
    m.colors.insert(m.colors.end(), {c[0], c[1], c[2], tag});
  }
  const double e1[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
  const double e2[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  const double facing = (e1[1] * e2[2] - e1[2] * e2[1]) * n[0] + (e1[2] * e2[0] - e1[0] * e2[2]) * n[1] + (e1[0] * e2[1] - e1[1] * e2[0]) * n[2];
  if (facing > 0) m.indices.insert(m.indices.end(), {base, base + 2, base + 1});
  else m.indices.insert(m.indices.end(), {base, base + 1, base + 2});
}
// notable.ts:4510
inline bool pacInside(const P2& p, const Ring& poly) {
  bool c = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const P2 a = poly[i], b = poly[j];
    if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}
// notable.ts:4519
inline void pacWindow(MeshBuilder& m, const PacFace& F, double s, double y0, double w, double h, bool mull = true) {
  const double CN = surfaceTag("concrete"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const V3 n{F.nx, 0, F.nz};
  auto sq = [&](double s0, double s1, double a, double b, double o, const Rgb& c, double tag) {
    m.quad({{pacAt(F, s0, a, o), pacAt(F, s1, a, o), pacAt(F, s1, b, o), pacAt(F, s0, b, o)}}, n, UVN, c, tag);
  };
  sq(s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.2, y0 + h + 0.2, 0.06, PAC_FRAME, CN);
  sq(s - w / 2, s + w / 2, y0, y0 + h, 0.1, PAC_GLASS, GL);
  if (mull) sq(s + w * 0.16 - 0.04, s + w * 0.16 + 0.04, y0, y0 + h, 0.13, PAC_MULL, MT);
}
// notable.ts:4531
inline void pacBox(MeshBuilder& m, const PacFace& F, double s, double y0, double w, double h, double dep) {
  const double CN = surfaceTag("concrete"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const V3 n{F.nx, 0, F.nz};
  const double y1 = y0 + h, hw = w / 2;
  m.quad({{pacAt(F, s - hw - 0.2, y0 - 0.2, 0.06), pacAt(F, s + hw + 0.2, y0 - 0.2, 0.06), pacAt(F, s + hw + 0.2, y1 + 0.2, 0.06), pacAt(F, s - hw - 0.2, y1 + 0.2, 0.06)}}, n, UVN, PAC_FRAME, CN);
  auto A = [&](double y, double o = 0.1) -> V3 { return pacAt(F, s - hw, y, o); };
  auto B = [&](double y, double o = 0.1) -> V3 { return pacAt(F, s + hw, y, o); };
  auto C = [&](double y, double o) -> V3 { return pacAt(F, s, y, o); };
  const double dd = dep - 0.1, k = jsHypot2(dd, hw);
  const V3 nl{(-F.tx * dd + F.nx * hw) / k, 0, (-F.tz * dd + F.nz * hw) / k};
  const V3 nr{(F.tx * dd + F.nx * hw) / k, 0, (F.tz * dd + F.nz * hw) / k};
  m.quad({{A(y0), C(y0, dep), C(y1, dep), A(y1)}}, nl, UVN, PAC_GLASS, GL);
  m.quad({{C(y0, dep), B(y0), B(y1), C(y1, dep)}}, nr, UVN, PAC_GLASS_B, GL);
  const double sill = 0.22, ce = dep + 0.12;
  pacTri(m, {{A(y0, 0.06), B(y0, 0.06), C(y0, ce)}}, {0, 1, 0}, PAC_WHITE, MT);
  pacTri(m, {{A(y0 - sill, 0.06), B(y0 - sill, 0.06), C(y0 - sill, ce)}}, {0, -1, 0}, PAC_WHITE, MT);
  m.quad({{A(y0 - sill, 0.06), C(y0 - sill, ce), C(y0, ce), A(y0, 0.06)}}, nl, UVN, PAC_WHITE, MT);
  m.quad({{C(y0 - sill, ce), B(y0 - sill, 0.06), B(y0, 0.06), C(y0, ce)}}, nr, UVN, PAC_WHITE, MT);
  pacTri(m, {{A(y1, 0.06), B(y1, 0.06), C(y1, ce)}}, {0, -1, 0}, PAC_WHITE, MT);
  pacTri(m, {{A(y1 + 0.04, 0.06), B(y1 + 0.04, 0.06), C(y1 + 0.04, ce)}}, {0, 1, 0}, PAC_WHITE, MT);
}

// notable.ts:4567
inline void thePacific_2121_Webster(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("concrete"), AS = surfaceTag("ashlar"), MT = surfaceTag("metal"), GL = surfaceTag("glass"), ST = surfaceTag("stucco");
  MeshBuilder m;
  const double POD = 5.6, FL = (36 - POD) / 8;
  struct Part { const Ring* poly; double y0, y1; };
  const std::vector<Part> parts = {{&PAC_MAIN(), 0, 36}, {&PAC_WING(), 0, 8}, {&PAC_STRIP(), 0, 10}, {&PAC_UP1(), 36, 39.5}, {&PAC_UP2(), 39.5, 43}};
  auto covered = [&](double x, double z, double y, const Part& self) -> bool {
    for (const Part& p : parts) if (&p != &self && y > p.y0 && y < p.y1 && pacInside({x, z}, *p.poly)) return true;
    return false;
  };
  auto edges = [&](const Ring& poly) { std::vector<PacFace> r; for (size_t i = 0; i < poly.size(); i++) r.push_back(pacFace(poly[i], poly[(i + 1) % poly.size()])); return r; };
  auto row = [&](const Part& P, const PacFace& F, int k, double y0, double w, double h, double bay, bool boxes) {
    const double n = jsMax(1, jsRound((F.L - 2.2) / bay));
    for (int i = 0; i < (int)n; i++) {
      const double s = 1.1 + ((i + 0.5) * (F.L - 2.2)) / n;
      if (covered(F.a.x + F.tx * s + F.nx * 0.4, F.a.z + F.tz * s + F.nz * 0.4, y0 + h / 2, P)) continue;
      if (boxes && (i + 2 * k) % 3 == 0) pacBox(m, F, s, y0 - 0.1, w + 0.45, h + 0.2, 0.8);
      else pacWindow(m, F, s, y0, w, h);
    }
  };

  for (const Part& P : parts) {
    const bool stone = P.y1 <= 10;
    const bool glassTop = P.y0 == 39.5;
    for (const PacFace& F : edges(*P.poly)) {
      const V3 n{F.nx, 0, F.nz};
      const Rgb& col = glassTop ? PAC_GLASS : stone ? PAC_STONE : PAC_PANEL;
      m.quad({{pacAt(F, 0, P.y0, 0), pacAt(F, F.L, P.y0, 0), pacAt(F, F.L, P.y1, 0), pacAt(F, 0, P.y1, 0)}}, n, UVN, col, glassTop ? GL : stone ? AS : CN);
      if (F.L < 3.5) continue;
      if (glassTop) {
        const int k = (int)jsMax(1, jsRound(F.L / 2.8));
        for (int i = 0; i <= k; i++) {
          const double s = (i * F.L) / k;
          m.quad({{pacAt(F, s - 0.07, 39.5, 0.05), pacAt(F, s + 0.07, 39.5, 0.05), pacAt(F, s + 0.07, 43, 0.05), pacAt(F, s - 0.07, 43, 0.05)}}, n, UVN, PAC_FRAME, MT);
        }
        continue;
      }
      if (P.y1 == 36) {
        const bool street = F.nz < -0.3 || F.nx > 0.3;
        if (street) {
          const int k = (int)jsMax(1, jsRound((F.L - 2) / 4.2));
          for (int i = 0; i < k; i++) {
            const double s = 1 + ((i + 0.5) * (F.L - 2)) / k;
            if (!covered(F.a.x + F.tx * s + F.nx * 0.4, F.a.z + F.tz * s + F.nz * 0.4, 2, P) && i % 4 != 2) {
              m.quad({{pacAt(F, s - 1.6, 0.9, 0.08), pacAt(F, s + 1.6, 0.9, 0.08), pacAt(F, s + 1.6, 4.3, 0.08), pacAt(F, s - 1.6, 4.3, 0.08)}}, n, UVN, PAC_MULL, GL);
            }
          }
          m.quad({{pacAt(F, 0.6, 0, 1.3), pacAt(F, F.L - 0.6, 0, 1.3), pacAt(F, F.L - 0.6, 0.8, 1.3), pacAt(F, 0.6, 0.8, 1.3)}}, n, UVN, PAC_HEDGE, ST);
          m.quad({{pacAt(F, 0.6, 0.8, 1.3), pacAt(F, F.L - 0.6, 0.8, 1.3), pacAt(F, F.L - 0.6, 0.8, 0.5), pacAt(F, 0.6, 0.8, 0.5)}}, V3{0, 1, 0}, UVN, PAC_HEDGE, ST);
        }
        m.quad({{pacAt(F, 0, POD - 0.3, 0.22), pacAt(F, F.L, POD - 0.3, 0.22), pacAt(F, F.L, POD + 0.25, 0.22), pacAt(F, 0, POD + 0.25, 0.22)}}, n, UVN, PAC_WHITE, CN);
        m.quad({{pacAt(F, 0, POD + 0.25, 0.22), pacAt(F, F.L, POD + 0.25, 0.22), pacAt(F, F.L, POD + 0.25, 0), pacAt(F, 0, POD + 0.25, 0)}}, V3{0, 1, 0}, UVN, PAC_WHITE, CN);
        for (int k = 0; k < 8; k++) row(P, F, k, POD + k * FL + 0.8, 1.95, 2.55, 3.0, true);
      } else if (P.y1 == 39.5) {
        row(P, F, 0, 36.7, 1.95, 2.3, 3.0, false);
      } else {
        row(P, F, 0, 1.0, 2.2, 2.6, 3.6, false);
        if (P.y1 > 9) row(P, F, 1, 4.9, 2.2, 2.6, 3.6, false);
      }
    }
    capPolygonWithHoles(m, {*P.poly}, P.y1, PAC_ROOF, CN);
  }
  for (const PacFace& F : edges(PAC_UP1())) {
    const V3 n{F.nx, 0, F.nz};
    m.quad({{pacAt(F, 0, 36, 0.12), pacAt(F, F.L, 36, 0.12), pacAt(F, F.L, 36.4, 0.12), pacAt(F, 0, 36.4, 0.12)}}, n, UVN, PAC_WHITE, CN);
  }
  const Ring& M = PAC_MAIN();
  for (size_t i = 0; i < M.size(); i++) {
    const P2 p = M[(i + M.size() - 1) % M.size()], q = M[i], r = M[(i + 1) % M.size()];
    const PacFace F1 = pacFace(p, q), F2 = pacFace(q, r);
    if (F1.L < 3.5 || F2.L < 3.5) continue;
    if (std::fabs(F1.tx * F2.tz - F1.tz * F2.tx) < 0.5 || covered(q.x, q.z, 20, parts[0])) continue;
    const double w = 0.7;
    m.quad({{pacAt(F1, F1.L - w, 0, 0.1), pacAt(F1, F1.L, 0, 0.1), pacAt(F1, F1.L, 36, 0.1), pacAt(F1, F1.L - w, 36, 0.1)}}, V3{F1.nx, 0, F1.nz}, UVN, PAC_PIER, MT);
    m.quad({{pacAt(F2, 0, 0, 0.1), pacAt(F2, w, 0, 0.1), pacAt(F2, w, 36, 0.1), pacAt(F2, 0, 36, 0.1)}}, V3{F2.nx, 0, F2.nz}, UVN, PAC_PIER, MT);
  }
  {
    const PacFace F = pacFace(PAC_MAIN()[1], PAC_MAIN()[2]);
    const double s0 = 0.6, s1 = 5.4;
    auto lo = [&](double s, double y, double o) -> V3 { return pacAt(F, s, y, o); };
    const V3 n{F.nx, 0, F.nz};
    m.quad({{lo(s0, 0, 0.5), lo(s1, 0, 0.5), lo(s1, 6, 0.5), lo(s0, 6, 0.5)}}, n, UVN, PAC_STONE, AS);
    m.quad({{lo(s0, 6, 0.5), lo(s1, 6, 0.5), lo(s1, 6, 0), lo(s0, 6, 0)}}, V3{0, 1, 0}, UVN, PAC_STONE, AS);
    m.quad({{lo(s0, 0, 0), lo(s0, 0, 0.5), lo(s0, 6, 0.5), lo(s0, 6, 0)}}, V3{-F.tx, 0, -F.tz}, UVN, PAC_STONE, AS);
    m.quad({{lo(s1, 0, 0.5), lo(s1, 0, 0), lo(s1, 6, 0), lo(s1, 6, 0.5)}}, V3{F.tx, 0, F.tz}, UVN, PAC_STONE, AS);
  }
  const double th = ((171 + 180) * M_PI) / 180, c = jsCos(th), s = jsSin(th);
  Ring tr; for (const P2& p : PAC_RING()) tr.push_back({p.x * c - p.z * s, p.x * s + p.z * c});
  const P2 ca = emanuElCentroid(tr);
  const P2 cb = (fit.ring && fit.ring->size() >= 4) ? emanuElCentroid(*fit.ring) : P2{0, 0};
  copyPlaced(out, m, c, s, cb.x - ca.x, cb.z - ca.z);
}

// notable.ts:213 emOpening: one opening painted on a wall (rectangle to `spring`, then a round or segmental head)
inline void emOpening(MeshBuilder& m, double cx, double cz, double tx, double tz, double nx, double nz, double y0, double spring, double halfW, double rise,
                      const Rgb& c, double tag, double proud = 0.06, int seg = 6) {
  auto P = [&](double u, double y) -> V3 { return {cx + tx * u + nx * proud, y, cz + tz * u + nz * proud}; };
  const V3 n{nx, 0, nz};
  if (spring > y0) m.quad({{P(-halfW, y0), P(halfW, y0), P(halfW, spring), P(-halfW, spring)}}, n, UVN, c, tag);
  if (rise <= 0) return;
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg), a1 = M_PI * ((double)(k + 1) / seg);
    m.quad({{P(-halfW * jsCos(a0), spring), P(-halfW * jsCos(a1), spring), P(-halfW * jsCos(a1), spring + rise * jsSin(a1)), P(-halfW * jsCos(a0), spring + rise * jsSin(a0))}}, n, UVN, c, tag);
  }
}

// notable.ts:5088
inline const Rgb CB_FRAME{0.62, 0.63, 0.64}, CB_WHITE{0.72, 0.73, 0.73}, CB_GLASS{0.2, 0.28, 0.34}, CB_BLUE{0.27, 0.38, 0.5}, CB_MULL{0.66, 0.67, 0.68}, CB_GLASS0{0.15, 0.21, 0.25}, CB_DARK{0.14, 0.16, 0.18}, CB_PLINTH{0.44, 0.45, 0.47};

struct CbEdge { int i; P2 a, b; double l, nx, nz; };
inline std::vector<CbEdge> cbEdgesOf(const Ring& r) {
  std::vector<CbEdge> o;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    o.push_back({(int)i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  return o;
}

// notable.ts:5110
inline void chinaBasinLanding_185_Berry(MeshBuilder& out, const Fit& fit) {
  const double CC = surfaceTag("concrete"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  MeshBuilder m;
  Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && jsHypot2(ring[0].x - ring.back().x, ring[0].z - ring.back().z) < 0.3) ring.pop_back();
  {
    double a = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i], q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
    if (a < 0) std::reverse(ring.begin(), ring.end());
  }
  auto inset = [&](const Ring& r, double d) -> Ring {
    const auto e = cbEdgesOf(r); const size_t n = r.size();
    Ring o;
    for (size_t i = 0; i < n; i++) {
      const CbEdge& e0 = e[(i + n - 1) % n]; const CbEdge& e1 = e[i];
      const double k = 1 + e0.nx * e1.nx + e0.nz * e1.nz;
      o.push_back({r[i].x - ((e0.nx + e1.nx) / k) * d, r[i].z - ((e0.nz + e1.nz) / k) * d});
    }
    return o;
  };
  Ring simple = ring;
  for (;;) {
    const auto e = cbEdgesOf(simple);
    int k = -1; double best = 6;
    for (size_t i = 0; i < e.size(); i++) if (e[i].l < best) { best = e[i].l; k = (int)i; }
    if (k < 0 || simple.size() <= 4) break;
    simple.erase(simple.begin() + ((k + 1) % simple.size()));
  }
  const auto info = cbEdgesOf(ring);
  int frontI = -1;
  for (const CbEdge& e : info) if (e.l > 40 && e.nz < -0.85) { if (frontI < 0 || e.l > info[frontI].l) frontI = e.i; }
  if (frontI < 0) { frontI = 0; for (const CbEdge& e : info) if (e.nz < info[frontI].nz) frontI = e.i; }

  const double H = fit.height > 10 ? fit.height : 25;
  const double PL = 1.1;
  const double FL = (H - PL - 0.4) / 5;
  const double YB = PL + FL * 3;
  const double STEP = 2.6;
  auto qd = [&](const std::array<V3, 4>& pts, const V3& nrm, const Rgb& c, double tag) {
    const V3 e1{pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2]};
    const V3 e2{pts[3][0] - pts[0][0], pts[3][1] - pts[0][1], pts[3][2] - pts[0][2]};
    const double cx = e1[1] * e2[2] - e1[2] * e2[1], cy = e1[2] * e2[0] - e1[0] * e2[2], cz = e1[0] * e2[1] - e1[1] * e2[0];
    const bool ok = cx * nrm[0] + cy * nrm[1] + cz * nrm[2] < 0;
    if (ok) m.quad(pts, nrm, UVN, c, tag);
    else m.quad({{pts[0], pts[3], pts[2], pts[1]}}, nrm, UVN, c, tag);
  };
  struct Wall {
    P2 a; double tx, tz, nx, nz;
    V3 P(double u, double y, double pr = 0) const { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; }
  };
  auto wallOf = [&](const P2& a, const P2& b, double nx, double nz, double l) { return Wall{a, (b.x - a.x) / l, (b.z - a.z) / l, nx, nz}; };
  auto face = [&](const Wall& W, double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
    qd({{W.P(u0, ya, pr), W.P(u1, ya, pr), W.P(u1, yb, pr), W.P(u0, yb, pr)}}, V3{W.nx, 0, W.nz}, c, tag);
  };

  for (const CbEdge& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.4) continue;
    const Wall W = wallOf(a, b, nx, nz, l);
    const double tx = W.tx, tz = W.tz;
    auto P = [&](double u, double y, double pr = 0) { return W.P(u, y, pr); };
    const bool isFront = e.i == frontI;
    face(W, 0, l, -3, PL, 0, CB_PLINTH, CC);
    face(W, 0, l, PL, YB, 0, CB_FRAME, CC);
    if (l < 3.4) continue;
    face(W, 0, l, PL + 0.85, PL + 0.95, 0.3, CB_MULL, MT);
    face(W, 0, l, PL + 0.05, PL + 0.12, 0.3, CB_MULL, MT);
    for (double u = 3; u < l - 1; u += 6) face(W, u - 0.04, u + 0.04, PL, PL + 0.95, 0.3, CB_MULL, MT);
    const int kb = (int)jsMax(1, jsRound(l / 5.5)); const double w = l / kb;
    for (int s = 0; s < 3; s++) {
      const double f = PL + FL * s;
      face(W, 0, l, f + 0.7, f + FL - 0.5, 0.05, s == 0 ? CB_GLASS0 : CB_GLASS, GL);
      face(W, 0, l, f + FL * 0.5 + 0.05, f + FL * 0.5 + 0.13, 0.1, CB_MULL, MT);
      face(W, 0, l, f + FL - 0.5, f + FL + 0.12, 0.2, CB_FRAME, CC);
      qd({{P(0, f + FL - 0.5, 0.2), P(l, f + FL - 0.5, 0.2), P(l, f + FL - 0.5, 0), P(0, f + FL - 0.5, 0)}}, V3{0, -1, 0}, CB_FRAME, CC);
    }
    for (int j = 0; j <= kb; j++) {
      const double u = w * j;
      const double u0 = jsMax(0, u - 0.28), u1 = jsMin(l, u + 0.28);
      face(W, u0, u1, PL, YB, 0.16, CB_FRAME, CC);
      if (u0 > 0) qd({{P(u0, PL, 0), P(u0, PL, 0.16), P(u0, YB, 0.16), P(u0, YB, 0)}}, V3{-tx, 0, -tz}, CB_FRAME, CC);
      if (u1 < l) qd({{P(u1, PL, 0), P(u1, PL, 0.16), P(u1, YB, 0.16), P(u1, YB, 0)}}, V3{tx, 0, tz}, CB_FRAME, CC);
      if (j < kb) for (double t : {1.0 / 3, 2.0 / 3}) face(W, u + w * t - 0.03, u + w * t + 0.03, PL + 0.7, YB, 0.12, CB_MULL, MT);
    }
    face(W, 0, l, YB - 0.9, YB + 0.2, 0.35, CB_FRAME, CC);
    qd({{P(0, YB + 0.2, 0.35), P(l, YB + 0.2, 0.35), P(l, YB + 0.2, 0), P(0, YB + 0.2, 0)}}, V3{0, 1, 0}, CB_FRAME, CC);

    if (isFront) {
      const int k = (int)jsMax(1, jsRound(l / 60));
      for (int q = 0; q < k; q++) {
        const double uc = (l * (q + 0.5)) / k;
        const double hd = jsAtan2(nx, nz);
        const double D = 1.3, PW = 5.0;
        const double top = H + 2.2;
        const double cx = a.x + tx * uc + nx * (0.7 - D / 2), cz = a.z + tz * uc + nz * (0.7 - D / 2);
        boxAlong(m, cx, (top - 2) / 2, cz, PW, (top + 2) / 2, D / 2, hd, CB_WHITE, CC);
        const double pf = 0.74;
        auto sq = [&](double uOff, double y) { face(W, uc + uOff - 0.6, uc + uOff + 0.6, y, y + 1.2, pf + 0.03, CB_DARK, GL); };
        for (int sgn : {-1, 1}) { sq(sgn * 4.1, PL + 2.6); sq(sgn * 4.1, PL + 2.6 + FL * 1.3); sq(sgn * 4.1, PL + 2.6 + FL * 2.6); }
        const double sp = H - 3.4;
        emOpening(m, a.x + tx * uc + nx * 0, a.z + tz * uc + nz * 0, tx, tz, nx, nz, H - 6.4, sp, 3.0, 3.0, CB_GLASS, GL, pf + 0.03, 10);
        face(W, uc - 0.04, uc + 0.04, H - 6.4, sp + 3.0, pf + 0.06, CB_MULL, MT);
        face(W, uc - 3.0, uc + 3.0, sp - 0.04, sp + 0.04, pf + 0.06, CB_MULL, MT);
        face(W, uc - 3.6, uc + 3.6, H - 8.2, H - 6.6, pf + 0.25, CB_DARK, MT);
        qd({{P(uc - 3.6, H - 6.6, pf + 0.25), P(uc + 3.6, H - 6.6, pf + 0.25), P(uc + 3.6, H - 6.6, pf), P(uc - 3.6, H - 6.6, pf)}}, V3{0, 1, 0}, CB_DARK, MT);
        face(W, uc - 3.3, uc + 3.3, H - 13.0, H - 8.5, pf + 0.03, CB_GLASS, GL);
        face(W, uc - 3.3, uc + 3.3, H - 11.2, H - 11.1, pf + 0.06, CB_MULL, MT);
        for (int g = -2; g <= 2; g++) face(W, uc + g * 1.3 - 0.03, uc + g * 1.3 + 0.03, H - 13.0, H - 8.5, pf + 0.06, CB_MULL, MT);
        face(W, uc - 3.6, uc + 3.6, H - 14.6, H - 13.3, pf + 0.25, CB_DARK, MT);
        face(W, uc - 2.8, uc + 2.8, PL, PL + 4.2, pf + 0.03, CB_DARK, GL);
        for (int s = 0; s < 3; s++) {
          boxAlong(m, a.x + tx * uc + nx * (0.7 + 0.3 * (s + 0.5)), PL * (0.34 * (3 - s)) / 2 + 0.0, a.z + tz * uc + nz * (0.7 + 0.3 * (s + 0.5)),
                   3.0, PL * 0.17 * (3 - s), 0.15, hd, CB_PLINTH, CC);
        }
      }
    }
  }

  const Ring ring2 = inset(simple, STEP);
  capPolygonWithHoles(m, {ring, ring2}, YB + 0.2, CB_FRAME, CC);
  for (const CbEdge& e : cbEdgesOf(ring2)) {
    const double l = e.l;
    if (l < 0.5) continue;
    const Wall W = wallOf(e.a, e.b, e.nx, e.nz, l);
    face(W, 0, l, YB + 0.2, H, 0, CB_BLUE, GL);
    for (int s = 0; s < 2; s++) {
      const double f = YB + 0.2 + (H - YB - 0.2) * s / 2;
      face(W, 0, l, f + (H - YB - 0.2) / 2 - 0.12, f + (H - YB - 0.2) / 2 + 0.02, 0.1, CB_FRAME, MT);
    }
    const int k = (int)jsMax(1, jsRound(l / 3.0));
    for (int j = 0; j <= k; j++) {
      const double u = (l * j) / k;
      face(W, jsMax(0, u - 0.05), jsMin(l, u + 0.05), YB + 0.2, H, 0.08, CB_MULL, MT);
    }
    face(W, 0, l, H - 0.1, H + 0.3, 0.12, CB_FRAME, CC);
  }
  capPolygonWithHoles(m, {ring2}, H + 0.3, CB_FRAME, CC);
  capPolygonWithHoles(m, {ring}, YB - 0.9, CB_FRAME, CC);
  copyPlaced(out, m, 1, 0, 0, 0);
}

// ---------------------------------------------------------------------------------------------------------------
// 650 Townsend Street, the former Zynga headquarters (notable.ts:4196)
// ---------------------------------------------------------------------------------------------------------------
inline const Rgb ZY_BRICK{0.38, 0.17, 0.14}, ZY_BRICK_D{0.3, 0.13, 0.11}, ZY_STONE{0.6, 0.52, 0.47}, ZY_STONE_L{0.68, 0.64, 0.6}, ZY_GLASS{0.3, 0.39, 0.47}, ZY_SPAN{0.4, 0.5, 0.58}, ZY_FRAME{0.2, 0.22, 0.25}, ZY_DARK{0.07, 0.08, 0.1}, ZY_RED{0.62, 0.13, 0.15}, ZY_WHITE{1, 1, 1}, ZY_DECK{0.6, 0.6, 0.58}, ZY_TEAL{0.2, 0.42, 0.45}, ZY_ROOF{0.5, 0.5, 0.49};
// notable.ts:4218
inline const std::vector<std::vector<std::array<double, 2>>>& ZY_DOG() {
  static const std::vector<std::vector<std::array<double, 2>>> d = {
    {{1.3, 4.2}, {6.2, 4.2}, {6.2, 7.0}, {1.0, 6.4}}, {{5.4, 3.9}, {7.2, 3.9}, {7.4, 7.6}, {5.4, 7.4}}, {{6.4, 6.2}, {9.4, 6.2}, {9.6, 8.6}, {6.8, 9.0}},
    {{8.8, 6.0}, {9.9, 6.4}, {9.9, 7.8}, {8.8, 7.8}}, {{6.8, 9.0}, {7.6, 9.9}, {8.3, 8.9}, {8.3, 8.9}}, {{8.0, 8.9}, {8.9, 9.7}, {9.2, 8.7}, {9.2, 8.7}},
    {{5.6, 0}, {6.9, 0}, {6.9, 4.3}, {5.6, 4.3}}, {{4.6, 0}, {5.5, 0}, {5.5, 4.3}, {4.6, 4.3}}, {{1.4, 0}, {2.7, 0}, {2.9, 4.3}, {1.4, 4.3}},
    {{2.9, 0}, {3.8, 0}, {3.8, 4.2}, {2.9, 4.2}}, {{0.5, 6.3}, {1.3, 6.3}, {0.9, 8.0}, {0.2, 8.2}}};
  return d;
}
struct ZyDrum { P2 c{0, 0}; double r = 1, phi = 0; int i0 = 0, i1 = 0; };
struct ZyPlan { Ring pts; std::vector<int> kind; ZyDrum drum; };
// notable.ts:4237
inline ZyPlan zyPlan(const std::optional<Ring>& ring) {
  Ring R = (ring && ring->size() >= 4) ? *ring : Ring{{-73, -47}, {67, -48}, {67, 35}, {-73, 35}};
  const size_t n = R.size();
  double area = 0;
  for (size_t i = 0; i < n; i++) { const P2 a = R[i], b = R[(i + 1) % n]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(R.begin(), R.end());
  struct E { P2 a, b; double L; };
  std::vector<E> es;
  for (size_t i = 0; i < n; i++) {
    const P2 a = R[i], b = R[(i + 1) % n];
    const double L = jsHypot2(R[(i + 1) % n].x - a.x, R[(i + 1) % n].z - a.z);
    if (L > 15) es.push_back({a, b, L});
  }
  Ring corners;
  if (es.size() == 4) {
    for (size_t i = 0; i < 4; i++) {
      const E& e = es[i]; const E& f = es[(i + 1) % 4];
      const P2 d1{e.b.x - e.a.x, e.b.z - e.a.z}, d2{f.b.x - f.a.x, f.b.z - f.a.z};
      const double den = d1.x * d2.z - d1.z * d2.x;
      const double s = ((f.a.x - e.a.x) * d2.z - (f.a.z - e.a.z) * d2.x) / (std::fabs(den) < 1e-6 ? 1e-6 : den);
      corners.push_back({e.a.x + d1.x * s, e.a.z + d1.z * s});
    }
  } else {
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : R) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
    corners = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  }
  int B = 0;
  for (int i = 0; i < (int)corners.size(); i++) if (corners[i].x + corners[i].z < corners[B].x + corners[B].z) B = i;
  int A = -1;
  for (int i = 0; i < (int)corners.size(); i++) if (i != B && (A < 0 || corners[i].x < corners[A].x)) A = i;
  ZyPlan o;
  for (int k = 0; k < 4; k++) {
    const P2 C = corners[k], P = corners[(k + 3) % 4], Qn = corners[(k + 1) % 4];
    const double r = k == B ? 15 : k == A ? 7 : 4;
    const double l1 = jsHypot2(P.x - C.x, P.z - C.z), l2 = jsHypot2(Qn.x - C.x, Qn.z - C.z);
    const P2 v1{(P.x - C.x) / l1, (P.z - C.z) / l1}, v2{(Qn.x - C.x) / l2, (Qn.z - C.z) / l2};
    const double th = jsAcos(jsMax(-1, jsMin(1, v1.x * v2.x + v1.z * v2.z)));
    const double d = r / jsTan(th / 2);
    const P2 bis{v1.x + v2.x, v1.z + v2.z};
    const double bl = jsHypot2(bis.x, bis.z);
    const double dist = r / jsSin(th / 2);
    const P2 c{C.x + (bis.x / bl) * dist, C.z + (bis.z / bl) * dist};
    const P2 t1{C.x + v1.x * d, C.z + v1.z * d}, t2{C.x + v2.x * d, C.z + v2.z * d};
    const double a1 = jsAtan2(t1.z - c.z, t1.x - c.x);
    double dl = jsAtan2(t2.z - c.z, t2.x - c.x) - a1;
    while (dl > M_PI) dl -= 2 * M_PI;
    while (dl < -M_PI) dl += 2 * M_PI;
    const int ns = (int)jsMax(2, std::ceil(std::fabs(dl) / (k == B ? 0.1 : 0.2)));
    const int i0 = (int)o.pts.size();
    for (int s = 0; s <= ns; s++) {
      o.pts.push_back({c.x + jsCos(a1 + (dl * s) / ns) * r, c.z + jsSin(a1 + (dl * s) / ns) * r});
      o.kind.push_back(s == ns ? 0 : k == B ? 2 : k == A ? 3 : 1);
    }
    if (k == B) o.drum = {c, r, jsAtan2(C.z - c.z, C.x - c.x), i0, i0 + ns};
  }
  return o;
}

// notable.ts:4292
inline void zyngaHQ_650_Townsend(MeshBuilder& out, const Fit& fit) {
  const double ZY_BK = surfaceTag("brick"), ZY_CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  MeshBuilder m;
  const ZyPlan plan = zyPlan(fit.ring);
  const Ring& pts = plan.pts; const auto& kind = plan.kind; const ZyDrum& drum = plan.drum;
  const int NS = (int)pts.size();
  const double H = 20, HD = 24, Y0 = -1;
  const V3 up{0, 1, 0};
  auto nrm = [](double x, double z) -> V3 { return {x, 0, z}; };
  auto Q = [&](const std::array<V3, 4>& p, const V3& nv, const Rgb& col, double tag) { m.quad(p, nv, UVN, col, tag); };
  struct Seg { P2 a, b; double L; P2 t, n; int k; };
  std::vector<Seg> S;
  for (int i = 0; i < NS; i++) {
    const P2 a = pts[i], b = pts[(i + 1) % NS];
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
    S.push_back({a, b, L, t, {t.z, -t.x}, kind[i]});
  }
  auto P3 = [&](const Seg& s, double u, double d, double y) -> V3 { return {s.a.x + s.t.x * u + s.n.x * d, y, s.a.z + s.t.z * u + s.n.z * d}; };
  auto rect = [&](const Seg& s, double u0, double u1, double d, double y0, double y1, const Rgb& col, double tag) {
    Q({{P3(s, u0, d, y0), P3(s, u1, d, y0), P3(s, u1, d, y1), P3(s, u0, d, y1)}}, nrm(s.n.x, s.n.z), col, tag);
  };
  auto slab = [&](const Seg& s, double u0, double u1, double d, double y0, double y1, const Rgb& col, double tag) {
    rect(s, u0, u1, d, y0, y1, col, tag);
    Q({{P3(s, u0, 0, y1), P3(s, u1, 0, y1), P3(s, u1, d, y1), P3(s, u0, d, y1)}}, up, col, tag);
    Q({{P3(s, u0, 0, y0), P3(s, u0, d, y0), P3(s, u0, d, y1), P3(s, u0, 0, y1)}}, nrm(-s.t.x, -s.t.z), col, tag);
    Q({{P3(s, u1, d, y0), P3(s, u1, 0, y0), P3(s, u1, 0, y1), P3(s, u1, d, y1)}}, nrm(s.t.x, s.t.z), col, tag);
  };

  int gj = -1;
  for (int j = 0; j < NS; j++) { const Seg& s = S[j]; if (s.k == 0 && s.L > 15 && (gj < 0 || s.n.x < S[gj].n.x)) gj = j; }
  const double G0z = drum.c.z + drum.r + 3, G1z = G0z + 40;
  auto gu = [&](double z) { return (z - S[gj].a.z) / S[gj].t.z; };
  // the garage's gap lies within its wall; none where no wall is long enough, or it runs across (a gap that never ends fills the memory)
  const bool gap = gj >= 0 && std::fabs(S[gj].t.z) > 1e-3;
  const double gA = gap ? jsMin(S[gj].L, jsMax(0, jsMin(gu(G0z), gu(G1z)))) : 0;
  const double gB = gap ? jsMax(gA, jsMin(S[gj].L, jsMax(gu(G0z), gu(G1z)))) : 0;

  auto wall = [&](int j, double u0, double u1, double top) {
    const Seg& s = S[j];
    if (u1 - u0 < 0.05) return;
    rect(s, u0, u1, 0, Y0, top, ZY_BRICK, ZY_BK);
    rect(s, u0, u1, 0.05, Y0, 0.9, ZY_BRICK_D, ZY_BK);
    slab(s, u0, u1, 0.18, 4.5, 5.3, ZY_STONE, ZY_CN);
    slab(s, u0, u1, 0.4, top - 1.0, top, ZY_STONE_L, ZY_CN);
    if (s.k == 3) {
      rect(s, u0, u1, 0.1, 7.5, 16.5, ZY_DARK, ZY_CN);
      rect(s, u0, u1, 0.14, 11.8, 12.1, ZY_WHITE, ZY_CN);
      rect(s, u0, u1, 0.14, 7.5, 7.8, ZY_WHITE, ZY_CN);
      rect(s, u0, u1, 0.14, 16.2, 16.5, ZY_WHITE, ZY_CN);
      return;
    }
    if (s.k != 0 || s.L < 4) return;
    for (double u = u0 + 1.0; u + 3.2 < u1; u += 4.6) rect(s, u, u + 3.2, 0.1, 0.9, 4.2, ZY_DARK, GL);
    const double pitch = 9, pier = 3.2, gw = pitch - pier;
    for (double u = u0 + pier / 2 + 0.3; u + gw + pier / 2 < u1; u += pitch) {
      const double y0 = 5.9, y1 = top - 1.4;
      rect(s, u, u + gw, 0.1, y0, y1, ZY_GLASS, GL);
      for (int q = 1; q < 4; q++) rect(s, u + (gw * q) / 4 - 0.04, u + (gw * q) / 4 + 0.04, 0.14, y0, y1, ZY_FRAME, ZY_CN);
      for (double y = y0 + 3.2; y < y1 - 0.5; y += 3.2) rect(s, u, u + gw, 0.14, y - 0.25, y + 0.25, ZY_SPAN, ZY_CN);
      rect(s, u + gw + pier / 2 - 0.25, u + gw + pier / 2 + 0.25, 0.1, 5.6, top - 1.0, ZY_STONE_L, ZY_BK);
    }
  };
  for (int j = 0; j < NS; j++) {
    const Seg& s = S[j];
    if (s.k == 2) continue;
    if (j == gj) { wall(j, 0, gA, H); wall(j, gB, s.L, H); } else wall(j, 0, s.L, H);
  }
  int fj = 0;
  for (int j = 0; j < NS; j++) { const Seg& s = S[j]; if (s.k == 0 && s.L > 15 && s.n.z < S[fj].n.z) fj = j; }
  {
    const Seg& s = S[fj]; const double u = s.L * 0.5;
    slab(s, u, u + 12, 3.2, 4.9, 5.3, ZY_TEAL, GL);
    rect(s, u, u + 12, 0.12, 0.9, 4.6, ZY_DARK, GL);
    rect(s, u, u + 12, 0.12, 5.9, 12, Rgb{0.25, 0.4, 0.55}, GL);
  }

  if (gj >= 0 && gB - gA > 6) {
    const Seg& s = S[gj];
    const double DEP = 5;
    rect(s, gA, gB, -DEP, Y0, H, ZY_DARK, ZY_CN);
    for (double y = 0; y < H; y += 4) {
      Q({{P3(s, gA, -DEP, y + 0.45), P3(s, gB, -DEP, y + 0.45), P3(s, gB, 0, y + 0.45), P3(s, gA, 0, y + 0.45)}}, up, ZY_DECK, ZY_CN);
      slab(s, gA, gB, 0.15, y, y + 1.0, ZY_DECK, ZY_CN);
    }
    for (double u = gA; u <= gB + 0.01; u += (gB - gA) / jsRound((gB - gA) / 6)) {
      Q({{P3(s, u - 0.3, 0.05, 0), P3(s, u + 0.3, 0.05, 0), P3(s, u + 0.3, 0.05, H), P3(s, u - 0.3, 0.05, H)}}, nrm(s.n.x, s.n.z), ZY_DECK, ZY_CN);
    }
    for (const auto& us : std::array<std::array<double, 2>, 2>{{{gA, -1}, {gB, 1}}}) {
      const double u = us[0], sg = us[1];
      Q({{P3(s, u, 0, Y0), P3(s, u, -DEP, Y0), P3(s, u, -DEP, H), P3(s, u, 0, H)}}, nrm(s.t.x * sg, s.t.z * sg), ZY_BRICK, ZY_BK);
    }
  }

  const P2 c = drum.c; const double r = drum.r, phi = drum.phi;
  auto AP = [&](double a, double rr, double y) -> V3 { return {c.x + jsCos(a) * rr, y, c.z + jsSin(a) * rr}; };
  auto ring3 = [&](double a0, double a1, double rr, double y0, double y1, const Rgb& col, double tag, double step = 0.09) {
    const int k = (int)jsMax(1, std::ceil(std::fabs(a1 - a0) / step));
    for (int i = 0; i < k; i++) {
      const double a = a0 + ((a1 - a0) * i) / k, b = a0 + ((a1 - a0) * (i + 1)) / k;
      Q({{AP(a, rr, y0), AP(b, rr, y0), AP(b, rr, y1), AP(a, rr, y1)}}, nrm(jsCos((a + b) / 2), jsSin((a + b) / 2)), col, tag);
    }
  };
  const double SP = M_PI / 4;
  const double a0 = phi - SP, a1 = phi + SP;
  ring3(a0, a1, r, Y0, HD, ZY_BRICK, ZY_BK);
  ring3(a0, a1, r + 0.05, Y0, 0.9, ZY_BRICK_D, ZY_BK);
  ring3(a0, a1, r + 0.2, 6.0, 6.7, ZY_STONE, ZY_BK);
  ring3(a0, a1, r + 0.15, 7.4, 7.6, ZY_STONE_L, ZY_BK);
  ring3(a0, a1, r + 0.15, 19.6, 19.8, ZY_STONE_L, ZY_BK);
  ring3(a0, a1, r + 0.4, HD - 1.4, HD, ZY_STONE_L, ZY_BK);
  for (const auto& yy : std::array<std::array<double, 2>, 2>{{{7.9, 9.3}, {19.9, 21.3}}}) {
    const double y0 = yy[0], y1 = yy[1];
    ring3(phi - 0.62, phi + 0.62, r + 0.12, y0, y1, ZY_BRICK_D, ZY_BK);
    for (double a = phi - 0.6; a < phi + 0.6; a += 0.045) ring3(a, a + 0.02, r + 0.16, y0 + 0.2, y1 - 0.2, ZY_DARK, ZY_CN);
  }
  ring3(phi - 0.39, phi + 0.39, r + 0.2, 9.4, 19.7, ZY_RED, ZY_CN, 0.06);
  const double rp = r + 0.3, sc = 0.98;
  auto dy = [](double y) { return y <= 4.3 ? y * 0.7 : 3.0 + (y - 4.3) * 0.95; };
  for (const auto& piece : ZY_DOG()) {
    std::array<V3, 4> pp;
    for (size_t i = 0; i < 4; i++) pp[i] = AP(phi + ((piece[i][0] - 5) * sc) / rp, rp, 10.6 + dy(piece[i][1]) * sc);
    double sum = 0; for (const auto& q : piece) sum += q[0];
    const double am = phi + ((sum / piece.size() - 5) * sc) / rp;
    Q(pp, nrm(jsCos(am), jsSin(am)), ZY_WHITE, ZY_CN);
  }
  ring3(phi - 0.2, phi + 0.2, r + 0.3, 0, 6.0, ZY_STONE_L, ZY_BK);
  ring3(phi - 0.1, phi + 0.1, r + 0.34, 0, 4.4, ZY_DARK, ZY_CN, 0.1);
  for (int sg : {-1, 1}) {
    for (const auto& oo : std::array<std::array<double, 2>, 2>{{{0.52, 0.6}, {0.66, 0.74}}}) ring3(phi + sg * oo[0], phi + sg * oo[1], r + 0.1, 8.5, 19.4, ZY_GLASS, GL, 0.04);
  }
  Ring roofPts;
  for (int i = drum.i0; i <= drum.i1; i++) roofPts.push_back(pts[i]);
  roofPts.push_back(c);
  capPolygonWithHoles(m, {roofPts}, HD, ZY_ROOF, ZY_CN);
  for (const auto& es : std::array<std::pair<P2, int>, 2>{{{pts[drum.i0], -1}, {pts[drum.i1], 1}}}) {
    const P2 e = es.first; const int sg = es.second;
    const double dx = c.x - e.x, dz = c.z - e.z, l = jsHypot2(dx, dz);
    Q({{V3{e.x, H, e.z}, V3{c.x, H, c.z}, V3{c.x, HD, c.z}, V3{e.x, HD, e.z}}}, nrm((sg * dz) / l, (-sg * dx) / l), ZY_BRICK, ZY_BK);
  }
  capPolygonWithHoles(m, {pts}, H, ZY_ROOF, ZY_CN);
  copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:7660 the Gap plan in the evidence pack's frame
inline const Ring& GAP_RING() { static const Ring r{{-39.3, -0.9}, {9.4, -49.3}, {12.6, -46.2}, {15.5, -49.1}, {39.0, -25.9}, {36.8, -23.6}, {46.4, -14.1},
  {48.7, -16.5}, {72.1, 6.8}, {17.5, 61.1}, {-5.6, 38.1}, {-3.4, 35.8}, {-13.0, 26.2}, {-15.5, 28.7}, {-34.0, 10.3},
  {-36.3, 8.0}, {-38.9, 5.5}, {-37.0, 3.6}, {-35.9, 2.5}}; return r; }
inline const Ring& GAP_DIAMOND() { static const Ring r{{-28.8, -3.5}, {6.0, -37.5}, {37.5, -5.6}, {28.7, 3.0}, {33.0, 7.3}, {30.2, 10.0}, {32.7, 12.5},
  {22.4, 22.5}, {20.1, 20.2}, {18.0, 22.2}, {13.7, 17.8}, {2.7, 28.4}}; return r; }
inline const Ring& GAP_TOWER() { static const Ring r{{19.8, -0.4}, {29.9, 9.9}, {20.1, 19.4}, {10.0, 9.1}}; return r; }
inline const Ring& GAP_CROWN() { static const Ring r{{20.2, 2.3}, {27.4, 9.6}, {20.2, 16.5}, {13.0, 9.2}}; return r; }
constexpr int GAP_FRONT_EDGE = 8;
constexpr double GAP_FRONT = 53;

struct GapPlace { double c, s, tx, tz, res; };
// notable.ts:7683
inline GapPlace gapPlace(const std::optional<Ring>& ring) {
  Ring R = ring ? *ring : Ring{};
  if (R.size() > 3 && jsHypot2(R[0].x - R.back().x, R[0].z - R.back().z) < 0.3) R.pop_back();
  const double th0 = ((GAP_FRONT + 180) * M_PI) / 180;
  auto wallAngle = [&](const Ring& r) -> double {
    double sx = 0, sy = 0;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot2(b.x - a.x, b.z - a.z), q = jsAtan2(b.z - a.z, b.x - a.x) * 4;
      sx += jsCos(q) * l; sy += jsSin(q) * l;
    }
    return jsAtan2(sy, sx) / 4;
  };
  double th = th0;
  if (R.size() >= 3) {
    const double d = wallAngle(R) - wallAngle(GAP_RING());
    double bestD = INFINITY;
    for (int k = -4; k <= 4; k++) {
      const double cand = d + (k * M_PI) / 2;
      const double off = std::abs(jsAtan2(jsSin(cand - th0), jsCos(cand - th0)));
      if (off < bestD) { bestD = off; th = cand; }
    }
  }
  const double c0 = jsCos(th), s0 = jsSin(th);
  Ring T;
  for (const P2& p : GAP_RING()) T.push_back({p.x * c0 - p.z * s0, p.x * s0 + p.z * c0});
  auto mid = [](const Ring& r) -> P2 {
    double xa = -INFINITY, xi = INFINITY, za = -INFINITY, zi = INFINITY;
    for (const P2& p : r) { xa = std::max(xa, p.x); xi = std::min(xi, p.x); za = std::max(za, p.z); zi = std::min(zi, p.z); }
    return {(xa + xi) / 2, (za + zi) / 2};
  };
  const P2 mT = mid(T), mR = R.size() >= 3 ? mid(R) : P2{0, 0};
  const GapPlace fallback{c0, s0, mR.x - mT.x, mR.z - mT.z, -1};
  const int n = (int)GAP_RING().size();
  if ((int)R.size() != n) return fallback;
  double cbx = 0, cbz = 0, cax = 0, caz = 0;
  for (const P2& p : R) { cbx += p.x; cbz += p.z; }
  for (const P2& p : GAP_RING()) { cax += p.x; caz += p.z; }
  const P2 cb{cbx / n, cbz / n}, ca{cax / n, caz / n};
  bool have = false; GapPlace best{0, 0, 0, 0, 0};
  for (int rev = 0; rev < 2; rev++) {
    Ring Q = GAP_RING();
    if (rev) std::reverse(Q.begin(), Q.end());
    for (int o = 0; o < n; o++) {
      double sn = 0, cs = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double ax = a.x - ca.x, az = a.z - ca.z, bx = R[i].x - cb.x, bz = R[i].z - cb.z;
        cs += ax * bx + az * bz;
        sn += ax * bz - az * bx;
      }
      const double th2 = jsAtan2(sn, cs), c = jsCos(th2), s = jsSin(th2);
      double e = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double e1 = (a.x - ca.x) * c - (a.z - ca.z) * s + cb.x - R[i].x, e2 = (a.x - ca.x) * s + (a.z - ca.z) * c + cb.z - R[i].z;
        e += e1 * e1 + e2 * e2;
      }
      const double res = std::sqrt(e / n);
      if (!have || res < best.res) { have = true; best = {c, s, cb.x - (ca.x * c - ca.z * s), cb.z - (ca.x * s + ca.z * c), res}; }
    }
  }
  return (have && best.res <= 1.5) ? best : fallback;
}

inline const Rgb GAP_BRICK{0.31, 0.17, 0.12}, GAP_STONE{0.86, 0.84, 0.78}, GAP_STONE_DK{0.76, 0.74, 0.68}, GAP_GLASS{0.22, 0.27, 0.31}, GAP_MULL{0.09, 0.1, 0.11}, GAP_RAIL{0.72, 0.82, 0.83}, GAP_ROOF{0.6, 0.59, 0.56}, GAP_HEDGE{0.26, 0.4, 0.2};

// notable.ts:7775
inline void gapHQ_2_Folsom(MeshBuilder& out, const Fit& fit) {
  MeshBuilder m;
  const double BK = surfaceTag("brick"), AS = surfaceTag("ashlar"), GLs = surfaceTag("glass");
  struct E { P2 a; double l, tx, tz, nx, nz; };
  auto edges = [](const Ring& r) {
    std::vector<E> res;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
      res.push_back({a, l, (b.x - a.x) / l, (b.z - a.z) / l, (b.z - a.z) / l, -(b.x - a.x) / l});
    }
    return res;
  };
  auto F = [&](const E& e, double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * pr, y, e.a.z + e.tz * u + e.nz * pr}; };
    m.quad({{P(u0, ya), P(u1, ya), P(u1, yb), P(u0, yb)}}, V3{e.nx, 0, e.nz}, UVN, c, tag);
  };
  auto B = [&](const E& e, double u0, double u1, double pr0, double pr1, double y0, double y1, const Rgb& c, double tag, bool top = true) {
    auto P = [&](double u, double y, double pr) -> V3 { return {e.a.x + e.tx * u + e.nx * pr, y, e.a.z + e.tz * u + e.nz * pr}; };
    m.quad({{P(u0, y0, pr1), P(u1, y0, pr1), P(u1, y1, pr1), P(u0, y1, pr1)}}, V3{e.nx, 0, e.nz}, UVN, c, tag);
    m.quad({{P(u1, y0, pr1), P(u1, y0, pr0), P(u1, y1, pr0), P(u1, y1, pr1)}}, V3{e.tx, 0, e.tz}, UVN, c, tag);
    m.quad({{P(u0, y0, pr0), P(u0, y0, pr1), P(u0, y1, pr1), P(u0, y1, pr0)}}, V3{-e.tx, 0, -e.tz}, UVN, c, tag);
    if (top) m.quad({{P(u0, y1, pr1), P(u1, y1, pr1), P(u1, y1, pr0), P(u0, y1, pr0)}}, V3{0, 1, 0}, UVN, c, tag);
  };
  // skipEdge: the edge index left with a hole [h0, h1] (the pavilion's), -1 for none
  auto brickGrid = [&](const Ring& r, double y0, double y1, int floors, int skipEdge = -1, double h0 = 0, double h1 = 0) {
    const double fh = (y1 - y0) / floors;
    const std::vector<E> es = edges(r);
    for (size_t i = 0; i < es.size(); i++) {
      const E& e = es[i];
      F(e, 0, e.l, y0, y1, 0, GAP_BRICK, BK);
      if (e.l < 2.5) continue;
      const bool hole = (int)i == skipEdge;
      F(e, 0, jsMin(0.9, e.l / 4), y0, y1, 0.08, GAP_STONE, AS);
      F(e, jsMax(e.l - 0.9, e.l * 0.75), e.l, y0, y1, 0.08, GAP_STONE, AS);
      const double n = jsMax(1, jsRound((e.l - 1.8) / 3.6)), bw = (e.l - 1.8) / n;
      for (int f = 0; f < floors; f++) {
        const double y = y0 + fh * f;
        F(e, 0, e.l, y + 1.0, y + 1.4, 0.06, GAP_STONE, AS);
        for (int k = 0; k < (int)n; k++) {
          const double u0 = 0.9 + bw * k;
          if (hole && u0 + bw > h0 && u0 < h1) continue;
          F(e, u0 + 0.6, u0 + bw - 0.6, y + 1.4, y + fh - 0.35, 0.03, GAP_GLASS, GLs);
          if (k > 0) F(e, u0 - 0.45, u0 + 0.45, y + 0.5, y + 1.0, 0.07, GAP_STONE, AS);
        }
      }
      for (int k = 0; k < (int)n; k++) {
        const double uc = 0.9 + bw * (k + 0.5);
        if (hole && uc > h0 - bw / 2 && uc < h1 + bw / 2) continue;
        F(e, uc - 0.06, uc + 0.06, y0 + 1.4, y1 - 0.35, 0.05, GAP_MULL, GLs);
      }
    }
  };
  auto cornice = [&](const Ring& r, double y, bool rail) {
    const Ring o = ecInset(r, -0.45);
    walls(m, o, y - 1.0, y, GAP_STONE, AS);
    ecSoffit(m, o, r, y - 1.0, GAP_STONE_DK, AS);
    capPolygonWithHoles(m, {o}, y, GAP_ROOF, AS);
    if (!rail) return;
    const Ring g = ecInset(r, 0.4);
    walls(m, g, y, y + 1.1, GAP_RAIL, GLs);
    Ring gr = g; std::reverse(gr.begin(), gr.end());
    walls(m, gr, y, y + 1.1, GAP_RAIL, GLs);
  };
  auto planters = [&](const Ring& r, double y, int every) {
    const Ring g = ecInset(r, 1.2);
    for (int i = 0; i < (int)g.size(); i++) {
      const P2 a = g[i], b = g[(i + 1) % g.size()];
      const double L = jsHypot2(b.x - a.x, b.z - a.z);
      if (L < 8 || i % every) continue;
      ecOnEdge(m, g, i, 0.5, 0, L * 0.6, 1.1, y, y + 1.2, GAP_HEDGE, 0);
    }
  };

  const double YG = 9.0, YB = 27.6;
  const double PAV_u0 = 3.5, PAV_u1 = 21.5, PAV_top = 33.0;
  const std::vector<E> baseE = edges(GAP_RING());
  for (size_t i = 0; i < baseE.size(); i++) {
    const E& e = baseE[i];
    F(e, 0, e.l, -1.5, YG, 0, GAP_STONE, AS);
    if (e.l < 2.5) continue;
    const double n = jsMax(1, jsRound(e.l / 7)), bw = e.l / n;
    for (int k = 0; k < (int)n; k++) {
      const double u0 = bw * k;
      if ((int)i == GAP_FRONT_EDGE && u0 + bw > PAV_u0 && u0 < PAV_u1) continue;
      F(e, u0 + 0.8, u0 + bw - 0.8, 0.3, 4.7, 0.03, GAP_GLASS, GLs);
      F(e, u0 + 0.8, u0 + bw - 0.8, 6.1, 8.2, 0.03, GAP_GLASS, GLs);
      F(e, u0 + 0.8, u0 + bw - 0.8, 4.7, 4.85, 0.06, GAP_MULL, GLs);
    }
    F(e, 0, e.l, 4.95, 5.95, 0.1, GAP_STONE_DK, AS);
    F(e, 0, e.l, YG - 0.6, YG, 0.12, GAP_STONE, AS);
  }
  brickGrid(GAP_RING(), YG, YB, 4, GAP_FRONT_EDGE, PAV_u0, PAV_u1);
  cornice(GAP_RING(), YB + 1.0, true);
  planters(GAP_RING(), YB + 1.0, 1);

  {
    const E& e = baseE[GAP_FRONT_EDGE];
    const double u0 = PAV_u0, u1 = PAV_u1, top = PAV_top;
    B(e, u0, u1, -12, 0.5, YG - 0.6, top, GAP_STONE, AS, false);
    {
      Ring pr;
      for (const std::array<double, 2>& tp : {std::array<double, 2>{0, -12}, {0, 0.5}, {1, 0.5}, {1, -12}}) {
        const double u = tp[0] != 0 ? u1 : u0;
        pr.push_back({e.a.x + e.tx * u + e.nx * tp[1], e.a.z + e.tz * u + e.nz * tp[1]});
      }
      capPolygonWithHoles(m, {pr}, top - 0.3, GAP_ROOF, AS);
    }
    B(e, u0 - 0.4, u1 + 0.4, -12.4, 0.9, top - 1.1, top - 0.3, GAP_STONE, AS);
    F(e, u0, u1, -1.5, YG - 0.6, 0.5, GAP_STONE, AS);
    const int nb = 5; const double w = (u1 - u0 - 6) / nb;
    for (int k = 0; k < nb; k++) {
      const double a = u0 + 3 + w * k;
      F(e, a + 0.45, a + w - 0.45, 0.3, top - 5.5, 0.53, GAP_GLASS, GLs);
      F(e, a + w / 2 - 0.06, a + w / 2 + 0.06, 0.3, top - 5.5, 0.56, GAP_MULL, GLs);
      for (double y = 4.9; y < top - 6; y += 4.6) F(e, a + 0.45, a + w - 0.45, y, y + 0.25, 0.56, GAP_MULL, GLs);
    }
    F(e, u0 + 3, u1 - 3, top - 5.5, top - 4.9, 0.6, GAP_STONE_DK, AS);
  }

  const double YM1 = 44.0, YM2 = 72.0;
  brickGrid(GAP_DIAMOND(), YB + 1.0, YM1, 4);
  cornice(GAP_DIAMOND(), YM1 + 0.6, true);
  planters(GAP_DIAMOND(), YM1 + 0.6, 3);
  {
    const P2 W = GAP_DIAMOND()[0], S = GAP_DIAMOND()[1], Ea = GAP_DIAMOND()[2], N = GAP_DIAMOND()[11];
    using Ln = std::array<P2, 2>;
    auto sh = [](const P2& p, const P2& q, double d) -> Ln {
      const double l = jsHypot2(q.x - p.x, q.z - p.z), ix = -(q.z - p.z) / l * d, iz = (q.x - p.x) / l * d;
      return {P2{p.x + ix, p.z + iz}, P2{q.x + ix, q.z + iz}};
    };
    auto meet = [](const Ln& a, const Ln& b) -> P2 {
      const P2 p = a[0], q = a[1], r = b[0], s = b[1];
      const double d = (q.x - p.x) * (s.z - r.z) - (q.z - p.z) * (s.x - r.x);
      const double t = ((r.x - p.x) * (s.z - r.z) - (r.z - p.z) * (s.x - r.x)) / d;
      return {p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t};
    };
    const Ln lSW = sh(W, S, 5.5), lSE = sh(S, Ea, 5.5), lNE{Ea, N}, lNW{N, W};
    const Ring up{meet(lNW, lSW), meet(lSW, lSE), meet(lSE, lNE), N};
    brickGrid(up, YM1 + 0.6, YM2, 7);
    cornice(up, YM2 + 0.8, false);
  }
  (void)YM2;

  auto stoneStage = [&](const Ring& r, double y0, double y1, int floors, int perFace, bool tall) {
    const double fh = (y1 - y0) / floors;
    for (const E& e : edges(r)) {
      F(e, 0, e.l, y0, y1, 0, GAP_STONE, AS);
      B(e, -0.3, 1.5, -0.3, 0.35, y0, y1, GAP_STONE, AS, false);
      B(e, e.l - 1.5, e.l + 0.3, -0.3, 0.35, y0, y1, GAP_STONE, AS, false);
      const double span = e.l - 3.4, w = span / perFace;
      for (int k = 0; k < perFace; k++) {
        const double a = 1.7 + w * k;
        if (tall) {
          F(e, a + 0.35, a + w - 0.35, y0 + 0.8, y1 - 1.0, 0.03, GAP_GLASS, GLs);
          F(e, a + w / 2 - 0.07, a + w / 2 + 0.07, y0 + 0.8, y1 - 1.0, 0.05, GAP_MULL, GLs);
          F(e, a + 0.35, a + w - 0.35, (y0 + y1) / 2 - 0.12, (y0 + y1) / 2 + 0.12, 0.05, GAP_MULL, GLs);
          F(e, a - 0.15, a + 0.35, y0, y1, 0.12, GAP_STONE_DK, AS);
        } else {
          for (int f = 0; f < floors; f++) {
            const double y = y0 + fh * f;
            F(e, a + 0.55, a + w - 0.55, y + 0.9, y + fh - 0.5, 0.03, GAP_GLASS, GLs);
          }
          F(e, a + w / 2 - 0.06, a + w / 2 + 0.06, y0 + 0.9, y1 - 0.5, 0.05, GAP_MULL, GLs);
        }
      }
      for (int f = 1; f < floors; f += 3) F(e, 1.5, e.l - 1.5, y0 + fh * f - 0.15, y0 + fh * f + 0.25, 0.1, GAP_STONE, AS);
    }
  };
  const double YT1 = 64.0, YT2 = 76.0, YT3 = 84.0, YT4 = 88.0;
  stoneStage(GAP_TOWER(), YB + 1.0, YT1, 9, 3, false);
  cornice(GAP_TOWER(), YT1 + 0.5, true);
  const Ring t2 = ecInset(GAP_TOWER(), 1.2);
  stoneStage(t2, YT1 + 0.5, YT2, 3, 3, false);
  cornice(t2, YT2 + 0.5, true);
  stoneStage(GAP_CROWN(), YT2 + 0.5, YT3, 1, 2, true);
  cornice(GAP_CROWN(), YT3 + 0.5, false);
  const Ring t4 = ecInset(GAP_CROWN(), 1.8);
  stoneStage(t4, YT3 + 0.5, YT4 - 0.6, 1, 1, true);
  cornice(t4, YT4, false);

  const GapPlace t = gapPlace(fit.ring);
  copyPlaced(out, m, t.c, t.s, t.tx, t.tz);
}

// notable.ts:478 the Ritz-Carlton plan in the evidence frame
inline const Ring& RZ_OUT() { static const Ring r{{-46.6, 1.1}, {-44.7, -10.1}, {-42.4, -9.7}, {-38.4, -9.1}, {-37.7, -13.2}, {-35.3, -12.8}, {-30.4, -42.7},
  {-2.6, -38.2}, {-2.0, -41.3}, {42.2, -34.1}, {40.9, -26.2}, {40.3, -23.1}, {39.1, -15.5}, {38.0, -8.9}, {43.6, -8.0}, {40.8, 9.2},
  {34.6, 8.1}, {31.0, 29.8}, {38.6, 30.9}, {41.2, 31.3}, {41.8, 31.4}, {38.6, 49.9}, {25.6, 47.7}, {-44.1, 36.4}, {-39.2, 6.3},
  {-41.3, 5.9}, {-40.6, 2.1}, {-44.3, 1.5}}; return r; }
inline const Ring& RZ_HOLE() { static const Ring r{{-17.4, 18.5}, {28.0, 25.1}, {33.2, -10.5}, {-10.4, -16.9}, {-11.2, -11.1}, {-6.6, -10.4}, {-9.9, 11.8},
  {-16.3, 10.9}}; return r; }

struct RzT { double c, s, tx, tz, res; };
// notable.ts:501
inline std::optional<RzT> edgeFit(const Ring& OUT, const std::optional<Ring>& ring) {
  if (!ring) return std::nullopt;
  Ring R = *ring;
  if (R.size() == OUT.size() + 1 && jsHypot2(R[0].x - R.back().x, R[0].z - R.back().z) < 0.3) R.pop_back();
  const int n = (int)OUT.size();
  auto loose = [&]() -> std::optional<RzT> {
    if (R.size() < 4) return std::nullopt;
    const P2 ca = emanuElCentroid(OUT), cb = emanuElCentroid(R);
    struct Ed { double L, a; };
    auto edges = [](const Ring& r) { std::vector<Ed> res; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; res.push_back({jsHypot2(q.x - p.x, q.z - p.z), jsAtan2(q.z - p.z, q.x - p.x)}); } return res; };
    std::vector<Ed> ea, eb;
    for (const Ed& e : edges(OUT)) if (e.L > 15) ea.push_back(e);
    for (const Ed& e : edges(R)) if (e.L > 15) eb.push_back(e);
    bool have = false; RzT best{0, 0, 0, 0, 0};
    for (const Ed& a : ea) for (const Ed& b : eb) {
      if (std::abs(a.L - b.L) > 0.2 * a.L) continue;
      const double th = b.a - a.a, c = jsCos(th), s = jsSin(th);
      const double tx = cb.x - (ca.x * c - ca.z * s), tz = cb.z - (ca.x * s + ca.z * c);
      Ring Tp;
      for (const P2& p : OUT) Tp.push_back({p.x * c - p.z * s + tx, p.x * s + p.z * c + tz});
      double e = 0;
      for (const P2& v : R) {
        double d = INFINITY;
        for (size_t i = 0; i < Tp.size(); i++) {
          const P2 p = Tp[i], q = Tp[(i + 1) % Tp.size()];
          const double dx = q.x - p.x, dz = q.z - p.z;
          const double u = jsMax(0, jsMin(1, ((v.x - p.x) * dx + (v.z - p.z) * dz) / jsOr1(dx * dx + dz * dz)));
          d = jsMin(d, jsHypot2(v.x - p.x - dx * u, v.z - p.z - dz * u));
        }
        e += d * d;
      }
      const double res = std::sqrt(e / R.size());
      if (!have || res < best.res) { have = true; best = {c, s, tx, tz, res}; }
    }
    if (have && best.res <= 2) return best;
    return std::nullopt;
  };
  if ((int)R.size() != n) return loose();
  double cbx = 0, cbz = 0, cax = 0, caz = 0;
  for (const P2& p : R) { cbx += p.x; cbz += p.z; }
  for (const P2& p : OUT) { cax += p.x; caz += p.z; }
  const P2 cb{cbx / n, cbz / n}, ca{cax / n, caz / n};
  bool have = false; RzT best{0, 0, 0, 0, 0};
  for (int rev = 0; rev < 2; rev++) {
    Ring Q = OUT;
    if (rev) std::reverse(Q.begin(), Q.end());
    for (int o = 0; o < n; o++) {
      double sn = 0, cs = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double ax = a.x - ca.x, az = a.z - ca.z, bx = R[i].x - cb.x, bz = R[i].z - cb.z;
        cs += ax * bx + az * bz;
        sn += ax * bz - az * bx;
      }
      const double th = jsAtan2(sn, cs), c = jsCos(th), s = jsSin(th);
      double e = 0;
      for (int i = 0; i < n; i++) {
        const P2 a = Q[(i + o) % n];
        const double x = (a.x - ca.x) * c - (a.z - ca.z) * s + cb.x;
        const double z = (a.x - ca.x) * s + (a.z - ca.z) * c + cb.z;
        const double d1 = x - R[i].x, d2 = z - R[i].z;
        e += d1 * d1 + d2 * d2;
      }
      const double res = std::sqrt(e / n);
      if (!have || res < best.res) { have = true; best = {c, s, cb.x - (ca.x * c - ca.z * s), cb.z - (ca.x * s + ca.z * c), res}; }
    }
  }
  if (have && best.res <= 2) return best;
  return loose();
}

inline std::optional<RzT> rzFit(const std::optional<Ring>& ring) { return edgeFit(RZ_OUT(), ring); }

inline const Rgb RZ_WALL{0.985, 0.975, 0.945}, RZ_TRIM{0.96, 0.95, 0.92}, RZ_LINE{0.88, 0.87, 0.84}, RZ_GLASS{0.13, 0.15, 0.19}, RZ_DARK{0.07, 0.07, 0.08}, RZ_ROOF{0.5, 0.5, 0.52}, RZ_GREEN{0.42, 0.6, 0.5};

// notable.ts:600
inline void ritzCarlton_600_Stockton(MeshBuilder& out, const Fit& fit) {
  const double RZ_CN = surfaceTag("concrete"), RZ_TC = surfaceTag("stucco"), GL = surfaceTag("glass");
  MeshBuilder m;
  const std::optional<RzT> place = rzFit(fit.ring);
  const Ring& RO = RZ_OUT();
  auto gAt = [&](double x, double z) -> double {
    if (!fit.groundAt) return fit.grade ? *fit.grade : 0;
    const P2 p = place ? P2{x * place->c - z * place->s + place->tx, x * place->s + z * place->c + place->tz} : P2{x, z};
    return jsMax(0, fit.groundAt(p.x, p.z));
  };
  const double FLOOR0 = 5.5, STOREY = 3.3, ROWS = 7, CORN = 28.9, TOP = 30.5;

  const P2 F1 = RO[1], F2 = RO[0];
  const double fl = jsHypot2(F2.x - F1.x, F2.z - F1.z);
  const P2 T{(F2.x - F1.x) / fl, (F2.z - F1.z) / fl};
  const P2 N{-T.z, T.x};
  const P2 M{(F1.x + F2.x) / 2, (F1.z + F2.z) / 2};
  auto locV = [&](const P2& p) -> double { return (p.x - M.x) * N.x + (p.z - M.z) * N.z; };
  const double HW = fl / 2;
  const double D = -(locV(RO[3]) + locV(RO[26])) / 2;
  auto W3 = [&](double u, double v, double y) -> V3 { return {M.x + T.x * u + N.x * v, y, M.z + T.z * u + N.z * v}; };
  const double head = jsAtan2(N.x, N.z);
  auto lbox = [&](double u, double v, double y, double hu, double hv, double hy, const Rgb& c, double tag) {
    const V3 p = W3(u, v, y);
    boxAlong(m, p[0], p[1], p[2], hu, hy, hv, head, c, tag);
  };
  auto lface = [&](double u0, double u1, double v, double y0, double y1, const Rgb& c, double tag) {
    m.quad({{W3(u0, v, y0), W3(u1, v, y0), W3(u1, v, y1), W3(u0, v, y1)}}, V3{N.x, 0, N.z}, UVN, c, tag);
  };

  const double gP = jsMin(3.5, gAt(M.x, M.z));
  const double TER = gP + 7.0;
  const double COL0 = TER + 0.2, COL1 = TER + 13.4;
  const double ENT = COL1 + 3.6;
  const double APEX = ENT + 4.2;

  struct Wo { bool windows, lines, west, portico; };
  auto wallRun = [&](const P2& a, const P2& b, double top, const Wo& o) {
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    if (L < 0.2) return;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      m.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    panel(0, L, 0, top, 0, RZ_WALL, RZ_TC);
    const double cut = o.portico ? top : TOP;
    for (double y = 1.1; y < jsMin(FLOOR0, cut); y += 1.1) panel(0, L, y, y + 0.07, 0.02, RZ_LINE, RZ_TC);
    if (o.lines) for (double y = FLOOR0 + 1.1; y < CORN - 1; y += 1.65) panel(0, L, y, y + 0.07, 0.02, RZ_LINE, RZ_TC);
    if (!o.windows) return;
    const P2 mid{a.x + tx * L / 2, a.z + tz * L / 2};
    const double gE = jsMin(3.0, gAt(mid.x, mid.z));
    const double k0 = std::floor((L - 1.2) / 3.3);
    for (int i = 0; i < k0; i++) {
      const double u = 0.6 + ((L - 1.2) * (i + 0.5)) / k0;
      const double y0 = gE + 0.9, y1 = jsMin(gE + 4.6, FLOOR0 - 0.5);
      if (y1 - y0 > 1.4) panel(u - 0.75, u + 0.75, y0, y1, 0.05, RZ_GLASS, GL);
      if (o.west && i % 2 == 0 && y1 - y0 > 1.4) {
        boxAlong(m, a.x + tx * u + nx * 0.5, y1 + 0.35, a.z + tz * u + nz * 0.5, 0.95, 0.09, 0.55, jsAtan2(nx, nz), RZ_DARK, RZ_TC);
      }
    }
    const double k = std::floor((L - 1.2) / 2.5);
    for (int i = 0; i < k; i++) {
      const double u = 0.6 + ((L - 1.2) * (i + 0.5)) / k;
      for (int r = 0; r < ROWS; r++) {
        const double y0 = FLOOR0 + r * STOREY + 0.75;
        if (y0 + 2.1 > CORN) continue;
        panel(u - 0.55, u + 0.55, y0, y0 + 2.1, 0.05, RZ_GLASS, GL);
        panel(u - 0.7, u + 0.7, y0 - 0.12, y0, 0.1, RZ_TRIM, RZ_TC);
      }
    }
    if (o.west && k >= 1) {
      for (int i = 0; i <= k; i += 2) {
        const double u = 0.6 + ((L - 1.2) * i) / k;
        if (u < 0.5 || u > L - 0.5) continue;
        const double hh = jsAtan2(nx, nz), px = a.x + tx * u + nx * 0.25, pz = a.z + tz * u + nz * 0.25;
        boxAlong(m, px, (FLOOR0 + 20.2) / 2, pz, 0.55, (20.2 - FLOOR0) / 2, 0.25, hh, RZ_WALL, RZ_TC);
        boxAlong(m, px + nx * 0.1, 20.55, pz + nz * 0.1, 0.8, 0.35, 0.35, hh, RZ_TRIM, RZ_TC);
        boxAlong(m, px + nx * 0.05, FLOOR0 + 0.3, pz + nz * 0.05, 0.7, 0.3, 0.3, hh, RZ_TRIM, RZ_TC);
      }
      boxAlong(m, a.x + tx * L / 2 + nx * 0.3, 21.2, a.z + tz * L / 2 + nz * 0.3, L / 2, 0.6, 0.45, jsAtan2(nx, nz), RZ_TRIM, RZ_TC);
    }
  };
  auto cornice = [&](const P2& a, const P2& b) {
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    if (L < 0.2) return;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = jsAtan2(nx, nz);
    const double cx = a.x + tx * L / 2, cz = a.z + tz * L / 2;
    boxAlong(m, cx + nx * 0.5, CORN + 0.8, cz + nz * 0.5, L / 2 + 0.3, 0.8, 0.55, h, RZ_TRIM, RZ_TC);
    boxAlong(m, cx + nx * 0.05, CORN - 0.35, cz + nz * 0.05, L / 2, 0.35, 0.1, h, RZ_LINE, RZ_TC);
    boxAlong(m, cx + nx * 0.25, TOP + 0.5, cz + nz * 0.25, L / 2 + 0.2, 0.5, 0.2, h, RZ_WALL, RZ_TC);
  };
  const Ring& ring = RO;
  for (int i = 0; i < (int)ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    const double nx = (b.z - a.z) / L;
    if (i == 26 || i == 27 || i == 0 || i == 1 || i == 2) {
      wallRun(a, b, TER, {false, false, false, true});
      continue;
    }
    wallRun(a, b, TOP, {true, true, nx < -0.6, false});
    cornice(a, b);
  }
  const Ring& HOLE = RZ_HOLE();
  for (int i = 0; i < (int)HOLE.size(); i++) {
    const P2 a = HOLE[i], b = HOLE[(i + 1) % HOLE.size()];
    wallRun(a, b, TOP, {true, true, false, false});
    cornice(a, b);
  }
  Ring roofRing;
  for (int i = 0; i < (int)ring.size(); i++) if (!(i == 0 || i == 1 || i == 2 || i == 27)) roofRing.push_back(ring[i]);
  capPolygonWithHoles(m, {roofRing, HOLE}, TOP, RZ_ROOF, RZ_CN);
  { Ring ter; for (int i : {26, 27, 0, 1, 2, 3}) ter.push_back(ring[i]); capPolygonWithHoles(m, {ter}, TER, RZ_TRIM, RZ_TC); }

  lface(-2.4, 2.4, 0.05, gP, gP + 4.8, RZ_DARK, GL);
  lface(-2.9, 2.9, 0.04, gP + 4.8, gP + 5.2, RZ_TRIM, RZ_TC);
  for (int s : {-1, 1}) lbox(s * 3.9, 0.45, gP + 0.7, 0.55, 0.45, 0.7, RZ_TRIM, RZ_TC);
  lbox(0, -D / 2 + 0.1, TER - 0.2, HW + 0.25, D / 2 + 0.35, 0.2, RZ_TRIM, RZ_TC);
  auto bal = [&](double u0, double v0, double u1, double v1) {
    const double L = jsHypot2(u1 - u0, v1 - v0);
    const double du = (u1 - u0) / L, dv = (v1 - v0) / L;
    const V3 c = W3((u0 + u1) / 2, (v0 + v1) / 2, TER + 0.55);
    const double fu = dv, fv = -du;
    const double fx = T.x * fu + N.x * fv, fz = T.z * fu + N.z * fv;
    boxAlong(m, c[0], c[1], c[2], L / 2, 0.55, 0.14, jsAtan2(fx, fz), RZ_TRIM, RZ_TC);
    boxAlong(m, c[0], TER + 1.15, c[2], L / 2 + 0.08, 0.1, 0.22, jsAtan2(fx, fz), RZ_WALL, RZ_TC);
    const double k = jsMax(2, jsRound(L / 0.9));
    for (int i = 0; i < k; i++) {
      const double w = (i + 0.5) / k;
      const double uu = u0 + (u1 - u0) * w, vv = v0 + (v1 - v0) * w;
      for (int sg : {1, -1}) {
        const V3 p0 = W3(uu - du * 0.28 + fu * sg * 0.15, vv - dv * 0.28 + fv * sg * 0.15, 0);
        const V3 p1 = W3(uu + du * 0.28 + fu * sg * 0.15, vv + dv * 0.28 + fv * sg * 0.15, 0);
        m.quad({{V3{p0[0], TER + 0.3, p0[2]}, V3{p1[0], TER + 0.3, p1[2]}, V3{p1[0], TER + 0.8, p1[2]}, V3{p0[0], TER + 0.8, p0[2]}}},
          V3{fx * sg, 0, fz * sg}, UVN, RZ_LINE, RZ_TC);
      }
    }
  };
  bal(-HW + 0.1, -0.35, HW - 0.1, -0.35);
  bal(-HW + 0.35, -0.35, -HW + 0.35, -D + 0.3);
  bal(HW - 0.35, -D + 0.3, HW - 0.35, -0.35);
  lface(-HW, HW, -D + 0.02, TER, TOP, RZ_WALL, RZ_TC);
  for (double u : {-4.1, -1.4, 1.4, 4.1}) {
    lface(u - 0.85, u + 0.85, -D + 0.07, TER + 1.4, TER + 6.4, RZ_GLASS, GL);
    lface(u - 0.85, u + 0.85, -D + 0.07, TER + 7.2, TER + 12.4, RZ_GLASS, GL);
    lface(u - 1.0, u + 1.0, -D + 0.05, TER + 6.4, TER + 6.8, RZ_TRIM, RZ_TC);
  }
  for (double u : {-5.4, -2.75, 0.0, 2.75, 5.4}) lbox(u, -D + 0.3, (TER + COL1) / 2, 0.3, 0.3, (COL1 - TER) / 2, RZ_TRIM, RZ_TC);
  auto colAt = [&](double u, double v) {
    const V3 p = W3(u, v, 0);
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tag = RZ_TC; co.heading = head; co.flutes = true; co.trim = RZ_TRIM;
    classicalColumn(m, p[0], p[2], COL0, COL1, 1.0, RZ_WALL, co);
  };
  for (double u : {-4.7, -2.35, 0.0, 2.35, 4.7}) colAt(u, -1.3);
  for (int s : {-1, 1}) colAt(s * 4.7, -4.0);
  lbox(0, -D / 2 - 0.3, COL1 + 0.5, HW + 0.2, D / 2 - 0.1, 0.5, RZ_TRIM, RZ_TC);
  lbox(0, -D / 2 - 0.3, COL1 + 1.5, HW + 0.2, D / 2 - 0.1, 0.5, RZ_WALL, RZ_TC);
  for (double u : {-3.4, 3.4}) lbox(u, 0.0, COL1 + 1.5, 0.4, 0.07, 0.4, RZ_GREEN, GL);
  for (double u : {-4.8, -2.0, 0.0, 2.0, 4.8}) lbox(u, 0.0, COL1 + 1.5, 0.3, 0.06, 0.4, RZ_LINE, RZ_TC);
  lbox(0, -D / 2 + 0.1, COL1 + 2.6, HW + 0.7, D / 2 + 0.4, 0.4, RZ_TRIM, RZ_TC);
  const double hb = HW + 0.7;
  const double slope = (APEX - ENT) / hb;
  for (int s : {-1, 1}) {
    m.quad({{W3(s * hb, 0.45, ENT), W3(0, 0.45, APEX), W3(0, -D, APEX), W3(s * hb, -D, ENT)}}, V3{T.x * s * slope, 1, T.z * s * slope}, UVN, RZ_ROOF, RZ_CN);
    m.quad({{W3(s * hb, 0.5, ENT), W3(0, 0.5, APEX), W3(0, 0.5, APEX - 0.6), W3(s * (hb - 0.5), 0.5, ENT)}}, V3{N.x, 0, N.z}, UVN, RZ_TRIM, RZ_TC);
  }
  m.quad({{W3(-(hb - 0.7), 0.0, ENT), W3(hb - 0.7, 0.0, ENT), W3(0, 0.0, APEX - 0.75), W3(0, 0.0, APEX - 0.75)}}, V3{N.x, 0, N.z}, UVN, Rgb{0.8, 0.78, 0.73}, RZ_TC);
  for (const std::array<double, 4>& f : {std::array<double, 4>{-3.4, 0.45, 1.0, 0.28}, {-1.8, 0.7, 0.45, 0.5}, {0, 0.9, 0.5, 0.65}, {1.6, 0.7, 0.45, 0.5}, {3.2, 0.5, 0.9, 0.3}})
    lbox(f[0], 0.12, ENT + f[1], f[2], 0.12, f[3], RZ_WALL, RZ_TC);
  lbox(0, 0.1, APEX + 0.3, 0.5, 0.2, 0.3, RZ_TRIM, RZ_TC);
  lbox(0, -D / 2 - 0.3, ENT - 0.05, HW + 0.3, D / 2, 0.05, RZ_TRIM, RZ_TC);

  if (place) copyPlaced(out, m, place->c, place->s, place->tx, place->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:960 Malloch plan (design frame)
inline const Ring& MB_PLAN() { static const Ring r{{-15.7, 9.2}, {-15.7, -12.8}, {10.8, -12.8}, {10.8, -7.4}, {10.8, -5.6}, {1.0, -5.5}, {1.0, -1.5}, {2.7, -1.5},
  {2.7, -1.4}, {2.7, 9.2}, {2.7, 10.4}, {-6.9, 10.5}, {-6.9, 9.2}}; return r; }
inline const Ring& MB_D() { static const Ring r{{-15.7, 9.2}, {-15.7, -12.8}, {10.8, -12.8}, {10.8, -5.5}, {1.0, -5.5}, {1.0, -1.5}, {2.7, -1.5}, {2.7, 10.4},
  {-6.9, 10.4}, {-6.9, 9.2}}; return r; }
inline const std::vector<double>& MB_RAD() { static const std::vector<double> r{2.2, 0.7, 2.2, 1.6, 0, 0, 0, 2.0, 0, 0}; return r; }
inline bool mbTall(double x, double z) { return z < -5.49 ? x < 1.01 : x < -3.19; }
inline const Rgb MB_WALL{0.945, 0.94, 0.918}, MB_WALL2{0.8, 0.8, 0.78}, MB_FOUND{0.56, 0.55, 0.53}, MB_FRAME{0.86, 0.86, 0.84}, MB_GLASS{0.4, 0.45, 0.51}, MB_BLOCK{0.7, 0.8, 0.82},
  MB_SILVER{0.7, 0.72, 0.74}, MB_MURAL{0.76, 0.775, 0.79}, MB_MURAL_D{0.6, 0.62, 0.65}, MB_MURAL_L{0.9, 0.915, 0.93}, MB_BLUE{0.72, 0.82, 0.93}, MB_RAIL{0.92, 0.92, 0.9},
  MB_ROOF{0.76, 0.76, 0.74}, MB_DARK{0.1, 0.1, 0.11};

// notable.ts:1002
inline std::optional<RzT> planPlace(const Ring& PL, const std::optional<Ring>& ring) {
  if (!ring || ring->size() < 4) return std::nullopt;
  Ring R = *ring;
  const int n = (int)PL.size();
  if ((int)R.size() == n + 1 && jsHypot2(R[0].x - R[n].x, R[0].z - R[n].z) < 0.3) R.resize(n);
  bool have = false; RzT best{0, 0, 0, 0, 0};
  if ((int)R.size() == n) {
    double cbx = 0, cbz = 0, cax = 0, caz = 0;
    for (const P2& p : R) { cbx += p.x; cbz += p.z; }
    for (const P2& p : PL) { cax += p.x; caz += p.z; }
    const P2 cb{cbx / n, cbz / n}, ca{cax / n, caz / n};
    for (int rev = 0; rev < 2; rev++) {
      Ring Q = PL;
      if (rev) std::reverse(Q.begin(), Q.end());
      for (int o = 0; o < n; o++) {
        double sn = 0, cs = 0;
        for (int i = 0; i < n; i++) {
          const P2 a = Q[(i + o) % n];
          const double ax = a.x - ca.x, az = a.z - ca.z, bx = R[i].x - cb.x, bz = R[i].z - cb.z;
          cs += ax * bx + az * bz;
          sn += ax * bz - az * bx;
        }
        const double th = jsAtan2(sn, cs), c = jsCos(th), s = jsSin(th);
        double e = 0;
        for (int i = 0; i < n; i++) {
          const P2 a = Q[(i + o) % n];
          const double x = (a.x - ca.x) * c - (a.z - ca.z) * s + cb.x, z = (a.x - ca.x) * s + (a.z - ca.z) * c + cb.z;
          const double d1 = x - R[i].x, d2 = z - R[i].z;
          e += d1 * d1 + d2 * d2;
        }
        const double res = std::sqrt(e / n);
        if (!have || res < best.res) { have = true; best = {c, s, cb.x - (ca.x * c - ca.z * s), cb.z - (ca.x * s + ca.z * c), res}; }
      }
    }
    if (have && best.res <= 2.5) return best;
  }
  const P2 ca = emanuElCentroid(PL), cb = emanuElCentroid(R);
  struct Ed { double L, a; };
  auto edges = [](const Ring& r) { std::vector<Ed> res; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; res.push_back({jsHypot2(q.x - p.x, q.z - p.z), jsAtan2(q.z - p.z, q.x - p.x)}); } return res; };
  have = false;
  std::vector<Ed> ea, eb;
  for (const Ed& e : edges(PL)) if (e.L > 15) ea.push_back(e);
  for (const Ed& e : edges(R)) if (e.L > 15) eb.push_back(e);
  for (const Ed& a : ea) for (const Ed& b : eb) {
    if (std::abs(a.L - b.L) > 0.2 * a.L) continue;
    const double th = b.a - a.a, c = jsCos(th), s = jsSin(th);
    const double tx = cb.x - (ca.x * c - ca.z * s), tz = cb.z - (ca.x * s + ca.z * c);
    Ring T;
    for (const P2& p : PL) T.push_back({p.x * c - p.z * s + tx, p.x * s + p.z * c + tz});
    double e = 0;
    for (const P2& v : R) {
      double d = INFINITY;
      for (size_t i = 0; i < T.size(); i++) {
        const P2 p = T[i], q = T[(i + 1) % T.size()];
        const double dx = q.x - p.x, dz = q.z - p.z;
        const double u = jsMax(0, jsMin(1, ((v.x - p.x) * dx + (v.z - p.z) * dz) / jsOr1(dx * dx + dz * dz)));
        d = jsMin(d, jsHypot2(v.x - p.x - dx * u, v.z - p.z - dz * u));
      }
      e += d * d;
    }
    const double res = std::sqrt(e / R.size());
    if (!have || res < best.res) { have = true; best = {c, s, tx, tz, res}; }
  }
  if (have && best.res <= 2.5) return best;
  return std::nullopt;
}

inline std::optional<RzT> mbPlace(const std::optional<Ring>& ring) { return planPlace(MB_PLAN(), ring); }

struct MbPt { P2 p; int e; bool arc; };
// notable.ts:1066
inline std::vector<MbPt> mbRound(const Ring& pts, const std::vector<double>& rad, int N = 4) {
  const int n = (int)pts.size();
  std::vector<MbPt> res;
  for (int i = 0; i < n; i++) {
    const P2 v = pts[i], pv = pts[(i + n - 1) % n], nx = pts[(i + 1) % n];
    const double lin = jsHypot2(v.x - pv.x, v.z - pv.z), lout = jsHypot2(nx.x - v.x, nx.z - v.z);
    const double r = jsMin(jsMin(i < (int)rad.size() ? rad[i] : 0, lin / 2), lout / 2);
    if (r < 0.05) { res.push_back({v, i, false}); continue; }
    const P2 tin{(v.x - pv.x) / lin, (v.z - pv.z) / lin};
    const P2 nin{tin.z, -tin.x};
    const P2 c{v.x - tin.x * r - nin.x * r, v.z - tin.z * r - nin.z * r};
    const double a0 = jsAtan2(nin.z, nin.x);
    for (int k = 0; k <= N; k++) {
      const double ang = a0 + ((double)k / N) * (M_PI / 2);
      res.push_back({P2{c.x + r * jsCos(ang), c.z + r * jsSin(ang)}, k < N ? (i + n - 1) % n : i, k < N});
    }
  }
  return res;
}

// notable.ts:1112
inline void mallochBuilding_1360_Montgomery(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass"), MB_MT = surfaceTag("metal"), MB_CN = surfaceTag("concrete");
  MeshBuilder m;
  const std::optional<RzT> place = mbPlace(fit.ring);
  auto toRing = [&](double x, double z) -> P2 { return place ? P2{x * place->c - z * place->s + place->tx, x * place->s + place->c * z + place->tz} : P2{x, z}; };
  auto gnd = [&](double x, double z) -> double {
    if (!fit.groundAt) return 0;
    const P2 p = toRing(x, z);
    return jsMax(0, fit.groundAt(p.x, p.z));
  };
  const double S = 3.15;
  const double G = jsMax(0, jsMin(14, fit.groundAt ? gnd(-16.7, -1.8) : (fit.grade ? *fit.grade : 1.5 * S)));
  const double R = G + 4 * S, RL = G + 3 * S, YF = G - 2 * S, YW = jsMax(YF, 0);
  auto roofAt = [&](double x, double z) -> double { return mbTall(x, z) ? R : RL; };
  auto foot = [&](double x, double z) -> double { return jsMax(0, gnd(x, z) - 0.3); };

  auto nrm = [](double x, double z) -> V3 { return {x, 0, z}; };
  const V3 up{0, 1, 0}, down{0, -1, 0};
  using Q4 = std::array<V3, 4>;
  auto Q = [&](const Q4& p, const V3& n, const Rgb& c, double tag) { m.quad(p, n, UVN, c, tag); };
  auto Qs = [&](const Q4& p, const V3& n, const Rgb& c) { m.quad(p, n, UVN, c, ST); };

  struct Eg { P2 a, b; double L; P2 t, n; };
  std::vector<Eg> E;
  for (size_t i = 0; i < MB_D().size(); i++) {
    const P2 a = MB_D()[i], b = MB_D()[(i + 1) % MB_D().size()];
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
    E.push_back({a, b, L, t, P2{t.z, -t.x}});
  }
  struct Seg { P2 a, b; int e; bool arc; };
  std::vector<Seg> segs;
  {
    const std::vector<MbPt> path = mbRound(MB_D(), MB_RAD());
    for (size_t j = 0; j < path.size(); j++) {
      const MbPt a = path[j], b = path[(j + 1) % path.size()];
      const bool horiz = std::abs(a.p.z - b.p.z) < 1e-6 && !a.arc;
      const double X = horiz ? (a.p.z > -5.4 ? -3.2 : a.p.z < -5.6 ? 1.0 : NAN) : NAN;
      if (horiz && std::isfinite(X) && jsMin(a.p.x, b.p.x) < X - 1e-6 && jsMax(a.p.x, b.p.x) > X + 1e-6) {
        const P2 mid{X, a.p.z};
        segs.push_back({a.p, mid, a.e, false}); segs.push_back({mid, b.p, a.e, false});
      } else segs.push_back({a.p, b.p, a.e, a.arc});
    }
  }
  const int NS = (int)segs.size();
  struct Nr { double x, z, L; };
  std::vector<Nr> nrmOf;
  for (const Seg& s : segs) {
    const double L = jsHypot2(s.b.x - s.a.x, s.b.z - s.a.z);
    nrmOf.push_back({(s.b.z - s.a.z) / L, -(s.b.x - s.a.x) / L, L});
  }
  auto off = [&](int i, double d, double y) -> V3 {
    const int j = i % NS, k = (j + NS - 1) % NS;
    const Nr n1 = nrmOf[k], n2 = nrmOf[j];
    const double den = 1 + n1.x * n2.x + n1.z * n2.z;
    return {segs[j].a.x + ((n1.x + n2.x) / den) * d, y, segs[j].a.z + ((n1.z + n2.z) / den) * d};
  };
  auto segMid = [](const Seg& s) -> P2 { return {(s.a.x + s.b.x) / 2, (s.a.z + s.b.z) / 2}; };
  auto NW = [](const Seg& q) -> bool { return q.arc && q.a.x < -13.4 && q.a.z > 6.9; };
  const double RC0 = 8.2, RC1 = 13.4;
  const double yRc = G + 3 * S - 0.3;
  for (int j = 0; j < NS; j++) {
    const Seg& s = segs[j];
    const double nx = nrmOf[j].x, nz = nrmOf[j].z, L = nrmOf[j].L;
    const P2 mid = segMid(s);
    const double top = roofAt(mid.x, mid.z);
    const P2 t{(s.b.x - s.a.x) / L, (s.b.z - s.a.z) / L};
    const double ya = foot(s.a.x, s.a.z), yb = foot(s.b.x, s.b.z);
    auto piece = [&](double u0, double u1, double y0, double y1, const Rgb& c, double tag) {
      const V3 A{s.a.x + t.x * u0, y0, s.a.z + t.z * u0}, B{s.a.x + t.x * u1, y0, s.a.z + t.z * u1};
      Q({{A, B, V3{B[0], y1, B[2]}, V3{A[0], y1, A[2]}}}, nrm(nx, nz), c, tag);
    };
    auto found = [&](double u0, double u1) {
      const double f0 = ya + (yb - ya) * (u0 / L), f1 = ya + (yb - ya) * (u1 / L);
      if (jsMin(f0, YF) >= YF - 0.02 && jsMin(f1, YF) >= YF - 0.02) return;
      const V3 A{s.a.x + t.x * u0, jsMin(f0, YF), s.a.z + t.z * u0}, B{s.a.x + t.x * u1, jsMin(f1, YF), s.a.z + t.z * u1};
      Q({{A, B, V3{B[0], YF, B[2]}, V3{A[0], YF, A[2]}}}, nrm(nx, nz), MB_FOUND, MB_CN);
    };
    if (s.e == 0 && !s.arc) {
      const double u0 = RC0 - 2.2, u1 = RC1 - 2.2;
      found(0, u0); piece(0, u0, YW, top, MB_WALL, ST);
      found(u1, L); piece(u1, L, YW, top, MB_WALL, ST);
      piece(u0, u1, yRc, top, MB_WALL, ST);
      found(u0, u1); piece(u0, u1, YW, G, MB_FOUND, MB_CN);
      continue;
    }
    found(0, L);
    if (NW(s)) {
      piece(0, L, G + 3 * S, top, MB_WALL, ST);
      if (s.a.x > -13.6) {
        auto sq = [&](const P2& a, const P2& b, const V3& n) { Qs({{V3{a.x, YW, a.z}, V3{b.x, YW, b.z}, V3{b.x, G + 3 * S, b.z}, V3{a.x, G + 3 * S, a.z}}}, n, MB_WALL); };
        sq(P2{-13.5, 9.2}, P2{-15.7, 9.2}, nrm(0, 1));
        sq(P2{-15.7, 9.2}, P2{-15.7, 7.0}, nrm(-1, 0));
        Ring cp;
        for (const Seg& q : segs) if (NW(q)) cp.push_back(q.a);
        cp.push_back({-15.7, 7.0});
        for (size_t i = 0; i + 1 < cp.size(); i++) Q({{V3{-15.7, G + 3 * S, 9.2}, V3{cp[i].x, G + 3 * S, cp[i].z}, V3{cp[i + 1].x, G + 3 * S, cp[i + 1].z}, V3{-15.7, G + 3 * S, 9.2}}}, up, MB_ROOF, MB_CN);
      }
      continue;
    }
    piece(0, L, YW, top, MB_WALL, ST);
  }

  {
    const double x0 = -15.7, x1 = x0 + 1.8, v0 = 9.2 - RC1, v1 = 9.2 - RC0;
    Qs({{V3{x1, G, v1}, V3{x1, G, v0}, V3{x1, yRc, v0}, V3{x1, yRc, v1}}}, nrm(-1, 0), MB_DARK);
    Qs({{V3{x0, G, v1}, V3{x1, G, v1}, V3{x1, yRc, v1}, V3{x0, yRc, v1}}}, nrm(0, -1), MB_WALL2);
    Qs({{V3{x1, G, v0}, V3{x0, G, v0}, V3{x0, yRc, v0}, V3{x1, yRc, v0}}}, nrm(0, 1), MB_WALL2);
    Qs({{V3{x0, yRc, v1}, V3{x1, yRc, v1}, V3{x1, yRc, v0}, V3{x0, yRc, v0}}}, down, MB_WALL2);
    Q({{V3{x0, G + 0.02, v1}, V3{x1, G + 0.02, v1}, V3{x1, G + 0.02, v0}, V3{x0, G + 0.02, v0}}}, up, Rgb{0.3, 0.3, 0.3}, MB_CN);
    prism(m, x0 + 0.9, v1 - 1.3, G, G + 2 * S - 0.3, 0.3, 8, MB_BLOCK, GL);
    const double sx = x1 - 0.55;
    Qs({{V3{sx, G, v0 + 0.3}, V3{sx, G, v1 - 1.9}, V3{sx, G + S, v1 - 0.4}, V3{sx, G + S, v0 + 1.8}}}, nrm(-1, 0), MB_WALL);
    Qs({{V3{sx, G + 0.02, v0 + 0.3}, V3{sx + 0.9, G + 0.02, v0 + 0.3}, V3{sx + 0.9, G + S, v0 + 1.8}, V3{sx, G + S, v0 + 1.8}}}, up, MB_WALL2);
    const double yb0 = G + 2 * S - 0.25, yb1 = yb0 + 1.2, px = x0 - 0.55;
    Q({{V3{px, yb0, v1 + 0.15}, V3{px, yb0, v0 - 0.15}, V3{px, yb1, v0 - 0.15}, V3{px, yb1, v1 + 0.15}}}, nrm(-1, 0), MB_SILVER, MB_MT);
    for (int k = 1; k < 8; k++) {
      const double y = yb0 + (k * (yb1 - yb0)) / 8;
      Q({{V3{px - 0.03, y, v1 + 0.15}, V3{px - 0.03, y, v0 - 0.15}, V3{px - 0.03, y + 0.045, v0 - 0.15}, V3{px - 0.03, y + 0.045, v1 + 0.15}}}, nrm(-1, 0), Rgb{0.45, 0.47, 0.5}, MB_MT);
    }
    Q({{V3{px, yb1, v1 + 0.15}, V3{x0, yb1, v1 + 0.15}, V3{x0, yb1, v0 - 0.15}, V3{px, yb1, v0 - 0.15}}}, up, MB_SILVER, MB_MT);
    Qs({{V3{px, yb0, v1 + 0.15}, V3{px, yb0, v0 - 0.15}, V3{x0, yb0, v0 - 0.15}, V3{x0, yb0, v1 + 0.15}}}, down, MB_WALL2);
    Q({{V3{px, yb0, v1 + 0.15}, V3{x0, yb0, v1 + 0.15}, V3{x0, yb1, v1 + 0.15}, V3{px, yb1, v1 + 0.15}}}, nrm(0, 1), MB_SILVER, MB_MT);
    Q({{V3{x0, yb0, v0 - 0.15}, V3{px, yb0, v0 - 0.15}, V3{px, yb1, v0 - 0.15}, V3{x0, yb1, v0 - 0.15}}}, nrm(0, -1), MB_SILVER, MB_MT);
    Qs({{V3{px - 0.05, yb0 + 0.1, v1 + 1.0}, V3{px - 0.05, yb0 + 0.1, v1 + 2.35}, V3{px - 0.05, yb0 + 0.55, v1 + 2.35}, V3{px - 0.05, yb0 + 0.55, v1 + 1.0}}}, nrm(-1, 0), MB_WALL);
    Qs({{V3{px - 0.05, yb0 + 0.1, v1 + 2.55}, V3{px - 0.05, yb0 + 0.1, v0 - 1.0}, V3{px - 0.05, yb0 + 0.34, v0 - 1.0}, V3{px - 0.05, yb0 + 0.34, v1 + 2.55}}}, nrm(-1, 0), MB_WALL);
    Q({{V3{px - 0.06, yb1, v1 + 0.15}, V3{px - 0.06, yb1, v0 - 0.15}, V3{px - 0.06, yb1 + 1.0, v0 - 0.15}, V3{px - 0.06, yb1 + 1.0, v1 + 0.15}}}, nrm(-1, 0), Rgb{0.74, 0.82, 0.84}, GL);
    Q({{V3{px - 0.07, yb1 + 1.0, v1 + 0.15}, V3{px - 0.07, yb1 + 1.0, v0 - 0.15}, V3{px - 0.07, yb1 + 1.06, v0 - 0.15}, V3{px - 0.07, yb1 + 1.06, v1 + 0.15}}}, nrm(-1, 0), MB_RAIL, MB_MT);
  }

  auto roundRing = [](const Ring& pts, const std::vector<double>& rad) -> Ring { Ring r; for (const MbPt& q : mbRound(pts, rad)) r.push_back(q.p); return r; };
  const double ROOFTAG = MB_CN;
  capPolygonWithHoles(m, {roundRing({{-15.7, 9.2}, {-15.7, -12.8}, {1.0, -12.8}, {1.0, -5.5}, {-3.2, -5.5}, {-3.2, 10.4}, {-6.9, 10.4}, {-6.9, 9.2}},
    {2.2, 0.7, 0, 0, 0, 0, 0, 0})}, R, MB_ROOF, ROOFTAG);
  capPolygonWithHoles(m, {roundRing({{-3.2, -5.5}, {1.0, -5.5}, {1.0, -1.5}, {2.7, -1.5}, {2.7, 10.4}, {-3.2, 10.4}}, {0, 0, 0, 0, 2.0, 0})}, RL, MB_ROOF, ROOFTAG);
  capPolygonWithHoles(m, {roundRing({{1.0, -12.8}, {10.8, -12.8}, {10.8, -5.5}, {1.0, -5.5}}, {0, 2.2, 1.6, 0})}, RL, MB_ROOF, ROOFTAG);
  Qs({{V3{-3.2, RL, -5.5}, V3{-3.2, RL, 10.4}, V3{-3.2, R, 10.4}, V3{-3.2, R, -5.5}}}, nrm(1, 0), MB_WALL);
  Qs({{V3{-3.2, RL, -5.5}, V3{1.0, RL, -5.5}, V3{1.0, R, -5.5}, V3{-3.2, R, -5.5}}}, nrm(0, 1), MB_WALL);
  Qs({{V3{1.0, RL, -12.8}, V3{1.0, RL, -5.5}, V3{1.0, R, -5.5}, V3{1.0, R, -12.8}}}, nrm(1, 0), MB_WALL);

  auto rail = [&](const V3& a, const V3& b, double nx, double nz, double y, double hh) {
    Q({{V3{a[0], y, a[2]}, V3{b[0], y, b[2]}, V3{b[0], y + hh, b[2]}, V3{a[0], y + hh, a[2]}}}, nrm(nx, nz), MB_RAIL, MB_MT);
  };
  auto posts = [&](const V3& a, const V3& b, double y) {
    const double L = jsHypot2(b[0] - a[0], b[2] - a[2]);
    const double k = jsMax(1, jsRound(L / 2.4));
    const double tx = (b[0] - a[0]) / jsOr1(L), tz = (b[2] - a[2]) / jsOr1(L);
    for (int i = 0; i < k; i++) {
      const double x = a[0] + (b[0] - a[0]) * (i / k), z = a[2] + (b[2] - a[2]) * (i / k);
      Q({{V3{x - tx * 0.04, y, z - tz * 0.04}, V3{x + tx * 0.04, y, z + tz * 0.04}, V3{x + tx * 0.04, y + 1, z + tz * 0.04}, V3{x - tx * 0.04, y + 1, z - tz * 0.04}}}, nrm(tz, -tx), MB_RAIL, MB_MT);
      Q({{V3{x - tz * 0.04, y, z + tx * 0.04}, V3{x + tz * 0.04, y, z - tx * 0.04}, V3{x + tz * 0.04, y + 1, z - tx * 0.04}, V3{x - tz * 0.04, y + 1, z + tx * 0.04}}}, nrm(tx, tz), MB_RAIL, MB_MT);
    }
  };
  for (int j = 0; j < NS; j++) {
    const Seg& s = segs[j];
    const double nx = nrmOf[j].x, nz = nrmOf[j].z;
    const P2 mid = segMid(s);
    const double y = roofAt(mid.x, mid.z);
    const V3 o0 = off(j, 0.14, y), o1 = off(j + 1, 0.14, y), i0 = off(j, -0.12, y), i1 = off(j + 1, -0.12, y);
    const double h = 0.42;
    Qs({{V3{o0[0], y - 0.04, o0[2]}, V3{o1[0], y - 0.04, o1[2]}, V3{o1[0], y + h, o1[2]}, V3{o0[0], y + h, o0[2]}}}, nrm(nx, nz), MB_WALL);
    Qs({{V3{i0[0], y + h, i0[2]}, V3{i1[0], y + h, i1[2]}, V3{o1[0], y + h, o1[2]}, V3{o0[0], y + h, o0[2]}}}, up, MB_WALL);
    Qs({{V3{i1[0], y, i1[2]}, V3{i0[0], y, i0[2]}, V3{i0[0], y + h, i0[2]}, V3{i1[0], y + h, i1[2]}}}, nrm(-nx, -nz), MB_WALL2);
    const V3 r0 = off(j, -0.3, y + h), r1 = off(j + 1, -0.3, y + h);
    rail(r0, r1, nx, nz, y + h + 0.95, 0.07);
    rail(r0, r1, nx, nz, y + h + 0.5, 0.05);
    posts(r0, r1, y + h);
  }

  const double BD = 1.1, BT = 0.42;
  std::vector<bool> lowSeg;
  for (const Seg& s : segs) { const P2 q = segMid(s); lowSeg.push_back(!mbTall(q.x, q.z)); }
  for (int k : {0, 1, 2}) {
    const double y = G + k * S;
    for (int j = 0; j < NS; j++) {
      if (!lowSeg[j]) continue;
      const Seg& s = segs[j];
      const double nx = nrmOf[j].x, nz = nrmOf[j].z;
      if (foot(s.a.x, s.a.z) > y - 0.15 && foot(s.b.x, s.b.z) > y - 0.15) continue;
      const V3 a0 = off(j, 0, y), b0 = off(j + 1, 0, y), a1 = off(j, BD, y), b1 = off(j + 1, BD, y);
      auto lo = [](const V3& p, double yy) -> V3 { return {p[0], yy, p[2]}; };
      Qs({{lo(a1, y - BT), lo(b1, y - BT), b1, a1}}, nrm(nx, nz), MB_WALL);
      Qs({{a0, b0, b1, a1}}, up, MB_WALL);
      Qs({{lo(a0, y - BT), lo(b0, y - BT), lo(b1, y - BT), lo(a1, y - BT)}}, down, MB_WALL2);
      const V3 r0 = off(j, BD - 0.1, y), r1 = off(j + 1, BD - 0.1, y);
      rail(r0, r1, nx, nz, y + 0.95, 0.06);
      rail(r0, r1, nx, nz, y + 0.5, 0.045);
      posts(r0, r1, y);
      if (!lowSeg[(j + NS - 1) % NS]) Qs({{lo(a0, y - BT), lo(a1, y - BT), a1, a0}}, nrm(-nrmOf[j].z, nrmOf[j].x), MB_WALL);
      if (!lowSeg[(j + 1) % NS]) Qs({{lo(b1, y - BT), lo(b0, y - BT), b0, b1}}, nrm(nrmOf[j].z, -nrmOf[j].x), MB_WALL);
    }
  }

  auto winAt = [&](double cx, double cz, const P2& n, double y0, double w, double h, bool mull = true) {
    const P2 t{-n.z, n.x};
    auto P = [&](double u, double y, double pr) -> V3 { return {cx + t.x * u + n.x * pr, y, cz + t.z * u + n.z * pr}; };
    const V3 nn = nrm(n.x, n.z);
    Qs({{P(-w / 2 - 0.1, y0 - 0.1, 0.03), P(w / 2 + 0.1, y0 - 0.1, 0.03), P(w / 2 + 0.1, y0 + h + 0.1, 0.03), P(-w / 2 - 0.1, y0 + h + 0.1, 0.03)}}, nn, MB_FRAME);
    Q({{P(-w / 2, y0, 0.06), P(w / 2, y0, 0.06), P(w / 2, y0 + h, 0.06), P(-w / 2, y0 + h, 0.06)}}, nn, MB_GLASS, GL);
    if (mull && w > 0.95) Qs({{P(-0.035, y0, 0.09), P(0.035, y0, 0.09), P(0.035, y0 + h, 0.09), P(-0.035, y0 + h, 0.09)}}, nn, MB_FRAME);
  };
  auto win = [&](int ei, double s, double w, int k, double h = 1.45) {
    const Eg& e = E[ei];
    const double cx = e.a.x + e.t.x * s, cz = e.a.z + e.t.z * s;
    const double y0 = G + k * S + 0.85;
    if (y0 < 0.3 || y0 + h > roofAt(cx, cz) - 0.35) return;
    if (y0 < gnd(cx + e.n.x * 0.4, cz + e.n.z * 0.4) + 0.25) return;
    winAt(cx, cz, e.n, y0, w, h, ei != 0 || w > 1.3);
  };
  auto col = [&](int ei, double s, const std::vector<int>& ks, double w = 1.1, double h = 1.45) { for (int k : ks) win(ei, s, w, k, h); };
  const std::vector<int> ALL{-2, -1, 0, 1, 2, 3}, LOW{-2, -1, 0, 1, 2};
  col(0, 7.2, {0, 1, 2});
  for (double s : {6.9, 9.3, 11.7, 14.1, 16.5}) win(0, s, 2.1, 3, 1.3);
  for (double s : {14.6, 16.2}) col(0, s, {0, 1, 2}, 1.3);
  for (double s : {2.6, 5.4, 8.2, 11.0, 13.8}) col(1, s, ALL);
  for (double s : {18.6, 21.4}) col(1, s, LOW);
  col(2, 3.9, LOW);
  for (double s : {3.4, 5.8, 8.2}) col(3, s, LOW);
  col(4, 2.0, LOW, 1.0);
  for (double s : {2.4, 5.0}) col(6, s, LOW);
  col(7, 4.0, LOW);
  for (double s : {7.0, 8.7}) col(7, s, ALL);
  col(9, 1.2, ALL, 0.8);
  col(9, 2.4, LOW, 0.8);
  win(9, 4.4, 1.1, 3);
  col(9, 6.9, {0, 1, 2}, 1.5);
  for (double v : {-3.8, -1.0, 1.8, 4.6, 7.4}) winAt(-3.2, v, P2{1, 0}, RL + 0.85, 1.6, 1.3);
  winAt(-1.1, -5.5, P2{0, 1}, RL + 0.85, 1.6, 1.3);
  for (double v : {-7.4, -9.6, -11.8}) winAt(1.0, v, P2{1, 0}, RL + 0.85, 1.4, 1.3);

  auto strip = [&](int ei, double s, double w, double y0, double y1) {
    const Eg& e = E[ei];
    const V3 nn = nrm(e.n.x, e.n.z);
    auto P = [&](double u, double y, double pr) -> V3 { return {e.a.x + e.t.x * (s + u) + e.n.x * pr, y, e.a.z + e.t.z * (s + u) + e.n.z * pr}; };
    Q({{P(0, y0, 0.05), P(w, y0, 0.05), P(w, y1, 0.05), P(0, y1, 0.05)}}, nn, MB_BLOCK, GL);
    for (int k = 1; k < 6; k++) { const double y = y0 + ((y1 - y0) * k) / 6; Qs({{P(0, y, 0.07), P(w, y, 0.07), P(w, y + 0.05, 0.07), P(0, y + 0.05, 0.07)}}, nn, MB_FRAME); }
    for (int k = 1; k < 2; k++) Qs({{P(w / 2 - 0.025, y0, 0.07), P(w / 2 + 0.025, y0, 0.07), P(w / 2 + 0.025, y1, 0.07), P(w / 2 - 0.025, y1, 0.07)}}, nn, MB_FRAME);
  };
  strip(6, 7.6, 0.9, G + 0.4, G + 3 * S - 0.5);
  strip(1, 16.1, 0.9, G + 0.4, G + 4 * S - 0.7);
  for (int j = 0; j < NS; j++) {
    const Seg& s = segs[j];
    if (!NW(s)) continue;
    const double nx = nrmOf[j].x, nz = nrmOf[j].z;
    const V3 n = nrm(nx, nz);
    auto P = [&](const P2& p, double y) -> V3 { return {p.x + nx * 0.05, y, p.z + nz * 0.05}; };
    Q({{P(s.a, G + 3 * S + 0.55), P(s.b, G + 3 * S + 0.55), P(s.b, G + 3 * S + 2.5), P(s.a, G + 3 * S + 2.5)}}, n, MB_BLOCK, GL);
    for (int k = 1; k < 5; k++) { const double y = G + 3 * S + 0.55 + (1.95 * k) / 5; Qs({{P(s.a, y), P(s.b, y), P(s.b, y + 0.04), P(s.a, y + 0.04)}}, n, MB_FRAME); }
  }

  using Pl = std::vector<std::array<double, 2>>;
  auto mural = [&](int ei, double s0, double w, double y0, double h, int kind) {
    const Eg& e = E[ei];
    const V3 nn = nrm(e.n.x, e.n.z);
    auto P = [&](double u, double y, double pr) -> V3 { return {e.a.x + e.t.x * (s0 + u) + e.n.x * pr, y, e.a.z + e.t.z * (s0 + u) + e.n.z * pr}; };
    auto rect = [&](double u0, double u1, double a, double b, const Rgb& c, double pr = 0.06) { Qs({{P(u0, y0 + a, pr), P(u1, y0 + a, pr), P(u1, y0 + b, pr), P(u0, y0 + b, pr)}}, nn, c); };
    auto poly = [&](const Pl& pts, const Rgb& c, double pr = 0.07) {
      for (size_t i = 1; i + 1 < pts.size(); i += 2) {
        const std::array<double, 2> q = pts[std::min(i + 2, pts.size() - 1)];
        Qs({{P(pts[0][0], y0 + pts[0][1], pr), P(pts[i][0], y0 + pts[i][1], pr), P(pts[i + 1][0], y0 + pts[i + 1][1], pr), P(q[0], y0 + q[1], pr)}}, nn, c);
      }
    };
    auto disc = [&](double cx, double cy, double r, const Rgb& c, double pr = 0.07) {
      Pl pts;
      for (int k = 0; k < 8; k++) pts.push_back({cx + r * jsCos(((double)k / 8) * M_PI * 2), cy + r * jsSin(((double)k / 8) * M_PI * 2)});
      poly(pts, c, pr);
    };
    const Rgb D = MB_MURAL_D, Lt = MB_MURAL_L;
    rect(0, w, 0, h, MB_MURAL, 0.04);
    if (kind == 0) {
      for (double y : {0.9, 1.4, 1.9}) rect(0, w, y, y + 0.14, Lt);
      rect(0, w, 2.3, 2.55, D);
      rect(0.7, 0.85, 2.3, 3.9, D); rect(2.3, 2.45, 2.3, 3.9, D);
      rect(1.2, 1.6, 2.7, 6.2, D, 0.08); rect(1.7, 2.1, 2.7, 6.2, D, 0.08);
      poly({{1.1, 6.2}, {2.2, 6.2}, {2.35, 8.9}, {0.95, 8.9}}, D, 0.08);
      disc(1.65, 9.5, 0.38, D, 0.08);
      disc(0.7, 7.4, 0.7, D, 0.08); disc(0.7, 7.4, 0.55, Lt, 0.09);
      poly({{0.95, 8.3}, {1.15, 8.75}, {0.55, 7.95}, {0.45, 7.6}}, D, 0.09);
      rect(0, w, h - 0.8, h - 0.65, Lt);
    } else if (kind == 1) {
      for (double y : {0.4, 0.7}) rect(0, w, y, y + 0.1, Lt);
      poly({{0.8, 0.9}, {2.4, 0.9}, {2.2, 1.6}, {1.0, 1.6}}, D);
      rect(1.55, 1.62, 1.6, 3.4, D); poly({{1.0, 1.8}, {1.5, 1.8}, {1.5, 3.3}, {1.0, 2.9}}, Lt, 0.08); poly({{1.7, 1.8}, {2.3, 1.8}, {2.3, 2.9}, {1.7, 3.3}}, Lt, 0.08);
      disc(1.9, 4.7, 0.95, D); disc(1.9, 4.7, 0.8, Lt, 0.08);
      poly({{1.9, 4.0}, {2.05, 4.7}, {1.9, 5.4}, {1.75, 4.7}}, D, 0.09); poly({{1.2, 4.7}, {1.9, 4.55}, {2.6, 4.7}, {1.9, 4.85}}, D, 0.09);
      rect(0.9, 1.3, 5.8, 8.0, D, 0.08); rect(1.4, 1.8, 5.8, 8.0, D, 0.08);
      poly({{0.85, 8.0}, {1.85, 8.0}, {2.0, 9.6}, {0.7, 9.6}}, D, 0.08);
      poly({{1.85, 8.1}, {2.7, 6.9}, {2.8, 9.2}, {2.0, 9.6}}, D, 0.08);
      disc(1.35, 10.1, 0.38, D, 0.08);
      poly({{0.7, 9.4}, {0.85, 9.6}, {0.2, 10.7}, {0.05, 10.55}}, D, 0.09);
      rect(0.15, 0.7, 5.8, 6.9, D, 0.08);
    } else {
      rect(0, w, 0.3, 0.42, Lt); rect(0, w, 0.7, 0.8, Lt);
      disc(w / 2, h - 2.2, 0.95, MB_BLUE); disc(w / 2, h - 2.2, 0.78, MB_MURAL, 0.08);
      rect(0, w, h - 0.5, h - 0.32, MB_BLUE); rect(0.15, w - 0.15, h - 0.9, h - 0.76, MB_BLUE);
      poly({{0.75, 1.2}, {1.45, 1.2}, {1.8, 5.2}, {0.4, 5.2}}, D, 0.08);
      disc(1.1, 5.6, 0.28, D, 0.08);
      poly({{1.35, 3.0}, {2.05, 3.0}, {2.05, 4.3}, {1.35, 4.3}}, Lt, 0.09);
    }
  };
  mural(0, 2.4, 3.1, G + 0.5, 3 * S + 1.7, 0);
  mural(0, 18.0, 3.0, G + 0.5, 3 * S + 1.7, 1);
  mural(9, 3.4, 2.0, G + 0.9, 3 * S - 0.5, 2);

  box(m, -13.1, R + 1.9, -1.7, 1.9, 1.9, 2.3, MB_WALL, ST);
  box(m, -13.1, R + 3.92, -1.7, 2.1, 0.12, 2.5, MB_WALL2, ST);
  box(m, -13.1, R + 4.1, -1.7, 1.2, 0.07, 1.6, MB_WALL, ST);
  Q({{V3{-15.0 - 0.03, R + 0.9, -0.5}, V3{-15.0 - 0.03, R + 0.9, -2.9}, V3{-15.0 - 0.03, R + 3.0, -2.9}, V3{-15.0 - 0.03, R + 3.0, -0.5}}}, nrm(-1, 0), MB_GLASS, GL);
  Q({{V3{-11.2 + 0.03, R + 0.9, -2.9}, V3{-11.2 + 0.03, R + 0.9, -0.5}, V3{-11.2 + 0.03, R + 3.0, -0.5}, V3{-11.2 + 0.03, R + 3.0, -2.9}}}, nrm(1, 0), MB_GLASS, GL);
  prism(m, -9.0, 4.0, R + 0.4, R + 2.1, 0.28, 8, MB_WALL2, ST);
  prism(m, -9.0, 4.0, R + 2.1, R + 2.3, 0.42, 8, MB_WALL, ST);

  if (place) copyPlaced(out, m, place->c, place->s, place->tx, place->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:1440 Fugazi plan (design frame)
inline const Ring& FG_PLAN() { static const Ring r{{-28.2, 19.3}, {6.0, -10.3}, {7.5, -11.3}, {8.7, -11.7}, {9.7, -11.2}, {10.2, -10.2}, {10.2, -8.8}, {4.3, 24.8}}; return r; }
constexpr double FG_R = 2.0;
constexpr int FG_N = 12;
constexpr double FG_YB = 1.2, FG_Y1 = 6.0, FG_Y2 = 10.6, FG_YC = 11.9, FG_Y3 = 14.6, FG_YR = 15.6, FG_YT = 16.8;
inline const Rgb FG_WALL{0.925, 0.905, 0.862}, FG_TRIM{0.885, 0.862, 0.81}, FG_DEEP{0.74, 0.715, 0.665}, FG_BASE{0.82, 0.80, 0.755}, FG_GLASS{0.13, 0.15, 0.18}, FG_FRAME{0.15, 0.14, 0.13},
  FG_BRONZE{0.2, 0.15, 0.1}, FG_COL{0.08, 0.08, 0.09}, FG_GOLD{0.5, 0.4, 0.2}, FG_ROOF{0.6, 0.58, 0.55};

// notable.ts:1473 fgPlace (the same fit as mbPlace on FG_PLAN)
inline std::optional<RzT> fgPlace(const std::optional<Ring>& ring) { return planPlace(FG_PLAN(), ring); }

struct FgOutline { Ring pts; P2 c; double tip, sweep; };
// notable.ts:1543
inline FgOutline fgOutline() {
  const Ring& P = FG_PLAN();
  auto nz = [](double x, double z) -> P2 { const double l = jsHypot2(x, z); return {x / l, z / l}; };
  const P2 d1 = nz(P[1].x - P[0].x, P[1].z - P[0].z), d2 = nz(P[7].x - P[6].x, P[7].z - P[6].z);
  const double det = -d1.x * d2.z + d1.z * d2.x;
  const double t = (-(P[6].x - P[1].x) * d2.z + (P[6].z - P[1].z) * d2.x) / det;
  const P2 A{P[1].x + t * d1.x, P[1].z + t * d1.z};
  const P2 b = nz(-d1.x + d2.x, -d1.z + d2.z);
  const double h = jsAcos(-d1.x * d2.x - d1.z * d2.z) / 2;
  const double k = FG_R / jsSin(h), td = FG_R / jsTan(h);
  const P2 c{A.x + b.x * k, A.z + b.z * k};
  const P2 T1{A.x - d1.x * td, A.z - d1.z * td}, T2{A.x + d2.x * td, A.z + d2.z * td};
  const double a1 = jsAtan2(T1.z - c.z, T1.x - c.x), a2 = jsAtan2(T2.z - c.z, T2.x - c.x);
  const double tip = jsAtan2(-b.z, -b.x);
  double sweep = std::fmod(a2 - a1 + 4 * M_PI, 2 * M_PI);
  auto wrap = [](double a) { return jsAtan2(jsSin(a), jsCos(a)); };
  if (std::abs(wrap(a1 + sweep / 2 - tip)) > 1) sweep -= 2 * M_PI;
  Ring pts{P[0]};
  for (int i = 0; i <= FG_N; i++) {
    const double a = a1 + (sweep * i) / FG_N;
    pts.push_back({c.x + FG_R * jsCos(a), c.z + FG_R * jsSin(a)});
  }
  pts.push_back(P[7]);
  return {pts, c, tip, sweep};
}

// notable.ts:1586
inline void fugaziBank_4_Columbus(MeshBuilder& out, const Fit& fit) {
  const double TC = surfaceTag("terracotta"), GL = surfaceTag("glass"), FG_MT = surfaceTag("metal"), FG_CN = surfaceTag("concrete");
  MeshBuilder m;
  const std::optional<RzT> place = fgPlace(fit.ring);
  const FgOutline ol = fgOutline();
  const Ring& pts = ol.pts; const P2 c = ol.c; const double tip = ol.tip;
  const int NS = (int)pts.size();
  const V3 up{0, 1, 0}, down{0, -1, 0};
  auto nrm = [](double x, double z) -> V3 { return {x, 0, z}; };
  using Q4 = std::array<V3, 4>;
  auto Q = [&](const Q4& p, const V3& n, const Rgb& col, double tag) { m.quad(p, n, UVN, col, tag); };
  struct Seg { P2 a, b; double L; P2 t, n; };
  std::vector<Seg> segs;
  for (int i = 0; i < NS; i++) {
    const P2 a = pts[i], b = pts[(i + 1) % NS];
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    const P2 t{(b.x - a.x) / L, (b.z - a.z) / L};
    segs.push_back({a, b, L, t, P2{t.z, -t.x}});
  }
  const int COL = 0, MONT = FG_N + 1, BACK = NS - 1;
  auto isArc = [&](int j) { return j >= 1 && j <= FG_N; };
  auto off = [&](int i, double d, double y) -> V3 {
    const int j = i % NS, k = (j + NS - 1) % NS;
    const P2 n1 = segs[k].n, n2 = segs[j].n;
    const double den = 1 + n1.x * n2.x + n1.z * n2.z;
    return {segs[j].a.x + ((n1.x + n2.x) / den) * d, y, segs[j].a.z + ((n1.z + n2.z) / den) * d};
  };
  auto band = [&](double y0, double y1, double d, const Rgb& col, bool bk = false, double din = 0, double tag = NAN) {
    if (std::isnan(tag)) tag = TC;
    for (int j = 0; j < NS; j++) {
      if (j == BACK && !bk) continue;
      const V3 n = nrm(segs[j].n.x, segs[j].n.z);
      Q({{off(j, d, y0), off(j + 1, d, y0), off(j + 1, d, y1), off(j, d, y1)}}, n, col, tag);
      Q({{off(j, din, y1), off(j + 1, din, y1), off(j + 1, d, y1), off(j, d, y1)}}, up, col, tag);
      if (d > 0.2) Q({{off(j, 0, y0), off(j + 1, 0, y0), off(j + 1, d, y0), off(j, d, y0)}}, down, FG_DEEP, tag);
    }
  };
  auto slits = [&](int j, double y0, double y1, double d, double sp, double w, const Rgb& col) {
    const Seg& s = segs[j];
    const double k = jsMax(1, std::floor(s.L / sp));
    for (int i = 0; i < k; i++) {
      const double u = (s.L * (i + 0.5)) / k;
      auto P = [&](double uu, double y) -> V3 { return {s.a.x + s.t.x * uu + s.n.x * d, y, s.a.z + s.t.z * uu + s.n.z * d}; };
      Q({{P(u - w / 2, y0), P(u + w / 2, y0), P(u + w / 2, y1), P(u - w / 2, y1)}}, nrm(s.n.x, s.n.z), col, TC);
    }
  };
  auto slab = [&](int j, double u0, double u1, double d, double y0, double y1, const Rgb& col, double tag = NAN) {
    if (std::isnan(tag)) tag = TC;
    const Seg& s = segs[j];
    auto P = [&](double u, double dd, double y) -> V3 { return {s.a.x + s.t.x * u + s.n.x * dd, y, s.a.z + s.t.z * u + s.n.z * dd}; };
    Q({{P(u0, d, y0), P(u1, d, y0), P(u1, d, y1), P(u0, d, y1)}}, nrm(s.n.x, s.n.z), col, tag);
    Q({{P(u0, 0, y1), P(u1, 0, y1), P(u1, d, y1), P(u0, d, y1)}}, up, col, tag);
    Q({{P(u0, 0, y0), P(u0, d, y0), P(u0, d, y1), P(u0, 0, y1)}}, nrm(-s.t.x, -s.t.z), col, tag);
    Q({{P(u1, d, y0), P(u1, 0, y0), P(u1, 0, y1), P(u1, d, y1)}}, nrm(s.t.x, s.t.z), col, tag);
  };
  auto opening = [&](int j, double u, double y0, double spring, double halfW, double rise, const Rgb& col, double tag, double proud) {
    const Seg& s = segs[j];
    emOpening(m, s.a.x + s.t.x * u, s.a.z + s.t.z * u, s.t.x, s.t.z, s.n.x, s.n.z, y0, spring, halfW, rise, col, tag, proud, 8);
  };

  for (int j = 0; j < NS; j++) {
    Q({{off(j, 0, 0), off(j + 1, 0, 0), off(j + 1, 0, FG_YR), off(j, 0, FG_YR)}}, nrm(segs[j].n.x, segs[j].n.z), FG_WALL, TC);
  }
  band(0, FG_YB, 0.12, FG_BASE);
  for (double y : {0.4, 0.8}) band(y, y + 0.04, 0.135, FG_DEEP);
  band(FG_Y1, FG_Y1 + 0.5, 0.3, FG_TRIM);
  band(FG_Y2, FG_Y2 + 0.4, 0.5, FG_TRIM);
  band(FG_Y2 + 0.4, FG_YC, 0.9, FG_TRIM);
  band(FG_Y3, FG_Y3 + 0.4, 0.28, FG_TRIM);
  band(FG_Y3 + 0.4, FG_YR, 0.5, FG_TRIM);
  for (int j = 0; j < NS; j++) {
    if (j == BACK || (isArc(j) && j % 2 == 0)) continue;
    slits(j, FG_Y2 + 0.04, FG_Y2 + 0.36, 0.52, 0.7, 0.2, FG_DEEP);
    slits(j, FG_Y3 + 0.04, FG_Y3 + 0.36, 0.3, 0.7, 0.2, FG_DEEP);
  }

  band(FG_YR, FG_YR + 0.35, 0.34, FG_TRIM, true);
  for (int j = 0; j < NS; j++) {
    const Seg& s = segs[j];
    const V3 n = nrm(s.n.x, s.n.z);
    Q({{off(j, 0.2, FG_YR + 0.35), off(j + 1, 0.2, FG_YR + 0.35), off(j + 1, 0.2, FG_YT - 0.25), off(j, 0.2, FG_YT - 0.25)}}, n, FG_BASE, TC);
    Q({{off(j + 1, -0.15, FG_YR), off(j, -0.15, FG_YR), off(j, -0.15, FG_YT), off(j + 1, -0.15, FG_YT)}}, nrm(-s.n.x, -s.n.z), FG_TRIM, TC);
    if (!isArc(j) || j % 2 == 1) slits(j, FG_YR + 0.4, FG_YT - 0.3, 0.215, isArc(j) ? 0.5 : 0.46, 0.17, FG_FRAME);
  }
  band(FG_YT - 0.25, FG_YT, 0.36, FG_TRIM, true, -0.15);

  capPolygonWithHoles(m, {pts}, FG_YR, FG_ROOF, FG_CN);

  auto bays = [&](int j, double u0, double u1) {
    const Seg& s = segs[j];
    const double k = jsMax(1, jsRound((u1 - u0) / 4.4)), pitch = (u1 - u0) / k;
    for (int i = 0; i <= k; i++) {
      const double u = u0 + pitch * i;
      slab(j, u - 0.55, u + 0.55, 0.22, FG_YB, FG_Y2 - 0.7, FG_WALL);
      slab(j, u - 0.7, u + 0.7, 0.36, FG_Y2 - 0.7, FG_Y2, FG_TRIM);
      for (double y = FG_YB + 0.75; y < FG_Y1 - 0.1; y += 0.75) {
        auto P = [&](double uu) -> V3 { return {s.a.x + s.t.x * uu + s.n.x * 0.235, y, s.a.z + s.t.z * uu + s.n.z * 0.235}; };
        auto Pu = [&](double uu) -> V3 { return {P(uu)[0], y + 0.04, P(uu)[2]}; };
        Q({{P(u - 0.55), P(u + 0.55), Pu(u + 0.55), Pu(u - 0.55)}}, nrm(s.n.x, s.n.z), FG_DEEP, TC);
      }
      slab(j, u - 0.28, u + 0.28, 0.5, FG_YR + 0.35, FG_YT - 0.05, FG_TRIM);
      if (i == k) continue;
      const double uc = u + pitch / 2;
      opening(j, uc, FG_YB + 0.1, 4.1, 1.42, 1.42, FG_DEEP, TC, 0.05);
      opening(j, uc, FG_YB + 0.4, 4.1, 1.15, 1.15, FG_GLASS, GL, 0.1);
      opening(j, uc, 3.35, 3.47, 1.15, 0, FG_FRAME, TC, 0.13);
      opening(j, uc, FG_YB + 0.4, 3.35, 0.035, 0, FG_FRAME, TC, 0.13);
      opening(j, uc, 5.1, 5.85, 0.17, 0, FG_TRIM, TC, 0.09);
      slab(j, uc - 0.85, uc + 0.85, 0.26, 6.6, 7.2, FG_TRIM);
      opening(j, uc, 7.2, 10.3, 0.98, 0, FG_TRIM, TC, 0.06);
      opening(j, uc, 7.4, 10.05, 0.74, 0, FG_GLASS, GL, 0.1);
      opening(j, uc, 7.4, 10.05, 0.03, 0, FG_FRAME, TC, 0.12);
      slab(j, uc - 0.95, uc + 0.95, 0.3, 7.35, 7.95, FG_FRAME, FG_MT);
      slab(j, uc - 1.05, uc + 1.05, 0.3, 10.25, 10.5, FG_TRIM);
      opening(j, uc, 12.4, 14.3, 0.7, 0, FG_TRIM, TC, 0.06);
      opening(j, uc, 12.6, 14.1, 0.5, 0, FG_GLASS, GL, 0.1);
      slab(j, uc - 0.8, uc + 0.8, 0.2, 14.3, 14.45, FG_TRIM);
    }
  };
  bays(COL, 1.0, segs[COL].L - 0.9);
  bays(MONT, 0.9, segs[MONT].L - 1.0);

  auto AP = [&](double phi, double rr, double y) -> V3 { return {c.x + jsCos(tip + phi) * rr, y, c.z + jsSin(tip + phi) * rr}; };
  auto dg = [&](double phi) -> V3 { return nrm(jsCos(tip + phi), jsSin(tip + phi)); };
  auto arcRect = [&](double p0, double p1, double rr, double y0, double y1, const Rgb& col, double tag = NAN) {
    if (std::isnan(tag)) tag = TC;
    const double k = jsMax(1, std::ceil(std::abs(p1 - p0) / 0.11));
    for (int i = 0; i < k; i++) {
      const double a = p0 + ((p1 - p0) * i) / k, b = p0 + ((p1 - p0) * (i + 1)) / k;
      Q({{AP(a, rr, y0), AP(b, rr, y0), AP(b, rr, y1), AP(a, rr, y1)}}, dg((a + b) / 2), col, tag);
    }
  };
  auto arcBand = [&](double p0, double p1, double d, double y0, double y1, const Rgb& col, double tag = NAN) {
    if (std::isnan(tag)) tag = TC;
    const double k = jsMax(1, std::ceil(std::abs(p1 - p0) / 0.11));
    for (int i = 0; i < k; i++) {
      const double a = p0 + ((p1 - p0) * i) / k, b = p0 + ((p1 - p0) * (i + 1)) / k;
      Q({{AP(a, FG_R + d, y0), AP(b, FG_R + d, y0), AP(b, FG_R + d, y1), AP(a, FG_R + d, y1)}}, dg((a + b) / 2), col, tag);
      Q({{AP(a, FG_R, y1), AP(b, FG_R, y1), AP(b, FG_R + d, y1), AP(a, FG_R + d, y1)}}, up, col, tag);
      if (d > 0.2) Q({{AP(a, FG_R, y0), AP(b, FG_R, y0), AP(b, FG_R + d, y0), AP(a, FG_R + d, y0)}}, down, FG_DEEP, tag);
    }
  };
  const double D = M_PI / 180;
  arcRect(-30 * D, 30 * D, FG_R + 0.05, 0.3, 4.4, FG_BRONZE);
  arcRect(-20 * D, -4 * D, FG_R + 0.09, 0.9, 3.7, FG_GLASS, GL);
  arcRect(4 * D, 20 * D, FG_R + 0.09, 0.9, 3.7, FG_GLASS, GL);
  arcRect(-24 * D, 24 * D, FG_R + 0.09, 3.8, 4.35, FG_GLASS, GL);
  for (double ph : {-40.0, -14.0, 14.0, 40.0}) {
    const V3 x = AP(ph * D, FG_R + 0.85, 0);
    prism(m, x[0], x[2], 0.3, 4.5, 0.27, 8, FG_COL, FG_MT);
    prism(m, x[0], x[2], 0.3, 0.55, 0.36, 8, FG_TRIM, TC);
    prism(m, x[0], x[2], 4.2, 4.5, 0.36, 8, FG_GOLD, FG_MT);
  }
  arcBand(-52 * D, 52 * D, 1.15, 4.5, 5.25, FG_TRIM);
  arcRect(-40 * D, 40 * D, FG_R + 1.17, 4.75, 4.98, FG_GOLD, FG_MT);
  for (const std::array<double, 2>& pr : {std::array<double, 2>{0, 0.3}, {-27, 0.2}, {27, 0.2}}) {
    const double ph = pr[0], r = pr[1];
    const V3 O = AP(ph * D, FG_R + 0.06, 5.62);
    const double tg0 = -jsSin(tip + ph * D), tg1 = jsCos(tip + ph * D);
    std::array<V3, 8> rg;
    for (int k = 0; k < 8; k++) {
      const double a = ((double)k / 8) * M_PI * 2;
      rg[k] = V3{O[0] + tg0 * r * jsCos(a), O[1] + r * jsSin(a), O[2] + tg1 * r * jsCos(a)};
    }
    for (int k = 0; k < 8; k += 2) Q({{O, rg[k], rg[k + 1], rg[(k + 2) % 8]}}, dg(ph * D), FG_GOLD, FG_MT);
  }
  for (double ph : {-56.0, 56.0}) {
    arcRect((ph - 5) * D, (ph + 5) * D, FG_R + 0.06, 1.6, 4.4, FG_DEEP);
    arcRect((ph - 3.5) * D, (ph + 3.5) * D, FG_R + 0.1, 1.9, 4.2, FG_GLASS, GL);
  }
  for (double ph : {-21.0, 21.0, -50.0, 50.0}) {
    const double w = 10.5;
    arcBand((ph - w - 3) * D, (ph + w + 3) * D, 0.2, 6.6, 7.2, FG_TRIM);
    arcRect((ph - w - 2) * D, (ph + w + 2) * D, FG_R + 0.06, 7.2, 10.3, FG_TRIM);
    arcRect((ph - w) * D, (ph + w) * D, FG_R + 0.1, 7.4, 10.05, FG_GLASS, GL);
    arcBand((ph - w - 1) * D, (ph + w + 1) * D, 0.3, 7.35, 7.95, FG_FRAME, FG_MT);
    arcRect((ph - w + 1) * D, (ph + w - 1) * D, FG_R + 0.06, 12.4, 14.3, FG_TRIM);
    arcRect((ph - w + 3) * D, (ph + w - 3) * D, FG_R + 0.1, 12.6, 14.1, FG_GLASS, GL);
  }
  prism(m, c.x, c.z, FG_YR, FG_YT + 7.5, 0.05, 4, Rgb{0.8, 0.8, 0.8}, FG_MT);
  prism(m, c.x, c.z, FG_YT + 7.5, FG_YT + 7.7, 0.1, 6, FG_GOLD, FG_MT);

  if (place) copyPlaced(out, m, place->c, place->s, place->tx, place->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:140 Temple Emanu-El colours and block helpers
inline const Rgb EM_WALL{0.91, 0.86, 0.776}, EM_TRIM{0.84, 0.78, 0.68}, EM_RECESS{0.7, 0.64, 0.56}, EM_DOME{0.663, 0.376, 0.247}, EM_RIB{0.8, 0.55, 0.42}, EM_TILE{0.612, 0.322, 0.212}, EM_GLASS{0.15, 0.16, 0.19}, EM_DOOR{0.12, 0.11, 0.1};
inline const Ring& EMANU_RING() { static const Ring r{{8.2, 41.5}, {0.3, 41.6}, {0.3, 34.0}, {0.0, 34.0}, {0.0, -2.1}, {0.4, -2.1}, {0.4, -17.1},
  {-26.6, -17.1}, {-26.6, -16.3}, {-36.2, -16.3}, {-36.2, -17.0}, {-36.7, -17.0}, {-36.6, -36.6}, {-36.1, -37.2},
  {-36.1, -43.9}, {36.3, -43.9}, {36.2, -2.3}, {36.6, -2.3}, {36.7, 4.1}, {36.3, 4.2}, {36.4, 41.3}, {27.9, 41.4},
  {27.9, 43.8}, {8.2, 43.9}}; return r; }
// notable.ts:42 emanuElPlace (with emanuElPlaceLoose as the edge fit)
inline std::optional<RzT> emanuElPlace(const std::optional<Ring>& ring) { return edgeFit(EMANU_RING(), ring); }

// notable.ts:160
inline void emBlock(MeshBuilder& m, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag = NAN) {
  if (std::isnan(tag)) tag = surfaceTag("stucco");
  box(m, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, std::abs(x1 - x0) / 2, std::abs(y1 - y0) / 2, std::abs(z1 - z0) / 2, c, tag);
}
// notable.ts:165
inline void emHip(MeshBuilder& m, double x0, double x1, double z0, double z1, double y0, double h, double ix, double iz, const Rgb& c = EM_TILE) {
  const double TL = surfaceTag("tile");
  const double y1 = y0 + h;
  const double a = x0 + ix, b = x1 - ix, p = z0 + iz, q = z1 - iz;
  m.quad({{V3{x0, y0, z0}, V3{x1, y0, z0}, V3{b, y1, p}, V3{a, y1, p}}}, V3{0, iz / jsMax(h, 0.01), -1}, UVN, c, TL);
  m.quad({{V3{x1, y0, z1}, V3{x0, y0, z1}, V3{a, y1, q}, V3{b, y1, q}}}, V3{0, iz / jsMax(h, 0.01), 1}, UVN, c, TL);
  m.quad({{V3{x0, y0, z1}, V3{x0, y0, z0}, V3{a, y1, p}, V3{a, y1, q}}}, V3{-1, ix / jsMax(h, 0.01), 0}, UVN, c, TL);
  m.quad({{V3{x1, y0, z0}, V3{x1, y0, z1}, V3{b, y1, q}, V3{b, y1, p}}}, V3{1, ix / jsMax(h, 0.01), 0}, UVN, c, TL);
  if (b - a > 0.01 && q - p > 0.01) m.quad({{V3{a, y1, p}, V3{b, y1, p}, V3{b, y1, q}, V3{a, y1, q}}}, V3{0, 1, 0}, UVN, c, TL);
}
// notable.ts:196
inline void emRow(MeshBuilder& m, const P2& a, const P2& b, double nx, double nz, double y0, double spring, double halfW, double rise, double bay, const Rgb& c = EM_GLASS, double tag = NAN) {
  if (std::isnan(tag)) tag = surfaceTag("glass");
  const double L = jsHypot2(b.x - a.x, b.z - a.z);
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double k = jsMax(1, std::floor(L / bay));
  for (int i = 0; i < k; i++) {
    const double u = (L * (i + 0.5)) / k;
    emOpening(m, a.x + tx * u, a.z + tz * u, tx, tz, nx, nz, y0, spring, halfW, rise, c, tag);
  }
}
// notable.ts:208
inline void emCornice(MeshBuilder& m, double x0, double x1, double z0, double z1, double y, bool blocks = true) {
  const double TC = surfaceTag("terracotta");
  emBlock(m, x0 - 0.35, x1 + 0.35, z0 - 0.35, z1 + 0.35, y - 0.45, y, EM_TRIM);
  if (!blocks) return;
  struct Ed { P2 a, b; double nx, nz; };
  const Ed edges[4] = {{{x0, z0}, {x1, z0}, 0, -1}, {{x1, z0}, {x1, z1}, 1, 0}, {{x1, z1}, {x0, z1}, 0, 1}, {{x0, z1}, {x0, z0}, -1, 0}};
  for (const Ed& e : edges) {
    const double L = jsHypot2(e.b.x - e.a.x, e.b.z - e.a.z);
    const double tx = (e.b.x - e.a.x) / L, tz = (e.b.z - e.a.z) / L;
    const double k = jsMax(2, jsRound(L / 1.6));
    for (int i = 0; i < k; i++) {
      const double u = (L * (i + 0.5)) / k;
      emOpening(m, e.a.x + tx * u, e.a.z + tz * u, tx, tz, e.nx, e.nz, y - 1.05, y - 0.45, 0.28, 0, EM_RECESS, TC, 0.18);
    }
  }
}
// notable.ts:233
inline void emArm(MeshBuilder& m, const P2& O, double nx, double nz, double L, bool portal) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass"), TC = surfaceTag("terracotta");
  const double hw = 11, eave = 18, ridge = 25;
  const double tx = -nz, tz = nx;
  auto P = [&](double u, double v, double y) -> V3 { return {O.x + tx * u + nx * v, y, O.z + tz * u + nz * v}; };
  auto N = [&](double nu, double ny, double nv) -> V3 { return {tx * nu + nx * nv, ny, tz * nu + nz * nv}; };
  auto lbox = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& c) {
    const V3 a = P(u0, v0, y0), b = P(u1, v1, y1);
    emBlock(m, jsMin(a[0], b[0]), jsMax(a[0], b[0]), jsMin(a[2], b[2]), jsMax(a[2], b[2]), y0, y1, c, ST);
  };
  auto cbox = [&](double u, double v, double y, double hu, double hv, double hy, const Rgb& c, double tag) {
    const V3 p = P(u, v, y);
    box(m, p[0], p[1], p[2], std::abs(tx) * hu + std::abs(nx) * hv, hy, std::abs(tz) * hu + std::abs(nz) * hv, c, tag);
  };
  lbox(-hw, hw, 0, L, 0, eave, EM_WALL);
  lbox(-hw - 0.3, hw + 0.3, 0, L + 0.3, eave - 0.5, eave + 0.1, EM_TRIM);
  const double g = L + 0.05;
  m.quad({{P(-hw, g, eave), P(hw, g, eave), P(0, g, ridge - 0.3), P(0, g, ridge - 0.3)}}, N(0, 0, 1), UVN, EM_WALL, ST);
  const double ov = 0.6, e0 = eave - 0.25;
  const double slope = (ridge - e0) / (hw + ov);
  for (int sd : {-1, 1}) {
    m.quad({{P(sd * (hw + ov), 0, e0), P(sd * (hw + ov), L + ov, e0), P(0, L + ov, ridge), P(0, 0, ridge)}}, N(sd * slope, 1, 0), UVN, EM_TILE, TL);
    m.quad({{P(sd * (hw + ov), L + ov, e0 - 0.45), P(0, L + ov, ridge - 0.45), P(0, L + ov, ridge), P(sd * (hw + ov), L + ov, e0)}}, N(0, 0, 1), UVN, EM_TRIM, ST);
    for (int i = 0; i < 7; i++) {
      const double f = (i + 0.5) / 7;
      cbox(sd * hw * (1 - f), L + 0.25, eave + (ridge - 0.9 - eave) * f - 0.5, 0.32, 0.32, 0.32, EM_TRIM, TC);
    }
  }
  const double pl = L + 0.06;
  const V3 F = P(0, pl, 0);
  if (!portal) {
    emOpening(m, F[0], F[2], tx, tz, nx, nz, 4.5, 11, 6.2, 6.2, EM_RECESS, ST, 0, 12);
    emOpening(m, F[0], F[2], tx, tz, nx, nz, 5.6, 11.2, 5.1, 5.1, EM_GLASS, GL, 0.08, 12);
    for (double u : {-2.6, 0.0, 2.6}) cbox(u, pl + 0.12, 10.2, 0.16, 0.08, 4.6, EM_WALL, ST);
    for (double y : {8.2, 11.2, 14.0}) cbox(0, pl + 0.12, y, y < 11.5 ? 5.1 : 4.2, 0.08, 0.13, EM_WALL, ST);
    emOpening(m, F[0], F[2], tx, tz, nx, nz, 0, 2.6, 1.2, 1.2, EM_DOOR, ST);
    for (double u : {-7.5, 7.5}) {
      const V3 c = P(u, pl, 0);
      emOpening(m, c[0], c[2], tx, tz, nx, nz, 3.0, 5.0, 0.55, 0, EM_GLASS, GL);
    }
  } else {
    emOpening(m, F[0], F[2], tx, tz, nx, nz, 0, 10.6, 7.2, 7.0, EM_RECESS, ST, 0, 12);
    emOpening(m, F[0], F[2], tx, tz, nx, nz, 9.6, 12.2, 4.8, 3.6, EM_GLASS, GL, 0.08, 10);
    for (double u : {-2.4, 0.0, 2.4}) cbox(u, pl + 0.14, 13.1, 0.13, 0.08, u == 0 ? 2.6 : 1.9, EM_WALL, ST);
    cbox(0, pl - 0.4, 4.6, 4.4, 0.9, 4.6, EM_WALL, ST);
    const double gl = pl + 0.55;
    m.quad({{P(-4.6, gl, 9.2), P(4.6, gl, 9.2), P(0, gl, 11), P(0, gl, 11)}}, N(0, 0, 1), UVN, EM_TRIM, ST);
    for (double u : {-2.9, 0.0, 2.9}) {
      const V3 d = P(u, pl + 0.5, 0);
      emOpening(m, d[0], d[2], tx, tz, nx, nz, 0.4, u == 0 ? 4.6 : 3.8, u == 0 ? 1.3 : 0.9, u == 0 ? 1.3 : 0.9, EM_DOOR, GL);
    }
    lbox(-6.5, 6.5, L, L + 1.6, 0, 0.45, EM_TRIM);
  }
}

// notable.ts:324
inline void templeEmanuEl(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass"), TC = surfaceTag("terracotta");
  MeshBuilder m;
  const P2 O{18.7, 15.6};

  emBlock(m, 0.4, 36.4, -2.1, 33.4, 0, 18, EM_WALL);
  emCornice(m, 0.4, 36.4, -2.1, 33.4, 18, false);
  emArm(m, O, 0, -1, O.z + 13.9, true);
  emArm(m, O, 1, 0, 36.4 - O.x, false);
  emArm(m, O, -1, 0, O.x - 0.3, false);
  emArm(m, O, 0, 1, 41.4 - O.z, false);
  for (const std::array<double, 2>& xx : {std::array<double, 2>{0.3, 7.7}, {29.7, 36.4}}) {
    emBlock(m, xx[0], xx[1], 33.4, 41.4, 0, 14, EM_WALL);
    emCornice(m, xx[0], xx[1], 33.4, 41.4, 14);
  }
  emBlock(m, 8.2, 27.9, 41.4, 43.9, 0, 10, EM_WALL);
  emHip(m, 7.9, 28.2, 41.2, 44.2, 10, 1.2, 1.5, 1.5);
  emRow(m, P2{0.4, -2.1}, P2{7.7, -2.1}, 0, -1, 3, 7, 0.6, 0.6, 3.6);
  emRow(m, P2{29.7, -2.1}, P2{36.4, -2.1}, 0, -1, 3, 7, 0.6, 0.6, 3.4);
  emRow(m, P2{36.4, -2.1}, P2{36.4, 4.6}, 1, 0, 3, 7, 0.6, 0.6, 3.4);
  emRow(m, P2{36.4, 26.6}, P2{36.4, 33.4}, 1, 0, 3, 7, 0.6, 0.6, 3.4);

  for (int sx : {-1, 1}) {
    for (int sz : {-1, 1}) {
      const P2 a{O.x + sx * 14.3, O.z + sz * 14.3};
      emBlock(m, a.x - 3.2, a.x + 3.2, a.z - 3.2, a.z + 3.2, 17, 22.5, EM_WALL);
      emHip(m, a.x - 3.5, a.x + 3.5, a.z - 3.5, a.z + 3.5, 22.5, 1.1, 3.5, 3.5);
      const P2 b{O.x + sx * 11.2, O.z + sz * 11.2};
      emBlock(m, b.x - 2.6, b.x + 2.6, b.z - 2.6, b.z + 2.6, 18, 27.2, EM_WALL);
      emHip(m, b.x - 2.85, b.x + 2.85, b.z - 2.85, b.z + 2.85, 27.2, 0.9, 2.85, 2.85);
    }
  }

  prism(m, O.x, O.z, 18, 29.4, 15, 16, EM_WALL, ST);
  prism(m, O.x, O.z, 29.0, 29.6, 15.35, 16, EM_TRIM, ST);
  prism(m, O.x, O.z, 29.6, 35.6, 12.4, 16, EM_WALL, ST);
  for (int i = 0; i < 16; i++) {
    const double a = ((i + 0.5) / 16) * M_PI * 2;
    boxAlong(m, O.x + jsSin(a) * 12.9, 33.0, O.z + jsCos(a) * 12.9, 0.6, 3.4, 0.85, a, EM_WALL, ST);
    const double w = ((double)i / 16) * M_PI * 2;
    const double r = 12.4 * jsCos(M_PI / 16);
    const double cx = O.x + jsSin(w) * r, cz = O.z + jsCos(w) * r;
    const double tx = jsCos(w), tz = -jsSin(w);
    emOpening(m, cx, cz, tx, tz, jsSin(w), jsCos(w), 31.0, 33.4, 1.6, 1.6, EM_GLASS, GL);
    emOpening(m, cx, cz, tx, tz, jsSin(w), jsCos(w), 29.9, 30.9, 1.6, 0, EM_TILE, TC, 0.12);
  }
  prism(m, O.x, O.z, 35.6, 36.1, 13.2, 16, EM_TRIM, ST);
  const double R = 12.6, H = 8.9, y0 = 36.1;
  const int courses = 7, sides = 24;
  for (int k = 0; k < courses; k++) {
    const double a0 = ((double)k / courses) * (M_PI / 2), a1 = ((double)(k + 1) / courses) * (M_PI / 2);
    prism(m, O.x, O.z, y0 + H * jsSin(a0), y0 + H * jsSin(a1), R * jsCos(a0), sides, EM_DOME, TL, jsMax(0.01, R * jsCos(a1)), k == courses - 1);
  }
  for (int i = 0; i < sides; i++) {
    const double a = ((double)i / sides) * M_PI * 2;
    for (int k = 0; k < courses - 1; k++) {
      const double p0 = ((double)k / courses) * (M_PI / 2), p1 = ((double)(k + 1) / courses) * (M_PI / 2);
      auto at = [&](double da, double p) -> V3 {
        const double rr = R * 1.012 * jsCos(p);
        return {O.x + jsSin(a + da) * rr, y0 + H * 1.012 * jsSin(p), O.z + jsCos(a + da) * rr};
      };
      const double w0 = 0.22 / jsMax(0.2, R * jsCos(p0)), w1 = 0.22 / jsMax(0.2, R * jsCos(p1));
      m.quad({{at(-w0, p0), at(w0, p0), at(w1, p1), at(-w1, p1)}}, V3{jsSin(a), 0.6, jsCos(a)}, UVN, EM_RIB, TL);
    }
  }
  prism(m, O.x, O.z, y0 + H - 0.1, y0 + H + 0.15, 1.0, 8, EM_TRIM, ST);

  emBlock(m, 0.4, 9.6, -34, -2.1, 0, 12, EM_WALL);
  emCornice(m, 0.4, 9.6, -34, -2.1, 12);
  emHip(m, 0.05, 9.95, -34.35, -1.9, 12, 2.6, 4.6, 4.6);
  emRow(m, P2{0.4, -2.1}, P2{0.4, -17.1}, -1, 0, 6.5, 9.0, 0.6, 0, 3.2);
  emBlock(m, 0.4, 11.4, -43.9, -34, 0, 17, EM_WALL);
  emCornice(m, 0.4, 11.4, -43.9, -34, 17);
  emHip(m, 0.05, 11.75, -44.25, -33.65, 17, 2.2, 5.85, 3.4);
  emOpening(m, 5.9, -43.9, 1, 0, 0, -1, 0, 9.4, 4.5, 4.5, EM_TRIM, ST, 0, 10);
  emOpening(m, 5.9, -43.9, 1, 0, 0, -1, 0, 9.4, 3.8, 3.8, EM_RECESS, ST, 0.08, 10);
  emOpening(m, 5.9, -43.9, 1, 0, 0, -1, 0, 6.0, 1.8, 1.8, EM_DOOR, GL, 0.12, 8);
  emBlock(m, 26.8, 36.3, -43.9, -2.1, 0, 12.5, EM_WALL);
  emCornice(m, 26.8, 36.3, -43.9, -2.1, 12.5);
  emHip(m, 26.45, 36.65, -44.25, -1.75, 12.5, 2.6, 5.1, 5.1);
  emRow(m, P2{26.8, -43.9}, P2{36.3, -43.9}, 0, -1, 0, 3.4, 1.4, 1.4, 3.1, EM_RECESS, ST);
  emRow(m, P2{26.8, -43.9}, P2{36.3, -43.9}, 0, -1, 7.5, 10, 0.55, 0, 3.1);
  emRow(m, P2{36.3, -43.9}, P2{36.3, -2.1}, 1, 0, 1.4, 4.2, 0.55, 0.55, 7);
  emRow(m, P2{36.3, -43.9}, P2{36.3, -2.1}, 1, 0, 7.5, 10, 0.55, 0, 7);

  for (const std::array<double, 3>& cl : {std::array<double, 3>{9.6, 12.6, 1}, {23.8, 26.8, -1}}) {
    const double x0 = cl[0], x1 = cl[1], nx = cl[2];
    emBlock(m, x0, x1, -34.3, -13.9, 0, 5.2, EM_WALL);
    emHip(m, x0 - 0.2, x1 + 0.2, -34.5, -13.7, 5.2, 0.9, 1.6, 0);
    const double xf = nx > 0 ? x1 : x0;
    emRow(m, P2{xf, -34.3}, P2{xf, -13.9}, nx, 0, 0, 2.9, 1.25, 1.25, 4.0, EM_RECESS, ST);
  }
  for (double x : {11.1, 26.3}) {
    emBlock(m, x - 1.4, x + 1.4, -16.3, -13.4, 0, 7.6, EM_WALL);
    prism(m, x, -14.9, 7.6, 9.6, 1.1, 8, EM_TRIM, ST);
    prism(m, x, -14.9, 9.6, 10.8, 1.25, 8, EM_TRIM, ST, 0.15);
  }
  {
    const double z0 = -43.9, z1 = -43.1, x0 = 11.4, x1 = 26.8, top = 8.6, spring = 5.4;
    const int bays = 3; const double pier = 1.1;
    const double bay = (x1 - x0 - pier) / bays;
    const double hw = (bay - pier) / 2;
    const double crown = spring + hw;
    for (int i = 0; i <= bays; i++) {
      const double px = x0 + pier / 2 + i * bay;
      emBlock(m, px - pier / 2, px + pier / 2, z0, z1, 0, spring, EM_WALL);
    }
    emBlock(m, x0, x1, z0, z1, crown, top, EM_WALL);
    emBlock(m, x0 - 0.15, x1 + 0.15, z0 - 0.15, z1 + 0.15, top, top + 0.3, EM_TRIM);
    const int seg = 6;
    for (int i = 0; i < bays; i++) {
      const double cx = x0 + pier / 2 + (i + 0.5) * bay;
      for (int k = 0; k < seg; k++) {
        const double a0 = M_PI * ((double)k / seg), a1 = M_PI * ((double)(k + 1) / seg);
        const double xa = cx - hw * jsCos(a0), xb = cx - hw * jsCos(a1);
        const double ya = spring + hw * jsSin(a0), yb = spring + hw * jsSin(a1);
        m.quad({{V3{xa, ya, z0}, V3{xb, yb, z0}, V3{xb, crown, z0}, V3{xa, crown, z0}}}, V3{0, 0, -1}, UVN, EM_WALL, ST);
        m.quad({{V3{xa, ya, z1}, V3{xb, yb, z1}, V3{xb, crown, z1}, V3{xa, crown, z1}}}, V3{0, 0, 1}, UVN, EM_WALL, ST);
        const double am = (a0 + a1) / 2;
        m.quad({{V3{xa, ya, z0}, V3{xb, yb, z0}, V3{xb, yb, z1}, V3{xa, ya, z1}}}, V3{jsCos(am), -jsSin(am), 0}, UVN, EM_TRIM, ST);
      }
    }
  }

  emBlock(m, -36.6, 0.4, -43.9, -17.1, 0, 15, EM_WALL);
  emCornice(m, -36.6, 0.4, -43.9, -17.1, 15);
  emHip(m, -37.0, 0.75, -44.3, -16.7, 15, 3.6, 13.5, 13.5);
  emBlock(m, -13.6, -12.0, -20.6, -18.6, 15, 21.8, EM_WALL);
  emBlock(m, -13.8, -11.8, -20.8, -18.4, 21.8, 22.2, EM_TRIM);
  struct Wr { P2 a, b; double nx, nz; };
  for (const Wr& e : {Wr{{-36.6, -43.9}, {0.4, -43.9}, 0, -1}, Wr{{-36.6, -17.1}, {-36.6, -43.9}, -1, 0}, Wr{{0.4, -17.1}, {-36.6, -17.1}, 0, 1}}) {
    emRow(m, e.a, e.b, e.nx, e.nz, 1.2, 4.6, 1.2, 1.2, 5.3);
    emRow(m, e.a, e.b, e.nx, e.nz, 7.4, 12.2, 0.45, 0, 2.65);
  }

  const std::optional<RzT> t = emanuElPlace(fit.ring);
  if (t) copyPlaced(out, m, t->c, t->s, t->tx, t->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:1972 Whittier Mansion colours
inline const Rgb WH_WALL{0.847, 0.749, 0.431}, WH_TRIM{0.9, 0.82, 0.58}, WH_STONE{0.541, 0.29, 0.227}, WH_STONE_LT{0.63, 0.37, 0.3}, WH_BASE{0.8, 0.74, 0.63}, WH_ROOF{0.58, 0.28, 0.2},
  WH_BRICK{0.5, 0.3, 0.24}, WH_CAP{0.36, 0.47, 0.42}, WH_GLASS{0.14, 0.16, 0.19}, WH_FRAME{0.93, 0.88, 0.72}, WH_DEEP{0.2, 0.15, 0.11};

// notable.ts:2003
inline void whittierMansion_2090_Jackson(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass"), AS = surfaceTag("ashlar"), BK = surfaceTag("brick"), CU = surfaceTag("copper");
  MeshBuilder m;
  using Q4 = std::array<V3, 4>;
  auto Q = [&](const Q4& p, const V3& n, const Rgb& c, double tag) { m.quad(p, n, UVN, c, tag); };
  auto bx = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& c, double tag = NAN) { emBlock(m, u0, u1, v0, v1, y0, y1, c, std::isnan(tag) ? ST : tag); };
  const double yE = 13.85;
  const double ROOF_H = 5.4;
  auto head = [](double nx, double nz) { return jsAtan2(nx, nz); };

  auto win = [&](double px, double pz, double nx, double nz, double y0, double y1, double hw, bool arch = false, bool sill = true) {
    const double tx = -nz, tz = nx;
    const double rise = arch ? hw : 0;
    emOpening(m, px, pz, tx, tz, nx, nz, y0 - 0.12, y1 + (arch ? 0 : 0.12), hw + 0.16, rise != 0 ? rise + 0.16 : 0, WH_TRIM, ST, 0.04, 6);
    emOpening(m, px, pz, tx, tz, nx, nz, y0, y1, hw, rise, WH_GLASS, GL, 0.08, 6);
    emOpening(m, px, pz, tx, tz, nx, nz, y0, y1 + rise * 0.9, 0.035, 0, WH_FRAME, ST, 0.11);
    const double yt = y0 + (y1 - y0) * 0.66;
    emOpening(m, px, pz, tx, tz, nx, nz, yt, yt + 0.07, hw, 0, WH_FRAME, ST, 0.11);
    if (sill) boxAlong(m, px + nx * 0.12, y0 - 0.22, pz + nz * 0.12, hw + 0.3, 0.09, 0.12, head(nx, nz), WH_TRIM, ST);
  };

  const double U0 = -8.6, U1 = 8.8, VF = -9.6, VB = 10.3, VR = 12.3, UN = -4.5;
  bx(U0 - 0.15, U1 + 0.15, VF - 0.15, VB + 0.15, -3, 3.0, WH_BASE);
  bx(UN - 0.15, U1 + 0.15, VB, VR + 0.15, -3, 3.0, WH_BASE);
  bx(U0 - 0.15, U1 + 0.15, VF - 0.2, VB + 0.2, 2.9, 3.15, WH_TRIM);
  bx(U0, U1, VF, VB, 3.0, yE, WH_WALL);
  bx(UN, U1, VB, VR, 3.0, yE, WH_WALL);
  for (const std::array<double, 3>& c3 : {std::array<double, 3>{7.2, 7.55, 0.2}, {12.55, 13.2, 0.14}, {13.2, 13.85, 0.5}}) {
    const double y0 = c3[0], y1 = c3[1], d = c3[2];
    bx(-3.7, 4.6, VF - d, VF, y0, y1, WH_TRIM);
    bx(U0 - d, U0, -5.3, VB, y0, y1, WH_TRIM);
    bx(U1, U1 + d, -5.5, VR, y0, y1, WH_TRIM);
    bx(UN, U1 + d, VR, VR + d, y0, y1, WH_TRIM);
    bx(U0 - d, UN, VB, VB + d, y0, y1, WH_TRIM);
  }
  for (double v = -4.8; v < 10; v += 0.7) Q({{V3{U0 - 0.145, 13.0, v}, V3{U0 - 0.145, 13.0, v + 0.18}, V3{U0 - 0.145, 13.5, v + 0.18}, V3{U0 - 0.145, 13.5, v}}}, V3{-1, 0, 0}, WH_DEEP, ST);
  for (double v = -5; v < 12; v += 0.7) Q({{V3{U1 + 0.145, 13.0, v}, V3{U1 + 0.145, 13.0, v + 0.18}, V3{U1 + 0.145, 13.5, v + 0.18}, V3{U1 + 0.145, 13.5, v}}}, V3{1, 0, 0}, WH_DEEP, ST);

  auto facade = [&](double ax, double az, double tx, double tz, double u0, double u1, double gPitch, double sPitch) {
    const double nx = tz, nz = -tx;
    const double hd = head(nx, nz);
    const double kg = jsMax(1, std::floor((u1 - u0) / gPitch)), ks = jsMax(1, std::floor((u1 - u0) / sPitch));
    for (int i = 0; i < kg; i++) {
      const double u = u0 + ((u1 - u0) * (i + 0.5)) / kg;
      const double px = ax + tx * u, pz = az + tz * u;
      win(px, pz, nx, nz, 3.9, 6.5, 0.55);
      boxAlong(m, px + nx * 0.2, 6.85, pz + nz * 0.2, 0.9, 0.12, 0.2, hd, WH_TRIM, ST);
      emOpening(m, px, pz, tx, tz, nx, nz, 0.7, 2.2, 0.5, 0, WH_GLASS, GL, 0.2);
    }
    for (int i = 0; i < ks; i++) {
      const double u = u0 + ((u1 - u0) * (i + 0.5)) / ks;
      win(ax + tx * u, az + tz * u, nx, nz, 8.4, 10.3, 0.46, true, false);
    }
    for (int i = 0; i <= ks; i++) {
      const double u = u0 + ((u1 - u0) * i) / ks;
      boxAlong(m, ax + tx * u + nx * 0.08, 10.1, az + tz * u + nz * 0.08, 0.17, 2.5, 0.08, hd, WH_TRIM, ST);
    }
  };
  facade(U0, VB, 0, -1, 0.9, 15.0, 3.7, 2.15);
  facade(U1, -5.5, 0, 1, 0.9, 17.3, 3.7, 2.4);
  facade(U1, VR, -1, 0, 0.7, 12.7, 4.2, 2.6);
  facade(UN, VB, -1, 0, 0.5, 3.6, 3.5, 3.5);

  auto tower = [&](double cx, double cz, double r, double k, const std::vector<double>& angles) {
    prism(m, cx, cz, -3, 3.0, r + 0.15, 20, WH_BASE, ST, r + 0.15, false);
    prism(m, cx, cz, 2.9, 3.2, r + 0.28, 20, WH_STONE_LT, AS);
    prism(m, cx, cz, 3.2, 13.4, r, 20, WH_STONE, AS, r, false);
    for (const std::array<double, 2>& yy : {std::array<double, 2>{7.0, 7.4}, {11.1, 11.5}}) prism(m, cx, cz, yy[0], yy[1], r + 0.17, 20, WH_STONE_LT, AS);
    prism(m, cx, cz, 13.0, 13.4, r + 0.14, 20, WH_STONE_LT, AS, r + 0.14, false);
    prism(m, cx, cz, 13.4, 13.9, r + 0.4, 20, WH_STONE_LT, AS);
    const std::array<std::array<double, 3>, 4> rings{{{13.9, 14.55, 0.95}, {14.55, 15.2, 0.7}, {15.2, 15.8, 0.38}, {15.8, 16.25, 0.07}}};
    double rr = r + 0.15;
    for (const auto& rg : rings) {
      const double y0 = rg[0], y1 = rg[1], f = rg[2];
      const double y0k = 13.9 + (y0 - 13.9) * k, y1k = 13.9 + (y1 - 13.9) * k;
      prism(m, cx, cz, y0k, y1k, rr, 20, WH_ROOF, TL, r * f, false);
      rr = r * f;
    }
    prism(m, cx, cz, 13.9 + 2.35 * k, 13.9 + 3.25 * k, 0.08, 4, WH_CAP, CU);
    for (double a : angles) {
      const double rad = (a * M_PI) / 180;
      const double px = cx + jsCos(rad) * (r + 0.06), pz = cz + jsSin(rad) * (r + 0.06);
      const double nx = jsCos(rad), nz = jsSin(rad);
      win(px, pz, nx, nz, 3.9, 6.5, 0.46);
      win(px, pz, nx, nz, 8.1, 10.6, 0.46);
      win(px, pz, nx, nz, 11.9, 13.0, 0.34, false, false);
    }
  };
  tower(-6.2, -8.0, 3.0, 1.0, {-165, -135, -105, -75});
  tower(6.6, -8.0, 2.7, 0.9, {-100, -72, -44, -16});

  const double UC = 0.4;
  for (double u : {-2.95, -0.7, 1.5, 3.75}) boxAlong(m, u, 10.1, VF - 0.08, 0.17, 2.5, 0.08, M_PI, WH_TRIM, ST);
  for (double u : {-1.8, UC, 2.6}) win(u, VF, 0, -1, 8.4, 10.3, 0.5, true, false);
  Q({{V3{-3.0, 3.1, VF - 0.04}, V3{3.6, 3.1, VF - 0.04}, V3{3.6, 7.0, VF - 0.04}, V3{-3.0, 7.0, VF - 0.04}}}, V3{0, 0, -1}, WH_DEEP, ST);
  emOpening(m, UC, VF - 0.05, 1, 0, 0, -1, 3.1, 5.2, 1.0, 1.0, WH_TRIM, ST, 0.02, 8);
  emOpening(m, UC, VF - 0.05, 1, 0, 0, -1, 3.1, 5.2, 0.8, 0.8, WH_GLASS, GL, 0.05, 8);
  for (double u : {-1.7, 2.5}) emOpening(m, u, VF - 0.05, 1, 0, 0, -1, 3.9, 6.2, 0.5, 0, WH_GLASS, GL, 0.05);
  const double GL0 = UC - 4.3, GL1 = UC + 4.3, YR = yE + 3.7, VG = VF - 0.15;
  Q({{V3{GL0, yE, VG}, V3{GL1, yE, VG}, V3{UC, YR, VG}, V3{UC, YR, VG}}}, V3{0, 0, -1}, WH_WALL, ST);
  for (int s : {-1, 1}) {
    const double ue = UC + s * 4.45, ux = UC + s * 0.05;
    Q({{V3{ue, yE - 0.1, VF - 0.55}, V3{ux, YR + 0.12, VF - 0.55}, V3{ux, YR + 0.62, VF - 0.55}, V3{ue + s * 0.15, yE + 0.45, VF - 0.55}}}, V3{0, 0, -1}, WH_TRIM, ST);
    Q({{V3{UC + s * 4.55, yE - 0.1, VF - 0.55}, V3{UC, YR + 0.45, VF - 0.55}, V3{UC, YR + 0.45, VF + 6.5}, V3{UC + s * 4.55, yE - 0.1, VF + 6.5}}}, V3{s * 0.63, 0.78, 0}, WH_ROOF, TL);
  }
  Q({{V3{UC - 4.55, yE - 0.1, VF - 0.55}, V3{UC + 4.55, yE - 0.1, VF - 0.55}, V3{UC + 4.55, yE + 0.35, VF - 0.55}, V3{UC - 4.55, yE + 0.35, VF - 0.55}}}, V3{0, 0, -1}, WH_TRIM, ST);
  for (double du : {-1.7, 0.0, 1.7}) win(UC + du, VG, 0, -1, 14.35, du == 0 ? 16.1 : 15.5, 0.36, false, false);
  bx(UC - 4.4, UC + 4.4, VF - 0.55, VF, yE - 0.05, yE + 0.4, WH_TRIM);

  bx(-3.2, 3.6, -13.4, VF, -3, 3.1, WH_BASE);
  bx(-1.2, 2.0, -14.5, -13.4, -3, 2.1, WH_BASE);
  bx(-1.2, 2.0, -13.95, -13.4, -3, 2.6, WH_BASE);
  struct Cl { double u, v; ColumnTier tier; };
  for (const Cl& c : {Cl{-2.65, -12.7, ColumnTier::mid}, Cl{-1.55, -12.7, ColumnTier::mid}, Cl{2.2, -12.7, ColumnTier::mid}, Cl{3.1, -12.7, ColumnTier::mid}, Cl{-2.65, -11.0, ColumnTier::far}, Cl{3.1, -11.0, ColumnTier::far}}) {
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = c.tier; co.tag = ST; co.heading = M_PI; co.trim = WH_FRAME;
    classicalColumn(m, c.u, c.v, 3.1, 7.0, 0.32, WH_TRIM, co);
  }
  bx(-3.4, 3.8, -13.7, VF, 7.0, 7.9, WH_TRIM);
  bx(-3.5, 3.9, -13.85, VF, 7.9, 8.1, WH_TRIM);
  auto balu = [&](double u0, double u1, double v0, double v1, double nx, double nz) {
    (void)nz;
    bx(u0, u1, v0, v1, 8.1, 8.3, WH_TRIM);
    bx(u0, u1, v0, v1, 8.3, 8.9, WH_FRAME);
    bx(u0 - (nx != 0 ? 0 : 0.03), u1 + (nx != 0 ? 0 : 0.03), v0 - (nx != 0 ? 0.03 : 0), v1 + (nx != 0 ? 0.03 : 0), 8.9, 9.1, WH_TRIM);
    const double L = nx != 0 ? v1 - v0 : u1 - u0, k = std::floor(L / 0.34);
    for (int i = 0; i < k; i++) {
      const double t = ((i + 0.5) / k) * L;
      if (nx != 0) { const double xx = (nx > 0 ? u1 : u0) + nx * 0.01; Q({{V3{xx, 8.3, v0 + t - 0.06}, V3{xx, 8.3, v0 + t + 0.06}, V3{xx, 8.9, v0 + t + 0.06}, V3{xx, 8.9, v0 + t - 0.06}}}, V3{nx, 0, 0}, WH_DEEP, ST); }
      else Q({{V3{u0 + t - 0.06, 8.3, v0 - 0.01}, V3{u0 + t + 0.06, 8.3, v0 - 0.01}, V3{u0 + t + 0.06, 8.9, v0 - 0.01}, V3{u0 + t - 0.06, 8.9, v0 - 0.01}}}, V3{0, 0, -1}, WH_DEEP, ST);
    }
  };
  balu(-3.4, 3.8, -13.75, -13.6, 0, -1);
  balu(-3.4, -3.25, -13.6, VF, -1, 0);
  balu(3.65, 3.8, -13.6, VF, 1, 0);

  emHip(m, U0 - 0.5, U1 + 0.5, VF - 0.5, VR + 0.5, yE, ROOF_H, 7.4, 7.0, WH_ROOF);
  auto slopeY = [&](double d) { return yE + (d * ROOF_H) / 7.4; };
  auto dormer = [&](double px, double pz, double nx, double nz, double yb) {
    const double tx = -nz, tz = nx;
    auto P = [&](double t, double d, double y) -> V3 { return {px + tx * t - nx * d, y, pz + tz * t - nz * d}; };
    boxAlong(m, px - nx * 0.8, yb + 0.85, pz - nz * 0.8, 0.9, 0.85, 0.8, head(nx, nz), WH_WALL, ST);
    emOpening(m, px, pz, tx, tz, nx, nz, yb + 0.35, yb + 1.45, 0.45, 0, WH_GLASS, GL, 0.04);
    const double yt = yb + 1.7;
    for (int s : {-1, 1}) Q({{P(s * 1.05, -0.15, yt), P(0, -0.15, yt + 0.8), P(0, 1.7, yt + 0.8), P(s * 1.05, 1.7, yt)}}, V3{tx * s * -0.6, 0.8, tz * s * -0.6}, WH_ROOF, TL);
    Q({{P(-0.9, 0, yt), P(0.9, 0, yt), P(0, 0, yt + 0.75), P(0, 0, yt + 0.75)}}, V3{nx, 0, nz}, WH_WALL, ST);
  };
  for (double v : {-3.0, 1.5, 6.0}) {
    dormer(U0 + 2.7, v, -1, 0, slopeY(U0 + 2.7 - (U0 - 0.5)) - 0.05);
    dormer(U1 - 2.7, v, 1, 0, slopeY(U1 + 0.5 - (U1 - 2.7)) - 0.05);
  }
  for (const std::array<double, 3>& c3 : {std::array<double, 3>{-6.6, -4.2, 21.0}, {3.9, -3.6, 21.6}, {-2.8, 7.6, 20.6}, {5.9, 9.6, 20.2}, {0.4, 2.4, 21.0}}) {
    const double u = c3[0], v = c3[1], top = c3[2];
    bx(u - 0.65, u + 0.65, v - 0.5, v + 0.5, 14.4, top, WH_BRICK, BK);
    bx(u - 0.8, u + 0.8, v - 0.65, v + 0.65, top, top + 0.25, WH_TRIM);
    bx(u - 0.6, u + 0.6, v - 0.45, v + 0.45, top + 0.25, top + 0.55, WH_CAP, CU);
  }

  const double th = (8.7 * M_PI) / 180;
  double tx = 0, tz = 0;
  if (fit.ring && fit.ring->size() >= 3) {
    double xa = -INFINITY, xi = INFINITY, za = -INFINITY, zi = INFINITY;
    for (const P2& p : *fit.ring) { xa = std::max(xa, p.x); xi = std::min(xi, p.x); za = std::max(za, p.z); zi = std::min(zi, p.z); }
    tx = (xa + xi) / 2;
    tz = (za + zi) / 2;
  }
  copyPlaced(out, m, jsCos(th), jsSin(th), tx, tz);
}

// notable.ts:5268 zinc apartments plan (evidence frame)
inline const Ring& ZA_OUT() { static const Ring r{{-53.1, -11.6}, {-47.2, -17.4}, {-44.2, -14.5}, {-41.8, -16.8}, {-43.1, -18.1}, {-40.8, -20.4}, {-42.6, -22.2},
  {-34.6, -30.0}, {-31.9, -34.1}, {-25.6, -39.2}, {-23.9, -42.1}, {-19.8, -44.6}, {-8.6, -57.3}, {-5.9, -59.0}, {-2.3, -59.0},
  {-0.0, -58.0}, {40.8, -15.5}, {50.0, -5.9}, {49.1, -5.0}, {51.6, -2.4}, {50.1, -0.3}, {14.4, 35.2}, {21.2, 42.0}, {18.7, 44.5},
  {36.6, 62.2}, {45.8, 72.5}, {47.7, 74.3}, {39.9, 82.0}, {3.1, 45.1}, {5.1, 43.2}, {-2.6, 35.5}, {35.6, -2.3}, {31.7, -6.1},
  {27.7, -10.2}, {-9.9, 27.0}, {-18.1, 18.9}, {-20.3, 21.1}}; return r; }
inline const Ring& ZA_HOLE() { static const Ring r{{-29.2, -3.8}, {-19.0, 6.6}, {6.7, -19.2}, {-3.8, -29.4}}; return r; }
inline const Rgb ZA_ZINC_A{0.52, 0.56, 0.57}, ZA_ZINC_B{0.45, 0.49, 0.5}, ZA_ZINC_C{0.57, 0.61, 0.62}, ZA_CAP{0.3, 0.32, 0.34}, ZA_BROWN{0.15, 0.085, 0.065}, ZA_FIN_A{0.24, 0.13, 0.095},
  ZA_FIN_B{0.2, 0.105, 0.08}, ZA_GLASS{0.17, 0.19, 0.22}, ZA_FRAME{0.88, 0.89, 0.9}, ZA_SHOP{0.34, 0.43, 0.48}, ZA_LINTEL{0.12, 0.13, 0.14}, ZA_CONC{0.6, 0.6, 0.58},
  ZA_SOFFIT{0.17, 0.18, 0.19}, ZA_GREY{0.62, 0.62, 0.6}, ZA_ROOF{0.36, 0.36, 0.37};
using ZaSec = std::pair<char, double>;
inline const std::vector<ZaSec>* zaSecs(int k) {
  static const std::map<int, std::vector<ZaSec>> M{
    {36, {{'b', 9.3}, {'z', 29.5}}}, {34, {{'z', 1}}}, {29, {{'z', 1}}}, {27, {{'z', 13.5}, {'b', 12}, {'z', 13.5}, {'b', 13}}},
    {26, {{'b', 1}}}, {20, {{'b', 20}, {'z', 15}, {'b', 15.3}}}, {15, {{'z', 12}, {'b', 28}, {'z', 18.9}}}, {16, {{'b', 1}}},
    {6, {{'z', 1}}}, {7, {{'c', 1}}}, {8, {{'c', 1}}}, {9, {{'c', 1}}}, {10, {{'c', 1}}}, {11, {{'c', 1}}}, {12, {{'c', 1}}}, {13, {{'c', 1}}}, {14, {{'c', 1}}},
    {30, {{'g', 1}}}, {31, {{'g', 1}}}, {32, {{'g', 1}}}, {33, {{'g', 1}}}};
  auto it = M.find(k);
  return it == M.end() ? nullptr : &it->second;
}

// notable.ts:5397
inline void zincApartments_8th_Brannan(MeshBuilder& out, const Fit& fit) {
  const double GL = surfaceTag("glass"), MTL = surfaceTag("metal"), CON = surfaceTag("concrete");
  MeshBuilder m;
  const double H = 22, G = 4.8, FL = 3.4, B = 0.9, GI = 2.2;
  const int NF = 5;
  using Q4 = std::array<V3, 4>;
  auto Q = [&](const Q4& p, const V3& n, const Rgb& col, double tag = 0) { m.quad(p, n, UVN, col, tag); };

  const int nO = (int)ZA_OUT().size();
  const double R0 = 7.5; const int NA = 10;
  Ring ring; std::vector<int> kind;
  for (int i = 1; i < nO; i++) { ring.push_back(ZA_OUT()[i]); kind.push_back(i); }
  {
    const P2 P0 = ZA_OUT()[0], Pm = ZA_OUT()[nO - 1], P1 = ZA_OUT()[1];
    const double l1 = jsHypot2(P0.x - Pm.x, P0.z - Pm.z), l2 = jsHypot2(P1.x - P0.x, P1.z - P0.z);
    const P2 d1{(P0.x - Pm.x) / l1, (P0.z - Pm.z) / l1}, d2{(P1.x - P0.x) / l2, (P1.z - P0.z) / l2};
    const P2 n1{d1.z, -d1.x}, n2{d2.z, -d2.x};
    const P2 T1{P0.x - d1.x * R0, P0.z - d1.z * R0};
    const P2 C{T1.x - n1.x * R0, T1.z - n1.z * R0};
    const double a1 = jsAtan2(n1.z, n1.x);
    double da = jsAtan2(n2.z, n2.x) - a1;
    da = std::fmod(std::fmod(da + M_PI, 2 * M_PI) + 2 * M_PI, 2 * M_PI) - M_PI;
    for (int k = 0; k <= NA; k++) {
      const double a = a1 + (da * k) / NA;
      ring.push_back({C.x + jsCos(a) * R0, C.z + jsSin(a) * R0});
      kind.push_back(k == NA ? 0 : 100 + k);
    }
  }
  Ring roofOuter;

  auto buildRing = [&](const Ring& rp, const std::vector<int>& kinds, bool hole, Ring& top) {
    const int N = (int)rp.size();
    struct Nr { double L, tx, tz, nx, nz; };
    std::vector<Nr> nrm;
    for (int i = 0; i < N; i++) {
      const P2 a = rp[i], b = rp[(i + 1) % N];
      const double L = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
      nrm.push_back({L, (b.x - a.x) / L, (b.z - a.z) / L, (b.z - a.z) / L, -(b.x - a.x) / L});
    }
    auto off = [&](int i, double d) -> P2 {
      const Nr a = nrm[(i + N - 1) % N], b = nrm[i % N];
      const double den = jsMax(0.25, 1 + a.nx * b.nx + a.nz * b.nz);
      return {rp[i % N].x - ((a.nx + b.nx) / den) * d, rp[i % N].z - ((a.nz + b.nz) / den) * d};
    };
    const double bIn = hole ? 0 : B;
    const double gIn = hole ? 0.35 : GI;
    auto at = [&](int i, double s, double d, double b = 0) -> P2 {
      const P2 p = off(i, d), q = off(i + 1, d);
      const Nr& e = nrm[i];
      return {p.x + (q.x - p.x) * s + e.nx * b, p.z + (q.z - p.z) * s + e.nz * b};
    };
    auto P3 = [](const P2& p, double y) -> V3 { return {p.x, y, p.z}; };
    struct Fr { P2 p; double tx, tz, nx, nz; };
    using Bf = std::function<double(double)>;
    auto frame = [&](int i, double s, const Bf& bf) -> Fr {
      const double e = 0.003;
      const P2 a = at(i, jsMax(0, s - e), bIn, bf(jsMax(0, s - e))), b = at(i, jsMin(1, s + e), bIn, bf(jsMin(1, s + e)));
      const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
      const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
      return {at(i, s, bIn, bf(s)), tx, tz, tz, -tx};
    };
    auto win = [&](const Fr& f, double y0, double y1, double hw, const Rgb& col, double tag, double proud) {
      const double cx = f.p.x + f.nx * proud, cz = f.p.z + f.nz * proud;
      Q({{V3{cx - f.tx * hw, y0, cz - f.tz * hw}, V3{cx + f.tx * hw, y0, cz + f.tz * hw}, V3{cx + f.tx * hw, y1, cz + f.tz * hw}, V3{cx - f.tx * hw, y1, cz - f.tz * hw}}}, V3{f.nx, 0, f.nz}, col, tag);
    };
    const Bf flat = [](double) { return 0.0; };

    for (int i = 0; i < N; i++) {
      const Nr& e = nrm[i];
      const int k = kinds[i];
      const double L = e.L;
      const int arcK = k >= 100 ? k - 100 : -1;
      std::vector<ZaSec> secs;
      if (arcK >= 0) secs = {{'a', 1}};
      else if (hole) secs = {{'g', 1}};
      else { const std::vector<ZaSec>* z = zaSecs(k); secs = z ? *z : std::vector<ZaSec>{{'p', 1}}; }
      double tot = 0;
      for (const ZaSec& x : secs) tot = tot + x.second;

      auto gl = [&](double a, double b) {
        const double bays = jsMax(1, jsRound(((b - a) * L) / 5.5));
        for (int j = 0; j < bays; j++) {
          const double s0 = a + ((b - a) * j) / bays, s1 = a + ((b - a) * (j + 1)) / bays;
          const P2 p0 = at(i, s0, gIn), p1 = at(i, s1, gIn);
          const V3 n3{e.nx, 0, e.nz};
          Q({{P3(p0, 0), P3(p1, 0), P3(p1, 0.35), P3(p0, 0.35)}}, n3, ZA_CONC, CON);
          Q({{P3(p0, 0.35), P3(p1, 0.35), P3(p1, G - 0.7), P3(p0, G - 0.7)}}, n3, ZA_SHOP, GL);
          Q({{P3(at(i, s0, gIn - 0.08), G - 0.7), P3(at(i, s1, gIn - 0.08), G - 0.7), P3(at(i, s1, gIn - 0.08), G), P3(at(i, s0, gIn - 0.08), G)}}, n3, ZA_LINTEL, CON);
          if (j > 0 && L * (b - a) > 6 && bays > 1) {
            const double hw = 0.28 / L, pf = 0.3;
            const P2 pa = at(i, s0 - hw, gIn, pf), pb = at(i, s0 + hw, gIn, pf), qa = at(i, s0 - hw, gIn), qb = at(i, s0 + hw, gIn);
            Q({{P3(pa, 0), P3(pb, 0), P3(pb, G - 0.7), P3(pa, G - 0.7)}}, n3, ZA_CONC, CON);
            Q({{P3(qa, 0), P3(pa, 0), P3(pa, G - 0.7), P3(qa, G - 0.7)}}, V3{-e.tx, 0, -e.tz}, ZA_CONC, CON);
            Q({{P3(pb, 0), P3(qb, 0), P3(qb, G - 0.7), P3(pb, G - 0.7)}}, V3{e.tx, 0, e.tz}, ZA_CONC, CON);
          }
        }
      };
      if (L > 0.6) gl(0, 1);
      else Q({{P3(at(i, 0, gIn), 0), P3(at(i, 1, gIn), 0), P3(at(i, 1, gIn), G), P3(at(i, 0, gIn), G)}}, V3{e.nx, 0, e.nz}, ZA_CONC, CON);

      double acc = 0;
      int secIdx = 0;
      for (const ZaSec& sec : secs) {
        const char sk = sec.first; const double w = sec.second;
        const double s0 = acc / tot, s1 = (acc + w) / tot;
        acc += w;
        const double Ls = (s1 - s0) * L;
        const double nBay = jsMax(1, jsRound(Ls / 8.5));
        const int seed = k * 3 + secIdx;
        secIdx++;
        const Bf bowOf = [&](double s) -> double {
          if (sk != 'z') return 0;
          const double loc = ((s - s0) / (s1 - s0)) * nBay;
          const double bay = jsMin(nBay - 1, std::floor(loc + 1e-9));
          const double amp = 1.2 + 0.45 * std::fmod((bay + seed) * 7, 3) / 2;
          return amp * std::abs(jsSin(M_PI * loc));
        };
        auto soffit = [&](double sa, double sb, double ba, double bb) {
          if (hole) return;
          Q({{P3(at(i, sa, gIn), G), P3(at(i, sb, gIn), G), P3(at(i, sb, bIn, bb), G), P3(at(i, sa, bIn, ba), G)}}, V3{0, -1, 0}, ZA_SOFFIT, CON);
        };
        if (sk == 'b') {
          const P2 p0 = at(i, s0, bIn), p1 = at(i, s1, bIn);
          const V3 n3{e.nx, 0, e.nz};
          Q({{P3(p0, G), P3(p1, G), P3(p1, H - 0.7), P3(p0, H - 0.7)}}, n3, ZA_BROWN);
          Q({{P3(p0, H - 0.7), P3(p1, H - 0.7), P3(p1, H), P3(p0, H)}}, n3, ZA_CAP, MTL);
          soffit(s0, s1, 0, 0);
          top.push_back(p0);
          const double nf = jsMax(1, std::floor(Ls / 0.72));
          for (int j = 0; j < nf; j++) {
            const double s = s0 + ((s1 - s0) * (j + 0.5)) / nf;
            const double hw = 0.13 / L;
            const Rgb& col = (j % 2) ? ZA_FIN_A : ZA_FIN_B;
            const P2 wa = at(i, s - hw, bIn), wb = at(i, s + hw, bIn);
            const P2 fa = at(i, s - hw, bIn, 0.22), fb = at(i, s + hw, bIn, 0.22);
            Q({{P3(fa, G), P3(fb, G), P3(fb, H - 0.75), P3(fa, H - 0.75)}}, n3, col);
            Q({{P3(wa, G), P3(fa, G), P3(fa, H - 0.75), P3(wa, H - 0.75)}}, V3{-e.tx, 0, -e.tz}, col);
            Q({{P3(fb, G), P3(wb, G), P3(wb, H - 0.75), P3(fb, H - 0.75)}}, V3{e.tx, 0, e.tz}, col);
          }
          const double nw = jsMax(1, std::floor(Ls / 3.2));
          for (int j = 0; j < nw; j++) {
            const Fr f = frame(i, s0 + ((s1 - s0) * (j + 0.5)) / nw, flat);
            for (int fl = 0; fl < NF; fl++) win(f, G + fl * FL + 0.55, G + fl * FL + 2.85, 0.6, ZA_GLASS, GL, 0.24);
          }
          continue;
        }
        const double panW = sk == 'p' ? 2.4 : sk == 'g' ? 3.0 : sk == 'a' ? 5 : 1.15;
        const double nP = jsMax(1, jsRound(Ls / panW));
        for (int j = 0; j < nP; j++) {
          const double sa = s0 + ((s1 - s0) * j) / nP, sb = s0 + ((s1 - s0) * (j + 1)) / nP;
          const double ba = bowOf(sa), bb = bowOf(sb);
          const P2 pa = at(i, sa, bIn, ba), pb = at(i, sb, bIn, bb);
          const double dl = jsOr1(jsHypot2(pb.x - pa.x, pb.z - pa.z));
          const V3 n3{(pb.z - pa.z) / dl, 0, -(pb.x - pa.x) / dl};
          const Rgb& col = sk == 'g' ? ZA_GREY : sk == 'a' ? ((arcK % 2) ? ZA_ZINC_A : ZA_ZINC_C) : j % 3 == 0 ? ZA_ZINC_C : (j % 2) ? ZA_ZINC_A : ZA_ZINC_B;
          Q({{P3(pa, G), P3(pb, G), P3(pb, H - 0.7), P3(pa, H - 0.7)}}, n3, col, sk == 'g' ? CON : MTL);
          Q({{P3(pa, H - 0.7), P3(pb, H - 0.7), P3(pb, H), P3(pa, H)}}, n3, ZA_CAP, MTL);
          soffit(sa, sb, ba, bb);
          top.push_back(pa);
        }
        if (sk == 'z') {
          for (int bay = 0; bay < nBay; bay++) {
            const double sm = s0 + ((s1 - s0) * (bay + 0.5)) / nBay;
            for (double dx : {-1.35, 0.0, 1.35}) {
              const Fr f = frame(i, sm + dx / L, bowOf);
              win(f, G + 0.45, H - 1.0, 0.4, ZA_FRAME, MTL, 0.03);
              for (int fl = 0; fl < NF; fl++) win(f, G + fl * FL + 0.5, G + fl * FL + 2.9, 0.27, ZA_GLASS, GL, 0.07);
            }
            const Fr f = frame(i, sm, bowOf);
            const std::array<int, 2> lv = ((bay + seed) % 2) ? std::array<int, 2>{2, 4} : std::array<int, 2>{1, 3};
            for (int fl : lv) {
              const double hd = jsAtan2(f.nx, f.nz);
              boxAlong(m, f.p.x + f.nx * 0.45, G + fl * FL - 0.05, f.p.z + f.nz * 0.45, 1.25, 0.4, 0.45, hd, ZA_ZINC_B, MTL);
              boxAlong(m, f.p.x + f.nx * 0.45, G + fl * FL + 0.38, f.p.z + f.nz * 0.45, 1.3, 0.04, 0.5, hd, ZA_FRAME, MTL);
            }
          }
        } else if (sk == 'a') {
          for (int j = 0; j < 1; j++) {
            if (arcK % 2 == 0) continue;
            const Fr f = frame(i, 0.5, flat);
            win(f, G + 0.45, H - 1.0, 0.62, ZA_FRAME, MTL, 0.03);
            for (int fl = 0; fl < NF; fl++) win(f, G + fl * FL + 0.5, G + fl * FL + 2.9, 0.45, ZA_GLASS, GL, 0.07);
            if (arcK >= 3 && arcK <= 7) {
              const double hd = jsAtan2(f.nx, f.nz);
              for (int fl : (arcK % 4 == 3 ? std::array<int, 2>{1, 3} : std::array<int, 2>{2, 4})) {
                boxAlong(m, f.p.x + f.nx * 0.4, G + fl * FL - 0.05, f.p.z + f.nz * 0.4, 1.05, 0.4, 0.4, hd, ZA_ZINC_B, MTL);
                boxAlong(m, f.p.x + f.nx * 0.4, G + fl * FL + 0.38, f.p.z + f.nz * 0.4, 1.1, 0.04, 0.45, hd, ZA_FRAME, MTL);
              }
            }
          }
        } else if (sk == 'c') {
          const double nw = jsMax(1, std::floor(Ls / 3.4));
          for (int j = 0; j < nw; j++) {
            const Fr f = frame(i, s0 + ((s1 - s0) * (j + 0.5)) / nw, flat);
            win(f, G + 0.45, H - 1.0, 0.5, ZA_FRAME, MTL, 0.03);
            for (int fl = 0; fl < NF; fl++) win(f, G + fl * FL + 0.5, G + fl * FL + 2.9, 0.36, ZA_GLASS, GL, 0.07);
          }
        } else if (Ls > 3.2) {
          const double nw = jsMax(1, std::floor(Ls / 3.0));
          for (int j = 0; j < nw; j++) {
            const Fr f = frame(i, s0 + ((s1 - s0) * (j + 0.5)) / nw, flat);
            for (int fl = 0; fl < NF; fl++) win(f, G + fl * FL + 0.5, G + fl * FL + 2.9, 0.55, ZA_GLASS, GL, 0.06);
          }
        }
      }
    }
  };

  buildRing(ring, kind, false, roofOuter);
  const std::vector<int> holeKinds(ZA_HOLE().size(), 0);
  Ring roofHole;
  buildRing(ZA_HOLE(), holeKinds, true, roofHole);
  capPolygonWithHoles(m, {roofOuter, roofHole}, H, ZA_ROOF, CON);

  const std::optional<RzT> t = edgeFit(ZA_OUT(), fit.ring);
  if (t) copyPlaced(out, m, t->c, t->s, t->tx, t->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:5621 200 Brannan plan (pack frame)
inline const Ring& BA_OUT() { static const Ring r{{-47.1, -2.3}, {-42.2, -7.2}, {-37.6, -2.8}, {-0.7, -38.4}, {-5.9, -43.2}, {7.6, -56.3}, {56.8, -6.4},
  {65.7, 2.7}, {38.6, 30.4}, {17.3, 52.2}, {-19.7, 15.8}, {-15.5, 11.3}, {-13.4, 13.4}, {-3.7, 4.0}, {-1.9, 8.0}, {0.1, 7.0},
  {1.7, 11.1}, {3.3, 10.1}, {5.3, 14.7}, {6.9, 13.6}, {8.7, 18.1}, {10.2, 17.4}, {11.9, 22.2}, {16.9, 23.8}, {18.7, 25.8},
  {21.7, 23.4}, {18.7, 20.3}, {37.1, 3.5}, {16.4, -17.3}, {21.8, -22.5}, {17.7, -27.1}, {12.2, -24.8}, {10.6, -19.8},
  {8.6, -20.4}, {7.1, -16.1}, {5.4, -17.0}, {4.0, -13.0}, {2.1, -13.5}, {1.0, -10.3}, {-1.3, -10.9}, {-2.3, -7.2}, {-4.3, -7.9},
  {-5.6, -4.0}, {-7.9, -5.0}, {-9.3, -1.1}, {-11.3, -1.9}, {-12.8, 2.1}, {-17.4, 0.2}, {-19.2, 4.5}, {-20.7, 4.0}, {-22.2, 7.8},
  {-25.2, 6.5}, {-28.0, 13.0}, {-32.2, 11.6}}; return r; }
inline const Rgb BA_PANEL{0.64, 0.67, 0.68}, BA_BRICK{0.37, 0.17, 0.13}, BA_GLASS{0.24, 0.33, 0.35}, BA_TGLASS{0.36, 0.47, 0.49}, BA_FRAME{0.9, 0.91, 0.91}, BA_STEEL{0.28, 0.3, 0.32},
  BA_BASE{0.34, 0.36, 0.37}, BA_SPAN{0.6, 0.66, 0.66}, BA_ROOF{0.36, 0.37, 0.38};
inline const std::vector<ZaSec>* baSecs(int k) {
  static const std::map<int, std::vector<ZaSec>> M{
    {0, {{'p', 1}}}, {1, {{'p', 1}}}, {2, {{'p', 12}, {'b', 10}, {'p', 11}, {'b', 8}, {'p', 10.3}}}, {3, {{'b', 1}}},
    {4, {{'b', 9}, {'p', 9.8}}}, {5, {{'p', 10}, {'b', 9}, {'p', 12}, {'b', 7}, {'p', 12.1}, {'b', 20}}}, {6, {{'t', 1}}},
    {7, {{'t', 12}, {'b', 8}, {'p', 10}, {'b', 8.8}}}, {8, {{'p', 10}, {'b', 10}, {'p', 10.5}}},
    {9, {{'b', 8}, {'p', 13}, {'b', 10}, {'p', 12}, {'b', 8.9}}}, {10, {{'p', 1}}}, {53, {{'b', 10}, {'p', 10.4}}}};
  auto it = M.find(k);
  return it == M.end() ? nullptr : &it->second;
}

// notable.ts:5733
inline void brannanApartments_200_Brannan(MeshBuilder& out, const Fit& fit) {
  const double CON = surfaceTag("concrete"), BR = surfaceTag("brick"), GL = surfaceTag("glass"), MTL = surfaceTag("metal"), ST = surfaceTag("stucco");
  MeshBuilder m;
  const double G = 4.4, FL = 2.7, HB = G + 7 * FL, HP = G + 8 * FL, HT = 30;
  const Ring& OUTR = BA_OUT();
  const int N = (int)OUTR.size();
  using Q4 = std::array<V3, 4>;
  auto Q = [&](const Q4& p, const V3& n, const Rgb& col, double tag = 0) { m.quad(p, n, UVN, col, tag); };
  auto lerp = [](const P2& a, const P2& b, double s) -> P2 { return {a.x + (b.x - a.x) * s, a.z + (b.z - a.z) * s}; };

  auto wall = [&](const P2& a, const P2& b, double y0, double y1, const Rgb& col, double tag, double d = 0) {
    const double L = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    Q({{V3{a.x + nx * d, y0, a.z + nz * d}, V3{b.x + nx * d, y0, b.z + nz * d}, V3{b.x + nx * d, y1, b.z + nz * d}, V3{a.x + nx * d, y1, a.z + nz * d}}}, V3{nx, 0, nz}, col, tag);
  };
  auto win = [&](const P2& a, const P2& b, double u, double hw, double y0, double y1, bool framed, bool mull) {
    const double L = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const P2 c{a.x + tx * u, a.z + tz * u};
    const P2 p0{c.x - tx * hw, c.z - tz * hw}, p1{c.x + tx * hw, c.z + tz * hw};
    if (framed) {
      wall(p0, p1, y0 - 0.07, y1 + 0.07, BA_FRAME, MTL, 0.03);
      wall(P2{p0.x + tx * 0.07, p0.z + tz * 0.07}, P2{p1.x - tx * 0.07, p1.z - tz * 0.07}, y0, y1, BA_GLASS, GL, 0.06);
      if (mull) wall(P2{c.x - tx * 0.04, c.z - tz * 0.04}, P2{c.x + tx * 0.04, c.z + tz * 0.04}, y0, y1, BA_FRAME, MTL, 0.09);
    } else wall(p0, p1, y0, y1, BA_GLASS, GL, 0.05);
  };
  auto block = [&](const P2& a, const P2& b, double inset, double depth, double y0, double y1, const Rgb& col, double tag) {
    const double L = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    auto at = [&](const P2& p, double k) -> P2 { return {p.x - nx * k, p.z - nz * k}; };
    const P2 a0 = at(a, inset), b0 = at(b, inset), a1 = at(a, inset + depth), b1 = at(b, inset + depth);
    wall(a0, b0, y0, y1, col, tag);
    wall(a0, a1, y0, y1, col, tag);
    wall(b1, b0, y0, y1, col, tag);
    Q({{V3{a0.x, y1, a0.z}, V3{b0.x, y1, b0.z}, V3{b1.x, y1, b1.z}, V3{a1.x, y1, a1.z}}}, V3{0, 1, 0}, BA_ROOF, CON);
  };

  const P2 A7 = OUTR[7], A6 = OUTR[6], A8 = OUTR[8];
  const double L7 = jsHypot2(A8.x - A7.x, A8.z - A7.z);
  const P2 towerD = lerp(A7, A8, 12 / L7);

  for (int i = 0; i < N; i++) {
    const P2 a = OUTR[i], b = OUTR[(i + 1) % N];
    const double L = jsHypot2(b.x - a.x, b.z - a.z);
    const std::vector<ZaSec>* secsP = baSecs(i);
    if (!secsP) {
      wall(a, b, 0, HB, BA_PANEL, ST);
      const double nw = jsMax(1, std::floor(L / 3.2));
      for (int k = 0; k < nw; k++) {
        const double u = (L * (k + 0.5)) / nw;
        win(a, b, u, jsMin(0.85, L / nw / 2 - 0.4), 0.5, 3.5, false, false);
        for (int f = 0; f < 7; f++) if (f > 0 || L > 4) win(a, b, u, jsMin(0.85, L / nw / 2 - 0.4), G + f * FL + 0.5, G + f * FL + 2.2, false, false);
      }
      continue;
    }
    const std::vector<ZaSec>& secs = *secsP;
    double s0 = 0;
    for (const ZaSec& sc : secs) {
      const char kind = sc.first; const double len0 = sc.second;
      const double sec = secs.size() == 1 ? L : len0;
      const double e0 = jsMin(L, s0), e1 = jsMin(L, s0 + sec);
      s0 += sec;
      if (e1 - e0 < 0.2) continue;
      const P2 pa = lerp(a, b, e0 / L), pb = lerp(a, b, e1 / L);
      const double Ls = e1 - e0;
      if (kind == 't') {
        const double FT = (HT - G) / 9;
        wall(pa, pb, G, HT, BA_SPAN, GL);
        wall(pa, pb, 0, G, BA_BASE, CON);
        const double nb = jsMax(2, jsRound(Ls / 1.9));
        for (int f = 0; f < 9; f++) {
          wall(pa, pb, G + f * FT, G + f * FT + 0.55, BA_SPAN, MTL, 0.04);
          wall(pa, pb, G + f * FT + 0.6, G + (f + 1) * FT - 0.05, BA_TGLASS, GL, 0.05);
        }
        for (int j = 0; j <= nb; j++) {
          const double u = (Ls * j) / nb;
          const P2 q0 = lerp(pa, pb, jsMax(0, u - 0.05) / Ls), q1 = lerp(pa, pb, jsMin(Ls, u + 0.05) / Ls);
          wall(q0, q1, G, HT, BA_STEEL, MTL, 0.09);
        }
        const double ng = jsMax(2, jsRound(Ls / 3.2));
        for (int j = 0; j < ng; j++) win(pa, pb, (Ls * (j + 0.5)) / ng, Ls / ng / 2 - 0.35, 0.5, G - 0.5, true, true);
        continue;
      }
      const bool high = kind == 'p';
      const double H = high ? HP : HB;
      const Rgb& col = high ? BA_PANEL : BA_BRICK;
      const double tag = high ? ST : BR;
      wall(pa, pb, G, H, col, tag);
      wall(pa, pb, 0, G, BA_BASE, CON);
      wall(pa, pb, G - 0.3, G, BA_SPAN, CON, 0.18);
      const double ng = jsMax(1, jsRound(Ls / 5));
      for (int j = 0; j < ng; j++) {
        const double u = (Ls * (j + 0.5)) / ng;
        win(pa, pb, u, jsMin(1.9, Ls / ng / 2 - 0.8), 0.45, G - 0.7, true, true);
      }
      const double bay = high ? 3.7 : 3.3;
      const double nw = jsMax(1, jsRound(Ls / bay));
      const double hw = high ? 1.3 : 0.82;
      const int nf = high ? 8 : 7;
      for (int j = 0; j < nw; j++) {
        const double u = (Ls * (j + 0.5)) / nw;
        if (Ls / nw / 2 < hw + 0.3) continue;
        for (int f = 0; f < nf; f++) win(pa, pb, u, hw, G + f * FL + 0.35, G + f * FL + 2.35, true, true);
      }
      if (high) block(pa, pb, 0, 4, HB, HP, BA_PANEL, ST);
      else {
        block(pa, pb, 2.6, 4, HB, HP, BA_PANEL, ST);
        const P2 rp = lerp(pa, pb, 0), rq = lerp(pa, pb, 1);
        const double L2 = jsOr1(jsHypot2(rq.x - rp.x, rq.z - rp.z));
        const double nx = (rq.z - rp.z) / L2, nz = -(rq.x - rp.x) / L2;
        const P2 ia{pa.x - nx * 2.6, pa.z - nz * 2.6}, ib{pb.x - nx * 2.6, pb.z - nz * 2.6};
        const double nt = jsMax(1, jsRound(Ls / 4));
        for (int j = 0; j < nt; j++) win(ia, ib, (Ls * (j + 0.5)) / nt, 0.9, HB + 0.35, HB + 2.2, false, false);
        wall(pa, pb, HB, HB + 1.0, BA_SPAN, MTL, 0.0);
      }
    }
  }

  capPolygonWithHoles(m, {OUTR}, HB - 0.3, BA_ROOF, CON);

  const P2 towerB{A6.x + (towerD.x - A7.x), A6.z + (towerD.z - A7.z)};
  wall(towerD, towerB, HB, HT, BA_TGLASS, GL);
  wall(towerB, A6, HB, HT, BA_TGLASS, GL);
  Q({{V3{A6.x, HT, A6.z}, V3{A7.x, HT, A7.z}, V3{towerD.x, HT, towerD.z}, V3{towerB.x, HT, towerB.z}}}, V3{0, 1, 0}, BA_ROOF, CON);
  const P2 ex{(A7.x - A6.x) / jsHypot2(A7.x - A6.x, A7.z - A6.z), (A7.z - A6.z) / jsHypot2(A7.x - A6.x, A7.z - A6.z)};
  const P2 ez{(towerD.x - A7.x) / 12, (towerD.z - A7.z) / 12};
  const P2 cen{(A6.x + A7.x + towerD.x + towerB.x) / 4, (A6.z + A7.z + towerD.z + towerB.z) / 4};
  const double hx = jsHypot2(A7.x - A6.x, A7.z - A6.z) / 2 + 1.1, hz = 6 + 1.1;
  auto CP = [&](double u, double v, double y) -> V3 { return {cen.x + ex.x * u + ez.x * v, y, cen.z + ex.z * u + ez.z * v}; };
  Q({{CP(-hx, -hz, HT + 1.1), CP(hx, -hz, HT + 1.1), CP(hx, hz, HT + 1.4), CP(-hx, hz, HT + 1.4)}}, V3{0, 1, 0}, Rgb{0.62, 0.74, 0.74}, GL);
  Q({{CP(-hx, -hz, HT + 1.1), CP(-hx, hz, HT + 1.4), CP(hx, hz, HT + 1.4), CP(hx, -hz, HT + 1.1)}}, V3{0, -1, 0}, Rgb{0.45, 0.52, 0.53}, GL);
  const double head = jsAtan2(-ez.z, ez.x);
  const int NB = 8;
  for (int j = 0; j < NB; j++) {
    const double u = -hx + 0.4 + ((2 * hx - 0.8) * j) / (NB - 1);
    const V3 c = CP(u, 0, HT + 0.95);
    boxAlong(m, c[0], c[1], c[2], hz, 0.12, 0.08, head, BA_STEEL, MTL);
    const V3 f = CP(u, 0, HT + 1.9);
    boxAlong(m, f[0], f[1], f[2], hz, 0.3, 0.035, head, BA_STEEL, MTL);
  }
  for (int j = 0; j < 3; j++) {
    const double v = -hz + 0.6 + ((2 * hz - 1.2) * j) / 2;
    const V3 c = CP(0, v, HT + 0.95);
    boxAlong(m, c[0], c[1], c[2], 0.08, 0.12, 0.08, head, BA_STEEL, MTL);
  }

  const std::optional<RzT> t = edgeFit(OUTR, fit.ring);
  if (t) copyPlaced(out, m, t->c, t->s, t->tx, t->tz);
  else copyPlaced(out, m, 1, 0, 0, 0);
}

// notable.ts:6860 2400 Pacific colours
inline const Rgb AP_WALL{0.91, 0.875, 0.8}, AP_TRIM{0.95, 0.925, 0.88}, AP_SLATE{0.294, 0.31, 0.337}, AP_SLATE_DK{0.22, 0.235, 0.262}, AP_ESC{0.54, 0.23, 0.17},
  AP_GLASS{0.14, 0.17, 0.21}, AP_DOOR{0.1, 0.09, 0.085}, AP_CHIM{0.8, 0.76, 0.69};
struct ApFr { P2 a; double l, tx, tz, nx, nz; };
struct ApInfo : ApFr { int i; P2 b; };
inline ApFr apFrame(const P2& a, const P2& b) {
  const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
  const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
  return {a, l, tx, tz, tz, -tx};
}

// notable.ts:6889
inline void apartments_2400_Pacific(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  MeshBuilder m;
  Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && jsHypot2(ring[0].x - ring.back().x, ring[0].z - ring.back().z) < 0.3) ring.pop_back();
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const double YB = -6, Y_BAY = 6.2, Y_EAVE = 24.0;
  const double D1 = 2.2, Y1 = Y_EAVE + 4.4, D2 = 6.0, Y2 = Y_EAVE + 5.6;
  auto surf = [&](double d) -> double { return d <= 0 ? Y_EAVE : d <= D1 ? Y_EAVE + (d * (Y1 - Y_EAVE)) / D1 : Y1 + ((jsMin(d, D2) - D1) * (Y2 - Y1)) / (D2 - D1); };
  auto gnd = [&](double x, double z) -> double { return fit.groundAt ? jsMax(0, fit.groundAt(x, z)) : 0; };
  const double FLOORS[7][2] = {{0.9, 2.5}, {3.6, 5.7}, {7.0, 9.2}, {10.25, 12.45}, {13.5, 15.7}, {16.75, 18.95}, {20.0, 22.2}};

  using Q4 = std::array<V3, 4>;
  auto pt = [](const ApFr& f, double u, double y, double pr = 0) -> V3 { return {f.a.x + f.tx * u + f.nx * pr, y, f.a.z + f.tz * u + f.nz * pr}; };
  auto pt2 = [](const ApFr& f, double u, double pr = 0) -> P2 { return {f.a.x + f.tx * u + f.nx * pr, f.a.z + f.tz * u + f.nz * pr}; };
  auto panel = [&](const ApFr& f, double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
    m.quad({{pt(f, u0, y0, pr), pt(f, u1, y0, pr), pt(f, u1, y1, pr), pt(f, u0, y1, pr)}}, V3{f.nx, 0, f.nz}, UVN, c, tag);
  };
  auto slab = [&](const ApFr& f, double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c) {
    boxAlong(m, f.a.x + f.tx * (u0 + u1) / 2 + f.nx * (pr0 + pr1) / 2, (y0 + y1) / 2, f.a.z + f.tz * (u0 + u1) / 2 + f.nz * (pr0 + pr1) / 2,
      (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, jsAtan2(f.nx, f.nz), c, ST);
  };
  auto tri = [&](const V3& p0, const V3& p1, const V3& p2, const Rgb& c, double tag, const V3& nrm) { m.quad({{p0, p1, p2, p2}}, nrm, UVN, c, tag); };
  auto win = [&](const ApFr& f, double u, double y0, double y1, double hw, bool detail, double pr = 0) {
    if (detail) {
      panel(f, u - hw - 0.1, u + hw + 0.1, y0 - 0.15, y1 + 0.12, pr + 0.03, AP_TRIM, ST);
      panel(f, u - hw, u + hw, y0, y1, pr + 0.07, AP_GLASS, GL);
      panel(f, u - 0.04, u + 0.04, y0, y1, pr + 0.09, AP_TRIM, ST);
    } else panel(f, u - hw, u + hw, y0, y1, pr + 0.04, AP_GLASS, GL);
  };

  const int n = (int)ring.size();
  std::vector<ApInfo> info;
  for (int i = 0; i < n; i++) { const P2 b = ring[(i + 1) % n]; const ApFr f = apFrame(ring[i], b); ApInfo e; static_cast<ApFr&>(e) = f; e.i = i; e.b = b; info.push_back(e); }
  double zMin = INFINITY;
  for (const P2& p : ring) zMin = std::min(zMin, p.z);
  auto isFront = [&](const ApInfo& e) { return e.nz < -0.6 && e.l > 0.5 && e.a.z < zMin + 7; };
  std::vector<const ApInfo*> fronts;
  for (const ApInfo& e : info) if (isFront(e)) fronts.push_back(&e);
  const ApInfo* lastFront = &info[0];
  if (!fronts.empty()) { const ApInfo* p = fronts[0]; for (size_t k = 1; k < fronts.size(); k++) { const ApInfo* e = fronts[k]; p = (e->b.x > p->b.x ? e : p); } lastFront = p; }
  const P2 C = lastFront->b;
  const ApInfo* eastE = nullptr;
  for (const ApInfo& e : info) if (e.nx > 0.8 && e.l > 10) { if (!eastE || e.l > eastE->l) eastE = &e; }
  const P2 nF{lastFront->nx, lastFront->nz};
  const P2 nS = eastE ? P2{eastE->nx, eastE->nz} : P2{1, 0};

  struct Bay { int i, pi, qi; P2 a, b; bool corner; };
  std::vector<Bay> bays;
  std::set<int> skipV;
  for (const ApInfo& e : info) {
    if (!isFront(e) || e.l < 2.0 || e.l > 3.6) continue;
    const int pIdx = (e.i + n - 1) % n, qIdx = (e.i + 1) % n, qEnd = (e.i + 2) % n;
    const ApInfo& p = info[pIdx]; const ApInfo& q = info[qIdx];
    const double o1 = (e.a.x - p.a.x) * e.nx + (e.a.z - p.a.z) * e.nz, o2 = (q.b.x - e.b.x) * e.nx + (q.b.z - e.b.z) * e.nz;
    if (p.l < 1 && q.l < 1 && o1 > 0.3 && o2 < -0.3) {
      bays.push_back({e.i, pIdx, qEnd, e.a, e.b, jsHypot2((e.a.x + e.b.x) / 2 - C.x, (e.a.z + e.b.z) / 2 - C.z) < 4.5});
      skipV.insert(e.i); skipV.insert((e.i + 1) % n);
    }
  }
  std::vector<int> wr;
  for (int i = 0; i < n; i++) if (!skipV.count(i)) wr.push_back(i);
  const int wn = (int)wr.size();

  Ring hull;
  {
    Ring pts = ring;
    std::stable_sort(pts.begin(), pts.end(), [](const P2& p, const P2& q) { const double d = p.x - q.x; return d != 0 ? d < 0 : (p.z - q.z) < 0; });
    auto cr = [](const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
    Ring lo, up;
    for (const P2& p : pts) { while (lo.size() >= 2 && cr(lo[lo.size() - 2], lo[lo.size() - 1], p) <= 0) lo.pop_back(); lo.push_back(p); }
    for (auto it = pts.rbegin(); it != pts.rend(); ++it) { const P2& p = *it; while (up.size() >= 2 && cr(up[up.size() - 2], up[up.size() - 1], p) <= 0) up.pop_back(); up.push_back(p); }
    Ring h(lo.begin(), lo.end() - 1);
    h.insert(h.end(), up.begin(), up.end() - 1);
    for (bool again = true; again && h.size() > 3;) {
      again = false;
      for (size_t i = 0; i < h.size(); i++) {
        const P2 a = h[(i + h.size() - 1) % h.size()], b = h[i], c = h[(i + 1) % h.size()];
        const double l1 = jsHypot2(b.x - a.x, b.z - a.z), l2 = jsHypot2(c.x - b.x, c.z - b.z);
        if (std::abs(cr(a, b, c)) / (l1 * l2) < 0.04 || l2 < 0.8) { h.erase(h.begin() + i); again = true; break; }
      }
    }
    hull = h;
  }
  const int hn = (int)hull.size();
  std::vector<ApInfo> hinfo;
  for (int i = 0; i < hn; i++) { const P2 b = hull[(i + 1) % hn]; const ApFr f = apFrame(hull[i], b); ApInfo e; static_cast<ApFr&>(e) = f; e.i = i; e.b = b; hinfo.push_back(e); }
  auto inset = [&](double d) -> Ring {
    Ring r;
    for (int i = 0; i < hn; i++) {
      const ApInfo& e = hinfo[i]; const ApInfo& p = hinfo[(i + hn - 1) % hn];
      const double k = 1 + (p.nx * e.nx + p.nz * e.nz);
      r.push_back({e.a.x - ((p.nx + e.nx) / k) * d, e.a.z - ((p.nz + e.nz) / k) * d});
    }
    return r;
  };
  const Ring r1 = inset(D1), r2 = inset(D2);
  for (const ApInfo& e : hinfo) {
    const P2 A1 = r1[e.i], B1 = r1[(e.i + 1) % hn], A2 = r2[e.i], B2 = r2[(e.i + 1) % hn];
    const double sl = jsHypot2(D1, Y1 - Y_EAVE), s2 = jsHypot2(D2 - D1, Y2 - Y1);
    m.quad({{V3{e.a.x, Y_EAVE, e.a.z}, V3{e.b.x, Y_EAVE, e.b.z}, V3{B1.x, Y1, B1.z}, V3{A1.x, Y1, A1.z}}},
      V3{e.nx * (Y1 - Y_EAVE) / sl, D1 / sl, e.nz * (Y1 - Y_EAVE) / sl}, UVN, AP_SLATE, TL);
    m.quad({{V3{A1.x, Y1, A1.z}, V3{B1.x, Y1, B1.z}, V3{B2.x, Y2, B2.z}, V3{A2.x, Y2, A2.z}}},
      V3{e.nx * (Y2 - Y1) / s2, (D2 - D1) / s2, e.nz * (Y2 - Y1) / s2}, UVN, AP_SLATE, TL);
    slab(e, -0.1, e.l + 0.1, Y_EAVE - 0.75, Y_EAVE + 0.05, -1.0, 0.3, AP_TRIM);
    slab(e, -0.1, e.l + 0.1, Y_EAVE - 1.2, Y_EAVE - 0.75, -0.9, 0.12, AP_TRIM);
  }
  capPolygonWithHoles(m, {r2}, Y2, AP_SLATE, surfaceTag("concrete"));

  auto gable = [&](const ApFr& f, double u, double w, double pr0, double hp) {
    const double yA = Y_EAVE + 3.7, dR = 3.4, bk = surf(dR), yE = bk + 0.45, pb = hp - dR;
    tri(pt(f, u - w, Y_EAVE, pr0), pt(f, u + w, Y_EAVE, pr0), pt(f, u, yA, pr0), AP_TRIM, ST, V3{f.nx, 0, f.nz});
    tri(pt(f, u - w + 0.3, Y_EAVE + 0.1, pr0 + 0.03), pt(f, u + w - 0.3, Y_EAVE + 0.1, pr0 + 0.03), pt(f, u, yA - 0.62, pr0 + 0.03), AP_WALL, ST, V3{f.nx, 0, f.nz});
    const int nw = w > 1.5 ? 3 : 2;
    for (int k = 0; k < nw; k++) {
      const double du = nw == 3 ? (k - 1) * 0.95 : (k - 0.5) * 0.9, hh = nw == 3 && k == 1 ? 0.42 : 0.34;
      win(f, u + du, Y_EAVE + 0.6, Y_EAVE + (nw == 3 && k == 1 ? 2.35 : 1.95), hh, true, pr0 + 0.02);
    }
    for (int s : {-1, 1}) {
      const V3 sn{s * f.tx * 0.85 + f.nx * 0.2, 0.7, s * f.tz * 0.85 + f.nz * 0.2};
      m.quad({{pt(f, u + s * w, Y_EAVE, pr0 - 0.04), pt(f, u, yA, pr0 - 0.04), pt(f, u, yE, pb), pt(f, u + s * w, bk, pb)}}, sn, UVN, AP_SLATE, TL);
      tri(pt(f, u + s * w, Y_EAVE, pr0 - 0.04), pt(f, u + s * w, Y_EAVE - 0.01, pr0 - 0.05), pt(f, u + s * w, bk, pb), AP_SLATE_DK, TL, V3{s * f.tx, 0, s * f.tz});
      slab(f, u + s * w - 0.14, u + s * w + 0.14, Y_EAVE, Y_EAVE + 0.9, pr0 - 0.14, pr0 + 0.14, AP_TRIM);
      tri(pt(f, u + s * (w - 0.1), Y_EAVE + 0.05, pr0 + 0.02), pt(f, u + s * (w + 0.55), Y_EAVE + 0.05, pr0 + 0.02), pt(f, u + s * (w - 0.1), Y_EAVE + 1.3, pr0 + 0.02), AP_TRIM, ST, V3{f.nx, 0, f.nz});
    }
    slab(f, u - 0.09, u + 0.09, yA - 0.1, yA + 0.5, pr0 - 0.09, pr0 + 0.09, AP_TRIM);
  };
  auto dormer = [&](const ApFr& f, double u, double off, double tall = 0) {
    const double pr = off - 0.9, hw = 0.85, yb = Y_EAVE + 0.2, yh = Y_EAVE + 2.7 + tall, ya = yh + 0.8;
    panel(f, u - hw, u + hw, yb, yh, pr, AP_TRIM, ST);
    panel(f, u - hw + 0.25, u - 0.05, yb + 0.25, yh - 0.25, pr + 0.04, AP_GLASS, GL);
    panel(f, u + 0.05, u + hw - 0.25, yb + 0.25, yh - 0.25, pr + 0.04, AP_GLASS, GL);
    tri(pt(f, u - hw - 0.08, yh, pr + 0.06), pt(f, u + hw + 0.08, yh, pr + 0.06), pt(f, u, ya + 0.1, pr + 0.06), AP_TRIM, ST, V3{f.nx, 0, f.nz});
    const double dB = surf(0.9), dR = jsMin(2.6 + tall * 0.6, D2 - 0.4);
    for (int s : {-1, 1}) {
      const V3 sn{s * f.tx * 0.8 + f.nx * 0.3, 0.6, s * f.tz * 0.8 + f.nz * 0.3};
      m.quad({{pt(f, u + s * hw, yh, pr), pt(f, u, ya, pr), pt(f, u, ya + 0.15, off - 0.9 - dR), pt(f, u + s * hw, jsMax(yh, surf(dR + 0.9)), off - 0.9 - dR)}}, sn, UVN, AP_SLATE, TL);
      tri(pt(f, u + s * hw, dB, pr), pt(f, u + s * hw, yh, pr), pt(f, u + s * hw, jsMax(yh, surf(dR + 0.9)), off - 0.9 - dR), AP_SLATE_DK, TL, V3{s * f.tx, 0, s * f.tz});
    }
  };
  auto canted = [&](const ApFr& f, double uc, double pr0, double hwC, double hwO, double hp) {
    const P2 Qp[4] = {pt2(f, uc - hwO, 0), pt2(f, uc - hwC, pr0), pt2(f, uc + hwC, pr0), pt2(f, uc + hwO, 0)};
    const double y0 = Y_BAY - 0.55;
    m.quad({{V3{Qp[0].x, y0, Qp[0].z}, V3{Qp[1].x, y0, Qp[1].z}, V3{Qp[2].x, y0, Qp[2].z}, V3{Qp[3].x, y0, Qp[3].z}}}, V3{0, -1, 0}, UVN, AP_TRIM, ST);
    for (int k = 0; k < 3; k++) {
      const ApFr g = apFrame(Qp[k], Qp[k + 1]);
      panel(g, 0, g.l, y0, Y_EAVE, 0, AP_WALL, ST);
      panel(g, -0.04, g.l + 0.04, y0, y0 + 0.3, 0.04, AP_TRIM, ST);
      panel(g, -0.04, g.l + 0.04, Y_EAVE - 0.45, Y_EAVE - 0.1, 0.04, AP_TRIM, ST);
      for (int fl = 2; fl < 7; fl++) win(g, g.l / 2, FLOORS[fl][0], FLOORS[fl][1], jsMin(0.5, g.l * 0.33), true, 0.0);
    }
    gable(f, uc, hwC + 0.95 + pr0 * 0.4, pr0, hp);
  };

  for (int k = 0; k < wn; k++) {
    const P2 A = ring[wr[k]], B = ring[wr[(k + 1) % wn]];
    const int Ai = wr[k], Bi = wr[(k + 1) % wn];
    const ApFr f = apFrame(A, B);
    if (f.l < 0.15) continue;
    panel(f, 0, f.l, YB, Y_EAVE, 0, AP_WALL, ST);
    const Bay* bayHere = nullptr;
    for (const Bay& b : bays) if (b.pi == Ai && b.qi == Bi) { bayHere = &b; break; }
    const bool isFrontW = f.nz < -0.6 && A.z < zMin + 7 && f.l > 0.5;
    const bool isEast = f.nx > 0.8 && f.l > 10;
    const bool street = isFrontW || isEast;
    if (street) {
      slab(f, -0.05, f.l + 0.05, Y_BAY - 0.15, Y_BAY + 0.1, 0, 0.14, AP_TRIM);
      slab(f, 0.0, 0.3, YB, Y_EAVE - 1.2, 0, 0.1, AP_TRIM);
    }
    std::vector<std::array<double, 4>> wb;
    if (bayHere && !bayHere->corner) {
      const double uc = ((bayHere->a.x + bayHere->b.x) / 2 - A.x) * f.tx + ((bayHere->a.z + bayHere->b.z) / 2 - A.z) * f.tz;
      wb.push_back({uc, 0.6, 0.55, 1.3});
    }
    if (isEast) for (double u : {9.0, 18.0, 27.0}) if (u < f.l - 2.5) wb.push_back({u, 1.0, 0.9, 2.0});
    for (const auto& b4 : wb) canted(f, b4[0], b4[1], b4[2], b4[3], isEast ? 0 : 0.6);
    const double nbW = jsMax(1, jsRound(f.l / 2.0)), pitch = f.l / nbW;
    if (bayHere && bayHere->corner) continue;
    const bool detail = street;
    for (int j = 0; j < nbW; j++) {
      const double u = pitch * (j + 0.5);
      if (isEast && u < 4.6) continue;
      if (!street && std::abs(f.nz) < 0.6 && std::abs(f.nx) < 0.6) continue;
      const double x = A.x + f.tx * u, z = A.z + f.tz * u;
      bool nearBay = false;
      for (const auto& b4 : wb) if (std::abs(u - b4[0]) < b4[3] + 0.5) { nearBay = true; break; }
      const bool nearBayBack = bayHere != nullptr;
      for (int fl = 0; fl < 7; fl++) {
        if (!street && fl < 3) continue;
        if (fl >= 2 && (nearBay || nearBayBack)) continue;
        if (fl < 2 && gnd(x, z) > FLOORS[fl][0] - 0.3) continue;
        if (isEast && fl == 0 && std::abs(u - 21.5) < 2.2) continue;
        win(f, u, FLOORS[fl][0], FLOORS[fl][1], jsMin(0.62, pitch * 0.3), detail);
      }
    }
    if (street && f.l > 3.4) {
      const double off = isFrontW ? 0.35 : 0;
      std::vector<double> nd;
      if (isEast) { for (double u : {13.5, 22.5}) if (u < f.l - 2) nd.push_back(u); } else nd.push_back(f.l / 2);
      if (!bayHere) for (double u : nd) dormer(f, u, off);
    }
    if (isEast) {
      const double u0 = 21.5;
      for (int fl = 1; fl < 7; fl++) {
        const double y = FLOORS[fl][0] - 0.55;
        m.quad({{pt(f, u0 - 1.0, y, 0.02), pt(f, u0 + 1.0, y, 0.02), pt(f, u0 + 1.0, y, 1.0), pt(f, u0 - 1.0, y, 1.0)}}, V3{0, 1, 0}, UVN, AP_ESC, ST);
        for (const std::array<double, 2>& r : {std::array<double, 2>{0, 0.07}, {0.45, 0.5}, {0.88, 0.96}}) {
          const double r0 = r[0], r1 = r[1];
          panel(f, u0 - 1.0, u0 + 1.0, y + r0, y + r1, 1.0, AP_ESC, ST);
          m.quad({{pt(f, u0 + 1.0, y + r0, 1.0), pt(f, u0 - 1.0, y + r0, 1.0), pt(f, u0 - 1.0, y + r1, 1.0), pt(f, u0 + 1.0, y + r1, 1.0)}}, V3{-f.nx, 0, -f.nz}, UVN, AP_ESC, ST);
        }
        for (int s : {-1, 1}) for (const std::array<double, 2>& r : {std::array<double, 2>{0, 0.07}, {0.88, 0.96}}) {
          const double r0 = r[0], r1 = r[1];
          const Q4 q{{pt(f, u0 + s * 1.0, y + r0, 0.02), pt(f, u0 + s * 1.0, y + r0, 1.0), pt(f, u0 + s * 1.0, y + r1, 1.0), pt(f, u0 + s * 1.0, y + r1, 0.02)}};
          m.quad(q, V3{s * f.tx, 0, s * f.tz}, UVN, AP_ESC, ST);
          m.quad({{q[1], q[0], q[3], q[2]}}, V3{-s * f.tx, 0, -s * f.tz}, UVN, AP_ESC, ST);
        }
        if (fl > 1) {
          const double dir = fl % 2 == 0 ? 1 : -1, uc = u0 + dir * 0.4, yb = FLOORS[fl - 1][0] - 0.55;
          const Q4 q{{pt(f, uc - 0.3, yb, 1.02), pt(f, uc + 0.3, yb, 1.02), pt(f, uc + 0.3 - dir * 0.9, y, 1.02), pt(f, uc - 0.3 - dir * 0.9, y, 1.02)}};
          m.quad(q, V3{f.nx, 0, f.nz}, UVN, AP_ESC, ST);
          m.quad({{q[1], q[0], q[3], q[2]}}, V3{-f.nx, 0, -f.nz}, UVN, AP_ESC, ST);
        }
      }
      const double gx = A.x + f.tx * u0, gz = A.z + f.tz * u0, gg = gnd(gx, gz);
      panel(f, u0 - 1.65, u0 + 1.65, gg, gg + 3.0, 0.05, AP_TRIM, ST);
      panel(f, u0 - 1.45, u0 + 1.45, gg, gg + 2.85, 0.09, AP_DOOR, ST);
    }
  }

  {
    const double R = 3.1, kx = C.x - nS.x * 1.9 - nF.x * 1.9, kz = C.z - nS.z * 1.9 - nF.z * 1.9;
    std::vector<P2> TV;
    for (double deg : {-22.5, 22.5, 67.5, 112.5}) {
      const double al = (deg * M_PI) / 180, c = jsCos(al), s = jsSin(al);
      TV.push_back({kx + R * (c * nF.x + s * nS.x) + 0, kz + R * (c * nF.z + s * nS.z) + 0});
    }
    std::vector<ApFr> fr;
    for (int k = 0; k < 3; k++) fr.push_back(apFrame(TV[k], TV[k + 1]));
    const double PR = 0.28;
    const double gC = gnd(C.x, C.z);
    for (int k = 0; k < 3; k++) {
      const ApFr& g = fr[k];
      panel(g, 0, g.l, YB, Y_EAVE, PR, AP_WALL, ST);
      panel(g, -0.05, g.l + 0.05, Y_BAY - 0.3, Y_BAY + 0.1, PR + 0.06, AP_TRIM, ST);
      panel(g, -0.05, g.l + 0.05, Y_EAVE - 0.55, Y_EAVE - 0.05, PR + 0.08, AP_TRIM, ST);
      slab(g, -0.1, g.l + 0.1, Y_BAY - 0.6, Y_BAY - 0.1, -0.1, PR + 0.55, AP_TRIM);
      slab(g, -0.1, g.l + 0.1, Y_BAY + 0.1, Y_BAY + 0.95, PR + 0.4, PR + 0.58, AP_TRIM);
      slab(g, -0.14, g.l + 0.14, Y_BAY + 0.95, Y_BAY + 1.1, PR + 0.36, PR + 0.62, AP_TRIM);
      for (double u : {0.0, g.l}) slab(g, u - 0.17, u + 0.17, Y_BAY + 0.1, Y_BAY + 1.3, PR + 0.37, PR + 0.63, AP_TRIM);
      for (int fl = 2; fl < 7; fl++) win(g, g.l / 2, FLOORS[fl][0], FLOORS[fl][1], 0.55, true, PR);
      slab(g, g.l / 2 - 0.9, g.l / 2 + 0.9, FLOORS[3][0] - 0.3, FLOORS[3][0] - 0.12, PR, PR + 0.1, AP_TRIM);
    }
    {
      struct Cap { P2 P; double d; P2 back; };
      for (const Cap& cp : {Cap{TV[0], -1, nF}, Cap{TV[3], 1, nS}}) {
        const ApFr& g = fr[cp.d < 0 ? 0 : 2];
        const P2 Qq{cp.P.x - cp.back.x * 1.4, cp.P.z - cp.back.z * 1.4};
        m.quad({{V3{cp.P.x, YB, cp.P.z}, V3{Qq.x, YB, Qq.z}, V3{Qq.x, Y_EAVE, Qq.z}, V3{cp.P.x, Y_EAVE, cp.P.z}}}, V3{cp.d * g.tx, 0, cp.d * g.tz}, UVN, AP_WALL, ST);
      }
    }
    {
      const ApFr& g = fr[1];
      const double u = g.l / 2, cx = g.a.x + g.tx * u + g.nx * PR, cz = g.a.z + g.tz * u + g.nz * PR;
      emOpening(m, cx, cz, g.tx, g.tz, g.nx, g.nz, gC, gC + 3.0, 1.15, 1.2, AP_TRIM, ST, 0.07, 8);
      emOpening(m, cx, cz, g.tx, g.tz, g.nx, g.nz, gC, gC + 2.95, 0.88, 1.0, AP_DOOR, ST, 0.12, 8);
      panel(g, u - 0.55, u + 0.55, Y_BAY - 1.5, Y_BAY - 0.85, PR + 0.08, AP_TRIM, ST);
      for (int s : {-1, 1}) slab(g, u + s * 1.25 - 0.14, u + s * 1.25 + 0.14, gC, gC + 3.9, PR, PR + 0.2, AP_TRIM);
      const double w = 1.4, yA = Y_EAVE + 4.6, pr0 = PR + 0.05;
      tri(pt(g, u - w, Y_EAVE, pr0), pt(g, u + w, Y_EAVE, pr0), pt(g, u, yA, pr0), AP_TRIM, ST, V3{g.nx, 0, g.nz});
      tri(pt(g, u - w + 0.28, Y_EAVE + 0.1, pr0 + 0.03), pt(g, u + w - 0.28, Y_EAVE + 0.1, pr0 + 0.03), pt(g, u, yA - 0.6, pr0 + 0.03), AP_WALL, ST, V3{g.nx, 0, g.nz});
      for (double du : {-0.55, 0.55}) win(g, u + du, Y_EAVE + 0.6, Y_EAVE + 2.2, 0.3, true, pr0 + 0.02);
      slab(g, u - 0.09, u + 0.09, yA - 0.1, yA + 0.7, pr0 - 0.09, pr0 + 0.09, AP_TRIM);
    }
    const V3 apex{kx + (nF.x + nS.x) * 0.45, Y_EAVE + 5.4, kz + (nF.z + nS.z) * 0.45};
    for (int k = 0; k < 3; k++) {
      const ApFr& g = fr[k];
      const V3 p0 = pt(g, 0, Y_EAVE, PR), p1 = pt(g, g.l, Y_EAVE, PR);
      tri(p0, p1, apex, AP_SLATE, TL, V3{g.nx * 0.6, 0.8, g.nz * 0.6});
    }
    tri(pt(fr[2], fr[2].l, Y_EAVE, PR), pt(fr[0], 0, Y_EAVE, PR), apex, AP_SLATE_DK, TL, V3{-nF.x - nS.x, 0.2, -nF.z - nS.z});
    boxAlong(m, apex[0], apex[1] + 0.35, apex[2], 0.07, 0.5, 0.07, 0, AP_TRIM, ST);
  }

  auto chim = [&](const ApInfo& e, double fr_, double d, bool big = false) {
    const double cx = e.a.x + e.tx * e.l * fr_ - e.nx * d, cz = e.a.z + e.tz * e.l * fr_ - e.nz * d;
    const double h = jsAtan2(e.nx, e.nz), y0 = surf(d) - 0.3, top = 30.1;
    boxAlong(m, cx, (y0 + top) / 2, cz, big ? 0.8 : 0.5, (top - y0) / 2, big ? 0.6 : 0.42, h, AP_CHIM, ST);
    boxAlong(m, cx, top + 0.1, cz, big ? 0.95 : 0.65, 0.12, big ? 0.75 : 0.55, h, AP_TRIM, ST);
  };
  const ApInfo* hFront = &hinfo[0]; const ApInfo* hEast = &hinfo[0]; const ApInfo* hBack = &hinfo[0];
  for (const ApInfo& e : hinfo) { if (e.nz < hFront->nz) hFront = &e; }
  for (const ApInfo& e : hinfo) { if (e.nx > hEast->nx) hEast = &e; }
  for (const ApInfo& e : hinfo) { if (e.nz > hBack->nz) hBack = &e; }
  chim(*hFront, 0.22, 4.8); chim(*hFront, 0.52, 5.3, true); chim(*hFront, 0.8, 4.6);
  chim(*hEast, 0.4, 4.9); chim(*hEast, 0.75, 5.0);
  chim(*hBack, 0.4, 4.8);

  const size_t base = out.positions.size() / 3;
  out.positions.insert(out.positions.end(), m.positions.begin(), m.positions.end());
  out.normals.insert(out.normals.end(), m.normals.begin(), m.normals.end());
  out.uvs.insert(out.uvs.end(), m.uvs.begin(), m.uvs.end());
  out.colors.insert(out.colors.end(), m.colors.begin(), m.colors.end());
  for (uint32_t idx : m.indices) out.indices.push_back((uint32_t)base + idx);
}

inline bool has(const std::string& key) {
  return key == "pier43FerryArch" || key == "thePacific_2121_Webster" || key == "chinaBasinLanding_185_Berry" || key == "zyngaHQ_650_Townsend" || key == "gapHQ_2_Folsom" || key == "ritzCarlton_600_Stockton" || key == "mallochBuilding_1360_Montgomery" || key == "fugaziBank_4_Columbus" || key == "templeEmanuEl" || key == "whittierMansion_2090_Jackson" || key == "zincApartments_8th_Brannan" || key == "brannanApartments_200_Brannan" || key == "apartments_2400_Pacific";
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "pier43FerryArch") { pier43FerryArch(out, fit); return true; }
  if (key == "thePacific_2121_Webster") { thePacific_2121_Webster(out, fit); return true; }
  if (key == "chinaBasinLanding_185_Berry") { chinaBasinLanding_185_Berry(out, fit); return true; }
  if (key == "zyngaHQ_650_Townsend") { zyngaHQ_650_Townsend(out, fit); return true; }
  if (key == "gapHQ_2_Folsom") { gapHQ_2_Folsom(out, fit); return true; }
  if (key == "ritzCarlton_600_Stockton") { ritzCarlton_600_Stockton(out, fit); return true; }
  if (key == "mallochBuilding_1360_Montgomery") { mallochBuilding_1360_Montgomery(out, fit); return true; }
  if (key == "fugaziBank_4_Columbus") { fugaziBank_4_Columbus(out, fit); return true; }
  if (key == "templeEmanuEl") { templeEmanuEl(out, fit); return true; }
  if (key == "whittierMansion_2090_Jackson") { whittierMansion_2090_Jackson(out, fit); return true; }
  if (key == "zincApartments_8th_Brannan") { zincApartments_8th_Brannan(out, fit); return true; }
  if (key == "brannanApartments_200_Brannan") { brannanApartments_200_Brannan(out, fit); return true; }
  if (key == "apartments_2400_Pacific") { apartments_2400_Pacific(out, fit); return true; }
  return false;
}
}  // namespace sf_notable_i_ts
}  // namespace geo
