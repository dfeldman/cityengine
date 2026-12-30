// paris/defense-famous/hekla.ts — HEKLA (La Defense), WHOLE FILE. Line-by-line; `// hekla.ts:N` tags.
// Uses tower.hpp towerRing, mesh_builder.hpp capPolygon, kit.hpp hex/shade, models.hpp surfaceTag, jsnum.hpp (jsHypot, jsRound, jsMax).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace hekla_ts {  // hekla.ts's file-local constants and helpers
// hekla.ts:17
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// hekla.ts:18
inline const double GLASS = surfaceTag("glass");
// hekla.ts:19
inline const double METAL = surfaceTag("metal");

// hekla.ts:22 tunables
inline const double HK_HEIGHT = 220;
inline const char* HK_GLASS = "#c6d5de";   // silvery sky-reflecting glass
inline const char* HK_RIB = "#f0f2f0";     // white crease ribs
inline const char* HK_LOBBY = "#5d6f78";   // the lobby's clear glass, interior showing
inline const char* HK_ROOF = "#8a9398";
inline const double HK_LOBBY_H = 16;       // the tall lobby
inline const double HK_LEAN = 4.5;         // corner lean, m: out at the foot / in at the top, alternating corners
inline const double HK_CROWN = 42;         // crown: from the shaft top to the prow
inline const double HK_CROWN_LOW = 0.25;   // the low corners' share of the crown height
inline const double HK_NOTCH = 0.55;       // the notch corner (opposite the prow) share
inline const double HK_CROWN_PULL = 0.18;  // the crown's planes draw inward
inline const double HK_RIB_W = 0.7;

// hekla.ts:37
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
// hekla.ts:39 per-plane tone: lit from the south-west sky, brighter as it tilts up
inline void tri(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const Rgb& base, double cx, double cz, double kind = GLASS) {
  const V3 u = sub(b, a), v = sub(c, a);
  V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};  // hekla.ts:40
  double L = jsHypot({n[0], n[1], n[2]});
  if (L == 0) L = 1;  // hekla.ts:41 `|| 1`
  n = {n[0] / L, n[1] / L, n[2] / L};
  const double mx = (a[0] + b[0] + c[0]) / 3 - cx, mz = (a[2] + b[2] + c[2]) / 3 - cz;  // hekla.ts:42
  if (n[0] * mx + n[2] * mz < 0) n = {-n[0], -n[1], -n[2]};  // hekla.ts:43
  // hekla.ts:45 per-plane tone: lit from the south-west sky, brighter as it tilts up
  const double tone = 0.82 + 0.14 * (n[0] * -0.6 + n[2] * 0.8) + 0.25 * n[1];
  out.quad({a, b, c, c}, n, UV, shade(base, tone), kind);  // hekla.ts:47
}
// hekla.ts:49
inline void rib(MeshBuilder& out, const V3& a, const V3& b, double cx, double cz, const Rgb& col) {
  const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
  const double ox = (a[0] + b[0]) / 2 - cx, oz = (a[2] + b[2]) / 2 - cz;
  double ol = jsHypot({ox, oz});
  if (ol == 0) ol = 1;  // hekla.ts:50 `|| 1`
  const V3 n = {ox / ol, 0, oz / ol};  // hekla.ts:51
  // hekla.ts:52 width across the rib, in the face (perpendicular to the rib and the outward normal)
  double wx = dy * n[2] - dz * n[1], wy = dz * n[0] - dx * n[2], wz = dx * n[1] - dy * n[0];
  double wl = jsHypot({wx, wy, wz});
  if (wl == 0) wl = 1;  // `|| 1`
  const double s = HK_RIB_W / 2 / wl;
  wx *= s;
  wy *= s;
  wz *= s;
  const double o = 0.15;  // hekla.ts:55
  const V3 A = {a[0] + n[0] * o, a[1], a[2] + n[2] * o}, B = {b[0] + n[0] * o, b[1], b[2] + n[2] * o};  // hekla.ts:56
  out.quad({V3{A[0] - wx, A[1] - wy, A[2] - wz}, V3{B[0] - wx, B[1] - wy, B[2] - wz}, V3{B[0] + wx, B[1] + wy, B[2] + wz}, V3{A[0] + wx, A[1] + wy, A[2] + wz}}, n, UV, col, METAL);  // hekla.ts:57
}
// hekla.ts:120 local band: glass pane per edge with metal mullions every `every` metres
inline void band(MeshBuilder& out, const std::vector<P2>& r, double y0, double y1, const Rgb& col, double every, const Rgb& mull) {
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.1) continue;
    const V3 nv = {(b.z - a.z) / L, 0, -(b.x - a.x) / L};
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, nv, UV, col, GLASS);
    const int m = (int)jsMax(1, jsRound(L / every));
    for (int f = 0; f <= m; f++) {
      const double u = (double)f / m, x = a.x + (b.x - a.x) * u + nv[0] * 0.1, z = a.z + (b.z - a.z) * u + nv[2] * 0.1;
      const double tx = -nv[2] * 0.2, tz = nv[0] * 0.2;
      out.quad({V3{x - tx, y0, z - tz}, V3{x + tx, y0, z + tz}, V3{x + tx, y1, z + tz}, V3{x - tx, y1, z - tz}}, nv, UV, mull, METAL);
    }
  }
}
}  // namespace hekla_ts

