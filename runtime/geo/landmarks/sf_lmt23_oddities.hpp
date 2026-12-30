// lmT23: sf/oddities.ts (octagonHouse_243512313, feusierOctagonHouse_256993234, cameraObscura_168942987). Line-by-line; `// oddities.ts:N`.
// signs (`sign()`) and out.signs are documented no-ops. Names in geo::lmt23_oddities_ts.
#pragma once
#include <cmath>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt23_oddities_ts {

// :25
inline Ring octagonRing(double hx, double hz) {
  const double r = jsMin(hx, hz);
  Ring o;
  for (int k = 0; k < 8; k++) {
    const double a = ((k + 0.5) / 8) * M_PI * 2;
    o.push_back({jsSin(a) * r, jsCos(a) * r});
  }
  return o;
}

// :59
inline void octagonHouse_243512313(MeshBuilder& out, const Fit& fit) {
  const Ring ring = octagonRing(jsMax(fit.hx, 4), jsMax(fit.hz, 4));
  const Rgb white{0.93, 0.92, 0.87};
  Fit f2 = fit;
  f2.ring = ring;
  TowerSpec spec;
  spec.height = jsMax(fit.height, 8);
  Tier t; t.to = 1;
  t.face.kind = FaceKind::punched; t.face.wall = white; t.face.glass = Rgb{0.18, 0.2, 0.24}; t.face.pitch = 2.6; t.face.floor = 3.3; t.face.solid = 0.55; t.face.material = "clapboard";
  spec.tiers = {t};
  Crown cr; cr.kind = "hip"; cr.height = 1.8; cr.inset = 0.6; cr.colour = Rgb{0.32, 0.3, 0.28}; cr.material = "tile";
  spec.crown = cr;
  tower(out, f2, spec);
  CupolaOpts co; co.colour = white; co.domeColour = Rgb{0.32, 0.3, 0.28}; co.material = "clapboard"; co.domeMaterial = "tile";
  cupola(out, P2{0, 0}, jsMax(fit.height, 8) + 1.6, 1.2, co);
}

// :77
inline void feusierOctagonHouse_256993234(MeshBuilder& out, const Fit& fit) {
  const Ring ring = octagonRing(jsMax(fit.hx, 4.5), jsMax(fit.hz, 4.5));
  const Rgb grey{0.72, 0.72, 0.7};
  const double h = jsMax(fit.height, 11);
  Fit f2 = fit;
  f2.ring = ring;
  TowerSpec spec;
  spec.height = h;
  Tier t; t.to = 1;
  t.face.kind = FaceKind::punched; t.face.wall = grey; t.face.glass = Rgb{0.18, 0.2, 0.24}; t.face.pitch = 2.5; t.face.floor = 3.2; t.face.solid = 0.55; t.face.material = "clapboard";
  spec.tiers = {t};
  Crown cr; cr.kind = "mansard"; cr.height = 1.6; cr.inset = 0.5; cr.colour = Rgb{0.24, 0.22, 0.22}; cr.material = "tile";
  spec.crown = cr;
  tower(out, f2, spec);
  CupolaOpts co; co.colour = grey; co.domeColour = Rgb{0.24, 0.22, 0.22}; co.material = "clapboard"; co.domeMaterial = "tile";
  cupola(out, P2{0, 0}, h + 1.6, 1.4, co);
}

