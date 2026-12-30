// lmT23: sf/wharf-carnival.ts pier39Footbridge (:440), crabBoat (:~500), wharfMarina (:~540) -> wharfMarinaPier39/West, wharfLagoon.
// Line-by-line; `// wharf-carnival.ts:N`. PIER39_BRIDGE_PATH / pier39BridgeY are city/sf/bridges.ts:484-496 (copied, 4 points). Names in geo::lmt23_wharf_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_wharf_kit.hpp"
#include "sf_lmt5_marina.hpp"
#include "sf_lmt23_wharf_docks.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt23_wharf_ts {

// bridges.ts:484
inline const std::array<std::array<double, 2>, 4> PIER39_BRIDGE_PATH = {{{-40.64, -7.24}, {-36.95, -6.57}, {0, 0.11}, {6.69, 45.97}}};
// bridges.ts:488
inline double pier39BridgeY(double along) {
  const double top = 6.0, rampFrom = 70, foot = 84;
  return along <= rampFrom ? top : jsMax(0.05, top + (0.05 - top) * ((along - rampFrom) / (foot - rampFrom)));
}

// :440
inline void pier39Footbridge(MeshBuilder& out, const Fit&) {
  const Rgb GIRDER{0.4, 0.19, 0.15}, DECKT{0.5, 0.45, 0.4}, BLUE{0.16, 0.36, 0.62}, COL{0.82, 0.8, 0.75};
  const double WT = surfaceTag("clapboard"), MT = surfaceTag("metal"), CT = surfaceTag("concrete");
  const auto& path = PIER39_BRIDGE_PATH;
  std::vector<double> lens{0};
  for (size_t i = 1; i < path.size(); i++) lens.push_back(lens[i - 1] + jsHypot({path[i][0] - path[i - 1][0], path[i][1] - path[i - 1][1]}));
  const double L = lens.back();
  const auto at = [&](double d) -> std::array<double, 2> {
    d = jsMax(0, jsMin(L, d));
    size_t i = 1;
    while (i < path.size() - 1 && lens[i] < d) i++;
    const double den = lens[i] - lens[i - 1];
    const double t = (d - lens[i - 1]) / (den == 0 ? 1 : den);
    return {path[i - 1][0] + (path[i][0] - path[i - 1][0]) * t, path[i - 1][1] + (path[i][1] - path[i - 1][1]) * t};
  };
  struct Sp { double x, z, y, nx, nz; };
  std::vector<Sp> S;
  for (double d = 0; d <= L + 0.01; d += 0.5) {
    const auto a = at(d - 2.5), b = at(d + 2.5), c = at(d);
    const double tl = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
    S.push_back({c[0], c[1], pier39BridgeY(d), -(b[1] - a[1]) / tl, (b[0] - a[0]) / tl});
  }
  const double HALF = 1.6, DEEP = 1.35;
  const auto P = [&](size_t k, double o, double dy) -> V3 { return {S[k].x + S[k].nx * o, S[k].y + dy, S[k].z + S[k].nz * o}; };
  for (size_t k = 0; k + 1 < S.size(); k++) {
    const auto nrm = [&](double o) -> V3 { return {S[k].nx * jsSign(o), 0, S[k].nz * jsSign(o)}; };
    out.quad({P(k, -HALF, 0), P(k + 1, -HALF, 0), P(k + 1, HALF, 0), P(k, HALF, 0)}, {0, 1, 0}, UVQ, DECKT, WT);
    for (const double o : {-HALF - 0.12, HALF + 0.12}) out.quad({P(k, o, -DEEP), P(k + 1, o, -DEEP), P(k + 1, o, 0.25), P(k, o, 0.25)}, nrm(o), UVQ, GIRDER, WT);
    out.quad({P(k, -HALF - 0.12, -DEEP), P(k + 1, -HALF - 0.12, -DEEP), P(k + 1, HALF + 0.12, -DEEP), P(k, HALF + 0.12, -DEEP)}, {0, -1, 0}, UVQ, GIRDER, WT);
    const double tops[2][2] = {{-HALF - 0.12, -HALF}, {HALF, HALF + 0.12}};
    for (const auto& oo : tops) out.quad({P(k, oo[0], 0.25), P(k + 1, oo[0], 0.25), P(k + 1, oo[1], 0.25), P(k, oo[1], 0.25)}, {0, 1, 0}, UVQ, GIRDER, WT);
    for (const double o : {-HALF + 0.05, HALF - 0.05}) {
      for (const double h : {1.12, 0.6}) sf_wharf_kit::tube(out, P(k, o, h), P(k + 1, o, h), h > 1 ? 0.04 : 0.025, 4, BLUE, MT);
      sf_wharf_kit::tube(out, P(k, o, 0.25), P(k, o, 1.12), k % 5 == 0 ? 0.04 : 0.012, 4, BLUE, MT);
      if (k % 5 != 0) {
        const V3 m = P(k, o, 0.25), m1 = P(k + 1, o, 0.25);
        sf_wharf_kit::tube(out, {(m[0] + m1[0]) / 2, m[1], (m[2] + m1[2]) / 2}, {(m[0] + m1[0]) / 2, m[1] + 0.87, (m[2] + m1[2]) / 2}, 0.012, 4, BLUE, MT);
      }
    }
  }
  const double corner = lens[2];
  for (const double d : {8.0, 24.0, corner - 1, corner + 20.2, corner + 30.5, corner + 40}) {
    const double kd = jsRound(d / 0.5);
    if (kd <= 0 || kd >= (double)S.size()) continue;
    const size_t k = (size_t)kd;
    const double top = S[k].y - DEEP;
    if (top < 0.6) continue;
    for (const double o : {-1.0, 1.0}) {
      const V3 c = P(k, o, 0);
      prism(out, c[0], c[2], 0, top - 0.5, 0.38, 12, COL, CT);
      box(out, c[0], top - 0.25, c[2], 0.5, 0.25, 0.5, COL, CT);
    }
  }
}

