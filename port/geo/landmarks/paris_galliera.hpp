// landmarks/paris/palaces/galliera.ts — galliera (Palais Galliera) and gallieraSquare (Square Brignole-Galliera). Line-by-line; `// galliera.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "topiary_cone.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace galliera_ts {

// galliera.ts:30 A curved band: annulus r0..r1 from angle a0 to a1 (radians, 0 = +x, pi/2 = +z), y0..y1, all four sides.
inline void ring(MeshBuilder& out, double cx, double cz, double r0, double r1, double a0, double a1, double y0, double y1, const Rgb& c, double tag = 0, int n = 16) {
  auto P = [&](double r, double a, double y) -> V3 { return {cx + jsCos(a) * r, y, cz + jsSin(a) * r}; };
  for (int i = 0; i < n; i++) {
    const double a = a0 + ((a1 - a0) * i) / n, b = a0 + ((a1 - a0) * (i + 1)) / n, m = (a + b) / 2;
    const V3 no = {jsCos(m), 0, jsSin(m)}, ni = {-no[0], 0, -no[2]};
    out.quad({{P(r1, a, y0), P(r1, b, y0), P(r1, b, y1), P(r1, a, y1)}}, no, UVQ, c, tag);
    out.quad({{P(r0, b, y0), P(r0, a, y0), P(r0, a, y1), P(r0, b, y1)}}, ni, UVQ, shade(c, 0.9), tag);
    out.quad({{P(r0, a, y1), P(r1, a, y1), P(r1, b, y1), P(r0, b, y1)}}, V3{0, 1, 0}, UVQ, c, tag);
    out.quad({{P(r0, b, y0), P(r1, b, y0), P(r1, a, y0), P(r0, a, y0)}}, V3{0, -1, 0}, UVQ, shade(c, 0.7), tag);
  }
}

// galliera.ts:43
inline void column(MeshBuilder& out, double x, double z, double y0, double y1, double r, const palaces::Pal& p) {
  box(out, x, y0 + 0.2, z, r * 1.35, 0.2, r * 1.35, p.trim);  // base
  prism(out, x, z, y0 + 0.4, y1 - 0.5, r, 10, p.stone, 0, r * 0.88);
  prism(out, x, z, y1 - 0.5, y1 - 0.2, r * 0.9, 10, p.trim, 0, r * 1.25);  // capital
  box(out, x, y1 - 0.1, z, r * 1.35, 0.1, r * 1.35, p.trim);  // abacus
}

// galliera.ts:50
inline void vase(MeshBuilder& out, double x, double z, double y, const palaces::Pal& p) {
  box(out, x, y + 0.35, z, 0.4, 0.35, 0.4, p.trim);
  prism(out, x, z, y + 0.7, y + 1.1, 0.18, 8, p.stone, 0, 0.32);
  prism(out, x, z, y + 1.1, y + 1.35, 0.32, 8, p.stone, 0, 0.12);
}

// galliera.ts:158 OSM way 79232732, the square's railed ring, east/north metres from the same origin.
inline const std::vector<std::array<double, 2>> SQUARE = {{8, 27}, {13, 24}, {57, 0}, {62, -63}, {60, -65}, {9, -69}, {2, -70}, {-49, -74}, {-52, -72}, {-57, -9}, {-23, 17}, {-17, 21}, {-12, 25}};

}  // namespace galliera_ts

