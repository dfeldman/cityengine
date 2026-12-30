// landmarks/sf/districts/notable.ts — pagodaCorner (3 keys), officersQuarters (2), ruinShell (2). Line-by-line; `// notable.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_notable_a_ts {

inline double sgn(double v) { return v > 0 ? 1.0 : v < 0 ? -1.0 : v; }  // Math.sign

struct Pagoda { Rgb wall, trim, tile; double corner; int storeys; };
// notable.ts:8094
inline void pagodaCorner(MeshBuilder& out, const Fit& fit, const Pagoda& o) {
  const double CN = surfaceTag("brick"), GL = surfaceTag("glass"), TL = surfaceTag("tile");
  const Rgb GLASS{0.18, 0.2, 0.22}, RED{0.62, 0.1, 0.09}, GOLD{0.8, 0.62, 0.22};
  const double hx = fit.hx, hz = fit.hz, FL = 3.6, TOP = o.storeys * FL + 0.6;
  box(out, 0, TOP / 2, 0, hx, TOP / 2, hz, o.wall, CN);
  for (int f = 0; f < o.storeys; f++) {
    const double y0 = f * FL + (f == 0 ? 0.3 : 1.0), y1 = f * FL + (f == 0 ? 3.0 : 2.8);
    const Rgb glass = f == 0 ? Rgb{0.12, 0.13, 0.14} : GLASS;
    for (double u = -hx + 1.8; u < hx - 1.2; u += 2.8) box(out, u, (y0 + y1) / 2, -hz - 0.03, 0.85, (y1 - y0) / 2, 0.05, glass, GL);
    for (double u = -hz + 1.8; u < hz - 1.2; u += 2.8) box(out, o.corner * (hx + 0.03), (y0 + y1) / 2, u, 0.05, (y1 - y0) / 2, 0.85, glass, GL);
  }
  box(out, 0, 3.4, -hz - 0.6, hx - 0.5, 0.18, 0.6, RED, 0);
  box(out, o.corner * (hx + 0.6), 3.4, 0, 0.6, 0.18, hz - 0.5, RED, 0);
  auto eave = [&](double y, double out2) {
    const double E4[4][4] = {{0, -hz, hx, 0}, {0, hz, hx, 0}, {-hx, 0, 0, hz}, {hx, 0, 0, hz}};
    for (const auto& q : E4) {
      const double cx = q[0], cz = q[1], lx = q[2], lz = q[3];
      const double nx = sgn(cx), nz = sgn(cz);
      const double L = lx != 0 ? lx : lz;
      box(out, cx + nx * out2 / 2, y, cz + nz * out2 / 2, lx != 0 ? L + out2 : out2 / 2 + 0.05, 0.22, lz != 0 ? L + out2 : out2 / 2 + 0.05, o.tile, TL);
      box(out, cx + nx * out2 * 0.15, y + 0.3, cz + nz * out2 * 0.15, lx != 0 ? L : 0.25, 0.12, lz != 0 ? L : 0.25, o.trim, CN);
    }
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, sx * (hx + out2), y + 0.35, sz * (hz + out2), 0.18, 0.35, 0.18, o.tile, TL);
  };
  eave(2 * FL + 0.2, 1.0);
  eave(TOP, 1.2);
  for (double u = -hx + 3.2; u < hx - 2; u += 5.6) { box(out, u, 3 * FL - 0.4, -hz - 0.08, 0.55, 0.55, 0.06, RED, 0); box(out, u, 3 * FL - 0.4, -hz - 0.12, 0.3, 0.3, 0.05, GOLD, 0); }
  const double tx = o.corner * (hx - 3), tz = -hz + 3;
  box(out, tx, TOP + 2.2, tz, 2.8, 2.2, 2.8, o.wall, CN);
  const double YR[2][2] = {{TOP + 4.6, 4.2}, {TOP + 8.6, 3.2}};
  for (const auto& yr : YR) {
    const double y = yr[0], r = yr[1];
    prism(out, tx, tz, y, y + 0.9, r, 4, o.tile, TL, 0.55);
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, tx + sx * r * 0.72, y + 0.55, tz + sz * r * 0.72, 0.16, 0.3, 0.16, o.tile, TL);
  }
  box(out, tx, TOP + 6.9, tz, 2.0, 1.4, 2.0, o.trim, CN);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, tx + sx * 1.6, TOP + 6.9, tz + sz * 1.6, 0.18, 1.4, 0.18, RED, 0);
  prism(out, tx, tz, TOP + 9.5, TOP + 10.6, 1.4, 4, o.tile, TL, 0.3);
  prism(out, tx, tz, TOP + 10.6, TOP + 11.6, 0.12, 6, GOLD, 0);
}

