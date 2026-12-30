// lmT23: sf/tea-garden-pagoda.ts (teaGardenPagoda). Line-by-line; `// tea-garden-pagoda.ts:N`. Names in geo::lmt23_tea_pagoda_ts.
#pragma once
#include "sf_lmt23_tea_kit.hpp"

namespace geo {
namespace lmt23_tea_pagoda_ts {
using namespace lmt23_tea_kit_ts;

constexpr double HEIGHT = 22;  // :27
inline const Rgb RED{0.60, 0.11, 0.06}, CREAM{0.90, 0.85, 0.74}, WHITE{0.92, 0.92, 0.90}, SHINGLE{0.40, 0.29, 0.17};  // :28
inline const Rgb STONE{0.55, 0.52, 0.46}, CAP{0.72, 0.70, 0.66}, GILT{0.85, 0.60, 0.22}, DARK{0.12, 0.08, 0.07};
inline const Rgb BRONZE{0.32, 0.27, 0.18}, VERDIGRIS{0.35, 0.55, 0.48};

// :43 the shingle roof; returns the apex y
inline double hipRoof(MeshBuilder& out, double y0, double he, double rise, double lift, double ridgeHalf, double thick = 0.14) {
  const int n = 8;
  const double tag = surfaceTag("tile");
  const auto eave = ring(he, he, y0, lift, n, n);
  const auto mid = ring(he * 0.52, he * 0.52, y0 + lift * 0.15 + rise * 0.42, lift * 0.1, n, n);
  const auto top = ring(ridgeHalf, 0, y0 + rise, 0, n, n);
  loft(out, eave, mid, SHINGLE, tag);
  loft(out, mid, top, SHINGLE, tag);
  const auto under = ring(he, he, y0 - thick, lift, n, n);
  loft(out, under, eave, SHINGLE, tag);
  fan(out, under, SHINGLE, tag, P3{0, -1, 0});
  return y0 + rise;
}

// :56 a board following the eave's curve
inline void fascia(MeshBuilder& out, double y, double he, double lift, double h) {
  const int n = 8;
  const auto lo = ring(he, he, y, lift, n, n), hi = ring(he, he, y + h, lift, n, n);
  const auto li = ring(he - 0.08, he - 0.08, y, lift, n, n), hi2 = ring(he - 0.08, he - 0.08, y + h, lift, n, n);
  loft(out, lo, hi, RED, 0); loft(out, hi2, li, RED, 0); loft(out, hi, hi2, RED, 0); loft(out, li, lo, RED, 0);
}

// :64 the squat two-tier fence
inline void fence(MeshBuilder& out, double y, double hd, double tierH) {
  const double post = 0.11;
  const int bays = 4;
  for (int i = 0; i <= bays; i++) {
    const double t = -hd + 2 * hd * i / bays;
    const double ps[4][2] = {{t, hd}, {t, -hd}, {hd, t}, {-hd, t}};
    for (const auto& pz : ps) {
      B(out, pz[0], y, pz[1], post, post, tierH, RED);
      B(out, pz[0], y + tierH, pz[1], post + 0.05, post + 0.05, 0.05, RED);
    }
  }
  const int slats = 12;
  const double ss[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& s : ss) {
    const double sx = s[0], sz = s[1];
    const double x = sx * hd, z = sz * hd;
    const double rx = sx != 0 ? 0.08 : 2 * hd, rz = sz != 0 ? 0.08 : 2 * hd;
    B(out, x, y + tierH - 0.12, z, rx, rz, 0.08, RED);
    B(out, x, y + tierH - 0.19, z, rx * 0.98, rz * 0.98, 0.03, WHITE);
    B(out, x, y + tierH * 0.5, z, rx, rz, 0.07, RED);
    B(out, x, y + 0.04, z, rx, rz, 0.07, RED);
    B(out, x, y + tierH * 0.28, z, sx != 0 ? 0.05 : 2 * hd, sz != 0 ? 0.05 : 2 * hd, 0.04, RED);
    for (int j = 1; j < slats; j++) {
      const double t = -hd + 2 * hd * j / slats;
      const bool onPost = std::fabs(std::fmod(t + hd, 2 * hd / bays)) < 0.06 || std::fabs(std::fmod(t + hd, 2 * hd / bays) - 2 * hd / bays) < 0.06;
      if (onPost) continue;
      const double px = sx != 0 ? x : t, pz = sz != 0 ? z : t;
      B(out, px, y + 0.1, pz, 0.045, 0.045, tierH * 0.5 - 0.1, RED);
      if (j % 2 == 0) B(out, px, y + tierH * 0.5, pz, 0.05, 0.05, tierH * 0.5 - 0.12, RED);
    }
  }
}

// :88 a cusped-arch lattice window
inline void latticeWindow(MeshBuilder& out, double sx, double sz, double u, double y, double w, double h, double hb) {
  const double d = hb + 0.02;
  const double px = sx != 0 ? sx * d : u, pz = sz != 0 ? sz * d : u;
  B(out, px, y, pz, sx != 0 ? 0.06 : w, sz != 0 ? 0.06 : w, h, WHITE);
  auto P = [&](double a, double yy, double off) -> P3 { return {px + (sx != 0 ? off : a), yy, pz + (sz != 0 ? off : a)}; };
  const double prof[7][2] = {{-w / 2, h}, {w / 2, h}, {w / 2, h + 0.12}, {w * 0.18, h + 0.2}, {0, h + 0.34}, {-w * 0.18, h + 0.2}, {-w / 2, h + 0.12}};
  for (const double off : {-0.035, 0.035}) {
    std::vector<P3> pts;
    for (const auto& pr : prof) pts.push_back(P(pr[0], y + pr[1], off));
    fan(out, pts, WHITE, 0, sx != 0 ? P3{sx * jsSign(off), 0, 0} : P3{0, 0, sz * jsSign(off)});
  }
  const double fr = 0.05;
  for (const double a : {-w / 2, w / 2}) B(out, px + (sx != 0 ? 0 : a), y, pz + (sz != 0 ? 0 : a), sx != 0 ? 0.08 : fr, sz != 0 ? 0.08 : fr, h + 0.12, RED);
  B(out, px, y - 0.02, pz, sx != 0 ? 0.08 : w + fr, sz != 0 ? 0.08 : w + fr, fr, RED);
  for (const double a : {-w / 4, 0.0, w / 4}) B(out, px + (sx != 0 ? 0 : a), y + 0.04, pz + (sz != 0 ? 0 : a), sx != 0 ? 0.07 : 0.025, sz != 0 ? 0.07 : 0.025, h - 0.08, DARK);
  for (int k = 1; k < 4; k++) B(out, px, y + h * k / 4, pz, sx != 0 ? 0.07 : w - 0.02, sz != 0 ? 0.07 : w - 0.02, 0.025, DARK);
}

// :113 a gilt cloud ornament
inline void cloud(MeshBuilder& out, double sx, double sz, double u, double y, double s, double hb) {
  const double d = hb + 0.03;
  const double px = sx != 0 ? sx * d : u, pz = sz != 0 ? sz * d : u;
  B(out, px, y, pz, sx != 0 ? 0.04 : s, sz != 0 ? 0.04 : s, s * 0.45, GILT);
  B(out, px, y + s * 0.45, pz, sx != 0 ? 0.04 : s * 0.55, sz != 0 ? 0.04 : s * 0.55, s * 0.25, GILT);
}

// :120 one storey from its deck's top at y; returns {roof apex, next deck y}
inline std::array<double, 2> storey(MeshBuilder& out, double y, int s) {
  const double k = std::pow(0.95, s);
  const bool ground = s == 0;
  const double hb = 1.55 * k;
  const double hd = 2.25 * k;
  const double he = 3.3 * k;
  const double bodyH = ground ? 2.7 : 1.05;
  const double railH = ground ? 0.95 : 0.72;
  const double faces[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  const double corners[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  B(out, 0, y - 0.22, 0, 2 * hd + 0.1, 2 * hd + 0.1, 0.22, RED);
  B(out, 0, y - 0.15, 0, 2 * hd + 0.12, 2 * hd + 0.12, 0.04, WHITE);
  fence(out, y, hd - 0.06, railH);
  B(out, 0, y, 0, 2 * hb, 2 * hb, bodyH, ground ? CREAM : RED, ground ? surfaceTag("stucco") : 0);
  for (const auto& c : corners) B(out, c[0] * hb, y, c[1] * hb, 0.2, 0.2, bodyH, RED);
  for (const auto& f : faces) {
    const double sx = f[0], sz = f[1];
    const double rx = sx != 0 ? 0.1 : 2 * hb + 0.1, rz = sz != 0 ? 0.1 : 2 * hb + 0.1;
    const double x = sx * hb, z = sz * hb;
    B(out, x, y, z, rx, rz, 0.14, RED);
    B(out, x, y + bodyH - 0.16, z, rx, rz, 0.16, RED);
    if (ground) {
      for (const double a : {-hb * 0.34, hb * 0.34}) B(out, sx != 0 ? x : a, y, sz != 0 ? z : a, 0.12, 0.12, bodyH, RED);
      for (const double a : {-hb * 0.67, hb * 0.67}) latticeWindow(out, sx, sz, a, y + 0.95, 0.5, 1.0, hb);
      B(out, x + sx * 0.02, y + 0.14, z + sz * 0.02, sx != 0 ? 0.05 : 0.78, sz != 0 ? 0.05 : 0.78, bodyH - 0.45, WHITE);
      B(out, x + sx * 0.03, y + 0.14 + (bodyH - 0.45) * 0.5, z + sz * 0.03, sx != 0 ? 0.04 : 0.8, sz != 0 ? 0.04 : 0.8, 0.05, RED);
      cloud(out, sx, sz, 0, y + bodyH - 0.7, 0.42, hb);
    } else {
      B(out, x + sx * 0.01, y + 0.5, z + sz * 0.01, sx != 0 ? 0.05 : 2 * hb - 0.3, sz != 0 ? 0.05 : 2 * hb - 0.3, bodyH - 0.66, CREAM);
      B(out, x + sx * 0.03, y + 0.56, z + sz * 0.03, sx != 0 ? 0.04 : 0.42, sz != 0 ? 0.04 : 0.42, bodyH - 0.78, DARK);
      for (const double a : {-hb * 0.55, hb * 0.55}) cloud(out, sx, sz, a, y + 0.56, 0.3, hb);
    }
  }
  // :163 the eave
  const double yb = y + bodyH;
  B(out, 0, yb, 0, 2 * hb + 0.55, 2 * hb + 0.55, 0.22, RED);
  for (const auto& c : corners) B(out, c[0] * hb * 1.12, yb - 0.3, c[1] * hb * 1.12, 0.42, 0.42, 0.3, RED);
  const double tiers[2][3] = {{yb + 0.22, he - 0.12, 0.09}, {yb + 0.45, he - 0.42, 0.08}};
  for (const auto& tr : tiers) {
    const double yt = tr[0], reach = tr[1], depth = tr[2];
    const int m = 8;
    for (int i = 0; i <= m; i++) {
      const double t = -hb + 2 * hb * i / m;
      for (const auto& f : faces) {
        const double sx = f[0], sz = f[1];
        const double ln = reach - hb * 0.9;
        const double cx = sx != 0 ? sx * (hb * 0.9 + ln / 2) : t, cz = sz != 0 ? sz * (hb * 0.9 + ln / 2) : t;
        B(out, cx, yt, cz, sx != 0 ? ln : depth, sz != 0 ? ln : depth, depth, RED);
      }
    }
    for (const auto& c : corners) {
      const double cx = c[0], cz = c[1];
      for (int j = 1; j < 4; j++) {
        const double a = jsAtan2(cz, cx) + (j - 2) * 0.2;
        const double ln = (reach - hb * 0.9) * 1.25;
        const double ax = cx * hb * 0.92, az = cz * hb * 0.92;
        const double yy = yt + depth / 2 + 0.02 * std::fabs((double)(j - 2));
        strut(out, {ax, yy, az}, {ax + jsCos(a) * ln, yy, az + jsSin(a) * ln}, depth, depth, RED, 0, false);
      }
    }
  }
  // :186 the fascia with its bosses, the corner beams, the bells
  const double yf = yb + 0.56;
  const double lift = 0.55 * k;
  fascia(out, yf, he - 0.04, lift, 0.2);
  for (const auto& f : faces) {
    const double sx = f[0], sz = f[1];
    const double x = sx * (he - 0.05), z = sz * (he - 0.05);
    const int nb = 12;
    for (int i = 0; i <= nb; i++) {
      const double t = -he + 0.25 + (2 * he - 0.5) * i / nb;
      const double kick = lift * curl(std::fabs(t) / he);
      B(out, sx != 0 ? x + sx * 0.05 : t, yf + 0.06 + kick, sz != 0 ? z + sz * 0.05 : t, 0.07, 0.07, 0.07, WHITE);
    }
  }
  for (const auto& c : corners) {
    const double cx = c[0], cz = c[1];
    const double a = jsAtan2(cz, cx);
    const double ln = (he - hb) * 1.12;
    const double ax = cx * hb, az = cz * hb;
    strut(out, {ax, yf + 0.28, az}, {ax + jsCos(a) * ln, yf + 0.28 + lift * 1.2, az + jsSin(a) * ln}, 0.16, 0.16, RED);
    const double bx = cx * (he - 0.35), bz = cz * (he - 0.35);
    B(out, bx, yf - 0.32, bz, 0.02, 0.02, 0.32, BRONZE);
    prism(out, bx, bz, yf - 0.5, yf - 0.32, 0.12, 6, BRONZE, 0, 0.05);
  }
  // :205 the roof
  const double yRoof = yf + 0.2;
  if (s < 4) {
    const double apex = hipRoof(out, yRoof, he, 1.3 * k, lift, 0.5 * k);
    B(out, 0, apex - 0.02, 0, 1.0 * k + 0.3, 0.22, 0.12, SHINGLE, surfaceTag("tile"));
    return {apex, apex - 0.55 * k + 0.22};
  }
  const double apex = hipRoof(out, yRoof, he, 1.6 * k, lift, 0);
  return {apex, apex};
}

// :215 the five-storey pagoda on its stone plinth, scaled to HEIGHT; the fit is ignored
inline void teaGardenPagoda(MeshBuilder& out, const Fit&) {
  const size_t start = out.positions.size();
  const double PLINTH = 3.0;
  squareFrustum(out, 0, PLINTH, 3.55, 2.55, STONE, surfaceTag("rock"));
  B(out, 0, PLINTH, 0, 5.4, 5.4, 0.22, CAP, surfaceTag("concrete"));
  double y = PLINTH + 0.22, apex = y;
  for (int s = 0; s < 5; s++) { const auto r = storey(out, y, s); apex = r[0]; y = r[1]; }
  B(out, 0, apex - 0.45, 0, 0.85, 0.85, 0.75, CAP, surfaceTag("concrete"));
  const double fs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& f : fs) B(out, f[0] * 0.43, apex - 0.1, f[1] * 0.43, f[0] != 0 ? 0.03 : 0.3, f[1] != 0 ? 0.03 : 0.3, 0.3, DARK);
  B(out, 0, apex + 0.3, 0, 1.1, 1.1, 0.1, SHINGLE, surfaceTag("tile"));
  const double yt = apex + 0.38;
  prism(out, 0, 0, yt, yt + 0.35, 0.62, 8, VERDIGRIS, surfaceTag("copper"), 0.45);
  prism(out, 0, 0, yt + 0.35, yt + 0.55, 0.45, 8, VERDIGRIS, surfaceTag("copper"), 0.18);
  prism(out, 0, 0, yt + 0.5, yt + 5.6, 0.10, 8, BRONZE, 0, 0.06);
  for (int i = 0; i < 11; i++) {
    const double y0 = yt + 0.85 + i * 0.4, r = 0.32 - i * 0.017;
    prism(out, 0, 0, y0, y0 + 0.1, r, 8, BRONZE, 0, r);
  }
  prism(out, 0, 0, yt + 5.6, yt + 5.95, 0.16, 8, BRONZE, 0, 0.03);
  prism(out, 0, 0, yt + 5.95, yt + 6.2, 0.11, 8, GILT, 0, 0.11);
  const double built = yt + 6.2;
  const double K = HEIGHT / built;
  for (size_t i = start; i < out.positions.size(); i++) out.positions[i] *= K;
}

}  // namespace lmt23_tea_pagoda_ts
}  // namespace geo
