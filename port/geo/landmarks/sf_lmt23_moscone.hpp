// lmT23: sf/moscone-south.ts (mosconeHallHoward, yerbaBuenaIceRink). Line-by-line; `// moscone-south.ts:N`. Names in geo::lmt23_moscone_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "facade.hpp"
#include "sf_moscone_hall.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt23_moscone_ts {

constexpr double DECK_H = 4;                  // yerba-buena.ts:86
constexpr double UNDERCROFT_H = 2 * DECK_H;   // :79
constexpr double LOUVRE_H = 3;                // :119
constexpr double UNDERCROFT_D = 9;            // :122
inline const double CONC = surfaceTag("concrete");  // :60
inline const double METAL = surfaceTag("metal");
inline const Rgb UNDERCROFT{0.15, 0.16, 0.17}, SOFFIT{0.21, 0.22, 0.23}, PIER{0.34, 0.35, 0.36}, SPANDREL{0.24, 0.26, 0.27}, BLUEGREEN{0.32, 0.52, 0.53};  // :63
inline const Rgb MULLION{0.52, 0.55, 0.56}, WHITE{0.89, 0.89, 0.87}, WHITE_DK{0.74, 0.75, 0.74}, SCREEN{0.79, 0.81, 0.81}, SOLAR{0.11, 0.12, 0.17};
inline const Rgb SOLAR_FRAME{0.6, 0.61, 0.62}, SILVER{0.77, 0.79, 0.8}, SILVER_DK{0.6, 0.62, 0.63}, CREAM{0.88, 0.85, 0.74}, PRECAST{0.82, 0.81, 0.78};

// :133
inline double headAlong(double dx, double dz) { return jsAtan2(-dz, dx); }

// :140
inline Ring planRing(const Fit& fit) {
  const Ring raw = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : towerRing(fit);
  double twice = 0;
  for (size_t i = 0; i < raw.size(); i++) {
    const size_t j = (i + 1) % raw.size();
    twice += raw[i].x * raw[j].z - raw[j].x * raw[i].z;
  }
  if (twice >= 0) return raw;
  Ring r(raw.rbegin(), raw.rend());
  return r;
}

// :152 a flat rectangular sub-plan
inline Ring slab(const EdgeAt& e, double t0, double t1, double depth, double front = 0) {
  const auto p = [&](double t, double d) -> P2 { return {e.a.x + e.tx * t + e.nx * (front - d), e.a.z + e.tz * t + e.nz * (front - d)}; };
  return {p(t0, 0), p(t1, 0), p(t1, depth), p(t0, depth)};
}

// :218
inline double depthFrom(const Ring& ring, const EdgeAt& e) {
  double d = 0;
  for (const P2& p : ring) d = jsMax(d, -((p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz));
  return d > 4 ? d : e.L * 0.5;
}

// :228 the open undercroft
inline void undercroft(MeshBuilder& out, const EdgeAt& e, double t0, double t1, double D) {
  const Ring back = slab(e, t0, t1, D - UNDERCROFT_D, -UNDERCROFT_D);
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = UNDERCROFT; bf.material = "concrete";
  faceBand(out, back, 0, UNDERCROFT_H, bf);
  capPolygon(out, slab(e, t0, t1, UNDERCROFT_D + 0.4), UNDERCROFT_H - 0.9, SOFFIT, CONC, 4);
  const double n = jsMax(2, jsRound((t1 - t0) / 9));
  const double h = headAlong(e.tx, e.tz);
  for (int i = 0; i <= (int)n; i++) {
    const double t = t0 + ((t1 - t0) * i) / n;
    boxAlong(out, e.a.x + e.tx * t - e.nx * 1.1, (UNDERCROFT_H - 0.9) / 2, e.a.z + e.tz * t - e.nz * 1.1, 0.7, (UNDERCROFT_H - 0.9) / 2, 0.7, h, PIER, CONC);
  }
}

// :244
inline void bandOn(MeshBuilder& out, const EdgeAt& e, double t0, double t1, double y0, double y1, double proud, const Rgb& c, double tag) {
  const double t = (t0 + t1) / 2;
  boxAlong(out, e.a.x + e.tx * t + e.nx * (proud / 2), (y0 + y1) / 2, e.a.z + e.tz * t + e.nz * (proud / 2), (t1 - t0) / 2, (y1 - y0) / 2, proud / 2 + 0.25, headAlong(e.tx, e.tz), c, tag);
}

// :255
inline void fins(MeshBuilder& out, const EdgeAt& e, double t0, double t1, double y0, double y1) {
  const double h = headAlong(e.tx, e.tz);
  const double n = jsMax(4, jsRound((t1 - t0) / 1.6));
  for (int i = 0; i < (int)n; i++) {
    const double t = t0 + ((t1 - t0) * (i + 0.5)) / n;
    boxAlong(out, e.a.x + e.tx * t + e.nx * 0.55, (y0 + y1) / 2, e.a.z + e.tz * t + e.nz * 0.55, 0.14, (y1 - y0) / 2, 0.22, h, WHITE, CONC);
  }
}

// :270
inline void coping(MeshBuilder& out, const Ring& ring, double y) {
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt s = edgeAt(ring, i);
    if (s.L < 1.5) continue;
    boxAlong(out, s.mid.x, y - 0.3, s.mid.z, s.L / 2, 0.3, 0.55, headAlong(s.tx, s.tz), WHITE, CONC);
  }
}

