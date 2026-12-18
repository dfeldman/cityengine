// The lettering that three SF "tower row" builders add after their tower(): the generated sf_tower_rows.hpp holds only the tower spec, so the
// signText calls live here and sf_tower_rows::build calls extras() after tower() (port/tools/gen-tower-rows.ts emits the same call).
// fireStation3/16: sf/districts/tierA-5.ts:21 fireStation(); t4b62_32947763: sf/downtown-t4.ts:902; market1089: sf/market-fidi.ts:1845 + frontLettering :1832.
#pragma once
#include <string>
#include "sf_lmt2_common.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_tower_row_signs {

// tierA-5.ts:12 fireStation(): the number over the doors, on the longest edge
inline void fireStationNumber(MeshBuilder& out, const Fit& fit, const char* number) {
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, longestEdge(ring));  // :21
  signText(out, number, e.mid.x + e.nx * 0.1, fit.height * 0.55, e.mid.z + e.nz * 0.1, 1.4, Rgb{0.92, 0.9, 0.86}, e.heading);  // :22
}

// market-fidi.ts:1832 frontLettering: on the front (local -z) of the fitted outline, centred over it, at height y
inline void frontLettering(MeshBuilder& out, const Fit& fit, const char* text, double y, double h, const Rgb& c) {
  const Ring ring = towerRing(fit);
  double minZ = INFINITY, cx = 0;
  for (const P2& p : ring) { minZ = jsMin(minZ, p.z); cx += p.x; }
  cx /= (double)ring.size();
  signText(out, text, cx, y, minZ - 0.08, h, c, M_PI);  // :1840
}

// after the row's tower(): the lettering, for the keys that have it (false for every other key)
inline bool extras(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "fireStation3") { fireStationNumber(out, fit, "3"); return true; }
  if (key == "fireStation16") { fireStationNumber(out, fit, "16"); return true; }
  if (key == "t4b62_32947763") {  // downtown-t4.ts:902
    const Ring ring = towerRing(fit);
    const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
    SignTextOpts o; o.heading = e.heading; o.lit = true;
    signText(out, "KPIX", e.mid.x + e.nx * 0.08, 21.6, e.mid.z + e.nz * 0.08, 1.1, Rgb{0.95, 0.95, 0.95}, o);
    return true;
  }
  if (key == "market1089") { frontLettering(out, fit, "MERRILL'S", 6.2, 0.9, Rgb{0.95, 0.94, 0.9}); return true; }
  return false;
}

}  // namespace sf_tower_row_signs
}  // namespace geo
