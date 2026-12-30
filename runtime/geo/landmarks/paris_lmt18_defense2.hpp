// landmarks/paris/defense-famous/{ciel,europlaza}.ts with the cbx.ts helpers they use (footRing, shrink, clipX, shaft without the passerelle cut). `// cbx.ts:N` etc.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace lmt18_cbx_ts {
// cbx.ts:97
inline Ring footRing(const Fit& fit) {
  return monuments::ccw(fit.ring && fit.ring->size() >= 3 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}});
}
// cbx.ts:102 a ring shrunk toward its centroid by k
inline Ring shrink(const Ring& r, double k) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  const double cx = sx / r.size(), cz = sz / r.size();
  Ring o; for (const P2& p : r) o.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k});
  return o;
}
// cbx.ts:109 Sutherland-Hodgman clip of a ring to the side s*x <= s*x0
inline Ring clipX(const Ring& r, double x0, int s) {
  Ring o;
  auto inside = [&](const P2& p) { return s * p.x <= s * x0; };
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    if (inside(a)) o.push_back(a);
    if (inside(a) != inside(b)) { const double t = (x0 - a.x) / (b.x - a.x); o.push_back({x0, a.z + (b.z - a.z) * t}); }
  }
  return o;
}
// cbx.ts:125 a curtain-wall shaft (no cut)
inline void shaft(MeshBuilder& out, const Ring& r, double y0, double y1, const Rgb& glass, const Rgb& line, double floor_, const Rgb* lobby = nullptr, double lobbyH = 0) {
  if (lobby && lobbyH > 0) monuments::walls(out, shrink(r, 0.96), y0, y0 + lobbyH, *lobby);
  monuments::walls(out, r, y0 + lobbyH, y1, glass);
  for (double y = y0 + lobbyH + floor_; y < y1 - 0.5; y += floor_) monuments::band(out, r, y, 0.25, 0.08, line);
}
}  // namespace lmt18_cbx_ts

// ciel.ts:23
inline void ciel(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_cbx_ts;
  const double PO_H = 129.5, PO_LOW = 88, PO_SPLIT = 0.0, PO_FLOOR = 3.0;
  const Ring r = footRing(fit);
  const double g = fit.grade ? *fit.grade : 0;
  const double sx = PO_SPLIT * fit.hx;
  const Ring tall = clipX(r, sx, -1), low = clipX(r, sx, 1);
  const Rgb roofc = hex("#8a8580");
  if (tall.size() >= 3) {
    shaft(out, tall, 0, g + PO_H, hex("#ab9c86"), hex("#4e4c4a"), PO_FLOOR);
    monuments::walls(out, tall, g + PO_H, g + PO_H + 0.01, roofc, &roofc);
  }
  if (low.size() >= 3) {
    shaft(out, low, 0, g + PO_LOW, hex("#4b5158"), hex("#8b949b"), PO_FLOOR);
    monuments::walls(out, low, g + PO_LOW, g + PO_LOW + 0.01, roofc, &roofc);
  }
}

// europlaza.ts:21
inline void europlaza(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_cbx_ts;
  const double EP_EAVE = 119, EP_RIDGE = 135, EP_MAST_TOP = 150, EP_RIDGE_K = 0.25, EP_FLOOR = 3.8;
  const Ring r = footRing(fit);
  const double g = fit.grade ? *fit.grade : 0;
  { const Rgb lobby = hex("#5b6a6e"); shaft(out, r, 0, g + EP_EAVE, hex("#8ea7a6"), hex("#e7e6e0"), EP_FLOOR, &lobby, g + 8); }
  const Ring top = shrink(r, EP_RIDGE_K);
  const Rgb roof = hex("#3f4a52");
  const double y0 = g + EP_EAVE, y1 = g + EP_RIDGE;
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  for (size_t i = 0; i < r.size(); i++) {
    const size_t j = (i + 1) % r.size();
    const P2 a = r[i], b = r[j], c = top[j], d = top[i];
    const double ux = b.x - a.x, uz = b.z - a.z;
    const double vx = d.x - a.x, vy = y1 - y0, vz = d.z - a.z;
    double nx = -uz * vy, ny = uz * vx - ux * vz, nz = ux * vy;
    if (ny < 0) { nx = -nx; ny = -ny; nz = -nz; }
    const double l = jsOr1(jsHypot({nx, ny, nz}));
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{c.x, y1, c.z}, V3{d.x, y1, d.z}}, V3{nx / l, ny / l, nz / l}, uv, roof, 0);
  }
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  const double cx = sx / r.size(), cz = sz / r.size();
  if (top.size() == 4) out.quad({V3{top[0].x, y1, top[0].z}, V3{top[1].x, y1, top[1].z}, V3{top[2].x, y1, top[2].z}, V3{top[3].x, y1, top[3].z}}, V3{0, 1, 0}, uv, roof, 0);
  else out.quad({V3{cx, y1, cz}, V3{cx, y1, cz}, V3{cx, y1, cz}, V3{cx, y1, cz}}, V3{0, 1, 0}, uv, roof, 0);
  beam(out, V3{cx, y1, cz}, V3{cx, g + EP_MAST_TOP, cz}, 0.35, hex("#c9cccc"));
}
}  // namespace geo
