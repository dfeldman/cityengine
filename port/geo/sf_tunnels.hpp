// sf_tunnels.hpp — port of src/render/landmarks/sf/tunnels.ts: San Francisco's street tunnels' hand-built portals (the Stockton Tunnel's Beaux-Arts faces, the Broadway Tunnel's
// two concrete portals, the Yerba Buena Tunnel's mouths) and SF_TUNNELS, the TunnelStyle table tunnels.hpp's Tunnels takes (`styles`). Line by line, `// sf/tunnels.ts:<line>`.
// Portals are built in the portal's own frame (tunnels.hpp PortalContext): x across, y up from the road at the mouth, z towards the viewer; the face is z = 0.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <map>
#include "tunnels.hpp"

namespace geo {
namespace sftunnels {

using tunnels::PortalContext;
using tunnels::PortalParts;
using tunnels::Rgb;
using tunnels::TunnelStyle;

// sf/tunnels.ts:29-44
inline const std::array<V2, 4> UVq = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr Rgb STONE{0.8, 0.79, 0.75}, PAVEMENT{0.3, 0.3, 0.31}, STONE_DARK{0.66, 0.65, 0.61}, STONE_LIGHT{0.86, 0.85, 0.81}, RECESS{0.1, 0.1, 0.11}, DOOR{0.86, 0.7, 0.18},
  TEAL{0.1, 0.52, 0.58}, SIGN_YELLOW{0.92, 0.72, 0.1}, CONCRETE{0.8, 0.77, 0.7}, CONCRETE_LIGHT{0.86, 0.84, 0.79}, ROCK{0.5, 0.46, 0.4}, SCRUB{0.22, 0.3, 0.15},
  GLASS{0.2, 0.23, 0.27}, RELIEF{0.26, 0.26, 0.27};
// sf/tunnels.ts:313-329
TUNE(double, YBI_BETWEEN, 9.5); TUNE(double, YBI_ARCH, 8);
constexpr Rgb YBI_GREY{0.63, 0.63, 0.6}, YBI_LIGHT{0.7, 0.7, 0.67}, YBI_JOINT{0.47, 0.47, 0.45};

using Quad = std::array<V3, 4>;

// sf/tunnels.ts:47 an axis-aligned box, all six faces out
inline void boxQ(MeshBuilder& out, double x0, double x1, double y0, double y1, double z0, double z1, const Rgb& col) {
  auto q = [&](const Quad& p, const V3& n) { out.quad(p, n, UVq, col, 0); };
  q({{{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}}, {0, 0, 1});
  q({{{x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}}}, {0, 0, -1});
  q({{{x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}}}, {0, 1, 0});
  q({{{x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}}}, {0, -1, 0});
  q({{{x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}}}, {1, 0, 0});
  q({{{x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}}}, {-1, 0, 0});
}

// sf/tunnels.ts:58 the face of a wall from x0 to x1, from `bottom(x)` up to `top`, at depth z, facing the viewer
inline void faceWall(MeshBuilder& out, double x0, double x1, const std::function<double(double)>& bottom, double top, double z, const Rgb& col, double step = 0.3) {
  for (double x = x0; x < x1 - 1e-6; x += step) {
    const double xb = jsMin(x1, x + step);
    const double b0 = bottom(x);
    const double b1 = bottom(xb);
    if (b0 >= top && b1 >= top) continue;
    out.quad({{{x, b0, z}, {xb, b1, z}, {xb, top, z}, {x, top, z}}}, {0, 0, 1}, UVq, col, 0);
  }
}

// sf/tunnels.ts:69 a band following the opening's edge, `w` wide, `d` proud of the face
inline void archBand(MeshBuilder& out, const PortalContext& c, double w, double d, const Rgb& col) {
  const double step = 0.25;
  for (double x = -c.half; x < c.half - 1e-6; x += step) {
    const double xb = jsMin(c.half, x + step);
    const auto t0 = c.opening(x);
    const auto t1 = c.opening(xb);
    if (!t0 || !t1) continue;
    out.quad({{{x, *t0, d}, {xb, *t1, d}, {xb, *t1 + w, d}, {x, *t0 + w, d}}}, {0, 0, 1}, UVq, col, 0);
    // its soffit, under the band's front edge, for a little depth
    out.quad({{{x, *t0, 0}, {xb, *t1, 0}, {xb, *t1, d}, {x, *t0, d}}}, {0, -1, 0}, UVq, STONE_DARK, 0);
  }
}

// sf/tunnels.ts:83 an engaged column: a half-octagon shaft with a base and a capital block
inline void column(MeshBuilder& out, double x, double y0, double y1, double r, const Rgb& col) {
  const int n = 5;
  for (int k = 0; k < n; k++) {
    const double a0 = M_PI * ((double)k / n);
    const double a1 = M_PI * ((double)(k + 1) / n);
    auto p = [&](double a, double y) -> V3 { return {x - jsCos(a) * r, y, jsSin(a) * r}; };
    const double am = (a0 + a1) / 2;
    out.quad({{p(a0, y0 + 0.6), p(a1, y0 + 0.6), p(a1, y1 - 0.6), p(a0, y1 - 0.6)}}, {-jsCos(am), 0, jsSin(am)}, UVq, col, 0);
  }
  boxQ(out, x - r - 0.15, x + r + 0.15, y0, y0 + 0.6, 0, r + 0.15, STONE_LIGHT);
  boxQ(out, x - r - 0.2, x + r + 0.2, y1 - 0.6, y1, 0, r + 0.2, STONE_LIGHT);
}

// sf/tunnels.ts:97 a round-headed opening, recessed: a dark (or coloured) panel set back, reveals, and a surround proud of the face
inline void archedDoor(MeshBuilder& out, double cx, double w, double h, const Rgb& fill) {
  const double r = w / 2;
  const double spring = h - r;
  auto top = [&](double x) { return spring + std::sqrt(jsMax(0, r * r - (x - cx) * (x - cx))); };
  const double step = w / 10;
  for (double x = cx - r; x < cx + r - 1e-6; x += step) {
    const double xb = x + step;
    out.quad({{{x, 0, -0.35}, {xb, 0, -0.35}, {xb, top(xb), -0.35}, {x, top(x), -0.35}}}, {0, 0, 1}, UVq, fill, 0);
    // the arch's soffit
    out.quad({{{x, top(x), 0}, {xb, top(xb), 0}, {xb, top(xb), -0.35}, {x, top(x), -0.35}}}, {0, -1, 0}, UVq, STONE_DARK, 0);
    // the surround
    out.quad({{{x, top(x), 0.08}, {xb, top(xb), 0.08}, {xb, top(xb) + 0.3, 0.08}, {x, top(x) + 0.3, 0.08}}}, {0, 0, 1}, UVq, STONE_LIGHT, 0);
  }
  for (double s : {-1.0, 1.0}) {
    const double x = cx + s * r;
    out.quad({{{x, 0, 0}, {x, 0, -0.35}, {x, spring, -0.35}, {x, spring, 0}}}, {-s, 0, 0}, UVq, STONE_DARK, 0);
  }
}

// sf/tunnels.ts:117 a flat disc on the face (a roundel), `d` proud
inline void roundel(MeshBuilder& out, double x, double y, double r, double d, const Rgb& col) {
  const int n = 12;
  for (int k = 0; k < n; k++) {
    const double a0 = (2 * M_PI * k) / n;
    const double a1 = (2 * M_PI * (k + 1)) / n;
    out.quad({{{x, y, d}, {x + jsCos(a0) * r, y + jsSin(a0) * r, d}, {x + jsCos(a1) * r, y + jsSin(a1) * r, d}, {x, y, d}}}, {0, 0, 1}, UVq, col, 0);
  }
}

// sf/tunnels.ts:127 a balustrade from x0 to x1 standing on `y`: plinth, balusters, a rail on top
inline void balustrade(MeshBuilder& out, double x0, double x1, double y, double z) {
  boxQ(out, x0, x1, y, y + 0.2, z - 0.35, z + 0.05, STONE);
  for (double x = x0 + 0.25; x < x1 - 0.2; x += 0.42) boxQ(out, x - 0.08, x + 0.08, y + 0.2, y + 0.9, z - 0.25, z - 0.09, STONE_LIGHT);
  boxQ(out, x0, x1, y + 0.9, y + 1.08, z - 0.38, z + 0.06, STONE);
}

// sf/tunnels.ts:138 THE STOCKTON TUNNEL's portals (both alike)
inline PortalParts stocktonPortal(const PortalContext& c) {
  MeshBuilder face;
  double over = -INFINITY;
  for (double x = -c.half; x <= c.half; x += 1) over = jsMax(over, c.over(x));
  double street = -INFINITY;
  for (double x = -c.half; x <= c.half; x += 1) for (double z = 2; z <= 12; z += 1) street = jsMax(street, c.ground(x, -z));
  // the deck on top: the street over the mouth when there is one close above, else a parapet 2.2 m over the arch
  const double deck = over > c.crown + 0.8 && over < c.crown + 3.5 ? over
    : street > c.crown + 0.8 && street < c.crown + 3.5 ? street : c.crown + 2.2;
  const double W = c.half + 6.2;
  const double ent0 = deck - 1.3;
  // the face, round the opening and the two doorways, up to the entablature
  const double doorW = 1.9;
  const double doorH = 3.2;
  auto doorAt = [&](double x) -> std::optional<double> {
    for (double sd : {-1.0, 1.0}) {
      const double dx = sd * (c.half + 3.3);
      const double r = doorW / 2;
      if (std::fabs(x - dx) < r) return doorH - r + std::sqrt(jsMax(0, r * r - (x - dx) * (x - dx)));
    }
    return std::nullopt;
  };
  faceWall(face, -W, W, [&](double x) { return std::fabs(x) < c.half ? c.opening(x).value_or(0) : doorAt(x).value_or(0); }, ent0, 0, STONE, 0.19);
  // …and its BACK, its top and its ends: a solid wall 0.6 m thick, closed over the arch up to the deck
  const double T = 0.6;
  for (double x = -W; x < W - 1e-6; x += 0.19) {
    const double xb = jsMin(W, x + 0.19);
    const double b0 = std::fabs(x) < c.half ? c.opening(x).value_or(0) : 0;
    const double b1 = std::fabs(xb) < c.half ? c.opening(xb).value_or(0) : 0;
    if (b0 >= deck && b1 >= deck) continue;
    face.quad({{{xb, b1, -T}, {x, b0, -T}, {x, deck, -T}, {xb, deck, -T}}}, {0, 0, -1}, UVq, STONE, 0);
  }
  boxQ(face, -W, W, ent0, deck, -T, 0, STONE);
  for (double s : {-1.0, 1.0}) boxQ(face, s > 0 ? W - 0.05 : -W, s > 0 ? W : -W + 0.05, 0, ent0, -T, 0, STONE);
  // the street's deck from the wall back to where the ground comes up to it
  double D = T;
  for (double z = 1; z <= 12; z += 0.5) {
    D = z;
    if (c.ground(0, -z) >= deck - 0.3) break;
  }
  if (deck - c.crown > 0.8 && D > T) boxQ(face, -W, W, deck - 0.6, deck - 0.12, -D - 0.5, -T, PAVEMENT);
  archBand(face, c, 0.7, 0.18, STONE_LIGHT);
  // the keystone
  boxQ(face, -0.5, 0.5, c.crown - 0.2, jsMin(ent0, c.crown + 1.0), 0, 0.35, STONE_LIGHT);
  // the columns either side of the arch, and at the outer ends
  for (double s : {-1.0, 1.0}) {
    column(face, s * (c.half + 0.75), 0, ent0, 0.45, STONE_LIGHT);
    column(face, s * (W - 0.6), 0, ent0, 0.4, STONE_LIGHT);
    // the side doorway and the roundel over it
    const double dx = s * (c.half + 3.3);
    archedDoor(face, dx, doorW, doorH, s > 0 ? DOOR : RECESS);
    roundel(face, dx, jsMin(ent0 - 0.9, 4.6), 0.55, 0.1, STONE_LIGHT);
  }
  // the entablature: a plain frieze, then a cornice proud of it
  boxQ(face, -W - 0.3, W + 0.3, ent0, deck - 0.35, 0, 0.3, STONE_LIGHT);
  boxQ(face, -W - 0.5, W + 0.5, deck - 0.35, deck, -0.2, 0.55, STONE);
  // the street's balustrade along the top
  balustrade(face, -W - 0.3, W + 0.3, deck, 0.2);
  // "QUIET THROUGH TUNNEL" — a teal sign hung under the entablature, and the clearance diamond beside the arch
  boxQ(face, -0.8, 0.8, jsMax(c.crown - 0.2, ent0 - 1.2), jsMax(c.crown + 0.4, ent0 - 0.6), 0.4, 0.55, TEAL);
  const double dy = 4.0;
  const double dxs = c.half + 1.7;
  face.quad({{{dxs - 0.4, dy, 0.5}, {dxs, dy - 0.4, 0.5}, {dxs + 0.4, dy, 0.5}, {dxs, dy + 0.4, 0.5}}}, {0, 0, 1}, UVq, SIGN_YELLOW, 0);
  PortalParts out; out.face = std::move(face);
  return out;
}

// sf/tunnels.ts:219 THE BROADWAY TUNNEL, west portal: two round arches over the bores on a central pier, tall retaining walls lining the approach either side
inline PortalParts broadwayWest(const PortalContext& c) {
  MeshBuilder face;
  const double W = c.half + 3;
  const double top = c.crown + 2.6;
  faceWall(face, -W, W, [&](double x) { return std::fabs(x) < c.half ? c.opening(x).value_or(0) : 0; }, top, 0, CONCRETE);
  archBand(face, c, 0.9, 0.3, CONCRETE_LIGHT);
  // the coping along the top
  boxQ(face, -W - 0.2, W + 0.2, top, top + 0.35, -0.4, 0.3, CONCRETE_LIGHT);
  // the plaque on the pier (its face only)
  face.quad({{{-0.35, 2.2, 0.06}, {0.35, 2.2, 0.06}, {0.35, 2.9, 0.06}, {-0.35, 2.9, 0.06}}}, {0, 0, 1}, UVq, RELIEF, 0);
  // the retaining walls along the approach, their tops easing down to the ground 30 m out
  const int RUN = 30;
  for (double s : {-1.0, 1.0}) {
    const double x = s * (W + 0.2);
    std::vector<double> want;
    for (int z = 0; z <= RUN; z++) want.push_back(jsMax(1.1, jsMin(top, top * (1 - (double)z / RUN) + (c.ground(x, z) + 1.1) * ((double)z / RUN))));
    for (int z = RUN - 1; z >= 0; z--) want[z] = jsMax(want[z], want[z + 1]);
    for (int z = 1; z <= RUN; z++) want[z] = jsMax(want[z], want[z - 1] - 0.35);
    for (int z = 0; z < RUN; z++) {
      const double z0 = z, z1 = z + 1;
      const double h0 = want[z], h1 = want[z + 1];
      face.quad({{{x, 0, z0}, {x, 0, z1}, {x, h1, z1}, {x, h0, z0}}}, {-s, 0, 0}, UVq, CONCRETE, 0);
      face.quad({{{x + s * 0.6, 0, z1}, {x + s * 0.6, 0, z0}, {x + s * 0.6, h0, z0}, {x + s * 0.6, h1, z1}}}, {s, 0, 0}, UVq, CONCRETE, 0);
      face.quad({{{x, h0, z0}, {x, h1, z1}, {x + s * 0.6, h1, z1}, {x + s * 0.6, h0, z0}}}, {0, 1, 0}, UVq, CONCRETE_LIGHT, 0);
    }
  }
  PortalParts out; out.face = std::move(face);
  return out;
}

// sf/tunnels.ts:262 THE BROADWAY TUNNEL, east portal: the Chinatown Public Health Center standing over it
inline PortalParts broadwayEast(const PortalContext& c) {
  MeshBuilder face, mass;
  // across: the pylon to the viewer's left (south) is wide, the one to the right slim
  const double xl = -c.half - 8.6;
  const double xr = c.half + 0.8;
  const double D = 45;
  const double soffit = c.crown + 0.9;
  const double beam = soffit + 0.8;
  const double band0 = beam;
  const double band1 = band0 + 2.6;
  const double top = 19;
  // the face under the building: the two bores' arches in it, up to the soffit
  faceWall(face, xl, xr, [&](double x) { return std::fabs(x) < c.half ? c.opening(x).value_or(0) : 0; }, soffit, 0, CONCRETE_LIGHT, 0.2);
  archBand(face, c, 0.5, 0.15, CONCRETE);
  // the pylon faces and the soffit over the openings (drawn with the face, being down at road level)
  boxQ(face, xl, -c.half, 0, soffit, -1.5, 0, CONCRETE_LIGHT);
  boxQ(face, c.half, xr, 0, soffit, -1.5, 0, CONCRETE_LIGHT);
  // the building over it
  boxQ(mass, xl, xr, soffit, top, -D, 0, CONCRETE_LIGHT);
  // the beam, the relief band with the dragon, the window bays, the roof slab
  boxQ(mass, xl - 0.1, xr + 0.1, soffit, beam, 0, 0.25, CONCRETE_LIGHT);
  boxQ(mass, xl + 3.2, xr - 0.4, band0, band1, 0, 0.05, Rgb{0.6, 0.56, 0.5});
  // the dragon: a run of dark scales and a head, rising and falling
  double x = xl + 3.6;
  int k = 0;
  while (x < xr - 1.2) {
    const double h = 0.5 + 0.35 * jsSin(k * 0.9) + (k == 1 ? 0.5 : 0);
    const double w = 0.8 + 0.3 * jsCos(k * 1.7);
    boxQ(mass, x, x + w, band0 + 1.0 - h / 2, band0 + 1.3 + h / 2, 0.05, 0.3, RELIEF);
    x += w + 0.15;
    k++;
  }
  const int bays = 11;
  const double b0 = xl + 3.4;
  const double b1 = xr - 0.9;
  const double bw = (b1 - b0) / bays;
  for (int i = 0; i < bays; i++) {
    const double x0 = b0 + i * bw + 0.14;
    const double x1 = b0 + (i + 1) * bw - 0.14;
    boxQ(mass, x0, x1, band1 + 0.4, top - 1.6, 0, 0.02, GLASS);
    boxQ(mass, x0 - 0.12, x0, band1 + 0.3, top - 1.5, 0, 0.18, CONCRETE_LIGHT);
  }
  // the south pylon stands proud, full height, and the roof slab oversails everything
  boxQ(mass, xl - 0.2, xl + 3.0, 0, top + 0.2, 0, 0.4, CONCRETE);
  boxQ(mass, xl - 0.6, xr + 0.8, top, top + 0.7, -D - 0.5, 1.2, CONCRETE_LIGHT);
  PortalParts out; out.face = std::move(face); out.mass = std::move(mass);
  return out;
}

// sf/tunnels.ts:331 THE YERBA BUENA TUNNEL's mouths
inline PortalParts yerbaBuenaPortal(const PortalContext& c) {
  MeshBuilder face, mass;
  const double W = c.half + 7;
  const double top = YBI_BETWEEN + YBI_ARCH + 4.2;
  // the upper opening: across the whole width between the piers
  const double r = c.half + 1.2;
  const double y0 = YBI_BETWEEN + 3;
  // ring k: the bore's arch (k = 0) and the two rings round it, each 1.1 m wider and taller, 0.6 m further forward
  const double RING = 1.1, STEP = 0.6;
  auto arc = [&](double k) { return [=](double x) -> double {
    const double a = r + RING * k, bb = YBI_ARCH - 3 + RING * k;
    const double q = x / a;
    return y0 + bb * std::sqrt(jsMax(0, 1 - q * q));
  }; };
  auto lower = [&](double x) { return std::fabs(x) < c.half ? c.opening(x).value_or(0) : 0; };
  const double deckTop = YBI_BETWEEN + 0.9;
  // the band between the two openings: the upper deck's edge, a ledge right across the face
  faceWall(face, -r, r, lower, YBI_BETWEEN - 0.2, 0, YBI_GREY, 0.4);
  boxQ(face, -W, W, YBI_BETWEEN - 1.2, deckTop, 0, STEP * 2 + 0.3, YBI_LIGHT);
  // under the ledge, beside the lower opening: the face out to the headwall's line, and its return forward to it
  for (double side : {-1.0, 1.0}) {
    const double ao = r + RING * 2;
    faceWall(face, jsMin(side * r, side * ao), jsMax(side * r, side * ao), [](double) { return -2.0; }, YBI_BETWEEN - 1.2, 0, YBI_GREY, 0.4);
    const double x = side * ao;
    face.quad(side > 0 ? Quad{{{x, -2, 0}, {x, -2, STEP * 3}, {x, YBI_BETWEEN - 1.2, STEP * 3}, {x, YBI_BETWEEN - 1.2, 0}}}
                       : Quad{{{x, -2, STEP * 3}, {x, -2, 0}, {x, YBI_BETWEEN - 1.2, 0}, {x, YBI_BETWEEN - 1.2, STEP * 3}}}, {side, 0, 0}, UVq, YBI_GREY, 0);
  }
  // the rings: each an arched band from its inner curve to its outer, standing forward of the one inside it
  const int n = 72;
  for (int k = 0; k < 2; k++) {
    const auto inner = arc(k), outer = arc(k + 1);
    const double ai = r + RING * k, ao = r + RING * (k + 1);
    const double z = STEP * (k + 1);
    for (int i = 0; i < n; i++) {
      const double x0 = -ao + (2 * ao * i) / n, x1 = -ao + (2 * ao * (i + 1)) / n;
      const double b0 = std::fabs(x0) < ai ? inner(x0) : deckTop, b1 = std::fabs(x1) < ai ? inner(x1) : deckTop;
      const double t0 = outer(x0), t1 = outer(x1);
      // (beyond the inner ring's span the band runs down to the ledge as the jamb)
      face.quad({{{x0, std::fabs(x0) < ai ? b0 : deckTop, z}, {x1, std::fabs(x1) < ai ? b1 : deckTop, z}, {x1, t1, z}, {x0, t0, z}}}, {0, 0, 1}, UVq, k == 0 ? YBI_LIGHT : YBI_GREY, 0);
      // the soffit along the inner curve, from the ring inside back to this one
      if (std::fabs(x0) < ai && std::fabs(x1) < ai) face.quad({{{x1, b1, z - STEP}, {x0, b0, z - STEP}, {x0, b0, z}, {x1, b1, z}}}, {0, -1, 0}, UVq, YBI_JOINT, 0);
    }
    // the jamb returns: the inner ring's side, from the ledge to its springing, facing across the opening
    for (double side : {-1.0, 1.0}) {
      const double x = side * ai;
      face.quad(side > 0 ? Quad{{{x, deckTop, z - STEP}, {x, deckTop, z}, {x, y0, z}, {x, y0, z - STEP}}}
                         : Quad{{{x, deckTop, z}, {x, deckTop, z - STEP}, {x, y0, z - STEP}, {x, y0, z}}}, {-side, 0, 0}, UVq, YBI_JOINT, 0);
    }
  }
  // the headwall: forward of the outer ring, over its curve and down to the ground beyond it, with its own soffit
  const double zw = STEP * 3;
  const double ao = r + RING * 2;
  const auto outerArc = arc(2);
  faceWall(face, -ao, ao, [&](double x) { return std::fabs(x) < ao ? outerArc(x) : deckTop; }, top, zw, YBI_GREY, 0.3);
  for (int i = 0; i < n; i++) {
    const double x0 = -ao + (2 * ao * i) / n, x1 = -ao + (2 * ao * (i + 1)) / n;
    face.quad({{{x1, outerArc(x1), zw - STEP}, {x0, outerArc(x0), zw - STEP}, {x0, outerArc(x0), zw}, {x1, outerArc(x1), zw}}}, {0, -1, 0}, UVq, YBI_JOINT, 0);
  }
  for (double side : {-1.0, 1.0}) {
    faceWall(face, jsMin(side * ao, side * W), jsMax(side * ao, side * W), [](double) { return -2.0; }, top, zw, YBI_GREY, 0.5);
    // the outer jamb return
    const double x = side * ao;
    face.quad(side > 0 ? Quad{{{x, deckTop, zw - STEP}, {x, deckTop, zw}, {x, y0, zw}, {x, y0, zw - STEP}}}
                       : Quad{{{x, deckTop, zw}, {x, deckTop, zw - STEP}, {x, y0, zw - STEP}, {x, y0, zw}}}, {-side, 0, 0}, UVq, YBI_JOINT, 0);
    // the wide plain pier, a step forward again, full height and a little over
    boxQ(face, side > 0 ? W - 4.2 : -W, side > 0 ? W : -W + 4.2, -2, top + 0.8, zw, zw + 0.8, YBI_LIGHT);
  }
  // the panel joints in the headwall, over the arch, and its coping
  for (double x = -W + 4.2 + 5.2; x < W - 4.2 - 1; x += 5.2) {
    const double b = std::fabs(x) < ao ? outerArc(x) : -2;
    if (b < top - 0.8) boxQ(face, x - 0.06, x + 0.06, b, top - 0.6, zw, zw + 0.04, YBI_JOINT);
  }
  boxQ(face, -W, W, top - 0.6, top + 0.2, zw - 0.3, zw + 0.45, YBI_LIGHT);
  // the hill over and beside it: a mound of scrub over the bore, rising back from the face, and rock cuttings flaring out from the piers down to the ground either side
  const double D = 46;
  const double RISE = 7;
  const double FLARE = 16;
  const double crestZ = -D * 0.45;
  // the crown of the mound: from the face's top back and up to a crest, then level into the hill
  const V3 n1{0, 0.99, RISE / (D * 0.45)};
  mass.quad({{{-W, top, 0}, {W, top, 0}, {W, top + RISE, crestZ}, {-W, top + RISE, crestZ}}}, n1, UVq, SCRUB, 0);
  mass.quad({{{-W, top + RISE, crestZ}, {W, top + RISE, crestZ}, {W, top + RISE, -D}, {-W, top + RISE, -D}}}, {0, 1, 0}, UVq, SCRUB, 0);
  for (double side : {-1.0, 1.0}) {
    const double x = side * W, xo = side * (W + FLARE);
    // the rock cutting: a steep face from the pier's edge, turned back into the hill, down to the ground
    mass.quad(side > 0 ? Quad{{{x, -4, 0}, {xo, -4, -FLARE * 0.6}, {xo, top * 0.35, -FLARE * 0.6 - 4}, {x, top, 0}}}
                       : Quad{{{xo, -4, -FLARE * 0.6}, {x, -4, 0}, {x, top, 0}, {xo, top * 0.35, -FLARE * 0.6 - 4}}}, {0, 0, 1}, UVq, ROCK, 0);
    // and the mound's flank, from the crown down over the cutting's top to the ground
    mass.quad(side > 0 ? Quad{{{x, top, 0}, {xo, top * 0.35, -FLARE * 0.6 - 4}, {xo, -4, -D}, {x, top + RISE, -D}}}
                       : Quad{{{xo, top * 0.35, -FLARE * 0.6 - 4}, {x, top, 0}, {x, top + RISE, -D}, {xo, -4, -D}}}, {side * 0.7, 0.7, 0}, UVq, SCRUB, 0);
    mass.quad(side > 0 ? Quad{{{x, top, 0}, {x, top + RISE, crestZ}, {x, top + RISE, -D}, {x, top, 0}}}
                       : Quad{{{x, top, 0}, {x, top + RISE, -D}, {x, top + RISE, crestZ}, {x, top, 0}}}, {side, 0, 0}, UVq, SCRUB, 0);
  }
  PortalParts out; out.face = std::move(face); out.mass = std::move(mass);
  return out;
}

// sf/tunnels.ts:435 SF_TUNNELS
inline std::map<std::string, TunnelStyle> SF_TUNNELS() {
  std::map<std::string, TunnelStyle> m;
  {
    TunnelStyle s; s.vault = "segmental"; s.spring = 1.6; s.crown = 4.9;
    s.wall = Rgb{0.93, 0.78, 0.45}; s.wallTop = 2.4; s.vaultColour = Rgb{0.72, 0.66, 0.52};
    s.lamps = "springs"; s.walks = "both";
    s.portal = [](const PortalContext& c) -> std::optional<PortalParts> { return stocktonPortal(c); };
    m["Stockton Tunnel"] = s;
  }
  {
    TunnelStyle s; s.vault = "round"; s.twin = 0.8; s.spring = 1.6;
    s.wall = Rgb{0.9, 0.86, 0.42}; s.wallTop = 2.6; s.vaultColour = Rgb{0.86, 0.85, 0.72};
    s.lamps = "crown"; s.walks = "catwalk";
    s.portal = [](const PortalContext& c) -> std::optional<PortalParts> { return c.facing == 'e' ? broadwayEast(c) : broadwayWest(c); };
    m["Broadway"] = s;
  }
  // the Yerba Buena tunnel: OSM names its ways for the freeway; the lower roadway is layer -2, the upper -1
  {
    TunnelStyle s; s.vault = "segmental"; s.spring = 5.4; s.crown = 6.6;
    s.wall = Rgb{0.82, 0.8, 0.72}; s.wallTop = 3; s.vaultColour = Rgb{0.6, 0.6, 0.58};
    s.lamps = "springs"; s.walks = "both";
    s.portal = [](const PortalContext& c) -> std::optional<PortalParts> { return yerbaBuenaPortal(c); };
    m["Dwight D. Eisenhower Highway#-2"] = s;
  }
  {
    TunnelStyle s; s.vault = "segmental"; s.spring = 3; s.crown = YBI_ARCH - 0.4;
    s.wall = Rgb{0.82, 0.8, 0.72}; s.wallTop = 3; s.vaultColour = Rgb{0.74, 0.73, 0.68};
    s.lamps = "springs"; s.walks = "both";
    s.portal = [](const PortalContext&) -> std::optional<PortalParts> { return PortalParts{}; };
    m["Dwight D. Eisenhower Highway#-1"] = s;
  }
  return m;
}

}  // namespace sftunnels
}  // namespace geo