// hekla.ts:59 — export function hekla(out, fit)
inline void hekla(MeshBuilder& out, const Fit& fit) {
  using namespace hekla_ts;
  const std::vector<P2> r = towerRing(fit);  // hekla.ts:60
  const double H = (fit.height > 150 && fit.height < 280) ? fit.height : HK_HEIGHT;  // hekla.ts:61
  double cx = 0, cz = 0;  // hekla.ts:62
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }  // hekla.ts:63
  // hekla.ts:64
  auto push = [&](const P2& p, double k) -> P2 {
    const double dx = p.x - cx, dz = p.z - cz;
    double d = jsHypot({dx, dz});
    if (d == 0) d = 1;  // `|| 1`
    return {p.x + dx / d * k, p.z + dz / d * k};
  };
  const double y0 = HK_LOBBY_H, y1 = H - HK_CROWN;  // hekla.ts:65
  // hekla.ts:66 alternating corners: out at the foot and in at the top, or the reverse
  std::vector<P2> foot, head;
  for (size_t i = 0; i < r.size(); i++) foot.push_back(push(r[i], i % 2 ? -HK_LEAN * 0.5 : HK_LEAN * 0.5));
  for (size_t i = 0; i < r.size(); i++) head.push_back(push(r[i], i % 2 ? HK_LEAN * 0.5 : -HK_LEAN * 0.5));
  const Rgb glass = hex(HK_GLASS), ribc = hex(HK_RIB);  // hekla.ts:69

  // hekla.ts:71 lobby: inset glass box with white mullions, a white soffit above
  std::vector<P2> lob;
  for (const P2& p : foot) lob.push_back(P2{cx + (p.x - cx) * 0.93, cz + (p.z - cz) * 0.93});  // hekla.ts:72
  band(out, lob, 0, y0, hex(HK_LOBBY), 6, ribc);  // hekla.ts:73
  capPolygon(out, foot, y0, ribc, 0);             // hekla.ts:74

  // hekla.ts:76 shaft: each face two flat triangles, creased on one diagonal (alternating per face)
  for (size_t i = 0; i < r.size(); i++) {
    const size_t j = (i + 1) % r.size();
    const V3 a = {foot[i].x, y0, foot[i].z}, b = {foot[j].x, y0, foot[j].z};  // hekla.ts:78
    const V3 c = {head[j].x, y1, head[j].z}, d = {head[i].x, y1, head[i].z};
    if (i % 2) { tri(out, a, b, c, glass, cx, cz); tri(out, a, c, d, glass, cx, cz); rib(out, a, c, cx, cz, ribc); }  // hekla.ts:80
    else { tri(out, a, b, d, glass, cx, cz); tri(out, b, c, d, glass, cx, cz); rib(out, b, d, cx, cz, ribc); }  // hekla.ts:81
    rib(out, a, d, cx, cz, ribc);  // hekla.ts:82
  }

  // hekla.ts:85 crown: steep planes up to the prow (the head corner farthest from the centre), a notch opposite it
  size_t prow = 0, notch = 0;
  double far = 0;
  for (size_t k = 0; k < head.size(); k++) {  // hekla.ts:86
    const double dd = jsHypot({head[k].x - cx, head[k].z - cz});
    if (dd > far) { far = dd; prow = k; }
  }
  const double ax = (head[prow].x - cx) / far, az = (head[prow].z - cz) / far;  // hekla.ts:88
  double low = 1e9;  // hekla.ts:89
  for (size_t k = 0; k < head.size(); k++) {  // hekla.ts:90
    const double s = (head[k].x - cx) * ax + (head[k].z - cz) * az;
    if (s < low) { low = s; notch = k; }
  }
  std::vector<V3> top;  // hekla.ts:92
  for (size_t k = 0; k < head.size(); k++) {
    const P2& p = head[k];
    const double share = k == prow ? 1 : k == notch ? HK_NOTCH : HK_CROWN_LOW + (1 - HK_CROWN_LOW) * 0.5 * (1 + ((p.x - cx) * ax + (p.z - cz) * az) / far) * 0.6;  // hekla.ts:93
    const double pull = k == prow ? 0.04 : HK_CROWN_PULL;  // hekla.ts:94
    top.push_back(V3{p.x + (cx - p.x) * pull, y1 + HK_CROWN * share, p.z + (cz - p.z) * pull});  // hekla.ts:95
  }
  for (size_t i = 0; i < head.size(); i++) {  // hekla.ts:97
    const size_t j = (i + 1) % head.size();
    const V3 a = {head[i].x, y1, head[i].z}, b = {head[j].x, y1, head[j].z};  // hekla.ts:98
    tri(out, a, b, top[j], glass, cx, cz);  // hekla.ts:99
    tri(out, a, top[j], top[i], glass, cx, cz);
    rib(out, top[i], top[j], cx, cz, ribc);  // hekla.ts:100
  }
  // hekla.ts:103 the roof inside the crown: planes from the top corners to the prow's foot-of-spire
  const V3 apex = top[prow];
  const V3 inner = {cx + (apex[0] - cx) * 0.3, y1 + HK_CROWN * 0.45, cz + (apex[2] - cz) * 0.3};  // hekla.ts:104
  for (size_t i = 0; i < top.size(); i++) {  // hekla.ts:105
    const size_t j = (i + 1) % top.size();
    if (i == prow || j == prow) { tri(out, top[i], top[j], inner, shade(glass, 0.95), cx, cz); continue; }  // hekla.ts:107
    tri(out, top[i], top[j], inner, hex(HK_ROOF), cx, cz, METAL);  // hekla.ts:108
  }
}

}  // namespace geo
