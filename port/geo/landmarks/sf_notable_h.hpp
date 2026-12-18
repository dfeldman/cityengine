// landmarks/sf/districts/notable.ts — remaining notable builders (lmT13b). Line-by-line; `// notable.ts:N` tags. sign() is a documented no-op: omitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_notable_g.hpp"

namespace geo {
namespace sf_notable_h_ts {
inline double jsHypot2(double a, double b) { return jsHypot({a, b}); }


using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using std::array;

// the ring preamble WITHOUT the winding fix (fit.ring or the box, closing vertex dropped)
inline Ring ringKeep(const Fit& fit) {
  Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && jsHypot2(ring[0].x - ring.back().x, ring[0].z - ring.back().z) < 0.3) ring.pop_back();
  return ring;
}

// notable.ts:7195
inline const Rgb MK_WALL{0.72, 0.67, 0.55}, MK_STONE{0.69, 0.65, 0.56}, MK_GROOVE{0.6, 0.56, 0.47}, MK_TRIM{0.83, 0.79, 0.69}, MK_PLINTH{0.12, 0.115, 0.115}, MK_GLASS{0.14, 0.17, 0.2}, MK_AWN{0.16, 0.18, 0.17};

// notable.ts:7215
inline void markerHotel_501_Geary(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), AS = surfaceTag("ashlar"), GL = surfaceTag("glass"), CN = surfaceTag("concrete");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y0 = -3, YP = 1.5, YB = 8.6, FS = 2.5, YS = YB + 0.6, YT = YS + 7 * FS, YC = YT + 0.6, YF = YC + 2.0, YFT = YF + 0.9, YTOP = YFT + 0.9;
  struct Info { P2 a, b; double l, tx, tz, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({a, b, l, (b.x - a.x) / l, (b.z - a.z) / l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  std::vector<P2> vo;
  for (int k = 0; k < n; k++) {
    const Info& e0 = info[(k + n - 1) % n]; const Info& e1 = info[k];
    const double kk = jsMax(0.35, 1 + e0.nx * e1.nx + e0.nz * e1.nz);
    vo.push_back({(e0.nx + e1.nx) / kk, (e0.nz + e1.nz) / kk});
  }
  int fi = -1;
  for (int i = 0; i < n; i++) { const Info& e = info[i]; if (e.nz < -0.7 && e.l > 10 && (fi < 0 || e.l > info[fi].l)) fi = i; }
  int ti = -1;
  for (int j : {(fi + 1) % n, (fi + n - 1) % n}) if (fi >= 0 && info[j].l > 10 && std::fabs(info[j].nx) > 0.6) ti = j;
  const int corner = (fi < 0 || ti < 0) ? -1 : (ti == (fi + 1) % n ? ti : fi);
  for (int ei = 0; ei < n; ei++) {
    const P2 a = info[ei].a; const double l = info[ei].l, tx = info[ei].tx, tz = info[ei].tz, nx = info[ei].nx, nz = info[ei].nz;
    if (l < 0.5) continue;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      if (u1 - u0 < 0.01) return;
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, ST);
    };
    const bool street = ei == fi || ei == ti;
    const P2 va = vo[ei], vb = vo[(ei + 1) % n];
    auto A = [&](double y, double off) -> V3 { return {a.x + va.x * off, y, a.z + va.z * off}; };
    auto B = [&](double y, double off) -> V3 { return {info[ei].b.x + vb.x * off, y, info[ei].b.z + vb.z * off}; };
    panel(0, l, Y0, YC, 0, MK_WALL, ST);
    out.quad({{A(YC, 0), B(YC, 0), B(YF, 1.5), A(YF, 1.5)}}, V3{nx * 0.72, -0.69, nz * 0.72}, UVN, MK_TRIM, ST);
    out.quad({{A(YF, 1.5), B(YF, 1.5), B(YFT, 1.5), A(YFT, 1.5)}}, V3{nx, 0, nz}, UVN, MK_TRIM, ST);
    out.quad({{A(YFT, 1.5), B(YFT, 1.5), B(YTOP, -1.0), A(YTOP, -1.0)}}, V3{nx * 0.6, 0.8, nz * 0.6}, UVN, MK_TRIM, ST);
    if (l < 3) continue;
    if (street) {
      for (double u = 0.9; u < l - 0.6; u += 1.7) slab(u, u + 0.45, YC - 0.1, YF - 0.45, 0.02, 0.7, MK_TRIM);
      out.quad({{A(YF, 1.5), B(YF, 1.5), B(YF, 0.0), A(YF, 0.0)}}, V3{0, -1, 0}, UVN, MK_GROOVE, ST);
    }
    if (!street) {
      const double cols = jsMax(1, jsRound(l / 4.5));
      for (int c = 0; c < cols; c++) {
        const double uc = l * (c + 0.5) / cols;
        for (int f = 0; f < 8; f++) panel(uc - 0.45, uc + 0.45, 3.4 + f * 3.0, 4.9 + f * 3.0, 0.04, MK_GLASS, GL);
      }
      continue;
    }
    panel(0, l, Y0, YP, 0.1, MK_PLINTH, CN);
    panel(0, l, YP, YB, 0.06, MK_STONE, AS);
    for (double y = YP + 0.5; y < YB - 0.2; y += 0.8) panel(0, l, y, y + 0.07, 0.1, MK_GROOVE, AS);
    slab(0, l, YB - 0.1, YB + 0.5, 0, 0.35, MK_TRIM);
    slab(0, l, YT - 0.2, YT + 0.15, 0, 0.3, MK_TRIM);
    const double nc = jsMax(2, jsRound((l - 1.6) / 3.1)), pit = (l - 1.6) / nc;
    auto ARCH = [&](double uc, double hw, double ys, double yt, double pr, const Rgb& c, double tag) {
      const double R = hw, spring = yt - R; const int N = 8;
      auto x = [&](int i) -> double { return uc - hw + (2 * hw * i) / N; };
      auto top = [&](int i) -> double { return spring + std::sqrt(jsMax(0, R * R - (x(i) - uc) * (x(i) - uc))); };
      for (int i = 0; i < N; i++) out.quad({{P(x(i), ys, pr), P(x(i + 1), ys, pr), P(x(i + 1), top(i + 1), pr), P(x(i), top(i), pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    for (int c = 0; c < nc; c++) {
      const double uc = 0.8 + pit * (c + 0.5);
      ARCH(uc, 1.45, YP + 0.35, YB - 0.7, 0.1, MK_TRIM, ST);
      ARCH(uc, 1.2, YP + 0.7, YB - 1.0, 0.13, MK_GLASS, GL);
      panel(uc - 0.04, uc + 0.04, YP + 0.7, YB - 2.2, 0.16, MK_TRIM, ST);
      for (double y : {YP + 2.3, YP + 3.6}) panel(uc - 1.2, uc + 1.2, y, y + 0.07, 0.16, MK_TRIM, ST);
      if (c % 3 == 1) slab(uc - 1.3, uc + 1.3, YP + 2.6, YP + 2.9, 0.1, 1.2, MK_AWN);
      for (int f = 0; f < 7; f++) {
        const double y = YS + f * FS + 0.45;
        panel(uc - 0.98, uc + 0.98, y - 0.15, y + 1.8, 0.05, MK_TRIM, ST);
        panel(uc - 0.84, uc + 0.84, y, y + 1.65, 0.09, MK_GLASS, GL);
        panel(uc - 0.03, uc + 0.03, y, y + 1.65, 0.11, MK_TRIM, ST);
        panel(uc - 0.84, uc + 0.84, y + 0.8, y + 0.86, 0.11, MK_TRIM, ST);
      }
    }
    for (double u0 : {0.0, l - 0.7}) panel(u0, u0 + 0.7, YB, YC, 0.08, MK_GROOVE, ST);
  }
  Ring top;
  for (int k = 0; k < n; k++) top.push_back({ring[k].x - vo[k].x * 1.0, ring[k].z - vo[k].z * 1.0});
  capPolygonWithHoles(out, {top}, YTOP, MK_GROOVE, ST);
  if (corner >= 0) {
    const P2 p = ring[corner], d = vo[corner];
    const double cx = p.x - d.x * 1.7, cz = p.z - d.z * 1.7;
    const double hd = std::atan2(info[fi].nx, info[fi].nz);
    boxAlong(out, cx, (YTOP + YTOP + 2.6) / 2, cz, 2.5, 1.3, 2.5, hd, MK_WALL, ST);
    boxAlong(out, cx, YTOP + 2.7, cz, 2.9, 0.15, 2.9, hd, MK_TRIM, ST);
    const double s = std::sin(hd), co = std::cos(hd);
    auto C = [&](double dx, double dz, double y) -> V3 { return {cx + dx * co + dz * s, y, cz - dx * s + dz * co}; };
    const double r = 2.5, y0 = YTOP + 2.8, y1 = YTOP + 5.4;
    const double cs[4][2] = {{-r, r}, {r, r}, {r, -r}, {-r, -r}};
    for (int i = 0; i < 4; i++) {
      const double x0 = cs[i][0], z0 = cs[i][1], x1 = cs[(i + 1) % 4][0], z1 = cs[(i + 1) % 4][1];
      const double mx = (x0 + x1) / 2, mz = (z0 + z1) / 2;
      const V3 nrm{mx * co + mz * s, 0.5, -mx * s + mz * co};
      out.quad({{C(x0, z0, y0), C(x1, z1, y0), C(0, 0, y1), C(0, 0, y1)}}, nrm, UVN, MK_TRIM, ST);
    }
  }
}

// notable.ts:3228
inline const Rgb FC_IV{0.937, 0.925, 0.894}, FC_SH{0.784, 0.776, 0.753}, FC_LINE{0.84, 0.83, 0.8}, FC_DOOR{0.24, 0.15, 0.13}, FC_GLASS{0.16, 0.18, 0.22}, FC_ROOF{0.8, 0.8, 0.78};

// notable.ts:3248
inline void fourthChurchScientist_300_Funston(MeshBuilder& out, const Fit& fit) {
  const double FC_CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const Ring ring = ringKeep(fit);
  const int n = (int)ring.size();
  double zmin0 = INFINITY;
  for (const P2& p : ring) zmin0 = jsMin(zmin0, p.z);
  struct Fe { int i; double x0, x1, z; };
  std::vector<Fe> fe;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    if ((b.x - a.x) / l > 0.9 && l > 2 && (a.z + b.z) / 2 < zmin0 + 3.5) fe.push_back({i, a.x, b.x, (a.z + b.z) / 2});
  }
  std::stable_sort(fe.begin(), fe.end(), [](const Fe& p, const Fe& q) { return p.x0 < q.x0; });
  std::vector<std::vector<Fe>> groups;
  for (const Fe& e : fe) {
    if (!groups.empty() && e.x0 - groups.back().back().x1 < 3) groups.back().push_back(e); else groups.push_back({e});
  }
  auto span = [](const std::vector<Fe>& g) { return g.back().x1 - g[0].x0; };
  std::stable_sort(groups.begin(), groups.end(), [&](const std::vector<Fe>& p, const std::vector<Fe>& q) { return span(q) - span(p) < 0; });
  const std::vector<Fe> grp = groups.empty() ? std::vector<Fe>{{-1, -fit.hx, fit.hx, -fit.hz}} : groups[0];
  double zf = INFINITY;
  for (const Fe& e : grp) zf = jsMin(zf, e.z);
  std::vector<Fe> porch;
  for (const Fe& e : grp) if (e.z < zf + 1.5) porch.push_back(e);
  std::vector<bool> isFront;
  for (int i = 0; i < n; i++) { bool f = false; for (const Fe& e : porch) if (e.i == i) f = true; isFront.push_back(f); }
  double px0 = INFINITY, px1 = -INFINITY;
  for (const Fe& e : porch) { px0 = jsMin(px0, e.x0); px1 = jsMax(px1, e.x1); }
  const double gx0 = grp[0].x0, gx1 = grp.back().x1;
  const double c0 = (px0 + px1) / 2;
  const double PW = px1 - px0;
  const double gP = jsMin(4, jsMax(0, fit.groundAt ? fit.groundAt(c0, zf - 2) : (fit.grade ? *fit.grade : 0)));
  const double H1 = gP + 14.4, TOP = gP + 16.4, PLAT = gP + 1.7, COL1 = gP + 11.6;
  double depz = zf + 3.1;
  for (const Fe& e : grp) if (e.z >= zf + 1.5) { depz = e.z; break; }
  const double DEP = jsMin(5.6, jsMax(2.6, depz - zf)), PIER = jsMin(3.4, PW / 6);
  auto bx = [&](double x0, double x1, double d0, double d1, double y0, double y1, const Rgb& c) {
    boxAlong(out, (x0 + x1) / 2, (y0 + y1) / 2, zf + (d0 + d1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (d1 - d0) / 2, 0, c, FC_CN);
  };
  const double xa = c0 - PW / 2, xb = c0 + PW / 2;
  auto fF = [&](double x0, double x1, double d, double y0, double y1, const Rgb& c, double tag) {
    out.quad({{{x1, y0, zf + d}, {x0, y0, zf + d}, {x0, y1, zf + d}, {x1, y1, zf + d}}}, V3{0, 0, -1}, UVN, c, tag);
  };
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot2(b.x - a.x, b.z - a.z);
    if (l < 0.5 || isFront[i]) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l, nx = tz, nz = -tx;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    const double h = std::atan2(nx, nz);
    panel(0, l, 0, H1, 0, FC_IV, FC_CN);
    if (l > 5) {
      const double k = jsMax(1, jsRound((l - 1.2) / 6.2));
      for (int j = 0; j <= k; j++) {
        const double u = 0.6 + ((l - 1.2) * j) / k;
        const V3 p = P(u, 0, 0.2);
        boxAlong(out, p[0], (gP + 0.4 + H1 - 0.3) / 2, p[2], 0.45, (H1 - 0.7 - gP - 0.4) / 2, 0.2, h, FC_IV, FC_CN);
      }
      for (int j = 0; j < k; j++) {
        const double u = 0.6 + ((l - 1.2) * (j + 0.5)) / k;
        panel(u - 0.9, u + 0.9, gP + 4.8, gP + 11.2, 0.04, FC_SH, FC_CN);
        panel(u - 0.7, u + 0.7, gP + 5.0, gP + 10.6, 0.08, FC_GLASS, GL);
        panel(u - 0.45, u + 0.45, gP + 10.6, gP + 11.0, 0.08, FC_GLASS, GL);
      }
    }
    const double cx = a.x + tx * l / 2, cz = a.z + tz * l / 2;
    boxAlong(out, cx + nx * 0.4, H1 - 0.55, cz + nz * 0.4, l / 2 + 0.3, 0.55, 0.4, h, FC_IV, FC_CN);
    boxAlong(out, cx + nx * 0.7, H1 + 0.2, cz + nz * 0.7, l / 2 + 0.5, 0.2, 0.7, h, FC_IV, FC_CN);
  }
  capPolygonWithHoles(out, {ring}, H1 + 0.4, FC_ROOF, FC_CN);
  double zmax = -INFINITY;
  for (const P2& p : ring) zmax = jsMax(zmax, p.z);
  bx(gx0 + 1.0, gx1 - 1.0, 0.6, zmax - zf - 6, H1 + 0.4, TOP, FC_IV);
  bx(gx0 + 0.7, gx1 - 0.7, 0.3, zmax - zf - 5.7, TOP, TOP + 0.35, FC_LINE);
  const double xi0 = xa + PIER, xi1 = xb - PIER;
  bx(xa, xi0, 1.9, DEP, 0, COL1, FC_IV);
  bx(xi1, xb, 1.9, DEP, 0, COL1, FC_IV);
  bx(xa, xi0, 0.3, 1.9, 0, PLAT, FC_IV);
  bx(xi1, xb, 0.3, 1.9, 0, PLAT, FC_IV);
  for (double xm : {xa + PIER / 2, xb - PIER / 2}) {
    fF(xm - 0.6, xm + 0.6, 1.88, gP + 7.9, gP + 9.1, FC_SH, FC_CN);
    fF(xm - 0.35, xm + 0.35, 1.86, gP + 8.15, gP + 8.85, FC_LINE, FC_CN);
    fF(xm - 0.45, xm + 0.45, 1.88, gP + 3.6, gP + 6.0, FC_GLASS, GL);
  }
  bx(xi0, xi1, 0.5, DEP, 0, PLAT, FC_IV);
  fF(xi0, xi1, DEP - 0.02, PLAT, COL1, FC_SH, FC_CN);
  const double doorW = 2.3;
  double dxs[3];
  for (int j = -1; j <= 1; j++) dxs[j + 1] = c0 + j * ((xi1 - xi0) / 3.2);
  for (double x : dxs) {
    fF(x - doorW / 2 - 0.25, x + doorW / 2 + 0.25, DEP - 0.05, PLAT, PLAT + 7.0, FC_IV, FC_CN);
    fF(x - doorW / 2, x + doorW / 2, DEP - 0.1, PLAT, PLAT + 5.2, FC_DOOR, FC_CN);
    fF(x - doorW / 2 + 0.1, x + doorW / 2 - 0.1, DEP - 0.12, PLAT + 5.2, PLAT + 6.0, FC_SH, FC_CN);
    fF(x - 0.55, x + 0.55, DEP - 0.1, PLAT + 8.4, PLAT + 9.4, FC_GLASS, GL);
  }
  out.quad({{{xi0, COL1, zf + DEP}, {xi1, COL1, zf + DEP}, {xi1, COL1, zf}, {xi0, COL1, zf}}}, V3{0, -1, 0}, UVN, FC_SH, FC_CN);
  for (int j = 1; j <= 7; j++) bx(xa - 0.3, xb + 0.3, -0.6 * (8 - j), 0.5, 0, gP + (PLAT - gP) * ((double)j / 7), FC_IV);
  bx(xa - 0.6, xa + 0.7, -4.8, 0.5, 0, PLAT + 0.7, FC_IV);
  bx(xb - 0.7, xb + 0.6, -4.8, 0.5, 0, PLAT + 0.7, FC_IV);
  for (double x : {xa + 0.05, xb - 0.05}) {
    prism(out, x, zf - 4.2, PLAT + 0.7, PLAT + 1.2, 0.45, 8, FC_IV, FC_CN);
    prism(out, x, zf - 4.2, PLAT + 1.2, PLAT + 2.3, 0.4, 8, FC_IV, FC_CN, 0.2);
  }
  const double S = (PW - 4) / 5;
  ColumnOpts co1; co1.order = ColumnOrder::ionic; co1.tag = FC_CN; co1.heading = M_PI; co1.trim = FC_IV; co1.flutes = true;
  for (int i = 0; i < 6; i++) {
    const double x = c0 + (i - 2.5) * S;
    classicalColumn(out, x, zf + 0.9, PLAT, COL1, 0.78, FC_IV, co1);
  }
  ColumnOpts co2 = co1;
  for (double x : {c0 - 2.5 * S, c0 + 2.5 * S}) classicalColumn(out, x, zf + 4.1, PLAT, COL1, 0.7, FC_IV, co2);
  bx(xa, xb, 0.1, 0.0 + DEP, COL1, COL1 + 1.0, FC_IV);
  bx(xa - 0.1, xb + 0.1, -0.15, DEP, COL1 + 1.0, COL1 + 2.2, FC_IV);
  fF(xa + 2.5, xb - 2.5, -0.17, COL1 + 1.4, COL1 + 1.9, FC_SH, FC_CN);
  bx(xa - 0.4, xb + 0.4, -0.9, DEP, COL1 + 2.2, COL1 + 3.0, FC_IV);
  bx(xa + 0.2, xb - 0.2, -0.1, 3.4, COL1 + 3.0, TOP + 0.3, FC_IV);
  { SignSpec ss; ss.type = "flat"; ss.text = "FOURTH CHURCH OF CHRIST SCIENTIST"; ss.h = 0.42; ss.w = jsMin(xb - xa - 7, 19); ss.face = "roman"; ss.colour = Rgb{0.55, 0.53, 0.5}; ss.tracking = 0.18; ss.lit = "none"; sign(out, ss, signPoint(c0, TOP - 1.05, zf - 0.12, SIGN_PI)); }  // notable.ts:3375
  bx(xa + 0.2, xb - 0.2, -0.3, 3.4, TOP + 0.3, TOP + 0.55, FC_LINE);
  const double urns[6][2] = {{xa + 0.9, -0.1}, {xb - 0.9, -0.1}, {xa + 0.9, 2.6}, {xb - 0.9, 2.6}, {c0 - 5, -0.1}, {c0 + 5, -0.1}};
  for (const auto& u : urns) {
    const double x = u[0], d = u[1], y = TOP + 0.55;
    prism(out, x, zf + d, y, y + 0.4, 0.5, 8, FC_IV, FC_CN);
    prism(out, x, zf + d, y + 0.4, y + 1.5, 0.38, 8, FC_IV, FC_CN, 0.52);
    prism(out, x, zf + d, y + 1.5, y + 1.8, 0.2, 8, FC_IV, FC_CN);
  }
}

// notable.ts:4921
inline const Rgb SP_BRICK{0.36, 0.16, 0.13}, SP_BRICK_DK{0.27, 0.115, 0.095}, SP_DARK{0.145, 0.16, 0.176}, SP_ROOF{0.06, 0.065, 0.075}, SP_GLASS{0.25, 0.31, 0.37}, SP_GLASS_GR{0.34, 0.45, 0.47};

struct Edge2 { int i; P2 a, b; double l, nx, nz; };
// edgesOf shared by stripeHQ_510_Townsend (notable.ts:4958)
inline std::vector<Edge2> edgesOf(const Ring& r) {
  std::vector<Edge2> o;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    o.push_back({(int)i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  return o;
}
// inward mitre offset by d (negative grows the ring) (notable.ts:4964)
inline Ring insetN(const Ring& r, double d) {
  const std::vector<Edge2> e = edgesOf(r); const size_t n = r.size();
  Ring o;
  for (size_t i = 0; i < n; i++) {
    const Edge2& e0 = e[(i + n - 1) % n]; const Edge2& e1 = e[i];
    const double k = 1 + e0.nx * e1.nx + e0.nz * e1.nz;
    o.push_back({r[i].x - ((e0.nx + e1.nx) / k) * d, r[i].z - ((e0.nz + e1.nz) / k) * d});
  }
  return o;
}
// the qd quad of stripeHQ (winding fixed against the normal) (notable.ts:4994)
inline void qdTo(MeshBuilder& m, const std::array<V3, 4>& pts, const V3& nrm, const Rgb& c, double tag) {
  const V3 e1{pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2]};
  const V3 e2{pts[3][0] - pts[0][0], pts[3][1] - pts[0][1], pts[3][2] - pts[0][2]};
  const double cx = e1[1] * e2[2] - e1[2] * e2[1], cy = e1[2] * e2[0] - e1[0] * e2[2], cz = e1[0] * e2[1] - e1[1] * e2[0];
  const bool ok = cx * nrm[0] + cy * nrm[1] + cz * nrm[2] < 0;
  if (ok) m.quad(pts, nrm, UVN, c, tag); else m.quad({{pts[0], pts[3], pts[2], pts[1]}}, nrm, UVN, c, tag);
}

// notable.ts:4939
inline void stripeHQ_510_Townsend(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  Ring simple = ring;
  for (;;) {
    const std::vector<Edge2> e = edgesOf(simple);
    int k = -1; double best = 6;
    for (size_t i = 0; i < e.size(); i++) if (e[i].l < best) { best = e[i].l; k = (int)i; }
    if (k < 0 || simple.size() <= 4) break;
    simple.erase(simple.begin() + ((k + 1) % simple.size()));
  }
  const std::vector<Edge2> info = edgesOf(ring);
  std::vector<Edge2> fronts;
  for (const Edge2& e : info) if (e.l > 12 && e.nz < -0.85) fronts.push_back(e);
  Edge2 front = info[0];
  if (!fronts.empty()) { front = fronts[0]; for (size_t i = 1; i < fronts.size(); i++) if (fronts[i].l > front.l) front = fronts[i]; }
  else { for (size_t i = 1; i < info.size(); i++) if (info[i].nz < front.nz) front = info[i]; }
  const double Y1 = 4.6, FL = 3.9; const int NF = 5; const double YT = Y1 + FL * NF;
  const double YG = YT + 4.0, YR = YT + 6.0;
  const double RECESS = 0.55;
  for (const Edge2& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.4) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto face = [&](double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
      qdTo(out, {{P(u0, ya, pr), P(u1, ya, pr), P(u1, yb, pr), P(u0, yb, pr)}}, V3{nx, 0, nz}, c, tag);
    };
    auto sideL = [&](double u, double ya, double yb, const Rgb& c) { qdTo(out, {{P(u, ya, 0), P(u, ya, -RECESS), P(u, yb, -RECESS), P(u, yb, 0)}}, V3{tx, 0, tz}, c, BK); };
    auto sideR = [&](double u, double ya, double yb, const Rgb& c) { qdTo(out, {{P(u, ya, 0), P(u, ya, -RECESS), P(u, yb, -RECESS), P(u, yb, 0)}}, V3{-tx, 0, -tz}, c, BK); };
    auto head = [&](double u0, double u1, double y, const Rgb& c) { qdTo(out, {{P(u0, y, 0), P(u1, y, 0), P(u1, y, -RECESS), P(u0, y, -RECESS)}}, V3{0, -1, 0}, c, BK); };
    auto sill = [&](double u0, double u1, double y, const Rgb& c) { qdTo(out, {{P(u0, y, 0), P(u1, y, 0), P(u1, y, -RECESS), P(u0, y, -RECESS)}}, V3{0, 1, 0}, c, BK); };
    if (l < 3.4) { face(0, l, -3, YT, 0, SP_BRICK, BK); continue; }
    const double kb = jsMax(1, jsRound(l / 5.0)), w = l / kb;
    const double pw = w * 0.22;
    const bool isFront = e.i == front.i;
    for (int j = 0; j < kb; j++) {
      const double ua = w * j + (j == 0 ? 0 : pw / 2), ub = w * (j + 1) - (j == kb - 1 ? 0 : pw / 2);
      const double ua2 = j == 0 ? pw / 2 : ua, ub2 = j == kb - 1 ? l - pw / 2 : ub;
      if (j == 0) face(0, ua2, -3, YT, 0, SP_BRICK, BK);
      face(ub2, j == kb - 1 ? l : ub2 + pw, -3, YT, 0, SP_BRICK, BK);
      sideL(ua2, 0, Y1 - 0.5, SP_BRICK_DK); sideR(ub2, 0, Y1 - 0.5, SP_BRICK_DK);
      face(ua2, ub2, 0.15, Y1 - 0.5, -RECESS, SP_GLASS_GR, GL);
      face(ua2, ub2, 0, 0.15, -RECESS, SP_DARK, MT);
      face(ua2, ub2, Y1 - 0.5, Y1 + 0.9, 0, SP_BRICK, BK);
      head(ua2, ub2, Y1 - 0.5, SP_BRICK_DK);
      for (int r = 0; r < NF; r++) {
        const double f = Y1 + FL * r, ya = f + 0.9, yb = f + 3.4;
        sideL(ua2, ya, yb, SP_BRICK_DK); sideR(ub2, ya, yb, SP_BRICK_DK);
        head(ua2, ub2, yb, SP_BRICK_DK); sill(ua2, ub2, ya, SP_BRICK_DK);
        face(ua2, ub2, ya, yb, -RECESS, SP_GLASS, GL);
        const double um = (ua2 + ub2) / 2;
        face(um - 0.05, um + 0.05, ya, yb, -RECESS + 0.04, SP_DARK, MT);
        if (r < NF - 1) face(ua2, ub2, yb, f + FL + 0.9, 0, SP_BRICK, BK);
      }
      face(ua2, ub2, Y1 + FL * (NF - 1) + 3.4, YT, 0, SP_BRICK, BK);
    }
    if (isFront) {
      const double uc = l * 0.55;
      boxAlong(out, a.x + tx * uc + nx * 1.1, Y1 - 0.2, a.z + tz * uc + nz * 1.1, 4.2, 0.18, 1.2, std::atan2(nx, nz), SP_DARK, MT);
      face(uc - 3.5, uc + 3.5, 0.2, Y1 - 0.5, -RECESS + 0.02, Rgb{0.06, 0.07, 0.08}, GL);
    }
  }
  const Ring ring2 = insetN(simple, 3.0);
  capPolygonWithHoles(out, {ring, ring2}, YT, Rgb{0.16, 0.17, 0.18}, BK);
  const std::vector<Edge2> info2 = edgesOf(ring2);
  for (const Edge2& e : info2) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto face = [&](double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
      qdTo(out, {{P(u0, ya, pr), P(u1, ya, pr), P(u1, yb, pr), P(u0, yb, pr)}}, V3{nx, 0, nz}, c, tag);
    };
    face(0, l, YT, YG, 0, Rgb{0.13, 0.17, 0.21}, GL);
    const double k = jsMax(2, jsRound(l / 2.4));
    for (int j = 0; j <= k; j++) {
      const double u = (l * j) / k;
      face(jsMax(0, u - 0.07), jsMin(l, u + 0.07), YT, YG, 0.05, SP_DARK, MT);
    }
    face(0, l, YT + 1.9, YT + 2.0, 0.05, SP_DARK, MT);
  }
  const Ring ringO = insetN(ring2, -0.7), ring3 = insetN(ring2, 3.2);
  const std::vector<Edge2> eO = edgesOf(ringO);
  const int n2 = (int)ring2.size();
  for (int i = 0; i < n2; i++) {
    const P2 a = ringO[i], b = ringO[(i + 1) % n2], a3 = ring3[i], b3 = ring3[(i + 1) % n2];
    const double nx = eO[i].nx, nz = eO[i].nz;
    qdTo(out, {{{a.x, YG - 0.3, a.z}, {b.x, YG - 0.3, b.z}, {b.x, YG + 0.4, b.z}, {a.x, YG + 0.4, a.z}}}, V3{nx, 0, nz}, SP_ROOF, MT);
    const double sl = jsOr1(jsHypot2(YR - YG - 0.4, 3.9));
    const V3 sn{nx * (YR - YG - 0.4) / sl, 3.9 / sl, nz * (YR - YG - 0.4) / sl};
    qdTo(out, {{{a.x, YG + 0.4, a.z}, {b.x, YG + 0.4, b.z}, {b3.x, YR, b3.z}, {a3.x, YR, a3.z}}}, sn, SP_ROOF, MT);
    qdTo(out, {{{a.x, YG - 0.3, a.z}, {b.x, YG - 0.3, b.z}, {ring2[(i + 1) % n2].x, YG - 0.3, ring2[(i + 1) % n2].z}, {ring2[i].x, YG - 0.3, ring2[i].z}}}, V3{0, -1, 0}, SP_ROOF, MT);
  }
  capPolygonWithHoles(out, {ring3}, YR, SP_ROOF, MT);
}

// notable.ts:2330
inline const Rgb AU_BRICK{0.55, 0.245, 0.18}, AU_BRICK_LT{0.6, 0.28, 0.2}, AU_TRIM{0.85, 0.8, 0.72}, AU_SLATE{0.34, 0.38, 0.43}, AU_SLATE_DK{0.27, 0.3, 0.35}, AU_SKY{0.52, 0.6, 0.62}, AU_SHOP{0.17, 0.17, 0.18}, AU_GLASS{0.12, 0.15, 0.18}, AU_PANEL{0.8, 0.77, 0.7};

// notable.ts:2357
inline void audiffredBuilding_100_Embarcadero(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y_SHOP = 4.3, Y_FR = 5.1, Y_COR = 9.5, Y_EAVE = 10.2, Y_BREAK = 13.8, Y_TOP = 15.0;
  const double D_BREAK = 1.8, D_TOP = 4.2;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  auto best = [&](double (*fn)(const Info&)) -> int {
    int bi = 0;
    for (const Info& e : info) if (fn(e) + e.l * 0.002 > fn(info[bi]) + info[bi].l * 0.002) bi = e.i;
    return bi;
  };
  const int fi = best([](const Info& e) { return -e.nz; }), si = best([](const Info& e) { return -e.nx; });
  auto inset = [&](double d) {
    Ring r;
    for (int i = 0; i < n; i++) {
      const Info& e = info[i]; const Info& p = info[(i + n - 1) % n];
      const double k = 1 + (p.nx * e.nx + p.nz * e.nz);
      r.push_back({e.a.x - ((p.nx + e.nx) / k) * d, e.a.z - ((p.nz + e.nz) / k) * d});
    }
    return r;
  };
  const Ring r1 = inset(D_BREAK), r2 = inset(D_TOP);
  const double rise1 = Y_BREAK - Y_EAVE, rise2 = Y_TOP - Y_BREAK;
  using sf_notable_f_ts::emOpening;
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    const bool street = e.i == fi || e.i == si;
    panel(0, l, -3, Y_COR, 0, AU_BRICK, BK);
    if (street) for (double y = 5.6; y < 9.3; y += 0.9) panel(0, l, y, y + 0.05, 0.015, AU_BRICK_LT, BK);
    slab(-0.1, l + 0.1, Y_COR - 0.35, Y_COR + 0.05, 0, 0.2, AU_TRIM, ST);
    slab(-0.2, l + 0.2, Y_COR + 0.05, Y_EAVE, 0, 0.55, AU_TRIM, ST);
    if (street) for (double u = 0.3; u < l - 0.2; u += 0.5) slab(u, u + 0.25, Y_COR - 0.7, Y_COR - 0.35, 0, 0.14, AU_TRIM, ST);
    const P2 A0 = a, B0 = b, A1 = r1[e.i], B1 = r1[(e.i + 1) % n], A2 = r2[e.i], B2 = r2[(e.i + 1) % n];
    const double sl = jsHypot2(D_BREAK, rise1); const V3 sn{nx * rise1 / sl, D_BREAK / sl, nz * rise1 / sl};
    out.quad({{{A0.x, Y_EAVE, A0.z}, {B0.x, Y_EAVE, B0.z}, {B1.x, Y_BREAK, B1.z}, {A1.x, Y_BREAK, A1.z}}}, sn, UVN, AU_SLATE, TL);
    const double cl2 = jsHypot2(D_TOP - D_BREAK, rise2); const V3 cn{nx * rise2 / cl2, (D_TOP - D_BREAK) / cl2, nz * rise2 / cl2};
    out.quad({{{A1.x, Y_BREAK, A1.z}, {B1.x, Y_BREAK, B1.z}, {B2.x, Y_TOP, B2.z}, {A2.x, Y_TOP, A2.z}}}, cn, UVN, AU_SKY, ST);
    if (street) slab(D_TOP, l - D_TOP, Y_TOP, Y_TOP + 0.4, -D_TOP + 0.05, -D_TOP + 0.2, AU_TRIM, ST);
    if (!street) continue;
    panel(0, l, -3, Y_SHOP, 0.04, AU_SHOP, ST);
    panel(0, l, 0, 1.0, 0.1, AU_PANEL, ST);
    const double kb = jsMax(2, jsRound(l / 3.1));
    for (int j = 0; j < kb; j++) {
      const double u0 = (l * j) / kb, u1 = (l * (j + 1)) / kb;
      panel(u0 + 0.35, u1 - 0.35, 1.2, 3.9, 0.12, AU_GLASS, GL);
      panel(u0 + 0.35, u1 - 0.35, 0.05, 0.95, 0.12, AU_TRIM, ST);
      panel(u0 + 0.5, u1 - 0.5, 0.2, 0.8, 0.14, AU_PANEL, ST);
      panel(u0 + 0.35, u1 - 0.35, 3.0, 3.1, 0.15, AU_SHOP, ST);
    }
    for (int j = 0; j <= kb; j++) slab(jsMin(l - 0.22, jsMax(0.22, (l * j) / kb)) - 0.22, jsMin(l - 0.22, jsMax(0.22, (l * j) / kb)) + 0.22, 0, Y_SHOP, 0, 0.3, AU_SHOP, ST);
    slab(-0.05, l + 0.05, Y_SHOP, Y_FR, 0, 0.35, AU_TRIM, ST);
    panel(0.8, l - 0.8, Y_SHOP + 0.12, Y_FR - 0.12, 0.4, Rgb{0.72, 0.68, 0.6}, ST);
    panel(l * 0.12, l * 0.62, Y_SHOP + 0.2, Y_FR - 0.2, 0.42, Rgb{0.32, 0.32, 0.32}, ST);
    for (double u = 0.9; u < l - 0.9; u += 1.1) slab(u, u + 0.45, Y_SHOP + 0.12, Y_FR - 0.1, 0.35, 0.5, AU_TRIM, ST);
    slab(-0.1, l + 0.1, Y_FR, Y_FR + 0.15, 0, 0.45, AU_TRIM, ST);
    const double k = jsMax(2, std::floor((l - 2.6) / 2.7));
    for (int j = 0; j < k; j++) {
      const double u = 1.3 + ((l - 2.6) * (j + 0.5)) / k;
      const double cx = a.x + tx * u, cz = a.z + tz * u;
      emOpening(out, cx, cz, tx, tz, nx, nz, 5.8, 7.9, 0.78, 0.5, AU_TRIM, BK, 0.06, 6);
      emOpening(out, cx, cz, tx, tz, nx, nz, 5.95, 7.9, 0.58, 0.4, AU_GLASS, GL, 0.1, 6);
      emOpening(out, cx, cz, tx, tz, nx, nz, 5.95, 8.2, 0.03, 0, AU_TRIM, ST, 0.12);
      slab(u - 0.9, u + 0.9, 5.55, 5.8, 0, 0.18, AU_TRIM, ST);
      const double pr = -0.15;
      slab(u - 0.7, u + 0.7, 10.75, 13.1, -1.5, pr, AU_SLATE_DK, ST);
      emOpening(out, cx + nx * pr, cz + nz * pr, tx, tz, nx, nz, 10.85, 13.0, 0.66, 0, AU_TRIM, ST, 0.03);
      emOpening(out, cx + nx * pr, cz + nz * pr, tx, tz, nx, nz, 11.05, 12.8, 0.45, 0, AU_GLASS, GL, 0.06);
      emOpening(out, cx + nx * pr, cz + nz * pr, tx, tz, nx, nz, 11.05, 12.8, 0.03, 0, AU_TRIM, ST, 0.08);
      auto q = [&](double uu, double y, double p) -> V3 { return P(u + uu, y, p); };
      out.quad({{q(-0.85, 13.05, pr + 0.05), q(0.85, 13.05, pr + 0.05), q(0, 13.85, pr + 0.05), q(0, 13.85, pr + 0.05)}}, V3{nx, 0, nz}, UVN, AU_TRIM, ST);
      out.quad({{q(-0.55, 13.15, pr + 0.08), q(0.55, 13.15, pr + 0.08), q(0, 13.65, pr + 0.08), q(0, 13.65, pr + 0.08)}}, V3{nx, 0, nz}, UVN, AU_SLATE_DK, ST);
      for (double s : {-1.0, 1.0}) out.quad({{q(s * 0.85, 13.05, pr), q(s * 0.85, 13.05, -1.6), q(0, 13.85, -1.6), q(0, 13.85, pr)}},
        V3{-s * tx * 0.5 + nx * 0.3, 0.8, -s * tz * 0.5 + nz * 0.3}, UVN, AU_SLATE, TL);
      if (j % 2 == 0 && j < k - 1) {
        const double us = 1.3 + ((l - 2.6) * (j + 1)) / k;
        slab(us - 0.3, us + 0.3, Y_EAVE, 14.0, -0.75, -0.15, AU_BRICK, BK);
        slab(us - 0.38, us + 0.38, 13.5, 13.65, -0.83, -0.07, AU_TRIM, ST);
        slab(us - 0.38, us + 0.38, 14.0, 14.2, -0.83, -0.07, AU_TRIM, ST);
      }
    }
    slab(0, 0.35, 5.15, Y_COR - 0.35, 0, 0.14, AU_TRIM, ST);
    slab(l - 0.35, l, 5.15, Y_COR - 0.35, 0, 0.14, AU_TRIM, ST);
  }
  const Info& E = info[fi]; const Info& S = info[si];
  bool haveShared = false; P2 shared{0, 0};
  for (const P2& p : {E.a, E.b}) if (jsHypot2(p.x - S.a.x, p.z - S.a.z) < 0.5 || jsHypot2(p.x - S.b.x, p.z - S.b.z) < 0.5) { shared = p; haveShared = true; break; }
  if (haveShared) {
    for (int ei = 0; ei < 2; ei++) {
      const Info& e = ei == 0 ? E : S;
      const bool atA = jsHypot2(e.a.x - shared.x, e.a.z - shared.z) < 0.5;
      const double tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l;
      const double h = std::atan2(e.nx, e.nz);
      int alt = (&e == &E) ? 0 : 1;
      for (double y = 5.2; y < Y_COR - 0.2; y += 0.55, alt++) {
        const double w = alt % 2 == 0 ? 0.95 : 0.55;
        const double u = atA ? w / 2 - 0.05 : e.l - w / 2 + 0.05;
        boxAlong(out, e.a.x + tx * u + e.nx * 0.07, y + 0.25, e.a.z + tz * u + e.nz * 0.07, w / 2, 0.24, 0.1, h, AU_TRIM, ST);
      }
    }
    const double bx = E.nx + S.nx, bz = E.nz + S.nz, bl = jsOr1(jsHypot2(bx, bz));
    const double dnx = bx / bl, dnz = bz / bl, hh = std::atan2(dnx, dnz);
    const double cxp = shared.x - dnx * 0.5, czp = shared.z - dnz * 0.5;
    boxAlong(out, cxp - dnx * 0.7, 11.75, czp - dnz * 0.7, 0.8, 1.25, 0.85, hh, AU_SLATE_DK, ST);
    boxAlong(out, cxp + dnx * 0.1, 12.0, czp + dnz * 0.1, 0.72, 1.2, 0.07, hh, AU_GLASS, GL);
    boxAlong(out, cxp + dnx * 0.05, 14.0, czp + dnz * 0.05, 0.95, 0.55, 0.1, hh, AU_TRIM, ST);
    boxAlong(out, cxp + dnx * 0.05, 13.35, czp + dnz * 0.05, 0.95, 0.12, 0.2, hh, AU_TRIM, ST);
  }
  capPolygonWithHoles(out, {r2}, Y_TOP, AU_SKY, surfaceTag("concrete"));
}

// notable.ts:2520
inline const Rgb AL_WALL{0.9, 0.83, 0.71}, AL_TRIM{0.85, 0.76, 0.63}, AL_RIB{0.7, 0.6, 0.48}, AL_TILE{0.6, 0.353, 0.235}, AL_TEAL{0.29, 0.56, 0.54}, AL_RED{0.69, 0.25, 0.227}, AL_NAVY{0.1, 0.1, 0.24}, AL_GOLD{0.93, 0.7, 0.2}, AL_SHOP{0.13, 0.13, 0.15}, AL_GLASS_C{0.1, 0.13, 0.17};

// notable.ts:2537
inline void alhambraTheatre_2330_Polk_body(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass"), TC = surfaceTag("terracotta");
  using sf_notable_f_ts::emOpening;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y_EAVE = 11.8, Y_ROOF = 13.6;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  int fi = 0; double bestScore = -1;
  for (const Info& e : info) if (-e.nz > 0.64 && e.l > bestScore) { bestScore = e.l; fi = e.i; }
  if (bestScore < 0) { int bi = 0; for (const Info& e : info) if (-e.nz > -info[bi].nz) bi = e.i; fi = bi; }
  auto wallEdge = [&](const Info& e, double top) {
    const P2 a = e.a, b = e.b; const double nx = e.nx, nz = e.nz;
    auto P = [&](double u, double y) -> V3 { return {a.x + (b.x - a.x) * u / e.l + nx * 0, y, a.z + (b.z - a.z) * u / e.l + nz * 0}; };
    out.quad({{P(0, -3), P(e.l, -3), P(e.l, top), P(0, top)}}, V3{nx, 0, nz}, UVN, AL_WALL, ST);
  };
  for (const Info& e : info) {
    if (e.i == fi) continue;
    wallEdge(e, Y_ROOF);
    const double h = std::atan2(e.nx, e.nz), tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l;
    boxAlong(out, e.a.x + tx * e.l / 2 + e.nx * 0.15, Y_ROOF + 0.1, e.a.z + tz * e.l / 2 + e.nz * 0.15, e.l / 2 + 0.1, 0.15, 0.2, h, AL_TRIM, ST);
    if (e.l > 6) {
      const double k = std::floor(e.l / 3.4);
      for (int j = 0; j < k; j++) {
        const double u = (e.l * (j + 0.5)) / k, cx = e.a.x + tx * u, cz = e.a.z + tz * u;
        emOpening(out, cx, cz, tx, tz, e.nx, e.nz, 6.0, 8.0, 0.5, 0.45, AL_RIB, ST, 0.03, 4);
      }
    }
  }
  const Info F = info[fi];
  const P2 a = F.a, b = F.b; const double L = F.l, nx = F.nx, nz = F.nz;
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double h = std::atan2(nx, nz);
  auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
  auto W = [&](double u, double pr) -> P2 { return {a.x + tx * u + nx * pr, a.z + tz * u + nz * pr}; };
  auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
    out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
  };
  auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
    const P2 w = W((u0 + u1) / 2, (pr0 + pr1) / 2);
    boxAlong(out, w.x, (y0 + y1) / 2, w.z, (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
  };
  auto open = [&](double u, double y0, double spring, double hw, double rise, const Rgb& c, double tag, double proud, int seg) {
    const P2 w = W(u, 0);
    emOpening(out, w.x, w.z, tx, tz, nx, nz, y0, spring, hw, rise, c, tag, proud, seg);
  };
  auto U = [&](double f) -> double { return f * L; };
  panel(0, L, -3, Y_EAVE, 0, AL_WALL, ST);
  panel(0, L, -3, 4.1, 0.05, AL_SHOP, ST);
  const double kg = std::floor(L / 2.6);
  for (int j = 0; j < kg; j++) {
    const double u0 = (L * j) / kg + 0.12, u1 = (L * (j + 1)) / kg - 0.12;
    panel(u0, u1, 0.5, 3.8, 0.1, AL_GLASS_C, GL);
  }
  slab(0, L, 0, 0.5, 0, 0.18, AL_RIB, ST);
  slab(0, L, 4.1, 4.75, 0, 0.35, Rgb{0.3, 0.3, 0.32}, ST);
  slab(-0.05, L + 0.05, 4.75, 5.4, 0, 0.8, AL_WALL, ST);
  slab(-0.05, L + 0.05, 5.4, 5.55, 0, 0.85, AL_TRIM, ST);
  panel(0.8, L - 0.8, 5.7, 9.2, 0.04, AL_WALL, ST);
  for (double f : {0.52, 0.67, 0.83}) {
    const double u = U(f);
    open(u, 5.7, 9.0, 1.05, 0.9, AL_TRIM, ST, 0.08, 6);
    open(u, 5.9, 7.7, 0.55, 0.0, AL_GLASS_C, GL, 0.12, 6);
    open(u, 7.7, 7.7, 0.55, 0.7, AL_GLASS_C, GL, 0.12, 5);
    open(u, 5.9, 7.9, 0.03, 0.0, AL_RIB, ST, 0.15, 6);
    slab(u - 0.85, u + 0.85, 5.55, 5.9, 0, 0.45, AL_TRIM, ST);
  }
  for (double f : {0.045, 0.3}) {
    const double u = U(f);
    open(u, 6.6, 7.9, 0.4, 0.35, AL_GLASS_C, GL, 0.08, 4);
  }
  const double nb = jsRound((L - 1.0) / 1.3);
  for (int j = 0; j <= nb; j++) {
    const double u = 0.5 + ((L - 1.0) * j) / nb;
    slab(u - 0.12, u + 0.12, 10.4, 11.8, 0, 0.8, AL_TRIM, ST);
    if (j < nb) {
      const double un = (u + (0.5 + ((L - 1.0) * (j + 1)) / nb)) / 2, hwp = (L - 1.0) / nb / 2 - 0.14;
      panel(un - hwp, un + hwp, 10.0, 11.3, 0.06, AL_NAVY, ST);
      const V3 c = P(un, 10.65, 0.1);
      const double sxy[2][2] = {{0.12, 0.5}, {0.5, 0.12}};
      for (const auto& q : sxy) {
        const double sx = q[0], sy = q[1];
        const double dx = tx * sx, dz = tz * sx;
        out.quad({{{c[0] - dx, c[1], c[2] - dz}, {c[0], c[1] - sy, c[2]}, {c[0] + dx, c[1], c[2] + dz}, {c[0], c[1] + sy, c[2]}}}, V3{nx, 0, nz}, UVN, AL_GOLD, ST);
      }
    }
  }
  slab(-0.3, L + 0.3, 11.3, 11.9, 0.7, 1.25, AL_TILE, surfaceTag("tile"));
  const double rise = Y_ROOF - 11.9, run = 1.25 + 4.0, sl = jsHypot2(rise, run);
  const V3 sn{nx * rise / sl, run / sl, nz * rise / sl};
  out.quad({{P(-0.3, 11.9, 1.25), P(L + 0.3, 11.9, 1.25), P(L + 0.3, Y_ROOF, -4), P(-0.3, Y_ROOF, -4)}}, sn, UVN, AL_TILE, TL);
  Ring cap;
  for (int i = 0; i < n; i++) cap.push_back((i == fi || i == (fi + 1) % n) ? P2{ring[i].x - nx * 4, ring[i].z - nz * 4} : ring[i]);
  capPolygonWithHoles(out, {cap}, Y_ROOF, Rgb{0.6, 0.58, 0.55}, surfaceTag("concrete"));
  auto ngon = [&](double cx, double cz, double r0, double r1, double y0, double y1, int k, const Rgb& c, double tag, double rot) {
    for (int i = 0; i < k; i++) {
      const double t0 = rot + (M_PI * 2 * i) / k, t1 = rot + (M_PI * 2 * (i + 1)) / k, tm = (t0 + t1) / 2;
      auto p = [&](double t, double r, double y) -> V3 { return {cx + std::cos(t) * r, y, cz + std::sin(t) * r}; };
      const double rs = jsHypot2(r0 - r1, y1 - y0);
      out.quad({{p(t0, r0, y0), p(t1, r0, y0), p(t1, r1, y1), p(t0, r1, y1)}},
               V3{std::cos(tm) * (y1 - y0) / rs, (r0 - r1) / rs, std::sin(tm) * (y1 - y0) / rs}, UVN, c, tag);
    }
  };
  auto disc = [&](double cx, double cz, double r, double y, int k, const Rgb& c, double rot) {
    for (int i = 0; i + 2 <= k; i += 2) {
      auto p = [&](int j) -> V3 { return {cx + std::cos(rot + (M_PI * 2 * j) / k) * r, y, cz + std::sin(rot + (M_PI * 2 * j) / k) * r}; };
      out.quad({{{cx, y, cz}, p(i), p(i + 1), p(i + 2)}}, V3{0, 1, 0}, UVN, c, ST);
    }
  };
  const double R0 = 0.3927;
  auto minaret = [&](double u) {
    const P2 C = W(u, -0.35); const double hw = 1.05;
    boxAlong(out, C.x, 4.5, C.z, hw, 7.5, hw, h, AL_TRIM, ST);
    boxAlong(out, C.x + nx * 0.06, 8.7, C.z + nz * 0.06, hw + 0.06, 0.2, hw + 0.06, h, AL_TRIM, ST);
    for (double y : {1.6, 3.4, 5.2, 7.0, 8.8}) boxAlong(out, C.x + nx * (hw + 0.03), y, C.z + nz * (hw + 0.03), hw * 0.7, 0.7, 0.04, h, AL_RIB, ST);
    for (double sx : {-1.0, 1.0}) boxAlong(out, C.x + tx * sx * (hw + 0.02), 6.5, C.z + tz * sx * (hw + 0.02), 0.04, 2.2, hw * 0.6, h, AL_RIB, ST);
    boxAlong(out, C.x, 11.0, C.z, hw + 0.1, 0.9, hw + 0.1, h, AL_TRIM, ST);
    ngon(C.x, C.z, 1.0, 1.15, 11.9, 12.7, 8, AL_TRIM, ST, R0);
    ngon(C.x, C.z, 1.15, 1.35, 12.7, 13.0, 8, AL_RIB, ST, R0);
    disc(C.x, C.z, 1.35, 13.0, 8, AL_TRIM, R0);
    ngon(C.x, C.z, 0.95, 0.95, 13.0, 14.5, 8, Rgb{0.45, 0.38, 0.3}, ST, R0);
    for (int i = 0; i < 8; i++) {
      const double t = 0.3927 + (M_PI * 2 * (i + 0.5)) / 8;
      boxAlong(out, C.x + std::cos(t) * 1.0, 13.75, C.z + std::sin(t) * 1.0, 0.07, 0.75, 0.07, 0, AL_TRIM, ST);
    }
    for (int i = 0; i < 8; i++) {
      const double t = 0.3927 + (M_PI * 2 * i) / 8;
      boxAlong(out, C.x + std::cos(t) * 1.0, 13.45, C.z + std::sin(t) * 1.0, 0.3, 0.14, 0.04, -t + M_PI / 2, AL_TRIM, ST);
    }
    ngon(C.x, C.z, 1.05, 1.28, 14.5, 14.95, 8, AL_TRIM, TC, R0);
    disc(C.x, C.z, 1.28, 14.95, 8, AL_TRIM, R0);
    ngon(C.x, C.z, 0.62, 0.62, 14.95, 17.9, 8, AL_TEAL, TL, 0);
    for (double y : {15.6, 16.5}) ngon(C.x, C.z, 0.64, 0.64, y, y + 0.14, 8, AL_TRIM, TL, 0);
    ngon(C.x, C.z, 0.68, 0.68, 17.9, 18.1, 8, AL_TRIM, TL, 0);
    ngon(C.x, C.z, 0.68, 0.1, 18.1, 18.85, 8, AL_TEAL, TL, 0);
    boxAlong(out, C.x, 19.0, C.z, 0.05, 0.2, 0.05, 0, AL_GOLD, ST);
  };
  minaret(1.3);
  minaret(L - 1.3);
  const double mw = 5.6, mu = U(0.3), mo = 2.6, my = 4.9;
  const P2 mp = W(mu, 0);
  lmt1::MarqueeOpts mq; mq.heading = h; mq.body = Rgb{0.72, 0.84, 0.85}; mq.band = Rgb{0.95, 0.93, 0.88}; mq.letters = Rgb{0.1, 0.1, 0.14}; mq.height = 1.7;
  lmt1::marquee(out, mp.x, my, mp.z, mw, mo, "", mq);
  auto put = [&](double u, double y, double o, double hu, double hv, double ho, const Rgb& c) {
    const P2 w = W(mu + u, o);
    boxAlong(out, w.x, y, w.z, hu, hv, ho, h, c, 0);
  };
  put(0, my - 0.7, mo + 0.05, mw, 0.1, 0.05, AL_RED);
  put(0, my - 0.55, mo + 0.05, mw, 0.07, 0.06, AL_TEAL);
  put(0, my + 1.05, mo / 2, mw, 0.14, mo / 2, AL_TEAL);
  for (int i = 0; i < 9; i++) {
    const double u = -mw + 0.6 + (i * (2 * mw - 1.2)) / 8;
    const double r = 0.45 + 0.25 * (i == 4 ? 1 : 0.3 + 0.7 * std::fabs(std::sin(i * 1.7)));
    put(u, my + 1.3 + r / 2, mo - 0.15, 0.6, r / 2 + 0.05, 0.08, i % 2 ? AL_RED : AL_TEAL);
  }
  const P2 crest = W(mu, mo - 0.05);
  { SignTextOpts sto; sto.heading = h; sto.lit = true; signText(out, "ALHAMBRA", crest.x, my + 1.55, crest.z, 0.6, AL_RED, sto); }  // :2717
  const P2 sp = W(mu - mw + 1.0, 0);
  lmt2::BladeOpts bo; bo.body = AL_TEAL; bo.letters = Rgb{0.95, 0.92, 0.82}; bo.width = 1.3; bo.out = 1.5; bo.heading = h;
  lmt2::bladeSign(out, sp.x, 14.6, sp.z, 9.0, "ALHAMBRA", bo);
}

// notable.ts:1816
inline const Rgb PX_STONE{0.725, 0.722, 0.698}, PX_LIGHT{0.784, 0.776, 0.749}, PX_LINE{0.62, 0.615, 0.6}, PX_DEEP{0.5, 0.495, 0.485}, PX_GLASS{0.12, 0.13, 0.15}, PX_ROOF{0.5, 0.5, 0.52};

// notable.ts:1813
inline void pacificExchange_301_Pine(MeshBuilder& out, const Fit& fit) {
  const double PX_FRONT_Z = -1;
  const double PX_GR = surfaceTag("granite"), PX_CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const Ring ring = ringKeep(fit);
  const int n = (int)ring.size();
  auto len = [&](int i) -> double { return jsHypot2(ring[(i + 1) % n].x - ring[i].x, ring[(i + 1) % n].z - ring[i].z); };
  int pi = 0;
  {
    double sc = -INFINITY;
    for (int i = 0; i < n; i++) {
      const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(len(i));
      const double s = ((-(b.x - a.x)) / l) * PX_FRONT_Z + l * 0.002;
      if (s > sc) { sc = s; pi = i; }
    }
  }
  const P2 A = ring[pi], B = ring[(pi + 1) % n];
  const double L = len(pi);
  const P2 t{(B.x - A.x) / L, (B.z - A.z) / L};
  const P2 N{t.z, -t.x};
  const double head = std::atan2(N.x, N.z);
  const double Mx = (A.x + B.x) / 2, Mz = (A.z + B.z) / 2;
  const double EL = L / 2;
  auto W = [&](double e, double v, double y) -> V3 { return {Mx - t.x * e + N.x * v, y, Mz - t.z * e + N.z * v}; };
  auto gAt = [&](double e, double v) -> double {
    if (!fit.groundAt) return fit.grade ? *fit.grade : 0;
    const V3 p = W(e, v, 0);
    return jsMax(0, fit.groundAt(p[0], p[2]));
  };
  auto bx = [&](double e0, double e1, double v0, double v1, double y0, double y1, const Rgb& c, double tagIn = -1) {
    const double tag = tagIn < 0 ? PX_GR : tagIn;
    const V3 p = W((e0 + e1) / 2, (v0 + v1) / 2, (y0 + y1) / 2);
    boxAlong(out, p[0], p[1], p[2], (e1 - e0) / 2, (y1 - y0) / 2, (v1 - v0) / 2, head, c, tag);
  };
  auto fOut = [&](double e0, double e1, double v, double y0, double y1, const Rgb& c, double tagIn = -1) {
    const double tag = tagIn < 0 ? PX_GR : tagIn;
    out.quad({{W(e1, v, y0), W(e0, v, y0), W(e0, v, y1), W(e1, v, y1)}}, V3{N.x, 0, N.z}, UVN, c, tag);
  };
  auto fSide = [&](double e, double v0, double v1, double y0, double y1, int dir, const Rgb& c) {
    const V3 nrm{-t.x * dir, 0, -t.z * dir};
    if (dir == 1) out.quad({{W(e, v1, y0), W(e, v0, y0), W(e, v0, y1), W(e, v1, y1)}}, nrm, UVN, c, PX_GR);
    else out.quad({{W(e, v0, y0), W(e, v1, y0), W(e, v1, y1), W(e, v0, y1)}}, nrm, UVN, c, PX_GR);
  };
  const double gP = jsMin(4, gAt(0, 2));
  const double TOP = gP + 16, PLAT = gP + 1.6;
  const double COL1 = TOP - 3.9;
  const double DEP = 6.2;
  const double WE = 5.5, EE = 6.5;
  const double eW = -EL + WE, eE = EL - EE;
  const double CE = (eW + eE) / 2, CS = 2.85;
  for (int i = 0; i < n; i++) {
    if (i == pi) continue;
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot2(b.x - a.x, b.z - a.z);
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l, nx = tz, nz = -tx;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    panel(0, l, 0, TOP, 0, PX_STONE, PX_GR);
    for (double y = gP + 1.1; y < TOP - 2; y += 1.1) panel(0, l, y, y + 0.07, 0.02, PX_LINE, PX_GR);
    const double k = std::floor((l - 3) / 4.2);
    for (int j = 0; j < k; j++) {
      const double u = 1.5 + ((l - 3) * (j + 0.5)) / k;
      const double y0 = gP + 4.6, y1 = gP + 11.2;
      panel(u - 0.95, u + 0.95, y0 - 0.25, y1 + 0.35, 0.03, PX_LIGHT, PX_GR);
      panel(u - 0.7, u + 0.7, y0, y1, 0.07, PX_GLASS, GL);
      boxAlong(out, a.x + tx * u + nx * 0.15, y0 - 0.35, a.z + tz * u + nz * 0.15, 1.1, 0.1, 0.18, std::atan2(nx, nz), PX_LIGHT, PX_GR);
    }
    const double cx = a.x + tx * l / 2, cz = a.z + tz * l / 2, h = std::atan2(nx, nz);
    boxAlong(out, cx + nx * 0.35, COL1 + 1.0, cz + nz * 0.35, l / 2 + 0.3, 0.9, 0.35, h, PX_LIGHT, PX_GR);
    boxAlong(out, cx + nx * 0.7, COL1 + 2.5, cz + nz * 0.7, l / 2 + 0.5, 0.4, 0.7, h, PX_STONE, PX_GR);
    boxAlong(out, cx + nx * 0.1, COL1 + 3.4, cz + nz * 0.1, l / 2, 0.5, 0.2, h, PX_STONE, PX_GR);
  }
  capPolygonWithHoles(out, {ring}, TOP, PX_ROOF, PX_CN);
  bx(-EL + 0.03, eW, -DEP, 0, 0, COL1, PX_STONE);
  bx(eE, EL - 0.03, -DEP, 0, 0, COL1, PX_STONE);
  for (double y = gP + 1.1; y < COL1; y += 1.1) {
    fOut(-EL + 0.1, eW - 0.1, 0.02, y, y + 0.07, PX_LINE);
    fOut(eE + 0.1, EL - 0.1, 0.02, y, y + 0.07, PX_LINE);
  }
  bx(eW, eE, -DEP, 0.5, 0, PLAT, PX_STONE);
  fOut(eW, eE, -DEP + 0.02, PLAT, COL1, PX_DEEP);
  for (int j : {1, 3, 5, 7}) {
    const double e = CE + (j - 4) * CS;
    fOut(e - 0.85, e + 0.85, -DEP + 0.06, PLAT + 0.3, PLAT + 8.2, PX_GLASS, GL);
    bx(e - 1.0, e + 1.0, -DEP + 0.02, -DEP + 0.2, PLAT + 8.2, PLAT + 8.6, PX_STONE);
  }
  out.quad({{W(eW, -DEP, COL1), W(eE, -DEP, COL1), W(eE, 0, COL1), W(eW, 0, COL1)}}, V3{0, -1, 0}, UVN, PX_DEEP, PX_GR);
  fSide(eW, -DEP, 0, PLAT, COL1, 1, PX_DEEP);
  fSide(eE, -DEP, 0, PLAT, COL1, -1, PX_DEEP);
  for (int j = 1; j < 8; j++) bx(eW, eE, 0, 0.5 * (9 - j), 0, gP + (PLAT - gP) * ((double)j / 8), PX_STONE);
  for (int j = 1; j < 8; j++) { const double y = gP + (PLAT - gP) * ((double)j / 8); fOut(eW, eE, 0.5 * (9 - j) + 0.01, y - 0.2, y, PX_LINE); }
  ColumnOpts co; co.order = ColumnOrder::doric; co.tag = PX_GR; co.heading = head; co.trim = PX_LIGHT;
  for (int i = 0; i < 10; i++) {
    const V3 p = W(CE + (i - 4.5) * CS, -1.8, 0);
    classicalColumn(out, p[0], p[2], PLAT, COL1, 0.72, PX_STONE, co);
  }
  bx(-EL, EL, -DEP, -0.1, COL1, COL1 + 1.0, PX_STONE);
  bx(-EL, EL, -DEP, 0, COL1 + 1.0, COL1 + 2.1, PX_LIGHT);
  fOut(-EL + 3, EL - 3, 0.02, COL1 + 1.35, COL1 + 1.75, PX_LINE);
  bx(-EL - 0.2, EL + 0.2, -DEP, 0.8, COL1 + 2.1, COL1 + 2.9, PX_STONE);
  bx(-EL + 0.3, EL - 0.3, -1.2, -0.3, COL1 + 2.9, TOP + 0.3, PX_STONE);
  auto group = [&](double ec) {
    const double g = jsMax(gP, gAt(ec, 1.2));
    bx(ec - 2.1, ec + 2.1, 0.05, 2.5, g, g + 0.5, PX_STONE);
    const double y0 = g + 0.5;
    bx(ec - 1.6, ec + 1.6, 0.05, 1.3, y0, y0 + 4.2, PX_STONE);
    bx(ec - 1.4, ec + 1.4, 0.05, 1.5, y0 + 4.2, y0 + 4.5, PX_STONE);
    auto headF = [&](double e, double y, double r) {
      const V3 p = W(e, 1.62, 0);
      prism(out, p[0], p[2], y, y + r * 2.3, r, 8, PX_LIGHT, PX_GR, r * 0.8);
    };
    bx(ec - 1.5, ec - 0.35, 1.3, 2.1, y0, y0 + 1.9, PX_LIGHT);
    bx(ec - 1.45, ec - 0.4, 1.3, 2.05, y0 + 1.9, y0 + 3.4, PX_LIGHT);
    bx(ec - 1.15, ec - 0.35, 1.9, 2.3, y0 + 2.5, y0 + 2.9, PX_LIGHT);
    headF(ec - 0.95, y0 + 3.4, 0.3);
    bx(ec + 0.0, ec + 1.15, 1.3, 2.1, y0, y0 + 2.1, PX_LIGHT);
    bx(ec - 0.05, ec + 1.15, 1.3, 2.05, y0 + 2.1, y0 + 3.7, PX_LIGHT);
    bx(ec + 0.1, ec + 1.1, 2.0, 2.3, y0 + 2.6, y0 + 3.1, PX_LIGHT);
    headF(ec + 0.55, y0 + 3.7, 0.32);
    bx(ec + 1.0, ec + 1.55, 1.5, 2.3, y0, y0 + 1.1, PX_LIGHT);
    bx(ec + 1.0, ec + 1.55, 1.55, 2.2, y0 + 1.1, y0 + 1.75, PX_LIGHT);
    headF(ec + 1.28, y0 + 1.75, 0.2);
    fOut(ec - 0.3, ec - 0.05, 2.06, y0 + 0.1, y0 + 3.9, PX_DEEP);
  };
  group(-EL + 2.7);
  group(EL - 3.1);
}

// notable.ts:3535
inline const Rgb OC_WHITE{0.85, 0.85, 0.83}, OC_WHITE_SH{0.72, 0.71, 0.68}, OC_BRICK{0.3, 0.17, 0.13}, OC_BRICK_LT{0.34, 0.2, 0.15}, OC_PINK{0.68, 0.42, 0.42};

// notable.ts:3564
inline void olympicClub_524_Post(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  using sf_notable_f_ts::emOpening;
  const double OC_FRONT = -1;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double TOP = 27, ROOF = 26.6;
  const double Y_BASE = 9.5, Y_LEDGE = 10.4, Y_CORN = 24.8;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  int main = 0;
  for (const Info& e : info) main = (OC_FRONT * e.nz > 0.8 && (OC_FRONT * info[main].nz <= 0.8 || e.l > info[main].l)) ? e.i : main;
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    const double h = std::atan2(nx, nz);
    const double cx = a.x + tx * l / 2, cz = a.z + tz * l / 2;
    const bool front = OC_FRONT * nz > 0.8 && l > 2.5;
    panel(0, l, -3, TOP, 0, OC_BRICK, BK);
    for (double y = 1.2; y < Y_CORN; y += 1.2) panel(0, l, y, y + 0.05, 0.015, OC_BRICK_LT, BK);
    if (!front) {
      boxAlong(out, cx + nx * 0.3, 26.5, cz + nz * 0.3, l / 2 + 0.2, 0.5, 0.3, h, OC_WHITE, BK);
      continue;
    }
    panel(0, l, -3, Y_BASE, 0.08, OC_WHITE, ST);
    for (double y = 1.1; y < Y_BASE - 0.3; y += 1.1) panel(0, l, y, y + 0.07, 0.1, OC_WHITE_SH, ST);
    panel(0, l, Y_BASE - 0.5, Y_BASE + 0.05, 0.3, OC_WHITE, ST);
    boxAlong(out, cx + nx * 0.45, Y_BASE + 0.25, cz + nz * 0.45, l / 2 + 0.05, 0.28, 0.45, h, OC_WHITE, ST);
    boxAlong(out, cx + nx * 0.4, Y_LEDGE + 0.9, cz + nz * 0.4, l / 2 + 0.05, 0.07, 0.17, h, OC_WHITE, ST);
    panel(0, l, Y_LEDGE, Y_LEDGE + 0.85, 0.5, OC_WHITE, ST);
    for (double u = 0.25; u < l - 0.1; u += 0.5) panel(u, u + 0.22, Y_LEDGE + 0.1, Y_LEDGE + 0.8, 0.52, OC_WHITE_SH, ST);
    const double k = jsMax(1, std::floor((l - 2) / 3.6));
    auto bay = [&](double j) -> double { return 1 + ((l - 2) * (j + 0.5)) / k; };
    const bool isMain = e.i == main;
    int porticoBay = -1;
    if (isMain) {
      double best = 1e9;
      for (int j = 0; j < k; j++) { const double d = std::fabs(bay(j) - l * 0.66); if (d < best) { best = d; porticoBay = j; } }
    }
    auto win = [&](double u, double y0, double y1, double hw, bool arch) {
      const double c0x = a.x + tx * u, c0z = a.z + tz * u;
      const double rise = arch ? hw : 0;
      emOpening(out, c0x, c0z, tx, tz, nx, nz, y0 - 0.15, y1 - rise + 0.15, hw + 0.25, rise > 0 ? rise + 0.25 : 0, OC_WHITE, ST, 0.1, 8);
      emOpening(out, c0x, c0z, tx, tz, nx, nz, y0, y1 - rise, hw, rise, sf_notable_g_ts::BC_GLASS, GL, 0.16, 8);
      emOpening(out, c0x, c0z, tx, tz, nx, nz, y0, y1 - rise, 0.05, rise, OC_WHITE, ST, 0.2, 2);
      if (!arch) {
        const double yt = y0 + (y1 - y0) * 0.72;
        emOpening(out, c0x, c0z, tx, tz, nx, nz, yt, yt + 0.08, hw, 0, OC_WHITE, ST, 0.2);
        emOpening(out, c0x, c0z, tx, tz, nx, nz, y0 - 0.32, y0 - 0.12, hw + 0.35, 0, OC_WHITE, ST, 0.3);
      } else {
        const double yt = y0 + (y1 - rise - y0) * 0.78;
        emOpening(out, c0x, c0z, tx, tz, nx, nz, yt, yt + 0.08, hw, 0, OC_WHITE, ST, 0.2);
      }
    };
    for (int j = 0; j < k; j++) {
      const double u = bay(j);
      const bool atPortico = j == porticoBay;
      if (!atPortico) {
        if (!(isMain && j == 0)) win(u, 2.0, 4.1, 0.6, false);
        win(u, 5.6, 8.0, 0.65, false);
      }
      win(u, 10.7, 14.2, 0.95, true);
      if (j < k - 1) panel(bay(j) + (bay(j + 1) - bay(j)) / 2 - 0.3, bay(j) + (bay(j + 1) - bay(j)) / 2 + 0.3, 14.3, 15.3, 0.14, OC_WHITE, ST);
      for (double du : {-0.62, 0.62}) {
        win(u + du, 14.9, 17.1, 0.4, false);
        win(u + du, 18.4, 20.6, 0.4, false);
        win(u + du, 21.8, 23.9, 0.36, false);
      }
      panel(u - 1.05, u + 1.05, 20.9, 21.15, 0.12, OC_WHITE, ST);
    }
    if (isMain) {
      const double u0 = bay(0);
      emOpening(out, a.x + tx * u0, a.z + tz * u0, tx, tz, nx, nz, 0, 3.2, 1.1, 0, sf_notable_g_ts::BC_DOOR, GL, 0.14);
      emOpening(out, a.x + tx * u0, a.z + tz * u0, tx, tz, nx, nz, 3.2, 3.5, 1.25, 0, OC_WHITE, ST, 0.16);
      const double bb[2][2] = {{14.0, bay(0) - 0.62}, {17.6, bay(0) - 0.62}};
      for (const auto& q : bb) {
        const double by = q[0], bu = q[1];
        boxAlong(out, a.x + tx * bu + nx * 0.5, by, a.z + tz * bu + nz * 0.5, 0.75, 0.35, 0.45, h, OC_PINK, ST);
      }
    }
    panel(0, l, Y_CORN - 0.2, Y_CORN + 0.9, 0.12, OC_WHITE, ST);
    boxAlong(out, cx + nx * 0.5, Y_CORN + 0.55, cz + nz * 0.5, l / 2 + 0.2, 0.3, 0.5, h, OC_WHITE_SH, ST);
    for (double u = 0.5; u < l - 0.3; u += 0.9) {
      boxAlong(out, a.x + tx * u + nx * 0.55, Y_CORN + 0.95, a.z + tz * u + nz * 0.55, 0.17, 0.2, 0.3, h, OC_WHITE, ST);
    }
    boxAlong(out, cx + nx * 0.75, Y_CORN + 1.65, cz + nz * 0.75, l / 2 + 0.4, 0.4, 0.75, h, OC_WHITE, ST);
    boxAlong(out, cx + nx * 0.3, TOP - 0.3, cz + nz * 0.3, l / 2 + 0.2, 0.3, 0.3, h, OC_WHITE, ST);
    if (isMain) {
      const double u0 = bay(porticoBay);
      const double px = a.x + tx * u0, pz = a.z + tz * u0;
      const double D = 2.4;
      ColumnOpts tco; tco.order = ColumnOrder::tuscan;
      for (double du : {-2.15, -1.05, 1.05, 2.15}) {
        classicalColumn(out, px + tx * du + nx * (D - 0.5), pz + tz * du + nz * (D - 0.5), 0.2, Y_BASE - 0.7, 0.42, OC_WHITE, tco);
      }
      boxAlong(out, px + nx * (D / 2 + 0.1), Y_BASE - 0.4, pz + nz * (D / 2 + 0.1), 3.3, 0.3, D / 2 + 0.1, h, OC_WHITE, ST);
      for (double s : {-1.0, 1.0}) boxAlong(out, px + tx * s * 3.0 + nx * (D / 2), 4.3, pz + tz * s * 3.0 + nz * (D / 2), 0.35, 4.3, D / 2, h, OC_WHITE, ST);
      emOpening(out, px, pz, tx, tz, nx, nz, 0.2, 4.4, 1.15, 0, sf_notable_g_ts::BC_DOOR, GL, 0.3);
      emOpening(out, px, pz, tx, tz, nx, nz, 4.4, 5.2, 1.5, 0, OC_WHITE_SH, ST, 0.28);
      boxAlong(out, px + nx * (D + 0.3), 0.1, pz + nz * (D + 0.3), 3.2, 0.1, 0.5, h, OC_WHITE, ST);
      boxAlong(out, px + nx * (D + 0.8), 0.04, pz + nz * (D + 0.8), 3.2, 0.04, 0.4, h, OC_WHITE, ST);
      struct Flag { double fu, dir; Rgb col; bool usa; };
      const Flag flags[2] = {{-1.2, 0.6, Rgb{0.78, 0.13, 0.15}, true}, {1.9, -0.4, Rgb{0.92, 0.9, 0.9}, false}};
      for (const Flag& fl : flags) {
        const double fu = fl.fu, dir = fl.dir; const Rgb col = fl.col; const bool usa = fl.usa;
        const double bx = px + tx * fu + nx * 0.6, bz = pz + tz * fu + nz * 0.6;
        const double ex = bx + (tx * dir * 1.2 + nx * 2.3), ez = bz + (tz * dir * 1.2 + nz * 2.3), by = 15.4, ey = 17.6;
        const double ww[2][2] = {{0.03, 0}, {0, 0.03}};
        for (const auto& w : ww) {
          out.quad({{{bx - w[0], by, bz - w[1]}, {bx + w[0], by, bz + w[1]}, {ex + w[0], ey, ez + w[1]}, {ex - w[0], ey, ez - w[1]}}},
                   V3{0, 1, 0}, UVN, Rgb{0.8, 0.8, 0.8}, ST);
        }
        const double ux = (ex - bx), uz = (ez - bz), ul = jsOr1(jsHypot2(ux, uz));
        const double fx = ux / ul, fz = uz / ul;
        const double mx = bx + ux * 0.45, mz = bz + uz * 0.45;
        const std::array<V3, 4> FQ = {{{mx, by + 1.7, mz}, {mx + fx * 2.4 + tx * dir * 0.4, by + 0.9, mz + fz * 2.4 + tz * dir * 0.4},
          {mx + fx * 2.3 + tx * dir * 0.4, by - 0.2, mz + fz * 2.3 + tz * dir * 0.4}, {mx, by + 0.4, mz}}};
        const V3 fn{fz, 0, -fx};
        out.quad(FQ, fn, UVN, col, ST);
        out.quad({{FQ[1], FQ[0], FQ[3], FQ[2]}}, V3{-fn[0], 0, -fn[2]}, UVN, col, ST);
        if (usa) out.quad({{FQ[0], {mx + fx * 0.9, by + 1.5, mz + fz * 0.9}, {mx + fx * 0.9, by + 0.6, mz + fz * 0.9}, FQ[3]}}, fn, UVN, Rgb{0.15, 0.2, 0.5}, ST);
      }
    }
  }
  capPolygonWithHoles(out, {ring}, ROOF, sf_notable_g_ts::BC_ROOF, surfaceTag("concrete"));
}

// notable.ts:3746
inline const Rgb VT_RED{0.5, 0.125, 0.135}, VT_RED_DK{0.4, 0.1, 0.11}, VT_CREAM{0.925, 0.89, 0.83}, VT_TEAL{0.1, 0.22, 0.22}, VT_TILE{0.3, 0.17, 0.12}, VT_GLASS{0.09, 0.1, 0.13}, VT_MURAL{0.85, 0.83, 0.8}, VT_GREY{0.62, 0.62, 0.64};

// notable.ts:3774
inline void victoriaTheatre_2961_16th_body(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double VT_LIT = 0.5;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y_ROOF = 13.2;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  int fi = 0; double fbest = -1e9;
  for (const Info& e : info) {
    if (-e.nz < 0.64) continue;
    const double score = -(e.a.z + e.b.z) / 2 + e.l * 0.01;
    if (score > fbest) { fbest = score; fi = e.i; }
  }
  const Info F = info[fi];
  const P2 a = F.a; const double nx = F.nx, nz = F.nz;
  const double tx = (F.b.x - F.a.x) / F.l, tz = (F.b.z - F.a.z) / F.l;
  const double h = std::atan2(nx, nz);
  double u0 = 1e9, u1 = -1e9, back = 0;
  for (const P2& p : ring) {
    const double u = (p.x - a.x) * tx + (p.z - a.z) * tz, pr = (p.x - a.x) * nx + (p.z - a.z) * nz;
    if (pr > -8) { u0 = jsMin(u0, u); u1 = jsMax(u1, u); }
    back = jsMin(back, pr);
  }
  const double L = u1 - u0;
  auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
  auto W = [&](double u, double pr) -> P2 { return {a.x + tx * u + nx * pr, a.z + tz * u + nz * pr}; };
  auto U = [&](double f) -> double { return u0 + f * L; };
  auto panel = [&](double f0, double f1, double y0, double y1, double pr, const Rgb& c, double tag) {
    const double ua = U(f0), ub = U(f1);
    const double lo = jsMin(ua, ub), hi = jsMax(ua, ub);
    out.quad({{P(lo, y0, pr), P(hi, y0, pr), P(hi, y1, pr), P(lo, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
  };
  auto slab = [&](double f0, double f1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
    const double ua = U(f0), ub = U(f1);
    const P2 w = W((ua + ub) / 2, (pr0 + pr1) / 2);
    boxAlong(out, w.x, (y0 + y1) / 2, w.z, std::fabs(ub - ua) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
  };
  auto poly = [&](double f, double cy, const std::vector<std::array<double, 2>>& pts, double pr, const Rgb& c, double tag) {
    const double sgn = 1;
    auto pp = [&](const std::array<double, 2>& p) -> V3 { return P(U(f) + sgn * p[0], cy + p[1], pr); };
    for (size_t i = 1; i + 1 < pts.size(); i += 2) out.quad({{pp(pts[0]), pp(pts[i]), pp(pts[i + 1]), pp(pts[std::min(i + 2, pts.size() - 1)])}}, V3{nx, 0, nz}, UVN, c, tag);
  };
  auto disc = [&](double f, double cy, double r, int k, double pr, const Rgb& c) {
    std::vector<std::array<double, 2>> pts = {{0, 0}};
    for (int i = 0; i <= k; i++) pts.push_back({std::cos((M_PI * 2 * i) / k) * r, std::sin((M_PI * 2 * i) / k) * r});
    poly(f, cy, pts, pr, c, ST);
  };
  auto cap = [&](double f, double cy, double r, double pr, const Rgb& c) {
    std::vector<std::array<double, 2>> pts = {{0, 0}};
    for (int i = 0; i <= 6; i++) pts.push_back({std::cos(M_PI * i / 6) * r, std::sin(M_PI * i / 6) * r});
    poly(f, cy, pts, pr, c, ST);
  };
  auto wallAt = [&](double f, double y0, double y1, double hw, double pr, const Rgb& c, double tag) { panel(f - hw / L, f + hw / L, y0, y1, pr, c, tag); };
  auto arch = [&](double f, double y0, double spring, double hw, double pr, const Rgb& c, double tag) {
    wallAt(f, y0, spring, hw, pr, c, tag);
    std::vector<std::array<double, 2>> pts = {{0, 0}};
    for (int i = 0; i <= 6; i++) pts.push_back({std::cos(M_PI * i / 6) * hw, std::sin(M_PI * i / 6) * hw});
    poly(f, spring, pts, pr, c, tag);
  };
  const double stepY[3] = {14.4, 15.0, 16.2};
  const double fL = 0.16, fR = 0.62;
  for (const Info& e : info) {
    out.quad({{{e.a.x, -3, e.a.z}, {e.b.x, -3, e.b.z}, {e.b.x, Y_ROOF, e.b.z}, {e.a.x, Y_ROOF, e.a.z}}}, V3{e.nx, 0, e.nz}, UVN, VT_RED, ST);
  }
  capPolygonWithHoles(out, {ring}, Y_ROOF, Rgb{0.45, 0.43, 0.42}, surfaceTag("concrete"));
  const double dep = jsMin(4.2, -back - 0.5);
  slab(0, fL, -3, stepY[0], -dep, 0, VT_RED, ST);
  slab(fL, fR, -3, stepY[1], -dep, 0, VT_RED, ST);
  slab(fR, 1, -3, stepY[2], -dep, 0, VT_RED, ST);
  slab(-0.005, fL, stepY[0], stepY[0] + 0.25, -0.5, 0.18, VT_TEAL, ST);
  slab(fL, fR, stepY[1], stepY[1] + 0.25, -0.5, 0.18, VT_TEAL, ST);
  slab(fR, 1.005, stepY[2], stepY[2] + 0.25, -0.5, 0.18, VT_TEAL, ST);
  slab(fL - 0.002, fL + 0.002, stepY[0], stepY[1], -0.5, 0.15, VT_CREAM, ST);
  slab(fR - 0.002, fR + 0.002, stepY[1], stepY[2], -0.5, 0.15, VT_CREAM, ST);
  cap(0.08, stepY[0] + 0.25, 0.95, 0.06, VT_TEAL);
  cap(0.08, stepY[0] + 0.25, 0.78, 0.08, VT_CREAM);
  cap(0.08, stepY[0] + 0.25, 0.6, 0.1, VT_RED);
  cap(0.8, stepY[2] + 0.25, 1.5, 0.06, VT_TEAL);
  cap(0.8, stepY[2] + 0.25, 1.28, 0.08, VT_CREAM);
  cap(0.8, stepY[2] + 0.25, 1.05, 0.1, VT_RED);
  slab(0.02, 0.98, 12.3, 12.55, -0.1, 0.12, VT_CREAM, ST);
  slab(0.02, 0.98, 10.0, 10.2, -0.1, 0.1, VT_CREAM, ST);
  slab(0.14, 0.64, 10.6, 11.4, -0.1, 0.5, VT_RED_DK, ST);
  const int nb = 9;
  for (int j = 0; j <= nb; j++) slab(0.16 + (0.46 * j) / nb - 0.004, 0.16 + (0.46 * j) / nb + 0.004, 10.7, 11.5, 0.1, 0.8, VT_CREAM, ST);
  {
    const double lo = jsMin(U(0.13), U(0.65)), hi = jsMax(U(0.13), U(0.65));
    const double rise = 0.9, run = 1.6, sl = jsHypot2(rise, run);
    out.quad({{P(lo, 11.5, 0.9), P(hi, 11.5, 0.9), P(hi, 12.4, -0.1), P(lo, 12.4, -0.1)}}, V3{nx * rise / sl, run / sl, nz * rise / sl}, UVN, VT_TILE, TL);
    slab(0.13, 0.65, 11.2, 11.6, 0.5, 0.95, VT_TILE, TL);
  }
  arch(0.075, 7.9, 8.9, 0.42, 0.04, VT_CREAM, ST);
  arch(0.075, 8.05, 8.9, 0.28, 0.07, VT_GLASS, GL);
  wallAt(0.075, 5.3, 6.9, 0.45, 0.04, VT_TEAL, ST);
  wallAt(0.075, 5.45, 6.75, 0.3, 0.07, VT_CREAM, ST);
  arch(0.865, 10.0, 11.0, 0.5, 0.04, VT_CREAM, ST);
  arch(0.865, 10.15, 11.0, 0.33, 0.07, VT_GLASS, GL);
  wallAt(0.88, 7.1, 8.9, 0.62, 0.04, VT_TEAL, ST);
  wallAt(0.88, 7.3, 8.7, 0.46, 0.07, VT_CREAM, ST);
  disc(0.9, 4.9, 0.55, 8, 0.04, VT_TEAL);
  disc(0.9, 4.9, 0.36, 8, 0.07, VT_CREAM);
  wallAt(0.9, 0.0, 3.1, 0.55, 0.04, VT_RED_DK, ST);
  for (double f : {0.255, 0.4, 0.555}) {
    disc(f, 6.7, 0.78, 8, 0.04, VT_TEAL);
    disc(f, 6.7, 0.52, 8, 0.07, VT_CREAM);
    disc(f, 6.7, 0.25, 8, 0.1, VT_TEAL);
  }
  panel(0.1, 0.66, 0, 3.7, 0.05, Rgb{0.07, 0.06, 0.07}, ST);
  for (double f : {0.21, 0.255, 0.4, 0.45, 0.545}) wallAt(f, 0.4, 2.8, 0.2, 0.1, Rgb{0.85, 0.65, 0.3}, VT_LIT);
  wallAt(0.125, 0.4, 3.0, 0.38, 0.1, Rgb{0.75, 0.18, 0.15}, VT_LIT);
  wallAt(0.635, 0.4, 3.0, 0.38, 0.1, Rgb{0.75, 0.18, 0.15}, VT_LIT);
  const double mw = L * 0.31, mu = U(0.34), mo = 2.2, my = 4.0;
  const P2 mp = W(mu, 0);
  lmt1::MarqueeOpts mq; mq.heading = h; mq.body = Rgb{0.93, 0.91, 0.85}; mq.band = Rgb{0.55, 0.55, 0.55}; mq.letters = Rgb{0.1, 0.1, 0.12}; mq.height = 1.7;
  lmt1::marquee(out, mp.x, my, mp.z, mw, mo, "", mq);
  const P2 sp = W(U(0.3), 0);
  lmt2::BladeOpts bo; bo.body = Rgb{0.62, 0.62, 0.62}; bo.letters = Rgb{0.94, 0.92, 0.85}; bo.width = 1.0; bo.out = 1.1; bo.heading = h;
  lmt2::bladeSign(out, sp.x, 14.2, sp.z, 8.0, "VICTORIA", bo);
  int ci = -1; double cbest = 0;
  for (const Info& e : info) {
    if (e.i == fi) continue;
    const double d = e.nx * tx + e.nz * tz;
    if (d < -0.7 && e.l > cbest) { cbest = e.l; ci = e.i; }
  }
  if (ci >= 0) {
    const Info e = info[ci];
    const double etx = (e.b.x - e.a.x) / e.l, etz = (e.b.z - e.a.z) / e.l;
    const double dEnd = (e.b.x - a.x) * nx + (e.b.z - a.z) * nz, dStart = (e.a.x - a.x) * nx + (e.a.z - a.z) * nz;
    const bool fromB = dEnd > dStart;
    auto at = [&](double d, double y, double pr) -> V3 {
      const double s = fromB ? e.l - d : d;
      return {e.a.x + etx * s + e.nx * pr, y, e.a.z + etz * s + e.nz * pr};
    };
    auto sp2 = [&](double d0, double d1, double y0, double y1, double pr, const Rgb& c) {
      if (fromB) out.quad({{at(d1, y0, pr), at(d0, y0, pr), at(d0, y1, pr), at(d1, y1, pr)}}, V3{e.nx, 0, e.nz}, UVN, c, ST);
      else out.quad({{at(d0, y0, pr), at(d1, y0, pr), at(d1, y1, pr), at(d0, y1, pr)}}, V3{e.nx, 0, e.nz}, UVN, c, ST);
    };
    const double D = jsMin(e.l, 26);
    sp2(15.5, D, 3.4, Y_ROOF, 0.03, VT_GREY);
    sp2(2.2, 15.0, 3.6, 11.8, 0.04, VT_CREAM);
    sp2(2.5, 14.7, 3.9, 11.5, 0.07, VT_MURAL);
    sp2(6.0, 9.4, 6.6, 10.2, 0.1, Rgb{0.78, 0.76, 0.73});
    sp2(6.6, 8.8, 7.4, 9.6, 0.12, Rgb{0.9, 0.87, 0.82});
    sp2(6.3, 9.1, 9.0, 10.4, 0.12, Rgb{0.5, 0.48, 0.46});
    sp2(4.8, 10.6, 3.9, 6.2, 0.1, Rgb{0.62, 0.6, 0.58});
    sp2(3.0, 5.6, 5.2, 7.2, 0.1, Rgb{0.3, 0.3, 0.32});
    sp2(9.8, 13.6, 4.6, 6.0, 0.1, Rgb{0.35, 0.35, 0.4});
    const Rgb cols[6] = {Rgb{0.93, 0.78, 0.15}, Rgb{0.2, 0.45, 0.75}, Rgb{0.7, 0.25, 0.55}, Rgb{0.95, 0.5, 0.15}, Rgb{0.25, 0.65, 0.6}, Rgb{0.55, 0.3, 0.7}};
    double d = 0.3; int k = 0;
    while (d < D - 0.5) {
      const double w = 1.4 + ((k * 7) % 5) * 0.55;
      sp2(d, jsMin(d + w, D), 0.3, 1.7 + ((k * 3) % 4) * 0.5, 0.06, cols[k % 6]);
      sp2(d + 0.3, jsMin(d + w - 0.1, D), 1.2, 2.2 + ((k * 5) % 3) * 0.4, 0.09, cols[(k + 2) % 6]);
      sp2(d, jsMin(d + w, D), 2.6, 3.4, 0.05, Rgb{0.82, 0.84, 0.88});
      d += w + 0.2; k++;
    }
  }
}

// notable.ts:3970
inline const Rgb SW_SHINGLE{0.29, 0.205, 0.157}, SW_SHINGLE2{0.235, 0.165, 0.125}, SW_WHITE{0.99, 0.98, 0.945}, SW_BOARD{1, 0.995, 0.965}, SW_TIMBER{0.165, 0.19, 0.17}, SW_SLATE{0.3, 0.34, 0.31}, SW_BRICK{0.42, 0.2, 0.15}, SW_GLASS{0.2, 0.25, 0.27}, SW_AMBER{0.4, 0.28, 0.18}, SW_DOOR{0.3, 0.17, 0.1}, SW_TILE{0.1, 0.14, 0.14};

// notable.ts:3996
inline void swedishAmericanHall_2174_Market(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double CL = surfaceTag("clapboard"), BK = surfaceTag("brick"), MTL = surfaceTag("metal");
  using Pt2 = std::array<double, 2>;
  using Poly = std::vector<Pt2>;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  int fi = 0; double fbest = -1e9;
  for (const Info& e : info) {
    if (-e.nz < 0.64) continue;
    const double score = -(e.a.z + e.b.z) / 2 + e.l * 0.01;
    if (score > fbest) { fbest = score; fi = e.i; }
  }
  const Info F = info[fi];
  const P2 a = F.a; const double nx = F.nx, nz = F.nz;
  const double tx = (F.b.x - F.a.x) / F.l, tz = (F.b.z - F.a.z) / F.l;
  const double h = std::atan2(nx, nz);
  double u0 = 1e9, u1 = -1e9, back = 0;
  for (const P2& p : ring) {
    const double u = (p.x - a.x) * tx + (p.z - a.z) * tz, pr = (p.x - a.x) * nx + (p.z - a.z) * nz;
    if (pr > -3) { u0 = jsMin(u0, u); u1 = jsMax(u1, u); }
    back = jsMin(back, pr);
  }
  const double L = u1 - u0;
  const double YE = 10.0, RIDGE = 15.0;
  auto P = [&](double f, double y, double pr) -> V3 { const double u = u0 + f * L; return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
  auto mf = [&](double mm) -> double { return mm / L; };
  auto fq = [&](const Poly& pts, double pr, const Rgb& c, double tag) {
    for (size_t i = 1; i + 1 < pts.size(); i++) out.quad({{P(pts[0][0], pts[0][1], pr), P(pts[i][0], pts[i][1], pr), P(pts[i + 1][0], pts[i + 1][1], pr), P(pts[i + 1][0], pts[i + 1][1], pr)}}, V3{nx, 0, nz}, UVN, c, tag);
  };
  auto rect = [&](double f0, double f1, double y0, double y1, double pr, const Rgb& c, double tag) { fq({{f0, y0}, {f1, y0}, {f1, y1}, {f0, y1}}, pr, c, tag); };
  auto slab = [&](double f0, double f1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
    const double u = u0 + ((f0 + f1) / 2) * L, pr = (pr0 + pr1) / 2;
    boxAlong(out, a.x + tx * u + nx * pr, (y0 + y1) / 2, a.z + tz * u + nz * pr, ((f1 - f0) * L) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
  };
  auto semi = [&](double f, double y, double r, double pr, const Rgb& c, bool up, double tag, int k) {
    Poly pts = {{f, y}};
    for (int i = 0; i <= k; i++) { const double t = (M_PI * i) / k; pts.push_back({f + mf(std::cos(t) * r), y + (up ? 1 : -1) * std::sin(t) * r}); }
    fq(pts, pr, c, tag);
  };
  auto plane = [&](const std::vector<V3>& pts, const Rgb& c) {
    const double e1[3] = {pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2]};
    const double e2[3] = {pts[2][0] - pts[0][0], pts[2][1] - pts[0][1], pts[2][2] - pts[0][2]};
    V3 nn{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    const double len = jsOr1(jsHypot2(jsHypot2(nn[0], nn[1]), nn[2]));
    nn = {nn[0] / len, nn[1] / len, nn[2] / len};
    double cen[3] = {0, 0, 0};
    for (const V3& p : pts) { cen[0] = cen[0] + p[0] / pts.size(); cen[1] = cen[1] + p[1] / pts.size(); cen[2] = cen[2] + p[2] / pts.size(); }
    const V3 ins = P(0.5, 5, -8);
    if ((cen[0] - ins[0]) * nn[0] + (cen[1] - ins[1]) * nn[1] + (cen[2] - ins[2]) * nn[2] < 0) nn = {-nn[0], -nn[1], -nn[2]};
    if (pts.size() == 3) out.quad({{pts[0], pts[1], pts[2], pts[2]}}, nn, UVN, c, TL);
    else out.quad({{pts[0], pts[1], pts[2], pts[3]}}, nn, UVN, c, TL);
  };
  auto board = [&](double f0, double y0, double f1, double y1, double w, double pr, double scal) {
    fq({{f0, y0 - w}, {f1, y1 - w}, {f1, y1}, {f0, y0}}, pr, SW_BOARD, ST);
    fq({{f0, y0 - w - 0.13}, {f1, y1 - w - 0.13}, {f1, y1 - w}, {f0, y0 - w}}, pr - 0.02, SW_TIMBER, ST);
    if (scal > 0) {
      const double len = jsHypot2((f1 - f0) * L, y1 - y0), k = jsMax(1, jsRound(len / scal));
      for (int i = 0; i < k; i++) {
        const double t = (i + 0.5) / k;
        semi(f0 + (f1 - f0) * t, y0 + (y1 - y0) * t - w - 0.05, scal * 0.38, pr, SW_BOARD, false, ST, 6);
      }
    }
  };
  for (const Info& e : info) {
    out.quad({{{e.a.x, -3, e.a.z}, {e.b.x, -3, e.b.z}, {e.b.x, YE, e.b.z}, {e.a.x, YE, e.a.z}}}, V3{e.nx, 0, e.nz}, UVN, SW_SHINGLE, CL);
  }
  capPolygonWithHoles(out, {ring}, YE - 0.02, SW_SLATE, surfaceTag("concrete"));
  for (double y = 0.5; y < 9.8; y += 0.46) rect(-0.002, 1.002, y, y + 0.15, 0.015, SW_SHINGLE2, CL);
  const double pe = 0.8, bk = back - 0.3, rf = 0.5;
  const double run = (L / 2 + 0.3);
  const double rs = pe - run, re = bk + run;
  const double eaveL = -0.3 / L, eaveR = 1 + 0.3 / L;
  plane({P(eaveL, YE, pe), P(eaveR, YE, pe), P(rf, RIDGE, rs)}, SW_SLATE);
  plane({P(eaveR, YE, pe), P(eaveR, YE, bk), P(rf, RIDGE, re), P(rf, RIDGE, rs)}, SW_SLATE);
  plane({P(eaveL, YE, pe), P(rf, RIDGE, rs), P(rf, RIDGE, re), P(eaveL, YE, bk)}, SW_SLATE);
  plane({P(eaveL, YE, bk), P(rf, RIDGE, re), P(eaveR, YE, bk)}, SW_SLATE);
  auto roofY = [&](double f, double pr) -> double { return jsMin(YE + (pe - pr) * ((RIDGE - YE) / run), YE + (jsMin(f, 1 - f) * L + 0.3) * ((RIDGE - YE) / run)); };
  const double GP = 0.5;
  const double fA = 0.123, fB = 0.422, fC = 0.5, fD = 0.578, fE = 0.877, yA = 9.6, yB = 17.7, yC = 15.4;
  auto fl = [&](double y) -> double { return fA + ((y - yA) / (yB - yA)) * (fB - fA); };
  fq({{fA, yA}, {fE, yA}, {fC, yC}}, GP, SW_WHITE, ST);
  fq({{fA, yA}, {fC, yC}, {fB, yB}}, GP, SW_WHITE, ST);
  fq({{fC, yC}, {fE, yA}, {fD, yB}}, GP, SW_WHITE, ST);
  auto hbar = [&](double y, double t, double f0, double f1) { slab(f0, f1, y, y + t, GP - 0.02, GP + 0.1, SW_TIMBER, ST); };
  auto vbar = [&](double f, double y0, double y1, double wm) { slab(f - mf(wm) / 2, f + mf(wm) / 2, y0, y1, GP - 0.02, GP + 0.1, SW_TIMBER, ST); };
  slab(fA, fE, 9.45, 9.75, 0, GP + 0.15, SW_BOARD, ST);
  hbar(11.55, 0.2, fl(11.55) + 0.003, 1 - fl(11.55) - 0.003);
  hbar(14.3, 0.2, fl(14.3) + 0.003, 1 - fl(14.3) - 0.003);
  hbar(9.75, 0.2, fA, fE);
  for (double f : {0.25, 0.37, 0.5, 0.63, 0.75}) vbar(f, 9.75, 11.55, 0.26);
  for (double f : {0.43, 0.57}) vbar(f, 14.3, 15.3, 0.12);
  for (double f : {0.31, 0.69}) vbar(f, 14.3, 15.0, 0.12);
  for (double f : {0.36, 0.5, 0.64}) vbar(f, 11.55, 14.3, 0.26);
  for (double f : {0.36, 0.5, 0.64}) vbar(f, 14.3, 15.3, 0.26);
  for (double f : {fB, fD}) vbar(f, 14.5, 16.4, 0.2);
  vbar(0.31, 11.55, 14.3, 0.26); vbar(0.69, 11.55, 14.3, 0.26);
  for (double f : {fB, fD}) { semi(f, 15.85, 0.62, GP + 0.04, SW_TIMBER, true, ST, 6); semi(f, 15.9, 0.34, GP + 0.07, SW_WHITE, false, ST, 6); }
  rect(0.372, 0.628, 12.0, 14.12, GP + 0.04, SW_TIMBER, ST);
  for (int i = 0; i < 4; i++) rect(0.378 + i * 0.0625, 0.378 + i * 0.0625 + 0.054, 12.12, 14.0, GP + 0.07, SW_GLASS, GL);
  slab(0.36, 0.64, 12.0, 12.1, GP, GP + 0.75, SW_TIMBER, ST);
  slab(0.36, 0.64, 12.85, 12.95, GP + 0.7, GP + 0.78, Rgb{0.75, 0.75, 0.72}, MTL);
  for (int i = 0; i <= 16; i++) rect(0.36 + (0.28 * i) / 16 - 0.002, 0.36 + (0.28 * i) / 16 + 0.002, 12.1, 12.85, GP + 0.78, Rgb{0.75, 0.75, 0.72}, MTL);
  rect(0.29, 0.318, 5.7, 9.6, GP, SW_WHITE, ST); rect(0.7, 0.728, 5.7, 9.6, GP, SW_WHITE, ST);
  board(fA, yA, fB, yB, 1.35, GP + 0.25, 1.1);
  board(fD, yB, fE, yA, 1.35, GP + 0.25, 1.1);
  board(fB, yB, fC, yC, 0.9, GP + 0.25, 0.8);
  board(fC, yC, fD, yB, 0.9, GP + 0.25, 0.8);
  const double dp = -5.5;
  const double gab[4][4] = {{fA, yA, fB, yB}, {fB, yB, fC, yC}, {fC, yC, fD, yB}, {fD, yB, fE, yA}};
  for (const auto& g : gab) {
    const double fa = g[0], ya = g[1], fb = g[2], yb = g[3];
    plane({P(fa, ya, GP + 0.2), P(fb, yb, GP + 0.2), P(fb, yb, dp), P(fa, ya, dp)}, SW_SLATE);
  }
  fq({{fA, yA}, {fE, yA}, {fC, yC}}, dp, SW_SLATE, ST);
  fq({{fA, yA}, {fC, yC}, {fB, yB}}, dp, SW_SLATE, ST);
  fq({{fC, yC}, {fE, yA}, {fD, yB}}, dp, SW_SLATE, ST);
  auto dormer = [&](double fc) {
    const double hw = mf(1.2), dpr = -1.2, by = roofY(fc, dpr) - 0.25;
    slab(fc - hw, fc + hw, by, 13.0, dpr - 2.0, dpr, SW_SHINGLE, CL);
    rect(fc - hw, fc + hw, by, 13.0, dpr + 0.02, SW_SHINGLE2, CL);
    rect(fc - mf(0.42), fc + mf(0.42), 12.0, 13.4, dpr + 0.06, SW_TIMBER, ST);
    rect(fc - mf(0.34), fc + mf(0.34), 12.1, 13.3, dpr + 0.09, SW_GLASS, GL);
    rect(fc - mf(0.02), fc + mf(0.02), 12.1, 13.3, dpr + 0.11, SW_BOARD, ST);
    fq({{fc - hw, 13.0}, {fc + hw, 13.0}, {fc, 15.0}}, dpr + 0.02, SW_WHITE, ST);
    board(fc - hw - mf(0.1), 12.95, fc, 15.15, 0.7, dpr + 0.14, 0.7);
    board(fc, 15.15, fc + hw + mf(0.1), 12.95, 0.7, dpr + 0.14, 0.7);
    for (double s : {-1.0, 1.0}) plane({P(fc + s * (hw + mf(0.1)), 12.95, dpr + 0.15), P(fc, 15.15, dpr + 0.15), P(fc, 15.15, dpr - 2.6), P(fc + s * (hw + mf(0.1)), 12.95, dpr - 2.6)}, SW_SLATE);
  };
  dormer(0.136); dormer(0.864);
  slab(0.01, 0.065, 11.3, 15.2, -2.3, -1.0, SW_SHINGLE, CL); slab(0.005, 0.07, 15.2, 15.45, -2.4, -0.9, SW_SHINGLE2, CL);
  slab(0.935, 0.99, 11.3, 15.9, -2.3, -1.0, SW_SHINGLE, CL); slab(0.93, 0.995, 15.9, 16.15, -2.4, -0.9, SW_SHINGLE2, CL);
  rect(0.09, 0.17, 7.9, 9.5, 0.03, SW_TIMBER, ST); rect(0.104, 0.156, 8.1, 9.3, 0.07, SW_GLASS, GL);
  slab(0.07, 0.215, 5.35, 7.75, 0, 0.7, SW_TIMBER, ST);
  rect(0.085, 0.2, 5.65, 7.45, 0.72, SW_GLASS, GL);
  for (double f : {0.123, 0.162}) rect(f - 0.002, f + 0.002, 5.65, 7.45, 0.74, SW_TIMBER, ST);
  plane({P(0.06, 7.75, 0.85), P(0.225, 7.75, 0.85), P(0.225, 8.6, 0.1), P(0.06, 8.6, 0.1)}, SW_SLATE);
  plane({P(0.06, 7.75, 0.85), P(0.06, 8.6, 0.1), P(0.06, 7.75, 0.1)}, SW_SLATE);
  plane({P(0.225, 7.75, 0.85), P(0.225, 8.6, 0.1), P(0.225, 7.75, 0.1)}, SW_SLATE);
  fq({{0.8, 5.4}, {0.94, 5.4}, {0.94, 8.0}, {0.87, 9.15}, {0.8, 8.0}}, 0.04, SW_TIMBER, ST);
  fq({{0.812, 5.55}, {0.928, 5.55}, {0.928, 7.95}, {0.87, 8.95}, {0.812, 7.95}}, 0.08, SW_GLASS, GL);
  for (double f : {0.84, 0.87, 0.9}) rect(f - 0.002, f + 0.002, 5.55, f == 0.87 ? 8.9 : 8.1, 0.11, SW_TIMBER, ST);
  for (double y : {6.3, 7.0, 7.7}) rect(0.812, 0.928, y, y + 0.08, 0.11, SW_TIMBER, ST);
  slab(0.295, 0.72, 5.6, 5.75, 0.1, 0.95, SW_TIMBER, MTL);
  slab(0.295, 0.72, 6.6, 6.7, 0.9, 0.97, SW_TIMBER, MTL);
  for (int i = 0; i <= 22; i++) { const double f = 0.295 + (0.425 * i) / 22; rect(f - 0.0015, f + 0.0015, 5.75, 6.6, 0.96, SW_TIMBER, MTL); }
  slab(0, 0.045, 0, 4.4, 0, 0.12, SW_BRICK, BK); slab(0.225, 0.272, 0, 4.4, 0, 0.12, SW_BRICK, BK); slab(0.975, 1.0, 0, 4.4, 0, 0.12, SW_BRICK, BK);
  rect(0.272, 0.98, 0, 0.75, 0.05, SW_TILE, surfaceTag("tile"));
  slab(0.265, 0.985, 3.4, 3.95, 0, 0.22, SW_TIMBER, ST);
  const double shops[2][2] = {{0.275, 0.535}, {0.715, 0.975}};
  for (const auto& sh : shops) {
    const double f0 = sh[0], f1 = sh[1];
    slab(f0, f1, 0.75, 3.4, 0, 0.12, SW_TIMBER, ST);
    const double w = (f1 - f0 - 0.03) / 3;
    for (int i = 0; i < 3; i++) rect(f0 + 0.01 + i * (w + 0.005), f0 + 0.01 + i * (w + 0.005) + w, 0.95, 3.15, 0.14, (f0 > 0.5 && i == 1) ? SW_GLASS : SW_AMBER, GL);
  }
  rect(0.585, 0.67, 0, 3.0, 0.1, SW_DOOR, ST); semi(0.6275, 3.0, L * 0.0425, 0.1, SW_DOOR, true, ST, 6);
  rect(0.62, 0.635, 0, 3.0, 0.12, SW_TIMBER, ST); slab(0.575, 0.68, 3.35, 3.5, 0, 0.5, SW_TIMBER, ST);
  rect(0.06, 0.215, 0, 3.9, 0.06, Rgb{0.08, 0.075, 0.07}, ST); rect(0.09, 0.19, 0, 2.7, 0.1, Rgb{0.17, 0.1, 0.07}, ST);
  const double cf0 = -0.015, cf1 = 0.26, ch = 1.4;
  fq({{cf0, 3.95}, {cf1, 3.95}, {(cf0 + cf1) / 2, 5.3}}, ch, SW_WHITE, ST);
  board(cf0 - 0.01, 3.95, (cf0 + cf1) / 2, 5.4, 0.45, ch + 0.05, 0);
  board((cf0 + cf1) / 2, 5.4, cf1 + 0.01, 3.95, 0.45, ch + 0.05, 0);
  slab(cf0 + 0.01, cf1 - 0.01, 3.4, 3.95, ch - 0.12, ch, SW_BOARD, ST);
  const double sgs[3][2] = {{0.03, 0.095}, {0.105, 0.205}, {0.215, 0.25}};
  for (const auto& sg : sgs) slab(sg[0], sg[1], 3.58, 3.78, ch, ch + 0.04, SW_TIMBER, ST);
  for (double s : {-1.0, 1.0}) plane({P((cf0 + cf1) / 2 + s * (cf1 - cf0) / 2 * 1.04, 3.95, ch + 0.06), P((cf0 + cf1) / 2, 5.4, ch + 0.06), P((cf0 + cf1) / 2, 5.4, 0.1), P((cf0 + cf1) / 2 + s * (cf1 - cf0) / 2 * 1.04, 3.95, 0.1)}, SW_SLATE);
  for (double f : {0.0, 0.245}) slab(f, f + 0.02, 0, 3.4, ch - 0.15, ch, SW_BOARD, ST);
}

// notable.ts:6653
inline const Rgb CH_WALL{0.85, 0.81, 0.73}, CH_BASE{0.78, 0.73, 0.65}, CH_TRIM{0.9, 0.875, 0.83}, CH_SLATE{0.29, 0.306, 0.333}, CH_SLATE_DK{0.22, 0.235, 0.262}, CH_IRON{0.227, 0.227, 0.227}, CH_GLASS{0.15, 0.18, 0.22}, CH_DOOR{0.11, 0.1, 0.095}, CH_CHIM{0.74, 0.7, 0.64};

// notable.ts:6680
inline void theChateau_2701_VanNess(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  using sf_notable_f_ts::emOpening;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double Y_BASE = 5.2, FH = 2.9, Y_EAVE = Y_BASE + 0.2 + 6 * FH;
  const double D1 = 2.8, Y1 = Y_EAVE + 5.0, D2 = 6.4, Y2 = Y_EAVE + 6.3;
  auto surf = [&](double d) -> double { return d <= D1 ? Y_EAVE + (d * (Y1 - Y_EAVE)) / D1 : Y1 + ((jsMin(d, D2) - D1) * (Y2 - Y1)) / (D2 - D1); };
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n]; const double l = jsOr1(jsHypot2(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  auto best = [&](double (*fn)(const Info&), int notI) -> int {
    int bi = -1;
    for (const Info& e : info) {
      if (e.i == notI) continue;
      if (bi == -1 || fn(e) + e.l * 0.01 > fn(info[bi]) + info[bi].l * 0.01) bi = e.i;
    }
    return bi;
  };
  const int fi = best([](const Info& e) { return -e.nz; }, -1), si = best([](const Info& e) { return -e.nx; }, fi);
  auto inset = [&](double d) {
    Ring r;
    for (int i = 0; i < n; i++) {
      const Info& e = info[i]; const Info& p = info[(i + n - 1) % n];
      const double k = 1 + (p.nx * e.nx + p.nz * e.nz);
      r.push_back({e.a.x - ((p.nx + e.nx) / k) * d, e.a.z - ((p.nz + e.nz) / k) * d});
    }
    return r;
  };
  const Ring r1 = inset(D1), r2 = inset(D2);
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    const bool street = e.i == fi || e.i == si;
    auto tri = [&](const V3& p0, const V3& p1, const V3& p2, const Rgb& c, double tag, const V3& nrm) { out.quad({{p0, p1, p2, p2}}, nrm, UVN, c, tag); };
    panel(0, l, -3, Y_EAVE, 0, CH_WALL, ST);
    panel(0, l, 0, Y_BASE, 0.05, CH_BASE, ST);
    if (street) for (double y = 0.9; y < Y_BASE - 0.3; y += 0.9) panel(0, l, y, y + 0.07, 0.09, CH_WALL, ST);
    slab(-0.1, l + 0.1, Y_BASE - 0.12, Y_BASE + 0.2, 0, 0.26, CH_TRIM, ST);
    slab(-0.15, l + 0.15, Y_EAVE - 0.55, Y_EAVE + 0.05, 0, 0.55, CH_TRIM, ST);
    slab(-0.1, l + 0.1, Y_EAVE - 1.0, Y_EAVE - 0.55, 0, 0.18, CH_TRIM, ST);
    const P2 A1 = r1[e.i], B1 = r1[(e.i + 1) % n], A2 = r2[e.i], B2 = r2[(e.i + 1) % n];
    const double sl = jsHypot2(D1, Y1 - Y_EAVE);
    out.quad({{{a.x, Y_EAVE, a.z}, {b.x, Y_EAVE, b.z}, {B1.x, Y1, B1.z}, {A1.x, Y1, A1.z}}}, V3{nx * (Y1 - Y_EAVE) / sl, D1 / sl, nz * (Y1 - Y_EAVE) / sl}, UVN, CH_SLATE, TL);
    const double s2 = jsHypot2(D2 - D1, Y2 - Y1);
    out.quad({{{A1.x, Y1, A1.z}, {B1.x, Y1, B1.z}, {B2.x, Y2, B2.z}, {A2.x, Y2, A2.z}}}, V3{nx * (Y2 - Y1) / s2, (D2 - D1) / s2, nz * (Y2 - Y1) / s2}, UVN, CH_SLATE, TL);
    const double nb = jsMax(1, jsRound(l / 3.3)), pitch = l / nb;
    auto bayU = [&](double j) -> double { return pitch * (j + 0.5); };
    struct Arch { double fr, hw; bool door; };
    std::vector<Arch> arches;
    if (e.i == fi) arches = {{0.2, 1.65, true}, {0.5, 0.6, false}, {0.76, 1.65, true}};
    else if (e.i == si) arches = {{0.3, 1.65, true}, {0.52, 0.6, false}, {0.7, 1.65, true}, {0.92, 0.6, false}};
    for (const Arch& ar : arches) {
      const double fr = ar.fr, hw = ar.hw; const bool door = ar.door;
      const double cx = a.x + tx * l * fr, cz = a.z + tz * l * fr;
      const double top = door ? 3.5 : 3.0;
      emOpening(out, cx, cz, tx, tz, nx, nz, door ? 0.2 : 1.3, top, hw + 0.3, hw + 0.2, CH_TRIM, ST, 0.1, 6);
      emOpening(out, cx, cz, tx, tz, nx, nz, door ? 0.2 : 1.45, top, hw, hw * 0.9, door ? CH_DOOR : CH_GLASS, door ? ST : GL, 0.14, 6);
    }
    for (int f = 0; f < 6; f++) {
      const double y0 = Y_BASE + 0.2 + f * FH;
      for (int j = 0; j < nb; j++) {
        const double u = bayU(j);
        const double hw = jsMin(1.15, pitch * 0.36);
        panel(u - hw - 0.12, u + hw + 0.12, y0 + 0.7, y0 + 2.4, 0.04, CH_TRIM, ST);
        panel(u - hw, u - 0.07, y0 + 0.82, y0 + 2.3, 0.08, CH_GLASS, GL);
        panel(u + 0.07, u + hw, y0 + 0.82, y0 + 2.3, 0.08, CH_GLASS, GL);
        panel(u - 0.07, u + 0.07, y0 + 0.82, y0 + 2.3, 0.09, CH_TRIM, ST);
        if (street) panel(u - hw - 0.22, u + hw + 0.22, y0 + 0.58, y0 + 0.72, 0.1, CH_TRIM, ST);
      }
      if (street && f >= 1) panel(0, l, y0 + 0.5, y0 + 0.56, 0.03, CH_BASE, ST);
    }
    if (street) for (double u : {0.28, l - 0.28}) slab(u - 0.28, u + 0.28, Y_BASE + 0.2, Y_EAVE - 0.55, 0, 0.14, CH_TRIM, ST);
    auto dormer = [&](double u, double tall) {
      const double pr = -0.25, hw = 0.95, yb = Y_EAVE + 0.25, yh = Y_EAVE + 3.0 + tall, ya = yh + 0.9;
      panel(u - hw, u + hw, yb, yh, pr, CH_TRIM, ST);
      panel(u - hw + 0.28, u - 0.05, yb + 0.25, yh - 0.25, pr + 0.04, CH_GLASS, GL);
      panel(u + 0.05, u + hw - 0.28, yb + 0.25, yh - 0.25, pr + 0.04, CH_GLASS, GL);
      tri(P(u - hw - 0.08, yh, pr + 0.06), P(u + hw + 0.08, yh, pr + 0.06), P(u, ya + 0.1, pr + 0.06), CH_TRIM, ST, V3{nx, 0, nz});
      tri(P(u - 0.55, yh + 0.1, pr + 0.1), P(u + 0.55, yh + 0.1, pr + 0.1), P(u, ya - 0.2, pr + 0.1), CH_SLATE_DK, ST, V3{nx, 0, nz});
      const double dB = surf(-pr), dR = jsMin(2.6 + tall * 0.6, D2 - 0.4);
      for (double s : {-1.0, 1.0}) {
        const V3 sn{s * tx * 0.8 + nx * 0.3, 0.6, s * tz * 0.8 + nz * 0.3};
        out.quad({{P(u + s * hw, yh, pr), P(u, ya, pr), P(u, ya + 0.15, -dR), P(u + s * hw, jsMax(yh, surf(dR)), -dR)}}, sn, UVN, CH_SLATE, TL);
        tri(P(u + s * hw, dB, pr), P(u + s * hw, yh, pr), P(u + s * hw, jsMax(yh, surf(dR)), -dR), CH_SLATE_DK, TL, V3{s * tx, 0, s * tz});
      }
    };
    const double nd = street ? nb : std::floor(nb / 2);
    for (int j = 0; j < nd; j++) {
      const double u = street ? bayU(j) : pitch * (j * 2 + 1);
      const bool clear = street && (u < 4.4 || u > l - 4.4 || (e.i == si && std::fabs(u - l / 2) < 2.6));
      if (!clear && u > 1.2 && u < l - 1.2) dormer(u, 0);
    }
    if (street) {
      std::vector<double> gus = {3.2, l - 3.2};
      if (e.i == si) gus.push_back(l / 2);
      for (double u : gus) {
        const double w = 2.9, yA = Y_EAVE + 6.0, yR = Y_EAVE + 7.0, dR = 3.7;
        tri(P(u - w, Y_EAVE, 0.02), P(u + w, Y_EAVE, 0.02), P(u, yA, 0.02), CH_WALL, ST, V3{nx, 0, nz});
        tri(P(u - w + 0.3, Y_EAVE + 0.1, 0.05), P(u + w - 0.3, Y_EAVE + 0.1, 0.05), P(u, yA - 0.4, 0.05), CH_TRIM, ST, V3{nx, 0, nz});
        for (double du : {-1.4, 0.0, 1.4}) {
          const double hh = du == 0 ? 0.6 : 0.46;
          emOpening(out, a.x + tx * (u + du) + nx * 0.06, a.z + tz * (u + du) + nz * 0.06, tx, tz, nx, nz, Y_EAVE + 0.55, Y_EAVE + (du == 0 ? 2.7 : 2.2), hh + 0.12, hh * 0.9, CH_TRIM, ST, 0.07, 6);
          emOpening(out, a.x + tx * (u + du) + nx * 0.06, a.z + tz * (u + du) + nz * 0.06, tx, tz, nx, nz, Y_EAVE + 0.65, Y_EAVE + (du == 0 ? 2.7 : 2.2), hh, hh * 0.85, CH_GLASS, GL, 0.1, 6);
        }
        for (double s : {-1.0, 1.0}) {
          const double bk = surf(dR);
          const V3 sn{s * tx * 0.85 + nx * 0.2, 0.7, s * tz * 0.85 + nz * 0.2};
          out.quad({{P(u + s * w, Y_EAVE, 0.12), P(u, yA, 0.12), P(u, yR, -dR), P(u + s * w, bk, -dR)}}, sn, UVN, CH_SLATE, TL);
          tri(P(u + s * w, Y_EAVE, 0), P(u + s * w, Y_EAVE, -0.01), P(u + s * w, bk, -dR), CH_SLATE_DK, TL, V3{s * tx, 0, s * tz});
        }
        slab(u - 0.12, u + 0.12, yA - 0.1, yA + 0.35, -0.1, 0.1, CH_TRIM, ST);
      }
    }
    auto escape = [&](double u) {
      for (int f = 0; f < 6; f++) {
        const double y = Y_BASE + 0.2 + f * FH + 0.55;
        slab(u - 1.05, u + 1.05, y - 0.05, y + 0.05, 0.02, 1.0, CH_IRON, ST);
        slab(u - 1.05, u + 1.05, y + 0.95, y + 1.0, 0.96, 1.0, CH_IRON, ST);
        slab(u - 1.05, u - 1.0, y + 0.05, y + 1.0, 0.02, 1.0, CH_IRON, ST);
        slab(u + 1.0, u + 1.05, y + 0.05, y + 1.0, 0.02, 1.0, CH_IRON, ST);
        if (f > 0) {
          const double dir = f % 2 == 0 ? 1 : -1, uc = u + dir * 0.45, p = 1.02;
          const std::array<V3, 4> q = {{P(uc - 0.3, y - FH, p), P(uc + 0.3, y - FH, p), P(uc + 0.3 - dir * 0.9, y, p), P(uc - 0.3 - dir * 0.9, y, p)}};
          out.quad(q, V3{nx, 0, nz}, UVN, CH_IRON, ST);
          out.quad({{q[1], q[0], q[3], q[2]}}, V3{-nx, 0, -nz}, UVN, CH_IRON, ST);
        }
      }
    };
    if (e.i == fi) escape(l * 0.72);
    if (e.i == si) { escape(l * 0.4); escape(l * 0.84); }
  }
  auto chim = [&](const Info& e, double fr, double d) {
    const double tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l;
    const double cx = e.a.x + tx * e.l * fr - e.nx * d, cz = e.a.z + tz * e.l * fr - e.nz * d;
    const double h = std::atan2(e.nx, e.nz), y0 = surf(d) - 0.3;
    boxAlong(out, cx, (y0 + 30.1) / 2, cz, 0.55, (30.1 - y0) / 2, 0.45, h, CH_CHIM, ST);
    boxAlong(out, cx, 30.2, cz, 0.7, 0.14, 0.6, h, CH_TRIM, ST);
    boxAlong(out, cx, 30.5, cz, 0.45, 0.16, 0.35, h, CH_SLATE_DK, ST);
  };
  auto bigStack = [&](const Info& e, double fr, double d) {
    const double tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l;
    const double cx = e.a.x + tx * e.l * fr - e.nx * d, cz = e.a.z + tz * e.l * fr - e.nz * d, h = std::atan2(e.nx, e.nz);
    boxAlong(out, cx, (surf(d) - 0.3 + 30.3) / 2, cz, 1.0, (30.3 - surf(d) + 0.3) / 2, 0.8, h, CH_SLATE_DK, ST);
    boxAlong(out, cx, 30.4, cz, 1.15, 0.1, 0.95, h, CH_TRIM, ST);
  };
  const Info E = info[fi], S = info[si];
  chim(E, 0.36, 5.2); chim(E, 0.64, 5.6);
  chim(S, 0.22, 5.4); bigStack(S, 0.42, 5.4); chim(S, 0.62, 5.6); chim(S, 0.82, 5.2);
  capPolygonWithHoles(out, {r2}, Y2, CH_SLATE, surfaceTag("concrete"));
}

// notable.ts:6424
inline const Rgb HM_WALL{0.72, 0.67, 0.56}, HM_STONE{0.78, 0.74, 0.65}, HM_TRIM{0.88, 0.83, 0.7}, HM_GROOVE{0.74, 0.69, 0.56}, HM_CORN{0.149, 0.188, 0.169}, HM_CORN2{0.12, 0.18, 0.15}, HM_BASE{0.165, 0.169, 0.176}, HM_NAVY{0.12, 0.15, 0.23}, HM_GLASS{0.2, 0.25, 0.3}, HM_SHOP{0.3, 0.38, 0.4}, HM_IRON{0.04, 0.04, 0.045}, HM_ORANGE{0.78, 0.26, 0.1};

// notable.ts:6450
inline void hotelMetropolis_2_Turk(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), AS = surfaceTag("ashlar"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  Ring ring = ringOf(fit);
  for (int k = 0; k < 30 && ring.size() > 4; k++) {
    int j = -1;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      if (jsHypot2(b.x - a.x, b.z - a.z) < 1.8) { j = (int)i; break; }
    }
    if (j < 0) break;
    ring.erase(ring.begin() + ((j + 1) % ring.size()));
  }
  const int n = (int)ring.size();
  const double Y0 = -3, YB = 4.8, YR = 11.7, YS = 12.2, FS = 3.2, YT = 28.2, YC = 30.6, YF = 32.2, YFT = 33.4, YTOP = 35.0;
  struct Info { P2 a, b; double l, tx, tz, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    double l = jsHypot2(b.x - a.x, b.z - a.z); if (l == 0 || std::isnan(l)) l = 1e-6;
    info.push_back({a, b, l, (b.x - a.x) / l, (b.z - a.z) / l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  std::vector<P2> vo;
  for (int k = 0; k < n; k++) {
    const Info& e0 = info[(k + n - 1) % n]; const Info& e1 = info[k];
    const double kk = jsMax(0.35, 1 + e0.nx * e1.nx + e0.nz * e1.nz);
    vo.push_back({(e0.nx + e1.nx) / kk, (e0.nz + e1.nz) / kk});
  }
  auto hash = [](double a, double b) -> double { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); };
  for (int ei = 0; ei < n; ei++) {
    const P2 a = info[ei].a, b = info[ei].b; const double l = info[ei].l, tx = info[ei].tx, tz = info[ei].tz, nx = info[ei].nx, nz = info[ei].nz;
    const double h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      if (u1 - u0 < 0.01) return;
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (y0 + y1) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    const bool front = l > 10 && nz < -0.7, mason = l > 10 && nx > 0.7, rear = l > 10 && nz > 0.7;
    const bool street = front || mason;
    const P2 va = vo[ei], vb = vo[(ei + 1) % n];
    auto A = [&](double y, double off) -> V3 { return {a.x + va.x * off, y, a.z + va.z * off}; };
    auto B = [&](double y, double off) -> V3 { return {b.x + vb.x * off, y, b.z + vb.z * off}; };
    if (l < 0.5) continue;
    panel(0, l, Y0, YC, 0, rear ? HM_NAVY : HM_WALL, ST);
    {
      const double ns = nx * 0.72, nzs = nz * 0.72;
      out.quad({{A(YC, 0), B(YC, 0), B(YF, 1.6), A(YF, 1.6)}}, V3{ns, -0.69, nzs}, UVN, HM_CORN, ST);
      out.quad({{A(YF, 1.6), B(YF, 1.6), B(YFT, 1.6), A(YFT, 1.6)}}, V3{nx, 0, nz}, UVN, HM_CORN, ST);
      out.quad({{A(YFT, 1.6), B(YFT, 1.6), B(YTOP, -1.4), A(YTOP, -1.4)}}, V3{nx * 0.6, 0.8, nz * 0.6}, UVN, HM_CORN2, ST);
      if (l > 2) {
        for (double u = 0.4; u < l - 0.3; u += 0.9) {
          const double t0 = u / l, t1 = jsMin(1, (u + 0.55) / l);
          auto q = [&](double t, double y, double off) -> V3 {
            const V3 p = A(y, off), r = B(y, off);
            return {p[0] + (r[0] - p[0]) * t, y, p[2] + (r[2] - p[2]) * t};
          };
          out.quad({{q(t0, YFT, 1.66), q(t1, YFT, 1.66), q(t1, YFT + 0.18, 1.66), q(t0, YFT + 0.18, 1.66)}}, V3{nx, 0, nz}, UVN, HM_CORN2, ST);
        }
      }
    }
    if (l < 3) continue;
    if (street || rear) {
      if (street) {
        panel(0, l, Y0, YB, 0.14, HM_BASE, ST);
        panel(0, l, YB - 0.5, YB, 0.2, HM_TRIM, ST);
        const double nw = jsMax(2, jsRound((l - 2) / 3.6)), pw = (l - 2) / nw;
        for (int k = 0; k < nw; k++) {
          const double u0 = 1 + k * pw + 0.2;
          panel(u0, u0 + pw - 0.4, 0.5, 3.6, 0.17, HM_SHOP, GL);
          panel(u0 - 0.05, u0 + 0.05, 0.4, 3.7, 0.2, HM_BASE, MT);
        }
        slab(0, l, 3.7, 4.2, 0.14, 0.3, HM_BASE, ST);
        if (front) {
          slab(l * 0.4, l * 0.4 + 5, 3.4, 3.7, 0.14, 1.6, Rgb{0.12, 0.2, 0.17}, ST);
          slab(l - 7.2, l - 6.7, 0, 3.6, 0.16, 0.6, HM_ORANGE, ST);
          slab(l - 2.7, l - 2.2, 0, 3.6, 0.16, 0.6, HM_ORANGE, ST);
        }
      } else {
        panel(0, l, Y0, YB + 0.5, 0.1, HM_BASE, ST);
      }
    } else {
      panel(0, l, Y0, 1.2, 0.05, HM_GROOVE, ST);
    }
    if (street) {
      panel(0, l, YB, YR, 0.04, HM_STONE, AS);
      for (double y = YB + 0.4; y < YR; y += 0.85) panel(0, l, y, y + 0.07, 0.07, HM_GROOVE, AS);
      slab(0, l, YR, YR + 0.5, 0, 0.35, HM_TRIM, ST);
      slab(0, l, YB, YB + 0.18, 0, 0.22, HM_TRIM, ST);
      slab(0, l, YT - 0.3, YT + 0.1, 0, 0.3, HM_TRIM, ST);
      slab(0, l, YC - 0.35, YC, 0, 0.5, HM_TRIM, ST);
      const double nc = jsMax(2, jsRound((l - 1.6) / 3.3)), pit = (l - 1.6) / nc;
      struct Row { double y, hh; bool rust; };
      std::vector<Row> rows = {{5.7, 1.9, true}, {9.2, 1.9, true}};
      for (int f = 0; f < 5; f++) rows.push_back({YS + 0.55 + f * FS + 0.3, 2.05, false});
      const int BAYS[5][2] = {{1, 1}, {2, 2}, {2, 4}, {3, 4}, {4, 3}};
      for (int c = 0; c < nc; c++) {
        const double uc = 0.8 + pit * (c + 0.5);
        for (size_t ri = 0; ri < rows.size(); ri++) {
          const Row& r = rows[ri];
          const double w = 1.9;
          panel(uc - w / 2 - 0.2, uc + w / 2 + 0.2, r.y - 0.15, r.y + r.hh + 0.25, 0.07, HM_TRIM, ST);
          bool bay = false;
          if (front && !r.rust) for (const auto& bb : BAYS) if (bb[0] == c && bb[1] == (int)ri - 2) bay = true;
          if (bay) {
            const double pr = 0.7;
            slab(uc - w / 2 - 0.15, uc + w / 2 + 0.15, r.y - 0.55, r.y - 0.1, 0.05, pr + 0.1, HM_TRIM, ST);
            slab(uc - w / 2 - 0.1, uc + w / 2 + 0.1, r.y + r.hh + 0.1, r.y + r.hh + 0.35, 0.05, pr + 0.1, HM_TRIM, ST);
            panel(uc - w / 2, uc + w / 2, r.y, r.y + r.hh, pr, HM_GLASS, GL);
            panel(uc - 0.04, uc + 0.04, r.y, r.y + r.hh, pr + 0.03, HM_TRIM, ST);
            for (double s : {-1.0, 1.0}) {
              out.quad({{P(uc + s * w / 2, r.y, 0.05), P(uc + s * w / 2, r.y, pr), P(uc + s * w / 2, r.y + r.hh, pr), P(uc + s * w / 2, r.y + r.hh, 0.05)}},
                       V3{tx * s, 0, tz * s}, UVN, HM_TRIM, ST);
            }
          } else {
            panel(uc - w / 2, uc + w / 2, r.y, r.y + r.hh, 0.1, hash(uc, r.y) > 0.8 ? Rgb{0.55, 0.6, 0.62} : HM_GLASS, GL);
            panel(uc - 0.04, uc + 0.04, r.y, r.y + r.hh, 0.13, HM_TRIM, ST);
            panel(uc - w / 2, uc + w / 2, r.y + r.hh * 0.5, r.y + r.hh * 0.5 + 0.07, 0.13, HM_TRIM, ST);
            slab(uc - w / 2 - 0.25, uc + w / 2 + 0.25, r.y - 0.25, r.y - 0.1, 0.05, 0.28, HM_TRIM, ST);
          }
        }
        for (double s : {-0.55, 0.55}) panel(uc + s - 0.3, uc + s + 0.3, YT + 0.5, YT + 1.6, 0.08, HM_GLASS, GL);
        slab(uc - 1.35, uc - 1.15, YT + 0.1, YC - 0.4, 0, 0.18, HM_TRIM, ST);
        panel(uc - 0.9, uc + 0.9, YC - 0.95, YC - 0.45, 0.08, HM_GROOVE, ST);
      }
    } else {
      const double cols = jsMax(1, jsRound(l / 6));
      for (int c = 0; c < cols; c++) {
        const double uc = l * (c + 0.5) / cols;
        if (!rear && ei % 2 == 1) continue;
        for (int f = 0; f < 8; f++) {
          if (hash(uc + ei, f) > 0.75 && !rear) continue;
          const double y = 6.5 + f * 3.3;
          panel(uc - 0.4, uc + 0.4, y, y + 1.3, 0.05, rear ? Rgb{0.65, 0.68, 0.7} : HM_GLASS, GL);
        }
      }
    }
    if (mason) {
      const double u0 = l - 6.2, u1 = l - 2.0, pr = 0.5, d = 1.1;
      std::vector<double> flo = {YS + 0.55 + 0.1 - 0.3};
      for (int f = 1; f < 5; f++) flo.push_back(YS + 0.55 + f * FS - 0.2);
      std::vector<double> lev = {8.7};
      for (double v : flo) lev.push_back(v);
      lev.push_back(YT + 0.3);
      for (size_t i = 0; i < lev.size(); i++) {
        const double y = lev[i];
        slab(u0, u1, y - 0.05, y + 0.05, pr, pr + d, HM_IRON, MT);
        out.quad({{P(u0, y + 0.05, pr + d), P(u1, y + 0.05, pr + d), P(u1, y + 1.0, pr + d), P(u0, y + 1.0, pr + d)}}, V3{nx, 0, nz}, UVN, HM_IRON, MT);
        slab(u0, u1, y + 0.95, y + 1.0, pr + d - 0.04, pr + d, HM_IRON, MT);
        for (double s : {u0, u1}) out.quad({{P(s, y + 0.05, pr), P(s, y + 0.05, pr + d), P(s, y + 1.0, pr + d), P(s, y + 1.0, pr)}},
                                           V3{tx * (s == u0 ? -1 : 1), 0, tz * (s == u0 ? -1 : 1)}, UVN, HM_IRON, MT);
        if (i + 1 < lev.size()) {
          const bool up = i % 2 == 0;
          const double sa = up ? u0 + 0.2 : u1 - 0.2, sb = up ? u1 - 0.2 : u0 + 0.2;
          const double y1 = lev[i + 1], w = 0.5;
          out.quad({{P(sa, y + 0.05, pr + 0.05), P(sb, y1 + 0.05, pr + 0.05), P(sb, y1 + 0.05, pr + 0.05 + w), P(sa, y + 0.05, pr + 0.05 + w)}}, V3{0, 1, 0}, UVN, HM_IRON, MT);
          out.quad({{P(sa, y + 0.05, pr + w + 0.05), P(sb, y1 + 0.05, pr + w + 0.05), P(sb, y1 + 0.9, pr + w + 0.05), P(sa, y + 0.9, pr + w + 0.05)}}, V3{nx, 0, nz}, UVN, HM_IRON, MT);
        }
      }
      slab(u0 + 0.2, u0 + 0.5, 4.0, lev[0], pr + 0.2, pr + 0.3, HM_IRON, MT);
    }
  }
  Ring top;
  for (int k = 0; k < n; k++) top.push_back({ring[k].x - vo[k].x * 1.4, ring[k].z - vo[k].z * 1.4});
  capPolygonWithHoles(out, {top}, YTOP, HM_CORN2, ST);
  {
    double cx = 0, cz = 0;
    for (const P2& p : ring) cx = cx + p.x;
    for (const P2& p : ring) cz = cz + p.z;
    cx = cx / n; cz = cz / n;
    box(out, cx - 4, YTOP + 1.3, cz + 3.5, 2.2, 1.3, 1.8, HM_WALL, ST);
    box(out, cx - 4, YTOP + 2.65, cz + 3.5, 2.4, 0.08, 2.0, HM_CORN, ST);
  }
}

// notable.ts:4686
inline const Rgb AC_BRICK{0.36, 0.17, 0.14}, AC_BRICK_DK{0.3, 0.14, 0.115}, AC_CREAM{0.66, 0.6, 0.5}, AC_GLASS{0.3, 0.38, 0.44}, AC_DARK{0.1, 0.1, 0.11}, AC_FRAME{0.78, 0.79, 0.78}, AC_STEEL{0.79, 0.8, 0.82}, AC_WHITE{0.95, 0.95, 0.94}, AC_ROOF{0.4, 0.4, 0.4};

// notable.ts:4702
inline void archCrownOffice_King_149167950(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), MT = surfaceTag("metal"), CN = surfaceTag("concrete"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  using sf_notable_f_ts::emOpening;
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double TOP = 32, Y_CORN = 28.4, SET = 2.6, PAR = 29.5;
  const std::vector<Edge2> info = edgesOf(ring);
  std::vector<Edge2> fronts;
  for (const Edge2& e : info) if (e.l > 12 && e.nz < -0.85) fronts.push_back(e);
  Edge2 front = info[0];
  if (!fronts.empty()) { front = fronts[0]; for (size_t i = 1; i < fronts.size(); i++) if (fronts[i].l > front.l) front = fronts[i]; }
  else { for (size_t i = 1; i < info.size(); i++) if (info[i].nz < front.nz) front = info[i]; }
  Ring ring2;
  for (int i = 0; i < n; i++) {
    const bool onFront = i == front.i || i == (front.i + 1) % n;
    ring2.push_back(onFront ? P2{ring[i].x - front.nx * SET, ring[i].z - front.nz * SET} : ring[i]);
  }
  const std::vector<Edge2> info2 = edgesOf(ring2);
  auto qd = [&](const std::array<V3, 4>& pts, const V3& nrm, const Rgb& c, double tag) { qdTo(out, pts, nrm, c, tag); };
  auto beam = [&](const V3& p, const V3& q, double r, const Rgb& c) {
    V3 d{q[0] - p[0], q[1] - p[1], q[2] - p[2]};
    const double dl = jsOr1(jsHypot({d[0], d[1], d[2]}));
    d[0] /= dl; d[1] /= dl; d[2] /= dl;
    V3 s{d[2], 0, -d[0]};
    double sl = jsHypot2(s[0], s[2]);
    if (sl < 1e-3) { s = {1, 0, 0}; sl = 1; }
    s = {s[0] / sl, 0, s[2] / sl};
    const V3 u{s[1] * d[2] - s[2] * d[1], s[2] * d[0] - s[0] * d[2], s[0] * d[1] - s[1] * d[0]};
    auto c4 = [&](const V3& a, double sa, double ua) -> V3 { return {a[0] + s[0] * sa * r + u[0] * ua * r, a[1] + s[1] * sa * r + u[1] * ua * r, a[2] + s[2] * sa * r + u[2] * ua * r}; };
    struct Face { double a, b; V3 nrm; };
    const Face faces[4] = {{1, 0, s}, {-1, 0, V3{-s[0], -s[1], -s[2]}}, {0, 1, u}, {0, -1, V3{-u[0], -u[1], -u[2]}}};
    for (const Face& f : faces) {
      const double a = f.a, b = f.b;
      const double t1[2] = {a != 0 ? a : -1, a != 0 ? -1 : b}, t2[2] = {a != 0 ? a : 1, a != 0 ? 1 : b};
      qd({{c4(p, t1[0], t1[1]), c4(q, t1[0], t1[1]), c4(q, t2[0], t2[1]), c4(p, t2[0], t2[1])}}, f.nrm, c, MT);
    }
  };
  auto doEdge = [&](const Edge2& e, double y0, double y1, bool upper) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) return;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    const double h = std::atan2(nx, nz);
    const bool isFront = (!upper && e.i == front.i) || (upper && std::fabs(e.nx - front.nx) < 0.02 && std::fabs(e.nz - front.nz) < 0.02 && e.l > 12);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
      qd({{P(u0, ya, pr), P(u1, ya, pr), P(u1, yb, pr), P(u0, yb, pr)}}, V3{nx, 0, nz}, c, tag);
    };
    auto slab = [&](double u0, double u1, double ya, double yb, double pr0, double pr1, const Rgb& c) {
      boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * (pr0 + pr1) / 2, (ya + yb) / 2, a.z + tz * (u0 + u1) / 2 + nz * (pr0 + pr1) / 2,
               (u1 - u0) / 2, (yb - ya) / 2, (pr1 - pr0) / 2, h, c, CN);
    };
    auto arched = [&](double u, double ya, double yb, double hw, double rise, double pr, const Rgb& c, double tag) {
      emOpening(out, a.x + tx * u, a.z + tz * u, tx, tz, nx, nz, ya, yb, hw, rise, c, tag, pr, 4);
    };
    const double kb = jsMax(1, jsRound(l / 4.6));
    const double w = l / kb;
    const double hw = jsMin(1.7, w * 0.37);
    const Rgb& wall = isFront ? AC_BRICK : (l > 12 ? AC_BRICK : AC_BRICK_DK);
    if (!upper) {
      panel(0, l, -3, y1, 0, wall, BK);
      panel(0, l, 0.5, 4.6, 0.04, AC_DARK, GL);
      for (int j = 0; j <= kb; j++) {
        const double u = w * j;
        slab(jsMax(0, u - 0.55), jsMin(l, u + 0.55), 0.5, 4.6, 0, 0.2, AC_BRICK);
      }
      slab(-0.05, l + 0.05, 4.6, 5.0, 0, 0.45, AC_DARK);
      if (isFront) {
        for (int j = 0; j < kb; j++) {
          const double uc = w * (j + 0.5);
          panel(uc - hw, uc + hw, 0.8, 3.6, 0.08, Rgb{0.2, 0.2, 0.22}, GL);
        }
      }
      for (int j = 0; j < kb; j++) {
        const double uc = w * (j + 0.5);
        arched(uc, 5.9, 7.8, hw, 0.45, 0.07, AC_DARK, GL);
        if (isFront) panel(uc - 0.05, uc + 0.05, 5.9, 8.25, 0.1, Rgb{0.25, 0.25, 0.27}, GL);
        panel(uc - hw, uc + hw, 9.0, 11.0, 0.07, AC_DARK, GL);
        if (isFront) panel(uc - 0.05, uc + 0.05, 9.0, 11.0, 0.1, Rgb{0.25, 0.25, 0.27}, GL);
        if (isFront) panel(uc - hw - 0.1, uc + hw + 0.1, 5.65, 5.85, 0.14, AC_BRICK, BK);
        if (isFront) panel(uc - hw - 0.1, uc + hw + 0.1, 8.75, 8.95, 0.14, AC_BRICK, BK);
      }
      slab(-0.1, l + 0.1, 11.5, 12.1, 0, 0.4, AC_CREAM);
      for (int j = 0; j < kb; j++) {
        const double uc = w * (j + 0.5);
        for (int r = 0; r < 5; r++) {
          const double ya = 12.9 + 3.2 * r, yb = ya + 1.95;
          if (r == 4) {
            arched(uc, ya - 0.1, yb, hw + 0.1, 0.5, 0.06, AC_FRAME, ST);
            arched(uc, ya, yb, hw, 0.42, 0.1, AC_GLASS, GL);
          } else {
            if (isFront) panel(uc - hw - 0.1, uc + hw + 0.1, ya - 0.1, yb + 0.1, 0.06, AC_FRAME, ST);
            panel(uc - hw, uc + hw, ya, yb, isFront ? 0.1 : 0.07, AC_GLASS, GL);
          }
          if (isFront) {
            panel(uc - 0.04, uc + 0.04, ya, yb + (r == 4 ? 0.4 : 0), 0.13, AC_FRAME, ST);
            if (r != 4) panel(uc - hw, uc + hw, ya + 1.1, ya + 1.17, 0.13, AC_FRAME, ST);
          }
          if (isFront) panel(uc - hw - 0.15, uc + hw + 0.15, ya - 0.28, ya - 0.1, 0.16, AC_CREAM, ST);
        }
      }
      slab(-0.3, l + 0.3, Y_CORN - 0.5, Y_CORN, 0, 0.55, AC_CREAM);
      if (isFront) slab(-0.3, l + 0.3, Y_CORN, PAR, 0, 0.35, AC_BRICK);
    } else {
      const double yb = TOP;
      if (isFront) {
        panel(0, l, y0, yb, 0, AC_DARK, GL);
        const double k2 = jsMax(2, jsRound(l / 2.3));
        for (int j = 0; j <= k2; j++) {
          const double u = (l * j) / k2;
          panel(jsMax(0, u - 0.07), jsMin(l, u + 0.07), y0, yb, 0.05, AC_FRAME, ST);
        }
        panel(0, l, y0 + 1.4, y0 + 1.5, 0.05, AC_FRAME, ST);
        slab(-0.05, l + 0.05, yb - 0.5, yb, 0, 0.35, AC_BRICK);
        slab(-0.2, l + 0.2, yb, yb + 0.25, 0, 0.5, AC_CREAM);
      } else {
        panel(0, l, y0, yb, 0, wall, BK);
        for (int j = 0; j < kb; j++) {
          const double uc = w * (j + 0.5);
          panel(uc - hw, uc + hw, y0 + 0.6, y0 + 2.5, 0.07, AC_GLASS, GL);
          panel(uc - hw - 0.15, uc + hw + 0.15, y0 + 0.35, y0 + 0.55, 0.12, AC_CREAM, ST);
        }
        slab(-0.3, l + 0.3, yb - 0.5, yb, 0, 0.55, AC_CREAM);
      }
    }
  };
  for (const Edge2& e : info) doEdge(e, 0, Y_CORN, false);
  for (const Edge2& e : info2) doEdge(e, Y_CORN, TOP, true);
  {
    const P2 a = front.a, b = front.b; const double nx = front.nx, nz = front.nz;
    qd({{{a.x, Y_CORN, a.z}, {b.x, Y_CORN, b.z}, {b.x - nx * SET, Y_CORN, b.z - nz * SET}, {a.x - nx * SET, Y_CORN, a.z - nz * SET}}}, V3{0, 1, 0}, AC_ROOF, CN);
  }
  capPolygonWithHoles(out, {ring2}, TOP, AC_ROOF, CN);
  {
    const P2 a = front.a, b = front.b; const double l = front.l, nx = front.nx, nz = front.nz;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    auto Q = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u - nx * SET + nx * pr, y, a.z + tz * u - nz * SET + nz * pr}; };
    const double uc = l / 2, HW = jsMin(9.6, l * 0.28), DEPTH = 0.7;
    const double Y0 = TOP + 0.2, YE = TOP + 0.9, RISE = 2.3;
    auto prof = [&](double x) -> double { return YE + RISE * (1 - (x / HW) * (x / HW)); };
    const int K = 10;
    for (int k = 0; k < K; k++) {
      const double x0 = -HW + (2 * HW * k) / K, x1 = -HW + (2 * HW * (k + 1)) / K;
      qd({{Q(uc + x0, Y0, 0), Q(uc + x1, Y0, 0), Q(uc + x1, prof(x1), 0), Q(uc + x0, prof(x0), 0)}}, V3{nx, 0, nz}, AC_BRICK, BK);
      qd({{Q(uc + x0, prof(x0), 0), Q(uc + x1, prof(x1), 0), Q(uc + x1, prof(x1), DEPTH), Q(uc + x0, prof(x0), DEPTH)}}, V3{0, 1, 0}, AC_CREAM, ST);
      qd({{Q(uc + x0, prof(x0) - 0.35, 0.05), Q(uc + x1, prof(x1) - 0.35, 0.05), Q(uc + x1, prof(x1) - 0.05, 0.05), Q(uc + x0, prof(x0) - 0.05, 0.05)}}, V3{nx, 0, nz}, AC_CREAM, ST);
    }
    for (double sgn : {-1.0, 1.0}) {
      const double x = sgn * HW;
      qd({{Q(uc + x, Y0, 0), Q(uc + x, YE, 0), Q(uc + x, YE, DEPTH), Q(uc + x, Y0, DEPTH)}}, V3{tx * sgn, 0, tz * sgn}, AC_BRICK, BK);
    }
    const double ey = YE + RISE - 1.3, ER = 1.0;
    auto disc = [&](double r, double pr, const Rgb& c) {
      const int N = 14;
      for (int k = 0; k < N; k++) {
        const double t0 = (2 * M_PI * k) / N, t1 = (2 * M_PI * (k + 1)) / N;
        qd({{Q(uc, ey, pr), Q(uc + r * std::cos(t0), ey + r * std::sin(t0), pr), Q(uc + r * std::cos(t1), ey + r * std::sin(t1), pr),
             Q(uc + r * std::cos(t1), ey + r * std::sin(t1), pr)}}, V3{nx, 0, nz}, c, MT);
      }
    };
    disc(ER + 0.2, 0.06, AC_DARK);
    disc(ER - 0.1, 0.1, AC_WHITE);
    const double CW = jsMin(8.2, l * 0.24), CY = PAR + 0.3, CR = 2.0;
    auto arc = [&](double x) -> double { return CY + CR * (1 - (x / CW) * (x / CW)); };
    const int KR = 12;
    const double ribPr[2] = {0.5, SET - 0.3};
    for (double pr : ribPr) {
      for (int k = 0; k < KR; k++) {
        const double x0 = -CW + (2 * CW * k) / KR, x1 = -CW + (2 * CW * (k + 1)) / KR;
        beam(Q(uc + x0, arc(x0), pr), Q(uc + x1, arc(x1), pr), 0.09, AC_STEEL);
      }
    }
    for (int k = 0; k <= KR; k += 2) {
      const double x = -CW + (2 * CW * k) / KR;
      beam(Q(uc + x, arc(x), ribPr[0]), Q(uc + x, arc(x), ribPr[1]), 0.07, AC_STEEL);
      if (k > 0 && k < KR) beam(Q(uc + x, PAR, ribPr[1]), Q(uc + x, arc(x), ribPr[1]), 0.06, AC_STEEL);
    }
    for (double sgn : {-1.0, 1.0}) for (double pr : ribPr) beam(Q(uc + sgn * CW, PAR, pr), Q(uc + sgn * CW, arc(sgn * CW), pr), 0.1, AC_STEEL);
  }
}

// notable.ts:5890
inline const Rgb O2_BRICK{0.42, 0.21, 0.15}, O2_BRICK_DK{0.3, 0.15, 0.11}, O2_STONE{0.58, 0.55, 0.47}, O2_GLASS{0.19, 0.31, 0.29}, O2_SPAN{0.1, 0.17, 0.16}, O2_WIN{0.2, 0.28, 0.32}, O2_CANOPY{0.3, 0.31, 0.33}, O2_FRAME{0.07, 0.09, 0.09};

// a quad on an edge's frame (notable.ts quadE)
inline void quadE(MeshBuilder& m, const P2& a, double tx, double tz, double nx, double nz, double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) {
  m.quad({{{a.x + tx * u0 + nx * pr, ya, a.z + tz * u0 + nz * pr}, {a.x + tx * u1 + nx * pr, ya, a.z + tz * u1 + nz * pr},
           {a.x + tx * u1 + nx * pr, yb, a.z + tz * u1 + nz * pr}, {a.x + tx * u0 + nx * pr, yb, a.z + tz * u0 + nz * pr}}}, V3{nx, 0, nz}, UVN, c, tag);
}
// a box in an edge's frame: u0..u1 along, pr0..pr1 out, y0..y1 (notable.ts boxE)
inline void boxE(MeshBuilder& m, const P2& a, double tx, double tz, double nx, double nz, double u0, double u1, double pr0, double pr1, double y0, double y1, const Rgb& c, double tag) {
  auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
  m.quad({{P(u0, y0, pr1), P(u1, y0, pr1), P(u1, y1, pr1), P(u0, y1, pr1)}}, V3{nx, 0, nz}, UVN, c, tag);
  m.quad({{P(u1, y0, pr0), P(u0, y0, pr0), P(u0, y1, pr0), P(u1, y1, pr0)}}, V3{-nx, 0, -nz}, UVN, c, tag);
  m.quad({{P(u1, y0, pr1), P(u1, y0, pr0), P(u1, y1, pr0), P(u1, y1, pr1)}}, V3{tx, 0, tz}, UVN, c, tag);
  m.quad({{P(u0, y0, pr0), P(u0, y0, pr1), P(u0, y1, pr1), P(u0, y1, pr0)}}, V3{-tx, 0, -tz}, UVN, c, tag);
  m.quad({{P(u0, y1, pr1), P(u1, y1, pr1), P(u1, y1, pr0), P(u0, y1, pr0)}}, V3{0, 1, 0}, UVN, c, tag);
  m.quad({{P(u0, y0, pr0), P(u1, y0, pr0), P(u1, y0, pr1), P(u0, y0, pr1)}}, V3{0, -1, 0}, UVN, c, tag);
}

// notable.ts:5915
inline void office_235_Second(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), MT = surfaceTag("metal"), AS = surfaceTag("ashlar"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  Ring S = ring;
  for (;;) {
    const std::vector<Edge2> e = edgesOf(S);
    int k = -1; double best = 7;
    for (size_t i = 0; i < e.size(); i++) if (e[i].l < best) { best = e[i].l; k = (int)i; }
    if (k < 0 || S.size() <= 4) break;
    S.erase(S.begin() + ((k + 1) % S.size()));
  }
  const std::vector<Edge2> info = edgesOf(S);
  const int nE = (int)info.size();
  std::vector<Edge2> fronts;
  for (const Edge2& e : info) if (e.l > 12 && e.nz < -0.85) fronts.push_back(e);
  Edge2 front = info[0];
  if (!fronts.empty()) { front = fronts[0]; for (size_t i = 1; i < fronts.size(); i++) if (fronts[i].l > front.l) front = fronts[i]; }
  else { for (size_t i = 1; i < info.size(); i++) if (info[i].nz < front.nz) front = info[i]; }
  const double YP = 1.3, Y1 = 5.0, FL = 4.3, YB = Y1 + FL * 4, YT = YB + 4.8, YTW = 30.0;
  const double SET = 1.4;
  const double GND = -2.0;
  struct Seg { double u0, u1; int k; };  // k: 0 brick, 1 tower, 2 loggia
  auto plan = [&](int k, double l) -> std::vector<Seg> {
    auto T = [&](double u0, double w) -> Seg { return {u0, jsMin(l, u0 + w), 1}; };
    auto fill = [&](const std::vector<Seg>& spans) -> std::vector<Seg> {
      std::vector<Seg> o; double u = 0;
      for (const Seg& s : spans) { if (s.u0 > u + 0.01) o.push_back({u, s.u0, 0}); o.push_back(s); u = s.u1; }
      if (u < l - 0.01) o.push_back({u, l, 0});
      return o;
    };
    if (nE != 6) return fill(l > 24 ? std::vector<Seg>{T(l * 0.4, 11)} : std::vector<Seg>{});
    if (k == 0) return fill({{0, 11.2, 2}, T(l - 11.2 > 11.2 ? 11.2 : l * 0.4, 11)});
    if (k == 3) return fill({T(l * 0.26, 11), T(l * 0.66, 12)});
    if (k == 4) return fill({T(l * 0.31, 13)});
    if (k == 5) return fill({T(l * 0.28, 14), T(l - 25.2, 14), {l - 11.2, l, 2}});
    return fill({});
  };
  for (const Edge2& e : info) {
    const P2 a = e.a; const double l = e.l, tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l, nx = e.nx, nz = e.nz;
    if (l < 1) continue;
    const int kOff = (e.i - front.i + nE) % nE;
    auto F = [&](double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) { quadE(out, a, tx, tz, nx, nz, u0, u1, ya, yb, pr, c, tag); };
    auto B = [&](double u0, double u1, double pr0, double pr1, double y0, double y1, const Rgb& c, double tag) { boxE(out, a, tx, tz, nx, nz, u0, u1, pr0, pr1, y0, y1, c, tag); };
    for (const Seg& sg : plan(kOff, l)) {
      const double u0 = sg.u0, u1 = sg.u1;
      if (u1 - u0 < 0.3) continue;
      if (sg.k == 1) {
        const double T0 = u0 + 0.0, T1 = u1, PR = 0.7;
        B(T0, T1, -8, PR, GND, YTW, O2_GLASS, GL);
        F(T0, T1, GND, Y1 - 0.2, PR + 0.04, O2_SPAN, GL);
        F(T0, T1, Y1 - 0.2, Y1 + 0.5, PR + 0.06, O2_STONE, AS);
        for (int f = 0; f < 6; f++) {
          const double y = Y1 + FL * f;
          F(T0, T1, y + 0.5, y + 1.5, PR + 0.04, O2_SPAN, GL);
          F(T0, T1, y + 3.3, y + 4.3, PR + 0.04, O2_SPAN, GL);
        }
        const double nm = jsMax(2, jsRound((T1 - T0) / 1.9));
        for (int j = 0; j <= nm; j++) {
          const double u = T0 + ((T1 - T0) * j) / nm;
          F(jsMax(T0, u - 0.04), jsMin(T1, u + 0.04), Y1 + 0.5, YTW, PR + 0.08, O2_FRAME, MT);
        }
        B(T0 - 1.6, T1 + 1.6, -8, PR + 1.9, YTW, YTW + 0.6, O2_CANOPY, MT);
        continue;
      }
      F(u0, u1, GND, YB, 0, O2_BRICK, BK);
      F(u0, u1, GND, YP, 0.08, O2_STONE, AS);
      F(u0, u1, Y1 - 0.45, Y1 - 0.1, 0.1, O2_STONE, AS);
      F(u0, u1, YB - 0.2, YB + 0.0, 0.16, O2_STONE, AS);
      F(u0, u1, YB - 1.0, YB - 0.2, 0.03, O2_BRICK_DK, BK);
      if (sg.k == 2) {
        const double na = jsMax(2, std::floor((u1 - u0) / 3.4)), aw = (u1 - u0) / na, ow = aw - 1.0, R = ow / 2, ys = 3.1;
        for (int j = 0; j < na; j++) {
          const double uc = u0 + aw * (j + 0.5);
          F(uc - R, uc + R, 0.9, ys, 0.08, O2_SPAN, GL);
          const int K = 6;
          for (int q = 0; q < K; q++) {
            const double t0 = M_PI * q / K, t1 = M_PI * (q + 1) / K;
            const double x0 = uc - R * std::cos(t0), x1 = uc - R * std::cos(t1), y0 = ys + R * std::sin(t0), y1 = ys + R * std::sin(t1);
            auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
            out.quad({{P(x0, ys, 0.08), P(x1, ys, 0.08), P(x1, y1, 0.08), P(x0, y0, 0.08)}}, V3{nx, 0, nz}, UVN, O2_SPAN, GL);
            const double R2 = R + 0.35;
            const double ox0 = uc - R2 * std::cos(t0), ox1 = uc - R2 * std::cos(t1), oy0 = ys + R2 * std::sin(t0), oy1 = ys + R2 * std::sin(t1);
            out.quad({{P(x0, y0, 0.07), P(x1, y1, 0.07), P(ox1, oy1, 0.07), P(ox0, oy0, 0.07)}}, V3{nx, 0, nz}, UVN, O2_STONE, AS);
          }
          F(uc - R - 0.35, uc - R, ys - 0.2, ys, 0.07, O2_STONE, AS);
          F(uc + R, uc + R + 0.35, ys - 0.2, ys, 0.07, O2_STONE, AS);
          F(uc - R, uc + R, 3.9, 4.15, 0.12, O2_FRAME, MT);
        }
      } else {
        const double kb = jsMax(1, jsRound((u1 - u0) / 4.2)), bw = (u1 - u0) / kb;
        for (int j = 0; j < kb; j++) F(u0 + bw * j + 0.6, u0 + bw * (j + 1) - 0.6, YP + 0.3, Y1 - 0.8, 0.06, O2_SPAN, GL);
      }
      const double kw = jsMax(1, jsRound((u1 - u0) / 3.7)), ww = (u1 - u0) / kw;
      for (int j = 0; j < kw; j++) {
        const double uc = u0 + ww * (j + 0.5), h = jsMin(1.25, ww * 0.34);
        for (int r = 0; r < 4; r++) {
          const double ya = Y1 + FL * r + 1.05, yb = ya + 2.3;
          F(uc - h - 0.07, uc + h + 0.07, ya - 0.07, yb + 0.07, 0.04, O2_FRAME, MT);
          F(uc - h, uc + h, ya, yb, 0.07, O2_WIN, GL);
          F(uc - 0.04, uc + 0.04, ya, yb, 0.09, O2_FRAME, MT);
          F(uc - h - 0.1, uc + h + 0.1, ya - 0.2, ya - 0.04, 0.14, O2_STONE, AS);
          F(uc - h - 0.1, uc + h + 0.1, yb + 0.07, yb + 0.3, 0.05, O2_BRICK_DK, BK);
        }
      }
    }
  }
  const Ring ring2 = insetN(S, SET);
  capPolygonWithHoles(out, {S, ring2}, YB, Rgb{0.16, 0.17, 0.18}, BK);
  const std::vector<Edge2> info2 = edgesOf(ring2);
  for (const Edge2& e : info2) {
    const P2 a = e.a; const double l = e.l, tx = (e.b.x - e.a.x) / e.l, tz = (e.b.z - e.a.z) / e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    auto F = [&](double u0, double u1, double ya, double yb, double pr, const Rgb& c, double tag) { quadE(out, a, tx, tz, nx, nz, u0, u1, ya, yb, pr, c, tag); };
    F(0, l, YB, YT, 0, O2_GLASS, GL);
    F(0, l, YB, YB + 0.9, 0.04, O2_SPAN, GL);
    const double k = jsMax(2, jsRound(l / 2.4));
    for (int j = 0; j <= k; j++) {
      const double u = (l * j) / k;
      F(jsMax(0, u - 0.04), jsMin(l, u + 0.04), YB + 0.9, YT, 0.06, O2_FRAME, MT);
    }
    F(0, l, YB + 2.7, YB + 2.8, 0.06, O2_FRAME, MT);
  }
  const Ring ringO = insetN(S, -0.8);
  const std::vector<Edge2> eO = edgesOf(ringO);
  for (int i = 0; i < nE; i++) {
    const P2 a = ringO[i], b = ringO[(i + 1) % nE]; const double nx = eO[i].nx, nz = eO[i].nz;
    const P2 c = ring2[i], d = ring2[(i + 1) % nE];
    out.quad({{{a.x, YT, a.z}, {b.x, YT, b.z}, {b.x, YT + 0.5, b.z}, {a.x, YT + 0.5, a.z}}}, V3{nx, 0, nz}, UVN, O2_CANOPY, MT);
    out.quad({{{a.x, YT, a.z}, {b.x, YT, b.z}, {d.x, YT, d.z}, {c.x, YT, c.z}}}, V3{0, -1, 0}, UVN, O2_CANOPY, MT);
  }
  capPolygonWithHoles(out, {ringO}, YT + 0.5, O2_CANOPY, MT);
}

// notable.ts:6107
inline const Rgb PM_ST{1.0, 0.98, 0.93}, PM_WALL{0.92, 0.9, 0.85}, PM_DK{0.7, 0.69, 0.65}, PM_INLAY{0.6, 0.6, 0.57}, PM_WIN{0.3, 0.44, 0.54}, PM_WIN2{0.42, 0.58, 0.66}, PM_FRAME{0.12, 0.15, 0.18}, PM_BLUE{0.36, 0.56, 0.76}, PM_BLUE2{0.6, 0.78, 0.9}, PM_BLUE_MUL{0.2, 0.3, 0.42}, PM_EDGE{0.82, 0.81, 0.78}, PM_ROOF{0.32, 0.33, 0.34}, PM_TOWER{0.27, 0.4, 0.5}, PM_TOWER_PIER{0.27, 0.29, 0.31}, PM_DOOR{0.4, 0.44, 0.47};
inline const Ring& PM_RING() {
  static const Ring r = {{35.7, -27.7}, {44.7, -16.2}, {51.0, -8.7}, {50.1, -7.0}, {28.8, 33.1}, {21.1, 28.8}, {-3.3, 15.5}, {-11.7, 11.4},
                         {-51.0, -6.7}, {-37.7, -32.2}, {-4.0, -31.6}, {31.3, -29.4}, {33.3, -29.0}, {34.5, -28.5}};
  return r;
}

// notable.ts:6150
inline void planningBuilding_1650_Mission(MeshBuilder& out, const Fit& fit) {
  const double AS = surfaceTag("ashlar"), GR = surfaceTag("granite"), MT = surfaceTag("metal"), GL = surfaceTag("glass");
  Ring R = (fit.ring && fit.ring->size() >= 4) ? *fit.ring : PM_RING();
  if (R.size() > 3 && jsHypot2(R[0].x - R.back().x, R[0].z - R.back().z) < 0.3) R.pop_back();
  {
    double area = 0;
    for (size_t i = 0; i < R.size(); i++) { const P2 a = R[i], b = R[(i + 1) % R.size()]; area += a.x * b.z - b.x * a.z; }
    if (area < 0) std::reverse(R.begin(), R.end());
  }
  auto len = [](const P2& a, const P2& b) -> double { return jsHypot2(b.x - a.x, b.z - a.z); };
  for (int k = 0; k < 40 && R.size() > 4; k++) {
    int j = -1;
    for (size_t i = 0; i < R.size(); i++) if (len(R[i], R[(i + 1) % R.size()]) < 0.8) { j = (int)i; break; }
    if (j < 0) break;
    R.erase(R.begin() + ((j + 1) % R.size()));
  }
  const int n0 = (int)R.size();
  std::vector<double> el;
  for (int i = 0; i < n0; i++) el.push_back(len(R[i], R[(i + 1) % n0]));
  int fe = 0;
  for (int i = 0; i < n0; i++) {
    const P2 b = R[(i + 1) % n0]; const double L = el[i];
    const double nz = -(b.x - R[i].x) / L;
    const double fz = -(R[fe + 1 == n0 ? 0 : fe + 1].x - R[fe].x) / el[fe];
    if (nz < -0.85 && (fz >= -0.85 || L > el[fe])) fe = i;
  }
  { Ring r2(R.begin() + fe, R.end()); r2.insert(r2.end(), R.begin(), R.begin() + fe); R = r2; }
  std::vector<double> el2;
  for (size_t i = 0; i < R.size(); i++) el2.push_back(len(R[i], R[(i + 1) % R.size()]));
  const int n1 = (int)R.size();
  struct DP { double x, z; int arc; };
  std::vector<DP> D;
  int arcId = 0;
  int i = 0;
  while (i < n1) {
    int j = i;
    while (j < n1 && el2[j % n1] < 4.0 && j - i < 6) j++;
    if (j > i && i > 0) {
      const P2 a = R[(i + n1 - 1) % n1], va = R[i], vb = R[j % n1], b = R[(j + 1) % n1];
      const P2 u1{(va.x - a.x) / len(a, va), (va.z - a.z) / len(a, va)};
      const P2 u2{(b.x - vb.x) / len(vb, b), (b.z - vb.z) / len(vb, b)};
      const double den = u1.x * u2.z - u1.z * u2.x;
      const double turn = std::atan2(den, u1.x * u2.x + u1.z * u2.z);
      if (turn > 0.2) {
        const double t = ((vb.x - va.x) * u2.z - (vb.z - va.z) * u2.x) / den;
        const P2 C{va.x + u1.x * t, va.z + u1.z * t};
        const bool adjFront = (i - 1 + n1) % n1 == 0 || ((i - 1 + n1) % n1) == 0;
        double r = adjFront ? 15 : 4.5;
        const double dmax = 0.45 * jsMin(len(a, C), len(C, b));
        r = jsMin(r, dmax / std::tan(turn / 2));
        const double d = r * std::tan(turn / 2);
        const P2 T1{C.x - u1.x * d, C.z - u1.z * d};
        const P2 cen{T1.x - u1.z * r, T1.z + u1.x * r};
        const double a1 = std::atan2(T1.z - cen.z, T1.x - cen.x);
        const double ns = jsMax(3, std::ceil((turn * r) / 1.2));
        for (int s = 0; s <= ns; s++) D.push_back({cen.x + std::cos(a1 + (turn * s) / ns) * r, cen.z + std::sin(a1 + (turn * s) / ns) * r, arcId});
        arcId++;
        i = j + 1;
        continue;
      }
    }
    D.push_back({R[i].x, R[i].z, -1});
    i++;
  }
  const int N = (int)D.size();
  struct Seg { DP a, b; double L, tx, tz, nx, nz, s0; };
  std::vector<Seg> S;
  double tot = 0;
  for (int k = 0; k < N; k++) {
    const DP a = D[k], b = D[(k + 1) % N]; double L = jsHypot2(b.x - a.x, b.z - a.z); if (L == 0 || std::isnan(L)) L = 1e-6;
    S.push_back({a, b, L, (b.x - a.x) / L, (b.z - a.z) / L, (b.z - a.z) / L, -(b.x - a.x) / L, tot});
    tot += L;
  }
  std::vector<P2> vo;
  for (int k = 0; k < N; k++) {
    const Seg& e0 = S[(k + N - 1) % N]; const Seg& e1 = S[k];
    const double kk = 1 + e0.nx * e1.nx + e0.nz * e1.nz;
    vo.push_back({(e0.nx + e1.nx) / kk, (e0.nz + e1.nz) / kk});
  }
  auto segAt = [&](double s) -> int { int k = 0; while (k < N - 1 && S[k + 1].s0 <= s + 1e-9) k++; return k; };
  auto P = [&](int k, double t, double y, double off) -> V3 {
    const Seg& sg = S[k]; const P2 v0 = vo[k], v1 = vo[(k + 1) % N];
    return {sg.a.x + (sg.b.x - sg.a.x) * t + (v0.x + (v1.x - v0.x) * t) * off, y, sg.a.z + (sg.b.z - sg.a.z) * t + (v0.z + (v1.z - v0.z) * t) * off};
  };
  auto each = [&](double s0, double s1, const std::function<void(int, double, double)>& f) {
    if (s1 - s0 < 0.01) return;
    for (int k = segAt(s0); k < N && S[k].s0 < s1 - 1e-9; k++) {
      const double ta = jsMax(0, (s0 - S[k].s0) / S[k].L), tb = jsMin(1, (s1 - S[k].s0) / S[k].L);
      if (tb - ta > 1e-6) f(k, ta, tb);
    }
  };
  auto strip = [&](double s0, double s1, double y0, double y1, double off, const Rgb& col, double tag) {
    each(s0, s1, [&](int k, double ta, double tb) { out.quad({{P(k, ta, y0, off), P(k, tb, y0, off), P(k, tb, y1, off), P(k, ta, y1, off)}}, V3{S[k].nx, 0, S[k].nz}, UVN, col, tag); });
  };
  auto slab = [&](double s0, double s1, double y0, double y1, double off, const Rgb& col, double tag, bool under) {
    strip(s0, s1, y0, y1, off, col, tag);
    each(s0, s1, [&](int k, double ta, double tb) {
      out.quad({{P(k, ta, y1, 0), P(k, tb, y1, 0), P(k, tb, y1, off), P(k, ta, y1, off)}}, V3{0, 1, 0}, UVN, col, tag);
      if (under) out.quad({{P(k, ta, y0, off), P(k, tb, y0, off), P(k, tb, y0, 0), P(k, ta, y0, 0)}}, V3{0, -1, 0}, UVN, col, tag);
    });
  };
  auto cap = [&](double s, double y0, double y1, double o0, double o1, double dir, const Rgb& col, double tag) {
    const int k = segAt(jsMin(s, tot - 1e-6)); const double t = jsMin(1, jsMax(0, (s - S[k].s0) / S[k].L));
    out.quad({{P(k, t, y0, o0), P(k, t, y0, o1), P(k, t, y1, o1), P(k, t, y1, o0)}}, V3{S[k].tx * dir, 0, S[k].tz * dir}, UVN, col, tag);
  };
  const double Y0 = -1.2, YG = 4.4, FL = 4.0, YT = YG + FL * 3, YR = 21.6, YE = 22.0, YTW = 26.0;
  struct Arc { double s0, s1; };
  std::vector<Arc> arcs;
  for (int k = 0; k < N; k++) {
    const DP& d = D[k];
    if (d.arc < 0) continue;
    if ((int)arcs.size() <= d.arc) arcs.resize(d.arc + 1, Arc{S[k].s0, S[k].s0});
    arcs[d.arc].s1 = S[k].s0;
  }
  const Arc fa = arcs.size() > 0 ? arcs[0] : Arc{tot * 0.2, tot * 0.24};
  const Arc ga = arcs.size() > 1 ? arcs[1] : Arc{fa.s1 + 22, fa.s1 + 26};
  const double sBlue0 = jsMax(S[0].L * 0.15, fa.s0 - 40);
  const double sBlue1 = jsMin(fa.s1 + 9, ga.s0 - 3);
  const double sT0 = ga.s1, sT1 = jsMin(sT0 + 17, tot - 3);
  std::vector<double> cuts = {0, tot, sT0, sT1, sBlue0, sBlue1};
  for (int k = 0; k < N; k++) {
    const DP& d = D[k]; const Seg& e0 = S[(k + N - 1) % N]; const Seg& e1 = S[k];
    const bool sharp = d.arc < 0 && e0.tx * e1.tx + e0.tz * e1.tz < 0.94;
    const bool edge = (d.arc >= 0 && (D[(k + N - 1) % N].arc != d.arc || D[(k + 1) % N].arc != d.arc));
    if (sharp || edge) cuts.push_back(S[k].s0);
  }
  std::stable_sort(cuts.begin(), cuts.end(), [](double a, double b) { return a - b < 0; });
  std::vector<std::array<double, 2>> runs;
  for (size_t q = 0; q + 1 < cuts.size(); q++) if (cuts[q + 1] - cuts[q] > 1.0) runs.push_back({cuts[q], cuts[q + 1]});
  if (!runs.empty()) runs.back()[1] = tot;
  auto hash = [](double a, double b) -> double { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); };
  const double PIER = 1.4;
  for (const auto& run : runs) {
    const double r0 = run[0], r1 = run[1];
    const double mid = (r0 + r1) / 2, rl = r1 - r0;
    bool isArc = mid > fa.s0 && mid < fa.s1;
    if (!isArc) for (const Arc& a : arcs) if (mid > a.s0 && mid < a.s1) isArc = true;
    const bool tower = mid > sT0 && mid < sT1;
    const bool blue = !tower && mid > sBlue0 && mid < sBlue1;
    strip(r0, r1, Y0, YE, 0, PM_WALL, AS);
    strip(r0, r1, Y0, 3.0, 0.04, PM_DK, GR);
    slab(r0, r1, Y0, 0.4, 0.14, PM_DK, GR, false);
    for (double u = r0 + 1.1; u < r1 - 0.3; u += 1.9) strip(u - 0.03, u + 0.03, 0.4, 3.0, 0.07, PM_INLAY, GR);
    slab(r0, r1, 3.0, YG, 0.18, PM_ST, AS, true);
    slab(r0, r1, 3.55, 3.85, 0.22, PM_INLAY, GR, false);
    const double pitch = isArc ? 6.2 : 8.6;
    const double nb = jsMax(1, jsRound((rl - PIER + 1.0) / pitch));
    const double bw = (rl - PIER - (nb - 1) * PIER) / nb;
    for (int f = 0; f < 3; f++) {
      const double y0 = YG + FL * f, h = FL;
      slab(r0, r1, y0, y0 + 1.5, 0.22, PM_ST, AS, true);
      slab(r0, r1, y0 + 0.55, y0 + 0.95, 0.27, PM_INLAY, GR, false);
      slab(r0, r1, y0 + 1.15, y0 + 1.22, 0.3, PM_DK, AS, false);
      slab(r0, r1, y0 + h - 0.7, y0 + h, 0.2, PM_ST, AS, true);
      for (int b = 0; b < nb; b++) {
        const double u0 = r0 + PIER / 2 + b * (bw + PIER), u1 = u0 + bw;
        if (rl < 3) continue;
        const double np = jsMax(1, jsRound(bw / 2.4)), pw = bw / np;
        for (int p = 0; p < np; p++) {
          const Rgb& c = hash(u0 + p, y0) > 0.6 ? PM_WIN2 : PM_WIN;
          strip(u0 + pw * p, u0 + pw * (p + 1), y0 + 1.5, y0 + h - 0.7, 0.03, c, GL);
          if (p > 0) strip(u0 + pw * p - 0.05, u0 + pw * p + 0.05, y0 + 1.5, y0 + h - 0.7, 0.07, PM_FRAME, MT);
        }
        strip(u0, u1, y0 + 1.5, y0 + 1.62, 0.08, PM_FRAME, MT);
        if (b < nb - 1) slab(u1, u1 + PIER, y0 + 1.5, y0 + h - 0.7, 0.2, PM_ST, AS, false);
      }
      slab(r0, r0 + PIER / 2, y0 + 1.5, y0 + h - 0.7, 0.2, PM_ST, AS, false);
      slab(r1 - PIER / 2, r1, y0 + 1.5, y0 + h - 0.7, 0.2, PM_ST, AS, false);
    }
    if (blue) {
      slab(r0, r1, YT, YT + 1.1, 0.24, PM_ST, AS, true);
      slab(r0, r1, YT + 0.4, YT + 0.75, 0.28, PM_INLAY, GR, false);
      const double gy0 = YT + 1.1, gy1 = YR;
      const double nm = jsMax(2, jsRound(rl / 1.5)), pw = rl / nm;
      for (int p = 0; p < nm; p++) {
        const Rgb& c = hash(r0 + p, 3) > 0.7 ? PM_BLUE2 : PM_BLUE;
        strip(r0 + pw * p, r0 + pw * (p + 1), gy0, gy1, 0.1, c, GL);
        strip(r0 + pw * p - 0.04, r0 + pw * p + 0.04, gy0, gy1, 0.14, PM_BLUE_MUL, MT);
      }
      for (double y : {gy0 + 1.0, gy0 + 2.5}) strip(r0, r1, y, y + 0.1, 0.15, PM_BLUE_MUL, MT);
      strip(r0, r1, gy1 - 0.35, gy1, 0.16, PM_BLUE_MUL, MT);
    } else if (!tower) {
      const double y0 = YT;
      slab(r0, r1, y0, y0 + 1.9, 0.22, PM_ST, AS, true);
      slab(r0, r1, y0 + 0.8, y0 + 1.15, 0.27, PM_INLAY, GR, false);
      slab(r0, r1, YR - 0.7, YR, 0.2, PM_ST, AS, true);
      const double wy0 = y0 + 1.9, wy1 = wy0 + 2.05;
      slab(r0, r1, wy1, YR - 0.7, 0.2, PM_ST, AS, false);
      for (int b = 0; b < nb; b++) {
        const double u0 = r0 + PIER / 2 + b * (bw + PIER), u1 = u0 + bw;
        const double np = jsMax(1, jsRound(bw / 2.4)), pw = bw / np;
        for (int p = 0; p < np; p++) {
          strip(u0 + pw * p, u0 + pw * (p + 1), wy0, wy1, 0.03, hash(u0 + p, 9) > 0.6 ? PM_WIN2 : PM_WIN, GL);
          if (p > 0) strip(u0 + pw * p - 0.05, u0 + pw * p + 0.05, wy0, wy1, 0.07, PM_FRAME, MT);
        }
        if (b < nb - 1) slab(u1, u1 + PIER, wy0, wy1, 0.2, PM_ST, AS, false);
      }
      slab(r0, r0 + PIER / 2, wy0, wy1, 0.2, PM_ST, AS, false);
      slab(r1 - PIER / 2, r1, wy0, wy1, 0.2, PM_ST, AS, false);
    } else {
      strip(r0, r1, YT, YR, 0.0, PM_WALL, AS);
      const double np = jsMax(2, jsRound(rl / 4.2)), pw = rl / np;
      strip(r0, r1, YG, YTW, 0.6, PM_TOWER, GL);
      for (int p = 0; p <= np; p++) {
        const double u = r0 + pw * p;
        slab(jsMax(r0, u - 0.28), jsMin(r1, u + 0.28), YG, YTW, 0.9, PM_TOWER_PIER, MT, false);
      }
      for (double y = YG; y < YTW - 1; y += 4.4) slab(r0, r1, y + 0.1, y + 1.1, 0.7, PM_TOWER_PIER, MT, false);
      cap(r0, YG, YTW, 0, 0.6, -1, PM_TOWER_PIER, MT);
      cap(r1, YG, YTW, 0, 0.6, 1, PM_TOWER_PIER, MT);
      slab(r0, r1, YTW - 0.1, YTW + 0.4, 1.1, PM_EDGE, AS, true);
      const int k0 = segAt(r0 + 0.01), k1 = segAt(r1 - 0.01);
      auto back = [&](int k, double t, double y) -> V3 { return P(k, t, y, -7); };
      const double ta = (r0 - S[k0].s0) / S[k0].L, tb = (r1 - S[k1].s0) / S[k1].L;
      out.quad({{P(k0, ta, YTW, 0.9), P(k1, tb, YTW, 0.9), back(k1, tb, YTW), back(k0, ta, YTW)}}, V3{0, 1, 0}, UVN, PM_ROOF, AS);
      out.quad({{back(k1, tb, YE), back(k0, ta, YE), back(k0, ta, YTW), back(k1, tb, YTW)}}, V3{-S[k0].nx, 0, -S[k0].nz}, UVN, PM_WALL, AS);
      const struct { int kk; double tt, sg; } ends[2] = {{k0, ta, -1}, {k1, tb, 1}};
      for (const auto& en : ends) {
        out.quad({{P(en.kk, en.tt, YE, 0), P(en.kk, en.tt, YE, -7), P(en.kk, en.tt, YTW, -7), P(en.kk, en.tt, YTW, 0)}}, V3{S[en.kk].tx * en.sg, 0, S[en.kk].tz * en.sg}, UVN, PM_WALL, AS);
      }
    }
    if (!tower) slab(r0, r1, YR, YE, 0.55, PM_EDGE, AS, true);
    else slab(r0, r1, YR, YE, 0.2, PM_EDGE, AS, true);
  }
  auto door = [&](double sc, double w, double h, const Rgb& col) {
    strip(sc - w / 2 - 0.12, sc + w / 2 + 0.12, 0.0, h + 0.15, 0.1, PM_DK, GR);
    strip(sc - w / 2, sc + w / 2, 0.0, h, 0.16, col, MT);
    strip(sc - 0.03, sc + 0.03, 0.0, h, 0.2, PM_FRAME, MT);
  };
  const double sw = fa.s1, lw = ga.s0 - fa.s1;
  if (lw > 14) {
    door(sw + 2.6, 1.3, 2.6, PM_DOOR);
    for (double y = 0.5; y < 3.0; y += 0.28) strip(sw + 4.6, sw + 5.8, y, y + 0.1, 0.18, PM_FRAME, MT);
    door(sw + 9.6, 5.2, 3.6, PM_DOOR);
    if (lw > 22) door(sw + 17, 4.6, 3.6, Rgb{0.22, 0.26, 0.3});
  }
  Ring roof;
  for (const DP& d : D) roof.push_back({d.x, d.z});
  capPolygonWithHoles(out, {roof}, YE, PM_ROOF, AS);
}

// notable.ts: this builder draws into its own `m` and copies only positions, normals, uvs, colors and indices to `out`, so the signText/bladeSign
// calls on `m` never reach out.signs: the signs recorded by the body are dropped.
inline void alhambraTheatre_2330_Polk(MeshBuilder& out, const Fit& fit) {
  const size_t s0 = out.signs.size();
  alhambraTheatre_2330_Polk_body(out, fit);
  out.signs.resize(s0);
}
// notable.ts: this builder draws into its own `m` and copies only positions, normals, uvs, colors and indices to `out`, so the signText/bladeSign
// calls on `m` never reach out.signs: the signs recorded by the body are dropped.
inline void victoriaTheatre_2961_16th(MeshBuilder& out, const Fit& fit) {
  const size_t s0 = out.signs.size();
  victoriaTheatre_2961_16th_body(out, fit);
  out.signs.resize(s0);
}
inline bool has(const std::string& key) {
  return key == "planningBuilding_1650_Mission" || key == "office_235_Second" || key == "archCrownOffice_King_149167950" || key == "hotelMetropolis_2_Turk" || key == "theChateau_2701_VanNess" || key == "swedishAmericanHall_2174_Market" || key == "victoriaTheatre_2961_16th" || key == "olympicClub_524_Post" || key == "pacificExchange_301_Pine" || key == "alhambraTheatre_2330_Polk" || key == "audiffredBuilding_100_Embarcadero" || key == "stripeHQ_510_Townsend" || key == "fourthChurchScientist_300_Funston" || key == "markerHotel_501_Geary";
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "markerHotel_501_Geary") { markerHotel_501_Geary(out, fit); return true; }
  if (key == "fourthChurchScientist_300_Funston") { fourthChurchScientist_300_Funston(out, fit); return true; }
  if (key == "stripeHQ_510_Townsend") { stripeHQ_510_Townsend(out, fit); return true; }
  if (key == "audiffredBuilding_100_Embarcadero") { audiffredBuilding_100_Embarcadero(out, fit); return true; }
  if (key == "alhambraTheatre_2330_Polk") { alhambraTheatre_2330_Polk(out, fit); return true; }
  if (key == "pacificExchange_301_Pine") { pacificExchange_301_Pine(out, fit); return true; }
  if (key == "olympicClub_524_Post") { olympicClub_524_Post(out, fit); return true; }
  if (key == "victoriaTheatre_2961_16th") { victoriaTheatre_2961_16th(out, fit); return true; }
  if (key == "swedishAmericanHall_2174_Market") { swedishAmericanHall_2174_Market(out, fit); return true; }
  if (key == "theChateau_2701_VanNess") { theChateau_2701_VanNess(out, fit); return true; }
  if (key == "hotelMetropolis_2_Turk") { hotelMetropolis_2_Turk(out, fit); return true; }
  if (key == "archCrownOffice_King_149167950") { archCrownOffice_King_149167950(out, fit); return true; }
  if (key == "office_235_Second") { office_235_Second(out, fit); return true; }
  if (key == "planningBuilding_1650_Mission") { planningBuilding_1650_Mission(out, fit); return true; }
  return false;
}

}  // namespace sf_notable_h_ts
}  // namespace geo
