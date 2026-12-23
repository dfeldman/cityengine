// paris_fountains_fine.hpp — PORT-ONLY: fountains whose TypeScript builders were a few hundred triangles, drawn properly while the game builds (fkit::on()): the Innocents and the group of the Observatoire.
#pragma once
#include <cmath>
#include "fountain_kit.hpp"
#include "models.hpp"
namespace geo {
namespace fine_fountains {
using turned::V;
inline V v3(const Rgb& c) { return {c[0], c[1], c[2]}; }
TUNE(double, INNO_ARCH, 2.25);     // half the width of the Innocents' four arches
/** Fontaine des Innocents (Goujon 1549, moved 1788, on its steps since 1858): an open square pavilion, an arch in each side between pairs of fluted pilasters with a nymph between them, attic, pediment, scaled lead dome; a vase with
    its jet inside, and the water down the steps (the veils over the steps come from paris-fountains.json) */
inline void innocents(MeshBuilder& o) {
  const Rgb S = hex("#e3dac6"); const V s = v3(S), pale = v3(shade(S, 1.04)), low = v3(shade(S, 0.9)), lead{0.36, 0.4, 0.4}; const double b0 = 2.2, W = 5.2, D = 1.7, A = INNO_ARCH, Y = b0 + 1.0, spring = Y + 4.4, top = b0 + 9; const auto UV = std::array<V2, 4>{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
  for (int i = 0; i < 4; i++) {   // each step: a round-nosed kerb, a film of water on its tread
    const double r = 9 - i * 1.4, y1 = (i + 1) * 0.55; const Ring q{{-r, -r}, {r, -r}, {r, r}, {-r, r}}; fkit::band(o, q, 0, i * 0.55, 0, y1 - 0.16, shade(S, 0.66), 0); fkit::band(o, q, 0, y1 - 0.16, 0.07, y1 - 0.1, shade(S, 0.72), 0); fkit::band(o, q, 0.07, y1 - 0.1, 0.03, y1, shade(S, 0.8), 0);
    block(o, -r - 0.02, r + 0.02, -r - 0.02, r + 0.02, y1 - 0.02, y1, shade(S, 0.8)); if (i < 3) { const double e = r - 0.05; o.water.push_back(water::poolF({{-e, -e}, {e, -e}, {e, e}, {-e, e}}, y1 + 0.02, {0.16, 0.2, 0.18})); }
  }
  block(o, -W - 0.3, W + 0.3, -W - 0.3, W + 0.3, b0, b0 + 0.35, shade(S, 0.95)); block(o, -W - 0.12, W + 0.12, -W - 0.12, W + 0.12, b0 + 0.35, b0 + 0.5, shade(S, 1.02));
  for (int k = 0; k < 4; k++) {
    MeshBuilder f; const double z0 = -W, z1 = -W + D; const Rgb in = shade(S, 0.86);
    for (double e : {-1.0, 1.0}) {
      const double a = e < 0 ? -W : A, b = e < 0 ? -A : W; block(f, a, b, z0, z1, b0 + 0.5, spring, S); block(f, a - 0.04, b + 0.04, z0 - 0.1, z1, b0 + 0.5, Y + 0.1, shade(S, 0.97)); block(f, a - 0.02, b + 0.02, z0 - 0.14, z1, Y + 0.1, Y + 0.2, S);
      for (double u : {A + 0.42, W - 0.42}) {   // the pilasters: fluted, with base and leafy capital
        const double x = e * u; block(f, x - 0.34, x + 0.34, z0 - 0.17, z0, Y + 0.2, Y + 0.34, S); block(f, x - 0.27, x + 0.27, z0 - 0.09, z0, Y + 0.34, top - 1.0, S); for (int j = 0; j < 5; j++) block(f, x - 0.25 + j * 0.11, x - 0.19 + j * 0.11, z0 - 0.13, z0 - 0.09, Y + 0.45, top - 1.1, shade(S, 1.03));
        for (int j = 0; j < 4; j++) for (int l = 0; l < 2; l++) turned::ball(f, x - 0.24 + j * 0.16, top - 0.88 + l * 0.22, z0 - 0.13 - l * 0.03, 0.075, 0.15, 0.07, pale, 0, 8); block(f, x - 0.36, x + 0.36, z0 - 0.2, z0, top - 0.52, top - 0.42, S); }
      const double m = e * (A + W) / 2; block(f, m - 0.52, m + 0.52, z0 - 0.02, z0, Y + 0.45, top - 1.15, shade(S, 0.93)); turned::draped(f, m, Y + 0.7, z0 - 0.08, 3.3, M_PI + e * 0.12, pale, 0, e < 0 ? 2 : 0, 18);   // the nymph with her urn
      turned::lathe(f, m + e * 0.36, z0 - 0.16, {{0.09, Y + 1.9}, {0.15, Y + 2.05}, {0.17, Y + 2.25}, {0.09, Y + 2.42}, {0.12, Y + 2.48}, {0, Y + 2.48}}, 12, pale);
      turned::ball(f, e * 1.75, spring + 2.2, z0 - 0.03, 0.5, 0.26, 0.12, pale, 0, 10); turned::ball(f, e * 1.2, spring + 2.5, z0 - 0.04, 0.18, 0.2, 0.12, pale, 0, 8);   // the Fame in the spandrel
    }
    const int N = 18; for (int i = 0; i < N; i++) {   // the arch: face, back, soffit and its moulded ring
      const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N, x0 = -std::cos(a0) * A, x1 = -std::cos(a1) * A, y0 = spring + std::sin(a0) * A, y1 = spring + std::sin(a1) * A;
      f.quad({V3{x0, y0, z0}, V3{x1, y1, z0}, V3{x1, top, z0}, V3{x0, top, z0}}, {0, 0, -1}, UV, S, 0); f.quad({V3{x0, y0, z1}, V3{x1, y1, z1}, V3{x1, top, z1}, V3{x0, top, z1}}, {0, 0, 1}, UV, in, 0);
      f.quad({V3{x0, y0, z0}, V3{x1, y1, z0}, V3{x1, y1, z1}, V3{x0, y0, z1}}, {(x0 + x1) / -2 / A, -std::sin((a0 + a1) / 2), 0}, UV, in, 0);
      const double R = A + 0.34; const V3 p{x0, y0, z0 - 0.09}, q{x1, y1, z0 - 0.09}, r{-std::cos(a1) * R, spring + std::sin(a1) * R, z0 - 0.09}, t{-std::cos(a0) * R, spring + std::sin(a0) * R, z0 - 0.09}; f.quad({p, q, r, t}, {0, 0, -1}, UV, shade(S, 1.05), 0);
      f.quad({t, r, V3{r[0], r[1], z0}, V3{t[0], t[1], z0}}, {-std::cos((a0 + a1) / 2), std::sin((a0 + a1) / 2), 0}, UV, S, 0); f.quad({p, q, V3{x1, y1, z0}, V3{x0, y0, z0}}, {std::cos((a0 + a1) / 2), -std::sin((a0 + a1) / 2), 0}, UV, S, 0);
    }
    for (double x : {-W + (W - A) / 2, W - (W - A) / 2}) block(f, x - (W - A) / 2, x + (W - A) / 2, z0, z1, spring, top, S);
    block(f, -0.2, 0.2, z0 - 0.22, z0, spring + A - 0.05, top - 0.42, shade(S, 1.04));
    const double c[][3] = {{0.2, 0, 0.35}, {0.12, 0.35, 0.8}, {0.3, 0.8, 0.95}, {0.5, 0.95, 1.12}, {0.12, 1.12, 2.0}, {0.32, 2.0, 2.18}};   // entablature and attic
    for (const auto& q : c) block(f, -W - q[0], W + q[0], z0 - q[0], z1, top - 0.42 + q[1], top - 0.42 + q[2], S);
    for (int i = 0; i < 26; i++) block(f, -W + 0.1 + i * 0.41, -W + 0.3 + i * 0.41, z0 - 0.26, z0 - 0.12, top + 0.26, top + 0.38, S);
    block(f, -2.6, 2.6, z0 - 0.16, z0 - 0.1, top + 0.82, top + 1.46, shade(S, 0.92)); for (int i = 0; i < 5; i++) turned::ball(f, -2 + i, top + 1.12, z0 - 0.17, 0.42, 0.22, 0.09, pale, 0, 8);   // the sea-gods' relief
    const double py = top + 1.76, ph = 1.35, pw = W + 0.32; f.quad({V3{-pw, py, z0 - 0.1}, V3{pw, py, z0 - 0.1}, V3{0, py + ph, z0 - 0.1}, V3{0, py + ph, z0 - 0.1}}, {0, 0, -1}, UV, S, 0);
    for (double e : {-1.0, 1.0}) { const V3 n{e * ph, pw, 0}; f.quad({V3{e * pw, py, z0 - 0.36}, V3{0, py + ph, z0 - 0.36}, V3{0, py + ph + 0.2, z0 - 0.36}, V3{e * pw, py + 0.2, z0 - 0.36}}, {0, 0, -1}, UV, shade(S, 1.03), 0); f.quad({V3{e * pw, py + 0.2, z0 - 0.36}, V3{0, py + ph + 0.2, z0 - 0.36}, V3{0, py + ph + 0.2, 0}, V3{e * pw, py + 0.2, 0}}, n, UV, shade(S, 0.9), 0);
      f.quad({V3{e * pw, py, z0 - 0.36}, V3{0, py + ph, z0 - 0.36}, V3{0, py + ph, z0 - 0.1}, V3{e * pw, py, z0 - 0.1}}, {-n[0], -n[1], 0}, UV, S, 0); }
    turned::ball(f, 0, py + 0.52, z0 - 0.12, 0.62, 0.34, 0.12, pale, 0, 10);
    placed(o, f, k * M_PI / 2, 0, 0);
  }
  turned::lathe(o, 0, 0, {{4.3, top + 2.3}, {4.3, top + 2.75}, {4.45, top + 2.8}, {4.45, top + 2.92}, {4.2, top + 2.95}, {4.05, top + 3.5}, {3.6, top + 4.2}, {2.85, top + 4.85}, {1.85, top + 5.35}, {0.8, top + 5.62}, {0.5, top + 5.68}}, 48, lead, surfaceTag("metal"), 24, 0.02);
  turned::lathe(o, 0, 0, {{0.5, top + 5.6}, {0.55, top + 5.75}, {0.3, top + 5.85}, {0.36, top + 6.05}, {0.2, top + 6.3}, {0.05, top + 6.6}, {0, top + 6.6}}, 16, low);
  turned::lathe(o, 0, 0, {{0.9, b0 + 0.5}, {0.9, b0 + 0.7}, {0.42, b0 + 0.85}, {0.3, b0 + 1.2}, {0.34, b0 + 1.7}, {0.7, b0 + 1.95}, {1.45, b0 + 2.2}, {1.62, b0 + 2.42}, {1.68, b0 + 2.55}, {1.5, b0 + 2.55}, {1.4, b0 + 2.4}}, 36, low, 0, 18, 0.04);   // the vase
  Ring c; for (int i = 0; i < 28; i++) c.push_back({std::sin(i * turned::TAU / 28) * 1.5, std::cos(i * turned::TAU / 28) * 1.5}); o.water.push_back(water::poolF(c, b0 + 2.5, {0.15, 0.2, 0.19})); fkit::gush(o, 0, b0 + 2.5, 0, 1.5, 0.05, b0 + 2.5, 0.9);
  for (P2& p : c) { p.x *= 1.13; p.z *= 1.13; } fkit::veil(o, c, b0 + 0.52, b0 + 2.52);
}
/** a horse with a fish's tail rearing at (x, z), looking to the middle: Fremiet's eight at the Observatoire */
inline void seaHorse(MeshBuilder& o, double x, double y, double z, double h, double yaw, const V& c, double tag) {
  const double s = std::sin(yaw), t = std::cos(yaw); const auto at = [&](double a, double b, double f) { return V{x + (a * t + f * s) * h, y + b * h, z + (-a * s + f * t) * h}; };
  turned::rod(o, {at(0, 0.12, -0.75), at(0, 0.02, -0.5), at(0, 0.12, -0.25), at(0, 0.36, -0.02), at(0, 0.6, 0.14), at(0, 0.74, 0.17)}, 0.06 * h, 0.12 * h, 12, c, tag, 0.1 * h);
  turned::rod(o, {at(0, 0.64, 0.12), at(0, 0.84, 0.16), at(0, 1.0, 0.24), at(0, 1.06, 0.34)}, 0.15 * h, 0.075 * h, 10, c, tag); turned::rod(o, {at(0, 1.07, 0.3), at(0, 1.02, 0.42), at(0, 0.93, 0.54)}, 0.085 * h, 0.05 * h, 9, c, tag, 0.01 * h);
  for (int i = 0; i < 6; i++) { const V m = at(0, 0.7 + i * 0.07, 0.02 + i * i * 0.007); turned::ball(o, m[0], m[1], m[2], 0.03 * h, 0.07 * h, 0.06 * h, c, tag, 6); }
  for (double e : {-1.0, 1.0}) { turned::rod(o, {at(e * 0.05, 1.08, 0.29), at(e * 0.07, 1.18, 0.28)}, 0.028 * h, 0.006 * h, 6, c, tag); const double u = e > 0 ? 0.12 : 0; turned::rod(o, {at(e * 0.11, 0.6, 0.2), at(e * 0.14, 0.62 + u, 0.42), at(e * 0.13, 0.42 + u, 0.52), at(e * 0.13, 0.36 + u, 0.46)}, 0.075 * h, 0.035 * h, 7, c, tag);
    turned::rod(o, {at(0, 0.12, -0.74), at(e * 0.12, 0.32, -0.86), at(e * 0.3, 0.46, -0.88)}, 0.05 * h, 0.012 * h, 7, c, tag, 0.03 * h); }
}
/** the middle of the Observatoire's fountain (Davioud; Carpeaux's Four Parts of the World, Legrain's sphere, Fremiet's horses and turtles, 1874), on the ground at 0 */
inline void observatoire(MeshBuilder& o, const Rgb& stone, bool group = true) {
  const V B{0.17, 0.27, 0.21}, BD{0.11, 0.17, 0.14}, s = v3(stone), sl = v3(shade(stone, 0.8)); const double MT = surfaceTag("copper");
  turned::lathe(o, 0, 0, {{4.1, -0.3}, {4.1, 0.55}, {3.9, 0.66}, {3.6, 0.7}, {3.5, 0.9}, {2.7, 1.25}, {2.5, 1.5}, {2.3, 1.58}, {2.3, 1.8}}, 48, sl, 0, 8, 0.1); turned::lathe(o, 0, 0, {{2.3, 1.8}, {2.0, 1.9}, {1.75, 2.1}, {1.62, 2.4}, {1.55, 3.7}, {1.6, 3.95}, {1.78, 4.05}, {1.95, 4.2}, {2.0, 4.35}, {1.9, 4.45}, {1.7, 4.5}, {0, 4.5}}, 48, s);
  for (int i = 0; i < 8; i++) { const double a = i * M_PI / 4 + 0.2, b = a + M_PI / 4; turned::rod(o, {{std::sin(a) * 1.68, 3.7, std::cos(a) * 1.68}, {std::sin(a + 0.39) * 1.72, 3.35, std::cos(a + 0.39) * 1.72}, {std::sin(b) * 1.68, 3.7, std::cos(b) * 1.68}}, 0.07, 0.07, 8, B, MT, 0.05); turned::ball(o, std::sin(a) * 1.7, 3.74, std::cos(a) * 1.7, 0.13, 0.13, 0.13, B, MT, 8); }   // the bronze garland
  const double y0 = 4.5, cy = 9.3, cr = 1.2;
  if (group) for (int k = 0; k < 4; k++) { const double a = k * M_PI / 2 + M_PI / 4; turned::draped(o, std::sin(a) * 0.78, y0, std::cos(a) * 0.78, 3.3, a + 0.45, B, MT, 1, 20); turned::ball(o, std::sin(a) * 0.75, y0 + 0.1, std::cos(a) * 0.75, 0.7, 0.16, 0.7, BD, MT, 10); }
  const auto hoop = [&](double R, double r, double tiltX, double tiltZ, const V& c) { std::vector<V> q; for (int i = 0; i <= 36; i++) { const double a = i * turned::TAU / 36; V p{std::cos(a) * R, 0, std::sin(a) * R}; const double y = p[2] * std::sin(tiltX), z = p[2] * std::cos(tiltX); q.push_back({p[0] * std::cos(tiltZ) - y * std::sin(tiltZ), cy + p[0] * std::sin(tiltZ) + y * std::cos(tiltZ), z}); } turned::rod(o, q, r, r, 7, c, MT); };
  hoop(cr, 0.055, M_PI / 2, 0, B); hoop(cr, 0.055, M_PI / 2, M_PI / 2, B); hoop(cr * 0.985, 0.045, 0, 0.1, B); for (double d : {-0.09, 0.0, 0.09}) hoop(cr + 0.05, 0.055, 0.41 + d, 0.2, d == 0 ? BD : B); turned::ball(o, 0, cy, 0, 0.42, 0.42, 0.42, B, MT, 20); turned::rod(o, {{0, cy - cr, 0}, {0, cy + cr + 0.35, 0}}, 0.03, 0.02, 7, B, MT);
  for (int k = 0; k < 8; k++) {
    const double a = k * M_PI / 4, u = std::sin(a), v = std::cos(a), t = a + M_PI / 8, p = std::sin(t), q = std::cos(t); seaHorse(o, u * 5.2, 0.15, v * 5.2, 2.5, a + M_PI + (k % 2 ? 2.5 : -2.5), B, MT);   // in pairs, heads turned outwards
    const auto R = [&](double r, double y) { return V{p * r, y, q * r}; }; turned::ball(o, p * 6.9, 0.5, q * 6.9, 0.55, 0.3, 0.55, BD, MT, 12); turned::rod(o, {R(6.5, 0.52), R(6.2, 0.62), R(6.02, 0.74)}, 0.11, 0.08, 8, BD, MT);   // the turtles, spitting at the group
    for (double e : {-0.55, 0.55}) turned::rod(o, {R(6.75, 0.4), {p * 6.6 + q * e * 1.1, 0.36, q * 6.6 - p * e * 1.1}}, 0.1, 0.05, 6, BD, MT);
    fkit::spray(o, {p * 5.98, 0.8, q * 5.98}, {p * 3.2, 0.95, q * 3.2}, 1.5, 0.035); fkit::spray(o, {u * 4.0, 0.7, v * 4.0}, {u * 5.0, 0.3, v * 5.0}, 0.25, 0.03); o.water.push_back(water::splashF({u * 4.6, 0.33, v * 4.6}, 0.9));
  }
  Ring c; for (int i = 0; i < 32; i++) { const double a = i * turned::TAU / 32; c.push_back({std::sin(a) * 3.85, std::cos(a) * 3.85}); } fkit::veil(o, c, 0.3, 0.68);
}
}  // namespace fine_fountains
}  // namespace geo
