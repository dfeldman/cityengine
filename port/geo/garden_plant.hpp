// garden_plant.hpp — src/render/garden.ts (the planting half: boxHedge, trunks, shrubs, flower beds, hoops, lawnEdge, squarePlanting, plant) and
// topiary.ts (topiaryCone / topiaryBox; topiaryBall is in boulevard_furniture.hpp), plus city.ts:5667-5726 (the call site, `gardenSection`).
// Line-by-line, tagged `// garden.ts:N`. The ground-flats half (gravel / lawn / bed filing) is garden_tiles.hpp.
// FLOWER_GARDENS (flower_gardens.hpp / roses.hpp: rose, dahlia, tulip and iris beds inside the hand-listed rings: Musee Rodin, Bagatelle, the Parc
// Floral de Vincennes) are planted by rose::flowerBed / flowerBorder (garden.ts:445-515, 828-838); the others by `flowers`.
#pragma once
#include "tune.hpp"
#include "hedge_clear.hpp"
#include <algorithm>
#include <map>
#include "city_clutter.hpp"
#include "boulevard_furniture.hpp"
#include "topiary_cone.hpp"  // the tp:: cone/box block lives there
#include "flower_gardens.hpp"

namespace geo {


// ---------------------------------------------------------------- garden.ts
namespace gd {
using Point = P2;
inline const Rgb HEDGE{0.035, 0.085, 0.03}, HEDGE_FOOT{0.02, 0.045, 0.018}, HEDGE_TOP{0.06, 0.13, 0.042};  // :27
inline const Rgb LIME{0.07, 0.125, 0.05}, LIME_FOOT{0.04, 0.08, 0.028}, LIME_TOP{0.09, 0.155, 0.055}, TRUNK{0.17, 0.13, 0.1}, YEW{0.05, 0.11, 0.055};
inline const std::array<std::array<Rgb, 2>, 6> PLANTINGS = {{{{{0.5, 0.05, 0.05}, {0.58, 0.09, 0.06}}}, {{{0.68, 0.64, 0.56}, {0.56, 0.54, 0.48}}}, {{{0.5, 0.13, 0.27}, {0.62, 0.27, 0.38}}},
                                                            {{{0.17, 0.08, 0.34}, {0.28, 0.17, 0.45}}}, {{{0.64, 0.3, 0.04}, {0.6, 0.16, 0.04}}}, {{{0.64, 0.5, 0.07}, {0.68, 0.62, 0.22}}}}};
inline const Rgb LEAF{0.05, 0.12, 0.04};
inline const std::array<Rgb, 5> SHRUB = {{{0.09, 0.2, 0.06}, {0.13, 0.25, 0.07}, {0.07, 0.17, 0.07}, {0.11, 0.21, 0.09}, {0.15, 0.085, 0.11}}};
inline double noise(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }  // :64
inline Rgb toned(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }
inline double plantingOf(double seed) { return std::fmod(std::floor(noise(seed, 7) * PLANTINGS.size()), (double)PLANTINGS.size()); }
inline const double CLIPPED_T = surfaceTag("clipped"), BLOSSOM_T = surfaceTag("blossom"), FOLIAGE_T = surfaceTag("foliage");

TUNE(double, HEDGE_SINK, 0.06); TUNE(double, HEDGE_MITRE_MAX, 2.4);  // :96 :112
TUNE(double, TRUNK_R0, 0.17); TUNE(double, TRUNK_R1, 0.12); TUNE(double, TRUNK_INTO, 0.6); TUNE(double, TRUNK_SIDES, 7);
struct HedgeLook { std::vector<V2> profile; double step, cell, wobbleW, wobbleH, tone, sky, lift, bump, bumpCell; };
inline const HedgeLook& BOX_LOOK() {
  static const HedgeLook l{{{0.8, 0}, {1, 0.45}, {0.93, 0.84}, {0.6, 0.97}, {0, 1}}, 2.2, 1.7, 0.07, 0.06, 0.1, 0.7, 0, 0, 1};
  return l;
}
inline HedgeLook crownLook(double lift) {
  return HedgeLook{{{0, 0}, {0.7, 0.01}, {0.95, 0.12}, {1, 0.4}, {0.97, 0.75}, {0.82, 0.95}, {0.4, 1}, {0, 1}}, 1.2, 2.6, 0.1, 0.07, 0.16, 0.6, lift, 0.22, 0.8};
}
inline double smooth(double x, double z, double cell, double salt) {  // :135
  const double gx = x / cell, gz = z / cell, ix = std::floor(gx), iz = std::floor(gz), fx = gx - ix, fz = gz - iz;
  const double sx = fx * fx * (3 - 2 * fx), sz = fz * fz * (3 - 2 * fz);
  auto n = [&](double i, double j) { return noise(i + salt * 17.3, j - salt * 5.1); };
  const double top = n(ix, iz) + (n(ix + 1, iz) - n(ix, iz)) * sx, bot = n(ix, iz + 1) + (n(ix + 1, iz + 1) - n(ix, iz + 1)) * sx;
  return top + (bot - top) * sz;
}
inline void smoothQuad(MeshBuilder& out, const V3 p[4], const V3 n[4], const Rgb c[4], double kind) {  // :145
  const size_t base = out.positions.size() / 3;
  for (int i = 0; i < 4; i++) {
    out.positions.insert(out.positions.end(), {p[i][0], p[i][1], p[i][2]});
    out.normals.insert(out.normals.end(), {n[i][0], n[i][1], n[i][2]});
    out.uvs.insert(out.uvs.end(), {UVQ[i][0], UVQ[i][1]});
    out.colors.insert(out.colors.end(), {c[i][0], c[i][1], c[i][2], kind});
  }
  const double mx = n[0][0] + n[1][0] + n[2][0] + n[3][0], my = n[0][1] + n[1][1] + n[2][1] + n[3][1], mz = n[0][2] + n[1][2] + n[2][2] + n[3][2];
  const double ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
  const double bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2];
  const double facing = (ay * bz - az * by) * mx + (az * bx - ax * bz) * my + (ax * by - ay * bx) * mz;
  const uint32_t b = (uint32_t)base;
  if (facing > 0) out.indices.insert(out.indices.end(), {b, b + 2, b + 1, b, b + 3, b + 2});
  else out.indices.insert(out.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
}
struct HRing { std::vector<V3> p, n; std::vector<Rgb> c; };
inline void hedgeCap(MeshBuilder& out, const HRing& r, double ux, double uz, double sky = 0.7) {  // :221
  const double m = jsHypot({1, sky});
  const V3 n = {ux / m, sky / m, uz / m};
  const int N = (int)r.p.size();
  const double half = (N - 1) / 2.0;
  for (int k = 0; k < half; k++) {
    const int l0 = k, l1 = k + 1, r0 = N - 1 - k, r1 = N - 2 - k;
    const V3 P[4] = {r.p[l0], r.p[r0], r.p[r1], r.p[l1]}; const V3 Nn[4] = {n, n, n, n}; const Rgb C[4] = {r.c[l0], r.c[r0], r.c[r1], r.c[l1]};
    smoothQuad(out, P, Nn, C, CLIPPED_T);
  }
}
// :129 boxHedge
inline void boxHedgeRaw(MeshBuilder& out, const Point& a, const Point& b, double h, double w, const Rgb& foot, const Rgb& side, const Rgb& top,
                     const std::optional<Point>& prev, const std::optional<Point>& next, const HedgeLook& o = BOX_LOOK(), bool roundA = false, bool roundB = false) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.05) return;
  const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  const double nx = -uz, nz = ux;
  const double hw = w / 2;
  struct End { double x, z; bool cap; };
  auto end = [&](const std::optional<Point>& d) -> End {
    if (!d) return {nx, nz, true};
    double mx = -d->z + nx, mz = d->x + nz;
    const double m = jsHypot({mx, mz});
    if (m < 1e-6) return {nx, nz, true};
    mx /= m; mz /= m;
    const double s = 1 / (mx * nx + mz * nz);
    return s > HEDGE_MITRE_MAX || s < 0 ? End{nx, nz, true} : End{mx * s, mz * s, false};
  };
  const End A = end(prev), B = end(next);
  const double ax = A.x, az = A.z, bx = B.x, bz = B.z;
  const bool capA = A.cap, capB = B.cap;
  const auto& P = o.profile;
  const int K = (int)P.size();
  std::vector<V2> pn;
  for (int i = 0; i < K; i++) {
    const V2 p0 = P[std::max(0, i - 1)], p1 = P[std::min(K - 1, i + 1)];
    double s = (p1[1] - p0[1]) * h, y = -(p1[0] - p0[0]) * hw;
    if (i == K - 1) { s = 0; y = 1; }
    const double m = jsOr1(jsHypot({s, y}));
    pn.push_back({s / m, y / m + (o.lift > 0 ? o.sky * jsMax(0.15, jsMin(1, 0.5 + y / m)) : o.sky)});
  }
  std::vector<Rgb> shade;
  for (int i = 0; i < K; i++) {
    const double t = o.lift > 0 ? P[i][1] : (double)i / (K - 1);
    const Rgb& from = t < 0.34 ? foot : side; const Rgb& to = t < 0.34 ? side : top;
    const double f = t < 0.34 ? t / 0.34 : (t - 0.34) / 0.66;
    shade.push_back({from[0] + (to[0] - from[0]) * f, from[1] + (to[1] - from[1]) * f, from[2] + (to[2] - from[2]) * f});
  }
  const double steps = jsMax(1, jsRound(L / o.step));
  std::vector<double> ts; for (double s = 0; s <= steps; s++) ts.push_back(s / steps);
  const double R = jsMin((double)hz::END_ROUND, L / 2);   // a cut end is clipped round, not sawn off
  for (double q : {0.08, 0.3, 0.6, 1.0}) { if (roundA) ts.push_back(q * R / L); if (roundB) ts.push_back(1 - q * R / L); }
  std::sort(ts.begin(), ts.end());
  auto ring = [&](double t) -> HRing {
    const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
    const double sx = ax + (bx - ax) * t, sz = az + (bz - az) * t;
    const double from = jsMin(roundA ? t * L : R, roundB ? (1 - t) * L : R), k = R > 0 ? std::sqrt(jsMax(0, 1 - (1 - from / R) * (1 - from / R))) : 1;
    const double ww = hw * (1 + (smooth(x, z, o.cell, 1) - 0.5) * 2 * o.wobbleW) * (0.35 + 0.65 * k);
    const double hh = h * (1 + (smooth(x, z, o.cell, 2) - 0.5) * 2 * o.wobbleH) * (0.7 + 0.3 * k);
    const double tone = 1 + (smooth(x, z, o.cell * 1.3, 3) - 0.5) * 2 * o.tone;
    HRing r;
    for (int j = -(K - 1); j <= K - 1; j++) {
      const int i = K - 1 - std::abs(j);
      const double sg = j < 0 ? 1 : -1;
      const double q = P[i][0], y = P[i][1];
      const double off = q * ww * sg;
      const double ns = pn[i][0], ny = pn[i][1];
      const double m = jsHypot({ns, ny});
      const V3 nv = {(nx * ns * sg) / m, ny / m, (nz * ns * sg) / m};
      V3 pv = {x + sx * off, o.lift + (y == 0 && o.lift == 0 ? -HEDGE_SINK : y * hh), z + sz * off};
      if (o.bump > 0 && !(q == 0 && y == 0 && o.lift == 0)) {
        const double d = (smooth(pv[0] + pv[1] * 0.7, pv[2] - pv[1] * 0.4, o.bumpCell, 4) - 0.5) * 2 * o.bump;
        pv[0] += nv[0] * d; pv[1] += nv[1] * d * 0.6; pv[2] += nv[2] * d;
      }
      r.p.push_back(pv); r.n.push_back(nv); r.c.push_back(toned(shade[i], tone));
    }
    return r;
  };
  HRing r0 = ring(0);
  const HRing first = r0;
  for (size_t s = 1; s < ts.size(); s++) {
    HRing r1 = ring(ts[s]);
    for (size_t j = 0; j + 1 < r0.p.size(); j++) {
      const V3 P4[4] = {r0.p[j], r1.p[j], r1.p[j + 1], r0.p[j + 1]}; const V3 N4[4] = {r0.n[j], r1.n[j], r1.n[j + 1], r0.n[j + 1]}; const Rgb C4[4] = {r0.c[j], r1.c[j], r1.c[j + 1], r0.c[j + 1]};
      smoothQuad(out, P4, N4, C4, CLIPPED_T);
    }
    if (s + 1 == ts.size() && capB) hedgeCap(out, r1, ux, uz, o.sky);
    r0 = std::move(r1);
  }
  if (capA) hedgeCap(out, first, -ux, -uz, o.sky);
}
inline void boxHedge(MeshBuilder& out, const Point& a, const Point& b, double h, double w, const Rgb& foot, const Rgb& side, const Rgb& top,
                     const std::optional<Point>& prev, const std::optional<Point>& next, const HedgeLook& o = BOX_LOOK()) {
  if (o.lift > 0) return boxHedgeRaw(out, a, b, h, w, foot, side, top, prev, next, o);   // crowns on trunks: over heads
  const hz::XZp pu{prev ? prev->x : 0, prev ? prev->z : 0}, nu{next ? next->x : 0, next ? next->z : 0};
  for (const hz::Run& r : hz::clip(a.x, a.z, b.x, b.z, w, prev ? &pu : nullptr, next ? &nu : nullptr)) {
    hz::sawHedge(r.ax, r.az, r.bx, r.bz, w);
    boxHedgeRaw(out, {r.ax, r.az}, {r.bx, r.bz}, h, w, foot, side, top, r.joinA ? prev : std::nullopt, r.joinB ? next : std::nullopt, o, r.cutA, r.cutB);
  }
}
inline void trunk(MeshBuilder& out, const Point& p, double y1, double seed = 0) {  // :234
  const double lean = (noise(seed, 11) - 0.5) * 0.12;
  const LatheProfile prof = {{TRUNK_R0 * 1.35, -0.1}, {TRUNK_R0, 0.35}, {(TRUNK_R0 + TRUNK_R1) / 2, y1 * 0.5}, {TRUNK_R1, y1}};
  LatheOpts lo; lo.phase = seed;
  lathe(out, p.x + lean, p.z - lean, prof, (int)TRUNK_SIDES, toned(TRUNK, 0.85 + noise(seed, 12) * 0.3), 0, lo);
}
// LOOSE BUSHES (2026-12-23, the TS's were seven flat sides): a round body of soft lobes with smooth normals; its leaves, its ragged outline and the light in it are shaders/clipped-leaves.gdshaderinc
// (surface "clipped", uv.x = SHRUB_UV: loose, uv.y: the kind of leaf, 0 small .. 1 large)
TUNE(int, SHRUB_SIDES, 16); TUNE(int, SHRUB_RINGS, 8); TUNE(double, SHRUB_LOBE, 0.20); TUNE(double, SHRUB_FAT, 0.60); constexpr double SHRUB_UV = -30;
inline void bodyVertex(MeshBuilder& out, const V3& p, const V3& n, const Rgb& c, double u, double v, double kind) {
  out.positions.insert(out.positions.end(), {p[0], p[1], p[2]}); out.normals.insert(out.normals.end(), {n[0], n[1], n[2]}); out.uvs.insert(out.uvs.end(), {u, v}); out.colors.insert(out.colors.end(), {c[0], c[1], c[2], kind});
}
inline void shrub(MeshBuilder& out, double x, double z, double h, double seed) {  // :260
  if (!hz::bush(x, z, h * SHRUB_FAT)) return;
  const double pick = noise(seed, 3), form = noise(seed, 9), spin = seed * 0.7, R = h * (SHRUB_FAT + noise(seed, 5) * 0.26), widest = 0.30 + 0.22 * form, p1 = noise(seed, 21) * 6.28, p2 = noise(seed, 22) * 6.28, p3 = noise(seed, 23) * 6.28;
  const Rgb leaf = toned(pick < 0.1 ? SHRUB[SHRUB.size() - 1] : SHRUB[(size_t)std::fmod(std::floor(((pick - 0.1) / 0.9) * (SHRUB.size() - 1)), (double)(SHRUB.size() - 1))], 0.85 + 0.35 * noise(seed, 6));
  const int S = SHRUB_SIDES, K = SHRUB_RINGS; const size_t base = out.positions.size() / 3;
  const auto at = [&](double u, double a) -> V3 {   // u 0 foot .. 1 crown
    const double y = u < widest ? u / widest : (u - widest) / (1 - widest), r = u < widest ? 0.74 + 0.26 * std::sin(y * M_PI / 2) : std::pow(std::max(0.0, 1 - std::pow(y, 2.3)), 0.52);
    const double lobe = 1 + SHRUB_LOBE * (0.55 * std::sin(a * 2 + p1 + u * 1.7) + 0.45 * std::sin(a * 3 + p2 - u * 3.1) + 0.35 * std::sin(a * 5 + p3 + u * 5)) * (0.35 + 0.65 * r);
    return {x + std::sin(a + spin) * R * r * lobe, u <= 0 ? -0.12 : u * h * (1 + 0.10 * std::sin(a * 2 + p3) * (1 - r) * r * 4), z + std::cos(a + spin) * R * r * lobe};
  };
  for (int l = 0; l <= K; l++) for (int k = 0; k <= S; k++) {
    const double u = std::sin((double)l / K * M_PI / 2), a = (double)(k % S) / S * 2 * M_PI, e = 0.04; const V3 p = at(u, a), q0 = at(u, a - e), q1 = at(u, a + e), v0 = at(std::max(0.001, u - e), a), v1 = at(std::min(0.999, u + e), a);
    const V3 A = {q1[0] - q0[0], q1[1] - q0[1], q1[2] - q0[2]}, B = {v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]}; V3 n = {B[1] * A[2] - B[2] * A[1], B[2] * A[0] - B[0] * A[2], B[0] * A[1] - B[1] * A[0]};
    if (n[0] * (p[0] - x) + n[1] * (p[1] - h * 0.4) + n[2] * (p[2] - z) < 0) n = {-n[0], -n[1], -n[2]}; const double m = jsHypot({n[0], n[1], n[2]}); if (l == K || m < 1e-7) n = {0, 1, 0}; else n = {n[0] / m, n[1] / m, n[2] / m};
    bodyVertex(out, p, n, toned(leaf, 0.70 + 0.42 * u), SHRUB_UV, form, CLIPPED_T);
  }
  for (int l = 0; l < K; l++) for (int k = 0; k < S; k++) { const uint32_t a = (uint32_t)(base + l * (S + 1) + k), b = a + 1, c = a + S + 1, d = c + 1; out.indices.insert(out.indices.end(), {a, d, b}); out.indices.insert(out.indices.end(), {a, c, d}); }
}
inline void topiary(MeshBuilder& out, double x, double z, double h, double shape, double seed) {  // :244
  if (shape == 3) return shrub(out, x, z, h, seed);
  if (!hz::bush(x, z, shape == 0 ? h * 0.24 : shape == 2 ? h * 0.45 : h / 2)) return;
  const Rgb c = toned(YEW, 0.9 + noise(seed, 1) * 0.3);
  TopiaryOpts o; o.seed = seed;
  if (shape == 2) return tp::topiaryBox(out, x, 0, z, h * 0.9, h * 0.9, h, c, o, noise(seed, 4) * 0.3);
  if (shape == 0) return tp::topiaryCone(out, x, 0, z, h, h * 0.24, c, o);
  topiaryBall(out, x, 0, z, h / 2 / 0.93, c, o);
}
inline bool ringHas(const std::vector<Point>& r, double x, double z) {  // :290
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c;
  return c;
}
// FLOWER BEDS (2026-12-23, the TS's were loose blocks under blots): one closed body over the bed, low at its edge; blossoms, leaves and soil are shaders/flower-bed.gdshaderinc, which walks the eye's ray
// down into it (surface "blossom", uv.x = BED_UV - planting, uv.y: metres over the soil)
TUNE(double, BED_CELL, 0.4); TUNE(double, BED_H, 0.24); TUNE(double, BED_EDGE, 0.07); TUNE(double, BED_BANK, 0.10); constexpr double BED_UV = -30; constexpr int BED_KINDS = 4;   // 0 mixed bedding, 1 low carpet, 2 tall and loose, 3 daisies
inline void flowers(MeshBuilder& out, const std::vector<Point>& ring, double seed, double, double x0, double z0, double x1, double z1) {  // :298
  const auto& palette = PLANTINGS[(size_t)plantingOf(seed)]; const int kind = (int)std::floor(noise(seed, 17) * BED_KINDS) % BED_KINDS; const double s = BED_CELL, tall = BED_H * (kind == 1 ? 0.6 : kind == 2 ? 1.35 : 1.0);
  const auto in = [&](double i, double j) { return ringHas(ring, (i + 0.5) * s, (j + 0.5) * s); };
  // a corner between bed and path goes onto the bed's own outline (else the edge runs in steps); it depends on the ring alone, so tiles meet
  const auto corner = [&](double i, double j) -> V3 { const int n = in(i, j) + in(i - 1, j) + in(i, j - 1) + in(i - 1, j - 1); const double x = i * s, z = j * s; if (n == 4) return {x, tall * (0.86 + 0.28 * noise(i, j)), z};
    double best = s * s * 0.9, bx = x, bz = z; for (size_t a = 0, b = ring.size() - 1; a < ring.size(); b = a++) { const double ex = ring[a].x - ring[b].x, ez = ring[a].z - ring[b].z, L = ex * ex + ez * ez, t = L < 1e-9 ? 0 : std::min(1.0, std::max(0.0, ((x - ring[b].x) * ex + (z - ring[b].z) * ez) / L)), px = ring[b].x + ex * t, pz = ring[b].z + ez * t, d = (px - x) * (px - x) + (pz - z) * (pz - z); if (d < best) { best = d; bx = px; bz = pz; } }
    return {bx, BED_EDGE, bz}; };
  for (double i = std::ceil(x0 / s - 0.5); (i + 0.5) * s < x1; i++) for (double j = std::ceil(z0 / s - 0.5); (j + 0.5) * s < z1; j++) {
    if (!in(i, j) || !hz::bedCell((i + 0.5) * s, (j + 0.5) * s)) continue; const double G = 0.04; V3 T[4] = {corner(i, j), corner(i + 1, j), corner(i + 1, j + 1), corner(i, j + 1)}; const double h[4] = {T[0][1], T[1][1], T[2][1], T[3][1]}; for (V3& t : T) t[1] += G;
    const Rgb c = palette[noise(std::floor(i / 3), std::floor(j / 3)) < 0.7 ? 0 : 1];
    { const uint32_t b = (uint32_t)(out.positions.size() / 3); for (int q = 0; q < 4; q++) bodyVertex(out, T[q], {0, 1, 0}, c, BED_UV - kind, h[q], BLOSSOM_T); out.indices.insert(out.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3}); }
    const double D[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};   // the bank of soil round it
    for (int q = 0; q < 4; q++) if (!in(i + D[q][0], j + D[q][1])) { const int r = (q + 1) % 4; double nx = T[r][2] - T[q][2], nz = T[q][0] - T[r][0]; const double m = jsHypot({nx, nz}); if (m < 1e-4) continue; nx /= m; nz /= m; const V3 P[4] = {{T[q][0] + nx * BED_BANK, -0.06, T[q][2] + nz * BED_BANK}, {T[r][0] + nx * BED_BANK, -0.06, T[r][2] + nz * BED_BANK}, T[r], T[q]}; const uint32_t b = (uint32_t)(out.positions.size() / 3); const double yy[4] = {-0.06, -0.06, h[r], h[q]};
      for (int w = 0; w < 4; w++) bodyVertex(out, P[w], {nx * 0.5, 0.86, nz * 0.5}, c, BED_UV - kind, yy[w], BLOSSOM_T); out.indices.insert(out.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3}); }
  }
}
inline void hoops(MeshBuilder& out, const Point& a, const Point& b) {  // :321
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double n = jsMax(1, jsRound(L / 1.1));
  const Rgb IRON{0.015, 0.05, 0.03};
  const double nx = -(b.z - a.z) / L, nz = (b.x - a.x) / L;
  auto at = [&](double k, double u, double y) -> V3 { const double t = (k + u) / n; return {a.x + (b.x - a.x) * t, y, a.z + (b.z - a.z) * t}; };
  const double shape[5][2] = {{0, 0}, {0.12, 0.34}, {0.5, 0.44}, {0.88, 0.34}, {1, 0}};
  if (hz::clip(a.x, a.z, b.x, b.z, 0.1, nullptr, nullptr).size() != 1) return;
  const auto whole = hz::clip(a.x, a.z, b.x, b.z, 0.1, nullptr, nullptr)[0];
  if (std::hypot(whole.bx - whole.ax, whole.bz - whole.az) < L - 0.2) return;   // a hoop fence by a way: all or nothing
  for (double k = 0; k < n; k++) for (int i = 1; i < 5; i++) {
    const V3 p = at(k, shape[i - 1][0], shape[i - 1][1]), q = at(k, shape[i][0], shape[i][1]);
    const double lift = 0.025;
    out.quad({{p, q, {q[0], q[1] + lift, q[2]}, {p[0], p[1] + lift, p[2]}}}, {nx, 0, nz}, UVQ, IRON, 0);
    out.quad({{{p[0], p[1] + lift, p[2]}, {q[0], q[1] + lift, q[2]}, q, p}}, {-nx, 0, -nz}, UVQ, IRON, 0);
  }
}

