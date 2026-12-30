// landmarks/sf/civic/van-ness.ts — foxPlaza, nourse (nourseTheater), orpheum (orpheumTheatre): the three builders lmPC left in sf_van_ness.hpp.
// Line-by-line port by lmT26, `// van-ness.ts:N` tags; the shared helpers (edgeOf, slab, panel, clip, hipOn, ...) are geo::van_ness_ts, called
// qualified (V::) so nothing collides by argument-dependent lookup. sign() is the documented no-op of signage.hpp: the lettering draws no mesh.
#pragma once
#include <cmath>
#include <vector>

#include "sf_van_ness.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt26_ts {
namespace V = ::geo::van_ness_ts;
using V::Edge;

// van-ness.ts:420-425
inline const Rgb BUFF{0.84, 0.82, 0.76};
inline const Rgb BUFF_DARK{0.7, 0.68, 0.63};
inline const Rgb OFFICE{0.19, 0.24, 0.31};
inline const Rgb FLATS{0.3, 0.31, 0.32};
inline const Rgb TEAL{0.14, 0.62, 0.68};
inline const Rgb RAIL{0.1, 0.1, 0.11};
// van-ness.ts:796-798
inline const Rgb NOURSE{0.91, 0.89, 0.83};
inline const Rgb NOURSE_TRIM{0.84, 0.79, 0.67};
inline const Rgb NOURSE_ORN{0.83, 0.77, 0.64};
// van-ness.ts:951-955
inline const Rgb ORPH{0.87, 0.84, 0.76};
inline const Rgb ORPH_ORN{0.81, 0.76, 0.65};
inline const Rgb ORPH_GLASS{0.2, 0.25, 0.27};
inline const Rgb STAGE{0.79, 0.78, 0.74};
inline const Rgb ORANGE{0.86, 0.47, 0.2};
// van-ness.ts:574-578 (the roof colour of the Orpheum's hip)
inline const Rgb ROOF_TILE{0.64, 0.32, 0.22};

