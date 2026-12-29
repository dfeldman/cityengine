// city/sf/bridges.ts — the Golden Gate's roadway profile and where its straight ends (the models import these, so a model and its declared deck
// cannot disagree). Line-by-line, `// bridges.ts:N`. Only the Golden Gate part: the Bay Bridge half and GOLDEN_GATE_DECKS (a DeckDecl for the bake's
// deck-conform) are not needed by any builder yet.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace downtown_bridges {

// bridges.ts:13-15
constexpr double GG_MAIN = 1280;
constexpr double GG_SIDE = 343;
constexpr double GG_DECK_HALF = 13.7;

// bridges.ts:29-30 falling 2.9% down the San Francisco side span and approach, 0.4% down the Marin one
constexpr double SOUTH_FALL = 0.0286;
constexpr double NORTH_FALL = 0.004;

// bridges.ts:31 the roadway's height at z, over the water line: 69.5 m at the towers, sagging to 67 m at mid-span
inline double goldenGateDeckY(double z) {
  const double a = std::fabs(z);
  if (a <= GG_MAIN / 2) {
    const double t = a / (GG_MAIN / 2);
    return 67 + 2.5 * t * t;
  }
  return 69.5 - (z < 0 ? SOUTH_FALL : NORTH_FALL) * (a - GG_MAIN / 2);
}

// bridges.ts:62-65 the south end in OSM's order: side span, Pylon S1, the Fort Point arch, Pylon S2, the anchorage
constexpr double GG_SOUTH_ANCHORAGE = 38;
constexpr double GG_FORT_POINT_ARCH = 112;
constexpr double GG_SOUTH_END = -(GG_MAIN / 2 + GG_SIDE) - GG_FORT_POINT_ARCH - GG_SOUTH_ANCHORAGE - 21;
constexpr double GG_NORTH_END = 1226;

// ---- The Bay Bridge half (bridges.ts:75-216). Only what bay-bridge.ts reads is ported here: the frame constants, the deck
// profile, HELIX and BAY_BIKEWAY's points. An AuthoredWay's a/b ends and kind are bake-only (the grader), so they are omitted.

// bridges.ts:75-81
constexpr double BAY_ANCHOR_HALF = 30;     // the central anchorage's half-length along the bridge
constexpr double BAY_SIDE = 353;
constexpr double BAY_MAIN = 704;
constexpr double BAY_DECK_TOP = 72;        // bridges.ts:79 the upper roadway at the crest, over the water
constexpr double BAY_BETWEEN = 9.5;        // bridges.ts:81 the upper roadway over the lower

namespace bridges_ts {
// bridges.ts:89-93 — where the lower deck meets the land, in this frame (z along the bridge, y over the water)
constexpr double SF_LAND_Z = -1734, SF_LAND_Y = 30;
constexpr double YBI_PORTAL_Z = 1684, YBI_PORTAL_Y = 54.0;
constexpr double YBI_EAST_Z = 1907, YBI_EAST_Y = 56.1;
constexpr double STEADY = 0.4;            // how much of each fall is a steady grade
}  // namespace bridges_ts

// bridges.ts:96-103 — The LOWER roadway's height at z (eastbound, inside the truss)
inline double bayLowerY(double z) {
  const double crest = BAY_DECK_TOP - BAY_BETWEEN;
  auto fall = [](double t) -> double { return bridges_ts::STEADY * t + (1 - bridges_ts::STEADY) * t * t; };
  if (z <= 0) return crest - (crest - bridges_ts::SF_LAND_Y) * fall(jsMin(1, -z / -bridges_ts::SF_LAND_Z));
  if (z <= bridges_ts::YBI_PORTAL_Z) return crest - (crest - bridges_ts::YBI_PORTAL_Y) * fall(z / bridges_ts::YBI_PORTAL_Z);
  // through the tunnel and out: a steady climb of 1%
  return bridges_ts::YBI_PORTAL_Y + (bridges_ts::YBI_EAST_Y - bridges_ts::YBI_PORTAL_Y) *
         jsMin(1, (z - bridges_ts::YBI_PORTAL_Z) / (bridges_ts::YBI_EAST_Z - bridges_ts::YBI_PORTAL_Z));
}
// bridges.ts:105 — The UPPER roadway's height: the lower's, plus the truss between
inline double bayUpperY(double z) { return bayLowerY(z) + BAY_BETWEEN; }

