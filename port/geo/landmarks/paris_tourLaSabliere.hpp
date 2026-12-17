// paris/commercial1/tourLaSabliere.ts — Tour La Sabliere (Paris 14e), whole file. Line-by-line; `// tourLaSabliere.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../mesh_builder.hpp"

namespace geo {

namespace sabliere_ts {  // tourLaSabliere.ts's file-local names
using P = std::array<double, 2>;  // tourLaSabliere.ts:4
// tourLaSabliere.ts:5
inline const std::array<std::array<double, 2>, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// tourLaSabliere.ts:6
inline void wall(MeshBuilder& out, const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}) == 0 ? 1 : jsHypot({dx, dz});
  const double nx = dz / l, nz = -dx / l;
  const std::array<V3, 4> q = {V3{a[0] + nx * off, y0, a[1] + nz * off}, V3{b[0] + nx * off, y0, b[1] + nz * off}, V3{b[0] + nx * off, y1, b[1] + nz * off}, V3{a[0] + nx * off, y1, a[1] + nz * off}};
  const std::array<V2, 4> uv = {V2{UV[0][0], UV[0][1]}, V2{UV[1][0], UV[1][1]}, V2{UV[2][0], UV[2][1]}, V2{UV[3][0], UV[3][1]}};
  out.quad(q, V3{nx, 0, nz}, uv, c, 0);
}
// tourLaSabliere.ts:10
inline void fan(MeshBuilder& out, const std::vector<P>& pts, const P& c, double y, const Rgb& col) {
  const std::array<V2, 4> uv = {V2{UV[0][0], UV[0][1]}, V2{UV[1][0], UV[1][1]}, V2{UV[2][0], UV[2][1]}, V2{UV[3][0], UV[3][1]}};
  for (size_t i = 0; i < pts.size(); i++) {
    const P a = pts[i], b = pts[(i + 1) % pts.size()];
    out.quad({V3{c[0], y, c[1]}, V3{b[0], y, b[1]}, V3{a[0], y, a[1]}, V3{c[0], y, c[1]}}, V3{0, 1, 0}, uv, col, 0);
  }
}
}  // namespace sabliere_ts

// tourLaSabliere.ts:18 — tunables
struct SablierConst {
  double SHOP_H, FLOOR, WIN_BOT, WIN_TOP, WIN_W, WIN_GAP, EDGE, SPAN;
  double PARAPET, PLANT, PLANT_SHARE, SIGN_W, SIGN_H, SIGN_UP, MIN_WALL;
};
inline const SablierConst SABLIERE = {5, 2.75, 0.85, 2.25, 1.5, 1.0, 1.2, 0.14, 1.2, 4, 0.35, 18, 3.6, 2.5, 3};