// van-ness.ts:432 foxPlaza
inline void foxPlaza(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const int RL = (int)ring.size();
  const double H = fit.height > 80 && fit.height < 140 ? fit.height : 107;
  const double tc = V::T.concrete;
  const Edge L0 = V::edgeOf(ring, V::longestIndex(ring));
  auto s = [&](const P2& p) { return p.x * L0.tx + p.z * L0.tz; };
  double smin = INFINITY;
  double smax = -INFINITY;
  for (const P2& p : ring) { smin = jsMin(smin, s(p)); smax = jsMax(smax, s(p)); }
  enum Kind { LONG, SLOT, BAY, WING };
  std::vector<Kind> kinds;
  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    if (V::angleBetween(e, L0) < 20) { kinds.push_back(e.L >= 6 ? LONG : SLOT); continue; }
    const double sm = s(P2{(e.a.x + e.b.x) / 2, (e.a.z + e.b.z) / 2});
    kinds.push_back(std::fabs(sm - smin) < 1.2 || std::fabs(sm - smax) < 1.2 ? BAY : WING);
  }
  // van-ness.ts:448 the end that is 95 Hayes
  int hayesBay = -1;
  for (int i = 0; i < RL; i++) { if (kinds[i] == BAY && (hayesBay < 0 || V::edgeOf(ring, i).L > V::edgeOf(ring, hayesBay).L)) hayesBay = i; }

  // van-ness.ts:452 the levels
  const double yLobby = 7.6;
  const double fo = 3.55;
  const double yTeal = yLobby + 12 * fo;
  const double yFlats = yTeal + 3.3;
  const double yCrown = H - 3;
  const double nFlats = jsMax(4, jsRound((yCrown - yFlats) / 2.95));
  const double ff = (yCrown - yFlats) / nFlats;
  std::vector<double> floors;
  for (int f = 0; f <= 12; f++) floors.push_back(yLobby + f * fo);
  for (int f = 0; f <= (int)nFlats; f++) floors.push_back(yFlats + f * ff);

  // van-ness.ts:464 the body
  const Ring body = offsetRing(ring, -0.7);
  V::extrude(out, body, yLobby, H, BUFF_DARK, tc, Rgb{0.56, 0.56, 0.55});
  capPolygon(out, body, yLobby, Rgb{0.86, 0.85, 0.8}, tc);
  V::extrude(out, offsetRing(ring, -1.8), 0, yLobby, Rgb{0.13, 0.15, 0.17}, V::T.glass);

  // van-ness.ts:470 the long faces' frame
  double ls0 = INFINITY;
  double ls1 = -INFINITY;
  for (int i = 0; i < RL; i++) {
    if (kinds[i] == LONG) {
      const Edge e = V::edgeOf(ring, i);
      ls0 = jsMin(jsMin(ls0, s(e.a)), s(e.b));
      ls1 = jsMax(jsMax(ls1, s(e.a)), s(e.b));
    }
  }
  const double nb = jsMax(4, jsRound((ls1 - ls0) / 6.9));
  const double pitch = (ls1 - ls0) / nb;

  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    const Kind kind = kinds[i];
    if (kind == LONG) {
      const double sa = s(e.a);
      const double sg = jsSign(s(e.b) - sa);
      const double dir = (sg == 0 || std::isnan(sg)) ? 1 : sg;
      auto uOf = [&](double sv) { return (sv - sa) * dir; };
      V::panel(out, e, 0, e.L, -0.4, yLobby, yTeal, OFFICE, V::T.glass);
      V::panel(out, e, 0, e.L, -0.4, yTeal, yFlats, TEAL, V::T.glass);
      V::panel(out, e, 0, e.L, -0.62, yFlats, yCrown, FLATS, V::T.glass);
      for (int b = 0; b < (int)nb; b++) {
        for (const double q : {0.25, 0.5, 0.75}) {
          const double u = uOf(ls0 + (b + q) * pitch);
          if (u < 0.1 || u > e.L - 0.1) continue;
          V::panel(out, e, u - 0.07, u + 0.07, -0.33, yLobby, yTeal, Rgb{0.62, 0.62, 0.6}, V::T.metal);
          V::panel(out, e, u - 0.05, u + 0.05, -0.56, yFlats, yCrown, Rgb{0.62, 0.62, 0.6}, V::T.metal);
        }
      }
      for (int k = 0; k <= (int)nb; k++) {
        const double u = uOf(ls0 + k * pitch);
        if (u < -0.01 || u > e.L + 0.01) continue;
        if (u > e.L - 0.01 && k < (int)nb) continue;
        V::slab(out, e, jsMax(0, u - 0.45), jsMin(e.L, u + 0.45), -0.7, 0.55, 0, yCrown, BUFF, tc);
      }
      for (const double y : floors) {
        const bool flats = y > yTeal + 0.5;
        V::slab(out, e, 0, e.L, -0.7, flats ? 0.32 : 0.14, y - (flats ? 0.2 : 0.3), y + (flats ? 0.16 : 0.3), BUFF, tc);
        if (flats && y < yCrown - 0.5) V::panel(out, e, 0, e.L, 0.28, y + 0.16, y + 1.0, Rgb{0.47, 0.47, 0.46}, V::T.metal);
        else if (!flats && y < yTeal - 0.5) V::panel(out, e, 0, e.L, -0.36, y + fo * 0.52, y + fo * 0.52 + 0.09, Rgb{0.62, 0.62, 0.6}, V::T.metal);
      }
      V::slab(out, e, 0, e.L, -0.7, 0.62, yCrown, H, BUFF, tc);
      V::quad(out, {V::P3(e, 0, -1.8, yLobby - 0.25), V::P3(e, e.L, -1.8, yLobby - 0.25), V::P3(e, e.L, -0.7, yLobby - 0.25), V::P3(e, 0, -0.7, yLobby - 0.25)},
              V3{0, -1, 0}, Rgb{0.8, 0.79, 0.75}, tc);
    } else if (kind == WING) {
      // van-ness.ts:513 the end wall beside the bay
      auto touch = [&](const P2& p) {
        for (int k = 0; k < RL; k++) {
          if (kinds[k] != SLOT) continue;
          const Edge ek = V::edgeOf(ring, k);
          for (const P2* q : {&ek.a, &ek.b}) if (jsHypot({q->x - p.x, q->z - p.z}) < 0.3) return true;
        }
        return false;
      };
      const double sw = jsMin(3.0, e.L * 0.42);
      double s0, s1;
      if (touch(e.b)) { s0 = e.L - sw; s1 = e.L; }
      else if (touch(e.a)) { s0 = 0; s1 = sw; }
      else { s0 = 0; s1 = 0; }
      double p0, p1;
      if (s0 > 0) { p0 = 0; p1 = s0; } else { p0 = s1; p1 = e.L; }
      V::slab(out, e, p0, p1, -0.7, 0.05, 0, H, BUFF, tc);
      for (const double q : {1.0 / 3, 2.0 / 3}) { const double u = p0 + (p1 - p0) * q; V::panel(out, e, u - 0.04, u + 0.04, 0.06, 0, H, BUFF_DARK, tc); }
      for (double y = yLobby; y < H - 1; y += fo * 3) V::panel(out, e, p0, p1, 0.06, y - 0.04, y + 0.04, BUFF_DARK, tc);
      if (s1 > s0) {
        V::panel(out, e, s0, s1, -0.6, yLobby, yCrown, Rgb{0.14, 0.15, 0.17}, V::T.glass);
        for (const double y : floors) {
          if (y > yCrown - 0.5) continue;
          V::slab(out, e, s0, s1, -0.7, 1.3, y - 0.12, y + 0.14, BUFF, tc);
          V::panel(out, e, s0 + 0.05, s1 - 0.05, 1.28, y + 0.14, y + 1.1, RAIL, V::T.metal);
        }
        V::slab(out, e, s0, s1, -0.7, 0.2, yCrown, H, BUFF, tc);
        V::slab(out, e, s0, s1, -0.7, 0.2, 0, yLobby - 0.3, BUFF, tc);
      }
    } else if (kind == SLOT) {
      V::panel(out, e, 0, e.L, -0.6, yLobby, yCrown, Rgb{0.14, 0.15, 0.17}, V::T.glass);
      for (const double y : floors) if (y < yCrown - 0.5) V::slab(out, e, 0, e.L, -0.7, 0.15, y - 0.12, y + 0.14, BUFF, tc);
      V::slab(out, e, 0, e.L, -0.7, 0.3, yCrown, H, BUFF, tc);
    } else {
      // van-ness.ts:538 the bay
      const bool hayes = i == hayesBay;
      const double yBase = hayes ? 14.4 : yLobby;
      V::panel(out, e, 0, e.L, -0.6, yBase, yCrown, OFFICE, V::T.glass);
      std::vector<double> ft;
      for (const double y : floors) if (y > yFlats && y < yCrown - 0.5) ft.push_back(y);
      const int fn = (int)ft.size();
      for (const int idx : {fn - 1, fn - 4}) {
        if (idx < 0) continue;
        const double y = ft[idx];
        V::panel(out, e, 0.2, e.L - 0.2, -0.55, y + 0.25, y + ff - 0.3, TEAL, V::T.glass);
      }
      const double fins[4][3] = {{0.5, 0.5, 0.75}, {e.L - 0.5, 0.5, 0.75}, {e.L / 3, 0.25, 0.5}, {(2 * e.L) / 3, 0.25, 0.5}};
      for (const auto& f : fins) V::slab(out, e, f[0] - f[1], f[0] + f[1], -0.7, f[2], yBase, yCrown, BUFF, tc);
      for (const double y : floors) if (y >= yBase - 0.1) V::slab(out, e, 0, e.L, -0.7, 0.68, y - 0.22, y + 0.2, BUFF, tc);
      V::slab(out, e, 0, e.L, -0.7, 0.8, yCrown, H, BUFF, tc);
      if (hayes) {
        V::slab(out, e, 0, e.L, -0.7, 0.1, 4.6, yBase, BUFF, tc);
        for (double y = 7.8; y < yBase; y += 3.3) V::panel(out, e, 0, e.L, 0.11, y - 0.05, y + 0.05, BUFF_DARK, tc);
        for (const double q : {0.25, 0.5, 0.75}) V::panel(out, e, e.L * q - 0.05, e.L * q + 0.05, 0.11, 4.6, yBase, BUFF_DARK, tc);
        for (const double u : {0.4, e.L - 0.4}) V::slab(out, e, u - 0.4, u + 0.4, -0.7, 0.1, 0, 4.6, BUFF, tc);
        V::panel(out, e, 0.8, e.L - 0.8, -0.9, 0, 4.6, Rgb{0.2, 0.15, 0.12}, V::T.glass);
        const double hw = jsMin(4.2, e.L / 2 - 0.3);
        V::slab(out, e, e.L / 2 - hw, e.L / 2 + hw, -0.7, 4.2, 4.0, 5.9, BUFF, tc);
        V::quad(out, {V::P3(e, e.L / 2 - hw + 0.3, 3.6, 3.98), V::P3(e, e.L / 2 - hw + 0.3, 0.1, 3.98), V::P3(e, e.L / 2 + hw - 0.3, 0.1, 3.98), V::P3(e, e.L / 2 + hw - 0.3, 3.6, 3.98)},
                V3{0, -1, 0}, Rgb{1, 0.93, 0.78}, EMIT);
        {  // van-ness.ts:560
          SignSpec ss; ss.type = "flat"; ss.text = "95"; ss.h = 0.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.2, 0.18, 0.16}; ss.lit = "none";
          sign(out, ss, signPoint(V::at(e, e.L / 2, 4.25).x, 4.95, V::at(e, e.L / 2, 4.25).z, e.heading));
        }
      } else {
        for (const double u : {0.5, e.L - 0.5}) V::slab(out, e, u - 0.5, u + 0.5, -0.7, 0.75, 0, yBase, BUFF, tc);
      }
    }
  }
  // van-ness.ts:567 the plant room on the roof
  const Ring plant = insetRing(body, 6);
  V::extrude(out, plant, H, H + 3.2, BUFF_DARK, tc, Rgb{0.5, 0.5, 0.49});
}

