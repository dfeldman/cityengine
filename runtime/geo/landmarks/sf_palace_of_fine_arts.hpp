// sf/palace-of-fine-arts.ts — palaceOfFineArts_3301_lyon (line-by-line). `// palace-of-fine-arts.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "column.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {
namespace pfa {  // palace-of-fine-arts.ts module scope

const Rgb STONE = {0.80, 0.73, 0.60};       // :60
const Rgb STONE_LIT = {0.86, 0.79, 0.66};   // :61
const Rgb PINK = {0.74, 0.60, 0.52};        // :63
const Rgb SHADE = {0.44, 0.35, 0.29};       // :66
const Rgb DOME_C = {0.72, 0.73, 0.69};      // :68 (TS DOME)
const double FACETS = 16;                   // :73
const double GROUP = 4;                     // :75
const double BAYS = 8;                      // :77

// palace-of-fine-arts.ts:81 interface Plan
struct Plan {
  double cx, cz, core, outer, lobeR;
  std::vector<double> angles;
};

// :95 Kasa least-squares circle through the points
inline std::array<double, 2> fitCircle(const Ring& ring) {
  double S1 = 0, Sx = 0, Sz = 0, Sxx = 0, Szz = 0, Sxz = 0, Sb = 0, Sbx = 0, Sbz = 0;
  for (const P2& q : ring) {
    const double b = q.x * q.x + q.z * q.z;
    S1++;
    Sx += q.x;
    Sz += q.z;
    Sxx += q.x * q.x;
    Szz += q.z * q.z;
    Sxz += q.x * q.z;
    Sb += b;
    Sbx += b * q.x;
    Sbz += b * q.z;
  }
  std::array<std::array<double, 4>, 3> M = {{{2 * Sxx, 2 * Sxz, Sx, Sbx}, {2 * Sxz, 2 * Szz, Sz, Sbz}, {2 * Sx, 2 * Sz, S1, Sb}}};
  for (int i = 0; i < 3; i++) {
    int m = i;
    for (int k = i + 1; k < 3; k++)
      if (std::fabs(M[k][i]) > std::fabs(M[m][i])) m = k;
    std::swap(M[i], M[m]);
    if (std::fabs(M[i][i]) < 1e-9) return {0, 0};
    for (int k = i + 1; k < 3; k++) {
      const double f = M[k][i] / M[i][i];
      for (int j = i; j <= 3; j++) M[k][j] -= f * M[i][j];
    }
  }
  std::array<double, 3> x = {0, 0, 0};
  for (int i = 2; i >= 0; i--) {
    double s = M[i][3];
    for (int j = i + 1; j < 3; j++) s -= M[i][j] * x[j];
    x[i] = s / M[i][i];
  }
  return {x[0], x[1]};
}

struct LobeAng { double a, r; int n; };

// :131 lobeAngles
inline std::vector<LobeAng> lobeAngles(const Ring& ring, double cx, double cz, double core) {
  struct Far { double a, r; };
  std::vector<Far> far;
  for (const P2& q : ring) {
    const double r = jsHypot({q.x - cx, q.z - cz});
    if (r > core * 1.1) far.push_back({jsAtan2(q.z - cz, q.x - cx), r});
  }
  std::stable_sort(far.begin(), far.end(), [](const Far& u, const Far& v) { return u.a - v.a < 0; });
  if (far.size() < 8) return {};
  const double gap = 0.31;
  std::vector<LobeAng> groups;
  double sx = 0, sz = 0, sr = 0;
  int n = 0;
  double last = -std::numeric_limits<double>::infinity();
  // :141 flush
  auto flush = [&]() {
    if (n >= 3) groups.push_back({jsAtan2(sz, sx), sr / n, n});
    sx = 0;
    sz = 0;
    sr = 0;
    n = 0;
  };
  for (const Far& q : far) {
    if (n > 0 && q.a - last > gap) flush();
    sx += jsCos(q.a);
    sz += jsSin(q.a);
    sr += q.r;
    n++;
    last = q.a;
  }
  flush();
  // the first and last cluster are one lobe when they meet across +-pi
  if (groups.size() > 1) {
    LobeAng& first = groups[0];
    const LobeAng lastG = groups[groups.size() - 1];
    double d = std::fabs(first.a - lastG.a);
    if (d > M_PI) d = M_PI * 2 - d;
    if (d < gap) {
      first.a = jsAtan2(jsSin(first.a) * first.n + jsSin(lastG.a) * lastG.n, jsCos(first.a) * first.n + jsCos(lastG.a) * lastG.n);
      first.r = (first.r * first.n + lastG.r * lastG.n) / (first.n + lastG.n);
      groups.pop_back();
    }
  }
  return groups;
}

// :172 readPlan
inline Plan readPlan(const Ring& ring) {
  const std::array<double, 2> c = fitCircle(ring);
  const double cx = c[0], cz = c[1];
  std::vector<double> rs;
  for (const P2& q : ring) rs.push_back(jsHypot({q.x - cx, q.z - cz}));
  std::sort(rs.begin(), rs.end());
  const double core = rs[(size_t)std::floor(rs.size() * 0.5)];
  const double outer = rs[(size_t)std::floor(rs.size() * 0.97)];
  const std::vector<LobeAng> found = lobeAngles(ring, cx, cz, core);
  // the four-fold phase: the circular mean of 4 theta
  double px = 0, pz = 0;
  for (const LobeAng& g : found) {
    px += jsCos(g.a * 4);
    pz += jsSin(g.a * 4);
  }
  const double phase = found.size() > 0 ? jsAtan2(pz, px) / 4 : 0;
  // the half-gap: how far each lobe sits from its quadrant's axis, averaged
  double half = 0;
  if (found.size() > 0) {
    double s = 0;
    for (const LobeAng& g : found) {
      double d = g.a - phase;
      d -= jsRound(d / (M_PI / 2)) * (M_PI / 2);
      s += std::fabs(d);
    }
    half = s / found.size();
  }
  // a plain outline (no lobes at all) still gets a sane ring, just without the building's own rotation
  if (half < 0.08 || half > M_PI / 4 - 0.08) half = M_PI / 8;
  std::vector<double> angles;
  for (int k = 0; k < 4; k++)
    for (double s : {-1.0, 1.0}) angles.push_back(phase + (k * M_PI) / 2 + s * half);
  // :203 where the groups stand: the mean radius of the lobes
  double lobeSum = 0;
  for (const LobeAng& g : found) lobeSum = lobeSum + g.r;
  const double lobeR = found.size() > 0 ? lobeSum / found.size() : (core + outer) / 2;
  return {cx, cz, core, outer, lobeR, angles};
}

// :210 circleRing
inline Ring circleRing(const Plan& p, double r, int n, double a0 = 0) {
  Ring out;
  for (int i = 0; i < n; i++) {
    const double a = a0 + (i / (double)n) * M_PI * 2;
    out.push_back({p.cx + jsCos(a) * r, p.cz + jsSin(a) * r});
  }
  return out;
}

// :225 columnGroup
inline void columnGroup(MeshBuilder& part, double w, double h) {
  const double T_STONE = surfaceTag("ashlar");
  const double r = w * 0.17;
  const double plinth = h * 0.05;
  box(part, 0, plinth / 2, 0, w / 2, plinth / 2, w / 2, STONE, T_STONE);
  const double top = plinth + h * 0.78;
  // GROUP columns set out round the plinth's centre
  for (int i = 0; i < (int)GROUP; i++) {
    const double a = (i / GROUP) * M_PI * 2 + M_PI / GROUP;
    ColumnOpts co;
    co.order = ColumnOrder::corinthian;
    co.tier = ColumnTier::mid;
    co.tag = T_STONE;
    co.trim = STONE_LIT;
    classicalColumn(part, jsCos(a) * w * 0.28, jsSin(a) * w * 0.28, plinth, top, r, PINK, co);
  }
  // the entablature, and the sculpted attic box on it
  const double ent = h * 0.07;
  box(part, 0, top + ent / 2, 0, w * 0.44, ent / 2, w * 0.44, STONE, T_STONE);
  const double atticH = h - (top + ent);
  box(part, 0, top + ent + atticH / 2, 0, w * 0.38, atticH / 2, w * 0.38, STONE_LIT, T_STONE);
  // a shallow cap ledge
  box(part, 0, h + h * 0.012, 0, w * 0.42, h * 0.012, w * 0.42, STONE, T_STONE);
}

}  // namespace pfa

