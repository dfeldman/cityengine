// landmarks/paris/audit/montmartre-sites.ts — closMontmartre, museeDeMontmartre, bateauLavoir. `// montmartre-sites.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace montmartre_sites_ts {
using P = std::array<double, 2>;

// batch2/tag.ts:5 `block` with a surface tag (tagBlock here: geo::block is kit.ts's)
inline void tagBlock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  geo::box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
// montmartre-sites.ts:21
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
// montmartre-sites.ts:22
inline std::function<double(double, double)> groundOf(const Fit& fit) {
  return [&fit](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
}
// montmartre-sites.ts:23
inline std::vector<P> toLoc(const Fit& fit, const std::vector<P>& pts) {
  std::vector<P> o;
  for (const P& p : pts) { if (fit.toLocal) { const P2 l = fit.toLocal(p[0], p[1]); o.push_back({l.x, l.z}); } else o.push_back({p[0], p[1]}); }
  return o;
}
// montmartre-sites.ts:25
inline bool inside(const std::vector<P>& poly, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const double xi = poly[i][0], zi = poly[i][1], xj = poly[j][0], zj = poly[j][1];
    if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c;
  }
  return c;
}
// montmartre-sites.ts:33
inline double edgeDist(const std::vector<P>& poly, double x, double z) {
  double best = 1e9;
  for (size_t i = 0; i < poly.size(); i++) {
    const double ax = poly[i][0], az = poly[i][1], bx = poly[(i + 1) % poly.size()][0], bz = poly[(i + 1) % poly.size()][1];
    const double dx = bx - ax, dz = bz - az, t = std::max(0.0, std::min(1.0, ((x - ax) * dx + (z - az) * dz) / jsOr1(dx * dx + dz * dz)));
    best = std::min(best, jsHypot({x - ax - dx * t, z - az - dz * t}));
  }
  return best;
}

// montmartre-sites.ts:46 1. Clos Montmartre
const std::vector<P> CLOS = {{574, 3070}, {622, 3062}, {623, 3068}, {629, 3107}, {582, 3109}, {578, 3106}, {575, 3086}, {575, 3080}};
constexpr double ROW_GAP = 1.5, STEP = 1.7, EDGE_MARGIN = 1.1, PATH_HALF = 0.8;
constexpr int TERRACE_EVERY = 6, STAKE_EVERY = 3;
inline const Rgb VINE_LEAF = hex("#46702a");
inline const Rgb VINE_AUTUMN = hex("#7d5a2a");
inline const Rgb FENCE_GREEN = hex("#2f5a3e");
inline const Rgb RUBBLE = hex("#a89f8c");
inline const Rgb HUT_WALL = hex("#e5dfd0");
inline const Rgb HUT_ROOF = hex("#8b3b2a");
const P HUT_AT = {604, 3100};
const std::vector<std::vector<P>> CLOS_PATHS = {{{611, 3081}, {623, 3079}}, {{619, 3093}, {611, 3081}, {592, 3082}}, {{575, 3080}, {592, 3082}, {593, 3094}, {619, 3093}}};

// montmartre-sites.ts:63
inline double segDist(const P& a, const P& b, double x, double z) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], t = std::max(0.0, std::min(1.0, ((x - a[0]) * dx + (z - a[1]) * dz) / jsOr1(dx * dx + dz * dz)));
  return jsHypot({x - a[0] - dx * t, z - a[1] - dz * t});
}

// montmartre-sites.ts:116 2. Musee de Montmartre
const std::vector<P> RENOIR = {{618, 3041}, {626, 3039}, {624, 3032}, {626, 3029}, {630, 3028}, {632, 3028}, {634, 3037}, {634, 3040}, {639, 3039}, {638, 3032}, {643, 3031}, {646, 3031}, {656, 3029}, {657, 3025}, {659, 3024}, {660, 3031}, {663, 3030}, {669, 3053}, {643, 3059}, {632, 3060}, {622, 3062}, {621, 3056}, {620, 3052}, {619, 3043}};
inline const Rgb LAWN = hex("#5f8d3c");
inline const Rgb SLATE = hex("#5d6268");
inline const Rgb HOUSE_WALL = hex("#ddd5bf");
inline const Rgb HEDGE = hex("#3d6b30");
inline const Rgb PERGOLA = hex("#2f5a3e");
inline const Rgb GRAVEL = hex("#cfc4a6");
constexpr double HOUSE_EAVES = 6.6, HOUSE_ROOF_H = 3.8;
const std::array<P, 2> ARCH_LINE = {{{624, 3046}, {624, 3056}}};