// van-ness.ts:805 nourse
inline void nourse(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const int RL = (int)ring.size();
  const double H = fit.height >= 18 && fit.height <= 26 ? fit.height : 20;
  const double ts = V::T.stucco;
  // van-ness.ts:811 the Hayes jog, looked for on the RAW outline
  const Ring raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring : ring;
  int hayes = -1;
  P2 franklinCorner{0, 0};
  for (int i = 0; i < (int)raw.size(); i++) {
    const Edge j = V::edgeOf(raw, i);
    if (j.L > 2.5) continue;
    const Edge p = V::edgeOf(raw, i - 1);
    const Edge n = V::edgeOf(raw, i + 1);
    if (V::angleBetween(p, n) > 15) continue;
    const bool pShort = p.L < n.L;
    const Edge& shortE = pShort ? p : n;
    const Edge& longE = pShort ? n : p;
    if (shortE.L < 3 || longE.L < 15) continue;
    franklinCorner = pShort ? shortE.a : shortE.b;
    const P2 mid = V::at(longE, longE.L / 2, 0);
    double best = INFINITY;
    for (int k = 0; k < RL; k++) {
      const Edge e = V::edgeOf(ring, k);
      if (V::angleBetween(e, longE) > 15) continue;
      const double d = std::fabs(V::outOf(e, mid));
      if (d < best) { best = d; hayes = k; }
    }
  }
  if (hayes < 0) {
    hayes = 0;
    for (int i = 0; i < RL; i++) if (V::edgeOf(ring, i).nz > V::edgeOf(ring, hayes).nz) hayes = i;
    const Edge e = V::edgeOf(ring, hayes);
    franklinCorner = V::edgeOf(ring, hayes - 1).L < V::edgeOf(ring, hayes + 1).L ? e.a : e.b;
  }
  const Edge eHay = V::edgeOf(ring, hayes);
  const double sc = V::along(eHay, franklinCorner);
  auto fromCorner = [&](double d) { return sc < eHay.L / 2 ? sc + d : sc - d; };

  const double yC1 = H * 0.7;
  const double yC2 = H * 0.9;
  V::extrude(out, ring, 0, H, NOURSE, ts, Rgb{0.6, 0.6, 0.58});
  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    if (e.L < 1.5) continue;
    V::slab(out, e, 0, e.L, 0, 0.18, 0, 0.9, NOURSE_TRIM, ts);
    V::slab(out, e, -0.05, e.L + 0.05, 0, 0.55, yC1, yC1 + 0.45, NOURSE_TRIM, ts);
    const double nbk = jsMax(1, jsRound(e.L / 1.7));
    for (int b = 0; b < (int)nbk; b++) V::slab(out, e, ((b + 0.5) * e.L) / nbk - 0.14, ((b + 0.5) * e.L) / nbk + 0.14, 0, 0.42, yC1 - 0.55, yC1, NOURSE_TRIM, ts);
    if (e.L >= 4) {
      const double n = jsMax(1, jsRound(e.L / 4.2));
      const double bay = e.L / n;
      for (int b = 0; b <= (int)n; b++) V::slab(out, e, jsMax(0, b * bay - 0.3), jsMin(e.L, b * bay + 0.3), 0, 0.22, yC1 + 0.45, yC2, NOURSE_ORN, V::T.terracotta);
      for (int b = 0; b < (int)n; b++) {
        const double u = (b + 0.5) * bay;
        const double hw = bay * 0.3;
        const double top = yC2 - 0.5 - hw;
        V::panel(out, e, u - hw, u + hw, 0.04, yC1 + 1.0, top, Rgb{0.78, 0.75, 0.68}, ts);
        V::archHead(out, e, u, hw, top, hw, 0.04, Rgb{0.78, 0.75, 0.68}, ts, 6);
        V::panel(out, e, u - hw - 0.12, u + hw + 0.12, 0.06, yC1 + 0.85, yC1 + 1.0, NOURSE_ORN, V::T.terracotta);
      }
    }
    V::panel(out, e, 0, e.L, 0.03, yC2, yC2 + 0.5, NOURSE_ORN, V::T.terracotta);
    V::slab(out, e, -0.1, e.L + 0.1, 0, 0.9, yC2 + 0.5, yC2 + 1.0, NOURSE_TRIM, ts);
    V::slab(out, e, 0, e.L, -0.1, 0.25, H - 0.2, H + 0.1, NOURSE_TRIM, ts);
  }
  // van-ness.ts:874 corner piers and their urns
  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    if (e.L < 6 || V::angleBetween(e, V::edgeOf(ring, i + 1)) < 60) continue;
    V::slab(out, e, e.L - 1.0, e.L, 0, 0.3, 0.9, yC1, NOURSE, ts);
    const P2 p = V::at(e, e.L - 0.6, -0.6);
    prism(out, p.x, p.z, H + 0.1, H + 1.2, 0.35, 6, NOURSE_TRIM, ts, 0.15);
  }

  // van-ness.ts:883 on Hayes, from Franklin
  const double ud = fromCorner(10);
  const double ua = fromCorner(16);
  const double up = fromCorner(jsMin(27, eHay.L + 7 - 6));
  if (ud > 1.5 && ud < eHay.L - 1.5) {
    V::panel(out, eHay, ud - 1.0, ud + 1.0, 0.05, 0, 3.2, Rgb{0.18, 0.15, 0.13}, V::T.metal);
    for (int k = 0; k < 8; k++) {
      const double a0 = M_PI * ((double)k / 8);
      const double a1 = M_PI * ((double)(k + 1) / 8);
      const double u0 = ud - 1.25 * jsCos(a0);
      const double u1 = ud - 1.25 * jsCos(a1);
      V::slab(out, eHay, jsMin(u0, u1), jsMax(u0, u1), 0, 1.3, 3.2, 3.3 + 0.9 * jsSin((a0 + a1) / 2), Rgb{0.66, 0.14, 0.14}, 0);
    }
  }
  if (ua > 3 && ua < eHay.L - 3) {
    for (const double q : {-1.6, 0.0, 1.6}) {
      V::panel(out, eHay, ua + q - 0.55, ua + q + 0.55, 0.05, 6.5, 9.6, Rgb{0.16, 0.17, 0.18}, V::T.glass);
      V::archHead(out, eHay, ua + q, 0.55, 9.6, 0.55, 0.05, Rgb{0.16, 0.17, 0.18}, V::T.glass, 6);
      V::slab(out, eHay, ua + q - 0.7, ua + q + 0.7, 0, 0.18, 6.3, 6.5, NOURSE_TRIM, ts);
    }
  }
  if (up > 4.5 && up < eHay.L - 4.5) {
    const Rgb TERRA{0.78, 0.68, 0.5};
    const double pw = 4.0;
    V::slab(out, eHay, up - pw, up + pw, 0, 0.35, 0, yC1, TERRA, V::T.terracotta);
    for (const double sgn : {-1.0, 1.0}) {
      const P2 p = V::at(eHay, up + sgn * (pw - 0.45), 0.6);
      prism(out, p.x, p.z, 0.5, yC1 - 0.6, 0.3, 8, Rgb{0.84, 0.76, 0.6}, V::T.terracotta);
      prism(out, p.x, p.z, yC1 - 0.6, yC1 + 0.3, 0.42, 4, Rgb{0.84, 0.76, 0.6}, V::T.terracotta, 0.2);
    }
    V::panel(out, eHay, up - 2.2, up + 2.2, 0.37, 0.2, 4.0, Rgb{0.2, 0.17, 0.14}, V::T.metal);
    V::archivolt(out, eHay, up, 2.2, 4.0, 1.0, 0.35, 0.55, 0.4, Rgb{0.86, 0.78, 0.62}, V::T.terracotta, 7);
    V::archHead(out, eHay, up, 2.2, 4.0, 1.0, 0.37, Rgb{0.62, 0.52, 0.36}, V::T.terracotta, 7);
    V::slab(out, eHay, up - pw - 0.3, up + pw + 0.3, 0, 0.75, 5.6, 6.3, Rgb{0.86, 0.79, 0.65}, V::T.terracotta);
    {  // van-ness.ts:918
      SignSpec ss; ss.type = "flat"; ss.text = "AUDITORIUM"; ss.h = 0.42; ss.face = "roman"; ss.colour = Rgb{0.4, 0.3, 0.2}; ss.tracking = 0.18; ss.lit = "none"; ss.w = pw * 1.7;
      sign(out, ss, signPoint(V::at(eHay, up, 0.77).x, 5.95, V::at(eHay, up, 0.77).z, eHay.heading));
    }
    for (const double q : {-1.3, 1.3}) {
      V::slab(out, eHay, up + q - 1.0, up + q + 1.0, 0.35, 0.5, 6.8, 10.6, Rgb{0.86, 0.79, 0.65}, V::T.terracotta);
      V::panel(out, eHay, up + q - 0.75, up + q + 0.75, 0.51, 7.0, 9.7, Rgb{0.16, 0.17, 0.18}, V::T.glass);
      V::archHead(out, eHay, up + q, 0.75, 9.7, 0.75, 0.51, Rgb{0.16, 0.17, 0.18}, V::T.glass, 6);
    }
    V::slab(out, eHay, up - 2.2, up + 2.2, 0, 0.6, yC1 + 0.45, yC1 + 1.8, TERRA, V::T.terracotta);
    V::gable(out, eHay, up, 2.2, yC1 + 1.8, 1.0, 0.5, TERRA, V::T.terracotta);
  }
  // van-ness.ts:929 a door on the Franklin front with its awning
  bool haveEf = false;
  Edge ef{};
  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    const bool touches = jsHypot({e.a.x - franklinCorner.x, e.a.z - franklinCorner.z}) < 2.5 || jsHypot({e.b.x - franklinCorner.x, e.b.z - franklinCorner.z}) < 2.5;
    if (touches && e.L > 12 && V::angleBetween(e, eHay) > 60) { ef = e; haveEf = true; }
  }
  if (haveEf) {
    const bool nearA = jsHypot({ef.a.x - franklinCorner.x, ef.a.z - franklinCorner.z}) < jsHypot({ef.b.x - franklinCorner.x, ef.b.z - franklinCorner.z});
    const double u = nearA ? 7 : ef.L - 7;
    V::panel(out, ef, u - 1.1, u + 1.1, 0.05, 0, 3.4, Rgb{0.17, 0.16, 0.15}, V::T.metal);
    V::slab(out, ef, u - 1.6, u + 1.6, 0, 0.25, 3.4, 4.0, NOURSE_TRIM, ts);
    V::archHead(out, ef, u, 1.4, 4.0, 1.2, 0.05, Rgb{0.82, 0.8, 0.74}, ts, 6);
    for (int k = 0; k < 4; k++) {
      const double uu = (nearA ? 11 : ef.L - 11) + (nearA ? 1 : -1) * k * 3;
      V::panel(out, ef, uu - 0.6, uu + 0.6, 0.05, 1.0, 2.6, Rgb{0.25, 0.2, 0.17}, 0);
    }
  }
}

