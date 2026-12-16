// paris/defense-famous/granite.ts — TOUR GRANITE (La Defense), WHOLE FILE. Line-by-line; `// granite.ts:N` tags.
// Uses enframe (registerRing), kit.hpp hex/shade, models.hpp surfaceTag, mesh_builder.hpp quad, jsnum.hpp (jsHypot, jsRound, jsMin, jsMax).
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace granite_ts {  // granite.ts's file-local constants
// granite.ts:9
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// granite.ts:10
inline const double GLASS = surfaceTag("glass");
// granite.ts:11
inline const double STONE = surfaceTag("metal");  // tagged so the pale faces don't go to ashlar

// granite.ts:14 ---- tunables ----
inline const char* G_GLASS = "#b0c7da";     // pale blue-silver glass with sky
inline const char* G_ROOF = "#a0b8ca";      // the sloped glass roof
inline const char* G_FIN = "#e8e4e0";       // pale granite fins
inline const char* G_FIN_LOW = "#e2cfc8";   // pinker granite low down
inline const char* G_SPINE = "#f0eeea";     // white stone prow spine
inline const char* G_LOGO_RED = "#d6001c";
inline const char* G_LOGO_BLACK = "#1a1a1a";
inline const char* G_LOBBY = "#56656e";
inline const char* G_WING = "#d8d2cc";
inline const char* G_WING_GLASS = "#7f96a6";
// granite.ts:26
inline const double G_TOP_W = 181;          // roof at the prow (MNS 174-182)
inline const double G_TOP_E = 147;          // roof at the east flank (MNS 145-149)
inline const double G_SLOPE_E0 = -28, G_SLOPE_E1 = 16;  // east-coordinates the roof slope runs between
inline const double G_LOBBY_H = 9;
inline const double G_FIN_EVERY = 3.0, G_FIN_W = 0.35, G_FIN_W_LOW = 0.7, G_LOW_K = 0.33;
inline const double G_SPINE_W = 3.2, G_SPINE_OVER = 3;
inline const double G_WING_H = 10;         // above the dalle (MNS ~19 m above the street)

// granite.ts:38 tower plan, east/north metres (MNS >100 m), anticlockwise
inline const std::vector<enframe::EN> TOWER = {{-30, 1}, {-29, -6}, {-18, -16}, {-6, -21}, {8, -25}, {17, -27}, {22, -18}, {26, -8}, {26, 10}, {18, 17}, {12, 23}};
// granite.ts:40 the low wing along the east flank
inline const std::vector<enframe::EN> WING = {{26, -22}, {34, -22}, {34, 30}, {26, 30}};
// granite.ts:42 the OSM ring, the site the loader fits
inline const std::vector<enframe::EN> SITE = {{34.8, 25}, {30, 29.7}, {24.9, 28}, {-37, -4.5}, {-36.1, -8}, {-26.1, -12.8}, {-13.2, -18.2}, {4.1, -24}, {17.6, -27.5}, {28.4, -29.7}, {30.5, -21.3}, {32.4, -14.2}, {37, -13.8}, {36, 14.1}, {35.8, 23.2}};
}  // namespace granite_ts

