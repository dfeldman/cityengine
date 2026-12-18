// landmarks/sf/art.ts — the nine builders sf_art.hpp (paintedHeart) leaves out: vaillancourtFountain, cupidsSpan,
// asawaMermaidFountain, redwoodParkBronzes, languageOfTheBirds, francisScottKeyCanopy, stevensonMemorial, bankersHeart,
// dandelionFountain. Line-by-line; `// art.ts:N` tags. The MeshBuilder.water side channel (pools, sheets, jets, splashes) is filled
// (water::*F); standOnHighest lifts the vertices, the water and the skirt, as the TS does.
// (mlkWaterfall is yerba-buena.ts.) File-local names in geo::sf_art_pieces_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "golden_gate.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_art_pieces_ts {

constexpr Rgb CONCRETE{0.62, 0.6, 0.56};  // art.ts:27
constexpr Rgb GRANITE{0.42, 0.4, 0.38};  // art.ts:28
constexpr Rgb GRANITE_DK{0.3, 0.29, 0.28};  // art.ts:29
constexpr Rgb BRONZE{0.32, 0.26, 0.16};  // art.ts:30
constexpr Rgb BRONZE_LT{0.42, 0.35, 0.22};  // art.ts:31
constexpr Rgb WATER{0.42, 0.58, 0.62};  // art.ts:32

// art.ts:41 disc — a flat disc or ring in the x-z plane at height y
inline void disc(MeshBuilder& out, double cx, double y, double cz, double r0, double r1, const Rgb& c, int n = 24, double tag = 0) {
  r0 = jsMax(r0, 0.02);
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    auto P = [&](double a, double r) -> V3 { return {cx + jsCos(a) * r, y, cz + jsSin(a) * r}; };  // :45
    out.quad({{P(a0, r0), P(a0, r1), P(a1, r1), P(a1, r0)}}, {0, 1, 0}, UVQ, c, tag);
  }
}

// art.ts:52 basin — a shallow round basin: a low outer wall and a flat water surface inside it
inline void basin(MeshBuilder& out, double cx, double cz, double r, double wallH, const Rgb& c, double tag) {
  prism(out, cx, cz, 0, wallH, r, 28, c, tag, r * 1.05);
  disc(out, cx, wallH * 0.7, cz, 0, r * 0.97, WATER, 28);
}

// art.ts:131 standOnHighest — lifts everything built since v0 onto the highest ground round the rim, with a skirt (and the water list from w0)
inline void standOnHighest(MeshBuilder& out, const Fit& fit, double r, size_t v0, size_t w0, const Rgb& skirt, double tag, double over) {
  const auto& g = fit.groundAt;
  if (!g) return;
  double lift = g(0, 0);
  for (int k = 0; k < 16; k++) { const double a = ((double)k / 16) * M_PI * 2; lift = jsMax(lift, g(jsCos(a) * r, jsSin(a) * r)); }  // :135
  if (lift <= 0.02) return;
  for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += lift;
  water::liftFrom(out.water, w0, lift);  // :143
  prism(out, 0, 0, -0.3, lift - 0.3, r + over, 32, skirt, tag, r + over, false);
}

