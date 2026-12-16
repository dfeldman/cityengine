// paris/versailles/trianon.ts — THE GRAND TRIANON, versaillesGrandTrianon only. Line-by-line; `// trianon.ts:N` tags.
// NOT yet ported from this file: versaillesPetitTrianon, the hameau cottages (HAMEAU, hameauBuilder, TRIANON_BUILDERS).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"

namespace geo {

namespace trianon_ts {  // trianon.ts's file-local constants and helpers
// trianon.ts:14 (P2 = {x, z}, the same type as mesh_builder's P2)
// trianon.ts:18 — the Grand Trianon: wall height, bay spacing, window width, the pilasters' width and how proud, the balustrade
struct PilSpec { double w, d; };
struct BalSpec { double h, post; };
struct GTLook { std::string stone, marble; double eaves, bay, win; PilSpec pil; palaces::Storey storey; BalSpec bal; };
inline const GTLook GT{"#ebe1cc", "#b8656b", 8.2, 4.4, 2.5, {0.7, 0.25}, palaces::Storey{0, 5.2, true, 0.5}, {1.1, 3.2}};  // trianon.ts:18-19

// trianon.ts:21 — ringsOf(fit): the footprint and its courtyards
inline std::vector<Ring> ringsOf(const Fit& fit) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring
      : Ring{P2{-fit.hx, -fit.hz}, P2{fit.hx, -fit.hz}, P2{fit.hx, fit.hz}, P2{-fit.hx, fit.hz}};  // trianon.ts:22-23
  std::vector<Ring> rings{ring};  // trianon.ts:24
  if (fit.holes) rings.insert(rings.end(), fit.holes->begin(), fit.holes->end());  // trianon.ts:24
  return rings;
}

// trianon.ts:28 — pilasters between the bays along every face, the same spacing extrude gives its windows
inline void pilasters(MeshBuilder& out, const std::vector<Ring>& rings, double bay, double y0, double y1, const Rgb& c, const PilSpec& pil = GT.pil) {
  for (const Ring& r : rings) for (size_t i = 0; i < r.size(); i++) {  // trianon.ts:29
    const EdgeAt e = edgeAt(r, static_cast<int>(i));  // trianon.ts:30
    if (e.L < 3) continue;  // trianon.ts:31
    const double nb = jsMax(1, jsRound((e.L - 1.2) / bay)), step = (e.L - 1.2) / nb;  // trianon.ts:32
    for (int k = 0; k <= nb; k++) {  // trianon.ts:33
      const double u = 0.6 + k * step;  // trianon.ts:34
      boxAlong(out, e.a.x + e.tx * u + e.nx * pil.d / 2, (y0 + y1) / 2, e.a.z + e.tz * u + e.nz * pil.d / 2, pil.w / 2, (y1 - y0) / 2, pil.d / 2, e.heading, c);  // trianon.ts:35
    }  // trianon.ts:36
  }  // trianon.ts:37
}  // trianon.ts:38

// trianon.ts:40 — a balustrade round every ring at the roof's edge: plinth, posts at intervals, rail
inline void ringBalustrade(MeshBuilder& out, const std::vector<Ring>& rings, double y, const Rgb& c) {
  const double h = GT.bal.h;  // trianon.ts:41
  for (const Ring& r : rings) for (size_t i = 0; i < r.size(); i++) {  // trianon.ts:42
    const EdgeAt e = edgeAt(r, static_cast<int>(i));  // trianon.ts:43
    const auto at = [&](double u) -> std::pair<double, double> {  // trianon.ts:44
      return {e.a.x + e.tx * u - e.nx * 0.2, e.a.z + e.tz * u - e.nz * 0.2};
    };
    const auto mid = at(e.L / 2);  // trianon.ts:45
    boxAlong(out, mid.first, y + 0.12, mid.second, e.L / 2, 0.12, 0.25, e.heading, c);  // trianon.ts:46
    boxAlong(out, mid.first, y + h - 0.08, mid.second, e.L / 2, 0.08, 0.22, e.heading, c);  // trianon.ts:47
    const double n = jsMax(1, jsRound(e.L / 0.6));  // trianon.ts:48
    for (int k = 0; k <= n; k++) {  // trianon.ts:49
      const auto xz = at((e.L * k) / n);  // trianon.ts:50
      const bool post = std::fmod(k, jsMax(1, jsRound(GT.bal.post / 0.6))) == 0;  // trianon.ts:50
      boxAlong(out, xz.first, y + h / 2, xz.second, post ? 0.22 : 0.07, h / 2 - 0.1, post ? 0.22 : 0.07, e.heading, c);  // trianon.ts:51
    }  // trianon.ts:52
  }  // trianon.ts:53
}  // trianon.ts:54
}  // namespace trianon_ts

// trianon.ts:56 — export function versaillesGrandTrianon(out, fit)
inline void versaillesGrandTrianon(MeshBuilder& out, const Fit& fit) {
  using namespace trianon_ts;
  const std::vector<Ring> rings = ringsOf(fit);  // trianon.ts:57
  palaces::Pal p = palaces::palette(GT.stone, "#7d7f7c");  // trianon.ts:57
  p.trim = shade(hex(GT.stone), 1.04);  // trianon.ts:58
  palaces::ExtrudeOpts eo;  // trianon.ts:59
  eo.eaves = GT.eaves;  // trianon.ts:59
  eo.storeys = {GT.storey};  // trianon.ts:59
  eo.bay = GT.bay;  // trianon.ts:59
  eo.win = GT.win;  // trianon.ts:59
  eo.rise = 0.15;  // trianon.ts:59
  eo.inset = 0.3;  // trianon.ts:59
  eo.dormers = false;  // trianon.ts:59
  palaces::extrude(out, rings, p, eo);  // trianon.ts:59
  pilasters(out, rings, GT.bay, 0.3, GT.eaves - 0.7, hex(GT.marble));  // trianon.ts:60
  ringBalustrade(out, rings, GT.eaves + 0.15, shade(hex(GT.stone), 1.06));  // trianon.ts:61
}  // trianon.ts:62

}  // namespace geo