// montmartre-sites.ts:200 3. Bateau-Lavoir
const std::array<P, 2> SHOP = {{{414, 2834}, {419, 2842}}};
inline const Rgb SHOP_BLACK = hex("#1b2224");
inline const Rgb SHOP_GOLD = hex("#c8a34c");
constexpr double SHOP_H = 3.3;
inline const Rgb BL_WALL = hex("#e0d6bd");
constexpr double BL_HEIGHT = 11;
const P WALLACE_AT = {429, 2830};
inline const Rgb WALLACE_GREEN = hex("#2f5a40");
}  // namespace montmartre_sites_ts

// montmartre-sites.ts:72
inline void closMontmartre(MeshBuilder& out, const Fit& fit) {
  using namespace montmartre_sites_ts;
  const auto g = groundOf(fit); const std::vector<P> poly = toLoc(fit, CLOS); const double foliage = surfaceTag("foliage");   // montmartre-sites.ts:73
  std::vector<std::vector<P>> paths;   // montmartre-sites.ts:74
  for (const auto& l : CLOS_PATHS) paths.push_back(toLoc(fit, l));
  double cx = 0, cz = 0;   // montmartre-sites.ts:75
  for (const P& p : poly) { cx += p[0] / poly.size(); cz += p[1] / poly.size(); }   // montmartre-sites.ts:76
  // rows along the contour: perpendicular to the ground's fall line, or the polygon's long way when the ground is flat   // montmartre-sites.ts:77
  const double gx = (g(cx + 6, cz) - g(cx - 6, cz)) / 12, gz = (g(cx, cz + 6) - g(cx, cz - 6)) / 12, gl = jsHypot({gx, gz});   // montmartre-sites.ts:78
  double ux = 1, uz = 0;   // montmartre-sites.ts:79
  if (gl > 0.03) { ux = -gz / gl; uz = gx / gl; } else { const P a = poly[0], b = poly[3]; const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]})); ux = (b[0] - a[0]) / l; uz = (b[1] - a[1]) / l; }   // montmartre-sites.ts:80
  const double vx = -uz, vz = ux;   // montmartre-sites.ts:81
  double smin = 1e9, smax = -1e9, tmin = 1e9, tmax = -1e9;   // montmartre-sites.ts:82
  for (const P& p : poly) { const double x = p[0], z = p[1]; const double s = (x - cx) * vx + (z - cz) * vz, t = (x - cx) * ux + (z - cz) * uz; smin = std::min(smin, s); smax = std::max(smax, s); tmin = std::min(tmin, t); tmax = std::max(tmax, t); }   // montmartre-sites.ts:83
  auto ok = [&](double x, double z) -> bool {   // montmartre-sites.ts:84
    if (!(inside(poly, x, z) && edgeDist(poly, x, z) > EDGE_MARGIN)) return false;
    for (const auto& l : paths) { for (size_t i = 0; i + 1 < l.size(); i++) if (segDist(l[i], l[i + 1], x, z) < PATH_HALF + 0.5) return false; }
    return true;
  };
  int row = 0;   // montmartre-sites.ts:85
  for (double s = smin + 1; s <= smax - 1; s += ROW_GAP, row++) {   // montmartre-sites.ts:86
    for (double t = tmin; t <= tmax; t += STEP) {   // montmartre-sites.ts:87
      const double x = cx + ux * t + vx * s, z = cz + uz * t + vz * s;   // montmartre-sites.ts:88
      if (!ok(x, z)) continue;   // montmartre-sites.ts:89
      const double y = g(x, z), j = hash(row, jsRound(t));   // montmartre-sites.ts:90
      const Rgb leaf = j < 0.05 ? VINE_AUTUMN : VINE_LEAF;   // montmartre-sites.ts:91
      tagBlock(out, x - 0.5 * STEP * 0.92, x + 0.5 * STEP * 0.92, z - 0.34, z + 0.34, y + 0.35, y + 0.35 + 0.65 + j * 0.25, shade(leaf, 0.8 + j * 0.4), foliage);   // montmartre-sites.ts:92
      if (std::fmod(jsRound(t / STEP), STAKE_EVERY) == 0) tagBlock(out, x - 0.04, x + 0.04, z - 0.04, z + 0.04, y, y + 1.5, hex("#5b4a38"));   // montmartre-sites.ts:93
    }
    // a terrace wall every few rows: short rubble lengths following the ground   // montmartre-sites.ts:95
    if (row % TERRACE_EVERY == 3) {   // montmartre-sites.ts:96
      for (double t = tmin; t <= tmax; t += 2) {   // montmartre-sites.ts:97
        const double xa = cx + ux * t + vx * (s - 0.75), za = cz + uz * t + vz * (s - 0.75), xb = xa + ux * 2, zb = za + uz * 2;   // montmartre-sites.ts:98
        if (!ok(xa, za) || !ok(xb, zb)) continue;   // montmartre-sites.ts:99
        strut(out, {xa, g(xa, za) - 0.1, za}, {xb, g(xb, zb) - 0.1, zb}, 0.45, 0.6, shade(RUBBLE, 0.9 + hash(row, t) * 0.2), surfaceTag("rock"));   // montmartre-sites.ts:100
      }
    }
  }
  // the fence: green mesh on a rubble kerb, posts every 3 m, a top rail; open where the steps come in at the north-east corner   // montmartre-sites.ts:104
  for (size_t i = 0; i < poly.size(); i++) {   // montmartre-sites.ts:105
    const double ax = poly[i][0], az = poly[i][1], bx = poly[(i + 1) % poly.size()][0], bz = poly[(i + 1) % poly.size()][1], L = jsHypot({bx - ax, bz - az}), n = std::max(1.0, jsRound(L / 3));   // montmartre-sites.ts:106
    for (double k = 0; k < n; k++) {   // montmartre-sites.ts:107
      const double x0 = ax + ((bx - ax) * k) / n, z0 = az + ((bz - az) * k) / n, x1 = ax + ((bx - ax) * (k + 1)) / n, z1 = az + ((bz - az) * (k + 1)) / n;   // montmartre-sites.ts:108
      const double y0 = g(x0, z0), y1 = g(x1, z1);   // montmartre-sites.ts:109
      strut(out, {x0, y0 - 0.1, z0}, {x1, y1 - 0.1, z1}, 0.4, 0.75, RUBBLE, surfaceTag("rock"));   // montmartre-sites.ts:110
      strut(out, {x0, y0 + 0.7, z0}, {x1, y1 + 0.7, z1}, 0.03, 1.1, FENCE_GREEN);   // montmartre-sites.ts:111
      tagBlock(out, x0 - 0.04, x0 + 0.04, z0 - 0.04, z0 + 0.04, y0 + 0.6, y0 + 1.9, FENCE_GREEN);   // montmartre-sites.ts:112
    }
  }
  // the hut   // montmartre-sites.ts:115
  const P hp = toLoc(fit, {HUT_AT})[0]; const double hx = hp[0], hz = hp[1], hy = g(hx, hz);   // montmartre-sites.ts:116
  tagBlock(out, hx - 1.6, hx + 1.6, hz - 1.3, hz + 1.3, hy - 0.2, hy + 2.3, HUT_WALL);   // montmartre-sites.ts:117
  tagBlock(out, hx - 0.35, hx + 0.35, hz - 1.33, hz - 1.3, hy, hy + 1.9, hex("#4a3a2c"));   // montmartre-sites.ts:118
  tagBlock(out, hx - 1.9, hx + 1.9, hz - 0.1, hz + 0.1, hy + 2.3, hy + 3.3, HUT_ROOF);   // montmartre-sites.ts:119
  for (int s : {-1, 1}) out.quad({{{hx - 1.9, hy + 2.2, hz + s * 1.6}, {hx + 1.9, hy + 2.2, hz + s * 1.6}, {hx + 1.9, hy + 3.2, hz}, {hx - 1.9, hy + 3.2, hz}}}, {0, 0.7, s * 0.7}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, HUT_ROOF, 0);   // montmartre-sites.ts:120
}

