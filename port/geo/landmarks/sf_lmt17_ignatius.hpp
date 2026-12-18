// lmT17: sf/st-ignatius.ts (saintIgnatiusChurch). Line-by-line; `// st-ignatius.ts:N`. `sign()` is the signs side channel (no-op).
// File-local names in geo::sf_lmt17_ignatius_ts.
#pragma once
#include <cmath>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_lmt5_b5.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_lmt17_ignatius_ts {

using sf_lmt5_b5_ts::Frame;
using sf_lmt5_b5_ts::frontFrame;

const Rgb CREAM{0.9, 0.86, 0.74}, BODY{0.74, 0.69, 0.6}, SHADE{0.8, 0.75, 0.64}, DARK{0.15, 0.17, 0.2}, CAP{0.3, 0.35, 0.4}, GOLD{0.85, 0.68, 0.3}, ROOF{0.52, 0.53, 0.52};  // :27

// :36
inline void saintIgnatiusChurch(MeshBuilder& out, const Fit& fit) {
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double st = surfaceTag("ashlar"), metal = surfaceTag("metal");
  const double AISLE = 16;
  {
    TowerSpec s;
    s.height = G + AISLE;
    Tier t;
    t.to = G + AISLE;
    t.face.kind = FaceKind::punched; t.face.wall = BODY; t.face.glass = DARK; t.face.pitch = 6; t.face.solid = 0.72; t.face.floor = 9; t.face.arched = true; t.face.material = "brick";
    TierCornice c; c.depth = 0.6; c.height = 1; c.colour = CREAM;
    t.cornice = c;
    s.tiers = {t};
    s.roof = ROOF;
    Crown cr; cr.kind = "flat";
    s.crown = cr;
    tower(out, fit, s);
  }
  const Frame f = frontFrame(out, fit, G);
  const double L = f.L, T = jsMin(11.5, L * 0.22);
  const Ring ring = towerRing(fit);
  const P2 m0 = f.at(0, 0);
  const double mx = m0.x, mz = m0.z, nx = jsSin(f.heading), nz = jsCos(f.heading);
  double D = 0;
  for (const P2& p : ring) D = jsMax(D, -((p.x - mx) * nx + (p.z - mz) * nz));
  D = jsMax(40, D);

  const double NW = jsMin(24, L - 2 * T + 2), CL = AISLE + 13;
  const double n0 = -T + 1, domeR = jsMin(10.5, (L - 8) / 2 * 0.62), domeAt = -(D - domeR - 3);
  const double n1 = domeAt + domeR;
  const double nlen = n0 - n1;
  f.on(0, AISLE + (CL - AISLE) / 2, n0 - nlen / 2, NW, CL - AISLE, nlen, CREAM, st);
  f.on(0, CL + 0.4, n0 - nlen / 2, NW + 1.2, 0.8, nlen + 1, SHADE, st);
  const int bays = (int)jsMax(5, jsRound(nlen / 5.4));
  for (int k = 0; k < bays; k++) {
    const double o = n0 - ((k + 0.5) / bays) * nlen;
    for (double s : {-1.0, 1.0}) f.on(s * (NW / 2 + 0.03), AISLE + 6.2, o, 0.06, 7, 2.2, DARK, 0);
  }
  for (double s : {-1.0, 1.0}) {
    const P2 a = f.at(s * (NW / 2 + 0.6), n0), b = f.at(s * (NW / 2 + 0.6), n1), c = f.at(0, n1), d = f.at(0, n0);
    const double y0 = G + CL + 0.8, y1 = G + CL + 3.6;
    const V3 q[4] = {{a.x, y0, a.z}, {b.x, y0, b.z}, {c.x, y1, c.z}, {d.x, y1, d.z}};
    if (s > 0) out.quad({{q[0], q[1], q[2], q[3]}}, {0, 1, 0}, UVQ, ROOF, metal);
    else out.quad({{q[1], q[0], q[3], q[2]}}, {0, 1, 0}, UVQ, ROOF, metal);
  }

  f.on(0, AISLE + (CL - AISLE) / 2, domeAt, domeR * 2 + 3, CL - AISLE, domeR * 2 + 3, CREAM, st);
  f.on(0, CL + 0.5, domeAt, domeR * 2 + 4, 1, domeR * 2 + 4, SHADE, st);
  for (double s : {-1.0, 1.0}) f.tri(-domeR * 0.8, domeR * 0.8, CL + 1, 3.4, domeAt + s * (domeR + 1.6), CREAM, st);
  const P2 dxz = f.at(0, domeAt);
  { CupolaOpts o; o.drum = 5.5; o.dome = domeR * 0.95; o.colour = CREAM; o.domeColour = CAP; o.domeMaterial = "metal"; o.material = "ashlar";
    cupola(out, {dxz.x, dxz.z}, G + CL + 1, domeR, o); }
  prism(out, dxz.x, dxz.z, G + CL + 6.5 + domeR * 0.95 + domeR * 0.5, G + CL + 6.5 + domeR * 1.45 + 2.6, 0.55, 8, CAP, metal, 0.05);

  const double pw = L - 2 * T;
  const int cols = 6;
  f.on(0, 0.5, 4, pw + 4, 1, 8, SHADE, st);
  for (int k = 0; k < cols; k++) {
    const double u = -pw / 2 + 1.2 + (k * (pw - 2.4)) / (cols - 1);
    const P2 p = f.at(u, 1.3);
    prism(out, p.x, p.z, G + 1, G + 2.2, 1, 12, SHADE, st);
    prism(out, p.x, p.z, G + 2.2, G + 14.4, 0.75, 12, CREAM, st, 0.66);
    prism(out, p.x, p.z, G + 14.4, G + 15.2, 1, 12, SHADE, st);
  }
  for (int k = 0; k < 5; k++) {
    const double u = -pw / 2 + 1.2 + ((k + 0.5) * (pw - 2.4)) / (cols - 1);
    f.on(u, 3.6, 0.06, 2.6, 5.2, 0.1, {0.32, 0.24, 0.16}, 0);
    for (int j = 0; j < 4; j++) { const double t = (j + 0.5) / 4; f.on(u, 6.2 + t * 1.3, 0.06, 2.6 * std::sqrt(1 - t * t), 0.33, 0.1, {0.32, 0.24, 0.16}, 0); }
    f.on(u, 9.6, 0.1, 0.9, 0.9, 0.15, SHADE, st);
  }
  f.on(0, 15.9, 1.1, pw + 1, 1.6, 2.6, CREAM, st);
  {  // st-ignatius.ts:~86
    SignSpec ss; ss.type = "flat"; ss.text = "ST. IGNATIUS CHURCH"; ss.h = 0.75; ss.face = "roman"; ss.italic = true; ss.colour = Rgb{0.45, 0.4, 0.32}; ss.tracking = 0.12; ss.lit = "none";
    const P2 q = f.at(0, 2.45);
    sign(out, ss, signPoint(q.x, G + 15.9, q.z, f.heading));
  }
  for (int k = 0; k < (int)jsRound(pw / 0.7); k++) f.on(-pw / 2 + 0.35 + k * 0.7, 17.4, 2.0, 0.22, 0.9, 0.22, CREAM, st);
  f.on(0, 18.0, 2.0, pw + 1, 0.25, 0.45, CREAM, st);
  for (int k = 0; k < 6; k++) f.on(0, 0.12 + k * 0.16, 6.5 - k * 0.45, L + 2, 0.16 + k * 0.16, 1.4, SHADE, st);
  const double uw = jsMin(NW, pw - 2);
  f.on(0, 17 + 6, -0.6, uw, 12, 1.4, CREAM, st);
  for (int k = 0; k < 4; k++) {
    const double u = -uw / 2 + 1 + (k * (uw - 2)) / 3;
    const P2 p = f.at(u, 0.6);
    prism(out, p.x, p.z, G + 17, G + 28, 0.55, 12, CREAM, st, 0.5);
  }
  f.on(0, 23, 0.12, 4, 6.5, 0.1, DARK, 0);
  f.on(0, 29.2, 0.4, uw + 1.2, 1.2, 2.2, SHADE, st);
  f.tri(-uw / 2 - 0.6, uw / 2 + 0.6, 29.8, 4.2, 1.45, CREAM, st);
  f.tri(-uw / 2 - 0.6, uw / 2 + 0.6, 29.8, 4.2, -0.6, CREAM, st);
  for (double s : {-1.0, 1.0}) {
    const P2 a = f.at(s * (uw / 2 + 0.6), 1.45), t = f.at(0, 1.45), b = f.at(s * (uw / 2 + 0.6), -3), c = f.at(0, -3);
    const V3 q[4] = {{a.x, G + 29.8, a.z}, {t.x, G + 34, t.z}, {c.x, G + 34, c.z}, {b.x, G + 29.8, b.z}};
    if (s > 0) out.quad({{q[0], q[1], q[2], q[3]}}, {0, 1, 0}, UVQ, ROOF, metal);
    else out.quad({{q[1], q[0], q[3], q[2]}}, {0, 1, 0}, UVQ, ROOF, metal);
  }

  for (double s : {-1.0, 1.0}) {
    const double u = s * (L / 2 - T / 2);
    const P2 xz = f.at(u, -T / 2 + 0.3);
    const double x = xz.x, z = xz.z;
    auto sq = [&](double y0, double y1, double half, const Rgb& c) { boxAlong(out, x, G + (y0 + y1) / 2, z, half, (y1 - y0) / 2, half, f.heading, c, st); };
    sq(0, 34, T / 2, BODY);
    sq(15, 16.6, T / 2 + 0.35, CREAM);
    sq(33, 35, T / 2 + 0.45, CREAM);
    for (int side = 0; side < 4; side++) {
      const double hd = f.heading + (side * M_PI) / 2;
      const double ex = jsSin(hd), ez = jsCos(hd), ax = jsCos(hd), az = -jsSin(hd);
      const double ys[2][2] = {{8, 3.2}, {25, 3.6}};
      for (const auto& yh : ys) boxAlong(out, x + ex * (T / 2 + 0.04), G + yh[0], z + ez * (T / 2 + 0.04), 0.9, yh[1], 0.05, hd, DARK, 0);
      for (double v : {-1.0, 1.0}) boxAlong(out, x + ex * (T / 2 + 0.1) + ax * v * (T / 2 - 0.5), G + 25, z + ez * (T / 2 + 0.1) + az * v * (T / 2 - 0.5), 0.5, 8, 0.15, hd, CREAM, st);
    }
    const double r1 = T * 0.42;
    prism(out, x, z, G + 35, G + 45, r1, 8, CREAM, st);
    for (int k = 0; k < 8; k++) {
      const double a = ((k + 0.5) / 8) * M_PI * 2;
      boxAlong(out, x + jsSin(a) * (r1 * 0.93 + 0.03), G + 40, z + jsCos(a) * (r1 * 0.93 + 0.03), r1 * 0.2, 2.8, 0.05, a, DARK, 0);
      const double c = ((double)k / 8) * M_PI * 2;
      prism(out, x + jsSin(c) * (r1 + 0.2), z + jsCos(c) * (r1 + 0.2), G + 35.4, G + 44.4, 0.32, 8, SHADE, st);
    }
    prism(out, x, z, G + 45, G + 46.2, r1 + 0.6, 8, SHADE, st);
    const double r2 = r1 * 0.78;
    prism(out, x, z, G + 46.2, G + 52.5, r2, 8, CREAM, st);
    for (int k = 0; k < 8; k++) {
      const double a = ((k + 0.5) / 8) * M_PI * 2;
      boxAlong(out, x + jsSin(a) * (r2 * 0.93 + 0.03), G + 49.4, z + jsCos(a) * (r2 * 0.93 + 0.03), r2 * 0.22, 2, 0.05, a, DARK, 0);
    }
    prism(out, x, z, G + 52.5, G + 53.4, r2 + 0.5, 8, SHADE, st);
    prism(out, x, z, G + 53.4, G + 55, r2 * 0.95, 12, CAP, metal, r2 * 0.75);
    prism(out, x, z, G + 55, G + 56.4, r2 * 0.75, 12, CAP, metal, r2 * 0.3);
    prism(out, x, z, G + 56.4, G + 58.4, r2 * 0.3, 8, CAP, metal);
    prism(out, x, z, G + 58.4, G + 62.5, r2 * 0.28, 8, CAP, metal, 0.04);
    boxAlong(out, x, G + 63.3, z, 0.07, 0.8, 0.07, f.heading, GOLD, metal);
    boxAlong(out, x, G + 63.5, z, 0.4, 0.07, 0.07, f.heading, GOLD, metal);
  }
}

}  // namespace sf_lmt17_ignatius_ts
}  // namespace geo
