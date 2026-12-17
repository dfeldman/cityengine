// paris/commercial1/lumiereBercy.ts — Lumiere office block (Paris 12e Bercy), whole file. Line-by-line; `// lumiereBercy.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {

namespace lumiere_ts {  // lumiereBercy.ts's file-local names
using P = P2;  // lumiereBercy.ts:8 type P = { x, z }
// lumiereBercy.ts:9
inline const std::array<std::array<double, 2>, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// lumiereBercy.ts:11
struct LumiereConst {
  double FLOOR, BASE, BAND, BAND_OFF, MULLION, MULL_W, MULL_OFF;
  double CANOPY_Y, CANOPY_T, CANOPY_OFF, PARAPET;
  double ATRIUM_X0, ATRIUM_X1, ATRIUM_INSET, ATRIUM_UP, PANEL_ROWS;
  double SKY_X, SKY_R;
  std::array<std::array<double, 4>, 3> PLANT;
};
inline const LumiereConst LUMIERE = {3.4, 5.5, 0.35, 0.12, 6, 0.25, 0.15, 5.2, 0.8, 1.6, 1.0, -60, 42, 7, 6, 14, 0.78, 5, {{{-0.55, 0.25, 4, 3}, {0.62, -0.2, 5, 3}, {0.4, 0.2, 3, 2.5}}}};
// lumiereBercy.ts:19
inline void wall(MeshBuilder& out, const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {
  const double dx = b.x - a.x, dz = b.z - a.z, l = jsHypot({dx, dz}) == 0 ? 1 : jsHypot({dx, dz});
  const double nx = dz / l, nz = -dx / l;
  const std::array<V3, 4> q = {V3{a.x + nx * off, y0, a.z + nz * off}, V3{b.x + nx * off, y0, b.z + nz * off}, V3{b.x + nx * off, y1, b.z + nz * off}, V3{a.x + nx * off, y1, a.z + nz * off}};
  const std::array<V2, 4> uv = {V2{UV[0][0], UV[0][1]}, V2{UV[1][0], UV[1][1]}, V2{UV[2][0], UV[2][1]}, V2{UV[3][0], UV[3][1]}};
  out.quad(q, V3{nx, 0, nz}, uv, c, 0);
}
// lumiereBercy.ts:23
inline std::vector<P> clipX(const std::vector<P>& ring, double x0, double x1) {
  // lumiereBercy.ts:24
  auto cut = [](const std::vector<P>& pts, auto keep, double xc) {
    std::vector<P> r;
    for (size_t i = 0; i < pts.size(); i++) {
      const P a = pts[i], b = pts[(i + 1) % pts.size()];
      const bool ka = keep(a), kb = keep(b);
      if (ka) r.push_back(a);
      if (ka != kb) { const double t = (xc - a.x) / (b.x - a.x); r.push_back(P{xc, a.z + t * (b.z - a.z)}); }  // lumiereBercy.ts:29
    }
    return r;
  };
  return cut(cut(ring, [&](const P& p) { return p.x >= x0; }, x0), [&](const P& p) { return p.x <= x1; }, x1);  // lumiereBercy.ts:33
}
}  // namespace lumiere_ts

// lumiereBercy.ts:36 — lumiereBercy: glass block with floor bands, mullions, canopy band, a glazed atrium box with solar rows, skylights and plant blocks
inline void lumiereBercy(MeshBuilder& out, const Fit& fit) {
  using lumiere_ts::wall;
  using lumiere_ts::P;
  const lumiere_ts::LumiereConst& K = lumiere_ts::LUMIERE;  // lumiereBercy.ts:37
  const double H = fit.height;  // lumiereBercy.ts:37
  const Rgb glass = hex("#5f8a95"), band = hex("#c9ccc8"), mull = hex("#9aa3a5"), canopy = hex("#8e9496"), roofC = hex("#9b9a94");  // lumiereBercy.ts:38
  const Rgb atrGlass = hex("#5d7d88"), solar = hex("#28344a"), skyC = hex("#9fc3cf"), plant = hex("#b5b3ab");  // lumiereBercy.ts:39
  Ring ring;  // lumiereBercy.ts:40
  if (fit.ring && !fit.ring->empty()) ring = *fit.ring;
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const double floors = jsMax(1, jsRound((H - K.BASE - K.PARAPET) / K.FLOOR));  // lumiereBercy.ts:41
  for (size_t i = 0; i < ring.size(); i++) {  // lumiereBercy.ts:42
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l < 0.3) continue;
    wall(out, a, b, 0, H, glass);  // lumiereBercy.ts:45
    wall(out, a, b, H - K.PARAPET, H, band, K.BAND_OFF);  // lumiereBercy.ts:46
    for (double f = 0; f <= floors; f++) { const double y = K.BASE + f * K.FLOOR; wall(out, a, b, y - K.BAND, y, band, K.BAND_OFF); }  // lumiereBercy.ts:47
    if (l > 25) wall(out, a, b, K.CANOPY_Y, K.CANOPY_Y + K.CANOPY_T, canopy, K.CANOPY_OFF);  // lumiereBercy.ts:48 the grey metal canopy band
    const double n = std::floor(l / K.MULLION), ux = (b.x - a.x) / l, uz = (b.z - a.z) / l;  // lumiereBercy.ts:49
    for (double m = 1; m < n; m++) {  // lumiereBercy.ts:50
      const double s = (m * l) / n;
      const P p{a.x + ux * (s - K.MULL_W), a.z + uz * (s - K.MULL_W)}, q{a.x + ux * (s + K.MULL_W), a.z + uz * (s + K.MULL_W)};  // lumiereBercy.ts:51
      wall(out, p, q, K.BASE, H - K.PARAPET, mull, K.MULL_OFF);  // lumiereBercy.ts:52
    }
  }
  capPolygon(out, ring, H, roofC, 0);  // lumiereBercy.ts:55
  // lumiereBercy.ts:56 the central atrium: a raised glazed box carrying rows of solar panels
  const Ring atr = offsetRing(simplifyRing(lumiere_ts::clipX(ring, K.ATRIUM_X0, K.ATRIUM_X1), 4), -K.ATRIUM_INSET);  // lumiereBercy.ts:57
  const double top = H + K.ATRIUM_UP;  // lumiereBercy.ts:58
  for (size_t i = 0; i < atr.size(); i++) wall(out, atr[i], atr[(i + 1) % atr.size()], H, top, atrGlass);  // lumiereBercy.ts:59
  capPolygon(out, atr, top, atrGlass, 0);  // lumiereBercy.ts:60
  double zMin = INFINITY, zMax = -INFINITY;  // lumiereBercy.ts:61
  for (const P& p : atr) { zMin = jsMin(zMin, p.z); zMax = jsMax(zMax, p.z); }  // lumiereBercy.ts:62
  const double ax0 = K.ATRIUM_X0 + K.ATRIUM_INSET + 2, ax1 = K.ATRIUM_X1 - K.ATRIUM_INSET - 2, step = (ax1 - ax0) / K.PANEL_ROWS;  // lumiereBercy.ts:63
  for (double r = 0; r < K.PANEL_ROWS; r++) {  // lumiereBercy.ts:64
    const double cx = ax0 + (r + 0.5) * step;
    const std::vector<P> strip = lumiere_ts::clipX(atr, cx - step * 0.35, cx + step * 0.35);  // lumiereBercy.ts:66
    double z0 = INFINITY, z1 = -INFINITY;  // lumiereBercy.ts:67
    for (const P& p : strip) { z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }  // lumiereBercy.ts:68
    if (z1 - z0 > 4) box(out, cx, top + 0.35, (z0 + z1) / 2, step * 0.35, 0.3, (z1 - z0) / 2 - 1.5, solar);  // lumiereBercy.ts:69
  }
  // lumiereBercy.ts:71 round glass skylights near both ends, and plant blocks on the wings
  for (const double s : {-1.0, 1.0}) disc(out, s * fit.hx * K.SKY_X, H + 0.6, 0, K.SKY_R, skyC);  // lumiereBercy.ts:72
  for (const std::array<double, 4>& pl : K.PLANT) { const double fx = pl[0], fz = pl[1], hw = pl[2], hh = pl[3]; box(out, fx * fit.hx, H + hh / 2, fz * fit.hz, hw, hh / 2, hw * 0.7, plant); }  // lumiereBercy.ts:73
}

}  // namespace geo
