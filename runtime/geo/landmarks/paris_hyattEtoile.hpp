// paris/commercial1/hyattEtoile.ts — Hyatt Regency Paris Etoile (Porte Maillot), whole file. Line-by-line; `// hyattEtoile.ts:N` tags.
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

namespace hyatt_ts {  // hyattEtoile.ts's file-local names
using P = std::array<double, 2>;  // hyattEtoile.ts:9 type P = [number, number]
// hyattEtoile.ts:10
inline const std::array<std::array<double, 2>, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// hyattEtoile.ts:11 — a vertical wall quad, offset along its normal by `off`
inline void wall(MeshBuilder& out, const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}) == 0 ? 1 : jsHypot({dx, dz});
  const double nx = dz / l, nz = -dx / l;
  const std::array<V3, 4> q = {V3{a[0] + nx * off, y0, a[1] + nz * off}, V3{b[0] + nx * off, y0, b[1] + nz * off}, V3{b[0] + nx * off, y1, b[1] + nz * off}, V3{a[0] + nx * off, y1, a[1] + nz * off}};
  const std::array<V2, 4> uv = {V2{UV[0][0], UV[0][1]}, V2{UV[1][0], UV[1][1]}, V2{UV[2][0], UV[2][1]}, V2{UV[3][0], UV[3][1]}};
  out.quad(q, V3{nx, 0, nz}, uv, c, 0);
}
// hyattEtoile.ts:15 — a flat cap over a plan
inline void cap(MeshBuilder& out, const std::vector<P>& pts, double y, const Rgb& col) {
  Ring r;
  for (const P& p : pts) r.push_back(P2{p[0], p[1]});
  capPolygon(out, r, y, col, 0);
}
// hyattEtoile.ts:17 lidar outline of the tower (fit frame, metres east/north), rounded by Chaikin passes
inline const std::vector<P> TOWER = {{-14.5, 9.2}, {1.5, 9.2}, {13.5, 2.2}, {22.5, -7.8}, {25.5, -18.8}, {19.5, -27.8}, {11.5, -30.8}, {1.5, -28.8},
                                     {-10.5, -21.8}, {-20.5, -11.8}, {-27.5, -0.8}, {-22.5, 5.2}};
// hyattEtoile.ts:19
inline std::vector<P> chaikin(const std::vector<P>& p) {
  std::vector<P> o;
  for (size_t i = 0; i < p.size(); i++) {
    const P a = p[i], b = p[(i + 1) % p.size()];
    o.push_back(P{a[0] * 0.75 + b[0] * 0.25, a[1] * 0.75 + b[1] * 0.25});
    o.push_back(P{a[0] * 0.25 + b[0] * 0.75, a[1] * 0.25 + b[1] * 0.75});
  }
  return o;
}
}  // namespace hyatt_ts

// hyattEtoile.ts:24 — the tunables
struct HyattConst {
  double PODIUM_H, SMOOTH, DX, DZ;  // nudge the lidar outline
  double FLOOR, BASE_GAP, MAST_H, CROWN, RIBS;
  double FIN_STEP, FIN_D, FIN_W, WIN_LO, WIN_HI, WIN_W;  // skin from Commons photos: white fins, warm spandrels, small dark windows
};
inline const HyattConst HYATT = {17, 2, 0, 0, 3.4, 4, 50, 6, 6, 2.2, 0.6, 0.55, 1.0, 0.9, 0.55};

