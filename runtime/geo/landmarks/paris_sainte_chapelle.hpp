// landmarks/paris/sainte-chapelle.ts — the Sainte-Chapelle. Line-by-line; `// sainte-chapelle.ts:N`.
#pragma once
#include "kit.hpp"
#include "../js_trig.hpp"

namespace geo {

inline void sainteChapelle(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#cdc3ad");
  const Rgb deep = shade(stone, 0.82);
  const Rgb glass{0.17, 0.17, 0.3};
  const Rgb lead = hex("#6f7b83");
  const Rgb gold{0.84, 0.66, 0.26};
  const double L = std::min(std::max(fit.hz, 16.0), 20.0);                                 // :31
  const double W = std::min(std::max(fit.hx, 7.5), 9.0);
  const double zf = -L;
  const double zApse = L - W;
  const double eaves = 30;
  const int bays = 4;

  block(out, -W, W, zf + 3, zApse, 0, 9, stone);                                           // :39
  block(out, -W - 0.2, W + 0.2, zf + 3, zApse, 9, 10, deep);
  const double bayLen = (zApse - (zf + 3)) / bays;
  for (double sx : {-1.0, 1.0}) {
    MeshBuilder side;
    for (int b = 0; b < bays; b++) {
      const double t = sx * ((zf + 3) + (b + 0.5) * bayLen);
      pointedPane(side, -0.05, t, 10.5, bayLen - 1.2, eaves - 12, deep);
      pointedPane(side, -0.08, t, 11, bayLen - 1.8, eaves - 13, glass);
      for (double u : {-0.25, 0.0, 0.25}) beam(side, {t + u * (bayLen - 1.8), 11, -0.14}, {t + u * (bayLen - 1.8), eaves - 3.5, -0.14}, 0.07, stone);
      for (double y : {15.5, 20.0, 24.0}) beam(side, {t - (bayLen - 1.8) / 2, y, -0.14}, {t + (bayLen - 1.8) / 2, y, -0.14}, 0.05, stone);
    }
    block(out, sx > 0 ? W - 0.6 : -W, sx > 0 ? W : -W + 0.6, zf + 3, zApse, 10, eaves, stone);
    placed(out, side, sx > 0 ? -M_PI / 2 : M_PI / 2, sx * W, 0);
    for (int b = 0; b <= bays; b++) {
      const double z = (zf + 3) + b * bayLen;
      block(out, sx * W - (sx > 0 ? 0 : 1.6), sx * W + (sx > 0 ? 1.6 : 0), z - 0.6, z + 0.6, 0, eaves - 1, stone);
      pinnacle(out, sx * (W + 0.8), z, eaves - 1, 5.5, 1.0, stone);
    }
  }
  block(out, -W - 0.3, W + 0.3, zf + 3, zApse, eaves, eaves + 0.9, shade(stone, 1.03));    // :64

  const int facets = 7;                                                                    // :67
  for (int i = 0; i < facets; i++) {
    const double a0 = -M_PI / 2 + ((double)i / facets) * M_PI;
    const double a1 = -M_PI / 2 + ((double)(i + 1) / facets) * M_PI;
    const double am = (a0 + a1) / 2;
    const double x0 = jsSin(a0) * W;
    const double z0 = zApse + jsCos(a0) * W;
    const double x1 = jsSin(a1) * W;
    const double z1 = zApse + jsCos(a1) * W;
    const double nx = jsSin(am);
    const double nz = jsCos(am);
    out.quad({{{x0, 0, z0}, {x1, 0, z1}, {x1, eaves, z1}, {x0, eaves, z0}}}, {nx, 0, nz}, UVQ, stone, FIXED);
    MeshBuilder w;
    const double fw = jsHypot({x1 - x0, z1 - z0}) - 1.2;
    pointedPane(w, -0.1, 0, 10.5, fw, eaves - 12, glass);
    for (double u : {-0.17, 0.17}) beam(w, {u * fw, 10.5, -0.16}, {u * fw, eaves - 3.5, -0.16}, 0.06, stone);
    for (double y : {15.5, 20.0, 24.0}) beam(w, {-fw / 2, y, -0.16}, {fw / 2, y, -0.16}, 0.05, stone);
    const double r = W * jsCos(M_PI / (2 * facets));
    placed(out, w, am + M_PI, nx * r, zApse + nz * r);
    const double bx = jsSin(a1) * (W + 0.8);
    const double bz = zApse + jsCos(a1) * (W + 0.8);
    if (i < facets - 1) {
      box(out, bx, (eaves - 1) / 2, bz, 0.6, (eaves - 1) / 2, 0.6, stone, FIXED);
      pinnacle(out, bx, bz, eaves - 1, 5.5, 1.0, stone);
    }
  }
  prism(out, 0, zApse, eaves, eaves + 0.9, W + 0.3, facets * 2, shade(stone, 1.03), FIXED);

  const double ridge = eaves + 13;                                                         // :96
  for (double sx : {-1.0, 1.0})
    out.quad({{{sx * W, eaves + 0.9, zf + 3}, {sx * W, eaves + 0.9, zApse}, {0, ridge, zApse}, {0, ridge, zf + 3}}}, {sx * 0.85, 0.53, 0}, UVQ, lead, FIXED);
  prism(out, 0, zApse, eaves + 0.9, ridge, W, facets * 2, lead, FIXED, 0.05);
  for (double z = zf + 3.4; z < zApse; z += 0.8) box(out, 0, ridge + 0.35, z, 0.05, 0.35, 0.05, gold, FIXED);
  block(out, -0.08, 0.08, zf + 3, zApse, ridge - 0.05, ridge + 0.1, gold);

  const double zs = (zf + 3 + zApse) / 2 + 2;                                              // :105
  prism(out, 0, zs, ridge - 3, ridge + 3, 1.9, 8, lead, FIXED, 1.6);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    prism(out, jsSin(a) * 1.7, zs + jsCos(a) * 1.7, ridge + 3, ridge + 7, 0.25, 4, lead, FIXED, 0.03);
  }
  prism(out, 0, zs, ridge + 3, ridge + 4, 1.6, 8, gold, FIXED, 1.5);
  prism(out, 0, zs, ridge + 4, 75, 1.5, 8, lead, FIXED, 0.05);
  prism(out, 0, zs, 74, 75.5, 0.12, 4, gold, FIXED, 0.02);