// rasters (garden.ts:360)
TUNE(int, RASTER, 200);
struct Rasters { std::vector<uint8_t> park, free; std::vector<float> far; Rasters() : park(RASTER * RASTER), free(RASTER * RASTER), far(RASTER * RASTER) {} };
inline Rasters& rasters() { static Rasters r; return r; }
inline void fillRing(const std::vector<Point>& ring, double x0, double z0, int N, uint8_t v, std::vector<uint8_t>& into) {  // :368
  if (ring.size() < 3) return;
  double zLo = INFINITY, zHi = -INFINITY, xLo = INFINITY, xHi = -INFINITY;
  for (const Point& p : ring) { if (p.z < zLo) zLo = p.z; if (p.z > zHi) zHi = p.z; if (p.x < xLo) xLo = p.x; if (p.x > xHi) xHi = p.x; }
  if (xHi < x0 || xLo > x0 + N || zHi < z0 || zLo > z0 + N) return;
  std::vector<double> crossings;
  for (double j = jsMax(0, std::floor(zLo - z0)); j <= jsMin(N - 1, std::ceil(zHi - z0)); j++) {
    const double z = z0 + j + 0.5;
    crossings.clear();
    for (size_t i = 0, k = ring.size() - 1; i < ring.size(); k = i++) {
      const Point& a = ring[i]; const Point& b = ring[k];
      if ((a.z > z) != (b.z > z)) crossings.push_back(a.x + ((z - a.z) * (b.x - a.x)) / (b.z - a.z));
    }
    std::sort(crossings.begin(), crossings.end());
    for (size_t c = 0; c + 1 < crossings.size(); c += 2) {
      const double from = jsMax(0, std::ceil(crossings[c] - x0 - 0.5)), to = jsMin(N - 1, std::floor(crossings[c + 1] - x0 - 0.5));
      if (to >= from) std::fill(into.begin() + (long)(j * N + from), into.begin() + (long)(j * N + to + 1), v);
    }
  }
}
inline void stampLine(std::vector<uint8_t>& into, const Point& a, const Point& b, double half, double x0, double z0, int N) {  // :389
  const double i0 = jsMax(0, std::floor(jsMin(a.x, b.x) - half - x0)), i1 = jsMin(N - 1, std::ceil(jsMax(a.x, b.x) + half - x0));
  const double j0 = jsMax(0, std::floor(jsMin(a.z, b.z) - half - z0)), j1 = jsMin(N - 1, std::ceil(jsMax(a.z, b.z) + half - z0));
  const double dx = b.x - a.x, dz = b.z - a.z, LL = dx * dx + dz * dz;
  for (double j = j0; j <= j1; j++) for (double i = i0; i <= i1; i++) {
    const double px = x0 + i + 0.5 - a.x, pz = z0 + j + 0.5 - a.z;
    const double t = LL > 0 ? jsMax(0, jsMin(1, (px * dx + pz * dz) / LL)) : 0;
    const double qx = px - dx * t, qz = pz - dz * t;
    if (qx * qx + qz * qz <= half * half) into[(size_t)(j * N + i)] = 0;
  }
}
inline void distanceField(const std::vector<uint8_t>& open, std::vector<float>& far, int N) {  // :404
  const double D = M_SQRT2;
  for (int i = 0; i < N * N; i++) far[i] = open[i] ? 1e6f : 0.f;
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    const int c = j * N + i;
    if (far[c] == 0) continue;
    double d = far[c];
    if (i > 0) d = jsMin(d, far[c - 1] + 1);
    if (j > 0) {
      d = jsMin(d, far[c - N] + 1);
      if (i > 0) d = jsMin(d, far[c - N - 1] + D);
      if (i < N - 1) d = jsMin(d, far[c - N + 1] + D);
    }
    far[c] = (float)d;
  }
  for (int j = N - 1; j >= 0; j--) for (int i = N - 1; i >= 0; i--) {
    const int c = j * N + i;
    if (far[c] == 0) continue;
    double d = far[c];
    if (i < N - 1) d = jsMin(d, far[c + 1] + 1);
    if (j < N - 1) {
      d = jsMin(d, far[c + N] + 1);
      if (i < N - 1) d = jsMin(d, far[c + N + 1] + D);
      if (i > 0) d = jsMin(d, far[c + N - 1] + D);
    }
    far[c] = (float)d;
  }
}