// montmartre-sites.ts:143
inline void museeDeMontmartre(MeshBuilder& out, const Fit& fit) {
  using namespace montmartre_sites_ts;
  {
    TowerSpec spec;   // montmartre-sites.ts:144
    spec.height = HOUSE_EAVES + HOUSE_ROOF_H;
    spec.roof = SLATE;
    Tier t;
    t.to = 1;
    t.face.kind = FaceKind::punched; t.face.wall = HOUSE_WALL; t.face.glass = hex("#38414a"); t.face.pitch = 3.0; t.face.solid = 0.72; t.face.floor = 3.2; t.face.depth = 0.1; t.face.material = "stucco";
    t.cornice = TierCornice{0.2, std::nullopt, shade(HOUSE_WALL, 0.92)};
    spec.tiers = {t};
    Crown crown; crown.kind = "hip"; crown.height = HOUSE_ROOF_H; crown.inset = 3.2; crown.colour = SLATE; crown.material = "tile"; crown.dormers = 4;
    spec.crown = crown;
    tower(out, fit, spec);
  }
  const auto g = groundOf(fit); const std::vector<P> poly = toLoc(fit, RENOIR); const double foliage = surfaceTag("foliage");   // montmartre-sites.ts:157
  double minx = 1e9, maxx = -1e9, minz = 1e9, maxz = -1e9;   // montmartre-sites.ts:158
  for (const P& p : poly) { minx = std::min(minx, p[0]); maxx = std::max(maxx, p[0]); minz = std::min(minz, p[1]); maxz = std::max(maxz, p[1]); }   // montmartre-sites.ts:159
  // lawn: ground-following cells just proud of the baked ground   // montmartre-sites.ts:160
  const double C = 2.4;   // montmartre-sites.ts:161
  for (double x = minx; x < maxx; x += C) for (double z = minz; z < maxz; z += C) {   // montmartre-sites.ts:162
    const double mx = x + C / 2, mz = z + C / 2;   // montmartre-sites.ts:163
    if (!inside(poly, mx, mz) || edgeDist(poly, mx, mz) < 0.6) continue;   // montmartre-sites.ts:164
    const std::array<double, 4> y = {g(x, z) + 0.07, g(x + C, z) + 0.07, g(x + C, z + C) + 0.07, g(x, z + C) + 0.07};   // montmartre-sites.ts:165
    out.quad({{{x, y[0], z}, {x, y[3], z + C}, {x + C, y[2], z + C}, {x + C, y[1], z}}}, {0, 1, 0}, {{{0, 0}, {0, 1}, {1, 1}, {1, 0}}}, shade(LAWN, 0.94 + hash(x, z) * 0.12), 0);   // montmartre-sites.ts:166
  }
  // the pergola of arches   // montmartre-sites.ts:168
  const std::vector<P> ab = toLoc(fit, {ARCH_LINE[0], ARCH_LINE[1]}); const P a = ab[0], b = ab[1];   // montmartre-sites.ts:169
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]}), nA = jsRound(L / 2.2), dx = (b[0] - a[0]) / L, dz = (b[1] - a[1]) / L;   // montmartre-sites.ts:170
  for (double i = 0; i <= nA; i++) {   // montmartre-sites.ts:171
    const double x = a[0] + (dx * L * i) / nA, z = a[1] + (dz * L * i) / nA, y = g(x, z), nx = -dz, nz = dx;   // montmartre-sites.ts:172
    for (int s : {-1, 1}) strut(out, {x + nx * s * 1.1, y, z + nz * s * 1.1}, {x + nx * s * 1.1, y + 2.3, z + nz * s * 1.1}, 0.06, 0.06, PERGOLA);   // montmartre-sites.ts:173
    strut(out, {x + nx * 1.1, y + 2.3, z + nz * 1.1}, {x, y + 2.9, z}, 0.05, 0.05, PERGOLA);   // montmartre-sites.ts:174
    strut(out, {x - nx * 1.1, y + 2.3, z - nz * 1.1}, {x, y + 2.9, z}, 0.05, 0.05, PERGOLA);   // montmartre-sites.ts:175
    tagBlock(out, x - 0.6, x + 0.6, z - 0.4, z + 0.4, y + 2.4, y + 3.1, shade(HEDGE, 0.9 + hash(i, 3) * 0.3), foliage);   // montmartre-sites.ts:176
  }
  // a gravel walk along the pergola and a hedge border along the south edge of the lawn   // montmartre-sites.ts:178
  for (double t = 0; t < L; t += 2) {   // montmartre-sites.ts:179
    const double x = a[0] + dx * t + 1.4, z = a[1] + dz * t, y = g(x, z) + 0.09;   // montmartre-sites.ts:180
    tagBlock(out, x - 0.9, x + 0.9, z - 1.0, z + 1.0, y, y + 0.03, GRAVEL);   // montmartre-sites.ts:181
  }
  for (size_t i = 0; i < poly.size(); i++) {   // montmartre-sites.ts:183
    const double ax = poly[i][0], az = poly[i][1], bx = poly[(i + 1) % poly.size()][0], bz = poly[(i + 1) % poly.size()][1], len = jsHypot({bx - ax, bz - az});   // montmartre-sites.ts:184
    if (len < 3) continue;   // montmartre-sites.ts:185
    const double n = jsRound(len / 1.8);   // montmartre-sites.ts:186
    for (double k = 0; k < n; k++) {   // montmartre-sites.ts:187
      const double x = ax + ((bx - ax) * (k + 0.5)) / n, z = az + ((bz - az) * (k + 0.5)) / n, h = hash(double(i), k);   // montmartre-sites.ts:188
      if (h < 0.35) continue;   // montmartre-sites.ts:189
      tagBlock(out, x - 0.7, x + 0.7, z - 0.4, z + 0.4, g(x, z), g(x, z) + 0.9 + h * 0.7, shade(HEDGE, 0.85 + h * 0.35), foliage);   // montmartre-sites.ts:190
    }
  }
  // two small trees on the lawn, a lamp and a green bench (photo)   // montmartre-sites.ts:193
  const std::vector<P> q4 = toLoc(fit, {{638, 3050}, {650, 3044}, {640, 3036}, {655, 3040}});   // montmartre-sites.ts:194
  const P t1 = q4[0], t2 = q4[1], lamp = q4[2], bench = q4[3];
  for (const P& tp : {t1, t2}) {   // montmartre-sites.ts:195
    const double x = tp[0], z = tp[1];
    const double y = g(x, z), h = 3.4 + hash(x, z) * 1.2;   // montmartre-sites.ts:196
    prism(out, x, z, y, y + h * 0.55, 0.12, 6, hex("#4d3f31"), surfaceTag("planks"), 0.09);   // montmartre-sites.ts:197
    prism(out, x, z, y + h * 0.4, y + h + 1.4, 1.9, 7, shade(hex("#4b7a2e"), 0.9 + hash(z, x) * 0.2), foliage, 0.5);   // montmartre-sites.ts:198
  }
  prism(out, lamp[0], lamp[1], g(lamp[0], lamp[1]), g(lamp[0], lamp[1]) + 3.6, 0.05, 6, hex("#1f2a26"));   // montmartre-sites.ts:200
  prism(out, lamp[0], lamp[1], g(lamp[0], lamp[1]) + 3.6, g(lamp[0], lamp[1]) + 4.0, 0.18, 6, hex("#e8e0c0"), 0, 0.08);   // montmartre-sites.ts:201
  const double by = g(bench[0], bench[1]);   // montmartre-sites.ts:202
  tagBlock(out, bench[0] - 0.9, bench[0] + 0.9, bench[1] - 0.25, bench[1] + 0.25, by + 0.42, by + 0.5, PERGOLA);   // montmartre-sites.ts:203
  tagBlock(out, bench[0] - 0.9, bench[0] + 0.9, bench[1] + 0.22, bench[1] + 0.27, by + 0.5, by + 0.95, PERGOLA);   // montmartre-sites.ts:204
  // the rubble garden wall on the east side   // montmartre-sites.ts:205
  const std::vector<P> wall = toLoc(fit, {{663, 3030}, {669, 3053}});   // montmartre-sites.ts:206
  const P w0 = wall[0], w1 = wall[1]; const double wl = jsHypot({w1[0] - w0[0], w1[1] - w0[1]}), nw = jsRound(wl / 2);   // montmartre-sites.ts:207
  for (double k = 0; k < nw; k++) {   // montmartre-sites.ts:208
    const double x0 = w0[0] + ((w1[0] - w0[0]) * k) / nw, z0 = w0[1] + ((w1[1] - w0[1]) * k) / nw, x1 = w0[0] + ((w1[0] - w0[0]) * (k + 1)) / nw, z1 = w0[1] + ((w1[1] - w0[1]) * (k + 1)) / nw;   // montmartre-sites.ts:209
    strut(out, {x0, g(x0, z0) - 0.2, z0}, {x1, g(x1, z1) - 0.2, z1}, 0.5, 3.5, shade(RUBBLE, 0.82 + hash(k, 2) * 0.2), surfaceTag("rock"));   // montmartre-sites.ts:210
  }
}