// van-ness.ts:962 orpheum
inline void orpheum(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const int RL = (int)ring.size();
  const double H = fit.height > 30 && fit.height < 60 ? fit.height : 46;
  const double tt = V::T.terracotta;
  // van-ness.ts:967 the corner
  int ci = -1;
  for (int i = 0; i < RL; i++) {
    const Edge e = V::edgeOf(ring, i);
    if (e.L < 6 || e.L > 22) continue;
    if (V::edgeOf(ring, i - 1).L > 35 && V::edgeOf(ring, i + 1).L > 35) ci = i;
  }
  int iM, iH;
  if (ci >= 0) {
    const Edge ec = V::edgeOf(ring, ci);
    const int p = (ci - 1 + RL) % RL;
    const int n = (ci + 1) % RL;
    const double ap = V::angleBetween(ec, V::edgeOf(ring, p));
    const double an = V::angleBetween(ec, V::edgeOf(ring, n));
    iM = ap < an ? p : n;
    iH = ap < an ? n : p;
  } else {
    iM = V::longestIndex(ring);
    iH = iM;
  }
  const Edge eM = V::edgeOf(ring, iM);
  const bool haveC = ci >= 0;
  const Edge eC = haveC ? V::edgeOf(ring, ci) : Edge{};
  const Edge eHy = V::edgeOf(ring, iH);
  const double D = 14;
  const double Hf = jsMin(23.5, H);
  const double Ha = jsMin(H, 32);
  const double Hs = jsMin(H, 38);
  // van-ness.ts:993 the front range, the back
  const Ring front1 = V::clip(ring, eM, D, false);
  const bool two = haveC && iH != iM;
  const Ring front2 = two ? V::clip(V::clip(V::clip(ring, eM, D, true), eHy, D, false), eC, 30, false) : Ring{};
  const Ring back1 = V::clip(V::clip(ring, eM, D, true), eHy, iH != iM ? D : -1e3, true);
  const Ring back2 = two ? V::clip(V::clip(V::clip(ring, eM, D, true), eHy, D, false), eC, 30, true) : Ring{};
  const Ring auditorium = V::clip(back1, eM, 40, false);
  const Ring stage = V::clip(back1, eM, 40, true);
  auto isOrange = [&](const Edge& e) { return e.nx * eHy.nx + e.nz * eHy.nz < -0.5; };
  auto paint = [&](const Edge& e) -> Rgb { return isOrange(e) ? ORANGE : STAGE; };
  const std::pair<const Ring*, double> polys[3] = {{&auditorium, Ha}, {&back2, Ha}, {&stage, Hs}};
  for (const auto& ph : polys) {
    const Ring& poly = *ph.first;
    const double h = ph.second;
    if (poly.size() < 3) continue;
    V::extrude(out, poly, 0, h, V::EdgeColour([&](const Edge& e, int) { return paint(e); }), V::T.stucco, Rgb{0.55, 0.55, 0.53});
    for (int i = 0; i < (int)poly.size(); i++) {
      const Edge e = V::edgeOf(poly, i);
      if (e.L < 3 || V::distToRing(ring, V::at(e, e.L / 2, 0)) > 0.3) continue;
      const bool prevOrange = isOrange(V::edgeOf(poly, i - 1));
      if (!isOrange(e) && prevOrange && V::angleBetween(e, eHy) > 60) V::panel(out, e, 0, e.L / 2, 0.03, 0, h, ORANGE, V::T.stucco);
      V::slab(out, e, 0, e.L, -0.2, 0.15, h - 0.4, h, isOrange(e) ? Rgb{0.8, 0.44, 0.2} : Rgb{0.74, 0.73, 0.69}, V::T.stucco);
      V::slab(out, e, 0, e.L, 0, 0.12, 0, 1.0, Rgb{0.6, 0.59, 0.56}, V::T.stucco);
    }
  }

  // van-ness.ts:1016 the front range
  std::vector<Ring> fronts;
  if (front1.size() >= 3) fronts.push_back(front1);
  if (front2.size() >= 3) fronts.push_back(front2);
  for (const Ring& poly : fronts) {
    V::extrude(out, poly, 0, Hf, ORPH, tt);
    V::hipOn(out, poly, Hf, 1.8, 3.0, 0.7, ROOF_TILE, V::T.tile);
  }
  auto dress = [&](const Edge& e) {
    const double n = jsMax(1, jsRound(e.L / 6.6));
    const double bay = e.L / n;
    for (int b = 0; b <= (int)n; b++) {
      const double u = b * bay;
      V::slab(out, e, jsMax(0, u - 0.55), jsMin(e.L, u + 0.55), 0, 0.3, 0, Hf - 1.4, ORPH, tt);
      V::slab(out, e, jsMax(0, u - 0.62), jsMin(e.L, u + 0.62), 0, 0.42, 16.9, 17.9, ORPH_ORN, tt);
      V::slab(out, e, jsMax(0, u - 0.62), jsMin(e.L, u + 0.62), 0, 0.42, 6.9, 7.6, ORPH_ORN, tt);
    }
    V::slab(out, e, 0, e.L, 0, 0.36, 7.6, 8.0, ORPH, tt);
    V::slab(out, e, 0, e.L, 0, 0.36, 10.6, 10.9, ORPH, tt);
    V::panel(out, e, 0, e.L, 0.02, Hf - 2.2, Hf - 1.4, ORPH_ORN, tt);
    V::slab(out, e, 0, e.L, 0, 0.75, Hf - 1.4, Hf - 0.9, ORPH, tt);
    for (int b = 0; b < (int)n; b++) {
      const double uc = (b + 0.5) * bay;
      const double hw = bay / 2 - 0.75;
      const double spring = 4.7;
      const double rise = jsMin(hw, 1.9);
      V::panel(out, e, uc - hw, uc + hw, 0.02, 0.3, spring, ORPH_GLASS, V::T.glass);
      V::archHead(out, e, uc, hw, spring, rise, 0.02, ORPH_GLASS, V::T.glass, 8);
      V::archivolt(out, e, uc, hw, spring, rise, 0, 0.32, 0.4, ORPH_ORN, tt, 7);
      V::panel(out, e, uc - 0.04, uc + 0.04, 0.04, 0.3, spring + rise, Rgb{0.62, 0.6, 0.55}, V::T.metal);
      for (const double q : {-0.25, 0.25}) {
        const double u = uc + q * bay;
        V::panel(out, e, u - 0.75, u + 0.75, 0.02, 8.3, 9.6, ORPH_GLASS, V::T.glass);
        V::archHead(out, e, u, 0.75, 9.6, 0.6, 0.02, ORPH_GLASS, V::T.glass, 6);
      }
      V::panel(out, e, uc - hw, uc + hw, 0.02, 11.4, 16.6, ORPH_GLASS, V::T.glass);
      for (const double q : {-0.5, 0.0, 0.5}) V::panel(out, e, uc + q * hw - 0.07, uc + q * hw + 0.07, 0.04, 11.4, 16.6, Rgb{0.3, 0.3, 0.29}, V::T.metal);
      V::panel(out, e, uc - hw, uc + hw, 0.04, 13.85, 14.25, ORPH_ORN, tt);
      V::slab(out, e, uc - hw - 0.2, uc + hw + 0.2, 0, 0.25, 11.15, 11.4, ORPH, tt);
      for (const double q : {-0.3, 0.0, 0.3}) V::panel(out, e, uc + q * bay - 0.6, uc + q * bay + 0.6, 0.02, 18.4, 20.4, ORPH_GLASS, V::T.glass);
      V::slab(out, e, uc - 0.5, uc + 0.5, 0, 0.3, 10.0, 10.6, ORPH_ORN, tt);
    }
  };
  for (const Ring& poly : fronts) {
    for (int i = 0; i < (int)poly.size(); i++) {
      const Edge e = V::edgeOf(poly, i);
      if (e.L < 4 || V::distToRing(ring, V::at(e, e.L / 2, 0)) > 0.3) continue;
      dress(e);
    }
  }

  // van-ness.ts:1071 the ORPHEUM blade
  const bool atCorner = haveC ? (jsHypot({eM.a.x - eC.b.x, eM.a.z - eC.b.z}) < 0.5 || jsHypot({eM.a.x - eC.a.x, eM.a.z - eC.a.z}) < 0.5) : true;
  const double ub = atCorner ? jsMin(9, eM.L * 0.2) : eM.L - jsMin(9, eM.L * 0.2);
  const Rgb bronze{0.28, 0.33, 0.29};
  const Rgb gold{0.98, 0.84, 0.46};
  V::slab(out, eM, ub - 0.45, ub + 0.45, 0.3, 2.3, 8.2, Hf + 8.5, bronze, V::T.metal);
  for (const double sgn : {-1.0, 1.0}) {
    Edge f = eM;
    f.a = V::at(eM, ub + sgn * 0.47, 0);
    for (int k = 0; k <= 22; k++) {
      const double y = 8.6 + (k * (Hf + 7.6 - 8.6)) / 22;
      for (const double o : {0.45, 2.15}) {
        const P2 p = V::at(f, 0, o);
        V::quad(out, {V3{p.x - f.tx * 0, y - 0.09, p.z}, V3{p.x + f.nx * 0.18, y - 0.09, p.z + f.nz * 0.18}, V3{p.x + f.nx * 0.18, y + 0.09, p.z + f.nz * 0.18}, V3{p.x, y + 0.09, p.z}},
                V3{eM.tx * sgn, 0, eM.tz * sgn}, Rgb{1, 0.9, 0.62}, EMIT);
      }
    }
    const P2 pm = V::at(eM, ub + sgn * 0.48, 1.3);  // van-ness.ts:1087
    {  // van-ness.ts:1088
      SignSpec ss; ss.type = "flat"; ss.text = "ORPHEUM"; ss.h = 1.15; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = gold; ss.vertical = true; ss.lit = "self";
      sign(out, ss, signPoint(pm.x, (8.2 + Hf + 8.5) / 2, pm.z, jsAtan2(eM.tx * sgn, eM.tz * sgn)));
    }
  }
  const P2 crown = V::at(eM, ub, 1.3);
  prism(out, crown.x, crown.z, Hf + 8.5, Hf + 9.6, 1.2, 8, bronze, V::T.metal, 0.5);
  prism(out, crown.x, crown.z, Hf + 9.6, Hf + 11.2, 0.35, 6, gold, EMIT, 0.04);
  // van-ness.ts:1094 the marquee
  const double mw = 5.5;
  const double mu = atCorner ? jsMax(mw / 2 + 0.6, ub) : jsMin(eM.L - mw / 2 - 0.6, ub);
  V::slab(out, eM, mu - mw / 2, mu + mw / 2, 0, 3.2, 5.0, 6.7, Rgb{0.14, 0.18, 0.17}, V::T.metal);
  V::panel(out, eM, mu - mw / 2 + 0.2, mu + mw / 2 - 0.2, 3.22, 5.25, 6.45, Rgb{0.94, 0.9, 0.76}, EMIT);
  V::quad(out, {V::P3(eM, mu - mw / 2 + 0.2, 3.0, 4.98), V::P3(eM, mu - mw / 2 + 0.2, 0.2, 4.98), V::P3(eM, mu + mw / 2 - 0.2, 0.2, 4.98), V::P3(eM, mu + mw / 2 - 0.2, 3.0, 4.98)},
          V3{0, -1, 0}, Rgb{1, 0.92, 0.72}, EMIT);
  const P2 mp = V::at(eM, mu, 3.26);  // van-ness.ts:1101
  {  // van-ness.ts:1102
    SignSpec ss; ss.type = "flat"; ss.text = "ORPHEUM"; ss.h = 0.5; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.12, 0.12, 0.14}; ss.lit = "back"; ss.w = mw - 1;
    sign(out, ss, signPoint(mp.x, 6.05, mp.z, eM.heading));
  }
  {  // van-ness.ts:1104
    SignSpec ss; ss.type = "flat"; ss.text = "BROADWAY SF"; ss.h = 0.32; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.12, 0.12, 0.14}; ss.lit = "back"; ss.w = mw - 1;
    sign(out, ss, signPoint(mp.x, 5.5, mp.z, eM.heading));
  }
}

}  // namespace lmt26_ts
}  // namespace geo