// art.ts:61 vaillancourtFountain
inline void vaillancourtFountain(MeshBuilder& out, const Fit& fit) {
  const double CONC_TAG = surfaceTag("concrete");
  const double basinR = 9;
  const size_t v0 = out.positions.size(), w0 = out.water.size();
  disc(out, 0, 0, 0, 0, basinR, {0.55, 0.53, 0.5}, 32, CONC_TAG);
  prism(out, 0, 0, -0.3, 0.4, basinR, 32, {0.5, 0.48, 0.45}, CONC_TAG, basinR + 0.4, false);  // :66
  const double s = 1.1;  // :69
  auto tube = [&](const V3& a, const V3& b) {  // :71
    const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
    const double L = jsOr1(jsHypot({dx, dy, dz}));
    const double heading = jsAtan2(dz, dx);
    const double mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2, mz = (a[2] + b[2]) / 2;
    if (std::fabs(dy) > jsHypot({dx, dz}) * 1.5) {
      box(out, mx, my, mz, s, std::fabs(dy) / 2, s, CONCRETE, CONC_TAG);
    } else {
      boxAlong(out, mx, my, mz, L / 2, s, s, heading, CONCRETE, CONC_TAG);
    }
  };
  const std::vector<std::pair<V3, V3>> members = {  // :91
    {{-4, 0.5, -3}, {-4, 6.5, -3}}, {{4, 0.5, 3}, {4, 9, 3}}, {{-3, 0.5, 4}, {-3, 5, 4}}, {{3.5, 0.5, -4}, {3.5, 7.5, -4}},
    {{0, 0.5, 0}, {0, 11.5, 0}},
    {{-4, 6.5, -3}, {4, 6.5, 3}}, {{-4, 6.5, -3}, {0, 6.5, 3.5}}, {{4, 9, 3}, {0, 9, -3.5}},
    {{-3, 5, 4}, {3, 5, -4}}, {{3.5, 7.5, -4}, {-2.5, 7.5, 4}}, {{0, 11.5, 0}, {4, 9, 3}}, {{0, 11.5, 0}, {-4, 6.5, -3}},
    {{-4, 3, -3}, {4, 3, 3}}, {{-3, 8, 4}, {3.5, 8, -4}}, {{4, 4.5, 3}, {-3, 4.5, 4}}, {{-4, 10, -3}, {0, 10, 0}},
    {{0, 2, -5}, {0, 2, 5}}, {{-5, 4, 0}, {5, 4, 0}},
  };
  for (const auto& m : members) tube(m.first, m.second);
  const double ups[5][2] = {{-4, -3}, {4, 3}, {-3, 4}, {3.5, -4}, {0, 0}};  // :103
  for (const auto& u : ups) box(out, u[0], 0.3, u[1], s * 1.1, 0.5, s * 1.1, CONCRETE, CONC_TAG);
  {  // :107-124 the pool, the falls out of the tube mouths, the arcing jets and the splash
    std::vector<P2> pool;
    for (int k = 0; k < 32; k++) { const double a = (k / 32.0) * M_PI * 2; pool.push_back({jsCos(a) * basinR * 0.94, jsSin(a) * basinR * 0.94}); }
    out.water.push_back(water::poolF(pool, 0.3, {0.24, 0.34, 0.36}));
    struct Fl { V3 a, b; double drop; };
    const Fl falls[6] = {{{-4.9, 6.5, -3.6}, {-4.3, 6.5, -2.0}, 6.3}, {{4.9, 9, 3.6}, {4.2, 9, 2.0}, 8.8}, {{-0.8, 5, 4.9}, {0.9, 5, 4.9}, 4.8},
                         {{4.9, 4, -0.8}, {4.9, 4, 0.8}, 3.8}, {{-0.8, 2, -5.9}, {0.8, 2, -5.9}, 1.8}, {{-5.9, 4, 0.8}, {-5.9, 4, -0.8}, 3.8}};
    for (const Fl& f : falls) {
      out.water.push_back(water::sheetF(f.a, f.b, 1.4, f.drop));
      out.water.push_back(water::splashF({(f.a[0] + f.b[0]) / 2 * 1.15, 0.22, (f.a[2] + f.b[2]) / 2 * 1.15}, 1.4));
    }
    const double jets[4][5] = {{0, 11.6, 0, 2.2, -1.5}, {3.5, 7.6, -4, -1.2, 2.0}, {-3, 8.2, 4, 1.6, -1.2}, {0, 10.2, -0.5, -2.4, 0.4}};
    for (const auto& j : jets) out.water.push_back(water::jetF({j[0], j[1], j[2]}, {j[3], 1.5, j[4]}, 0.25, 0.5));
    out.water.push_back(water::splashF({0, 0.22, 0}, 3.5));
  }
  standOnHighest(out, fit, basinR, v0, w0, {0.5, 0.48, 0.45}, CONC_TAG, 0.4);
}