// :282
inline void solar(MeshBuilder& out, const EdgeAt& e, double t0, double t1, double D, double y) {
  if (t1 - t0 < 8 || D < 16) return;
  const double h = headAlong(e.tx, e.tz);
  const int rows = (int)jsMax(1, std::floor((D - 10) / 6));
  const int cols = (int)jsMax(1, std::floor((t1 - t0) / 7));
  const double cw = (t1 - t0) / cols;
  for (int r = 0; r < rows; r++) {
    const double d = UNDERCROFT_D + 2 + r * 6 + 2.5;
    for (int c = 0; c < cols; c++) {
      const double t = t0 + cw * (c + 0.5);
      const double cx = e.a.x + e.tx * t - e.nx * d;
      const double cz = e.a.z + e.tz * t - e.nz * d;
      boxAlong(out, cx, y + 0.55, cz, cw / 2 - 0.5, 0.09, 2.1, h, SOLAR, METAL);
      boxAlong(out, cx, y + 0.25, cz, cw / 2 - 0.5, 0.25, 0.12, h, SOLAR_FRAME, METAL);
    }
  }
}

// :304
inline void chequer(MeshBuilder& out, const Ring& sub, int edge, double y0, double y1) {
  const EdgeAt e = edgeAt(sub, edge);
  const double h = headAlong(e.tx, e.tz);
  TowerFace sf; sf.kind = FaceKind::blank; sf.wall = SCREEN; sf.material = "metal";
  faceOn(out, sub, edge, y0, y1, sf, 0.5);
  const double cols = jsMax(4, jsRound(e.L / 2.6));
  const double rows = jsMax(3, jsRound((y1 - y0) / 2.6));
  const double cw = e.L / cols;
  const double rh = (y1 - y0) / rows;
  for (int r = 0; r < (int)rows; r++) {
    for (int c = 0; c < (int)cols; c++) {
      if ((r + c) % 2 == 1) continue;
      const double t = cw * (c + 0.5);
      boxAlong(out, e.a.x + e.tx * t + e.nx * 0.75, y0 + rh * (r + 0.5), e.a.z + e.tz * t + e.nz * 0.75, cw / 2 - 0.18, rh / 2 - 0.18, 0.12, h, WHITE, METAL);
    }
  }
}