// tourLaSabliere.ts:23 — tourLaSabliere: the OSM outline extruded, window rows with pale slab edges, corner strips, roof plant block and sign
inline void tourLaSabliere(MeshBuilder& out, const Fit& fit) {
  using sabliere_ts::P;
  using sabliere_ts::wall;
  const SablierConst& K = SABLIERE;  // tourLaSabliere.ts:24
  const double H = fit.height;  // tourLaSabliere.ts:24
  const Rgb panel = hex("#cfc8b8"), strip = hex("#e0dacb"), glass = hex("#38434d"), shop = hex("#2d353b"), roofC = hex("#8d8a82"), sign = hex("#1a3f8c"), signW = hex("#f1f1f1");  // tourLaSabliere.ts:24
  std::vector<P> ring;  // tourLaSabliere.ts:25
  if (fit.ring && !fit.ring->empty()) { for (const P2& p : *fit.ring) ring.push_back(P{p.x, p.z}); }
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const double floors = std::floor((H - K.SHOP_H - K.PARAPET) / K.FLOOR), top = K.SHOP_H + floors * K.FLOOR;  // tourLaSabliere.ts:26
  for (size_t i = 0; i < ring.size(); i++) {  // tourLaSabliere.ts:27
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;
    wall(out, a, b, 0, H, panel);  // tourLaSabliere.ts:30
    wall(out, a, b, 0.4, K.SHOP_H - 0.6, shop, 0.05);  // tourLaSabliere.ts:31 glazed shops/lobby
    if (l < K.MIN_WALL) continue;  // tourLaSabliere.ts:32
    const double ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l, n = jsMax(1, std::floor((l - 2 * K.EDGE) / (K.WIN_W + K.WIN_GAP)));  // tourLaSabliere.ts:33
    const double pad = (l - n * K.WIN_W - (n - 1) * K.WIN_GAP) / 2;  // tourLaSabliere.ts:34
    for (double f = 0; f < floors; f++) {  // tourLaSabliere.ts:35
      const double y = K.SHOP_H + f * K.FLOOR;
      for (double w = 0; w < n; w++) {  // tourLaSabliere.ts:37
        const double s = pad + w * (K.WIN_W + K.WIN_GAP);
        const P p = {a[0] + ux * s, a[1] + uz * s}, q = {a[0] + ux * (s + K.WIN_W), a[1] + uz * (s + K.WIN_W)};
        wall(out, p, q, y + K.WIN_BOT, y + K.WIN_TOP, glass, 0.04);  // tourLaSabliere.ts:39
      }
      wall(out, a, b, y + K.FLOOR - 0.3, y + K.FLOOR, strip, K.SPAN);  // tourLaSabliere.ts:41 pale slab edge
    }
    // tourLaSabliere.ts:43 full-height pale bay strips at the corners
    for (const double s : {0.0, l - 0.9}) {
      const P p = {a[0] + ux * s, a[1] + uz * s}, q = {a[0] + ux * (s + 0.9), a[1] + uz * (s + 0.9)};  // tourLaSabliere.ts:44
      wall(out, p, q, K.SHOP_H, top, strip, 0.08);  // tourLaSabliere.ts:45
    }
  }
  sabliere_ts::fan(out, ring, P{0, 0}, H, roofC);  // tourLaSabliere.ts:48
  // tourLaSabliere.ts:49 roof plant block and parapet band
  for (size_t i = 0; i < ring.size(); i++) wall(out, ring[i], ring[(i + 1) % ring.size()], H, H + 0.0, panel);  // tourLaSabliere.ts:50
  const double px = fit.hx * K.PLANT_SHARE, pz = fit.hz * K.PLANT_SHARE;  // tourLaSabliere.ts:51
  box(out, 0, H + K.PLANT / 2, 0, px, K.PLANT / 2, pz, hex("#b8b3a6"));  // tourLaSabliere.ts:52
  // tourLaSabliere.ts:53 the lit roof sign, long axis along the tower's long axis, on two posts
  const bool alongZ = fit.hz >= fit.hx;
  const double sw = K.SIGN_W / 2, sh = K.SIGN_H / 2, y = H + K.PLANT + K.SIGN_UP + sh;  // tourLaSabliere.ts:54
  const double bx = alongZ ? 0.5 : sw, bz = alongZ ? sw : 0.5;  // tourLaSabliere.ts:55
  box(out, 0, y, 0, bx, sh, bz, sign);  // tourLaSabliere.ts:56
  const double fx = alongZ ? 0.55 : sw * 0.8, fz = alongZ ? sw * 0.8 : 0.55;  // tourLaSabliere.ts:57
  box(out, 0, y, 0, alongZ ? 0.56 : fx, sh * 0.5, alongZ ? fz : 0.56, signW);  // tourLaSabliere.ts:58
  for (const double t : {-0.6, 0.6}) box(out, alongZ ? 0 : t * sw, H + K.PLANT + K.SIGN_UP / 2, alongZ ? t * sw : 0, 0.3, K.SIGN_UP / 2, 0.3, hex("#555"));  // tourLaSabliere.ts:59
}

}  // namespace geo