struct SquareGround {
  struct Park { std::vector<Point> ring; std::vector<std::vector<Point>> holes; };
  struct Way { std::vector<Point> pts; double half; bool walk; };
  struct Statue { double x, z; std::string kind; };
  std::vector<Park> parks;
  std::vector<std::vector<Point>> closed;
  std::vector<Way> ways;
  std::vector<std::vector<Point>> paved;
  bool lawns = false;
  std::vector<Statue> statues;
};
struct Piece { Point a, b; double h, w, y0; bool capA, capB; std::optional<Point> prev, next; bool post; double seed; };
struct Bed { std::vector<Point> ring; double x0, z0, x1, z1, seed, step; bool rim; rose::FlatRose rose; };  // garden.ts:436 (rose/flower: a FLOWER_GARDENS bed)

class GardenPlant {
 public:
  GardenPlant(const Json& g, double tile, const Projection* proj = nullptr, const places::FlowerGardens* flowers = nullptr) : tile(tile) {
    const std::vector<rose::FlowerRing> roseRings = rose::flowerRings(proj, flowers);  // garden.ts:447
    auto at = [&](double x, double z) { return City::keyAt(x, z); };
    int ri = 0;
    for (const Json& row : g["hedges"].a) {
      std::vector<double> flat; for (const Json& v : row["points"].a) flat.push_back(v.n);
      const auto xz = unpackPoints(flat);
      std::vector<Point> pts; for (const XZ& p : xz) pts.push_back({p.x, p.z});
      const double y0 = row["y0"].type == Json::Num ? row["y0"].n : 0;
      const double spacing = y0 != 0 ? (row["spacing"].type == Json::Num ? row["spacing"].n : 4) : 0;
      double run = 0, next = spacing / 2;
      const bool closed = pts.size() > 3 && jsHypot({pts[0].x - pts.back().x, pts[0].z - pts.back().z}) < 0.3;
      auto dir = [&](size_t i) -> std::optional<Point> {
        const Point a = pts[i - 1], b = pts[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 0.05) return std::nullopt;
        return Point{(b.x - a.x) / L, (b.z - a.z) / L};
      };
      for (size_t i = 1; i < pts.size(); i++) {
        const Point a = pts[i - 1], b = pts[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        const double n = jsMax(1, std::ceil(L / 3));
        for (double k = 0; k < n; k++) {
          const Point p{a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n};
          const Point q{a.x + ((b.x - a.x) * (k + 1)) / n, a.z + ((b.z - a.z) * (k + 1)) / n};
          const double m = L / n;
          const bool post = spacing > 0 && run + m >= next;
          if (post) next += spacing;
          run += m;
          Piece pc;
          pc.a = p; pc.b = q; pc.h = row["h"].n; pc.w = row["w"].n; pc.y0 = y0; pc.post = post;
          pc.capA = i == 1 && k == 0 && !closed; pc.capB = i == pts.size() - 1 && k == n - 1 && !closed;
          pc.prev = k > 0 ? dir(i) : i > 1 ? dir(i - 1) : closed ? dir(pts.size() - 1) : std::nullopt;
          pc.next = k < n - 1 ? dir(i) : i < pts.size() - 1 ? dir(i + 1) : closed ? dir(1) : std::nullopt;
          pc.seed = ri * 31 + (double)i * 7 + k;
          pieces[at(p.x, p.z)].push_back(pc);
        }
      }
      ri++;
    }
    const Json& tj = g["topiary"];
    for (const Json& v : tj.a) topiaryData.push_back(v.n);
    for (size_t i = 0; i < topiaryData.size(); i += 4) yews[at(topiaryData[i], topiaryData[i + 1])].push_back(i);
    for (const Json& f : g["formal"].a) {
      std::vector<double> flat; for (const Json& v : f.a) flat.push_back(v.n);
      std::vector<Point> r; for (const XZ& p : unpackPoints(flat)) r.push_back({p.x, p.z});
      formal.push_back(std::move(r));
    }
    int fi = 0;
    for (const Json& f : g["flats"].a) {
      std::vector<double> flat; for (const Json& v : f["ring"].a) flat.push_back(v.n);
      std::vector<Point> ring; for (const XZ& p : unpackPoints(flat)) ring.push_back({p.x, p.z});
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const Point& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
      // garden.ts:495-503 (a bed in a rosarium: its shape says whether it is roses, or a lawn the mapper called a bed)
      const std::string& fkind = f["kind"].s;
      const rose::FlatRose rs = rose::flatRose(roseRings, fkind, ring, x0, z0, x1, z1);
      for (double tz = std::floor(z0 / tile); tz <= std::floor(z1 / tile); tz++) for (double tx = std::floor(x0 / tile); tx <= std::floor(x1 / tile); tx++) {
        if (rs.has && rs.shape.role == rose::Role::Lawn) continue;  // :508
        if (fkind != "bed" && !rs.has) continue;                    // :509
        double a = 0;
        for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) a += ring[j].x * ring[i].z - ring[i].x * ring[j].z;
        const double step = jsMax(0.8, std::sqrt(std::fabs(a / 2) / 900));
        const bool rim = (f["rim"].type == Json::Bool && f["rim"].b) || (rs.has && rs.flower == rose::Flower::Rose && rose::ROSE.EDGE_H > 0);
        beds[City::key(tx, tz)].push_back({ring, x0, z0, x1, z1, (double)fi, step, rim, rs});
      }
      fi++;
    }
  }
  double tile;
  std::map<std::string, std::vector<Piece>> pieces;
  std::map<std::string, std::vector<size_t>> yews;
  std::map<std::string, std::vector<Bed>> beds;
  std::vector<double> topiaryData;
  std::vector<std::vector<Point>> formal;

