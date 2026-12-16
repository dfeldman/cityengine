// paris/defense-famous/carpeDiem.ts — CARPE DIEM (La Defense), WHOLE FILE. Line-by-line; `// carpeDiem.ts:N` tags.
// Uses enframe (registerRing, Tools is not needed: the builder draws its own faces), kit.hpp hex/shade, jsnum.hpp (jsHypot).
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "tower.hpp"

namespace geo {

namespace carpe_diem_ts {  // carpeDiem.ts's file-local tunables and plan rings
// carpeDiem.ts:20
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// carpeDiem.ts:21
inline const double GLASS = surfaceTag("glass");
// carpeDiem.ts:22
inline const double METAL = surfaceTag("metal");
// carpeDiem.ts:25
inline const char* CD_GLASS = "#a3bad0";
// carpeDiem.ts:26
inline const char* CD_SCREEN = "#b8cad9";
// carpeDiem.ts:27
inline const char* CD_RIB = "#eef0f0";
// carpeDiem.ts:28
inline const char* CD_MULL = "#c9d5de";
// carpeDiem.ts:29
inline const char* CD_LOBBY = "#5f707a";
// carpeDiem.ts:30
inline const char* CD_WING = "#d9d6cc";
// carpeDiem.ts:31
inline const char* CD_WING_GLASS = "#8ea4b4";
// carpeDiem.ts:32
inline const char* CD_GREEN = "#5d7f45";
// carpeDiem.ts:33
inline const char* CD_PLANT = "#cfd3d4";
// carpeDiem.ts:34
inline const double CD_ROOF = 147;
// carpeDiem.ts:35
inline const double CD_TIP = 164;
// carpeDiem.ts:36
inline const double CD_LOW = 155;
// carpeDiem.ts:37
inline const double CD_CORE = 162;
// carpeDiem.ts:38
inline const double CD_FOLD_AT = 0.5;
// carpeDiem.ts:39
inline const double CD_LEAN = 3.2;
// carpeDiem.ts:40
inline const double CD_LOBBY_H = 9;
// carpeDiem.ts:41
inline const double CD_WING_H = 25;
// carpeDiem.ts:42
inline const double CD_MULL_EVERY = 3.0;
// carpeDiem.ts:43
inline const double CD_MULL_W = 0.22;
// carpeDiem.ts:44
inline const double CD_RIB_W = 0.8;
// carpeDiem.ts:45
inline const double CD_CORE_K = 0.42;

// carpeDiem.ts:48 plan, east/north metres (MNS >130 m hull, OSM 516+518), anticlockwise
inline const std::vector<enframe::EN> TOWER = {{-33, -6}, {-7, -17}, {15, 27}, {-1, 50}, {-11, 42}};
// carpeDiem.ts:49
inline const std::vector<enframe::EN> WING = {{-34, -7}, {-42, -22}, {-25, -25}, {-16, -13}};
// carpeDiem.ts:51 the whole site the loader fits (OSM 516 ∪ 517 ∪ 518 hull)
inline const std::vector<enframe::EN> SITE = {{-41.7, -21.8}, {-25.4, -25.2}, {-16.7, -14.2}, {15.4, 26.9}, {-0.5, 51.2}, {-9.3, 45.1}, {-11.8, 40}, {-34, -5.9}};
}  // namespace carpe_diem_ts

// carpeDiem.ts:53 — export function carpeDiem(out, fit)
inline void carpeDiem(MeshBuilder& out, const Fit& fit) {
  using namespace carpe_diem_ts;
  const enframe::Frame F = enframe::registerRing(SITE, fit);  // carpeDiem.ts:54
  auto P = [&](const V3& v) -> V3 { return F.p(v[0], v[1], v[2]); };  // carpeDiem.ts:55
  const double k = (fit.height > 140 && fit.height < 190) ? fit.height / 166 : 1;  // carpeDiem.ts:56
  const double ROOF = CD_ROOF * k, TIP = CD_TIP * k, LOW = CD_LOW * k, CORE = CD_CORE * k;  // carpeDiem.ts:57
  double ce = 0, cn = 0;  // carpeDiem.ts:58
  for (const auto& en : TOWER) { ce += en[0] / TOWER.size(); cn += en[1] / TOWER.size(); }  // carpeDiem.ts:59

  // carpeDiem.ts:61 a planar face from its first three points (a quad, or a triangle when given three)
  auto face = [&](std::vector<V3> pts, const Rgb& col, double tag, std::optional<V3> hint = std::nullopt, bool lit = true) {
    const V3 a = pts[0], b = pts[1], c = pts[2];
    const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};  // carpeDiem.ts:63-64
    double L = jsHypot({n[0], n[1], n[2]});
    if (L == 0) L = 1;  // carpeDiem.ts:65 `|| 1`
    n = {n[0] / L, n[1] / L, n[2] / L};
    const V3 h = hint ? *hint : V3{(a[0] + b[0] + c[0]) / 3 - ce, (a[1] + b[1] + c[1]) / 3 - cn, 0};  // carpeDiem.ts:66
    if (n[0] * h[0] + n[1] * h[1] + n[2] * h[2] < 0) n = {-n[0], -n[1], -n[2]};  // carpeDiem.ts:67
    const double t = lit ? 0.84 + 0.12 * (n[0] * -0.6 + n[1] * -0.8) + 0.2 * n[2] : 1;  // carpeDiem.ts:68
    std::vector<V3> q = pts.size() == 3 ? std::vector<V3>{pts[0], pts[1], pts[2], pts[2]} : pts;  // carpeDiem.ts:69
    out.quad({P(q[0]), P(q[1]), P(q[2]), P(q[3])}, F.n(n), UV, shade(col, t), tag);  // carpeDiem.ts:70
  };
  // carpeDiem.ts:72 a thin rib along the edge a-b, standing off the facade by `off`
  auto strip = [&](const V3& a, const V3& b, double w, const Rgb& col, double off = 0.15) {
    const enframe::EN om = {(a[0] + b[0]) / 2 - ce, (a[1] + b[1]) / 2 - cn};  // carpeDiem.ts:73
    const double ol = jsHypot({om[0], om[1]}) == 0 ? 1 : jsHypot({om[0], om[1]});
    const V3 o = {om[0] / ol, om[1] / ol, 0};  // carpeDiem.ts:74
    const V3 d = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};  // carpeDiem.ts:75
    double wx = d[1] * o[2] - d[2] * o[1], wy = d[2] * o[0] - d[0] * o[2], wz = d[0] * o[1] - d[1] * o[0];  // carpeDiem.ts:76
    double wl = jsHypot({wx, wy, wz});
    if (wl == 0) wl = 1;
    wx *= w / 2 / wl;
    wy *= w / 2 / wl;
    wz *= w / 2 / wl;  // carpeDiem.ts:77
    const V3 A = {a[0] + o[0] * off, a[1] + o[1] * off, a[2]}, B = {b[0] + o[0] * off, b[1] + o[1] * off, b[2]};  // carpeDiem.ts:78
    face({{A[0] - wx, A[1] - wy, A[2] - wz}, {B[0] - wx, B[1] - wy, B[2] - wz}, {B[0] + wx, B[1] + wy, B[2] + wz}, {A[0] + wx, A[1] + wy, A[2] + wz}}, col, METAL, o, false);  // carpeDiem.ts:79
  };
  // carpeDiem.ts:81 push a plan point d metres straight away from the centre
  auto push = [&](const enframe::EN& p, double d) -> enframe::EN {
    const double de = p[0] - ce, dn = p[1] - cn;
    double l = jsHypot({de, dn});
    if (l == 0) l = 1;
    return {p[0] + de / l * d, p[1] + dn / l * d};
  };

  const Rgb glass = hex(CD_GLASS), rib = hex(CD_RIB), mull = hex(CD_MULL);  // carpeDiem.ts:83
  // carpeDiem.ts:85 three rings: foot, fold, roof; corners lean alternately
  auto lean = [&](double s) -> std::vector<enframe::EN> {
    std::vector<enframe::EN> r;
    for (size_t i = 0; i < TOWER.size(); i++) r.push_back(push(TOWER[i], (i % 2 ? -1 : 1) * s * CD_LEAN));
    return r;
  };
  const double yF = CD_LOBBY_H, yM = CD_LOBBY_H + (ROOF - CD_LOBBY_H) * CD_FOLD_AT;  // carpeDiem.ts:86
  const std::vector<std::pair<std::vector<enframe::EN>, double>> levels = {{lean(-0.6), yF}, {lean(0.8), yM}, {lean(-0.5), ROOF}};  // carpeDiem.ts:87

  // carpeDiem.ts:89 lobby: inset glass under the foot ring, white soffit
  const std::vector<enframe::EN> foot = levels[0].first;
  std::vector<enframe::EN> lob;
  for (const auto& p : foot) lob.push_back(push(p, -1.5));  // carpeDiem.ts:90
  for (size_t i = 0; i < lob.size(); i++) {  // carpeDiem.ts:91
    const enframe::EN a = lob[i], b = lob[(i + 1) % lob.size()];
    face({{a[0], a[1], 0}, {b[0], b[1], 0}, {b[0], b[1], yF}, {a[0], a[1], yF}}, hex(CD_LOBBY), GLASS, std::nullopt, false);  // carpeDiem.ts:93
    strip({a[0], a[1], 0}, {a[0], a[1], yF}, 0.6, rib);  // carpeDiem.ts:94
  }
  // carpeDiem.ts:96 the soffit: fan of the foot ring at yF, reversed, first three points
  {
    std::vector<V3> fr;
    for (const auto& p : foot) fr.push_back({p[0], p[1], yF});
    std::reverse(fr.begin(), fr.end());
    face({fr[0], fr[1], fr[2]}, rib, METAL, V3{0, 0, -1}, false);
  }
  for (size_t i = 1; i + 1 < foot.size(); i++)  // carpeDiem.ts:97
    face({{foot[0][0], foot[0][1], yF}, {foot[i][0], foot[i][1], yF}, {foot[i + 1][0], foot[i + 1][1], yF}}, rib, METAL, V3{0, 0, -1}, false);

  // carpeDiem.ts:99 shaft: each face of each segment two flat triangles, the crease alternating, ribs on creases and corners
  for (int s = 0; s < 2; s++) {  // carpeDiem.ts:100
    const std::vector<enframe::EN>& r0 = levels[s].first;
    const double h0 = levels[s].second;
    const std::vector<enframe::EN>& r1 = levels[s + 1].first;
    const double h1 = levels[s + 1].second;
    for (size_t i = 0; i < r0.size(); i++) {  // carpeDiem.ts:102
      const size_t j = (i + 1) % r0.size();
      const V3 a = {r0[i][0], r0[i][1], h0}, b = {r0[j][0], r0[j][1], h0}, c = {r1[j][0], r1[j][1], h1}, d = {r1[i][0], r1[i][1], h1};  // carpeDiem.ts:104
      if ((i + s) % 2) {  // carpeDiem.ts:105
        face({a, b, c}, glass, GLASS);
        face({a, c, d}, glass, GLASS);
        strip(a, c, CD_RIB_W, rib);
      } else {  // carpeDiem.ts:106
        face({a, b, d}, glass, GLASS);
        face({b, c, d}, glass, GLASS);
        strip(b, d, CD_RIB_W, rib);
      }
      strip(a, d, CD_RIB_W, rib);  // carpeDiem.ts:107
      // carpeDiem.ts:108 fine mullions: lines from the bottom edge to the top edge (in the face's plane only if planar; offset hides the twist)
      const double L = jsHypot({b[0] - a[0], b[1] - a[1]});  // carpeDiem.ts:109
      const double m = jsMax(2, jsRound(L / CD_MULL_EVERY));
      for (int f = 1; f < (int)m; f++) {  // carpeDiem.ts:110
        const double u = f / m;
        strip({a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, h0}, {d[0] + (c[0] - d[0]) * u, d[1] + (c[1] - d[1]) * u, h1}, CD_MULL_W, mull, 0.35);
      }
    }
  }

  // carpeDiem.ts:117 crown: the roof ring's facets run up as an open screen to tips at alternate corners
  const std::vector<enframe::EN>& top = levels[2].first;
  const Rgb screen = hex(CD_SCREEN);
  auto tipH = [&](size_t i) -> double { return (i % 2) ? LOW : TIP; };  // carpeDiem.ts:119
  for (size_t i = 0; i < top.size(); i++) {  // carpeDiem.ts:120
    const size_t j = (i + 1) % top.size();
    const enframe::EN a = top[i], b = top[j];  // carpeDiem.ts:121
    std::vector<V3> q = {{a[0], a[1], ROOF}, {b[0], b[1], ROOF}, {b[0], b[1], tipH(j)}, {a[0], a[1], tipH(i)}};  // carpeDiem.ts:122
    face(q, screen, GLASS);  // carpeDiem.ts:123
    std::vector<V3> qr(q.rbegin(), q.rend());
    face(qr, shade(screen, 0.8), GLASS, V3{ce - (a[0] + b[0]) / 2, cn - (a[1] + b[1]) / 2, 0}, false);  // carpeDiem.ts:124
    strip(q[3], q[2], CD_RIB_W, rib);  // carpeDiem.ts:125
    strip(q[0], q[3], CD_RIB_W, rib);  // carpeDiem.ts:126
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});  // carpeDiem.ts:127
    const double m = jsMax(2, jsRound(L / CD_MULL_EVERY));
    for (int f = 1; f < (int)m; f++) {  // carpeDiem.ts:128
      const double u = f / m;
      strip({a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, ROOF}, {a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, tipH(i) + (tipH(j) - tipH(i)) * u}, CD_MULL_W, mull, 0.35);
    }
  }
  // carpeDiem.ts:130 planted terrace and the central block
  for (size_t i = 1; i + 1 < top.size(); i++)  // carpeDiem.ts:131
    face({{top[0][0], top[0][1], ROOF}, {top[i][0], top[i][1], ROOF}, {top[i + 1][0], top[i + 1][1], ROOF}}, hex(CD_GREEN), METAL, V3{0, 0, 1}, false);
  std::vector<enframe::EN> core;  // carpeDiem.ts:132
  for (const auto& p : TOWER) core.push_back({ce + (p[0] - ce) * CD_CORE_K, cn + (p[1] - cn) * CD_CORE_K});
  const Rgb plant = hex(CD_PLANT);  // carpeDiem.ts:133
  for (size_t i = 0; i < core.size(); i++) {  // carpeDiem.ts:134
    const enframe::EN a = core[i], b = core[(i + 1) % core.size()];
    face({{a[0], a[1], ROOF}, {b[0], b[1], ROOF}, {b[0], b[1], CORE}, {a[0], a[1], CORE}}, plant, METAL);  // carpeDiem.ts:136
  }
  for (size_t i = 1; i + 1 < core.size(); i++)  // carpeDiem.ts:138
    face({{core[0][0], core[0][1], CORE}, {core[i][0], core[i][1], CORE}, {core[i + 1][0], core[i + 1][1], CORE}}, shade(plant, 0.9), METAL, V3{0, 0, 1}, false);

  // carpeDiem.ts:140 the low wing at the south-west foot: pale bands and glass, a green roof
  const Rgb wing = hex(CD_WING), wg = hex(CD_WING_GLASS);  // carpeDiem.ts:141
  double we = 0, wn = 0;  // carpeDiem.ts:142
  for (const auto& en : WING) { we += en[0] / 4; wn += en[1] / 4; }  // carpeDiem.ts:143
  for (size_t i = 0; i < WING.size(); i++) {  // carpeDiem.ts:144
    const enframe::EN a = WING[i], b = WING[(i + 1) % WING.size()];
    const V3 o = {(a[0] + b[0]) / 2 - we, (a[1] + b[1]) / 2 - wn, 0};  // carpeDiem.ts:145
    for (int f = 0; f < 6; f++) {  // carpeDiem.ts:146
      const double h0 = (CD_WING_H / 6) * f, h1 = h0 + CD_WING_H / 6;  // carpeDiem.ts:147
      face({{a[0], a[1], h0}, {b[0], b[1], h0}, {b[0], b[1], h0 + 1.2}, {a[0], a[1], h0 + 1.2}}, wing, METAL, o);  // carpeDiem.ts:148
      face({{a[0], a[1], h0 + 1.2}, {b[0], b[1], h0 + 1.2}, {b[0], b[1], h1}, {a[0], a[1], h1}}, wg, GLASS, o);  // carpeDiem.ts:149
    }
  }
  face({{WING[0][0], WING[0][1], CD_WING_H}, {WING[1][0], WING[1][1], CD_WING_H}, {WING[2][0], WING[2][1], CD_WING_H}, {WING[3][0], WING[3][1], CD_WING_H}},
       hex(CD_GREEN), METAL, V3{0, 0, 1}, false);  // carpeDiem.ts:152
}

}  // namespace geo
