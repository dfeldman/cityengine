// landmarks/sf/ferry-building.ts — the Ferry Building. Line-by-line; `// ferry-building.ts:N`.
// The two roof signs (PORT OF / SAN FRANCISCO) go through signage.ts `sign()`, which only pushes a request onto MeshBuilder.signs
// (a textured-quad side channel drawn elsewhere): no geometry here, so the call is a comment; their steel frames below ARE geometry.
// clockFace's hands request (MeshBuilder.clocks) is likewise not modelled (see parts.hpp).
#pragma once
#include "kit.hpp"
#include "parts.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace ferry {
constexpr Rgb STONE{0.88, 0.84, 0.74}, STONE_DARK{0.75, 0.71, 0.61}, ROOF{0.4, 0.42, 0.44}, DARK{0.24, 0.25, 0.27}, CLOCK{0.92, 0.92, 0.88};  // :30-34

// :37 Round-arched openings along a face at z = zf (facing sign s), from x0 to x1, n of them, sill y0 to crown y1.
inline void arcade(MeshBuilder& out, double x0, double x1, double zf, double s, int n, double y0, double y1, double w) {
  const double z = zf + s * 0.05, r = w / 2, spring = y1 - r;
  for (int i = 0; i < n; i++) {
    const double x = x0 + ((x1 - x0) * (i + 0.5)) / n;
    box(out, x, (y0 + spring) / 2, z, r, (spring - y0) / 2, 0.06, DARK, 0);
    for (int k = 0; k < 8; k++) {
      const double a0 = ((double)k / 8) * M_PI, a1 = ((double)(k + 1) / 8) * M_PI;
      const V3 p0{x + jsCos(a0) * r, spring + jsSin(a0) * r, z + s * 0.06};
      const V3 p1{x + jsCos(a1) * r, spring + jsSin(a1) * r, z + s * 0.06};
      const V3 c{x, spring, z + s * 0.06};
      out.quad({{c, p0, p1, p1}}, {0, 0, s}, UVQ, DARK, 0);
    }
    box(out, x, y1 + 0.15, z + s * 0.08, 0.22, 0.3, 0.06, STONE_DARK, 0);
  }
}
}  // namespace ferry