// notable.ts:8716 grantSacramentoCorner
inline void grantSacramentoCorner(MeshBuilder& out, const Fit& fit) {
  pagodaCorner(out, fit, Pagoda{Rgb{0.86, 0.8, 0.64}, Rgb{0.82, 0.62, 0.22}, Rgb{0.18, 0.44, 0.32}, 1, 3});
  const Rgb RED{0.62, 0.1, 0.08}, GOLD{0.8, 0.62, 0.22};
  const double hx = fit.hx, hz = fit.hz;
  for (double x = -hx + 1; x <= hx - 0.5; x += 2.6) { prism(out, x, -hz - 0.5, 0, 3.6, 0.22, 10, RED, 0); box(out, x, 3.65, -hz - 0.5, 0.3, 0.06, 0.3, GOLD, 0); }
  for (double z = -hz + 1; z <= hz - 0.5; z += 2.6) { prism(out, hx + 0.5, z, 0, 3.6, 0.22, 10, RED, 0); box(out, hx + 0.5, 3.65, z, 0.3, 0.06, 0.3, GOLD, 0); }
}

// notable.ts:8777
inline void officersQuarters(MeshBuilder& out, const Fit& fit, bool big = false) {
  const Rgb WHITE{0.92, 0.92, 0.89}, ROOF{0.38, 0.39, 0.41}, DARK{0.16, 0.18, 0.2}, BRICK{0.42, 0.3, 0.24};
  const double CB = surfaceTag("clapboard"), GL = surfaceTag("glass"), TL = surfaceTag("tile"), BK = surfaceTag("brick");
  const double hx = jsMax(3.5, jsMin(fit.hx, 14)), hz = jsMax(3.5, jsMin(fit.hz, 12));
  const int N = big ? 3 : 2;
  const double FL = 3.3, E = N * FL + 0.4;
  box(out, 0, E / 2, 0, hx, E / 2, hz, WHITE, CB);
  box(out, 0, E - 0.15, 0, hx + 0.25, 0.18, hz + 0.25, WHITE, CB);
  for (int f = 0; f < N; f++) {
    const double y0 = f * FL + 0.9, y1 = y0 + 1.7;
    for (double u = -hx + 1.4; u < hx - 0.8; u += 2.3) for (double sd : {-1.0, 1.0}) box(out, u, (y0 + y1) / 2, sd * (hz + 0.02), 0.45, (y1 - y0) / 2, 0.04, DARK, GL);
    for (double u = -hz + 1.4; u < hz - 0.8; u += 2.3) for (double sd : {-1.0, 1.0}) box(out, sd * (hx + 0.02), (y0 + y1) / 2, u, 0.04, (y1 - y0) / 2, 0.45, DARK, GL);
  }
  const double rise = jsMin(hx, hz) * 0.45;
  {
    const double ex = hx + 0.4, ez = hz + 0.4;
    const bool alongX = ex >= ez;
    const double r = alongX ? ex - ez : ez - ex;
    const V3 A = alongX ? V3{-r, E + rise, 0} : V3{0, E + rise, -r}, B = alongX ? V3{r, E + rise, 0} : V3{0, E + rise, r};
    auto c = [&](double x, double z) { return V3{x, E, z}; };
    if (alongX) {
      out.quad({c(-ex, -ez), c(ex, -ez), B, A}, V3{0, ez, -rise}, UVQ, ROOF, TL);
      out.quad({c(ex, ez), c(-ex, ez), A, B}, V3{0, ez, rise}, UVQ, ROOF, TL);
      out.quad({c(ex, -ez), c(ex, ez), B, B}, V3{rise, ex, 0}, UVQ, ROOF, TL);
      out.quad({c(-ex, ez), c(-ex, -ez), A, A}, V3{-rise, ex, 0}, UVQ, ROOF, TL);
    } else {
      out.quad({c(ex, -ez), c(ex, ez), B, A}, V3{rise, ex, 0}, UVQ, ROOF, TL);
      out.quad({c(-ex, ez), c(-ex, -ez), A, B}, V3{-rise, ex, 0}, UVQ, ROOF, TL);
      out.quad({c(-ex, -ez), c(ex, -ez), A, A}, V3{0, ez, -rise}, UVQ, ROOF, TL);
      out.quad({c(ex, ez), c(-ex, ez), B, B}, V3{0, ez, rise}, UVQ, ROOF, TL);
    }
  }
  box(out, hx + 0.35, (E + rise + 1.5) / 2, 0, 0.45, (E + rise + 1.5) / 2, 0.75, BRICK, BK);
  box(out, -hx * 0.4, E + rise * 0.6 + 0.8, hz * 0.2, 0.35, 0.8, 0.35, BRICK, BK);
  const double pw = big ? hx * 0.8 : hx * 0.55;
  box(out, 0, 3.0, -hz - 1.4, pw, 0.12, 1.5, ROOF, TL);
  box(out, 0, 0.4, -hz - 1.4, pw, 0.4, 1.5, WHITE, CB);
  for (double x : {-pw + 0.2, -pw / 3, pw / 3, pw - 0.2}) box(out, x, 1.7, -hz - 2.7, 0.1, 1.3, 0.1, WHITE, CB);
}