// :167
inline void mosconeHallHoward(MeshBuilder& out, const Fit& fit) {
  const Ring ring = planRing(fit);
  const EdgeAt e = edgeAt(ring, longestEdge(ring));
  const double L = e.L;
  const double D = depthFrom(ring, e);
  if (moscone_hall::on()) {   // (port) one long hall, as built in 2019: u from 3rd Street to the deck's half of it (sf_yerba_buena.hpp mosconeSouthDeck)
    moscone_hall::Hall h; h.U = UNDERCROFT_H; h.T = 20; h.D = D; h.nearGlass = true; h.doors = {jsMin(12.5, L / 2), jsMin(52, L - 8)}; h.name = "MOSCONE SOUTH";
    moscone_hall::hall(out, blank_wall::along(e.a, e.b, e.nx, e.nz), h); solar(out, e, 3, L - 3, D, h.T - .2); return;
  }
  std::vector<double> ts;
  for (const P2& p : ring) {
    const double t = jsRound(((p.x - e.a.x) * e.tx + (p.z - e.a.z) * e.tz) * 10) / 10;
    if (!(t > L * 0.12 && t < L * 0.88)) continue;
    const double r = jsRound(t);
    if (std::find(ts.begin(), ts.end(), r) == ts.end()) ts.push_back(r);
  }
  std::sort(ts.begin(), ts.end());
  const std::vector<double> cuts = ts.size() >= 2 ? std::vector<double>{0, ts[0], ts[ts.size() - 1], L} : std::vector<double>{0, L / 3, (2 * L) / 3, L};
  const double H = fit.height > 12 ? fit.height : 20;
  const double tops[3] = {H + 2, H, H + 1};
  for (int k = 0; k < 3; k++) {
    const double t0 = cuts[k];
    const double t1 = cuts[k + 1];
    if (t1 - t0 < 4) continue;
    const double top = tops[k];
    const Ring sub = slab(e, t0, t1, D);
    const double bandTop = top - LOUVRE_H;
    undercroft(out, e, t0, t1, D);
    TowerFace glazing; glazing.kind = FaceKind::curtain; glazing.wall = MULLION; glazing.glass = BLUEGREEN; glazing.pitch = 1.5; glazing.floor = 4.2; glazing.material = "metal";
    TowerFace blank; blank.kind = FaceKind::blank; blank.wall = PRECAST; blank.material = "concrete";
    for (const int i : {1, 2, 3}) faceOn(out, sub, i, UNDERCROFT_H, bandTop, blank);
    faceOn(out, sub, 0, UNDERCROFT_H + 1.0, bandTop, glazing, -0.9);
    bandOn(out, e, t0, t1, UNDERCROFT_H, UNDERCROFT_H + 1.0, 0.45, SPANDREL, CONC);
    TowerFace wf; wf.kind = FaceKind::blank; wf.wall = WHITE; wf.material = "concrete";
    faceBand(out, offsetRing(sub, 0.35), bandTop, top, wf);
    fins(out, e, t0, t1, bandTop + 0.4, top - 0.8);
    coping(out, offsetRing(sub, 0.35), top);
    capPolygon(out, offsetRing(sub, -0.6), top - 1.4, WHITE_DK, CONC, 4);
    solar(out, e, t0 + 4, t1 - 4, D, top - 1.0);
    if (k == 2) chequer(out, sub, 1, UNDERCROFT_H, top - 0.5);
  }
}

// :407 a shallow pale roof over `ring` at `y`, with a fine standing-seam rib
inline void ribbedRoof(MeshBuilder& out, const Ring& ring, double y, double rise) {
  capPolygon(out, ring, y + rise, SILVER, METAL, 4);
  const EdgeAt e = edgeAt(ring, longestEdge(ring));
  double d = 0;
  for (const P2& p : ring) d = jsMax(d, -((p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz));
  if (d < 2) return;
  const double h = headAlong(-e.nx, -e.nz);
  const double n = jsMax(6, jsRound(e.L / 1.5));
  for (int i = 0; i < (int)n; i++) {
    const double t = (e.L * (i + 0.5)) / n;
    boxAlong(out, e.a.x + e.tx * t - e.nx * (d / 2), y + rise + 0.1, e.a.z + e.tz * t - e.nz * (d / 2), d / 2 - 0.8, 0.1, 0.11, h, SILVER_DK, METAL);
  }
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt s = edgeAt(ring, i);
    if (s.L < 1.5) continue;
    boxAlong(out, s.mid.x + s.nx * 0.15, y + rise - 0.4, s.mid.z + s.nz * 0.15, s.L / 2, 0.5, 0.3, headAlong(s.tx, s.tz), SILVER, METAL);
  }
}