// montmartre-sites.ts:229
inline void bateauLavoir(MeshBuilder& out, const Fit& fit) {
  using namespace montmartre_sites_ts;
  {
    TowerSpec spec;   // montmartre-sites.ts:230
    spec.height = BL_HEIGHT;
    spec.roof = hex("#7d8588");
    Tier t;
    t.to = 1;
    t.face.kind = FaceKind::punched; t.face.wall = BL_WALL; t.face.glass = hex("#2e3b52"); t.face.pitch = 3.4; t.face.solid = 0.7; t.face.floor = 3.2; t.face.depth = 0.1; t.face.material = "stucco";
    t.cornice = TierCornice{0.2, std::nullopt, shade(BL_WALL, 0.9)};
    spec.tiers = {t};
    Crown crown; crown.kind = "parapet"; crown.height = 0.6; crown.colour = shade(BL_WALL, 0.9);
    spec.crown = crown;
    tower(out, fit, spec);
  }
  const auto g = groundOf(fit);   // montmartre-sites.ts:241
  const std::vector<P> sh = toLoc(fit, {SHOP[0], SHOP[1]}); const P a = sh[0], b = sh[1];   // montmartre-sites.ts:242
  const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz}), ex = dx / L, ez = dz / L;
  // outward normal: toward the square, to the right of the edge in OSM's anticlockwise ring order   // montmartre-sites.ts:243
  double nx = ez, nz = -ex;   // montmartre-sites.ts:244
  const double mx = (a[0] + b[0]) / 2, mz = (a[1] + b[1]) / 2;   // montmartre-sites.ts:245
  if (fit.ring) { std::vector<P> rp; for (const P2& p : *fit.ring) rp.push_back({p.x, p.z}); if (inside(rp, mx + nx * 0.6, mz + nz * 0.6)) { nx = -nx; nz = -nz; } }   // montmartre-sites.ts:246
  auto at = [&](double t, double off) -> P { return {a[0] + ex * L * t + nx * off, a[1] + ez * L * t + nz * off}; };   // montmartre-sites.ts:247
  auto panel = [&](double t0, double t1, double y0, double y1, double off, const Rgb& c) {   // montmartre-sites.ts:248
    const P p0 = at(t0, off), p1 = at(t1, off); const double q0 = g(p0[0], p0[1]), q1 = g(p1[0], p1[1]);
    out.quad({{{p0[0], q0 + y0, p0[1]}, {p1[0], q1 + y0, p1[1]}, {p1[0], q1 + y1, p1[1]}, {p0[0], q0 + y1, p0[1]}}}, {nx, 0, nz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, 0);
  };
  auto slab = [&](double t0, double t1, double y0, double y1, double off0, double off1, const Rgb& c) {   // montmartre-sites.ts:252
    const P p = at(t0, off0), q = at(t1, off1); const double y = std::min(g(p[0], p[1]), g(q[0], q[1]));
    strut(out, {p[0], y + (y0 + y1) / 2, p[1]}, {q[0], y + (y0 + y1) / 2, q[1]}, std::fabs(off1 - off0), y1 - y0, c);
  };
  // black timber frame all along, then the glass, the gold board, the door   // montmartre-sites.ts:256
  slab(0.02, 0.98, 0, SHOP_H, 0.1, 0.1, SHOP_BLACK);   // montmartre-sites.ts:257
  panel(0.1, 0.62, 0.9, 2.5, 0.16, hex("#6f8b96"));   // montmartre-sites.ts:258
  panel(0.08, 0.64, 2.6, 3.1, 0.16, SHOP_BLACK);   // montmartre-sites.ts:259
  panel(0.12, 0.6, 2.68, 3.02, 0.18, SHOP_GOLD);   // montmartre-sites.ts:260
  panel(0.7, 0.88, 0.3, 2.7, 0.16, hex("#14191b"));   // montmartre-sites.ts:261
  panel(0.74, 0.84, 0.6, 2.4, 0.18, hex("#2c3636"));   // montmartre-sites.ts:262
  panel(0.68, 0.9, 2.75, 3.1, 0.16, SHOP_BLACK);   // montmartre-sites.ts:263
  // the Wallace fountain   // montmartre-sites.ts:264
  const P wp = toLoc(fit, {WALLACE_AT})[0]; const double wx = wp[0], wz = wp[1], wy = g(wx, wz);   // montmartre-sites.ts:265
  prism(out, wx, wz, wy, wy + 0.35, 0.45, 8, WALLACE_GREEN);   // montmartre-sites.ts:266
  prism(out, wx, wz, wy + 0.35, wy + 0.95, 0.3, 8, WALLACE_GREEN, 0, 0.26);   // montmartre-sites.ts:267
  for (int i = 0; i < 4; i++) { const double t = (double(i) / 4) * 3.141592653589793 * 2 + 3.141592653589793 / 4; prism(out, wx + jsSin(t) * 0.2, wz + jsCos(t) * 0.2, wy + 0.95, wy + 1.95, 0.06, 6, WALLACE_GREEN); }   // montmartre-sites.ts:268
  prism(out, wx, wz, wy + 1.95, wy + 2.15, 0.36, 8, WALLACE_GREEN);   // montmartre-sites.ts:269
  prism(out, wx, wz, wy + 2.15, wy + 2.55, 0.34, 8, WALLACE_GREEN, 0, 0.08);   // montmartre-sites.ts:270
  prism(out, wx, wz, wy + 2.55, wy + 2.72, 0.05, 6, WALLACE_GREEN, 0, 0);   // montmartre-sites.ts:271
  // two cast-iron lamps on the square   // montmartre-sites.ts:272
  for (const P& lp : toLoc(fit, {{426, 2838}, {436, 2821}})) {   // montmartre-sites.ts:273
    const double y = g(lp[0], lp[1]);   // montmartre-sites.ts:274
    prism(out, lp[0], lp[1], y, y + 3.4, 0.06, 6, hex("#1f2a26"));   // montmartre-sites.ts:275
    prism(out, lp[0], lp[1], y + 3.4, y + 3.8, 0.2, 6, hex("#e8e0c0"), 0, 0.08);   // montmartre-sites.ts:276
  }
}

}  // namespace geo
