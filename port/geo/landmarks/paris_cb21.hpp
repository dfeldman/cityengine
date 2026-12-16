// paris/defense-famous/cb21.ts — TOUR CB21 (ex-Tour Gan), WHOLE FILE. Line-by-line; `// cb21.ts:N` tags.
// The TS exports `prism`, `band` and `scaleRing`; here they live in cb21_ts (prism/band collide with geo::prism in models.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "tower.hpp"

namespace geo {

namespace cb21_ts {  // cb21.ts's file-local constants and helpers
// cb21.ts:14
inline const std::array<std::array<double, 2>, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// cb21.ts:15
inline const double GLASS = surfaceTag("glass");
// cb21.ts:16
inline const double METAL = surfaceTag("metal");

// cb21.ts:19 — tunables
inline constexpr double CB21_H = 179;               // fr.wikipedia  cb21.ts:20
inline const std::string CB21_GLASS = "#9fb3b1";    // pale green-grey with sky in it  cb21.ts:21
inline const std::string CB21_GRID = "#c9d2d0";     // silver transoms  cb21.ts:22
inline const std::string CB21_LOBBY = "#5d6a6c";    // cb21.ts:23
inline constexpr double CB21_LOBBY_H = 7;           // cb21.ts:24
inline constexpr double CB21_ARMS = 0.93;           // arms stop at this share of H  cb21.ts:25
inline constexpr double CB21_CORE = 0.82;           // core scale toward the centroid  cb21.ts:26
inline constexpr double CB21_PLANT = 4;             // dark plant band below the roof  cb21.ts:27
inline constexpr double CB21_FLOOR = 3.8;           // cb21.ts:28

// cb21.ts:30
inline double hash(double a, double b) { double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }

// cb21.ts:32 — PrismSkin
struct PrismSkin { Rgb glass; Rgb grid; double floor; double pane; std::optional<double> band; std::optional<double> mat; std::optional<double> tone; };

// cb21.ts:36 — Walls of `ring` from y0 to y1: one quad per pane column per row band (tone-mottled), a grid-coloured transom strip each floor.
inline void prism(MeshBuilder& out, const Ring& ring, double y0, double y1, const PrismSkin& k) {
  const double rowH = k.floor * 3;  // cb21.ts:37
  const double rows = jsMax(1, jsRound((y1 - y0) / rowH)), h = (y1 - y0) / rows;  // cb21.ts:37
  const double floors = jsMax(1, jsRound((y1 - y0) / k.floor)), fh = (y1 - y0) / floors;  // cb21.ts:38
  const double band = k.band ? *k.band : 0.35, tone = k.tone ? *k.tone : 0.12, mat = k.mat ? *k.mat : GLASS;  // cb21.ts:39
  for (size_t i = 0; i < ring.size(); i++) {  // cb21.ts:40
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];  // cb21.ts:41
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // cb21.ts:42
    if (L < 0.2) continue;  // cb21.ts:43
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;  // cb21.ts:44
    const V3 n{nx, 0, nz};  // cb21.ts:45
    const auto P3 = [&](double u, double y, double o) -> V3 { return V3{a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };  // cb21.ts:46
    const double cols = jsMax(1, jsRound(L / k.pane)), w = L / cols;  // cb21.ts:47
    for (int r = 0; r < rows; r++) {  // cb21.ts:48
      const double ya = y0 + r * h, yb = ya + h;  // cb21.ts:49
      for (int c = 0; c < cols; c++) {  // cb21.ts:50
        const double t = 1 - tone + hash(a.x + c * 1.7 + i, a.z + r * 2.3) * tone * 2;  // cb21.ts:51
        out.quad({P3(c * w, ya, 0), P3((c + 1) * w, ya, 0), P3((c + 1) * w, yb, 0), P3(c * w, yb, 0)}, n, UV, shade(k.glass, t), mat);  // cb21.ts:52
      }  // cb21.ts:53
    }  // cb21.ts:54
    if (band > 0) for (int f = 1; f < floors; f++) {  // cb21.ts:55
      const double y = y0 + f * fh;  // cb21.ts:56
      out.quad({P3(0, y - band, 0.06), P3(L, y - band, 0.06), P3(L, y, 0.06), P3(0, y, 0.06)}, n, UV, k.grid, METAL);  // cb21.ts:57
    }  // cb21.ts:58
  }  // cb21.ts:59
}  // cb21.ts:60

// cb21.ts:62 — Solid walls (no grid) — lobbies, plant bands, parapets.
inline void band(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double mat = METAL) {
  for (size_t i = 0; i < ring.size(); i++) {  // cb21.ts:63
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];  // cb21.ts:64
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // cb21.ts:65
    if (L < 0.2) continue;  // cb21.ts:66
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{(b.z - a.z) / L, 0, -(b.x - a.x) / L}, UV, c, mat);  // cb21.ts:67
  }  // cb21.ts:68
}  // cb21.ts:69

// cb21.ts:71 — scaleRing
inline Ring scaleRing(const Ring& r, double s) {
  double cx = 0, cz = 0;  // cb21.ts:72
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }  // cb21.ts:73
  Ring out;  // cb21.ts:74
  for (const P2& p : r) out.push_back(P2{cx + (p.x - cx) * s, cz + (p.z - cz) * s});  // cb21.ts:74
  return out;  // cb21.ts:75
}  // cb21.ts:76
}  // namespace cb21_ts

// cb21.ts:78 — export function cb21(out, fit)
inline void cb21(MeshBuilder& out, const Fit& fit) {
  using namespace cb21_ts;
  const Ring r = towerRing(fit);  // cb21.ts:79
  const double H = fit.height > 150 && fit.height < 200 ? fit.height : CB21_H;  // cb21.ts:80
  const Rgb glass = hex(CB21_GLASS), grid = hex(CB21_GRID);  // cb21.ts:81
  const PrismSkin skin{glass, grid, CB21_FLOOR, 3, 0.3, std::nullopt, std::nullopt};  // cb21.ts:82
  const Ring lobby = scaleRing(r, 0.97);  // cb21.ts:83
  band(out, lobby, 0, CB21_LOBBY_H, hex(CB21_LOBBY), GLASS);  // cb21.ts:84
  capPolygon(out, lobby, CB21_LOBBY_H, hex(CB21_LOBBY), 0);  // cb21.ts:85
  const double yArms = H * CB21_ARMS;  // cb21.ts:86
  prism(out, r, CB21_LOBBY_H, yArms, skin);  // cb21.ts:87
  capPolygon(out, r, yArms, hex("#7d8687"), 0);  // cb21.ts:88
  const Ring core = scaleRing(r, CB21_CORE);  // cb21.ts:89
  prism(out, core, yArms, H - CB21_PLANT, skin);  // cb21.ts:90
  band(out, core, H - CB21_PLANT, H - 1, shade(glass, 0.55), GLASS);  // cb21.ts:91
  band(out, core, H - 1, H, grid);  // cb21.ts:92
  capPolygon(out, core, H, hex("#8a9091"), 0);  // cb21.ts:93
}  // cb21.ts:93

}  // namespace geo