// galliera.ts:56
inline void galliera(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  (void)fit;
  using galliera_ts::vase;
  const Pal p = palette("#ddd3bd", "#5a6166");
  const Rgb glass = {0.2, 0.24, 0.27};
  const double gt = surfaceTag("glass");
  const double X0 = -14, X1 = 18, Z0 = -32, Z1 = -1;
  const double base = 3.0, cor = 17, cx = (X0 + X1) / 2;

  // galliera.ts:63 the main block
  box(out, cx, base / 2, (Z0 + Z1) / 2, (X1 - X0) / 2 + 0.3, base / 2, (Z1 - Z0) / 2 + 0.3, p.deep);  // rusticated base
  for (double y = 0.75; y < base; y += 0.75) box(out, cx, y, Z0 - 0.3, (X1 - X0) / 2 + 0.32, 0.04, 0.03, shade(p.deep, 0.8));
  box(out, cx, (base + cor) / 2, (Z0 + Z1) / 2, (X1 - X0) / 2, (cor - base) / 2, (Z1 - Z0) / 2, p.stone);
  // galliera.ts:67 entablature all round, the frieze and cornice
  box(out, cx, cor - 2.6, (Z0 + Z1) / 2, (X1 - X0) / 2 + 0.25, 0.35, (Z1 - Z0) / 2 + 0.25, p.trim);
  box(out, cx, cor - 0.4, (Z0 + Z1) / 2, (X1 - X0) / 2 + 0.7, 0.4, (Z1 - Z0) / 2 + 0.7, p.trim);
  box(out, cx, cor - 0.9, (Z0 + Z1) / 2, (X1 - X0) / 2 + 0.45, 0.12, (Z1 - Z0) / 2 + 0.45, shade(p.trim, 0.85));
  // galliera.ts:71 the attic: balustrade round the edge, a low lead roof behind, the hall's glass ridge
  balustrade(out, X0 - 0.3, X1 + 0.3, Z0 - 0.3, Z1 + 0.3, cor, p, SideOpts{std::nullopt, 1.2});
  box(out, cx, cor + 0.3, (Z0 + Z1) / 2, (X1 - X0) / 2 - 1, 0.3, (Z1 - Z0) / 2 - 1, p.lead, surfaceTag("metal"));
  {
    const double hx0 = -8, hx1 = 11, hz0 = -21, hz1 = -9, y = cor + 0.6, top = 21;
    box(out, (hx0 + hx1) / 2, (y + 19) / 2, (hz0 + hz1) / 2, (hx1 - hx0) / 2, (19 - y) / 2, (hz1 - hz0) / 2, p.stone);
    // galliera.ts:76 a gabled glass roof, ridge along x
    out.quad({{{hx0, 19, hz0}, {hx1, 19, hz0}, {hx1, top, (hz0 + hz1) / 2}, {hx0, top, (hz0 + hz1) / 2}}}, V3{0, 0.8, -0.6}, UVQ, glass, gt);
    out.quad({{{hx1, 19, hz1}, {hx0, 19, hz1}, {hx0, top, (hz0 + hz1) / 2}, {hx1, top, (hz0 + hz1) / 2}}}, V3{0, 0.8, 0.6}, UVQ, glass, gt);
    for (const double x : {hx0, hx1}) {
      if (x == hx0) {
        out.quad({{{x, 19, hz1}, {x, 19, hz0}, {x, top, (hz0 + hz1) / 2}, {x, top, (hz0 + hz1) / 2}}}, V3{-1, 0, 0}, UVQ, p.stone, 0);
      } else {
        out.quad({{{x, 19, hz0}, {x, 19, hz1}, {x, top, (hz0 + hz1) / 2}, {x, top, (hz0 + hz1) / 2}}}, V3{1, 0, 0}, UVQ, p.stone, 0);
      }
    }
    for (double x = hx0 + 1.5; x < hx1; x += 1.5) box(out, x, top - 0.9, (hz0 + hz1) / 2, 0.05, 0.05, 5.9, p.lead);
  }

  // galliera.ts:88 the garden front (-z): end bays with paired columns, three glazed arches between single columns
  const double zf = Z0;
  const double endW = 5.2;
  const std::array<double, 2> arches = {X0 + endW, X1 - endW};
  const double aw = (arches[1] - arches[0]) / 3;
  const double colY0 = base, colY1 = cor - 3.0, cr = 0.5;
  slabOn(out, Face::mz, zf, X0 - 0.3, X1 + 0.3, base - 0.3, base, 0.5, p.trim);
  const std::array<double, 6> colsX = {X0 + 0.9, X0 + endW - 0.8, arches[0] + aw, arches[0] + 2 * aw, X1 - endW + 0.8, X1 - 0.9};
  for (const double x : colsX) galliera_ts::column(out, x, zf - 0.55, colY0, colY1, cr, p);
  // galliera.ts:95 engaged columns on the flanks too
  for (const std::array<double, 2> xf : {std::array<double, 2>{X0, -1}, std::array<double, 2>{X1, 1}})
    for (double z = Z0 + 4; z < Z1 - 1; z += 6) galliera_ts::column(out, xf[0] + xf[1] * 0.5, z, colY0, colY1, 0.42, p);
  for (int i = 0; i < 3; i++) {
    const double t = arches[0] + (i + 0.5) * aw;
    archOn(out, Face::mz, zf, t, base + 0.6, aw - 1.2, 10.0, p.trim, 0.12);  // the archivolt
    archOn(out, Face::mz, zf, t, base + 0.6, aw - 2.0, 9.6, glass, 0.18);
    // galliera.ts:100 the glazing bars
    for (const double dt : {-1.1, 0.0, 1.1}) rectOn(out, Face::mz, zf, t + dt - 0.05, t + dt + 0.05, base + 0.6, base + 9.4, p.lead, 0.22);
    for (double y = base + 2; y < base + 9; y += 1.8) rectOn(out, Face::mz, zf, t - (aw - 2) / 2, t + (aw - 2) / 2, y - 0.04, y + 0.04, p.lead, 0.22);
    slabOn(out, Face::mz, zf, t - 0.4, t + 0.4, base + 9.7, base + 10.6, 0.25, p.trim);  // keystone
    // galliera.ts:103 the empty pedestal in front, a statue's place
    box(out, t, base + 0.7, zf - 1.5, 0.55, 0.7, 0.55, p.trim);
  }
  // galliera.ts:106 the end bays: a niche under a medallion
  for (const double t : {X0 + endW / 2, X1 - endW / 2}) {
    archOn(out, Face::mz, zf, t, base + 1, 1.8, 4.5, shade(p.stone, 0.75), 0.05);
    prism(out, t, zf - 0.05, base + 7.6, base + 7.75, 0.9, 12, p.trim);
    out.quad({{{t - 0.7, base + 6.9, zf - 0.08}, {t + 0.7, base + 6.9, zf - 0.08}, {t + 0.7, base + 8.3, zf - 0.08}, {t - 0.7, base + 8.3, zf - 0.08}}}, V3{0, 0, -1}, UVQ, shade(p.stone, 0.8), 0);
  }
  // galliera.ts:112 vases on the balustrade's pedestals over each column
  for (const double x : colsX) vase(out, x, zf - 0.3, cor + 1.2, p);
  // galliera.ts:114 the steps down to the garden, full width
  for (int i = 0; i < 6; i++) box(out, cx, base - 0.5 * i - 0.25, zf - 0.3 - 0.45 * (i + 1), (X1 - X0) / 2 - 1, 0.25, 0.45 * (i + 1) / 2 + 0.1, p.deep);

  // galliera.ts:117 the court side (+z) and the flanks: tall windows
  for (double x = X0 + 3; x < X1 - 2; x += 5) archOn(out, Face::pz, Z1, x, base + 1, 2.4, 8, glass, 0.06);
  struct FP { Face f; double plane; };
  for (const FP& e : {FP{Face::mx, X0}, FP{Face::px, X1}}) for (double z = Z0 + 7; z < Z1 - 2; z += 6) archOn(out, e.f, e.plane, z, base + 1, 2.2, 7.5, glass, 0.06);

  // galliera.ts:121 the colonnades: hemicycle round the court and the straight wings, open galleries ~10 m
  const double ch = 9.2, ent = 10.6;
  const double hcx = 0.5, hcz = 3, hr = 14.5;
  // galliera.ts:124 floor, back wall (outer, toward the street), entablature, roof slab
  galliera_ts::ring(out, hcx, hcz, hr - 4, hr + 0.6, 0, M_PI, 0, 0.5, p.deep, 0, 20);
  galliera_ts::ring(out, hcx, hcz, hr - 0.1, hr + 0.6, 0, M_PI, 0.5, ent, p.stone, 0, 20);
  galliera_ts::ring(out, hcx, hcz, hr - 4.3, hr + 0.8, 0, M_PI, ch, ent, p.trim, 0, 20);
  galliera_ts::ring(out, hcx, hcz, hr - 4.2, hr + 0.7, 0, M_PI, ent, ent + 0.8, p.trim, 0, 20);
  for (int i = 0; i <= 14; i++) {
    const double a = (i / 14.0) * M_PI;
    const double x = hcx + jsCos(a) * (hr - 3.6), z = hcz + jsSin(a) * (hr - 3.6);
    galliera_ts::column(out, x, z, 0.5, ch, 0.38, p);
    const double xo = hcx + jsCos(a) * (hr + 0.1), zo = hcz + jsSin(a) * (hr + 0.1);
    if (i % 2 == 1) prism(out, xo - jsCos(a) * 0.15, zo - jsSin(a) * 0.15, 1.5, 7.5, 0.9, 8, shade(p.stone, 0.7), 0);  // niches
  }
  // galliera.ts:134 balustrade on the hemicycle
  galliera_ts::ring(out, hcx, hcz, hr - 4.1, hr - 3.8, 0, M_PI, ent + 0.8, ent + 1.6, p.trim, 0, 20);
  galliera_ts::ring(out, hcx, hcz, hr + 0.2, hr + 0.5, 0, M_PI, ent + 0.8, ent + 1.6, p.trim, 0, 20);
  // galliera.ts:137 the gate pavilion at the apex, on the street
  {
    const double gx = -2, gz = 25;
    box(out, gx, 6, gz, 6, 6, 4, p.stone);
    box(out, gx, 12.2, gz, 6.4, 0.4, 4.4, p.trim);
    archOn(out, Face::pz, gz + 4, gx, 0, 4, 7.5, shade(p.dark, 2), 0.05);
    archOn(out, Face::mz, gz - 4, gx, 0, 4, 7.5, shade(p.dark, 2), 0.05);
    for (const double s : {-1.0, 1.0}) slabOn(out, Face::pz, gz + 4, gx + s * 3.6 - 0.45, gx + s * 3.6 + 0.45, 0, 11.4, 0.4, p.trim);
    balustrade(out, gx - 6, gx + 6, gz - 4, gz + 4, 12.6, p, SideOpts{std::nullopt, 1.0});
  }
  // galliera.ts:146 the straight wings: x 15..38 and -38..-14, z 0..5, a back wall to the north, columns along the south
  for (const std::array<double, 2> w : {std::array<double, 2>{-38, -14}, std::array<double, 2>{15, 38}}) {
    const double w0 = w[0], w1 = w[1];
    const double wm = (w0 + w1) / 2, hw = (w1 - w0) / 2;
    box(out, wm, 0.25, 2.5, hw, 0.25, 2.5, p.deep);
    box(out, wm, ent / 2, 4.7, hw, ent / 2, 0.35, p.stone);  // the back wall
    for (const double x : {w0, w1}) if (std::fabs(x) > 30) box(out, x + (x < 0 ? 1 : -1), ent / 2, 2.5, 1, ent / 2, 2.5, p.stone);  // end piers
    box(out, wm, (ch + ent) / 2, 2.5, hw + 0.2, (ent - ch) / 2, 2.7, p.trim);
    box(out, wm, ent + 0.15, 2.5, hw, 0.15, 2.5, p.lead);
    balustrade(out, w0, w1, -0.2, 5.2, ent, p, SideOpts{std::vector<Face>{Face::mz}, 0.9});
    for (double x = w0 + 2.5; x < w1 - 1; x += 3) {
      galliera_ts::column(out, x, 0.4, 0.5, ch, 0.36, p);
      archOn(out, Face::mz, 4.35, x, 1.5, 1.2, 4.5, shade(p.stone, 0.72), 0.02);
    }
  }
}

