// landmarks/paris/hotel-de-ville.ts — the Hôtel de Ville. Line-by-line; `// hotel-de-ville.ts:N`.
#pragma once
#include "kit.hpp"
#include "parts.hpp"

namespace geo {

inline void hotelDeVille(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#e4d8bf");
  const Rgb trim = shade(stone, 1.06);
  const Rgb slate = hex("#4e555d");
  const Rgb glass = hex("#2c3036");
  const Rgb gold = hex("#c9a646");
  const double hx = fit.hx;
  const double hz = fit.hz;
  const double cornice = 22;
  const double range = 14;
  const double ranges[6][4] = {
    {-hx, hx, -hz, -hz + range}, {-hx, hx, hz - range, hz}, {-hx, -hx + range, -hz, hz}, {hx - range, hx, -hz, hz},
    {-hx + range, hx - range, -range / 2, range / 2}, {-range / 2, range / 2, -hz + range, hz - range},
  };
  block(out, -hx, hx, -hz, hz, 0, 0.6, hex("#b9b2a4"));                                  // :31
  for (const auto& r : ranges) {
    const double x0 = r[0], x1 = r[1], z0 = r[2], z1 = r[3];
    block(out, x0, x1, z0, z1, 0, cornice, stone);
    block(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, cornice - 0.8, cornice, trim);
    roof(out, x0, x1, z0, z1, cornice, 8, range / 2, range / 2, slate);
  }
  const double xs[2][2] = {{-hx + range, -range / 2}, {range / 2, hx - range}};         // :38
  const double zs[2][2] = {{-hz + range, -range / 2}, {range / 2, hz - range}};
  for (const auto& xr : xs) {
    const double x0 = xr[0], x1 = xr[1];
    for (const auto& zr : zs) {
      const double z0 = zr[0], z1 = zr[1];
      for (double y : {2.0, 7.5, 13.5}) {
        windows(out, Face::pz, z0, x0 + 1, x1 - 1, y, 1.3, 3, 4.5, glass);
        windows(out, Face::mz, z1, x0 + 1, x1 - 1, y, 1.3, 3, 4.5, glass);
        windows(out, Face::px, x0, z0 + 1, z1 - 1, y, 1.3, 3, 4.5, glass);
        windows(out, Face::mx, x1, z0 + 1, z1 - 1, y, 1.3, 3, 4.5, glass);
      }
    }
  }

  // :50 A run of bays on one face: windows in four storeys and a pilaster between each pair.
  auto bays = [&](Face face, double plane, double t0, double t1, double top) {
    const double n = std::max(1.0, jsRound((t1 - t0) / 4.5));
    const double step = (t1 - t0) / n;
    const double out1 = face == Face::mz || face == Face::mx ? -1 : 1;
    const bool alongX = face == Face::mz || face == Face::pz;
    for (int i = 0; i < n; i++) {
      const double t = t0 + step * (i + 0.5);
      const double sto[4][2] = {{1.6, 3.6}, {7, 5}, {13.4, 3.8}, {18.4, 2.2}};
      for (const auto& yh : sto) {
        const double y = yh[0], hh = yh[1];
        if (y + hh > top - 0.5) continue;
        pane(out, face, plane, t, y - 0.3, 1.9, hh + 0.5, trim, 0.03);
        pane(out, face, plane, t, y, 1.4, hh, glass);
      }
      const double a = t - step / 2;
      if (alongX) block(out, a - 0.3, a + 0.3, std::min(plane, plane + out1 * 0.3), std::max(plane, plane + out1 * 0.3), 0, top - 1, trim);
      else block(out, std::min(plane, plane + out1 * 0.3), std::max(plane, plane + out1 * 0.3), a - 0.3, a + 0.3, 0, top - 1, trim);
    }
    const double sc[3][3] = {{5.8, 6.3, 0.35}, {top - 1, top, 0.6}, {top, top + 1.1, 0.15}};
    for (const auto& q : sc) {
      const double y0 = q[0], y1 = q[1], d = q[2];
      if (alongX) block(out, t0, t1, std::min(plane, plane + out1 * d), std::max(plane, plane + out1 * d), y0, y1, trim);
      else block(out, std::min(plane, plane + out1 * d), std::max(plane, plane + out1 * d), t0, t1, y0, y1, trim);
    }
  };
  bays(Face::mz, -hz, -hx, hx, cornice);
  bays(Face::pz, hz, -hx, hx, cornice);
  bays(Face::mx, -hx, -hz, hz, cornice);
  bays(Face::px, hx, -hz, hz, cornice);

  // :80 the pavilions
  auto pav = [&](double x0, double x1, double z0, double z1, double top, double roofTop) {
    block(out, x0, x1, z0, z1, 0, top, stone);
    bays(Face::mz, z0, x0, x1, top);
    bays(Face::pz, z1, x0, x1, top);
    bays(Face::mx, x0, z0, z1, top);
    bays(Face::px, x1, z0, z1, top);
    const double inset = std::min(x1 - x0, z1 - z0) * 0.32;
    roof(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, top + 1.1, roofTop - top - 1.1, inset, inset, slate);
    const double a0 = x0 + inset, a1 = x1 - inset, b0 = z0 + inset, b1 = z1 - inset;
    block(out, a0, a1, b0 - 0.08, b0 + 0.08, roofTop, roofTop + 0.7, gold);
    block(out, a0, a1, b1 - 0.08, b1 + 0.08, roofTop, roofTop + 0.7, gold);
    block(out, a0 - 0.08, a0 + 0.08, b0, b1, roofTop, roofTop + 0.7, gold);
    block(out, a1 - 0.08, a1 + 0.08, b0, b1, roofTop, roofTop + 0.7, gold);
    for (double s : {-1.0, 1.0}) block(out, (x0 + x1) / 2 + s * ((x1 - x0) / 2 - inset) - 0.6, (x0 + x1) / 2 + s * ((x1 - x0) / 2 - inset) + 0.6,
      (z0 + z1) / 2 - 1.5, (z0 + z1) / 2 + 1.5, roofTop - 3, roofTop + 2.5, stone);
  };
  const double p = 20;
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    const double x0 = sx < 0 ? -hx - 2 : hx - p;
    const double z0 = sz < 0 ? -hz - 2 : hz - p;
    pav(x0, x0 + p + 2, z0, z0 + p + 2, 25, 36);
  }
  pav(-13, 13, hz - 16, hz + 2, 25, 35);
  pav(-14, 14, -hz - 2.5, -hz + 18, 26, 37);

