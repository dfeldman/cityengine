// lmT10: sf/ms-edges.ts (msThirdStreetEsplanade, msFolsomMonumentalStair, veranda, mosconeBallroom). Line-by-line; `// ms-edges.ts:N` tags.
// out.decks pushes go to MeshBuilder::decks. LEVELS / UNDERCROFT_H come from moscone-south.ts (DECK_H = 4).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_pier39.hpp"
#include "sf_lmt10_stairs.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt10 {
namespace moscone {
inline constexpr double DECK_H = 4;                    // yerba-buena.ts:86
inline constexpr double UNDERCROFT_H = 2 * DECK_H;     // moscone-south.ts:79
struct Levels { double street = 0, garden = DECK_H, mezzanine = DECK_H * 1.5, wall = DECK_H * 2, upper = DECK_H * 3; };  // moscone-south.ts:101
inline const Levels LEVELS{};
}  // namespace moscone

namespace ms_edges_ts {
using moscone::LEVELS;
using moscone::UNDERCROFT_H;

inline double CONC() { return surfaceTag("concrete"); }
inline double METAL() { return surfaceTag("metal"); }
inline double GLASS() { return surfaceTag("glass"); }

inline const Rgb WHITE{0.89, 0.89, 0.87};
inline const Rgb PIER_WHITE{0.86, 0.86, 0.84};
inline const Rgb CANOPY_GLASS{0.62, 0.74, 0.76};
inline const Rgb CANOPY_FRAME{0.22, 0.23, 0.25};
inline const Rgb PLANT_BED{0.27, 0.34, 0.22};
inline const Rgb PINK{0.86, 0.6, 0.58};
inline const Rgb PINK_DK{0.74, 0.49, 0.48};
inline const Rgb DARK_ROOF{0.16, 0.16, 0.18};
inline const Rgb PALE_CANOPY{0.92, 0.9, 0.86};
inline const Rgb BLUEGREEN{0.32, 0.52, 0.53};
inline const Rgb SOLAR{0.11, 0.12, 0.17};

inline double headAlong(double dx, double dz) { return jsAtan2(-dz, dx); }  // ms-edges.ts:69

inline const P2 BALLROOM_V21{1084.153, -1015.601};  // :86
inline const P2 BALLROOM_V22{1111.616, -1042.741};
inline const P2 BALLROOM_V34{1056.091, -1075.268};
inline const P2 BALLROOM_V35{995.349, -1015.835};
inline P2 sub(const P2& p, const P2& o) { return {p.x - o.x, p.z - o.z}; }  // :104
inline P2 ESPLANADE_ORIGIN() { return {(BALLROOM_V21.x + BALLROOM_V22.x) / 2, (BALLROOM_V21.z + BALLROOM_V22.z) / 2}; }  // :107
inline Ring ESPLANADE_LINE() { return {sub(BALLROOM_V21, ESPLANADE_ORIGIN()), sub(BALLROOM_V22, ESPLANADE_ORIGIN())}; }
inline P2 FOLSOM_ORIGIN() { return {(BALLROOM_V34.x + BALLROOM_V35.x) / 2, (BALLROOM_V34.z + BALLROOM_V35.z) / 2}; }  // :111
inline Ring FOLSOM_LINE() { return {sub(BALLROOM_V34, FOLSOM_ORIGIN()), sub(BALLROOM_V35, FOLSOM_ORIGIN())}; }
inline Ring VERANDA_LINE() { return {sub(BALLROOM_V34, FOLSOM_ORIGIN()), sub(BALLROOM_V35, FOLSOM_ORIGIN())}; }  // :118

// ms-edges.ts:140
inline void msThirdStreetEsplanade(MeshBuilder& out, const Fit&) {
  const EdgeAt e = edgeAt(ESPLANADE_LINE(), 0);
  const double chord = e.L;
  const double sag = 9;
  const double radius = (chord * chord / 4 + sag * sag) / (2 * sag);
  const P2 centre{e.mid.x - e.nx * (radius - sag), e.mid.z - e.nz * (radius - sag)};
  const double halfAngle = std::asin(jsMin(1, chord / 2 / radius));
  const double midBearing = jsAtan2(e.mid.z - centre.z, e.mid.x - centre.x) / (2 * M_PI);
  const double turn = halfAngle / (2 * M_PI);
  const double from = midBearing - turn;
  const double to = midBearing + turn;
  std::vector<P2> top;  // :163
  for (int i = 0; i < 25; i++) {
    const double a = 2 * M_PI * (from + ((to - from) * i) / 24);
    top.push_back({centre.x + jsCos(a) * radius, centre.z + jsSin(a) * radius});
  }
  const double bedR0 = radius + 1.2;
  const double bedR1 = radius + 3.6;
  const int segs = 24;
  for (int i = 0; i < segs; i++) {
    const double a0 = 2 * M_PI * (from + (to - from) * ((double)i / segs));
    const double a1 = 2 * M_PI * (from + (to - from) * ((double)(i + 1) / segs));
    const Ring ring = {
      {centre.x + jsCos(a0) * bedR0, centre.z + jsSin(a0) * bedR0},
      {centre.x + jsCos(a1) * bedR0, centre.z + jsSin(a1) * bedR0},
      {centre.x + jsCos(a1) * bedR1, centre.z + jsSin(a1) * bedR1},
      {centre.x + jsCos(a0) * bedR1, centre.z + jsSin(a0) * bedR1},
    };
    capPolygon(out, ring, LEVELS.wall + 0.35, PLANT_BED, CONC());
    { DeckReq d; d.ring = ring; d.y = LEVELS.wall + 0.35; out.decks.push_back(d); }  // ms-edges.ts:176
  }
  const double canopyR = radius - 1.5;
  const double colR = radius - 0.4;
  const double nCols = jsMax(6, jsRound((to - from) * 2 * M_PI * colR / 6));
  const double colH = 4.5;
  const double y0 = LEVELS.wall;
  for (int i = 0; i <= nCols; i++) {
    const double a = 2 * M_PI * (from + (to - from) * (i / nCols));
    const double cx = centre.x + jsCos(a) * colR;
    const double cz = centre.z + jsSin(a) * colR;
    const double h = headAlong(jsCos(a), jsSin(a));
    boxAlong(out, cx, y0 + colH / 2, cz, 0.18, colH / 2, 0.18, h, CANOPY_FRAME, METAL());
    if (i < nCols) {
      const double a2 = 2 * M_PI * (from + (to - from) * ((i + 0.5) / nCols));
      const double wx = centre.x + jsCos(a2) * (radius + 0.2);
      const double wz = centre.z + jsSin(a2) * (radius + 0.2);
      const double mx = (cx + wx) / 2;
      const double mz = (cz + wz) / 2;
      const double dHead = jsAtan2(-(wz - cz), wx - cx);
      const double bLen = jsHypot({wx - cx, wz - cz});
      boxAlong(out, mx, y0 + colH - 0.6, mz, bLen / 2, 0.08, 0.08, dHead, CANOPY_FRAME, METAL());
    }
  }
  const double roofSegs = jsMax(8, nCols);
  for (int i = 0; i < roofSegs; i++) {
    const double a0 = 2 * M_PI * (from + (to - from) * (i / roofSegs));
    const double a1 = 2 * M_PI * (from + (to - from) * ((i + 1) / roofSegs));
    const double rOut = radius + 0.6;
    const double rIn = canopyR - 1.2;
    const double y = y0 + colH;
    const P2 p0{centre.x + jsCos(a0) * rOut, centre.z + jsSin(a0) * rOut};
    const P2 p1{centre.x + jsCos(a1) * rOut, centre.z + jsSin(a1) * rOut};
    const P2 p2{centre.x + jsCos(a1) * rIn, centre.z + jsSin(a1) * rIn};
    const P2 p3{centre.x + jsCos(a0) * rIn, centre.z + jsSin(a0) * rIn};
    out.quad({{{p0.x, y, p0.z}, {p1.x, y, p1.z}, {p2.x, y, p2.z}, {p3.x, y, p3.z}}}, {0, 1, 0}, UVQ, CANOPY_GLASS, GLASS());
  }
  sf_pier39_ts::RailOpts ro; ro.kind = "posts";
  sf_pier39_ts::railing(out, top, LEVELS.wall, ro);
}

// ms-edges.ts:224
inline void msFolsomMonumentalStair(MeshBuilder& out, const Fit&) {
  const Ring line = FOLSOM_LINE();
  const EdgeAt e = edgeAt(line, 0);
  StairOpts so; so.to = 0.62; so.run = 24; so.rail = "right"; so.railKind = "posts"; so.riser = 0.16;
  const StairResult s = stair(out, e.a, e.b, 0, LEVELS.garden, so);
  RampOpts ro; ro.from = 0.64; ro.to = 1; ro.gradient = 10; ro.kerb = 0.2; ro.rail = "both"; ro.railKind = "posts"; ro.colour = WHITE; ro.material = "concrete";
  const StairResult r = ramp(out, e.a, e.b, 0, LEVELS.garden, ro);
  const int nBays = 6;
  const double pierW = 1.4;
  const double pierH = LEVELS.garden + 3;
  for (int i = 0; i <= nBays; i++) {
    const double t = e.L * ((double)i / nBays);
    const P2 p{e.a.x + e.tx * t - e.nx * 0.6, e.a.z + e.tz * t - e.nz * 0.6};
    boxAlong(out, p.x, pierH / 2, p.z, pierW / 2, pierH / 2, 0.6, e.heading, PIER_WHITE, CONC());
  }
  for (int i = 0; i < nBays; i++) {
    const double t0 = e.L * ((double)i / nBays) + pierW;
    const double t1 = e.L * ((double)(i + 1) / nBays) - pierW;
    if (t1 <= t0) continue;
    const double bayLen = t1 - t0;
    const int tiers = 3;
    for (int k = 0; k < tiers; k++) {
      const double y = (k + 1) * (LEVELS.garden / tiers);
      const double setback = 1.2 + k * 1.1;
      const P2 p{e.a.x + e.tx * (t0 + bayLen / 2) - e.nx * setback, e.a.z + e.tz * (t0 + bayLen / 2) - e.nz * setback};
      const Ring tierRing = {
        {p.x - e.tx * bayLen / 2 + e.nx * 0.5, p.z - e.tz * bayLen / 2 + e.nz * 0.5},
        {p.x + e.tx * bayLen / 2 + e.nx * 0.5, p.z + e.tz * bayLen / 2 + e.nz * 0.5},
        {p.x + e.tx * bayLen / 2 - e.nx * 0.5, p.z + e.tz * bayLen / 2 - e.nz * 0.5},
        {p.x - e.tx * bayLen / 2 - e.nx * 0.5, p.z - e.tz * bayLen / 2 - e.nz * 0.5},
      };
      capPolygon(out, tierRing, y, {0.24, 0.3, 0.2}, CONC());
      { DeckReq d; d.ring = tierRing; d.y = y; out.decks.push_back(d); }  // ms-edges.ts:272
    }
  }
  sf_pier39_ts::RailOpts rp; rp.kind = "posts";
  sf_pier39_ts::railing(out, s.top, LEVELS.garden, rp);
  sf_pier39_ts::railing(out, r.top, LEVELS.garden, rp);
}

// ms-edges.ts:287
inline void veranda(MeshBuilder& out, const Fit&) {
  const EdgeAt e = edgeAt(VERANDA_LINE(), 0);
  const double y0 = LEVELS.wall;
  const double len = 34;
  const double depth = 16;
  const double h1 = 4.5;
  const double h2 = 3.5;
  const P2 base{e.a.x + e.tx * (e.L * 0.15) + e.nx * (-9), e.a.z + e.tz * (e.L * 0.15) + e.nz * (-9)};
  const double heading = e.heading;
  boxAlong(out, base.x, y0 + h1 / 2, base.z, len / 2, h1 / 2, depth / 2, heading, PINK, surfaceTag("stucco"));
  const P2 upperCentre{base.x + e.nx * 1.2, base.z + e.nz * 1.2};
  boxAlong(out, upperCentre.x, y0 + h1 + h2 / 2, upperCentre.z, len / 2 - 4, h2 / 2, depth / 2 - 1.2, heading, PINK_DK, surfaceTag("stucco"));
  box(out, upperCentre.x, y0 + h1 + h2 + 0.1, upperCentre.z, len / 2 - 4, 0.1, depth / 2 - 1.2, DARK_ROOF, CONC());
  const P2 plantCentre{base.x + e.tx * (len / 2 - 3), base.z + e.tz * (len / 2 - 3)};
  boxAlong(out, plantCentre.x, y0 + h1 + h2 + 1.2, plantCentre.z, 3, 1.2, depth / 2 - 2, heading, PINK, surfaceTag("stucco"));
  const P2 canopyCentre{base.x - e.tx * (len / 2 + 2), base.z - e.tz * (len / 2 + 2)};
  const double canR = 5;
  const int segs = 10;
  for (int i = 0; i < segs; i++) {
    const double a0 = M_PI * ((double)i / segs - 0.5);
    const double a1 = M_PI * ((double)(i + 1) / segs - 0.5);
    auto p = [&](double a, double r) -> P2 {
      return {canopyCentre.x + e.tx * jsSin(a) * r + e.nx * jsCos(a) * r, canopyCentre.z + e.tz * jsSin(a) * r + e.nz * jsCos(a) * r};
    };
    const P2 q0 = p(a0, canR), q1 = p(a1, canR);
    out.quad({{{q0.x, y0 + h1 - 0.2, q0.z}, {q1.x, y0 + h1 - 0.2, q1.z}, {q1.x, y0 + h1, q1.z}, {q0.x, y0 + h1, q0.z}}}, {e.nx, 0, e.nz}, UVQ, PALE_CANOPY, CONC());
    const P2 w0 = p(a0, canR - 0.3), w1 = p(a1, canR - 0.3);
    out.quad({{{w0.x, y0, w0.z}, {w1.x, y0, w1.z}, {w1.x, y0 + 0.9, w1.z}, {w0.x, y0 + 0.9, w0.z}}}, {e.nx, 0, e.nz}, UVQ, WHITE, CONC());
  }
}

// ms-edges.ts:338
inline void mosconeBallroom(MeshBuilder& out, const Fit& fit) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : towerRing(fit);
  capPolygon(out, ring, UNDERCROFT_H, {0.15, 0.16, 0.17}, CONC());
  const double bandTop = LEVELS.upper + 4;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt edge = edgeAt(ring, (int)i);
    boxAlong(out, edge.mid.x, (UNDERCROFT_H + bandTop) / 2, edge.mid.z, edge.L / 2, (bandTop - UNDERCROFT_H) / 2, 0.3, edge.heading, BLUEGREEN, GLASS());
    boxAlong(out, edge.mid.x + edge.nx * 0.05, bandTop + 0.6, edge.mid.z + edge.nz * 0.05, edge.L / 2, 0.6, 0.35, edge.heading, WHITE, CONC());
  }
  capPolygon(out, offsetRing(ring, -1), bandTop + 1.2, SOLAR, CONC());
}

}  // namespace ms_edges_ts

inline bool hasMsEdges(const std::string& k) { return k == "msThirdStreetEsplanade" || k == "msFolsomMonumentalStair" || k == "veranda" || k == "mosconeBallroom"; }
inline bool buildMsEdges(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace ms_edges_ts;
  if (k == "msThirdStreetEsplanade") msThirdStreetEsplanade(out, fit);
  else if (k == "msFolsomMonumentalStair") msFolsomMonumentalStair(out, fit);
  else if (k == "veranda") veranda(out, fit);
  else if (k == "mosconeBallroom") mosconeBallroom(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