  MeshBuilder f;                                                                           // :115
  block(f, -W + 0.8, W - 0.8, -3, 0, 0, 16, stone);
  block(f, -W + 0.6, W - 0.6, -3.3, 0, 16, 17, deep);
  for (double x : {-4.0, 0.0, 4.0}) {
    pointedPane(f, -3.05, x, 0.4, 3, 7.5, shade(stone, 0.55));
    pointedPane(f, -3.05, x, 9, 3, 6.5, shade(stone, 0.55));
    f.quad({{{x - 2, 7.6, -3.1}, {x + 2, 7.6, -3.1}, {x, 10.6, -3.1}, {x, 10.6, -3.1}}}, {0, 0, -1}, UVQ, shade(stone, 1.04), FIXED);
    prism(f, x + 2, -3.1, 7, 9.2, 0.2, 4, shade(stone, 1.04), FIXED, 0.02);
  }
  block(f, -W, W, -0.2, 0, 17, eaves + 0.9, stone);
  const double rose = 5.4;
  for (int i = 0; i < 24; i++) {
    const double a0 = ((double)i / 24) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 24) * M_PI * 2;
    const double cy = 23.5;
    const double R0 = rose;
    const double R1 = rose + 0.7;
    f.quad({{{jsCos(a0) * R1, cy + jsSin(a0) * R1, -0.3}, {jsCos(a0) * R0, cy + jsSin(a0) * R0, -0.3},
             {jsCos(a1) * R0, cy + jsSin(a1) * R0, -0.3}, {jsCos(a1) * R1, cy + jsSin(a1) * R1, -0.3}}}, {0, 0, -1}, UVQ, deep, FIXED);
  }
  for (int i = 0; i < 24; i++) {
    const double a0 = ((double)i / 24) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 24) * M_PI * 2;
    const double cy = 23.5;
    f.quad({{{jsCos(a1) * rose, cy + jsSin(a1) * rose, -0.4}, {jsCos(a0) * rose, cy + jsSin(a0) * rose, -0.4}, {0, cy, -0.4}, {0, cy, -0.4}}},
           {0, 0, -1}, UVQ, glass, FIXED);
    if (i % 2 == 0) beam(f, {jsCos(a0) * 0.9, cy + jsSin(a0) * 0.9, -0.45}, {jsCos(a0) * rose, cy + jsSin(a0) * rose, -0.45}, 0.07, stone);
    beam(f, {jsCos(a0) * rose * 0.5, cy + jsSin(a0) * rose * 0.5, -0.45}, {jsCos(a1) * rose * 0.5, cy + jsSin(a1) * rose * 0.5, -0.45}, 0.07, stone);
    beam(f, {jsCos(a0) * 0.9, cy + jsSin(a0) * 0.9, -0.45}, {jsCos(a1) * 0.9, cy + jsSin(a1) * 0.9, -0.45}, 0.08, stone);
  }
  const double yG = eaves + 0.9;                                                           // :149
  const double hG = 12.6;
  f.quad({{{-W, yG, -0.2}, {W, yG, -0.2}, {0, yG + hG, -0.2}, {0, yG + hG, -0.2}}}, {0, 0, -1}, UVQ, stone, FIXED);
  for (double s : {-1.0, 1.0}) {
    beam(f, {s * (W + 0.1), yG - 0.1, -0.35}, {0, yG + hG + 0.2, -0.35}, 0.26, shade(stone, 1.05));
    for (int i = 1; i < 7; i++) {
      const double t = i / 7.0;
      const double x = s * (W + 0.1) * (1 - t), y = yG - 0.1 + (hG + 0.3) * t;
      prism(f, x + s * 0.2, -0.35, y + 0.15, y + 0.85, 0.14, 4, shade(stone, 1.05), FIXED, 0.02);
    }
  }
  prism(f, 0, -0.35, yG + hG + 0.2, yG + hG + 2, 0.18, 4, shade(stone, 1.05), FIXED, 0.02);
  pointedPane(f, -0.26, 0, eaves + 2.8, 2.4, 4, glass);
  for (double sx : {-1.0, 1.0}) {
    prism(f, sx * (W - 0.4), -0.6, 0, eaves + 3, 1.3, 8, stone, FIXED);
    prism(f, sx * (W - 0.4), -0.6, eaves + 3, eaves + 4, 1.45, 8, deep, FIXED);
    prism(f, sx * (W - 0.4), -0.6, eaves + 4, eaves + 12, 1.3, 8, stone, FIXED, 0.05);
  }
  placed(out, f, 0, 0, zf + 3);
}

}  // namespace geo