// granite.ts:46 — export function granite(out, fit)
inline void granite(MeshBuilder& out, const Fit& fit) {
  using namespace granite_ts;
  const enframe::Frame F = enframe::registerRing(SITE, fit);  // granite.ts:47
  auto P = [&](const V3& v) -> V3 { return F.p(v[0], v[1], v[2]); };  // granite.ts:48
  const double k = (fit.height > 150 && fit.height < 200) ? fit.height / 184 : 1;  // granite.ts:49
  // granite.ts:50
  auto roof = [&](double e) -> double {
    return k * (G_TOP_W + (G_TOP_E - G_TOP_W) * jsMin(1, jsMax(0, (e - G_SLOPE_E0) / (G_SLOPE_E1 - G_SLOPE_E0))));
  };
  double ce = 0, cn = 0;  // granite.ts:51
  for (const auto& en : TOWER) { ce += en[0] / TOWER.size(); cn += en[1] / TOWER.size(); }  // granite.ts:52

  // granite.ts:54 a planar face from its first three points (a quad, or a triangle when given three)
  auto face = [&](std::vector<V3> pts, const Rgb& col, double tag, std::optional<V3> hint = std::nullopt, bool lit = true) {
    const V3 a = pts[0], b = pts[1], c = pts[2];
    const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};  // granite.ts:56-57
    double L = jsHypot({n[0], n[1], n[2]});
    if (L == 0) L = 1;  // granite.ts:58 `|| 1`
    n = {n[0] / L, n[1] / L, n[2] / L};
    const V3 h = hint ? *hint : V3{(a[0] + b[0] + c[0]) / 3 - ce, (a[1] + b[1] + c[1]) / 3 - cn, 0};  // granite.ts:59
    if (n[0] * h[0] + n[1] * h[1] + n[2] * h[2] < 0) n = {-n[0], -n[1], -n[2]};  // granite.ts:60
    const double t = lit ? 0.86 + 0.1 * (n[0] * -0.6 + n[1] * -0.8) + 0.12 * n[2] : 1;  // granite.ts:61
    std::vector<V3> q = pts.size() == 3 ? std::vector<V3>{pts[0], pts[1], pts[2], pts[2]} : pts;  // granite.ts:62
    out.quad({P(q[0]), P(q[1]), P(q[2]), P(q[3])}, F.n(n), UV, shade(col, t), tag);  // granite.ts:63
  };
  // granite.ts:65 a vertical strip standing proud of a wall from a (bottom) up to height h1, along the wall direction d
  auto fin = [&](double x, double z, const enframe::EN& o, double h0, double h1, double w, const Rgb& col, double off = 0.2) {
    const double tx = -o[1] * w / 2, tz = o[0] * w / 2, px = x + o[0] * off, pz = z + o[1] * off;  // granite.ts:66
    face({V3{px - tx, pz - tz, h0}, V3{px + tx, pz + tz, h0}, V3{px + tx, pz + tz, h1}, V3{px - tx, pz - tz, h1}}, col, STONE, V3{o[0], o[1], 0}, false);  // granite.ts:67
  };

  const Rgb glass = hex(G_GLASS), finHi = hex(G_FIN), finLo = hex(G_FIN_LOW), lobby = hex(G_LOBBY);  // granite.ts:69
  for (size_t i = 0; i < TOWER.size(); i++) {  // granite.ts:70
    const enframe::EN a = TOWER[i], b = TOWER[(i + 1) % TOWER.size()];
    const double dx = b[0] - a[0], dz = b[1] - a[1];
    double L = jsHypot({dx, dz});
    if (L == 0) L = 1;  // granite.ts:71 `|| 1`
    enframe::EN o = {dz / L, -dx / L};  // granite.ts:72
    if (o[0] * ((a[0] + b[0]) / 2 - ce) + o[1] * ((a[1] + b[1]) / 2 - cn) < 0) o = {-o[0], -o[1]};  // granite.ts:73
    const double ra = roof(a[0]), rb = roof(b[0]);  // granite.ts:74
    // granite.ts:75 lobby: recessed dark glass, then the glass shaft up to the slanted roofline
    const enframe::EN ia = {a[0] - o[0] * 1.2, a[1] - o[1] * 1.2}, ib = {b[0] - o[0] * 1.2, b[1] - o[1] * 1.2};
    face({V3{ia[0], ia[1], 0}, V3{ib[0], ib[1], 0}, V3{ib[0], ib[1], G_LOBBY_H}, V3{ia[0], ia[1], G_LOBBY_H}}, lobby, GLASS, V3{o[0], o[1], 0}, false);  // granite.ts:76
    face({V3{a[0], a[1], G_LOBBY_H}, V3{b[0], b[1], G_LOBBY_H}, V3{ib[0], ib[1], G_LOBBY_H}, V3{ia[0], ia[1], G_LOBBY_H}}, finHi, STONE, V3{0, 0, -1}, false);  // granite.ts:77
    face({V3{a[0], a[1], G_LOBBY_H}, V3{b[0], b[1], G_LOBBY_H}, V3{b[0], b[1], rb}, V3{a[0], a[1], ra}}, glass, GLASS, V3{o[0], o[1], 0});  // granite.ts:78
    // granite.ts:80 fins: wider and pinker on the lower third, fine and pale above
    const int m = (int)jsMax(1, jsRound(L / G_FIN_EVERY));
    for (int f = 0; f < m; f++) {  // granite.ts:81
      const double u = (double)f / m, x = a[0] + dx * u, z = a[1] + dz * u, top = ra + (rb - ra) * u, split = G_LOBBY_H + (top - G_LOBBY_H) * G_LOW_K;  // granite.ts:82
      fin(x, z, o, G_LOBBY_H, split, G_FIN_W_LOW, finLo);  // granite.ts:83
      fin(x, z, o, split, top, G_FIN_W, finHi);            // granite.ts:84
    }
  }
  // granite.ts:88 the sloped glass roof
  std::vector<V3> top;
  for (const auto& p : TOWER) top.push_back(V3{p[0], p[1], roof(p[0])});  // granite.ts:89
  for (size_t i = 1; i + 1 < top.size(); i++) face({top[0], top[i], top[i + 1]}, hex(G_ROOF), GLASS, V3{0.6, 0, 1}, false);  // granite.ts:90

  // granite.ts:92 the prow spine: white stone on the west point, a little proud and above the roof, the logo at its head
  const enframe::EN pr = TOWER[0];
  const Rgb spine = hex(G_SPINE);
  const double H = roof(pr[0]) + G_SPINE_OVER;  // granite.ts:93
  const double w = G_SPINE_W / 2;  // granite.ts:94
  const std::array<enframe::EN, 4> sp = {{{pr[0] - 0.8, pr[1] - w}, {pr[0] + 2.5, pr[1] - w}, {pr[0] + 2.5, pr[1] + w}, {pr[0] - 0.8, pr[1] + w}}};  // granite.ts:95
  for (size_t i = 0; i < 4; i++) {  // granite.ts:96
    const enframe::EN a = sp[i], b = sp[(i + 1) % 4];
    face({V3{a[0], a[1], 0}, V3{b[0], b[1], 0}, V3{b[0], b[1], H}, V3{a[0], a[1], H}}, spine, STONE, V3{(a[0] + b[0]) / 2 - pr[0] - 0.85, (a[1] + b[1]) / 2 - pr[1], 0});  // granite.ts:97
  }
  face({V3{sp[0][0], sp[0][1], H}, V3{sp[1][0], sp[1][1], H}, V3{sp[2][0], sp[2][1], H}, V3{sp[3][0], sp[3][1], H}}, spine, STONE, V3{0, 0, 1}, false);  // granite.ts:100
  for (double s : {-1.0, 1.0}) {  // granite.ts:101
    const double y = pr[1] + s * (w + 0.05);
    face({V3{pr[0] - 0.6, y, H - 6}, V3{pr[0] + 2.3, y, H - 6}, V3{pr[0] + 2.3, y, H - 3}, V3{pr[0] - 0.6, y, H - 3}}, hex(G_LOGO_RED), STONE, V3{0, s, 0}, false);  // granite.ts:102
    face({V3{pr[0] - 0.6, y, H - 9}, V3{pr[0] + 2.3, y, H - 9}, V3{pr[0] + 2.3, y, H - 6}, V3{pr[0] - 0.6, y, H - 6}}, hex(G_LOGO_BLACK), STONE, V3{0, s, 0}, false);  // granite.ts:103
  }
  face({V3{pr[0] - 0.85, pr[1] - w + 0.3, H - 9}, V3{pr[0] - 0.85, pr[1] + w - 0.3, H - 9}, V3{pr[0] - 0.85, pr[1] + w - 0.3, H - 3}, V3{pr[0] - 0.85, pr[1] - w + 0.3, H - 3}}, hex(G_LOGO_RED), STONE, V3{-1, 0, 0}, false);  // granite.ts:104

  // granite.ts:107 the base wing: granite bands and glass, flat roof
  const Rgb wing = hex(G_WING), wg = hex(G_WING_GLASS);
  double we = 0, wn = 0;  // granite.ts:108
  for (const auto& p : WING) { we += p[0] / 4; wn += p[1] / 4; }  // granite.ts:109
  for (size_t i = 0; i < WING.size(); i++) {  // granite.ts:110
    const enframe::EN a = WING[i], b = WING[(i + 1) % WING.size()];
    const V3 o = {(a[0] + b[0]) / 2 - we, (a[1] + b[1]) / 2 - wn, 0};  // granite.ts:111
    for (int f = 0; f < 2; f++) {  // granite.ts:112
      const double h0 = (G_WING_H / 2) * f, h1 = h0 + G_WING_H / 2;  // granite.ts:113
      face({V3{a[0], a[1], h0}, V3{b[0], b[1], h0}, V3{b[0], b[1], h0 + 3}, V3{a[0], a[1], h0 + 3}}, wg, GLASS, o);  // granite.ts:114
      face({V3{a[0], a[1], h0 + 3}, V3{b[0], b[1], h0 + 3}, V3{b[0], b[1], h1}, V3{a[0], a[1], h1}}, wing, STONE, o);  // granite.ts:115
    }
  }
  std::vector<V3> wtop;  // granite.ts:117
  for (const auto& p : WING) wtop.push_back(V3{p[0], p[1], G_WING_H});
  face(wtop, shade(wing, 0.85), STONE, V3{0, 0, 1}, false);  // granite.ts:118
}

}  // namespace geo