  // garden.ts:533
  void lawnEdge(MeshBuilder& out, const std::vector<Point>& ring, double tx, double tz) const {
    hz::ctx().src = "lawn edge";
    if (ring.size() < 3) return;
    double area = 0, cx = 0, cz = 0;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      area += ring[j].x * ring[i].z - ring[i].x * ring[j].z;
      cx += ring[i].x; cz += ring[i].z;
    }
    cx /= (double)ring.size(); cz /= (double)ring.size();
    if (std::fabs(area) / 2 < 25 || std::fabs(area) / 2 > 6000) return;
    for (const auto& f : formal) if (ringHas(f, cx, cz)) return;
    const double pick = noise(jsRound(ring[0].x), jsRound(ring[0].z));
    if (pick < 0.2) return;
    const double inward = jsSign(area);
    const double x0 = tx * tile, z0 = tz * tile, x1 = x0 + tile, z1 = z0 + tile;
    auto onCut = [&](const Point& a, const Point& b) {
      return (std::fabs(a.x - b.x) < 0.01 && (std::fabs(a.x - x0) < 0.01 || std::fabs(a.x - x1) < 0.01)) || (std::fabs(a.z - b.z) < 0.01 && (std::fabs(a.z - z0) < 0.01 || std::fabs(a.z - z1) < 0.01));
    };
    struct Longest { Point a, b; double L, nx, nz; };
    std::optional<Longest> longest;
    const int N = (int)ring.size();
    struct Edge { Point p, q; double L, ux, uz, nx, nz; bool on; };
    auto edge = [&](int e) -> Edge {
      const Point p = ring[(e + N - 1) % N], q = ring[e % N];
      double L = jsHypot({q.x - p.x, q.z - p.z}); if (L == 0) L = 1e-9;
      const double ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
      return {p, q, L, ux, uz, -uz * inward, ux * inward, L >= 1.2 && !onCut(p, q)};
    };
    const double LAWN_IN = 0.35;
    auto corner = [&](const Point& q, double enx, double enz, const Edge& f) -> Point {
      double mx = enx, mz = enz;
      if (f.on) {
        const double sx = enx + f.nx, sz = enz + f.nz, m = jsHypot({sx, sz}), d = m > 1e-6 ? (sx / m) * enx + (sz / m) * enz : 0;
        if (d > 1 / HEDGE_MITRE_MAX) { mx = sx / m / d; mz = sz / m / d; }
      }
      return {q.x + mx * LAWN_IN, q.z + mz * LAWN_IN};
    };
    for (int i = 0; i < N; i++) {
      const Edge E = edge(i);
      if (!E.on) continue;
      const Edge before = edge(i + N - 1), after = edge(i + 1);
      const double L = E.L, nx = E.nx, nz = E.nz;
      if (!longest || L > longest->L) longest = Longest{{E.p.x + nx * LAWN_IN, E.p.z + nz * LAWN_IN}, {E.q.x + nx * LAWN_IN, E.q.z + nz * LAWN_IN}, L, nx, nz};
      const Point a = corner(E.p, nx, nz, before), b = corner(E.q, E.nx, E.nz, after);
      const Point dir{E.ux, E.uz};
      const double n = jsMax(1, std::ceil(L / 3));
      for (double k = 0; k < n; k++) {
        const Point u{a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n};
        const Point v{a.x + ((b.x - a.x) * (k + 1)) / n, a.z + ((b.z - a.z) * (k + 1)) / n};
        if (pick < 0.62) {
          boxHedge(out, u, v, 0.5, 0.4, HEDGE_FOOT, HEDGE, HEDGE_TOP, k > 0 ? std::optional<Point>(dir) : before.on ? std::optional<Point>(Point{before.ux, before.uz}) : std::nullopt,
                   k < n - 1 ? std::optional<Point>(dir) : after.on ? std::optional<Point>(Point{after.ux, after.uz}) : std::nullopt);
        } else hoops(out, u, v);
      }
    }
    if (longest && longest->L > 6 && pick > 0.45 && pick < 0.8) {
      const Point a = longest->a, b = longest->b; const double nx = longest->nx, nz = longest->nz;
      const double w = 1.5;
      const std::vector<Point> strip = {{a.x + nx * 0.4, a.z + nz * 0.4}, {b.x + nx * 0.4, b.z + nz * 0.4}, {b.x + nx * (0.4 + w), b.z + nz * (0.4 + w)}, {a.x + nx * (0.4 + w), a.z + nz * (0.4 + w)}};
      double mnx = INFINITY, mxx = -INFINITY, mnz = INFINITY, mxz = -INFINITY;
      for (const Point& q : strip) { mnx = jsMin(mnx, q.x); mxx = jsMax(mxx, q.x); mnz = jsMin(mnz, q.z); mxz = jsMax(mxz, q.z); }
      flowers(out, strip, jsRound(ring[0].x * 3), 0.8, jsMax(mnx, x0), jsMax(mnz, z0), jsMin(mxx, x1), jsMin(mxz, z1));
    }
  }

  // garden.ts:605
  void squarePlanting(MeshBuilder& out, const SquareGround& g, double tx, double tz) const {
    hz::ctx().src = "square planting";
    const double T = tile;
    const int N = RASTER;
    if (T != N) return;
    const double x0 = tx * T, z0 = tz * T;
    Rasters& R = rasters();
    std::vector<uint8_t>& park = R.park; std::vector<float>& far = R.far;
    std::fill(park.begin(), park.end(), 0);
    double inPark = 0;
    auto span = [&](const std::vector<Point>& ring, uint8_t v, std::vector<uint8_t>& into) { fillRing(ring, x0, z0, N, v, into); };
    for (const auto& p : g.parks) { span(p.ring, 1, park); for (const auto& h : p.holes) span(h, 0, park); }
    for (int i = 0; i < N * N; i++) inPark += park[i];
    if (inPark < 150) return;
    std::vector<uint8_t>& free = R.free;
    free = park;
    for (const auto& c : g.closed) span(c, 0, free);
    for (const auto& f : formal) span(f, 0, free);
    const std::string tk = City::key(tx, tz);
    { auto it = beds.find(tk); if (it != beds.end()) for (const Bed& b : it->second) span(b.ring, 0, free); }
    { auto it = pieces.find(tk); if (it != pieces.end()) for (const Piece& p : it->second) stampLine(free, p.a, p.b, p.w / 2 + 0.3, x0, z0, N); }
    { auto it = yews.find(tk); if (it != yews.end()) for (size_t i : it->second) stampLine(free, {topiaryData[i], topiaryData[i + 1]}, {topiaryData[i], topiaryData[i + 1]}, 1.2, x0, z0, N); }
    for (const auto& w : g.ways) for (size_t i = 1; i < w.pts.size(); i++) stampLine(free, w.pts[i - 1], w.pts[i], w.half, x0, z0, N);
    distanceField(free, far, N);
    auto at = [&](double x, double z) -> double {
      const double i = std::floor(x - x0), j = std::floor(z - z0);
      return i < 0 || j < 0 || i >= N || j >= N ? 0 : (double)far[(size_t)(j * N + i)];
    };
    auto cutByTile = [&](const Point& a, const Point& b) {
      return (std::fabs(a.x - b.x) < 0.01 && (std::fabs(a.x - x0) < 0.01 || std::fabs(a.x - x0 - T) < 0.01)) || (std::fabs(a.z - b.z) < 0.01 && (std::fabs(a.z - z0) < 0.01 || std::fabs(a.z - z0 - T) < 0.01));
    };
    auto inTile = [&](double x, double z) { return x >= x0 && z >= z0 && x < x0 + T && z < z0 + T; };
    auto inParkAt = [&](double x, double z) {
      const double i = std::floor(x - x0), j = std::floor(z - z0);
      return i >= 0 && j >= 0 && i < N && j < N && park[(size_t)(j * N + i)] == 1;
    };
    auto manner = [&](double x, double z) { const double n = noise(std::floor(x / 260) + 0.5, std::floor(z / 260) - 0.5); return n < 0.42 ? 0 : n < 0.76 ? 1 : 2; };
    auto planting = [&](double x, double z) { return std::floor(x / 90) * 13 + std::floor(z / 90) * 7; };
    const bool great = inPark > N * N * 0.62;
    const bool wild = inPark > N * N * 0.95;
    const double RUN = 16;
    auto shrubs = [&](double x, double z, double nx, double nz, double off, double tall) {
      const double seed = jsRound(x * 3) + jsRound(z * 7);
      const double h = (1 + noise(x, z) * 0.9) * tall;
      const double k = off + h * 0.75;
      const double px = x + nx * k + (noise(z, x) - 0.5) * 1.2, pz = z + nz * k + (noise(x + 2, z) - 0.5) * 1.2;
      if (at(px, pz) >= h * 0.7) shrub(out, px, pz, h, seed);
      if (noise(x + 7, z + 3) < 0.55) {
        const double h2 = (1.5 + noise(x + 1, z) * 1.3) * tall;
        const double k2 = k + 1.3 + h2 * 0.35;
        const double qx = x + nx * k2 + (noise(z + 5, x) - 0.5) * 1.4, qz = z + nz * k2 + (noise(x, z + 5) - 0.5) * 1.4;
        if (at(qx, qz) >= h2 * 0.7) shrub(out, qx, qz, h2, seed + 1);
      }
    };
    auto border = [&](const Point& a, const Point& b, double nx, double nz, double o0, double o1) {
      const std::vector<Point> ring = {{a.x + nx * o0, a.z + nz * o0}, {b.x + nx * o0, b.z + nz * o0}, {b.x + nx * o1, b.z + nz * o1}, {a.x + nx * o1, a.z + nz * o1}};
      double mnx = INFINITY, mxx = -INFINITY, mnz = INFINITY, mxz = -INFINITY;
      for (const Point& q : ring) { mnx = jsMin(mnx, q.x); mxx = jsMax(mxx, q.x); mnz = jsMin(mnz, q.z); mxz = jsMax(mxz, q.z); }
      out.quad({{{ring[3].x, 0.07, ring[3].z}, {ring[2].x, 0.07, ring[2].z}, {ring[1].x, 0.07, ring[1].z}, {ring[0].x, 0.07, ring[0].z}}}, {0, 1, 0}, UVQ, toned(LEAF, 0.75), CLIPPED_T);
      flowers(out, ring, planting(a.x, a.z), 0.8, mnx, mnz, mxx, mxz);
    };
    struct Ahead { double x, z, nx, nz; };
    auto beside = [&](double px, double pz, double ux, double uz, double nx, double nz, double half, double chosen, const std::optional<Ahead>& ahead) {
      double pick = chosen;
      if (great) { if (pick < 0.45) return; pick = (pick - 0.45) / 0.55; }
      const int m = manner(px, pz);
      const int kind = m == 0 ? (pick < 0.38 ? 0 : pick < 0.73 ? 1 : pick < 0.9 ? 2 : 3) : m == 1 ? (pick < 0.3 ? 0 : pick < 0.6 ? 4 : pick < 0.8 ? 2 : pick < 0.92 ? 1 : 3) : (pick < 0.15 ? 0 : pick < 0.65 ? 3 : pick < 0.8 ? 2 : 1);
      if (kind == 0 || (great && kind != 1)) return;
      const Point here{px, pz}, next{px + ux * 3, pz + uz * 3};
      if (kind == 1) { shrubs(px, pz, nx, nz, half + 0.3, 1); return; }
      if (at(px + nx * (half + 1), pz + nz * (half + 1)) < 0.5 || at(next.x + nx * (half + 1), next.z + nz * (half + 1)) < 0.5) return;
      if (kind == 2) { border(here, next, nx, nz, half + 0.25, half + 1.65); return; }
      if (g.lawns) return;
      const double k = half + 0.25;
      const Point u{px + nx * k, pz + nz * k}, v = ahead ? Point{ahead->x + ahead->nx * k, ahead->z + ahead->nz * k} : Point{next.x + nx * k, next.z + nz * k};
      if (kind == 3) hoops(out, u, v);
      else boxHedge(out, u, v, 0.55, 0.42, HEDGE_FOOT, HEDGE, HEDGE_TOP, std::nullopt, std::nullopt);
    };
    const double RUN_ON = 18;
    for (const auto& w : g.ways) {
      if (!w.walk) continue;
      const Point a0 = w.pts[0];
      double left = 1.5, run = 0;
      for (size_t i = 1; i < w.pts.size(); i++) {
        const Point a = w.pts[i - 1], b = w.pts[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 0.2) continue;
        const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
        double d = left;
        for (; d < L; d += 3) {
          const double px = a.x + ux * d, pz = a.z + uz * d;
          if (!inTile(px, pz) || !inParkAt(px, pz)) continue;
          const double r = std::floor((run + d) / RUN_ON);
          size_t j = i; double e = d + 3;
          while (j < w.pts.size() - 1) {
            const double Lj = jsHypot({w.pts[j].x - w.pts[j - 1].x, w.pts[j].z - w.pts[j - 1].z});
            if (Lj < 0.2) { j++; continue; }
            if (e < Lj) break;
            e -= Lj; j++;
          }
          const Point A = w.pts[j - 1], B = w.pts[j];
          const double Lj = jsOr1(jsHypot({B.x - A.x, B.z - A.z}));
          const double vx = (B.x - A.x) / Lj, vz = (B.z - A.z) / Lj;
          for (double s : {1.0, -1.0}) {
            std::optional<Ahead> ahead;
            if (j != i) ahead = Ahead{A.x + vx * e, A.z + vz * e, -vz * s, vx * s};
            beside(px, pz, ux, uz, -uz * s, ux * s, w.half, noise(jsRound(a0.x * 2) + r * 3.1 + s * 0.31, jsRound(a0.z * 2) - r * 1.7 - s * 0.17), ahead);
          }
        }
        left = d - L;
        run += L;
      }
    }
    for (const auto& ring : g.paved) {
      double area = 0, n = 0;
      for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) { area += ring[j].x * ring[i].z - ring[i].x * ring[j].z; if (inParkAt(ring[i].x, ring[i].z)) n++; }
      if (n * 2 < (double)ring.size()) continue;
      const double out1 = -jsSign(area);
      double run = 0;
      for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        const Point a = ring[j], b = ring[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 0.2) continue;
        if (cutByTile(a, b)) { run += L; continue; }
        const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
        for (double d = 1.5; d < L; d += 3) {
          const double px = a.x + ux * d, pz = a.z + uz * d;
          beside(px, pz, ux, uz, -uz * out1, ux * out1, 0.05, noise(jsRound(ring[0].x) + std::floor((run + d) / RUN_ON) * 3.1, jsRound(ring[0].z) + 0.4), std::nullopt);
        }
        run += L;
      }
    }
    for (const auto& p : g.parks) {
      double area = 0;
      for (size_t i = 0, j = p.ring.size() - 1; i < p.ring.size(); j = i++) area += p.ring[j].x * p.ring[i].z - p.ring[i].x * p.ring[j].z;
      if (std::fabs(area) / 2 < 150) continue;
      const double inward = jsSign(area);
      for (size_t i = 0, j = p.ring.size() - 1; i < p.ring.size(); j = i++) {
        const Point a = p.ring[j], b = p.ring[i];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 2 || cutByTile(a, b)) continue;
        const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
        const double nx = -uz * inward, nz = ux * inward;
        const double n = jsMax(1, jsRound(L / 3));
        for (double c = 0; c < n; c++) {
          const double px = a.x + ((b.x - a.x) * (c + 0.5)) / n, pz = a.z + ((b.z - a.z) * (c + 0.5)) / n;
          const int m = manner(px, pz);
          const double on = noise(std::floor(px / (RUN + 4)) + 0.77, std::floor(pz / (RUN + 4)) + 0.23);
          if (on > (great ? 0.32 : m == 2 ? 0.48 : 0.64)) continue;
          const double off = 2.2 + noise(std::floor(px / 12), std::floor(pz / 12)) * 0.8;
          if (m == 1) {
            const Point q{px + nx * off, pz + nz * off};
            const double hh = 1.25 + noise(std::floor(px / 50), std::floor(pz / 50)) * 0.45;
            const double half = (L / n) / 2;
            const Point u{q.x - ux * half, q.z - uz * half}, v{q.x + ux * half, q.z + uz * half};
            if (at(u.x, u.z) >= 0.6 && at(v.x, v.z) >= 0.6) boxHedge(out, u, v, hh, 0.8, HEDGE_FOOT, HEDGE, HEDGE_TOP, std::nullopt, std::nullopt);
          } else shrubs(px, pz, nx, nz, off - 0.8, 1.25);
        }
      }
    }
    {
      const double CELL = wild ? 1e6 : 44;
      for (double cz = std::floor(z0 / CELL); cz * CELL < z0 + T; cz++) for (double cx = std::floor(x0 / CELL); cx * CELL < x0 + T; cx++) {
        const double ix = (cx + 0.15 + noise(cx, cz) * 0.7) * CELL, iz = (cz + 0.15 + noise(cz + 0.5, cx) * 0.7) * CELL;
        if (!inTile(ix, iz) || noise(cx + 0.25, cz + 0.75) > (great ? 0.15 : g.lawns ? 0.3 : 0.55) || at(ix, iz) < 4.5) continue;
        const int m = manner(ix, iz);
        const double seed = cx * 31 + cz * 17;
        if (m == 1) {
          const double t = noise(cx + 0.6, cz) * M_PI, dx = jsCos(t), dz = jsSin(t);
          for (double q = -2; q <= 2; q++) topiary(out, ix + dx * q * 2.4, iz + dz * q * 2.4, 1.1 + noise(cx, cz + q) * 0.3, 1, seed + q);
          continue;
        }
        const double count = 5 + std::floor(noise(cx + 0.9, cz) * 5);
        for (double q = 0; q < count; q++) {
          const double ang = q * 2.399 + seed, rad = 1.1 * std::sqrt(q + 0.5);
          shrub(out, ix + jsCos(ang) * rad, iz + jsSin(ang) * rad, 1.2 + noise(cx + q, cz) * 1.5, seed + q);
        }
      }
    }
    for (const auto& f : g.statues) {
      const double r = f.kind == "bust" ? 2.2 : 3;
      if (!inTile(f.x, f.z) || !inParkAt(f.x, f.z)) continue;
      bool room = at(f.x, f.z) >= r;
      for (int k = 0; k < 8 && room; k++) room = at(f.x + jsCos((k / 8.0) * 6.283) * r, f.z + jsSin((k / 8.0) * 6.283) * r) > 0.3;
      if (!room) continue;
      const int SIDES = 10;
      for (int k = 0; k < SIDES; k++) {
        const double a0 = ((double)k / SIDES) * M_PI * 2, a1 = ((double)(k + 1) / SIDES) * M_PI * 2;
        const double qs[4][2] = {{1.3, a0}, {r, a0}, {r, a1}, {1.3, a1}};
        std::vector<Point> ring;
        for (const auto& qt : qs) ring.push_back({f.x + jsCos(qt[1]) * qt[0], f.z + jsSin(qt[1]) * qt[0]});
        double mnx = INFINITY, mxx = -INFINITY, mnz = INFINITY, mxz = -INFINITY;
        for (const Point& q : ring) { mnx = jsMin(mnx, q.x); mxx = jsMax(mxx, q.x); mnz = jsMin(mnz, q.z); mxz = jsMax(mxz, q.z); }
        flowers(out, ring, planting(f.x, f.z) + 3, 0.8, mnx, mnz, mxx, mxz);
      }
    }
  }

  // garden.ts:814
  void plant(MeshBuilder& out, double tx, double tz) const {
    const std::string k = City::key(tx, tz);
    { auto it = pieces.find(k); if (it != pieces.end()) for (const Piece& p : it->second) {
      if (p.y0 > 0) {
        boxHedge(out, p.a, p.b, p.h, p.w, LIME_FOOT, LIME, LIME_TOP, p.prev, p.next, crownLook(p.y0));
        if (p.post) trunk(out, {(p.a.x + p.b.x) / 2, (p.a.z + p.b.z) / 2}, p.y0 + TRUNK_INTO, p.seed);
      } else boxHedge(out, p.a, p.b, p.h, p.w, HEDGE_FOOT, HEDGE, HEDGE_TOP, p.prev, p.next);
    } }
    { auto it = yews.find(k); if (it != yews.end()) for (size_t i : it->second) topiary(out, topiaryData[i], topiaryData[i + 1], topiaryData[i + 2], topiaryData[i + 3], (double)i); }
    const double bx0 = tx * tile, bz0 = tz * tile;
    auto it = beds.find(k);
    if (it != beds.end()) for (const Bed& b : it->second) {
      const double rx0 = jsMax(b.x0, bx0), rz0 = jsMax(b.z0, bz0), rx1 = jsMin(b.x1, bx0 + tile), rz1 = jsMin(b.z1, bz0 + tile);
      if (b.rose.has && b.rose.shape.role == rose::Role::Roses) rose::flowerBed(out, b.rose.flower, b.ring, b.rose.shape, b.seed, rx0, rz0, rx1, rz1);  // :828
      else if (b.rose.has) rose::flowerBorder(out, b.rose.flower, b.ring, b.seed, rx0, rz0, rx1, rz1);
      else flowers(out, b.ring, b.seed, b.step, rx0, rz0, rx1, rz1);
      if (b.rim) {
        const double eh = b.rose.has && b.rose.flower == rose::Flower::Rose ? rose::ROSE.EDGE_H : 0.35, ew = b.rose.has && b.rose.flower == rose::Flower::Rose ? rose::ROSE.EDGE_W : 0.3;  // :832
        const auto& Rg = b.ring; const int N = (int)Rg.size();
        auto dir = [&](int i) -> Point { const Point a = Rg[(i + N - 1) % N], c = Rg[i]; const double L = jsOr1(jsHypot({c.x - a.x, c.z - a.z})); return {(c.x - a.x) / L, (c.z - a.z) / L}; };
        for (int i = 0, j = N - 1; i < N; j = i++) {
          const Point a = Rg[j], c = Rg[i];
          if (std::floor(a.x / tile) == tx && std::floor(a.z / tile) == tz) boxHedge(out, a, c, eh, ew, HEDGE_FOOT, HEDGE, HEDGE_TOP, dir(j), dir((i + 1) % N));
        }
      }
    }
  }
};
}  // namespace gd