// :96
inline void cameraObscura_168942987(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(fit.hx, 3), hz = jsMax(fit.hz, 4);
  const size_t v0 = out.positions.size(), s0 = out.signs.size();
  double lift = 0;
  if (fit.groundAt) {
    const double pts[5][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}, {0, 0}};
    lift = 0;
    for (const auto& p : pts) lift = jsMax(lift, fit.groundAt(p[0] * (hx - 0.6), p[1] * (hz - 1.1)));
  }
  const Rgb BODYC{0.90, 0.85, 0.62}, BLUE{0.55, 0.74, 0.86}, PORTAL{0.50, 0.70, 0.84}, BLACK{0.07, 0.07, 0.08}, SHINGLE{0.40, 0.45, 0.42};
  const double wall = 2, dark = surfaceTag("metal");
  const double levels[4][3] = {{0, 0.55, 1.05}, {1.0, 0, 0}, {2.7, 0, 0}, {3.25, 0.22, 0.62}};
  for (int k = 0; k + 1 < 4; k++) {
    const double ya = levels[k][0], ia = levels[k][1], ja = levels[k][2], yb = levels[k + 1][0], ib = levels[k + 1][1], jb = levels[k + 1][2];
    const double Xa = hx - ia, Za = hz - ja, Xb = hx - ib, Zb = hz - jb;
    for (const double sx : {-1.0, 1.0}) {
      const double n0 = yb - ya, n1 = -(Xb - Xa);
      double L = jsHypot({n0, n1});
      if (L == 0) L = 1;
      out.quad({V3{sx * Xa, ya, -Za}, V3{sx * Xa, ya, Za}, V3{sx * Xb, yb, Zb}, V3{sx * Xb, yb, -Zb}}, {sx * n0 / L, n1 / L, 0}, UVQ, BODYC, wall);
    }
    for (const double sz : {-1.0, 1.0}) {
      const double n0 = yb - ya, n1 = -(Zb - Za);
      double L = jsHypot({n0, n1});
      if (L == 0) L = 1;
      out.quad({V3{-Xa, ya, sz * Za}, V3{Xa, ya, sz * Za}, V3{Xb, yb, sz * Zb}, V3{-Xb, yb, sz * Zb}}, {0, n1 / L, sz * n0 / L}, UVQ, BODYC, wall);
    }
  }
  const double rX = hx - 0.22, rZ = hz - 0.62;
  out.quad({V3{-rX, 3.25, -rZ}, V3{rX, 3.25, -rZ}, V3{rX, 3.25, rZ}, V3{-rX, 3.25, rZ}}, {0, 1, 0}, UVQ, BODYC, wall);
  for (const double sx : {-1.0, 1.0}) box(out, sx * rX, 3.27, 0, 0.05, 0.05, rZ + 0.05, BLACK, dark);
  for (const double sz : {-1.0, 1.0}) box(out, 0, 3.27, sz * rZ, rX + 0.05, 0.05, 0.05, BLACK, dark);
  // :133 the band all round the upright walls: black, light blue, black
  struct Band { double y0, y1; const Rgb* c; };
  const Band bands[3] = {{1.50, 1.56, &BLACK}, {1.56, 1.80, &BLUE}, {1.80, 1.86, &BLACK}};
  for (const Band& bd : bands) {
    const double yc = (bd.y0 + bd.y1) / 2, hy = (bd.y1 - bd.y0) / 2;
    const double d = bd.c == &BLUE ? 0.06 : 0.065;
    for (const double sx : {-1.0, 1.0}) box(out, sx * (hx + d / 2), yc, 0, d / 2, hy, hz + d, *bd.c, sx > 0 ? dark : wall);
    for (const double sz : {-1.0, 1.0}) box(out, 0, yc, sz * (hz + d / 2), hx + d, hy, d / 2, *bd.c, wall);
  }
  // :143 the camera's knobs
  const auto discK = [&](double x, double y, double sz, double r, const Rgb& c) {
    const double z0 = sz * hz, z1 = sz * (hz + 0.1);
    const int N = 16;
    for (int k = 0; k < N; k++) {
      const double a0 = ((double)k / N) * M_PI * 2, a1 = ((double)(k + 1) / N) * M_PI * 2;
      const auto p = [&](double a, double z) -> V3 { return {x + jsCos(a) * r, y + jsSin(a) * r, z}; };
      out.quad({V3{x, y, z1}, p(a0, z1), p(a1, z1), V3{x, y, z1}}, {0, 0, sz}, UVQ, c, dark);
      const double am = (a0 + a1) / 2;
      out.quad({p(a0, z0), p(a1, z0), p(a1, z1), p(a0, z1)}, {jsCos(am), jsSin(am), 0}, UVQ, c, dark);
    }
  };
  for (const double sz : {-1.0, 1.0}) discK(hx - 0.95, 1.68, sz, 0.55, BLACK);
  // :156 the entrance
  const double fx = hx, PW = 1.65, PH = 2.65;
  box(out, fx + 0.2, PH / 2, -PW + 0.12, 0.2, PH / 2, 0.12, PORTAL, wall);
  box(out, fx + 0.2, PH / 2, PW - 0.12, 0.2, PH / 2, 0.12, PORTAL, wall);
  box(out, fx + 0.2, PH - 0.14, 0, 0.2, 0.14, PW, PORTAL, wall);
  for (int k = 0; k < 5; k++) {
    const double t = (k + 0.5) / 5, w = 0.55 * (1 - std::sqrt(1 - t * t));
    for (const double sz : {-1.0, 1.0}) box(out, fx + 0.36, PH - 0.28 - 0.5 * (1 - t), sz * (PW - 0.24 - w / 2), 0.04, 0.05, w / 2 + 0.01, PORTAL, wall);
  }
  box(out, fx + 0.04, 1.2, 0, 0.04, 1.2, PW - 0.2, Rgb{0.62, 0.78, 0.88}, wall);
  box(out, fx + 0.3, 0.45, -0.95, 0.12, 0.45, 0.45, PORTAL, wall);
  box(out, fx + 0.33, 1.3, -0.95, 0.02, 0.38, 0.42, Rgb{0.2, 0.26, 0.3}, surfaceTag("glass"));
  box(out, fx + 0.37, 0.48, -0.95, 0.01, 0.12, 0.3, Rgb{0.85, 0.12, 0.12}, wall);
  for (const double sz : {-1.0, 1.0}) {
    const double hingeZ = sz * PW, dirx = 0.32, dirz = sz * 0.95, W = 1.3;
    boxAlong(out, fx + 0.4 + dirx * W / 2, 1.3, hingeZ + dirz * W / 2, W / 2, 1.3, 0.04, jsAtan2(-dirz, dirx), BODYC, wall);
  }
  box(out, fx + 0.45, 3.35, 0, 0.06, 0.62, 1.85, Rgb{0.86, 0.82, 0.66}, wall);
  box(out, fx + 0.5, 3.35, 0, 0.02, 0.55, 1.77, BLACK, dark);
  {  // oddities.ts:201
    const double toLand = SIGN_PI / 2;
    SignSpec s1; s1.type = "flat"; s1.text = "CAMERA OBSCURA"; s1.h = 0.26; s1.face = "roman"; s1.colour = Rgb{0.9, 0.88, 0.8}; s1.tracking = 0.06; s1.lit = "none"; s1.w = 3.2;
    sign(out, s1, signPoint(fx + 0.54, 3.66, 0, toLand));
    SignSpec s2; s2.type = "flat"; s2.text = "AND"; s2.h = 0.13; s2.face = "roman"; s2.colour = Rgb{0.9, 0.88, 0.8}; s2.lit = "none";
    sign(out, s2, signPoint(fx + 0.54, 3.37, 0, toLand));
    SignSpec s3; s3.type = "flat"; s3.text = "HOLOGRAPH   GALLERY"; s3.h = 0.17; s3.face = "roman"; s3.colour = Rgb{0.9, 0.88, 0.8}; s3.tracking = 0.05; s3.lit = "none"; s3.w = 3.1;
    sign(out, s3, signPoint(fx + 0.54, 3.07, 0, toLand));
  }
  {  // oddities.ts:206
    SignSpec ss; ss.type = "flat"; ss.text = "GIANT CAMERA"; ss.h = 0.34; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.1, 0.12, 0.2}; ss.tracking = 0.1; ss.lit = "none"; ss.w = 2.9;
    sign(out, ss, signPoint(-hx + 1.75, 2.25, -hz - 0.02, SIGN_PI));
  }
  box(out, hx - 2.45, 1.05, -hz - 0.04, 0.42, 1.05, 0.04, Rgb{0.62, 0.64, 0.66}, wall);
  box(out, hx - 2.45, 1.05, -hz - 0.1, 0.35, 0.98, 0.02, Rgb{0.12, 0.12, 0.13}, dark);
  // :186 the lens house on the roof
  const Rgb C{0.9, 0.86, 0.66};
  prism(out, 0, 0, 3.25, 4.4, 1.3, 24, C, surfaceTag("clapboard"));
  prism(out, 0, 0, 3.66, 3.72, 1.48, 24, BLACK, dark);
  prism(out, 0, 0, 3.72, 4.0, 1.56, 24, BLUE, wall, 1.5);
  prism(out, 0, 0, 4.0, 4.06, 1.48, 24, BLACK, dark);
  prism(out, 0, 0, 4.4, 4.5, 1.4, 24, BLACK, dark);
  prism(out, 0, 0, 4.5, 5.75, 1.3, 16, SHINGLE, surfaceTag("tile"), 0.34);
  prism(out, 0, 0, 5.75, 5.92, 0.36, 12, Rgb{0.3, 0.3, 0.3}, dark);
  boxAlong(out, -0.62, 5.2, 0, 0.32, 0.26, 0.28, -M_PI / 2, Rgb{0.35, 0.33, 0.3}, wall);
  boxAlong(out, -0.91, 5.2, 0, 0.17, 0.17, 0.02, -M_PI / 2, Rgb{0.08, 0.06, 0.08}, dark);
  if (lift > 0.02) {
    for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += lift;
    for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].y += lift;  // :224
    box(out, 0, lift / 2 - 0.15, 0, hx - 0.5, lift / 2 + 0.15, hz - 1.0, Rgb{0.62, 0.61, 0.58}, surfaceTag("concrete"));
  }
}

}  // namespace lmt23_oddities_ts
}  // namespace geo