// :487
inline double hashW(double a, double b) { const double h = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return h - std::floor(h); }

// :~496 a crab boat of the Wharf's fleet
inline void crabBoat(MeshBuilder& out, double bx, double bz, double heading, double seed) {
  const double c = jsCos(heading), s = jsSin(heading);
  const auto P = [&](double u, double v, double w) -> V3 { return {bx + u * c + w * s, v, bz - u * s + w * c}; };
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  const Rgb hulls[4] = {{0.93, 0.93, 0.9}, {0.72, 0.84, 0.9}, {0.9, 0.9, 0.86}, {0.3, 0.48, 0.62}};
  const Rgb stripes[4] = {{0.75, 0.15, 0.12}, {0.12, 0.3, 0.58}, {0.15, 0.45, 0.3}, {0.9, 0.62, 0.15}};
  const Rgb hull = hulls[(long long)std::floor(seed * 4) % 4], stripe = stripes[(long long)std::floor(seed * 13) % 4];
  const double L = 9 + seed * 5, B = L * 0.3;
  const auto at = [&](double u, double v, double w) -> V3 { return P(u, v, w); };
  const auto hb = [&](double u0, double u1, double y0, double y1, double w0, double w1, const Rgb& col) {
    for (const double sd : {-1.0, 1.0}) out.quad({at(u0, y0, sd * w0), at(u1, y0, sd * w1), at(u1, y1, sd * w1), at(u0, y1, sd * w0)}, {s * sd, 0, c * sd}, UVQ, col, MT);
  };
  hb(-L / 2, L * 0.2, -0.3, 1.0, B / 2, B / 2, hull);
  hb(L * 0.2, L / 2, -0.3, 1.2, B / 2, 0.05, hull);
  hb(-L / 2, L * 0.2, 1.0, 1.15, B / 2 + 0.02, B / 2 + 0.02, stripe);
  out.quad({at(-L / 2, -0.3, -B / 2), at(-L / 2, -0.3, B / 2), at(-L / 2, 1.15, B / 2), at(-L / 2, 1.15, -B / 2)}, {-c, 0, s}, UVQ, hull, MT);
  out.quad({at(-L / 2, 0.9, -B / 2), at(L * 0.2, 0.9, -B / 2), at(L * 0.2, 0.9, B / 2), at(-L / 2, 0.9, B / 2)}, {0, 1, 0}, UVQ, Rgb{0.55, 0.5, 0.42}, WT);
  const auto wh = [&](double u, double v, double w, double du, double dv, double dw, const Rgb& col, double tag) {
    const V3 p = at(u, v, w);
    box(out, p[0], p[1], p[2], std::fabs(du * c) + std::fabs(dw * s), dv, std::fabs(du * s) + std::fabs(dw * c), col, tag);
  };
  wh(L * 0.08, 1.9, 0, L * 0.12, 1.0, B * 0.36, Rgb{0.95, 0.95, 0.93}, MT);
  wh(L * 0.08, 2.4, 0, L * 0.125, 0.3, B * 0.365, Rgb{0.18, 0.22, 0.26}, surfaceTag("glass"));
  wh(L * 0.08, 2.95, 0, L * 0.14, 0.06, B * 0.4, stripe, MT);
  sf_wharf_kit::tube(out, at(-L * 0.05, 1, 0), at(-L * 0.05, 7.5 + seed * 2, 0), 0.08, 6, Rgb{0.85, 0.85, 0.82}, MT);
  for (const double sd : {-1.0, 1.0}) sf_wharf_kit::tube(out, at(-L * 0.05, 1.6, sd * 0.3), at(-L * 0.08, 7 + seed, sd * 1.4), 0.05, 4, Rgb{0.6, 0.6, 0.58}, MT);
  for (int k = 0; k < 4 + (int)std::floor(seed * 4); k++) {
    const double u = -L * 0.4 + (k % 3) * 0.9, w = (std::floor(k / 3) - 0.5) * 1.0;
    const V3 p = at(u, 1.3, w);
    box(out, p[0], p[1], p[2], 0.42, 0.35, 0.42, Rgb{0.2, 0.22, 0.2}, MT);
  }
}