  // :110 the campanile
  const double cz = -hz + 6;
  block(out, -4.2, 4.2, cz - 4.2, cz + 4.2, 30, 42, stone);
  block(out, -4.6, 4.6, cz - 4.6, cz + 4.6, 41.4, 42.2, trim);
  { ClockOpts co; co.dial = hex("#f4f0e6"); co.hands = hex("#222222"); clockFace(out, 0, 38, cz - 4.22, 0, -1, 1.9, co); }
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2 + M_PI / 8;
    column(out, jsSin(a) * 2.8, cz + jsCos(a) * 2.8, 42.2, 47, 0.28, stone);
  }
  prism(out, 0, cz, 42.2, 47, 2.1, 8, glass);
  prism(out, 0, cz, 47, 47.6, 3.4, 8, trim);
  dome(out, 0, cz, 47.6, 3, 3.2, slate, 12);
  prism(out, 0, cz, 50.6, 55, 0.5, 8, slate, FIXED, 0.05);
  prism(out, 0, cz, 55, 55.6, 0.25, 6, gold);
  for (double sz : {-1.0, 1.0}) {                                                          // :124
    for (double x = -hx + p + 6; x < hx - p - 4; x += 9) {
      if (std::fabs(x) < 18) continue;
      const double z = sz < 0 ? -hz + 1.8 : hz - 4.3;
      block(out, x - 1.2, x + 1.2, z, z + 2.5, cornice, cornice + 3.5, stone);
      pediment(out, x - 1.4, x + 1.4, sz < 0 ? z : z + 2.5, cornice + 3.5, 1.3, sz < 0 ? 2.5 : -2.5, trim);
      pane(out, sz < 0 ? Face::mz : Face::pz, sz < 0 ? z : z + 2.5, x, cornice + 0.6, 1.1, 2.3, glass);
    }
  }
}

}  // namespace geo