// art.ts:161 cupidsSpan
inline void cupidsSpan(MeshBuilder& out, const Fit&) {
  const Rgb PINK{0.66, 0.16, 0.22};
  const Rgb YELLOW{0.85, 0.68, 0.2};
  const int segs = 14;
  const double R = 8.5;
  std::vector<V3> bowPts;
  for (int i = 0; i <= segs; i++) {  // :166
    const double t = (double)i / segs;
    const double ang = M_PI * 0.12 + t * M_PI * 0.76;
    bowPts.push_back({jsCos(ang) * R, 1.2 + jsSin(ang) * R, 0});
  }
  for (size_t i = 0; i + 1 < bowPts.size(); i++) gg::beam(out, bowPts[i], bowPts[i + 1], 0.35, 0.55, PINK);  // :172
  gg::beam(out, bowPts[0], bowPts[bowPts.size() - 1], 0.05, 0.05, {0.85, 0.83, 0.78}, false);  // :174
  const V3 nock{0, 9.2, 0.2};  // :177
  const V3 head{-6.5, -1.5, -3.2};
  gg::beam(out, nock, head, 0.22, 0.22, YELLOW);
  const V3 tipDir{head[0] - nock[0], head[1] - nock[1], head[2] - nock[2]};  // :181
  const double tl = jsOr1(jsHypot({tipDir[0], tipDir[1], tipDir[2]}));
  const V3 tip{head[0] + (tipDir[0] / tl) * 1.1, head[1] + (tipDir[1] / tl) * 1.1, head[2] + (tipDir[2] / tl) * 1.1};
  gg::beam(out, head, tip, 0.05, 0.45, {0.3, 0.28, 0.24});
  const V3 fBase{nock[0] + (head[0] - nock[0]) * 0.14, nock[1] + (head[1] - nock[1]) * 0.14, nock[2] + (head[2] - nock[2]) * 0.14};  // :185
  for (int s : {-1, 1}) gg::beam(out, fBase, {fBase[0] + s * 0.9, fBase[1] + 1.1, fBase[2] + s * 0.6}, 0.04, 0.5, PINK);
}

// art.ts:196 asawaMermaidFountain
inline void asawaMermaidFountain(MeshBuilder& out, const Fit& fit) {
  const double GRAN_TAG = surfaceTag("granite");
  const double r = 5.5;
  const size_t v0 = out.positions.size(), w0 = out.water.size();
  basin(out, 0, 0, r, 0.5, GRANITE, GRAN_TAG);
  prism(out, 0, 0, 0.55, 0.85, 1.6, 16, GRANITE, GRAN_TAG, 1.45);  // :202
  prism(out, 0, 0, 0.85, 1.05, 1.35, 16, GRANITE, GRAN_TAG, 1.1);
  standOnHighest(out, fit, r, v0, w0, GRANITE, GRAN_TAG, 0.3);
}

// art.ts:212 redwoodParkBronzes
inline void redwoodParkBronzes(MeshBuilder& out, const Fit&) {
  const double GRAN_TAG = surfaceTag("granite");
  basin(out, -1.6, -1.2, 1.3, 0.22, GRANITE_DK, GRAN_TAG);
  const double ds[3][2] = {{1.0, 0.2}, {0.3, 1.7}, {2.0, -0.6}};  // :215
  for (const auto& d : ds) disc(out, d[0], 0.03, d[1], 0, 0.5, {0.55, 0.65, 0.7}, 12);
}