// :~538 the harbours full of boats
inline void wharfMarina(MeshBuilder& out, const std::string& harbour) {
  const auto& H = lmt23_wharf_docks_ts::WHARF_DOCKS(harbour);
  const Rgb DOCKC{0.56, 0.52, 0.46};
  const double WTc = surfaceTag("concrete");
  using DL = lmt23_wharf_docks_ts::DockLine;
  const auto len = [](const DL& l) -> double {
    double a = 0;
    for (size_t i = 0; i < l.size(); i++) a = i ? a + jsHypot({l[i][0] - l[i - 1][0], l[i][1] - l[i - 1][1]}) : 0;
    return a;
  };
  for (const DL& l : H.lines) {
    const double w = len(l) < 20 ? 0.5 : 1.0;
    for (size_t i = 1; i < l.size(); i++) {
      const double ax = l[i - 1][0], az = l[i - 1][1], bx = l[i][0], bz = l[i][1];
      const double L = jsOr1(jsHypot({bx - ax, bz - az}));
      const double nx = -(bz - az) / L * w, nz = (bx - ax) / L * w;
      out.quad({V3{ax - nx, 0.5, az - nz}, V3{bx - nx, 0.5, bz - nz}, V3{bx + nx, 0.5, bz + nz}, V3{ax + nx, 0.5, az + nz}}, {0, 1, 0}, UVQ, DOCKC, WTc);
      for (const double sd : {-1.0, 1.0}) out.quad({V3{ax + sd * nx, 0.2, az + sd * nz}, V3{bx + sd * nx, 0.2, bz + sd * nz}, V3{bx + sd * nx, 0.5, bz + sd * nz}, V3{ax + sd * nx, 0.5, az + sd * nz}}, {sd * nx, 0, sd * nz}, UVQ, Rgb{0.4, 0.38, 0.34}, WTc);
    }
  }
  std::vector<std::array<double, 4>> segs;
  for (const DL& l : H.lines) for (size_t i = 1; i < l.size(); i++) segs.push_back({l[i - 1][0], l[i - 1][1], l[i][0], l[i][1]});
  const auto clear = [&](double x, double z, double r) -> bool {
    for (const auto& sg : segs) {
      const double ax = sg[0], az = sg[1], bx = sg[2], bz = sg[3];
      const double dx = bx - ax, dz = bz - az;
      const double dd = dx * dx + dz * dz;
      const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / (dd == 0 ? 1 : dd)));
      if (!(jsHypot({ax + dx * t - x, az + dz * t - z}) >= r)) return false;
    }
    return true;
  };
  std::vector<std::array<double, 2>> placed;
  const auto free_ = [&](double x, double z, double r) -> bool {
    for (const auto& p : placed) if (!(jsHypot({p[0] - x, p[1] - z}) >= r)) return false;
    return true;
  };
  const bool fishing = harbour == "lagoon";
  for (const DL& l : H.lines) {
    const double L = len(l);
    if (!fishing && L >= 20) continue;
    for (size_t i = 1; i < l.size(); i++) {
      const double ax = l[i - 1][0], az = l[i - 1][1], bx = l[i][0], bz = l[i][1];
      const double sl = jsHypot({bx - ax, bz - az});
      if (sl < 4) continue;
      const double ux = (bx - ax) / sl, uz = (bz - az) / sl;
      const double heading = jsAtan2(ux, uz) - M_PI / 2;
      const double step = fishing ? 11 : jsMax(5, sl);
      for (double d = step / 2; d < sl; d += step) {
        for (const double sd : {-1.0, 1.0}) {
          const double h = hashW(ax + d * ux + sd, az + d * uz);
          if (h > (fishing ? 0.92 : 0.82)) continue;
          const double off = fishing ? 2.6 : 2.0;
          const double x = ax + ux * d - uz * sd * off, z = az + uz * d + ux * sd * off;
          if (!clear(x, z, fishing ? 2.0 : 1.4) || !free_(x, z, fishing ? 8 : 3.2)) continue;
          placed.push_back({x, z});
          if (harbour::SINK) harbour::SINK->push_back({fishing ? 3 : h < .5 ? 0 : h < .7 ? 1 : 2, fishing ? 10.2 : 8.5, x, z, jsAtan2(ux, uz) + (!fishing && sd < 0 ? M_PI : 0), std::floor(h * 1e6)});
          else if (fishing) crabBoat(out, x, z, heading, h);
          else {
            MeshBuilder tmp;
            sf_lmt5_marina_ts::boat(tmp, x, z, sd > 0 ? 0 : M_PI);
            for (size_t v = 0; v < tmp.positions.size(); v += 3) { tmp.positions[v] -= x; tmp.positions[v + 2] -= z; }
            const double c = jsCos(jsAtan2(ux, uz)), s2 = jsSin(jsAtan2(ux, uz));
            const uint32_t base = (uint32_t)(out.positions.size() / 3);
            for (size_t v = 0; v < tmp.positions.size(); v += 3) {
              const double px = tmp.positions[v], py = tmp.positions[v + 1], pz = tmp.positions[v + 2];
              out.positions.insert(out.positions.end(), {x + px * c + pz * s2, py, z - px * s2 + pz * c});
              const double nx = tmp.normals[v], ny = tmp.normals[v + 1], nz = tmp.normals[v + 2];
              out.normals.insert(out.normals.end(), {nx * c + nz * s2, ny, -nx * s2 + nz * c});
            }
            out.uvs.insert(out.uvs.end(), tmp.uvs.begin(), tmp.uvs.end());
            out.colors.insert(out.colors.end(), tmp.colors.begin(), tmp.colors.end());
            for (const uint32_t ix : tmp.indices) out.indices.push_back(ix + base);
          }
        }
      }
    }
  }
}
inline void wharfMarinaPier39(MeshBuilder& out, const Fit&) { wharfMarina(out, "pier39"); }
inline void wharfMarinaWest(MeshBuilder& out, const Fit&) { wharfMarina(out, "west"); }
inline void wharfLagoon(MeshBuilder& out, const Fit&) { wharfMarina(out, "lagoon"); }

}  // namespace lmt23_wharf_ts
}  // namespace geo