// galliera.ts:161
inline void gallieraSquare(MeshBuilder& out, const Fit& fit) {
  using galliera_ts::SQUARE;
  auto gy = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  const Rgb iron = {0.12, 0.13, 0.13};
  const Rgb gilt = {0.75, 0.6, 0.25};
  const Rgb gravel = {0.8, 0.74, 0.62};
  const Rgb stone = {0.84, 0.81, 0.73};
  const double leaf = surfaceTag("clipped");
  const Rgb green = {0.24, 0.4, 0.18};
  // galliera.ts:169 railings round the ring (not along the palace's own street front, the last edge)
  for (size_t i = 0; i + 1 < SQUARE.size(); i++) {
    const double ax = SQUARE[i][0], az = SQUARE[i][1];
    const double bx = SQUARE[i + 1][0], bz = SQUARE[i + 1][1];
    const double L = jsHypot({bx - ax, bz - az}), ux = (bx - ax) / L, uz = (bz - az) / L;
    const V3 n = {uz, 0, -ux};
    // galliera.ts:173 stone kerb, two rails as thin quads both ways, posts with gilt tips
    auto kerb = [&](double y0, double y1, double d, const Rgb& c) {
      auto P = [&](double s, double y, double o) -> V3 { return {ax + ux * s + n[0] * o, y, az + uz * s + n[2] * o}; };
      out.quad({{P(0, y0, d), P(L, y0, d), P(L, y1, d), P(0, y1, d)}}, n, UVQ, c, 0);
      out.quad({{P(L, y0, -d), P(0, y0, -d), P(0, y1, -d), P(L, y1, -d)}}, V3{-n[0], 0, -n[2]}, UVQ, c, 0);
      out.quad({{P(0, y1, -d), P(L, y1, -d), P(L, y1, d), P(0, y1, d)}}, V3{0, 1, 0}, UVQ, c, 0);
    };
    kerb(0, 0.35, 0.2, stone);
    kerb(0.45, 0.5, 0.03, iron);
    kerb(1.65, 1.7, 0.03, iron);
    for (double s = 0; s < L; s += 0.5) {
      const double x = ax + ux * s, z = az + uz * s;
      prism(out, x, z, 0.35, 1.85, 0.025, 4, iron);
      if (std::fmod(s, 3) < 0.5) prism(out, x, z, 1.85, 2.0, 0.05, 4, gilt, 0, 0);
    }
  }
  // galliera.ts:187 the walks: a gravel oval round the lawns south of the palace, the axis from the steps to the avenue
  auto walk = [&](double cx, double cz, double rx, double rz, double w) {
    const int n = 40;
    for (int i = 0; i < n; i++) {
      const double a = ((double)i / n) * M_PI * 2, b = ((double)(i + 1) / n) * M_PI * 2;
      auto P = [&](double t, double o) -> V3 { const double x = cx + jsCos(t) * (rx + o), z = cz + jsSin(t) * (rz + o); return {x, gy(x, z) + 0.12, z}; };
      out.quad({{P(a, w / 2), P(b, w / 2), P(b, -w / 2), P(a, -w / 2)}}, V3{0, 1, 0}, UVQ, gravel, 0);
    }
  };
  walk(2, -50, 40, 17, 3);
  auto strip = [&](double x0, double x1, double z0, double z1) {
    for (double z = z0; z < z1 - 0.01; z += 4) {
      const double za = z, zb = jsMin(z1, z + 4);
      out.quad({{{x0, gy(x0, za) + 0.12, za}, {x1, gy(x1, za) + 0.12, za}, {x1, gy(x1, zb) + 0.12, zb}, {x0, gy(x0, zb) + 0.12, zb}}}, V3{0, 1, 0}, UVQ, gravel, 0);
    }
  };
  strip(-1, 5, -42, -36);
  strip(-1, 5, -69, -54);
  strip(-14, 18, -38, -34);
  // galliera.ts:204 clipped trees round the walk, and cones by the steps
  for (int i = 0; i < 18; i++) {
    const double a = (i / 18.0) * M_PI * 2 + 0.17;
    const double x = 2 + jsCos(a) * 46, z = -50 + jsSin(a) * 21;
    if (z > -32 || z < -71 || x < -48 || x > 58) continue;
    const double g = gy(x, z);
    prism(out, x, z, g, g + 2.6, 0.18, 6, Rgb{0.35, 0.28, 0.2});
    topiaryBall(out, x, g + 2.5, z, 1.75, green, TopiaryOpts{leaf, (double)i, 0.0, std::nullopt});  // the clipped round head
  }
  for (const double x : {-12.0, -6.0, 10.0, 16.0}) tp::topiaryCone(out, x, gy(x, -38.5), -38.5, 2.4, 0.8, shade(green, 0.85), TopiaryOpts{leaf, x, std::nullopt, std::nullopt});
  // galliera.ts:212 empty pedestals on the lawns (the sculptures are placed by the statues' builder)
  const std::vector<std::array<double, 2>> peds = {{-30, -45}, {34, -45}, {-28, -18}, {38, -18}, {2, -66}};
  for (const std::array<double, 2>& q : peds) {
    const double x = q[0], z = q[1];
    const double g = gy(x, z);
    box(out, x, g + 0.6, z, 0.75, 0.6, 0.75, stone);
    box(out, x, g + 1.25, z, 0.85, 0.05, 0.85, shade(stone, 1.05));
  }
}

}  // namespace geo
