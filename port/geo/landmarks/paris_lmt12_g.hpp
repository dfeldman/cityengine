// lmT12 g: paris/equestrian.ts (louisXIV, fochTrocadero), paris/place-concorde.ts (placeConcorde, concordeGatePier, marlyPedestal), paris/fountains.ts.
// These builders take no fit (the TS signatures are (out) or (out, _fit)); the wrappers ignore it.
#pragma once
#include <array>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "paris_monuments_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../painted_water.hpp"
#include "paris_fountains_fine.hpp"

namespace geo {

// ---- equestrian.ts
namespace equestrian_ts {
inline void horseman(MeshBuilder& out, double plinth, bool rearing, const std::string& stoneHex, bool withStone = true) {  // equestrian.ts:8
  const Rgb stone = hex(stoneHex);
  const Rgb bronze{0.24, 0.27, 0.22};
  if (withStone) {
    block(out, -2.2, 2.2, -3.4, 3.4, 0, 0.5, shade(stone, 0.92));
    block(out, -1.8, 1.8, -3, 3, 0.5, plinth - 0.4, stone);
    block(out, -2, 2, -3.2, 3.2, plinth - 0.4, plinth, shade(stone, 1.04));
  }
  const double y = plinth;
  const double lift = rearing ? 0.7 : 0;
  const double tilt = rearing ? 0.55 : 0;
  auto body = [&](double t) -> V3 { return {0, y + 1.6 + lift + t * tilt, -t * 1.1}; };
  beam(out, body(-1), body(1), 0.55, bronze);
  const V3 neckTop{0, y + 2.7 + lift + tilt * 1.6, -1.55};
  beam(out, body(0.9), neckTop, 0.3, bronze);
  beam(out, neckTop, {0, neckTop[1] - 0.35, -2.1}, 0.2, bronze);
  for (double x : {-0.3, 0.3}) {
    beam(out, {x, y + 1.3 + lift * 0.2, 1.0}, {x, y, 1.15}, 0.14, bronze);
    if (rearing) {
      beam(out, {x, body(1)[1] - 0.4, -1.05}, {x, body(1)[1] - 0.9, -1.55}, 0.13, bronze);
      beam(out, {x, body(1)[1] - 0.9, -1.55}, {x, body(1)[1] - 1.5, -1.3}, 0.12, bronze);
    } else {
      beam(out, {x, y + 1.3, -1.0}, {x, y, x > 0 ? -1.3 : -0.9}, 0.14, bronze);
    }
  }
  beam(out, body(-1), {0, y + 0.9, 1.9}, 0.12, bronze);
  const V3 seat{0, body(0.1)[1] + 0.55, -0.15};
  for (double x : {-0.45, 0.45}) beam(out, {x, seat[1], seat[2]}, {x, seat[1] - 0.8, seat[2] - 0.2}, 0.1, bronze);
  prism(out, 0, seat[2], seat[1], seat[1] + 0.95, 0.28, 8, bronze, FIXED, 0.22);
  prism(out, 0, seat[2], seat[1] + 0.95, seat[1] + 1.3, 0.15, 8, bronze, FIXED, 0.13);
  beam(out, {0.25, seat[1] + 0.85, seat[2]}, {0.55, seat[1] + 1.55, seat[2] - 0.4}, 0.07, bronze);
  box(out, 0.58, seat[1] + 1.62, seat[2] - 0.45, 0.05, 0.12, 0.05, bronze, FIXED);
}
}  // namespace
inline void louisXIV(MeshBuilder& out, const Fit&) { equestrian_ts::horseman(out, 8.5, true, "#d9d0bd"); }  // equestrian.ts:46
inline void fochTrocadero(MeshBuilder& out, const Fit&) {  // equestrian.ts:62
  const double height = 8, platW = 5.0, platL = 7.6, platH = 0.6, plinthW = 2.8, plinthL = 4.6, plinthH = 0.5, shaftW = 1.8, shaftL = 2.0;
  const int finN = 3;
  const double finT = 0.4, finStep = 0.45, finDrop = 1.3;
  const std::string stoneHex = "#d6cdb8";
  const Rgb stone = hex(stoneHex);
  auto slab = [&](double w, double l, double y0, double y1, const Rgb& col) { block(out, -w / 2, w / 2, -l / 2, l / 2, y0, y1, col); };
  const double top = height;
  const double y0 = platH + plinthH;
  slab(platW, platL, 0, platH, shade(stone, 0.88));
  slab(plinthW, plinthL, platH, y0, shade(stone, 0.94));
  const double len = shaftL + finN * finT;
  const double zHead = -len / 2;
  block(out, -shaftW / 2, shaftW / 2, zHead, zHead + shaftL, y0, top, stone);
  for (int i = 0; i < finN; i++) {
    const double z0 = zHead + shaftL + i * finT;
    const double h = top - finDrop - i * finStep;
    block(out, -shaftW / 2, shaftW / 2, z0, z0 + finT, y0, h, shade(stone, 0.96 - 0.02 * i));
  }
  equestrian_ts::horseman(out, height, false, stoneHex, false);
}

// ---- place-concorde.ts
namespace place_concorde_ts {
constexpr double PI = 3.141592653589793;
struct Pt { double x, z; };
struct Seg { double x0, z0, x1, z1; };
constexpr double BAL_base = 0.3, BAL_h = 0.65, BAL_rail = 0.14, BAL_w = 0.42, BAL_step = 0.55;
TUNE(double, CONCORDE_POOL, 11); TUNE(double, CONCORDE_POOL_H, 0.42); TUNE(double, CONCORDE_JET_UP, 11); TUNE(double, CONCORDE_JET_IN, 2.85);
/** PORT-ONLY: the stone pool round the foot (the city's own water there lies under the paving), the figures' jets up into the lower basin, the basins running over; and the figures bronze all through */
inline void concordeWater(MeshBuilder& out, double cx, double cz, size_t vertex0) {
  static const double BRONZE = surfaceTag("copper");   // untagged, faces this dark are taken for window glass (shaders/landmark-surface.gdshaderinc)
  for (size_t i = vertex0 + 3; i < out.colors.size(); i += 4) if (out.colors[i - 3] < 0.4 && out.colors[i - 1] < 0.4) out.colors[i] = BRONZE;
  const Rgb kerb{0.72, 0.69, 0.62}; const int N = 40; std::vector<P2> pool; auto at = [&](double a, double r) { return P2{cx + jsSin(a) * r, cz + jsCos(a) * r}; };
  const double R = CONCORDE_POOL, H = CONCORDE_POOL_H;
  for (int i = 0; i < N; i++) {
    const double a = i * 2 * PI / N, b = (i + 1) * 2 * PI / N, m = (a + b) / 2, nx = jsSin(m), nz = jsCos(m); const P2 i0 = at(a, R), i1 = at(b, R), o0 = at(a, R + 0.55), o1 = at(b, R + 0.55); pool.push_back(i0);
    const std::array<std::array<double, 2>, 4> U{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
    out.quad({{{o0.x, 0, o0.z}, {o1.x, 0, o1.z}, {o1.x, H, o1.z}, {o0.x, H, o0.z}}}, {nx, 0, nz}, U, kerb, FIXED);
    out.quad({{{i1.x, 0, i1.z}, {i0.x, 0, i0.z}, {i0.x, H, i0.z}, {i1.x, H, i1.z}}}, {-nx, 0, -nz}, U, kerb, FIXED);
    out.quad({{{o0.x, H, o0.z}, {o1.x, H, o1.z}, {i1.x, H, i1.z}, {i0.x, H, i0.z}}}, {0, 1, 0}, U, kerb, FIXED);
  }
  out.water.push_back(water::poolF(pool, H * 0.7, {0.10, 0.17, 0.17}));
  for (int i = 0; i < 6; i++) { const double a = i * PI / 3 + 0.52; out.water.push_back(water::jetF({cx + jsSin(a) * 8.6, 1.5, cz + jsCos(a) * 8.6}, {-jsSin(a) * CONCORDE_JET_IN, CONCORDE_JET_UP, -jsCos(a) * CONCORDE_JET_IN}, 0.07, 0.2, true, 5.6)); }
  for (int i = 0; i < 8; i++) { const double a = i * PI / 4; out.water.push_back(water::jetF({cx, 9.9, cz}, {jsSin(a) * 1.1, 3.2, jsCos(a) * 1.1}, 0.05, 0.2, true, 8.8)); }
  for (int i = 0; i < 24; i += 2) for (int up = 0; up < 2; up++) {   // over the rims, a ribbon at every second lip
    const double r = up ? 2.68 : 5.33, y = up ? 8.84 : 5.64, a = i * PI / 12, b = a + PI / 16; const P2 p = at(a, r), q = at(b, r); out.water.push_back(water::sheetF({q.x, y, q.z}, {p.x, y, p.z}, 0.25, up ? 3.2 : y - H * 0.7));
  }
}
inline void fountain(MeshBuilder& out, double cx, double cz, const Rgb& gold, const Rgb& bronze) {  // place-concorde.ts:107
  const size_t vertex0 = out.colors.size();
  const Rgb dark = shade(bronze, 0.8);
  const Rgb water{0.3, 0.42, 0.48};
  for (int i = 0; i < 6; i++) {
    const double a = (double(i) / 6) * PI * 2;
    const double nx = jsSin(a), nz = jsCos(a);
    const double tx = nz, tz = -nx;
    const double x = cx + nx * 3.6, z = cz + nz * 3.6;
    prism(out, x, z, 0, 1.3, 1, 6, dark, FIXED, 0.85);
    beam(out, {x, 1.55, z}, {x - nx * 0.45, 3.25, z - nz * 0.45}, 0.55, bronze, 0.46);
    prism(out, x - nx * 0.55, z - nz * 0.55, 3.3, 3.95, 0.3, 6, bronze, FIXED, 0.22);
    for (double s : {-1.0, 1.0}) {
      beam(out, {x + tx * s * 0.45, 1.25, z + tz * s * 0.45}, {x + nx * 1.2 + tx * s * 0.55, 1.05, z + nz * 1.2 + tz * s * 0.55}, 0.27, bronze);
      beam(out, {x + tx * s * 0.55, 2.8, z + tz * s * 0.55}, {x + nx * 0.9 + tx * s * 0.38, 2.1, z + nz * 0.9 + tz * s * 0.38}, 0.15, bronze);
    }
    beam(out, {x + nx * 0.55, 2.05, z + nz * 0.55}, {x + nx * 1.5, 1.45, z + nz * 1.5}, 0.24, dark);
    box(out, x + nx * 1.55, 1.42, z + nz * 1.55, 0.13, 0.13, 0.13, gold, FIXED);
    const double dx = cx + jsSin(a + 0.52) * 9.2, dz = cz + jsCos(a + 0.52) * 9.2;
    const double dn0 = jsSin(a + 0.52), dn1 = jsCos(a + 0.52);
    beam(out, {dx - dn0 * 0.9, 0.2, dz - dn1 * 0.9}, {dx, 1.5, dz}, 0.34, dark);
    beam(out, {dx, 1.5, dz}, {dx + dn0 * 0.9, 0.5, dz + dn1 * 0.9}, 0.3, dark);
  }
  prism(out, cx, cz, 0, 4.4, 1.7, 12, bronze, FIXED, 1.25);
  prism(out, cx, cz, 4.4, 5.4, 1.3, 20, bronze, FIXED, 5.2, false);
  prism(out, cx, cz, 5.4, 5.65, 5.2, 20, gold, FIXED, 5.3, false);
  prism(out, cx, cz, 5.45, 5.5, 5.15, 20, water, FIXED);
  prism(out, cx, cz, 5.5, 8, 0.8, 10, bronze, FIXED, 0.5);
  for (int i = 0; i < 3; i++) {
    const double a = (double(i) / 3) * PI * 2;
    const double x = cx + jsSin(a) * 1.05, z = cz + jsCos(a) * 1.05;
    prism(out, x, z, 5.5, 6.9, 0.3, 5, bronze, FIXED, 0.22);
    prism(out, x, z, 6.9, 7.45, 0.21, 5, gold, FIXED, 0.14);
  }
  prism(out, cx, cz, 8, 8.7, 0.5, 14, bronze, FIXED, 2.6, false);
  prism(out, cx, cz, 8.7, 8.85, 2.6, 14, gold, FIXED, 2.65, false);
  prism(out, cx, cz, 8.72, 8.76, 2.55, 14, water, FIXED);
  prism(out, cx, cz, 8.76, 9.9, 0.32, 8, gold, FIXED, 0.08);
  if (painted_water::ON) {   // PORT-ONLY: and each fountain on its own ground, 64 m from the obelisk's
    const size_t w0 = out.water.size(); concordeWater(out, cx, cz, vertex0); double up = -1e9; if (painted_water::GROUND) for (int i = 0; i < 8; i++) up = std::max(up, painted_water::GROUND(cx + jsSin(i * PI / 4) * CONCORDE_POOL, cz + jsCos(i * PI / 4) * CONCORDE_POOL));
    if (up > -1e8) { for (size_t i = vertex0 / 4 * 3 + 1; i < out.positions.size(); i += 3) out.positions[i] += up; for (size_t i = w0; i < out.water.size(); i++) if (out.water[i].hasLand) out.water[i].land += up; water::liftFrom(out.water, w0, up); }
  }
}
inline void balustrade(MeshBuilder& out, double x0, double z0, double x1, double z1, const Rgb& c) {  // :147
  const double L = jsHypot({x1 - x0, z1 - z0});
  const double tx = (x1 - x0) / L, tz = (z1 - z0) / L;
  const double a0 = x0 + tx * 0.6, a1 = z0 + tz * 0.6, b0 = x1 - tx * 0.6, b1 = z1 - tz * 0.6;
  const double top = BAL_base + BAL_h;
  strut(out, {a0, BAL_base / 2, a1}, {b0, BAL_base / 2, b1}, BAL_w, BAL_base, shade(c, 0.92), FIXED);
  const double n = jsMax(1, jsRound((L - 1.2) / BAL_step));
  for (int k = 0; k < n; k++) {
    const double f = (k + 0.5) / n;
    prism(out, a0 + (b0 - a0) * f, a1 + (b1 - a1) * f, BAL_base, top, 0.1, 4, c, FIXED, 0.07, false);
  }
  strut(out, {a0, top + BAL_rail / 2, a1}, {b0, top + BAL_rail / 2, b1}, BAL_w, BAL_rail, c, FIXED);
}
inline void city(MeshBuilder& out, double x, double z) {  // :166
  const Rgb c{0.72, 0.69, 0.62};
  const Rgb trim = shade(c, 1.08);
  const double a = jsAtan2(x, z);
  const double nx = -jsSin(a), nz = -jsCos(a);
  prism(out, x, z, 0, 5.2, 3.6, 8, c, FIXED);
  prism(out, x, z, 5.2, 5.8, 4, 8, trim, FIXED);
  prism(out, x, z, 5.8, 6.7, 2.7, 8, c, FIXED, 2.4);
  box(out, x + nx * 3.5, 1.5, z + nz * 3.5, 0.75, 1.4, 0.75, {0.2, 0.2, 0.2}, FIXED);
  prism(out, x, z, 6.7, 7.9, 1.4, 6, shade(c, 0.95), FIXED, 1.1);
  beam(out, {x, 8.1, z}, {x + nx * 1.25, 7.6, z + nz * 1.25}, 0.72, trim, 0.5);
  beam(out, {x + nx * 1.25, 7.6, z + nz * 1.25}, {x + nx * 1.45, 6.8, z + nz * 1.45}, 0.42, trim);
  beam(out, {x, 7.9, z}, {x, 9.75, z}, 0.72, trim, 0.72);
  prism(out, x, z, 9.75, 10.6, 0.4, 6, trim, FIXED, 0.3);
  prism(out, x, z, 10.55, 10.95, 0.42, 6, c, FIXED, 0.45);
}
constexpr double GP_w = 2.4, GP_d = 3.2, GP_h = 4.6;
inline double pedestal(MeshBuilder& out, double w, double d, double h) {  // :200
  const Rgb PIER_STONE{0.76, 0.73, 0.66};
  box(out, 0, 0.25, 0, w / 2 + 0.2, 0.25, d / 2 + 0.2, shade(PIER_STONE, 0.9), FIXED);
  box(out, 0, 0.5 + (h - 0.9) / 2, 0, w / 2, (h - 0.9) / 2, d / 2, PIER_STONE, FIXED);
  box(out, 0, h - 0.2, 0, w / 2 + 0.18, 0.2, d / 2 + 0.18, shade(PIER_STONE, 1.06), FIXED);
  return h;
}
}  // namespace
// PORT-ONLY: the eight cities on their pavilions and the two winged horses are models (public/landmarks/paris-statues.json concorde-city-*, paris-statues-img2glb.json
// la-renommee-…, mercure-…); false: the TypeScript's block figures again
constexpr bool CONCORDE_MODELS = true;
/** the gate's pier: plinth, a dado with a framed panel on each side, cornice; long the way the horse goes (x). Its top is y = GP_h, the rows' `raise` */
inline void gatePier(MeshBuilder& out) {
  using namespace place_concorde_ts;
  const Rgb s{0.76, 0.73, 0.66}; const double X = 1.75, Z = 1.15, h = GP_h;
  auto slab = [&](double y0, double y1, double o, double t) { box(out, 0, (y0 + y1) / 2, 0, X + o, (y1 - y0) / 2, Z + o, shade(s, t), FIXED); };
  slab(-0.4, 0.45, 0.24, 0.88); slab(0.45, 0.62, 0.16, 1.0); slab(0.62, 0.72, 0.08, 0.95); slab(0.72, h - 0.62, 0, 1.0);
  slab(h - 0.62, h - 0.52, 0.07, 0.96); slab(h - 0.52, h - 0.3, 0.02, 1.0); slab(h - 0.3, h - 0.18, 0.14, 1.02); slab(h - 0.18, h, 0.24, 1.06);
  const double y0 = 1.02, y1 = h - 0.92, r = 0.05, w = 0.13;   // the frames
  for (double k : {-1.0, 1.0}) {
    for (double y : {y0, y1}) { box(out, 0, y, k * Z, X - 0.28, w / 2, r, shade(s, 1.05), FIXED); box(out, k * X, y, 0, r, w / 2, Z - 0.28, shade(s, 1.05), FIXED); }
    for (double e : {-1.0, 1.0}) { box(out, e * (X - 0.34), (y0 + y1) / 2, k * Z, w / 2, (y1 - y0) / 2, r, shade(s, 1.05), FIXED); box(out, k * X, (y0 + y1) / 2, e * (Z - 0.34), r, (y1 - y0) / 2, w / 2, shade(s, 1.05), FIXED); }
  }
}
inline void placeConcorde(MeshBuilder& out, const Fit&) {  // place-concorde.ts:30
  using namespace place_concorde_ts;
  const Rgb granite{0.71, 0.61, 0.55}, plinth{0.55, 0.54, 0.52}, gold{0.86, 0.68, 0.28}, bronze{0.2, 0.27, 0.23}, hier{0.55, 0.45, 0.4};
  const double CITIES[8][2] = {{85, 88}, {68, 121}, {-85, 88}, {-68, 121}, {85, -88}, {68, -121}, {-85, -87}, {-68, -121}};
  const std::vector<place_concorde_ts::Pt> ROSTRAL = {{85, -15}, {85, 16}, {85, -51}, {85, 50}, {-85, -30}, {-85, 31}, {25, 123}, {-26, 123}, {25, -123}, {-25, -123}, {-85, 58}, {-85, -57}};
  const std::vector<Seg> BALUSTRADE = {{85, 16, 85, 85}, {85, -15, 85, -85}, {-85, 31, -85, 85}, {-85, -30, -85, -84},
                                       {25, 123, 65, 123}, {-26, 123, -65, 123}, {25, -123, 65, -123}, {-25, -123, -65, -123}};
  box(out, 0, 1.2, 0, 3.2, 1.2, 3.2, plinth, FIXED);
  box(out, 0, 4.4, 0, 2.3, 2, 2.3, plinth, FIXED);
  box(out, 0, 6.6, 0, 2.5, 0.2, 2.5, plinth, FIXED);
  for (double s : {-1.0, 1.0}) {
    const double XW[2][2] = {{-1.2, 0.7}, {0.3, 1}};
    for (const auto& xw : XW) {
      const double x = xw[0], w = xw[1];
      out.quad({{{x, 3.4, s * 2.33}, {x + w, 3.4, s * 2.33}, {x + w, 5.4, s * 2.33}, {x, 5.4, s * 2.33}}}, {0, 0, s}, UVQ, gold, FIXED);
    }
  }
  prism(out, 0, 0, 6.8, 29.6, 1.25, 4, granite, FIXED, 0.85);
  for (int f = 0; f < 4; f++) {
    const double a = (double(f) / 4) * PI * 2;
    const double nx = jsSin(a), nz = jsCos(a);
    const double tx = jsCos(a), tz = -jsSin(a);
    for (double off : {-0.5, 0.0, 0.5}) {
      for (int i = 0; i < 22; i++) {
        const double y0 = 8.2 + i * 0.93;
        const double y1 = y0 + 0.62 + ((i * 7) % 3) * 0.08;
        auto half = [](double y) { return (1.25 + (0.85 - 1.25) * ((y - 6.8) / 22.8)) * 0.7071067811865476; };
        const double w = 0.18 * (0.8 + ((i * 13) % 5) * 0.08);
        auto P = [&](double y, double u) -> V3 {
          const double h = half(y);
          return {nx * (h + 0.015) + tx * u * (h / 0.88), y, nz * (h + 0.015) + tz * u * (h / 0.88)};
        };
        out.quad({{P(y0, off - w), P(y0, off + w), P(y1, off + w), P(y1, off - w)}}, {nx, 0.02, nz}, UVQ, hier, FIXED);
      }
    }
  }
  prism(out, 0, 0, 29.6, 31.4, 0.85, 4, gold, FIXED, 0.02);
  for (double sz : {-1.0, 1.0}) fountain(out, 0, sz * 64, gold, bronze);
  if (!CONCORDE_MODELS) for (const auto& c : CITIES) city(out, c[0], c[1]);
  const Rgb stone{0.74, 0.71, 0.64};
  for (const Seg& s : BALUSTRADE) balustrade(out, s.x0, s.z0, s.x1, s.z1, stone);
  for (const place_concorde_ts::Pt& p : ROSTRAL) {
    const double x = p.x, z = p.z;
    prism(out, x, z, 0, 0.8, 0.9, 8, plinth, FIXED);
    prism(out, x, z, 0.8, 7.4, 0.32, 10, bronze, FIXED, 0.26);
    for (double y : {2.8, 4.2}) {
      for (int k = 0; k < 4; k++) {
        const double a = (double(k) / 4) * PI * 2 + (y > 3 ? PI / 4 : 0);
        beam(out, {x, y, z}, {x + jsSin(a) * 0.7, y + 0.1, z + jsCos(a) * 0.7}, 0.08, gold);
      }
    }
    for (int k = 0; k < 4; k++) {
      const double a = (double(k) / 4) * PI * 2;
      box(out, x + jsSin(a) * 0.45, 7.7, z + jsCos(a) * 0.45, 0.14, 0.26, 0.14, {0.95, 0.9, 0.75}, 0.5);
    }
    prism(out, x, z, 7.4, 8.4, 0.12, 6, gold, FIXED, 0.05);
  }
}
inline void concordeGatePier(MeshBuilder& out, const Fit&) {  // :213
  using namespace place_concorde_ts;
  if (CONCORDE_MODELS) { gatePier(out); return; }
  monuments::horseman(out, 0, pedestal(out, GP_w, GP_d, GP_h), 0, -PI / 2, {0.84, 0.81, 0.74}, 1, true);
}
inline void marlyPedestal(MeshBuilder& out, const Fit&) {  // :217
  const Rgb MARLY_STONE{0.70, 0.67, 0.60};   // (the TS's 0.6, 0.62, 0.67 reads as glass here)
  const double MARLY_SINK = 0.5;
  struct Part { double sx, sz, top; };
  const Part parts[7] = {{2.8, 3.9, 0.45}, {2.6, 3.7, 1.7}, {2.45, 3.5, 1.95}, {2.2, 3.2, 5.15}, {2.45, 3.45, 5.75}, {2.8, 3.8, 6.15}, {2.3, 3.2, 6.6}};
  const double tone[7] = {0.9, 0.97, 1.03, 1, 1.06, 1.06, 0.94};
  double y = 0;
  for (int i = 0; i < 7; i++) {
    const Part& p = parts[i];
    const double top = p.top + MARLY_SINK;
    box(out, 0, (y + top) / 2, 0, p.sx / 2, (top - y) / 2, p.sz / 2, shade(MARLY_STONE, tone[i]), FIXED);
    y = top;
  }
}

// ---- fountains.ts
inline void fontaineInnocents(MeshBuilder& out, const Fit&) {  // fountains.ts:8
  if (fkit::on()) return fine_fountains::innocents(out);   // (port)
  const Rgb stone = hex("#e3dac6");
  const Rgb water{0.4, 0.55, 0.62};
  for (int i = 0; i < 4; i++) {
    const double r = 9 - i * 1.4;
    block(out, -r, r, -r, r, i * 0.55, (i + 1) * 0.55, shade(stone, 0.9 + i * 0.02));
    const double X[4][4] = {{-r, r, -r - 0.02, -r}, {-r, r, r, r + 0.02}, {-r - 0.02, -r, -r, r}, {r, r + 0.02, -r, r}};
    for (const auto& v : X) block(out, v[0], v[1], v[2], v[3], i * 0.55, (i + 1) * 0.55, water);
  }
  const double b0 = 2.2;
  const double w = 4.2;
  const double SXZ[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  for (const auto& s : SXZ) block(out, s[0] * w - 1, s[0] * w + 1, s[1] * w - 1, s[1] * w + 1, b0, b0 + 9, stone);
  for (int k = 0; k < 4; k++) {
    MeshBuilder f;
    archedPane(f, -0.05, 0, b0, 6.4, 8.2, {0.34, 0.33, 0.31});
    for (double x : {-3.9, -3.4, 3.4, 3.9}) pane(f, Face::mz, -0.12, x, b0, 0.35, 8.5, shade(stone, 1.05), 0.02);
    block(f, -w - 1.1, w + 1.1, -1.2, 0.2, b0 + 9, b0 + 10.2, shade(stone, 1.03));
    pediment(f, -w - 1.1, w + 1.1, -1.2, b0 + 10.2, 2.4, 1.4, stone);
    placed(out, f, (k * 3.141592653589793) / 2, jsSin((k * 3.141592653589793) / 2) * -w, jsCos((k * 3.141592653589793) / 2) * -w);
  }
  prism(out, 0, 0, b0 + 10.2, b0 + 13.5, w + 0.5, 16, hex("#8a8f8c"), FIXED, 0.6);
  prism(out, 0, 0, b0 + 13.5, b0 + 14.6, 0.6, 8, stone, FIXED, 0.2);
}
inline void fontaineSaintMichel(MeshBuilder& out, const Fit&) {  // :36
  const Rgb stone = hex("#e1d7c2");
  const Rgb red{0.58, 0.28, 0.24}, bronze{0.3, 0.34, 0.29}, water{0.4, 0.55, 0.62};
  block(out, -9, 9, -6, 0, 0, 0.6, shade(stone, 0.92));
  block(out, -8.5, 8.5, -5.5, -0.3, 0.55, 0.6, water);
  block(out, -5, 5, -2.8, 0, 0.6, 1.8, shade(stone, 0.95));
  block(out, -4.8, 4.8, -2.82, -2.8, 0.6, 1.8, water);
  block(out, -8, 8, -0.8, 0, 0, 26, stone);
  for (double x : {-6.4, -4.0, 4.0, 6.4}) {
    prism(out, x, -1.6, 2, 15, 0.55, 12, red, FIXED, 0.5);
    box(out, x, 15.3, -1.6, 0.75, 0.3, 0.75, stone, FIXED);
    box(out, x, 16.8, -1.6, 0.5, 0.8, 0.9, bronze, FIXED);
  }
  block(out, -8, 8, -2.4, 0, 15.6, 17.2, shade(stone, 1.03));
  MeshBuilder f;
  archedPane(f, -0.85, 0, 2.2, 5.2, 12.2, {0.3, 0.29, 0.27});
  placed(out, f, 0, 0, 0);
  box(out, 0, 5.3, -1.4, 0.9, 1.2, 0.8, bronze, FIXED);
  prism(out, 0, -1.4, 6.5, 10.5, 0.6, 8, bronze, FIXED, 0.35);
  box(out, 0.9, 10.2, -1.4, 0.9, 0.12, 0.05, bronze, FIXED);
  box(out, -0.7, 9.6, -1.2, 0.1, 1.4, 0.6, bronze, FIXED);
  for (double x : {-3.0, 3.0}) box(out, x, 2.2, -2.3, 0.6, 0.45, 0.9, bronze, FIXED);
  block(out, -7.6, 7.6, -1.6, 0, 17.2, 22, stone);
  for (double x : {-6.4, -4.0, 4.0, 6.4}) prism(out, x, -1.9, 17.2, 20.3, 0.45, 8, shade(stone, 0.85), FIXED, 0.35);
  pediment(out, -8, 8, -1.8, 22, 3.4, 1.8, stone);
}

namespace flamme_ts {
constexpr double PI = 3.141592653589793;
constexpr double starH = 1.2, starTop = 1.45, starArm = 4.6, starIn = 1.9, starTip = 0.12, drumR = 1.05, drumH = 2.3, bodyH = 2.95, bodyR = 1.85, bodyFoot = 0.85, bodyFull = 0.5, bodySwell = 0.14, bodyLean = 0.55;
constexpr int licks = 7;
using P5 = std::array<double, 5>;
inline std::vector<P5> spline(const std::vector<P5>& cs, int n) {  // fountains.ts:107
  std::vector<P5> out;
  for (int k = 0; k < n; k++) {
    const double t = (double(k) / (n - 1)) * (double(cs.size()) - 1);
    const int i = int(std::min(double(cs.size()) - 2, std::floor(t)));
    const double f = t - i;
    const P5& a = cs[std::max(0, i - 1)];
    const P5& b = cs[i];
    const P5& c = cs[i + 1];
    const P5& d = cs[std::min(int(cs.size()) - 1, i + 2)];
    P5 r;
    for (int q = 0; q < 5; q++) r[q] = 0.5 * (2 * b[q] + (c[q] - a[q]) * f + (2 * a[q] - 5 * b[q] + 4 * c[q] - d[q]) * f * f + (3 * b[q] - a[q] - 3 * c[q] + d[q]) * f * f * f);
    out.push_back(r);
  }
  return out;
}
inline void rings(MeshBuilder& out, const std::vector<std::vector<V3>>& R, const Rgb& colour, double tag) {  // :119
  const int nv = int(R.size()), nu = int(R[0].size());
  std::vector<std::vector<V3>> N;
  for (int j = 0; j < nv; j++) {
    const auto& ring = R[j];
    V3 c{0, 0, 0};
    for (const V3& p : ring) c = {c[0] + p[0] / nu, c[1] + p[1] / nu, c[2] + p[2] / nu};
    std::vector<V3> row;
    for (int i = 0; i < nu; i++) {
      const V3& p = ring[i];
      const V3& pu = ring[(i + 1) % nu];
      const V3& mu = ring[(i + nu - 1) % nu];
      const V3& pv = R[std::min(nv - 1, j + 1)][i];
      const V3& mv = R[std::max(0, j - 1)][i];
      const V3 du{pu[0] - mu[0], pu[1] - mu[1], pu[2] - mu[2]}, dv{pv[0] - mv[0], pv[1] - mv[1], pv[2] - mv[2]};
      V3 n{du[1] * dv[2] - du[2] * dv[1], du[2] * dv[0] - du[0] * dv[2], du[0] * dv[1] - du[1] * dv[0]};
      const double l = jsHypot({n[0], n[1], n[2]});
      if (l < 1e-9) n = {p[0] - c[0], p[1] - c[1] + 1e-3, p[2] - c[2]};
      if (n[0] * (p[0] - c[0]) + n[1] * (p[1] - c[1]) + n[2] * (p[2] - c[2]) < 0) n = {-n[0], -n[1], -n[2]};
      const double m = jsOr1(jsHypot({n[0], n[1], n[2]}));
      row.push_back({n[0] / m, n[1] / m, n[2] / m});
    }
    N.push_back(row);
  }
  for (int j = 0; j < nv - 1; j++) for (int i = 0; i < nu; i++) {
    const int k = (i + 1) % nu;
    const V3 ns[4] = {N[j][i], N[j][k], N[j + 1][k], N[j + 1][i]};
    V3 avg{0, 0, 0};
    for (int q = 0; q < 3; q++) { double s = 0; for (const V3& n : ns) s = s + n[q]; avg[q] = s; }
    out.quad({{R[j][i], R[j][k], R[j + 1][k], R[j + 1][i]}}, avg, UVQ, colour, tag);
    const size_t b = out.normals.size() - 12;
    for (int q = 0; q < 4; q++) { out.normals[b + q * 3] = ns[q][0]; out.normals[b + q * 3 + 1] = ns[q][1]; out.normals[b + q * 3 + 2] = ns[q][2]; }
  }
}
inline void smoothLathe(MeshBuilder& out, const std::vector<std::array<double, 2>>& prof, int sides, const Rgb& colour, double tag = FIXED) {  // :146
  std::vector<std::vector<V3>> R;
  for (const auto& rp : prof) {
    std::vector<V3> ring;
    for (int i = 0; i < sides; i++) {
      const double a = (double(i) / sides) * PI * 2;
      ring.push_back({jsSin(a) * rp[0], rp[1], jsCos(a) * rp[0]});
    }
    R.push_back(ring);
  }
  rings(out, R, colour, tag);
}
inline void tongue(MeshBuilder& out, const std::vector<P5>& cs, const Rgb& colour, double tag, int n = 16, int sides = 10) {  // :153
  const std::vector<P5> pts = spline(cs, n);
  std::vector<std::vector<V3>> R;
  for (int k = 0; k < int(pts.size()); k++) {
    const P5& p = pts[k];
    const P5& a = pts[std::max(0, k - 1)];
    const P5& b = pts[std::min(n - 1, k + 1)];
    const double T0 = b[0] - a[0], T1 = b[1] - a[1], T2 = b[2] - a[2];
    const double tl = jsOr1(jsHypot({T0, T1, T2}));
    const V3 t{T0 / tl, T1 / tl, T2 / tl};
    V3 o{p[0], 0, p[2]};
    const double ol = jsHypot({o[0], o[2]});
    o = ol < 1e-3 ? V3{1, 0, 0} : V3{o[0] / ol, o[1] / ol, o[2] / ol};
    V3 sd{t[1] * o[2] - t[2] * o[1], t[2] * o[0] - t[0] * o[2], t[0] * o[1] - t[1] * o[0]};
    const double sl = jsOr1(jsHypot({sd[0], sd[1], sd[2]}));
    sd = {sd[0] / sl, sd[1] / sl, sd[2] / sl};
    const V3 th{sd[1] * t[2] - sd[2] * t[1], sd[2] * t[0] - sd[0] * t[2], sd[0] * t[1] - sd[1] * t[0]};
    const double w = jsMax(0.004, p[3]), h = jsMax(0.004, p[4]);
    std::vector<V3> ring;
    for (int i = 0; i < sides; i++) {
      const double f = (double(i) / sides) * PI * 2, c = jsCos(f), s = jsSin(f);
      ring.push_back({p[0] + sd[0] * w * c + th[0] * h * s, p[1] + sd[1] * w * c + th[1] * h * s, p[2] + sd[2] * w * c + th[2] * h * s});
    }
    R.push_back(ring);
  }
  rings(out, R, colour, tag);
}
}  // namespace flamme_ts
inline void flammeLiberte(MeshBuilder& out, const Fit&) {  // fountains.ts:176
  using namespace flamme_ts;
  const Rgb gold{0.93, 0.72, 0.28};
  const double MT = FIXED;
  const Rgb marble{0.24, 0.29, 0.27}, granite{0.13, 0.13, 0.14};
  auto ring8 = [&](const std::function<double(int)>& r, double y) {
    std::vector<V3> v;
    for (int i = 0; i < 8; i++) { const double a = (double(i) / 8) * PI * 2; v.push_back({jsSin(a) * r(i), y, jsCos(a) * r(i)}); }
    return v;
  };
  const std::vector<V3> top = ring8([](int) { return starTop; }, starH);
  std::vector<V3> foot = ring8([](int i) { return i % 2 ? starIn : starArm; }, 0);
  for (int i = 0; i < 8; i++) if (i % 2 == 0) foot[i][1] = starTip;
  for (int i = 0; i < 8; i++) {
    const int j = (i + 1) % 8;
    const double a = ((i + 0.5) / 8) * PI * 2;
    out.quad({{foot[i], foot[j], top[j], top[i]}}, {jsSin(a), 0.8, jsCos(a)}, UVQ, granite, FIXED);
    out.quad({{top[i], top[j], V3{0, starH, 0}, V3{0, starH, 0}}}, {0, 1, 0}, UVQ, granite, FIXED);
  }
  const double y0 = starH, R = drumR, H = drumH;
  smoothLathe(out, {{0, y0}, {R + 0.2, y0}, {R + 0.2, y0 + 0.18}, {R + 0.05, y0 + 0.3}, {R, y0 + 0.4}, {R, y0 + H - 0.4},
                    {R + 0.12, y0 + H - 0.3}, {R + 0.14, y0 + H - 0.08}, {R + 0.02, y0 + H}, {bodyFoot + 0.05, y0 + H + 0.08},
                    {bodyFoot + 0.05, y0 + H + 0.18}, {0, y0 + H + 0.18}}, 28, marble);
  const double fb = y0 + H + 0.15, BH = bodyH, BR = bodyR, BF = bodyFoot, full = bodyFull;
  auto rAt = [&](double v) -> double {
    return v <= full ? BF + (BR - BF) * std::pow(jsSin((PI / 2) * (v / full)), 0.75)
                     : BR * std::sqrt(jsMax(0, 1 - std::pow((v - full) / (1 - full), 2)));
  };
  auto body = [&](double u, double v, double lift = 0) -> V3 {
    const double a = u * PI * 2, k = (1 + bodySwell * jsSin(a)) * rAt(v) + lift;
    return {jsSin(a) * k - bodyLean * v * v, fb + BH * v, jsCos(a) * k};
  };
  const int NV = 18, NU = 32;
  {
    std::vector<std::vector<V3>> Rr;
    for (int j = 0; j <= NV; j++) {
      const double v = double(j) / NV;
      std::vector<V3> ring;
      for (int i = 0; i < NU; i++) ring.push_back(body(double(i) / NU, jsMin(v, 0.999)));
      Rr.push_back(ring);
    }
    rings(out, Rr, gold, MT);
  }
  const double L = fb;
  tongue(out, {{-0.2, L + 1.2, 0, 1.3, 1.15}, {-1.05, L + 1.85, 0.05, 1.1, 0.95}, {-1.75, L + 2.5, 0.1, 0.66, 0.58},
               {-2.15, L + 3.05, 0.1, 0.38, 0.36}, {-2.3, L + 3.5, 0.05, 0.34, 0.34}, {-2.2, L + 3.85, 0, 0.2, 0.2},
               {-2.05, L + 3.98, 0, 0.0, 0.0}}, gold, MT, 22, 14);
  tongue(out, {{-0.35, L + 2.3, 0.15, 0.7, 0.5}, {-0.3, L + 2.95, 0.2, 0.5, 0.36}, {-0.18, L + 3.35, 0.2, 0.24, 0.18},
               {-0.26, L + 3.6, 0.15, 0.0, 0.0}}, gold, MT, 14, 10);
  tongue(out, {{0.3, L + 2.25, -0.25, 0.65, 0.48}, {0.4, L + 2.85, -0.3, 0.46, 0.34}, {0.55, L + 3.2, -0.3, 0.22, 0.16},
               {0.7, L + 3.42, -0.28, 0.0, 0.0}}, gold, MT, 14, 10);
  for (int k = 0; k < licks; k++) {
    const double u0 = double(k) / licks + 0.03, dir = k % 2 ? 1 : -1, v0 = 0.12 + 0.06 * (k % 3), v1 = 0.78 + 0.07 * ((k * 2) % 3);
    std::vector<P5> cs;
    for (int q = 0; q <= 5; q++) {
      const double s = double(q) / 5, v = v0 + (v1 - v0) * s;
      const double u = u0 + dir * (0.06 * s + 0.035 * jsSin(PI * s * 1.6));
      const V3 xyz = body(u, v, 0.03 + 0.16 * s * s * s);
      const double w = 0.5 * jsSin(PI * (0.18 + 0.82 * s)) + 0.02;
      cs.push_back({xyz[0], xyz[1], xyz[2], w, 0.07 + 0.04 * (1 - s)});
    }
    tongue(out, cs, gold, MT, 14, 8);
  }
}

}  // namespace geo
