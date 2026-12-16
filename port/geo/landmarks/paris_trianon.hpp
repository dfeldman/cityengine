// paris/versailles/trianon.ts — THE GRAND TRIANON, versaillesGrandTrianon only. Line-by-line; `// trianon.ts:N` tags.
// NOT yet ported from this file: versaillesPetitTrianon, the hameau cottages (HAMEAU, hameauBuilder, TRIANON_BUILDERS).
#pragma once
#include <algorithm>
#include <array>
#include <optional>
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

namespace trianon_ts {  // trianon.ts:64-102 — the Petit Trianon's look, the Hameau's cottages and their shared builder

// trianon.ts:65 — the Petit Trianon: a cube of pale stone, a rusticated ground floor, the piano nobile's tall windows and an
// attic's square ones under a flat roof and balustrade; Corinthian pilasters across the upper two
struct PTLook { std::string stone; double eaves, bay, win; PilSpec pil; std::array<double, 2> order; std::vector<palaces::Storey> storeys; };
inline const PTLook PT{"#e9dfc9", 14.2, 4.6, 1.7, {0.9, 0.45}, {4.4, 13.4},
                       {palaces::Storey{0, 2.6, true, 0.9}, palaces::Storey{5, 3.6, false, 0.4}, palaces::Storey{10.6, 1.5, false, 0.3}}};  // trianon.ts:65-68

// trianon.ts:86 — a Hameau building: its storeys, wall colour, roof colour and pitch (rise over the inset); thatch is a deep, soft rise
struct Cottage { std::string walls, roof; int storeys; double rise, inset; std::optional<double> eaves; };
inline const std::string THATCH = "#8b7550", TILE = "#9a5a3f";  // trianon.ts:87

// trianon.ts:89 hameauBuilder(c): the cottage's ring, storeys and roof
inline void hameauBuilder(MeshBuilder& out, const Fit& fit, const Cottage& c) {
  palaces::Pal p = palaces::palette(c.walls, c.roof);  // trianon.ts:99
  p.trim = hex("#6b5238");  // trianon.ts:100 (the timber)
  std::vector<palaces::Storey> st;  // trianon.ts:101
  for (int i = 0; i < c.storeys; i++) st.push_back(palaces::Storey{i * 3.0, 1.3, false, 0.8});
  palaces::ExtrudeOpts eo;  // trianon.ts:102
  eo.eaves = c.eaves ? *c.eaves : c.storeys * 3 + 0.3;  // trianon.ts:102
  eo.storeys = st;  // trianon.ts:102
  eo.bay = 3.2;  // trianon.ts:102
  eo.win = 1.0;  // trianon.ts:102
  eo.rise = c.rise;  // trianon.ts:102
  eo.inset = c.inset;  // trianon.ts:102
  eo.dormers = false;  // trianon.ts:102
  palaces::extrude(out, ringsOf(fit), p, eo);  // trianon.ts:102
}

// trianon.ts:91-97 HAMEAU: one entry per cottage (the Tour de Marlborough is the round tower, with its own eaves)
inline const Cottage HAMEAU_MAISON_REINE{"#e2d4b8", TILE, 2, 4.2, 3.2, std::nullopt};
inline const Cottage HAMEAU_BILLARD{"#e2d4b8", TILE, 2, 3.8, 3.0, std::nullopt};
inline const Cottage HAMEAU_MOULIN{"#d8c7a4", THATCH, 2, 4.5, 3.4, std::nullopt};
inline const Cottage HAMEAU_RECHAUFFOIR{"#d8c7a4", THATCH, 1, 4.0, 3.0, std::nullopt};
inline const Cottage HAMEAU_BOUDOIR{"#e6dac2", THATCH, 1, 3.2, 2.6, std::nullopt};
inline const Cottage HAMEAU_LAITERIE{"#e8ddc6", THATCH, 1, 3.6, 2.8, std::nullopt};
inline const Cottage HAMEAU_COLOMBIER{"#d8c7a4", THATCH, 1, 3.4, 2.6, std::nullopt};
inline const Cottage HAMEAU_GARDE{"#d8c7a4", THATCH, 1, 3.6, 2.8, std::nullopt};
inline const Cottage HAMEAU_FERME{"#d5c3a0", THATCH, 1, 4.0, 3.2, std::nullopt};
inline const Cottage HAMEAU_MARLBOROUGH{"#e6dbc4", "#7a6a55", 4, 1.4, 1.6, 13.0};  // the Tour de Marlborough: round tower, low cap

}  // namespace trianon_ts

// trianon.ts:70 — export function versaillesPetitTrianon(out, fit)
inline void versaillesPetitTrianon(MeshBuilder& out, const Fit& fit) {
  const std::vector<Ring> rings = trianon_ts::ringsOf(fit);  // trianon.ts:71
  const trianon_ts::PTLook& PT = trianon_ts::PT;
  palaces::Pal p = palaces::palette(PT.stone, "#7d7f7c");  // trianon.ts:71
  palaces::ExtrudeOpts eo;  // trianon.ts:72
  eo.eaves = PT.eaves;  // trianon.ts:72
  eo.storeys = PT.storeys;  // trianon.ts:72
  eo.bay = PT.bay;  // trianon.ts:72
  eo.win = PT.win;  // trianon.ts:72
  eo.rise = 0.15;  // trianon.ts:72
  eo.inset = 0.3;  // trianon.ts:72
  eo.dormers = false;  // trianon.ts:72
  palaces::extrude(out, rings, p, eo);  // trianon.ts:72
  const Rgb light = shade(hex(PT.stone), 1.07);  // trianon.ts:73
  trianon_ts::pilasters(out, rings, PT.bay, PT.order[0], PT.order[1], light, PT.pil);  // trianon.ts:74
  // the band over the rusticated ground floor
  for (const Ring& r : rings) {  // trianon.ts:76
    for (size_t i = 0; i < r.size(); i++) {  // trianon.ts:77
      const EdgeAt e = edgeAt(r, (int)i);  // trianon.ts:78
      boxAlong(out, e.mid.x + e.nx * 0.2, PT.order[0] - 0.2, e.mid.z + e.nz * 0.2, e.L / 2 + 0.2, 0.2, 0.3, e.heading, light);  // trianon.ts:79
    }
  }
  trianon_ts::ringBalustrade(out, rings, PT.eaves + 0.15, light);  // trianon.ts:81
}  // trianon.ts:82

// trianon.ts:91-101 the Hameau's cottages, re-exported into geo
inline void hameauMaisonReine(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_MAISON_REINE); }
inline void hameauBillard(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_BILLARD); }
inline void hameauMoulin(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_MOULIN); }
inline void hameauRechauffoir(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_RECHAUFFOIR); }
inline void hameauBoudoir(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_BOUDOIR); }
inline void hameauLaiterie(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_LAITERIE); }
inline void hameauColombier(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_COLOMBIER); }
inline void hameauGarde(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_GARDE); }
inline void hameauFerme(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_FERME); }
inline void hameauMarlborough(MeshBuilder& out, const Fit& fit) { trianon_ts::hameauBuilder(out, fit, trianon_ts::HAMEAU_MARLBOROUGH); }


}  // namespace geo