// art.ts:430 languageOfTheBirds
inline void languageOfTheBirds(MeshBuilder& out, const Fit&) {
  const Rgb PAGE{0.95, 0.9, 0.72}, COVER{0.96, 0.92, 0.76};
  auto rnd = [](double i) -> double { const double x = jsSin(i * 91.7 + 13.1) * 43758.5453; return x - std::floor(x); };  // :432
  const int N = 26;
  for (int i = 0; i < N; i++) {
    const double a = rnd(i) * M_PI * 2, r = std::sqrt(rnd(i + 50));  // :436
    const double x = jsCos(a) * r * 11, z = jsSin(a) * r * 6;
    const double y = 6.2 + rnd(i + 100) * 5.5 + (x + 11) * 0.08;
    const double yaw = rnd(i + 150) * M_PI * 2, open = 0.35 + rnd(i + 200) * 0.6, roll = (rnd(i + 250) - 0.5) * 0.8;
    const double w = 0.42 + rnd(i + 300) * 0.12, d = 0.32;
    for (int s : {-1, 1}) {  // :442
      const double ang = s * open + roll;
      const double ux = jsCos(yaw), uz = jsSin(yaw);
      const double off = w / 2 * jsCos(ang), lift = w / 2 * jsSin(ang) * s;
      const double cx = x + ux * off * s, cz = z + uz * off * s, cy = y + lift;
      const double ex = ux * (w / 2) * jsCos(ang), ez = uz * (w / 2) * jsCos(ang), ey = (w / 2) * jsSin(ang) * s;
      const double vx = -uz * d, vz = ux * d;
      const V3 c0{cx - ex - vx, cy - ey, cz - ez - vz}, c1{cx + ex - vx, cy + ey, cz + ez - vz};
      const V3 c2{cx + ex + vx, cy + ey, cz + ez + vz}, c3{cx - ex + vx, cy - ey, cz - ez + vz};
      const double nx = -jsSin(ang) * s * ux, ny = jsCos(ang), nz = -jsSin(ang) * s * uz;
      out.quad({{c0, c1, c2, c3}}, {nx, ny, nz}, UVQ, PAGE, 0);
      auto dn = [](const V3& p) -> V3 { return {p[0], p[1] - 0.025, p[2]}; };  // :453
      out.quad({{dn(c3), dn(c2), dn(c1), dn(c0)}}, {-nx, -ny, -nz}, UVQ, COVER, 0);
    }
  }
}