// :430 the edge opposite the frontage
inline int opposite(const Ring& ring, const EdgeAt& e) {
  int best = -1;
  double L = 0;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt s = edgeAt(ring, i);
    if (s.L < L || s.tx * e.tx + s.tz * e.tz > -0.8) continue;
    L = s.L;
    best = i;
  }
  return best;
}

// :446 an END edge of the plan; `nearEnd` = which 'near'
inline int endEdge(const Ring& ring, const EdgeAt& e, bool nearEnd) {
  int best = -1;
  double score = nearEnd ? INFINITY : -INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt s = edgeAt(ring, i);
    if (s.L < e.L * 0.3) continue;
    if (std::fabs(s.tx * e.tx + s.tz * e.tz) > 0.6) continue;
    const double t = (s.mid.x - e.a.x) * e.tx + (s.mid.z - e.a.z) * e.tz;
    if (nearEnd ? t < score : t > score) { score = t; best = i; }
  }
  return best;
}

// :340
inline void yerbaBuenaIceRink(MeshBuilder& out, const Fit& fit) {
  const Ring ring = planRing(fit);
  const int f = longestEdge(ring);
  const EdgeAt e = edgeAt(ring, f);
  const double H = fit.height > 8 ? fit.height : 18;
  const double wallTop = H * 0.6;
  const double d = depthFrom(ring, e);
  const Ring upperRing = slab(e, 9, e.L - 9, jsMax(6, d - 18), -9);
  const double upperTop = H * 0.86;
  {
    Fit f2 = fit; f2.height = wallTop; f2.ring = ring;
    FacadeSpec s;
    Ground g; g.kind = "plain"; g.storeys = 1; g.material = "precast"; s.ground = g;
    Shaft sh; sh.storeys = 2; sh.windows = "horizontal"; sh.material = "precast"; s.shaft = sh;
    Bands bd; bd.aboveGround = ""; bd.belowTop = ""; bd.top = "cornice"; s.bands = bd;
    Crown cr; cr.kind = "flat"; s.crown = cr;
    Entrance en; en.at = "centre"; en.kind = "recessed"; en.steps = 0; s.entrance = en;
    s.material = "precast";
    facade(out, f2, s);
  }
  ribbedRoof(out, offsetRing(ring, -0.3), wallTop, 1.4);
  TowerFace pf; pf.kind = FaceKind::blank; pf.wall = PRECAST; pf.material = "concrete";
  faceBand(out, upperRing, wallTop, upperTop, pf);
  ribbedRoof(out, upperRing, upperTop, 1.1);
  const int west = endEdge(ring, e, true);
  if (west >= 0) {
    const EdgeAt w = edgeAt(ring, west);
    boxAlong(out, w.mid.x + w.nx * 0.45, (wallTop + 2.6) / 2, w.mid.z + w.nz * 0.45, w.L / 2, (wallTop + 2.6) / 2, 0.5, headAlong(w.tx, w.tz), CREAM, CONC);
  }
  for (const int i : {f, opposite(ring, e)}) {
    if (i < 0) continue;
    const EdgeAt s = edgeAt(ring, i);
    const double h = headAlong(s.tx, s.tz);
    const double n = jsMax(2, jsRound(s.L / 22));
    for (int k = 0; k < (int)n; k++) {
      const double t = (s.L * (k + 0.5)) / n;
      boxAlong(out, s.a.x + s.tx * t + s.nx * 2.0, 2.1, s.a.z + s.tz * t + s.nz * 2.0, s.L / n / 2 - 3.5, 2.1, 2.4, h, WHITE, CONC);
      box(out, s.a.x + s.tx * t + s.nx * 2.0, 4.3, s.a.z + s.tz * t + s.nz * 2.0, 0.6, 0.1, 0.6, WHITE_DK, CONC);
    }
  }
}

}  // namespace lmt23_moscone_ts
}  // namespace geo
