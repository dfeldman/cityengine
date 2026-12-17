// landmarks/paris/versailles/communs.ts:100-127 versaillesOrangerie (the one communs.ts builder paris_versailles_communs.hpp left out):
// the U of the Orangerie with the two Cent-Marches flights' strips cut out by polygon-clipping's difference(). Ported by lmPC.
#pragma once
#include <cmath>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../polygon_clipping.hpp"
#include "paris_versailles_communs.hpp"
#include "paris_versailles_orangerie_data.hpp"

namespace geo {
namespace orangerie_ts {

// orangerie-data.ts:7 ORANGERIE_RING (generated from the TS by lmPC)
inline const std::vector<orangerie_data_ts::EN> ORANGERIE_RING = {{-112.5,-31.9},{-104.4,-35.1},{-94.6,-39},{-94,-37.6},{-74.8,10.6},{-73.2,10},{-66.1,27.6},{-67.5,28.1},{-54.8,59.3},{-53.4,58.8},{-52.4,61.3},{-49.4,60.7},{-46.9,60.6},{-43.9,60.9},{-41.3,61.7},{-38.8,62.7},{-37,64.1},{-35.3,65.9},{-33.9,67.8},{-33.1,69.9},{-29.8,68.5},{-29.2,70},{10.3,54.3},{9.4,52},{38.9,40},{39.6,41.9},{79,25.9},{78.4,24.1},{81.6,22.7},{80.8,20.4},{80.5,17.9},{80.9,15.1},{81.6,12.5},{82.5,10.3},{83.9,8.1},{86,6},{90,3.6},{89.2,1.2},{90.7,0.5},{76.9,-32.3},{75.5,-31.6},{68.9,-48},{70.2,-48.6},{50.2,-96.5},{49.8,-97.6},{59.8,-101.8},{68.4,-105.4},{68.9,-104.1},{108.4,-8.6},{130.6,-17.6},{137.3,-0.3},{134.1,-0.6},{116.5,6.5},{116.3,7.8},{113.3,9.2},{94.8,16.8},{98,24.3},{102.7,35.3},{31.1,64},{-38.7,91.8},{-43,81.2},{-45,76.3},{-46,76.7},{-47.1,76.2},{-47.5,75.3},{-64.7,82.5}};

// communs.ts:48 ORANGERIE
inline const communs_ts::Dep ORANGERIE{"#ddd0b4", std::nullopt, std::nullopt, 13, 0.4, 0.4, 6.2, 3.6, {{0, 10, true, 0.8}}, false};
// communs.ts:100 STAIR_CUT
struct StairCutT { double across, along, minArea; };
constexpr StairCutT STAIR_CUT{10.8, 33, 60};

// communs.ts:103 areaOf
inline double areaOf(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& a = r[i];
    const P2& b = r[(i + 1) % r.size()];
    s = s + a.x * b.z - b.x * a.z;
  }
  return std::fabs(s) / 2;
}

// communs.ts:106 minusRect: a polygon with a rectangle (centre c, axis angle a, half-sizes hu, hv) taken out, as separate pieces
inline std::vector<Ring> minusRect(const Ring& poly, const P2& c, double a, double hu, double hv) {
  const double ux = jsCos(a), uz = jsSin(a);
  auto at = [&](double u, double v) -> pc::Pair { return {c.x + u * ux - v * uz, c.z + u * uz + v * ux}; };
  pc::Ring subj;
  for (const P2& p : poly) subj.push_back({p.x, p.z});
  const pc::MultiPolygon cut = pc::difference(pc::MultiPolygon{pc::Polygon{subj}},
                                              {pc::MultiPolygon{pc::Polygon{pc::Ring{at(-hu, -hv), at(hu, -hv), at(hu, hv), at(-hu, hv)}}}});
  std::vector<Ring> res;
  for (const pc::Polygon& m : cut) {
    Ring q;
    for (size_t i = 0; i + 1 < m[0].size(); i++) q.push_back(P2{m[0][i][0], m[0][i][1]});
    res.push_back(q);
  }
  return res;
}

}  // namespace orangerie_ts

// communs.ts:113 versaillesOrangerie
inline void versaillesOrangerie(MeshBuilder& out, const Fit& fit) {
  using orangerie_ts::STAIR_CUT;
  std::vector<Ring> pieces;
  if (fit.ring && fit.ring->size() >= 3) pieces.push_back(*fit.ring);
  if (!pieces.empty()) {
    const enframe::Frame F = enframe::registerRing(orangerie_ts::ORANGERIE_RING, fit);
    for (const auto& f : orangerie_data_ts::CENT_FLIGHTS) {
      const double r = (f.up * M_PI) / 180;
      const P2 c = F.xz(f.c[0], f.c[1]), t = F.xz(f.c[0] + jsSin(r), f.c[1] + jsCos(r));
      const double a = jsAtan2(t.z - c.z, t.x - c.x);
      std::vector<Ring> next;
      for (const Ring& q : pieces)
        for (Ring& k : orangerie_ts::minusRect(q, c, a, STAIR_CUT.along, STAIR_CUT.across))
          if (k.size() >= 3 && orangerie_ts::areaOf(k) >= STAIR_CUT.minArea) next.push_back(k);
      pieces = next;
    }
  }
  if (pieces.empty()) { communs_ts::dep(out, fit, orangerie_ts::ORANGERIE); return; }
  // communs.ts:124
  const palaces::Pal p = palaces::palette(orangerie_ts::ORANGERIE.stone, "#3f474d");
  palaces::ExtrudeOpts o;
  o.eaves = orangerie_ts::ORANGERIE.eaves; o.storeys = orangerie_ts::ORANGERIE.storeys; o.bay = orangerie_ts::ORANGERIE.bay;
  o.win = orangerie_ts::ORANGERIE.win; o.rise = orangerie_ts::ORANGERIE.rise; o.inset = orangerie_ts::ORANGERIE.inset; o.dormers = false;
  for (const Ring& q : pieces) palaces::extrude(out, std::vector<Ring>{q}, p, o);
}

}  // namespace geo