// hyattEtoile.ts:37 — hyattEtoile: a ribbed pale tower on a podium, with dark window bands, white fins, crown and mast
inline void hyattEtoile(MeshBuilder& out, const Fit& fit) {
  using hyatt_ts::P;
  const HyattConst& K = HYATT;  // hyattEtoile.ts:37
  const double H = fit.height;  // hyattEtoile.ts:37
  const Rgb conc = hex("#a6998b"), rib = hex("#f2efe8"), glass = hex("#2c353d"), pod = hex("#b9b2a2"), podG = hex("#2e383f"), roofC = hex("#8f897c");  // hyattEtoile.ts:37
  // hyattEtoile.ts:39 podium: the relation's ring extruded
  std::vector<P> ring;
  if (fit.ring && !fit.ring->empty()) {
    for (const P2& p : *fit.ring) ring.push_back(P{p.x, p.z});
  } else {
    ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  }
  for (size_t i = 0; i < ring.size(); i++) {  // hyattEtoile.ts:40
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    hyatt_ts::wall(out, a, b, 0, K.PODIUM_H, pod);  // hyattEtoile.ts:41
    if (jsHypot({b[0] - a[0], b[1] - a[1]}) > 3) hyatt_ts::wall(out, a, b, 1, K.PODIUM_H - 3, podG, 0.05);  // hyattEtoile.ts:42
  }
  hyatt_ts::cap(out, ring, K.PODIUM_H, roofC);  // hyattEtoile.ts:44
  // hyattEtoile.ts:46 tower: the lidar outline, rounded
  std::vector<P> pts;
  for (size_t i = hyatt_ts::TOWER.size(); i-- > 0;) pts.push_back(P{hyatt_ts::TOWER[i][0] + K.DX, hyatt_ts::TOWER[i][1] + K.DZ});
  for (int i = 0; i < K.SMOOTH; i++) pts = hyatt_ts::chaikin(pts);
  double sx = 0, sz = 0;  // hyattEtoile.ts:49
  for (const P& p : pts) sx += p[0];
  for (const P& p : pts) sz += p[1];
  const double cx = sx / pts.size(), cz = sz / pts.size();
  const double y0 = K.PODIUM_H, top = H - K.CROWN, n = std::floor((top - y0 - K.BASE_GAP) / K.FLOOR);  // hyattEtoile.ts:50
  for (size_t i = 0; i < pts.size(); i++) {  // hyattEtoile.ts:51
    const P a = pts[i], b = pts[(i + 1) % pts.size()];
    hyatt_ts::wall(out, a, b, y0, H, conc);  // hyattEtoile.ts:52
    const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}) == 0 ? 1 : jsHypot({dx, dz});  // hyattEtoile.ts:53
    const double nx = dz / l, nz = -dx / l;
    const double bays = std::max(1.0, jsRound(l / K.FIN_STEP)), bw = l / bays;  // hyattEtoile.ts:54
    for (int j = 0; j < static_cast<int>(bays); j++) {  // hyattEtoile.ts:55
      const double t0 = (j + 0.5 - K.WIN_W / 2) * bw / l, t1 = (j + 0.5 + K.WIN_W / 2) * bw / l;  // hyattEtoile.ts:56
      const P p0{a[0] + dx * t0, a[1] + dz * t0}, p1{a[0] + dx * t1, a[1] + dz * t1};  // hyattEtoile.ts:57
      for (int f = 0; f < static_cast<int>(n); f++) {  // hyattEtoile.ts:58
        const double y = y0 + K.BASE_GAP + f * K.FLOOR;  // hyattEtoile.ts:59
        hyatt_ts::wall(out, p0, p1, y + K.WIN_LO, y + K.FLOOR - K.WIN_HI, glass, 0.04);  // hyattEtoile.ts:60
      }
      // hyattEtoile.ts:63 white fin at the bay edge, standing proud of the face
      const double fx = a[0] + dx * (j * bw / l) + nx * K.FIN_D / 2, fz = a[1] + dz * (j * bw / l) + nz * K.FIN_D / 2;
      box(out, fx, (y0 + top) / 2, fz, K.FIN_W / 2, (top - y0) / 2, K.FIN_D / 2, rib);  // hyattEtoile.ts:65
    }
  }
  hyatt_ts::cap(out, pts, H, roofC);  // hyattEtoile.ts:68
  // hyattEtoile.ts:70 crown and mast
  for (size_t i = 0; i < pts.size(); i++) hyatt_ts::wall(out, pts[i], pts[(i + 1) % pts.size()], H, H + 1.2, rib);  // hyattEtoile.ts:71
  box(out, cx, H + 2.5, cz, 6, 2.5, 6, conc);  // hyattEtoile.ts:72
  prism(out, cx, cz, H + 5, H + 5 + K.MAST_H, 0.6, 6, hex("#c8c4bc"), 0, 0.4);  // hyattEtoile.ts:73
}

}  // namespace geo