// bridges.ts:187 — the helix: its centre, radius at the foot and how much it opens each turn
struct Helix { double x, z, r, open, foot, landTurns, upperTurns; };
inline const Helix HELIX{-62, -1070, 18, 0.3, 4, 6.25, 2};

struct XZ { double x, z; };
struct XZY { double x, z, y; };

namespace bridges_ts {
constexpr double HELIX_Z = -1070;   // bridges.ts:189

// bridges.ts:190
inline XZ helixAt(double phi) {
  const double r = HELIX.r + (HELIX.open * (phi + M_PI / 2)) / (2 * M_PI);
  return {HELIX.x + r * jsCos(phi), HELIX.z + r * jsSin(phi)};
}
// bridges.ts:195 — the helix from angle phi0 to phi1, its height straight in arc length from y0 to y1, a point every ~4 m
inline std::vector<XZY> helixRun(double phi0, double phi1, double y0, double y1) {
  const int n = (int)std::ceil(((phi1 - phi0) * (HELIX.r + 2)) / 4);
  std::vector<XZ> pts;
  for (int i = 0; i <= n; i++) pts.push_back(helixAt(phi0 + ((phi1 - phi0) * i) / n));
  std::vector<double> cum{0};
  for (size_t i = 1; i < pts.size(); i++) cum.push_back(cum[i - 1] + jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z}));
  const double L = cum.back();
  std::vector<XZY> out;
  for (size_t i = 0; i < pts.size(); i++) out.push_back({pts[i].x, pts[i].z, y0 + ((y1 - y0) * cum[i]) / L});
  return out;
}
// bridges.ts:209 — a straight run from one point to another at height y, a point every `step` m
inline std::vector<XZY> level(XZ from, XZ to, double y, double step = 4) {
  const int n = (int)jsMax(1, std::ceil(jsHypot({to.x - from.x, to.z - from.z}) / step));
  std::vector<XZY> out;
  for (int i = 0; i <= n; i++) out.push_back({from.x + ((to.x - from.x) * i) / n, from.z + ((to.z - from.z) * i) / n, y});
  return out;
}
}  // namespace bridges_ts

// bridges.ts:203-215
inline const double LOWER_Y = bayLowerY(bridges_ts::HELIX_Z);
inline const double UPPER_Y = bayUpperY(bridges_ts::HELIX_Z);
inline const double PHI_FOOT = -M_PI / 2;
inline const double PHI_LOWER = PHI_FOOT + 2 * M_PI * HELIX.landTurns;
inline const double PHI_UPPER = PHI_LOWER + 2 * M_PI * HELIX.upperTurns;
inline const XZ foot = bridges_ts::helixAt(PHI_FOOT);
inline const XZ lowerLanding = bridges_ts::helixAt(PHI_LOWER);
inline const XZ upperLanding = bridges_ts::helixAt(PHI_UPPER);

struct BayWay { std::string name; std::vector<XZY> points; };

// bridges.ts:216-233 — the bikes-only helix in the bay, the boardwalk out to it, and the two bridges across to the decks
inline const std::vector<BayWay> BAY_BIKEWAY = {
    // bridges.ts:218 from The Embarcadero at Harrison Street, out over the water between the piers to the helix's foot
    {"Bay Bridge Bikeway", {{-96, -1209, 3.2}, {-100, -1180, 3.4}, {-95, -1155, 3.6}, {-82, -1130, 3.8}, {-70, -1106, 4}, {foot.x, foot.z, HELIX.foot}}},
    // bridges.ts:223
    {"Bay Bridge Bikeway", bridges_ts::helixRun(PHI_FOOT, PHI_LOWER, HELIX.foot, LOWER_Y)},
    // bridges.ts:224
    {"Bay Bridge Bikeway", bridges_ts::helixRun(PHI_LOWER, PHI_UPPER, LOWER_Y, UPPER_Y)},
    // bridges.ts:226 across to the decks, level: the lower roadway on the axis, the upper 3.5 m to its left
    {"Bay Bridge Bikeway", bridges_ts::level(lowerLanding, {0, bridges_ts::HELIX_Z}, LOWER_Y)},
    // bridges.ts:227
    {"Bay Bridge Bikeway", bridges_ts::level(upperLanding, {-3.5, bridges_ts::HELIX_Z}, UPPER_Y)},
};

}  // namespace downtown_bridges
}  // namespace geo
