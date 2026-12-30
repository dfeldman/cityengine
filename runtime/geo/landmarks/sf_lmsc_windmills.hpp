// lmSC: landmarks/sf/districts/parks.ts — dutchWindmill and murphyWindmill (smockTower + sailAssembly). `// parks.ts:N` tags.
// The sails are a rotor (MeshBuilder::rotors): drawn about the hub at the origin, spun about local +z. File-local names in
// geo::lmsc_windmills_ts.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "golden_gate.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmsc_windmills_ts {
// parks.ts:23
inline void orientedBeam(MeshBuilder& out, const V3& a, const V3& b, double wide, double thin, const Rgb& colour) {
  const double dy = std::fabs(b[1] - a[1]);
  const double d = jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]});
  const bool vertical = d < 1e-6 || dy / d > 0.98;
  gg::beam(out, a, b, vertical ? wide : thin, vertical ? thin : wide, colour);
}
// parks.ts:30
inline P2 centroidP2(const Ring& ring) {
  P2 a{0, 0};
  for (const P2& p : ring) a = {a.x + p.x / (double)ring.size(), a.z + p.z / (double)ring.size()};
  return a;
}
// parks.ts:33
inline Ring scaleRing(const Ring& ring, double k) {
  const P2 c = centroidP2(ring);
  Ring o;
  for (const P2& p : ring) o.push_back({c.x + (p.x - c.x) * k, c.z + (p.z - c.z) * k});
  return o;
}
// parks.ts:43
inline void frustumBand(MeshBuilder& out, const Ring& ring0, double y0, const Ring& ring1, double y1, const Rgb& colour, double tag) {
  for (size_t i = 0; i < ring0.size(); i++) {
    const size_t j = (i + 1) % ring0.size();
    const P2 a = ring0[i];
    const P2 b = ring0[j];
    const P2 e{b.x - a.x, b.z - a.z};
    const double L = jsOr1(jsHypot({e.x, e.z}));
    const double up = jsMax(0.2, (y1 - y0) / jsMax(0.5, jsHypot({ring1[i].x - a.x, ring1[i].z - a.z})));
    const V3 n{e.z / L, 1 / up, -e.x / L};
    const double nl = jsOr1(jsHypot({n[0], n[1], n[2]}));
    out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{ring1[j].x, y1, ring1[j].z}, V3{ring1[i].x, y1, ring1[i].z}}},
             V3{n[0] / nl, n[1] / nl, n[2] / nl}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, colour, tag);
  }
}
// parks.ts:61
inline void frustumCap(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& colour, double tag) {
  const P2 c = centroidP2(ring);
  const Ring apex(ring.size(), c);
  frustumBand(out, ring, y0, apex, y1, colour, tag);
}
// parks.ts:67 smockTower(height, capHeight, taper, wall, capColour)(out, fit): the hub
inline V3 smockTower(double height, double capHeight, double taper, const Rgb& wall, const Rgb& capColour, MeshBuilder& out, const Fit& fit) {
  const double baseR = jsMin(fit.hx, fit.hz) * 0.95;
  const Ring ring0 = roundRing(towerRing(fit), baseR, 8);
  const double galleryY = height;
  const Ring topRing = scaleRing(ring0, taper);
  const double wallTag = surfaceTag("stucco");
  frustumBand(out, ring0, 0, topRing, galleryY, wall, wallTag);
  // parks.ts:76 the gallery: a thin, dark band standing only slightly proud of the shaft
  const Rgb DARK_TIMBER{0.16, 0.14, 0.12};
  const Ring galleryRing = insetRing(topRing, -0.35);
  frustumBand(out, topRing, galleryY, galleryRing, galleryY + 0.15, DARK_TIMBER, surfaceTag("clapboard"));
  frustumBand(out, galleryRing, galleryY + 0.15, galleryRing, galleryY + 0.55, DARK_TIMBER, surfaceTag("clapboard"));
  capPolygon(out, galleryRing, galleryY + 0.55, DARK_TIMBER, surfaceTag("clapboard"));
  // parks.ts:83 the cap: flares out wider than the gallery, then narrows to a point
  const double capBaseY = galleryY + 0.55;
  const Ring flareRing = scaleRing(galleryRing, 1.4);
  const Ring midRing = scaleRing(galleryRing, 0.85);
  const double capTag = surfaceTag("tile");
  frustumBand(out, galleryRing, capBaseY, flareRing, capBaseY + capHeight * 0.18, capColour, capTag);
  frustumBand(out, flareRing, capBaseY + capHeight * 0.18, midRing, capBaseY + capHeight * 0.55, capColour, capTag);
  frustumCap(out, midRing, capBaseY + capHeight * 0.55, capBaseY + capHeight, capColour, capTag);
  const P2 c = centroidP2(galleryRing);
  double hubOut = -INFINITY;  // parks.ts:93 Math.max(...flareRing.map(hypot))
  for (const P2& p : flareRing) hubOut = jsMax(hubOut, jsHypot({p.x - c.x, p.z - c.z}));
  hubOut = hubOut + 1.5;
  return {c.x, galleryY + 0.35, c.z + hubOut};
}
inline const Rgb SAIL_WOOD{0.58, 0.56, 0.51};  // parks.ts:149
inline const Rgb MILL_STUCCO{0.83, 0.8, 0.72};  // parks.ts:155
inline const Rgb MILL_CAP{0.15, 0.14, 0.13};
// parks.ts:98 the sails, a lattice on four whips, drawn about the hub into their own builder: a rotor about local +z
inline void sailAssembly(MeshBuilder& out, const V3& hub, double armLen, double spar, double sparThin, double /*crossAt*/, double /*crossHalf*/, double cross, double crossThin, double rpm = 8) {
  Rotor rot; MeshBuilder& sails = *rot.mb;
  const V3 O{0, 0, 0};
  const double W = armLen * 0.21;
  for (const double a : {0.0, 90.0, 180.0, 270.0}) {  // parks.ts:109
    const double rad = (a * 3.141592653589793) / 180;
    const double dx = jsSin(rad), dy = jsCos(rad);
    const double px = dy, py = -dx;
    auto P = [&](double along, double acrossW, double z = 0) -> V3 { return {dx * along + px * acrossW * W, dy * along + py * acrossW * W, z}; };
    orientedBeam(sails, O, P(armLen, 0), spar, sparThin, SAIL_WOOD);
    const double r0 = armLen * 0.2;
    orientedBeam(sails, P(r0, -0.28, 0.06), P(armLen, -0.28, 0.06), cross * 1.1, crossThin, SAIL_WOOD);  // parks.ts:117 the two rails
    orientedBeam(sails, P(r0, 0.72, 0.06), P(armLen, 0.72, 0.06), cross * 1.1, crossThin, SAIL_WOOD);
    const double n = jsMax(6, jsRound((armLen - r0) / 1.0));  // parks.ts:120 the sail bars, about a metre apart
    for (int k = 0; k <= n; k++) {
      const double r = r0 + ((armLen - r0) * k) / n;
      orientedBeam(sails, P(r, -0.28, 0.08), P(r, 0.72, 0.08), cross * 0.7, crossThin, SAIL_WOOD);
    }
  }
  orientedBeam(sails, V3{0, 0, -1.2}, V3{0, 0, 0.5}, spar * 1.6, spar * 1.6, Rgb{0.2, 0.18, 0.16});  // parks.ts:145 the hub's boss
  rot.x = hub[0]; rot.y = hub[1]; rot.z = hub[2]; rot.nx = 0; rot.ny = 0; rot.nz = 1; rot.rpm = rpm;  // parks.ts:146 (ny undefined: 0)
  out.rotors.push_back(rot);
}
}  // namespace lmsc_windmills_ts

// parks.ts:173 Dutch Windmill
inline void dutchWindmill(MeshBuilder& out, const Fit& fit) {
  using namespace lmsc_windmills_ts;
  const V3 hub = smockTower(20, 6, 0.55, MILL_STUCCO, MILL_CAP, out, fit);
  sailAssembly(out, hub, 17, 0.55, 0.14, 14, 1.4, 0.22, 0.1, 9);
}
// parks.ts:180 Murphy Windmill
inline void murphyWindmill(MeshBuilder& out, const Fit& fit) {
  using namespace lmsc_windmills_ts;
  const V3 hub = smockTower(24, 7, 0.52, MILL_STUCCO, MILL_CAP, out, fit);
  sailAssembly(out, hub, 22, 0.6, 0.16, 18, 1.7, 0.26, 0.12, 7);
}

namespace lmsc_windmills {
inline bool has(const std::string& k) { return k == "dutchWindmill" || k == "murphyWindmill"; }
inline bool build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "dutchWindmill") dutchWindmill(out, fit);
  else if (k == "murphyWindmill") murphyWindmill(out, fit);
  else return false;
  return true;
}
}  // namespace lmsc_windmills
}  // namespace geo