inline gd::GardenPlant* gardenPlantOf(City& c) {
  static std::map<const City*, std::unique_ptr<gd::GardenPlant>> m;
  auto it = m.find(&c);
  if (it == m.end()) {
    const Json& g = c.index["legacy"]["garden"];
    it = m.emplace(&c, g.type == Json::Obj ? std::make_unique<gd::GardenPlant>(g, City::TILE, c.proj ? &*c.proj : nullptr, &c.profile->places<places::FlowerGardens>()) : nullptr).first;
  }
  return it->second.get();
}

/** city.ts:5667-5726: this.gardenTiles()?.plant(...), the squares' lawn edges and planting */
inline void gardenSection(City& c, TileBuild& T, FurnitureOut& F) {
  using gd::Point;
  if (std::getenv("NOGARDEN")) return;
  gd::GardenPlant* g = gardenPlantOf(c);
  MeshBuilder& furniture = F.furniture;
  // every way here (this tile's and its neighbours'), for hedge_clear.hpp
  hz::Ctx& hc = hz::ctx(); hc.ways.clear(); hc.paved.clear(); hc.formal.clear(); hc.src = "mapped"; hc.on = true; hc.cure = !std::getenv("NOHEDGECUT");
  struct Off { ~Off() { hz::ctx().on = false; } } off;
  for (const PackedEdge& e : F.kerbEdges) {
    if (!onSurface(e)) continue;
    const auto xz = unpackPoints(e.points);
    const int kind = e.kind == "cycleway" ? 1 : e.foot ? 0 : 2;
    for (size_t i = 1; i < xz.size(); i++) hc.ways.push_back({xz[i - 1].x, xz[i - 1].z, xz[i].x, xz[i].z, e.width / 2 + (e.foot ? 0 : e.walk), kind});
  }
  if (const auto* al = c.areasIn.find(T.k)) for (const AreaIn& a : *al) if (a.kind == "paved") {
    hz::Ring pr; auto add = [&](const Flat& f) { std::vector<hz::XZp> r; for (const XZ& p : unpackPoints(f)) r.push_back({p.x, p.z}); pr.r.push_back(std::move(r)); };
    add(a.ring); for (const Flat& h : a.holes) add(h); hc.paved.push_back(std::move(pr));
  }
  hc.index();
  if (g) for (const auto& f : g->formal) { std::vector<hz::XZp> r; for (const Point& p : f) r.push_back({p.x, p.z}); hc.formal.push_back(std::move(r)); }
  if (!g) return;
  if (std::getenv("GDBG")) fprintf(stderr,"start %zu\n", furniture.positions.size()/3);
  g->plant(furniture, T.tx, T.tz);
  if (std::getenv("GDBG")) fprintf(stderr,"plant %zu\n", furniture.positions.size()/3);
  const std::vector<AreaIn> noAreas;
  const auto* ap = c.areasIn.find(T.k);
  const std::vector<AreaIn>& areasHere = ap ? *ap : noAreas;
  auto ringOf = [](const Flat& f) { std::vector<Point> r; for (const XZ& p : unpackPoints(f)) r.push_back({p.x, p.z}); return r; };
  auto onDeck = [&](const std::vector<Point>& r) { for (const FSeg& q : F.deckSegs) if (gd::ringHas(r, q.a.x, q.a.z)) return true; return false; };
  std::vector<const AreaIn*> parkAreas;
  for (const AreaIn& a : areasHere) if (a.kind == "park" && !onDeck(ringOf(a.ring))) parkAreas.push_back(&a);
  std::vector<std::vector<Point>> parks;
  for (const AreaIn* a : parkAreas) parks.push_back(ringOf(a->ring));
  if (parks.empty()) return;
  if (std::getenv("NOSQ")) return;
  bool greatPark = false;
  for (const auto& r : parks) { double m = 0; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) m += r[j].x * r[i].z - r[i].x * r[j].z; if (std::fabs(m) / 2 > City::TILE * City::TILE * 0.75) { greatPark = true; break; } }
  if (!greatPark && !std::getenv("NOLE")) for (const AreaIn& a : areasHere) {
    if (a.kind != "grass") continue;
    const auto lawn = ringOf(a.ring);
    for (const auto& r : parks) if (gd::ringHas(r, lawn[0].x, lawn[0].z)) { g->lawnEdge(furniture, lawn, T.tx, T.tz); break; }
  }
  if (c.profile->traits.gardenWalks) {
    gd::SquareGround sg;
    for (const AreaIn* a : parkAreas) { gd::SquareGround::Park p; p.ring = ringOf(a->ring); for (const Flat& h : a->holes) p.holes.push_back(ringOf(h)); sg.parks.push_back(std::move(p)); }
    for (const AreaIn& a : areasHere) if (a.kind != "park" && a.kind != "grass") sg.closed.push_back(ringOf(a.ring));
    if (const auto* bl = c.buildingsIn.find(T.k)) for (const PackedBuilding& b : *bl) sg.closed.push_back(ringOf(b.ring));
    for (const auto& pg : c.pavedGrounds) { std::vector<Point> r; for (const XZ& p : pg.ring) r.push_back({p.x, p.z}); sg.closed.push_back(std::move(r)); }
    for (const AreaIn& a : areasHere) if (a.kind == "paved") sg.paved.push_back(ringOf(a.ring));
    if (const auto* tl = c.tracksIn.find(T.k)) for (const TrackSeg& r : *tl) sg.ways.push_back({{{r.ax, r.az}, {r.bx, r.bz}}, 3, false});
    for (const PackedEdge& e : F.kerbEdges) {
      if (!onSurface(e)) continue;
      const bool narrow = e.foot && e.kind != "pedestrian" && e.kind != "steps";
      gd::SquareGround::Way w;
      for (const XZ& p : unpackPoints(e.points)) w.pts.push_back({p.x, p.z});
      w.half = narrow ? jsMin(e.width, 2.2) / 2 + 0.2 : e.foot ? e.width / 2 + 0.3 : e.width / 2 + e.walk + 0.5;
      w.walk = e.foot && !e.crossing && (e.kind == "footway" || e.kind == "path" || e.kind == "pedestrian");
      sg.ways.push_back(std::move(w));
    }
    for (const AreaIn& a : areasHere) {
      if (a.kind != "grass") continue;
      const auto r = ringOf(a.ring);
      for (const auto& q : parks) if (gd::ringHas(q, r[0].x, r[0].z)) { sg.lawns = true; break; }
      if (sg.lawns) break;
    }
    if (const auto* pl = c.pointsIn.find(T.k)) for (const PackedFurniture& f : *pl) if (f.kind == "statue" || f.kind == "bust" || f.kind == "sculpture") sg.statues.push_back({f.x, f.z, f.kind});
    if (std::getenv("GDBG")) fprintf(stderr,"lawn %zu\n", furniture.positions.size()/3);
    g->squarePlanting(furniture, sg, T.tx, T.tz);
    if (std::getenv("GDBG")) fprintf(stderr,"sq %zu\n", furniture.positions.size()/3);
  }
}

}  // namespace geo