// art.ts:463 francisScottKeyCanopy
inline void francisScottKeyCanopy(MeshBuilder& out, const Fit&) {
  const double GRAN_TAG = surfaceTag("granite");
  const double platH = 0.6;
  box(out, 0, platH / 2, 0, 3.2, platH / 2, 3.2, GRANITE, GRAN_TAG);
  const double colR = 0.32;
  const double colH = 4.2;
  const double cx = 2.1;
  const int sg[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  for (const auto& q : sg) {  // :471
    const double sx = q[0], sz = q[1];
    prism(out, sx * cx, sz * cx, platH, platH + colH, colR, 10, {0.86, 0.84, 0.78}, GRAN_TAG);
    box(out, sx * cx, platH + colH + 0.1, sz * cx, colR * 1.4, 0.12, colR * 1.4, {0.86, 0.84, 0.78}, GRAN_TAG);
  }
  const double entY = platH + colH + 0.3;
  const double ring[4][4] = {{cx, cx, -cx, cx}, {-cx, cx, -cx, -cx}, {-cx, -cx, cx, -cx}, {cx, -cx, cx, cx}};  // :477
  for (const auto& e : ring) {
    const double x0 = e[0], z0 = e[1], x1 = e[2], z1 = e[3];
    const double heading = jsAtan2(z1 - z0, x1 - x0);
    boxAlong(out, (x0 + x1) / 2, entY, (z0 + z1) / 2, cx, 0.25, 0.35, heading, {0.82, 0.8, 0.74}, GRAN_TAG);
  }
  prism(out, 0, 0, entY + 0.25, entY + 1.6, cx * 1.15, 12, {0.78, 0.76, 0.7}, GRAN_TAG, 0.15);  // :482
  box(out, 0, entY + 1.75, 0, 0.15, 0.15, 0.15, {0.7, 0.68, 0.62}, GRAN_TAG);
}

// art.ts:488 stevensonMemorial
inline void stevensonMemorial(MeshBuilder& out, const Fit&) {
  const double GRAN_TAG = surfaceTag("granite"), METAL_TAG = surfaceTag("metal");
  box(out, 0, 0.3, 0, 1.0, 0.3, 1.0, GRANITE_DK, GRAN_TAG);
  prism(out, 0, 0, 0.6, 3.6, 0.55, 8, GRANITE, GRAN_TAG, 0.4);
  box(out, 0, 3.75, 0, 0.5, 0.15, 0.5, GRANITE, GRAN_TAG);
  const double hy = 4.05;  // :494
  boxAlong(out, 0, hy, 0, 0.55, 0.12, 0.16, 0, BRONZE, METAL_TAG);
  gg::beam(out, {0, hy + 0.1, 0}, {0, hy + 0.75, 0}, 0.04, 0.04, BRONZE);
  struct S { double dz, w, h, yb; };
  const S sails[2] = {{0.02, 0.32, 0.35, hy + 0.2}, {-0.02, 0.24, 0.26, hy + 0.45}};
  for (const S& s : sails) boxAlong(out, s.dz * 4, s.yb + s.h / 2, s.dz, s.w, s.h / 2, 0.015, M_PI / 2, BRONZE_LT, METAL_TAG);  // :496
}

// art.ts:351 bankersHeart
inline void bankersHeart(MeshBuilder& out, const Fit&) {
  const double GRAN_TAG = surfaceTag("granite");
  const Rgb BLACK{0.07, 0.07, 0.08};
  box(out, 0, 0.15, 0, 3.2, 0.15, 2.4, {0.5, 0.49, 0.47}, GRAN_TAG);
  const int N = 7;
  for (int k = 0; k < N; k++) {  // :355
    const double t = (double)k / (N - 1);
    const double w = 2.6 * (1 - 0.35 * std::fabs(t - 0.35)), d = 1.6 * (1 - 0.3 * t), y0 = 0.3 + k * 0.62;
    MeshBuilder part;
    for (int i = 0; i < 12; i++) {  // :359
      const double a0 = ((double)i / 12) * M_PI * 2, a1 = ((double)(i + 1) / 12) * M_PI * 2;
      const double p0[2] = {jsCos(a0) * w, jsSin(a0) * d}, p1[2] = {jsCos(a1) * w, jsSin(a1) * d};
      const double nx = jsCos((a0 + a1) / 2) / w, nz = jsSin((a0 + a1) / 2) / d, L = jsHypot({nx, nz});
      part.quad({{{p0[0], y0, p0[1]}, {p1[0], y0, p1[1]}, {p1[0], y0 + 0.64, p1[1]}, {p0[0], y0 + 0.64, p0[1]}}}, {nx / L, 0, nz / L}, UVQ, BLACK, GRAN_TAG);
      part.quad({{{0, y0 + 0.64, 0}, {p0[0], y0 + 0.64, p0[1]}, {p1[0], y0 + 0.64, p1[1]}, {0, y0 + 0.64, 0}}}, {0, 1, 0}, UVQ, BLACK, GRAN_TAG);
    }
    const double ang = k * 0.22, c = jsCos(ang), sn = jsSin(ang);
    const uint32_t base = (uint32_t)(out.positions.size() / 3);  // :366
    for (size_t i = 0; i < part.positions.size(); i += 3) {
      const double x = part.positions[i], z = part.positions[i + 2];
      out.positions.push_back(x * c + z * sn + jsSin(t * 3) * 0.3);
      out.positions.push_back(part.positions[i + 1]);
      out.positions.push_back(-x * sn + z * c);
      const double nx = part.normals[i], nz = part.normals[i + 2];
      out.normals.push_back(nx * c + nz * sn);
      out.normals.push_back(part.normals[i + 1]);
      out.normals.push_back(-nx * sn + nz * c);
    }
    out.uvs.insert(out.uvs.end(), part.uvs.begin(), part.uvs.end());
    out.colors.insert(out.colors.end(), part.colors.begin(), part.colors.end());
    for (uint32_t ix : part.indices) out.indices.push_back(base + ix);
  }
}

// art.ts:386 dandelionFountain — the pool, jets and splash go to out.water
inline void dandelionFountain(MeshBuilder& out, const Fit&) {
  const double GRAN_TAG = surfaceTag("granite"), METAL_TAG = surfaceTag("metal");
  const Rgb BR{0.42, 0.3, 0.17};
  const double R = 7;
  const int N = 40;
  const double Ri = R - 0.45, top = 0.5;
  for (int i = 0; i < N; i++) {  // :391
    const double a = ((double)i / N) * M_PI * 2, b = ((double)(i + 1) / N) * M_PI * 2;
    const double ca = jsCos(a), sa = jsSin(a), cb = jsCos(b), sb = jsSin(b), cm = jsCos((a + b) / 2), sm = jsSin((a + b) / 2);
    out.quad({{{ca * R, 0, sa * R}, {cb * R, 0, sb * R}, {cb * R, top, sb * R}, {ca * R, top, sa * R}}}, {cm, 0, sm}, UVQ, GRANITE, GRAN_TAG);
    out.quad({{{ca * Ri, top, sa * Ri}, {cb * Ri, top, sb * Ri}, {cb * R, top, sb * R}, {ca * R, top, sa * R}}}, {0, 1, 0}, UVQ, GRANITE, GRAN_TAG);
    out.quad({{{cb * Ri, 0, sb * Ri}, {ca * Ri, 0, sa * Ri}, {ca * Ri, top, sa * Ri}, {cb * Ri, top, sb * Ri}}}, {-cm, 0, -sm}, UVQ, GRANITE, GRAN_TAG);
  }
  box(out, 0, 0.03, 0, R - 0.3, 0.03, R - 0.3, {0.3, 0.32, 0.32}, GRAN_TAG);  // :399
  {  // :401 the pool (its ring is the inner wall's, in the loop above)
    std::vector<P2> pool;
    for (int i = 0; i < N; i++) { const double a = ((double)i / N) * M_PI * 2; pool.push_back({jsCos(a) * Ri, jsSin(a) * Ri}); }
    out.water.push_back(water::poolF(pool, 0.35, {0.24, 0.34, 0.36}));
  }
  const double H = 2.6, r0 = 0.45;  // :403
  box(out, 0, H / 2, 0, 0.12, H / 2, 0.12, BR, METAL_TAG);
  for (int i = 0; i < 4; i++) box(out, 0, H + (i - 1.5) * 0.22, 0, r0 * jsCos(((i - 1.5) / 2.5) * M_PI / 2), 0.11, r0 * jsCos(((i - 1.5) / 2.5) * M_PI / 2), BR, METAL_TAG);
  const int TUBES = 46;
  const double L = 1.2;
  for (int k = 0; k < TUBES; k++) {  // :407
    const double y = 1 - (k + 0.5) / TUBES * 1.6, rr = std::sqrt(jsMax(0, 1 - y * y)), th = k * 2.39996;
    const V3 d{jsCos(th) * rr, y, jsSin(th) * rr};
    for (int s = 0; s < 4; s++) {
      const double t = r0 + (L * (s + 0.5)) / 4;
      box(out, d[0] * t, H + d[1] * t, d[2] * t, 0.035, 0.035, 0.035, BR, METAL_TAG);
    }
    const V3 tip{d[0] * (r0 + L), H + d[1] * (r0 + L), d[2] * (r0 + L)};  // :415
    out.water.push_back(water::jetF(tip, {d[0] * 1.8, d[1] * 1.8 + 0.6, d[2] * 1.8}, 0.06, 0.15));
  }
  out.water.push_back(water::splashF({0, 0.37, 0}, 2.6));  // :418
}

inline bool has(const std::string& k) {
  return k == "vaillancourtFountain" || k == "cupidsSpan" || k == "asawaMermaidFountain" || k == "redwoodParkBronzes" ||
         k == "languageOfTheBirds" || k == "francisScottKeyCanopy" || k == "stevensonMemorial" || k == "bankersHeart" || k == "dandelionFountain";
}
inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "vaillancourtFountain") vaillancourtFountain(out, f);
  else if (k == "cupidsSpan") cupidsSpan(out, f);
  else if (k == "asawaMermaidFountain") asawaMermaidFountain(out, f);
  else if (k == "redwoodParkBronzes") redwoodParkBronzes(out, f);
  else if (k == "languageOfTheBirds") languageOfTheBirds(out, f);
  else if (k == "francisScottKeyCanopy") francisScottKeyCanopy(out, f);
  else if (k == "stevensonMemorial") stevensonMemorial(out, f);
  else if (k == "bankersHeart") bankersHeart(out, f);
  else if (k == "dandelionFountain") dandelionFountain(out, f);
  else return false;
  return true;
}

}  // namespace sf_art_pieces_ts
}  // namespace geo