// :60
inline void ferryBuilding(MeshBuilder& out, const Fit& fit) {
  using namespace ferry;
  const double hx = std::min(110.0, std::max(80.0, fit.hx));
  const double hz = std::min(30.0, std::max(18.0, fit.hz));
  const double eaves = 15;
  box(out, 0, eaves / 2, 0, hx, eaves / 2, hz, STONE, 0);
  box(out, 0, eaves + 0.5, 0, hx + 0.4, 0.5, hz + 0.4, STONE_DARK, 0);
  for (double s : {-1.0, 1.0}) box(out, s * (hx - 9), (eaves + 3) / 2, 0, 9, (eaves + 3) / 2, hz + 0.6, STONE, 0);
  for (double s : {-1.0, 1.0}) {
    box(out, s * (hx - 9), eaves + 3.4, 0, 9.3, 0.4, hz + 0.9, STONE_DARK, 0);
    box(out, s * (hx - 9), eaves + 4.6, 0, 8.4, 0.8, hz - 0.2, ROOF, 0);
    for (double f : {-1.0, 1.0}) {
      arcade(out, s > 0 ? hx - 17 : -hx + 1, s > 0 ? hx - 1 : -hx + 17, f * (hz + 0.6), f, 4, 0.3, 6.6, 3.6);
      arcade(out, s > 0 ? hx - 17 : -hx + 1, s > 0 ? hx - 1 : -hx + 17, f * (hz + 0.6), f, 4, 8.2, 14.2, 2.8);
    }
  }
  box(out, 0, eaves + 2, 0, hx - 18, 1.6, hz - 2, ROOF, 0);
  box(out, 0, eaves + 4.2, 0, hx - 22, 1.2, 5, {0.72, 0.76, 0.78}, 0);
  for (double s : {-1.0, 1.0}) {
    arcade(out, -hx + 18, hx - 18, s * hz, s, 22, 0.3, 6.6, 4.2);
    arcade(out, -hx + 18, hx - 18, s * hz, s, 22, 8.2, 13.6, 3.2);
    box(out, 0, 7.4, s * (hz + 0.2), hx, 0.25, 0.2, STONE_DARK, 0);
  }
  const double sz = hz - 6, sy = eaves + 6.6, cap = 3.2;                                   // :87
  const struct { const char* text; double cx, w; } signs[2] = {{"PORT OF", 26, 21}, {"SAN FRANCISCO", -38, 42}};
  for (const auto& sg : signs) {
    const double cx = sg.cx, w = sg.w;
    {  // :79
      SignSpec ss; ss.type = "flat"; ss.text = sg.text; ss.h = cap; ss.w = w; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.13, 0.13, 0.14}; ss.lit = "self"; ss.standoff = 0.15; ss.twoSided = true;
      sign(out, ss, signPoint(cx, sy, sz, 0.0));
    }
    box(out, cx, sy - cap / 2 - 0.5, sz - 0.1, w / 2 + 0.6, 0.12, 0.12, DARK, 0);
    box(out, cx, sy + cap / 2 + 0.4, sz - 0.1, w / 2 + 0.6, 0.08, 0.08, DARK, 0);
    const double n = jsRound(w / 3);
    for (int i = 0; i <= n; i++) {
      const double x = cx - w / 2 - 0.4 + ((w + 0.8) * i) / n;
      box(out, x, (eaves + 3.2 + sy + cap / 2 + 0.4) / 2, sz - 0.1, 0.07, (sy + cap / 2 + 0.4 - eaves - 3.2) / 2, 0.07, DARK, 0);
      if (i < n) box(out, x + (w + 0.8) / n / 2, sy, sz - 0.25, (w + 0.8) / n / 2, 0.05, 0.05, DARK, 0);
    }
  }
  const double pz = -hz - 2.4, pw = 21, ph = 17;                                           // :103
  box(out, 0, ph / 2, (pz + (-hz + 8)) / 2, pw, ph / 2, ((-hz + 8) - pz) / 2, STONE, 0);
  box(out, 0, ph + 0.4, pz + 5, pw + 0.5, 0.4, 5.5, STONE_DARK, 0);
  for (int i = 0; i <= 20; i++) box(out, -pw + (2 * pw * i) / 20, ph + 1.2, pz + 0.1, 0.12, 0.45, 0.12, STONE, 0);
  box(out, 0, ph + 1.75, pz + 0.1, pw, 0.12, 0.18, STONE, 0);
  for (double x : {-11.0, 0.0, 11.0}) {
    box(out, x, 2.6, pz - 0.05, 2.1, 2.6, 0.08, DARK, 0);
    arcade(out, x - 2.5, x + 2.5, pz, -1, 1, 8.2, 14.6, 4.8);
    for (int k = -1; k <= 1; k++) box(out, x + k * 0.8, 11, pz - 0.1, 0.05, 3, 0.05, STONE_DARK, 0);
  }
  arcade(out, -19, -15.4, pz, -1, 1, 0.3, 5.6, 3);
  arcade(out, 15.4, 19, pz, -1, 1, 0.3, 5.6, 3);
  for (double x : {-16.6, -5.5, 5.5, 16.6}) for (double d : {-0.75, 0.75}) prism(out, x + d, pz - 0.45, 6.4, 16.2, 0.38, 8, STONE, 0);
  box(out, 0, 6.6, pz - 0.15, pw, 0.3, 0.3, STONE_DARK, 0);
  const Rgb FLAGS[6] = {{0.75, 0.2, 0.2}, {0.88, 0.86, 0.8}, {0.85, 0.7, 0.25}, {0.75, 0.2, 0.2}, {0.85, 0.7, 0.25}, {0.88, 0.86, 0.8}};  // :118
  const double fx[6] = {-86, -62, -36, 36, 62, 86};
  for (int i = 0; i < 6; i++) {
    prism(out, fx[i], -hz + 1.5, eaves + 1, eaves + 8.5, 0.06, 4, DARK, 0);
    box(out, fx[i] + 0.85, eaves + 7.6, -hz + 1.5, 0.8, 0.5, 0.02, FLAGS[i], 0);
  }
  const double tz = -hz + 2.9;                                                             // :124
  const double w = 5.2;
  box(out, 0, 22, tz, w, 22, w, STONE, 0);
  const double dd[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  for (const auto& q : dd) box(out, q[0] * (w - 0.45), 22, tz + q[1] * (w - 0.45), 0.7, 22, 0.7, STONE_DARK, 0);
  box(out, 0, 18.2, tz, w + 0.25, 0.3, w + 0.25, STONE_DARK, 0);
  const double nn[4][2] = {{0, -1}, {0, 1}, {1, 0}, {-1, 0}};
  for (const auto& q : nn) {
    const double nx = q[0], nz = q[1];
    box(out, nx * (w + 0.1), 34, tz + nz * (w + 0.1), nx != 0 ? 0.12 : 4.1, 4.1, nz != 0 ? 0.12 : 4.1, STONE_DARK, 0);
    ClockOpts co; co.dial = CLOCK; co.rim = DARK; co.out = 0.12;
    clockFace(out, nx * (w + 0.22), 34, tz + nz * (w + 0.22), nx, nz, 3.6, co);
    for (double t : {-2.6, 0.0, 2.6}) {
      const double cx = nx != 0 ? nx * (w + 0.06) : t, cz = tz + (nz != 0 ? nz * (w + 0.06) : t);
      box(out, cx, 40.2, cz, nx != 0 ? 0.06 : 0.8, 1.8, nz != 0 ? 0.06 : 0.8, DARK, 0);
      box(out, cx, 42.2, cz, nx != 0 ? 0.06 : 0.55, 0.25, nz != 0 ? 0.06 : 0.55, DARK, 0);
      box(out, cx, 42.5, cz, nx != 0 ? 0.06 : 0.3, 0.12, nz != 0 ? 0.06 : 0.3, DARK, 0);
    }
  }
  box(out, 0, 44.3, tz, w + 0.8, 0.5, w + 0.8, STONE_DARK, 0);                              // :143
  box(out, 0, 45.4, tz, w + 0.6, 0.6, w + 0.6, STONE, 0);
  auto colonnade = [&](double y0, double y1, double half, int n, double r) {
    box(out, 0, (y0 + y1) / 2, tz, half - 1.2, (y1 - y0) / 2, half - 1.2, {0.5, 0.51, 0.53}, 0);
    for (int i = 0; i < n; i++) {
      const double t = -half + (2 * half * i) / (n - 1);
      const double xz[4][2] = {{t, -half}, {t, half}, {-half, t}, {half, t}};
      for (const auto& p : xz) prism(out, p[0], tz + p[1], y0, y1, r, 6, STONE, 0);
    }
    box(out, 0, y1 + 0.5, tz, half + 0.4, 0.5, half + 0.4, STONE_DARK, 0);
  };
  colonnade(46, 52.6, 4.4, 4, 0.38);
  box(out, 0, 53.8, tz, 3.8, 0.7, 3.8, STONE, 0);
  colonnade(54.5, 59.4, 3.0, 3, 0.3);
  prism(out, 0, tz, 60.4, 64.6, 1.7, 8, STONE, 0);
  prism(out, 0, tz, 64.6, 66.6, 1.9, 8, STONE_DARK, 0, 0.6);
  prism(out, 0, tz, 66.6, 75, 0.08, 4, DARK, 0);
  box(out, 0.9, 74.2, tz, 0.8, 0.5, 0.02, {0.7, 0.2, 0.2}, 0);
}

}  // namespace geo