// ec4-podium.ts:41 inset (mitred)
inline Ring ecInset(const Ring& ring, double d) {
  const int n = (int)ring.size();
  auto norm = [](double x, double z) { double L = std::hypot(x, z); if (L == 0) L = 1; return P2{x / L, z / L}; };
  Ring res;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i], a = ring[(i - 1 + n) % n], b = ring[(i + 1) % n];
    const P2 n1 = norm(-(p.z - a.z), p.x - a.x), n2 = norm(-(b.z - p.z), b.x - p.x);
    const double mx = n1.x + n2.x, mz = n1.z + n2.z;
    const double k = d / jsMax(0.35, (mx * n1.x + mz * n1.z));
    res.push_back({p.x + mx * k, p.z + mz * k});
  }
  return res;
}

// notable.ts:9146
inline void ruinShell(MeshBuilder& out, const Fit& fit, int storeys, bool arched) {
  const Rgb STUCCO{0.68, 0.64, 0.58}, SOOT{0.5, 0.47, 0.43};
  const double CN = surfaceTag("concrete");
  Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && std::hypot(ring[0].x - ring.back().x, ring[0].z - ring.back().z) < 0.3) ring.pop_back();
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  ring = ecInset(ring, 0.2);
  const double SH = 3.3, H = storeys * SH + 0.6, T = 0.2;
  auto hash = [](double x) { const double s = jsSin(x * 91.7 + 13.1) * 43758.5; return s - std::floor(s); };
  std::vector<double> lens;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; lens.push_back(std::hypot(b.x - a.x, b.z - a.z)); }
  std::vector<double> sorted;
  for (double L : lens) if (L > 5) sorted.push_back(L);
  std::sort(sorted.begin(), sorted.end());
  const double gableMax = sorted.size() >= 4 ? sorted[1] : -1;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = lens[i];
    if (L < 0.4) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, h = jsAtan2(tz, -tx);
    auto at = [&](double u, double y, double hw, double hh, const Rgb& c = Rgb{0.68, 0.64, 0.58}) {
      boxAlong(out, a.x + tx * u, y, a.z + tz * u, hw, hh, T, h, c, CN);
    };
    const double n = std::floor(L / 2.7);
    if (n < 1) { at(L / 2, H / 2, L / 2 + T, H / 2); continue; }
    const double step = L / n, ww = jsMin(1.25, step * 0.5);
    for (int k = 0; k <= n; k++) {
      const double lo = jsMax(0, k * step - (step - ww) / 2), hi = jsMin(L, k * step + (step - ww) / 2);
      const double top = H - hash((double)i * 31 + k) * ((k == 0 || k == n) ? 0.2 : 1.1);
      at((lo + hi) / 2, top / 2, (hi - lo) / 2 + ((k == 0 || k == n) ? T : 0), top / 2);
    }
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * step;
      for (int s = 0; s < storeys; s++) {
        const double y0 = s * SH, sill = y0 + ((s == 0 && arched) ? 0.05 : 0.95), head = y0 + ((arched && s == 0) ? 2.9 : 2.55), y1 = jsMin(H, y0 + SH);
        if (sill > y0 + 0.01) at(u, (y0 + sill) / 2, ww / 2, (sill - y0) / 2);
        const double top = s == storeys - 1 ? H - hash((double)i * 7 + k) * 0.9 : y1;
        if (top > head) at(u, (head + top) / 2, ww / 2, (top - head) / 2, s == storeys - 1 ? SOOT : STUCCO);
        if (arched && s == 0) for (double sd : {-1.0, 1.0}) at(u + sd * ww * 0.36, head - 0.25, ww * 0.14, 0.25);
      }
    }
    if (L <= gableMax && L > 5) {
      const double steps[3][2] = {{0.42, 0.9}, {0.3, 0.8}, {0.16, 0.6}};
      double y = H;
      for (const auto& fd : steps) { at(L / 2, y + fd[1] / 2, L * fd[0], fd[1] / 2); y += fd[1]; }
      at(L / 2, y + 0.15, 0.45, 0.15);
    }
  }
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"singChong_Grant_California", "singFat_Grant_California", "grantSacramentoCorner", "officersQuarters", "officersQuartersNimitz", "alcatrazWardensHouseRuin", "alcatrazOfficersClubRuin"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "singChong_Grant_California") { pagodaCorner(out, fit, Pagoda{Rgb{0.68, 0.58, 0.42}, Rgb{0.82, 0.76, 0.62}, Rgb{0.22, 0.42, 0.3}, 1, 4}); return true; }  // :8136
  if (key == "singFat_Grant_California") { pagodaCorner(out, fit, Pagoda{Rgb{0.8, 0.75, 0.62}, Rgb{0.25, 0.55, 0.55}, Rgb{0.2, 0.45, 0.42}, 1, 4}); return true; }  // :8138
  if (key == "grantSacramentoCorner") { grantSacramentoCorner(out, fit); return true; }
  if (key == "officersQuarters") { officersQuarters(out, fit); return true; }  // :10086
  if (key == "officersQuartersNimitz") { officersQuarters(out, fit, true); return true; }  // :10087
  if (key == "alcatrazWardensHouseRuin") { ruinShell(out, fit, 3, false); return true; }  // :10029
  if (key == "alcatrazOfficersClubRuin") { ruinShell(out, fit, 1, true); return true; }  // :10030
  return false;
}

}  // namespace sf_notable_a_ts
}  // namespace geo
