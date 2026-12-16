// sf_lyon_steps.hpp — port of src/render/landmarks/sf/lyon-steps.ts (the Lyon Street Steps' hedges, urns and landings) and sf/stairways.ts (SF_STAIRWAYS).
// Line-by-line, `// lyon-steps.ts:<line>`. Built on stairway.hpp.
#pragma once
#include <functional>
#include <map>
#include <string>
#include "stairway.hpp"

namespace geo {
namespace lyon {
using namespace stairway_kit;

inline const Rgb HEDGE_DARK{0.25, 0.39, 0.22}, HEDGE_LIGHT{0.44, 0.55, 0.26}, HEDGE_SHADE{0.16, 0.27, 0.16};  // lyon-steps.ts:50
inline const Rgb FLOWER{0.60, 0.45, 0.47}, STONE{0.80, 0.78, 0.74}, STUCCO{0.84, 0.82, 0.76};
constexpr double LEAF = 0;

// lyon-steps.ts:68 the stair itself, as Lyon Street builds it
inline StairwayStyle LYON_STYLE() {
  StairwayStyle s;
  s.riser = 0.165; s.maxRisers = 15; s.landing = 1.5; s.cheek = 0.42; s.cheekStep = 3; s.levelBelow = 1.0;
  s.centreRail = true; s.sideRails = true; s.newels = true;
  s.colour = Rgb{0.60, 0.59, 0.56}; s.treadColour = Rgb{0.80, 0.79, 0.75}; s.copingColour = STONE; s.newelColour = STONE;
  s.material = "concrete";
  return s;
}

// lyon-steps.ts:171 a stone urn on the parapet
inline void urn(MeshBuilder& out, double x, double z, double y) {
  const double concrete = surfaceTag("concrete");
  boxAlong(out, x, y + 0.14, z, 0.26, 0.14, 0.26, 0, STONE, concrete);
  prism(out, x, z, y + 0.28, y + 0.42, 0.13, 8, STONE, concrete, 0.2, false);
  prism(out, x, z, y + 0.42, y + 0.78, 0.2, 8, STONE, concrete, 0.3, false);
  prism(out, x, z, y + 0.78, y + 0.86, 0.3, 8, STONE, concrete, 0.32, true);
  prism(out, x, z, y + 0.84, y + 1.18, 0.31, 8, HEDGE_DARK, LEAF, 0.1, true);
}

// lyon-steps.ts:96 the stepping hedge (one box per side per flight, level per flight), the stucco retaining wall and the proud shrubs
inline void hedgeBeside(MeshBuilder& out, const StairwayFlight& f) {
  const double stuccoTag = surfaceTag("stucco");
  const double heading = std::atan2(f.tz, -f.tx);
  const double midU = f.run / 2;
  const double CLIP = 1.15, DEPTH = 1.5, WALL = 0.34;
  const double mid = (f.y0 + f.y1) / 2;
  const double top = mid + CLIP;
  for (double sgn : {-1.0, 1.0}) {
    const double off = sgn * (f.half + WALL + DEPTH / 2);
    const double cx = f.foot.x + f.tx * midU + f.nx * off;
    const double cz = f.foot.z + f.tz * midU + f.nz * off;
    const double base = f.y0 - 1.2;
    boxAlong(out, cx, (base + top) / 2, cz, f.run / 2, (top - base) / 2, DEPTH / 2, heading, HEDGE_DARK, LEAF);
    boxAlong(out, f.foot.x + f.tx * midU + f.nx * sgn * (f.half + WALL + 0.06), (base + top) / 2, f.foot.z + f.tz * midU + f.nz * sgn * (f.half + WALL + 0.06),
             f.run / 2, (top - base) / 2, 0.06, heading, HEDGE_SHADE, LEAF);
    for (int k = 0; k < 3; k++) {
      const double u = f.run * (0.22 + 0.28 * k);
      if (u > f.run - 0.6) break;
      const double y = f.y0 + (u / f.run) * (f.y1 - f.y0);
      const double r = 0.62 + 0.12 * ((k + (sgn > 0 ? 1 : 0)) % 3);
      const double sx = f.foot.x + f.tx * u + f.nx * sgn * (f.half + WALL + DEPTH * 0.4);
      const double sz = f.foot.z + f.tz * u + f.nz * sgn * (f.half + WALL + DEPTH * 0.4);
      prism(out, sx, sz, jsMax(y, top - 1.9), top + 0.45, r * 0.55, 8, HEDGE_DARK, LEAF, r, true);
    }
    const double wx = f.foot.x + f.tx * midU + f.nx * sgn * (f.half + WALL + DEPTH);
    const double wz = f.foot.z + f.tz * midU + f.nz * sgn * (f.half + WALL + DEPTH);
    const double wTop = mid - 0.2;
    boxAlong(out, wx, (f.y0 - 0.8 + wTop) / 2, wz, f.run / 2, (wTop - f.y0 + 0.8) / 2, 0.18, heading, STUCCO, stuccoTag);
  }
}

// lyon-steps.ts:143 the landings: parapet, urns, planted bed
inline void dressLanding(MeshBuilder& out, const StairwayLanding& l) {
  const double stuccoTag = surfaceTag("stucco"), concrete = surfaceTag("concrete");
  const double heading = std::atan2(l.tz, -l.tx);
  for (double sgn : {-1.0, 1.0}) {
    const double bx = l.at.x + l.nx * sgn * (l.half + 0.2);
    const double bz = l.at.z + l.nz * sgn * (l.half + 0.2);
    const double pl = jsMax(0.6, l.halfLong - 1.2);
    boxAlong(out, bx, l.y + 0.42, bz, pl, 0.42, 0.14, heading, STUCCO, stuccoTag);
    boxAlong(out, bx, l.y + 0.88, bz, pl, 0.05, 0.19, heading, STONE, concrete);
    for (double e : {-1.0, 1.0}) urn(out, bx + l.tx * e * (pl - 0.25), bz + l.tz * e * (pl - 0.25), l.y + 0.93);
    const double px = l.at.x + l.nx * sgn * (l.half + 1.1);
    const double pz = l.at.z + l.nz * sgn * (l.half + 1.1);
    boxAlong(out, px, l.y + 0.18, pz, l.halfLong, 0.34, 0.55, heading, HEDGE_LIGHT, LEAF);
    boxAlong(out, px + l.nx * sgn * 0.8, l.y + 0.34, pz + l.nz * sgn * 0.8, l.halfLong * 0.9, 0.5, 0.5, heading, HEDGE_DARK, LEAF);
    if (l.terrace) {
      boxAlong(out, px + l.nx * sgn * 1.5, l.y + 0.22, pz + l.nz * sgn * 1.5, l.halfLong * 0.8, 0.22, 0.4, heading, HEDGE_LIGHT, LEAF);
      boxAlong(out, px + l.nx * sgn * 2.0, l.y + 0.16, pz + l.nz * sgn * 2.0, l.halfLong * 0.7, 0.16, 0.35, heading, FLOWER, LEAF);
    }
  }
}

// lyon-steps.ts:88 decorateLyon
inline void decorateLyon(MeshBuilder& out, const StairwayResult& res) {
  for (const StairwayFlight& f : res.flights) hedgeBeside(out, f);
  for (const StairwayLanding& l : res.landings) dressLanding(out, l);
}

// stairway.ts:299 NamedStairway
struct NamedStairway {
  StairwayStyle style;
  std::optional<double> width;
  std::function<void(MeshBuilder&, const StairwayResult&)> decorate;
};

// sf/stairways.ts:16 SF_STAIRWAYS
inline std::map<std::string, NamedStairway> SF_STAIRWAYS() {
  return {{"Lyon Street", NamedStairway{LYON_STYLE(), 4.4, decorateLyon}}};
}

// stairs.ts:67 QUAY_STAIR_STYLE
inline StairwayStyle QUAY_STAIR_STYLE() {
  StairwayStyle s;
  s.riser = 0.16; s.maxRisers = 18; s.landing = 1.8; s.cheek = 0.95; s.cheekStep = 1; s.sideRails = false; s.newels = true;
  s.colour = Rgb{0.74, 0.7, 0.62}; s.treadColour = Rgb{0.68, 0.65, 0.58}; s.copingColour = Rgb{0.8, 0.77, 0.7}; s.newelColour = Rgb{0.76, 0.72, 0.64};
  return s;
}

// stairs.ts:167-178 a NAMED landmark stairway (`name` in SF_STAIRWAYS) or, name '', a quay stair (QUAY_STAIR_STYLE): built whole from the way's own polyline
// (`line`: x,z,y triples), `width` the way's own (stairs.ts:176 spec.width ?? max(1.6, e.width || 2.4)), then decorated
inline void specialStairway(MeshBuilder& out, const std::string& name, const std::vector<double>& line, double width) {
  static const std::map<std::string, NamedStairway> T = SF_STAIRWAYS();
  const auto it = T.find(name);
  const NamedStairway quay{QUAY_STAIR_STYLE(), std::nullopt, nullptr};
  const NamedStairway& spec = it != T.end() ? it->second : quay;
  std::vector<StairPoint> pts;
  for (size_t i = 0; i + 2 < line.size(); i += 3) pts.push_back({line[i], line[i + 1], line[i + 2]});
  const StairwayResult res = stairway(out, pts, spec.width ? *spec.width : jsMax(1.6, width), spec.style);
  if (spec.decorate) spec.decorate(out, res);
}

// lyon-steps.ts:204 `?model=lyonStreetSteps`: the whole run on its own (the six OSM ways, a straight profile over the drop)
inline void lyonStreetSteps(MeshBuilder& out) {
  static const std::vector<std::vector<std::array<double, 2>>> RUN_LL = {
    {{37.792949, -122.446467}, {37.793186, -122.446504}},
    {{37.793242, -122.446512}, {37.793499, -122.446552}},
    {{37.793507, -122.446465}, {37.793499, -122.446552}, {37.793491, -122.44664}},
    {{37.793626, -122.446659}, {37.793634, -122.446573}, {37.793643, -122.446485}},
    {{37.793634, -122.446573}, {37.793682, -122.44658}},
    {{37.793871, -122.446609}, {37.794188, -122.446658}, {37.794241, -122.446666}},
  };
  const double MID_LAT = 37.79360, MID_LON = -122.44657, DROP_PER_DEG = 31 / 0.0019;
  const double mLat = 111320;
  const double mLon = 111320 * std::cos((MID_LAT * M_PI) / 180);
  for (const auto& way : RUN_LL) {
    std::vector<StairPoint> line;
    for (const auto& ll : way) line.push_back({(ll[1] - MID_LON) * mLon, -(ll[0] - MID_LAT) * mLat, (37.79471 - ll[0]) * DROP_PER_DEG});
    const StairwayResult res = stairway(out, line, 4.4, LYON_STYLE());
    decorateLyon(out, res);
  }
}

}  // namespace lyon
}  // namespace geo