// palace-of-fine-arts.ts:248
inline void palaceOfFineArts_3301_lyon(MeshBuilder& out, const Fit& fit) {
  using namespace pfa;
  const double T_STONE = surfaceTag("ashlar");
  const Ring raw = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : towerRing(fit);
  const Plan p = readPlan(raw);
  const double H = fit.height > 12 ? fit.height : jsMax(fit.hx, fit.hz) * 1.5;

  // the plinth the whole thing stands on: the rotunda's own octagon, one step proud
  const double plinthH = H * 0.045;
  // :255-262 the rotunda's own octagon is smaller than the footprint's core radius
  const double rot = p.core * 0.70;
  prism(out, p.cx, p.cz, 0, plinthH, rot * 1.10, (int)BAYS, STONE, T_STONE);

  // :269 the arcade: eight round-headed openings on the octagon's faces
  const double arcH = H * 0.46;
  const Ring oct = circleRing(p, rot, (int)BAYS, p.angles[0]);
  for (int i = 0; i < (int)BAYS; i++) {
    const P2 a = oct[i];
    const P2 b = oct[(i + 1) % (int)BAYS];
    ArcadeOpts ao;
    ao.depth = rot * 0.16;
    ao.colour = STONE;
    ao.shade = SHADE;
    ao.piers = true;
    arcade(out, a, b, plinthH, arcH, 1, ao);
  }
  // :278 the coupled columns at every corner of the octagon
  for (int i = 0; i < (int)BAYS; i++) {
    const double a0 = p.angles[0] + (i / BAYS) * M_PI * 2;
    for (double s : {-1.0, 1.0}) {
      const double a = a0 + s * 0.11;
      ColumnOpts co;
      co.order = ColumnOrder::corinthian;
      co.tier = ColumnTier::mid;
      co.tag = T_STONE;
      co.trim = STONE_LIT;
      co.heading = jsAtan2(jsCos(a), jsSin(a));
      classicalColumn(out, p.cx + jsCos(a) * rot * 1.06, p.cz + jsSin(a) * rot * 1.06, plinthH, plinthH + arcH * 0.96, rot * 0.085, PINK, co);
    }
  }

  // :290 the entablature over the arcade, and the deep sculpted ATTIC above it
  double y = plinthH + arcH;
  const double entH = H * 0.055;
  prism(out, p.cx, p.cz, y, y + entH, rot * 1.16, (int)BAYS, STONE_LIT, T_STONE);
  y += entH;
  const double atticH = H * 0.20;
  prism(out, p.cx, p.cz, y, y + atticH, rot * 1.04, (int)BAYS, STONE, T_STONE);
  // the attic's own cornice
  prism(out, p.cx, p.cz, y + atticH, y + atticH + H * 0.03, rot * 1.10, (int)BAYS, STONE_LIT, T_STONE);
  y += atticH + H * 0.03;

  // :302 the drum and the SAUCER dome
  const double drumR = rot * 0.86;
  prism(out, p.cx, p.cz, y, y + H * 0.04, drumR, (int)FACETS, STONE_LIT, T_STONE);
  y += H * 0.04;
  // :311 a saucer: the rise comes from the radius; the drum is lengthened to make up the difference
  const double rise = drumR * 0.52;
  const double stilt = jsMax(0, H - rise - y);
  if (stilt > 0.01) prism(out, p.cx, p.cz, y, y + stilt, drumR, (int)FACETS, STONE_LIT, T_STONE);
  dome(out, p.cx, p.cz, y + stilt, drumR, rise, DOME_C, (int)FACETS);

  // :317 the eight free-standing column groups, at the angles the outline itself gave
  const double groupW = p.core * 0.26;
  const double groupH = H * 0.52;
  MeshBuilder part;
  columnGroup(part, groupW, groupH);
  for (double a : p.angles) {
    const double r = p.lobeR - groupW * 0.10;
    placed(out, part, jsAtan2(jsCos(a), jsSin(a)), p.cx + jsCos(a) * r, p.cz + jsSin(a) * r);
  }
}

}  // namespace geo
