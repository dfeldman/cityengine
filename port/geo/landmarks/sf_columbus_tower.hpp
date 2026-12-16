// sf/columbus-tower.ts — columbusTower_916_kearny (line-by-line). `// columbus-tower.ts:N` tags on every block.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {
namespace columbus {  // columbus-tower.ts module scope

// columbus-tower.ts:50-71
constexpr Rgb COPPER{0.56, 0.78, 0.68};
constexpr Rgb COPPER_DARK{0.36, 0.55, 0.48};
constexpr Rgb COPPER_LIT{0.70, 0.89, 0.78};
constexpr Rgb STUCCO{0.86, 0.84, 0.77};
constexpr Rgb GLASS{0.28, 0.35, 0.36};
constexpr Rgb GLASS_SHOP{0.12, 0.13, 0.14};
constexpr Rgb AWNING{0.52, 0.13, 0.12};
constexpr Rgb GILT{0.82, 0.66, 0.24};
constexpr Rgb ROOF{0.26, 0.27, 0.27};
const double T_COPPER = surfaceTag("copper");
const double T_STUCCO = surfaceTag("stucco");
const double T_GLASS = surfaceTag("glass");
constexpr V3 UP{0, 1, 0};
constexpr V3 DOWN{0, -1, 0};
constexpr int STOREYS = 8;
constexpr int DRUM_SEG = 24;

// columbus-tower.ts:75
struct Nose { double cx, cz, r, a0, a1; int from, to; };

// columbus-tower.ts:89 reading the prow out of the footprint (least-squares circle through the arc's vertices)
inline std::optional<Nose> fitNose(const std::vector<P2>& ring) {
  const int n = (int)ring.size();
  if (n < 8) return std::nullopt;
  auto len = [&](int i) -> double { return jsHypot({ring[(i + 1) % n].x - ring[i].x, ring[(i + 1) % n].z - ring[i].z}); };
  double longest = -INFINITY;
  for (int i = 0; i < n; i++) longest = std::max(longest, len(i));
  // (`short` is a C++ keyword, so the TS `short` closure is `shortEdge` here)
  auto shortEdge = [&](int i) -> bool { return len(i) < longest * 0.25; };
  auto turn = [&](int i) -> double {
    const P2 a = ring[(i - 1 + n) % n];
    const P2 b = ring[i];
    const P2 c = ring[(i + 1) % n];
    double d = jsAtan2(c.z - b.z, c.x - b.x) - jsAtan2(b.z - a.z, b.x - a.x);
    while (d > M_PI) d -= M_PI * 2;
    while (d < -M_PI) d += M_PI * 2;
    return d;
  };
  // the longest run, allowed to wrap once round the start
  std::vector<int> best;
  std::vector<int> cur;
  for (int k = 0; k < n * 2; k++) {
    const int i = k % n;
    const bool ok = shortEdge((i - 1 + n) % n) && shortEdge(i) && turn(i) > 0.05 && turn(i) < 0.9;
    if (ok && (int)cur.size() < n) {
      cur.push_back(i);
    } else {
      if (cur.size() > best.size()) best = cur;
      cur.clear();
    }
  }
  if (cur.size() > best.size()) best = cur;
  if (best.size() < 4) return std::nullopt;
  std::vector<P2> pts;
  for (int i : best) pts.push_back(ring[i]);
  // least squares circle through them (Kasa): solve for the centre, then average the radius
  double Sx = 0, Sz = 0, Sxx = 0, Szz = 0, Sxz = 0, Sxxx = 0, Szzz = 0, Sxzz = 0, Szxx = 0;
  for (const P2& q : pts) {
    Sx += q.x; Sz += q.z; Sxx += q.x * q.x; Szz += q.z * q.z; Sxz += q.x * q.z;
    Sxxx += std::pow(q.x, 3.0); Szzz += std::pow(q.z, 3.0); Sxzz += q.x * q.z * q.z; Szxx += q.z * q.x * q.x;
  }
  const double N = (double)pts.size();
  const double C = N * Sxx - Sx * Sx;
  const double D = N * Sxz - Sx * Sz;
  const double E = N * Sxxx + N * Sxzz - (Sxx + Szz) * Sx;
  const double G = N * Szz - Sz * Sz;
  const double Hh = N * Szzz + N * Szxx - (Sxx + Szz) * Sz;
  const double det = C * G - D * D;
  if (std::fabs(det) < 1e-9) return std::nullopt;
  const double cx = ((E * G - Hh * D) / det) / 2;
  const double cz = ((C * Hh - D * E) / det) / 2;
  double rsum = 0;
  for (const P2& q : pts) rsum += jsHypot({q.x - cx, q.z - cz});
  const double r = rsum / N;
  // the vertices must really be ON it, or this is a jog that happened to turn one way
  bool off = false;
  for (const P2& q : pts) {
    if (std::fabs(jsHypot({q.x - cx, q.z - cz}) - r) > r * 0.12) off = true;
  }
  if (!(r > 0.3) || off) return std::nullopt;
  // the angles the run spans, unwrapped in the ring's own (anticlockwise) direction
  double a0 = jsAtan2(pts[0].z - cz, pts[0].x - cx);
  double a = a0;
  for (size_t qi = 1; qi < pts.size(); qi++) {
    const P2& q = pts[qi];
    double t = jsAtan2(q.z - cz, q.x - cx);
    while (t < a) t += M_PI * 2;
    a = t;
  }
  const double a1 = a;
  if (a1 - a0 < M_PI * 0.5) return std::nullopt;
  // out to the tangent points on the two walls: half a facet each side, so the drum meets them cleanly
  const double pad = (a1 - a0) / (best.size() * 2.0);
  a0 -= pad;
  Nose nz;
  nz.cx = cx;
  nz.cz = cz;
  nz.r = r;
  nz.a0 = a0;
  nz.a1 = a1 + pad;
  nz.from = best.front();
  nz.to = best.back();
  return nz;
}

// columbus-tower.ts:186 (onNose sits between fitNose and noseRing in the TS)
inline P2 onNose(const Nose& nz, double ang, double rr) {
  return P2{nz.cx + jsCos(ang) * rr, nz.cz + jsSin(ang) * rr};
}

// columbus-tower.ts:159 the ring with the prow's arc spliced in for the edges it replaces
inline std::vector<P2> noseRing(const std::vector<P2>& ring, const Nose& nz, int seg) {
  const int n = (int)ring.size();
  std::vector<P2> out;
  for (int i = 0; i < n; i++) {
    const bool inArc = nz.from <= nz.to ? (i >= nz.from && i <= nz.to) : (i >= nz.from || i <= nz.to);
    if (inArc) continue;
    out.push_back(ring[i]);
    const int next = (i + 1) % n;
    const bool nextInArc = nz.from <= nz.to ? (next >= nz.from && next <= nz.to) : (next >= nz.from || next <= nz.to);
    if (!nextInArc) continue;
    for (int k = 0; k <= seg; k++) out.push_back(onNose(nz, nz.a0 + ((nz.a1 - nz.a0) * k) / seg, nz.r));
  }
  return out;
}

// columbus-tower.ts:175 anticlockwise
inline std::vector<P2> ccw(const std::vector<P2>& ring) {
  double a = 0;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i];
    const P2 q = ring[(i + 1) % n];
    a += p.x * q.z - q.x * p.z;
  }
  if (a >= 0) return ring;
  return std::vector<P2>(ring.rbegin(), ring.rend());
}

// columbus-tower.ts:187 the ring pushed d out along both walls at each corner
inline std::vector<P2> offsetRing(const std::vector<P2>& ring, double d) {
  const int n = (int)ring.size();
  std::vector<P2> res;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i];
    const P2 prev = ring[(i - 1 + n) % n];
    const P2 next = ring[(i + 1) % n];
    double e0 = jsHypot({p.x - prev.x, p.z - prev.z});
    if (!e0) e0 = 1;
    double e1 = jsHypot({next.x - p.x, next.z - p.z});
    if (!e1) e1 = 1;
    const P2 n0{(p.z - prev.z) / e0, -(p.x - prev.x) / e0};
    const P2 n1{(next.z - p.z) / e1, -(next.x - p.x) / e1};
    const double mx = n0.x + n1.x;
    const double mz = n0.z + n1.z;
    double m = jsHypot({mx, mz});
    if (!m) m = 1;
    // 1/cos(half the turn) keeps the offset parallel to both walls at a sharp corner
    const double k = std::min(3.0, 2 / m);
    res.push_back(P2{p.x + (mx / m) * d * k, p.z + (mz / m) * d * k});
  }
  return res;
}

// columbus-tower.ts:206 a projecting slab round the ring, between y0 and y1
inline void slab(MeshBuilder& out, const std::vector<P2>& ring, double y0, double y1, double proud, const Rgb& face, const Rgb& top, const Rgb& soffit,
                 const std::string& material = "copper") {
  const std::vector<P2> outer = columbus::offsetRing(ring, proud);
  TowerFace tf;
  tf.kind = FaceKind::blank;
  tf.wall = face;
  tf.material = material;
  faceBand(out, outer, y0, y1, tf);
  const double tag = material == "copper" ? T_COPPER : T_STUCCO;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    out.quad({V3{ring[i].x, y1, ring[i].z}, V3{ring[j].x, y1, ring[j].z}, V3{outer[j].x, y1, outer[j].z}, V3{outer[i].x, y1, outer[i].z}}, UP, UVQ, top, tag);
    out.quad({V3{outer[i].x, y0, outer[i].z}, V3{outer[j].x, y0, outer[j].z}, V3{ring[j].x, y0, ring[j].z}, V3{ring[i].x, y0, ring[i].z}}, DOWN, UVQ, soffit, tag);
  }
}

// columbus-tower.ts:219 a band of facets round the arc at radius rr
inline void arcBand(MeshBuilder& out, const Nose& nz, double a0, double a1, int seg, double y0, double y1, double rr, const Rgb& c, double tag) {
  for (int k = 0; k < seg; k++) {
    const double b0 = a0 + ((a1 - a0) * k) / seg;
    const double b1 = a0 + ((a1 - a0) * (k + 1)) / seg;
    const P2 p = onNose(nz, b0, rr);
    const P2 q = onNose(nz, b1, rr);
    const double am = (b0 + b1) / 2;
    out.quad({V3{p.x, y0, p.z}, V3{q.x, y0, q.z}, V3{q.x, y1, q.z}, V3{p.x, y1, p.z}}, V3{jsCos(am), 0, jsSin(am)}, UVQ, c, tag);
  }
}

// columbus-tower.ts:232 a copper hoop round the arc, proud of its radius r0
inline void arcRing(MeshBuilder& out, const Nose& nz, double a0, double a1, int seg, double y0, double y1, double r0, double proud, const Rgb& c) {
  arcBand(out, nz, a0, a1, seg, y0, y1, r0 + proud, c, T_COPPER);
  for (int k = 0; k < seg; k++) {
    const double b0 = a0 + ((a1 - a0) * k) / seg;
    const double b1 = a0 + ((a1 - a0) * (k + 1)) / seg;
    const P2 pi = onNose(nz, b0, r0);
    const P2 qi = onNose(nz, b1, r0);
    const P2 po = onNose(nz, b0, r0 + proud);
    const P2 qo = onNose(nz, b1, r0 + proud);
    out.quad({V3{pi.x, y1, pi.z}, V3{qi.x, y1, qi.z}, V3{qo.x, y1, qo.z}, V3{po.x, y1, po.z}}, UP, UVQ, COPPER_LIT, T_COPPER);
    out.quad({V3{po.x, y0, po.z}, V3{qo.x, y0, qo.z}, V3{qi.x, y0, qi.z}, V3{pi.x, y0, pi.z}}, DOWN, UVQ, COPPER_DARK, T_COPPER);
  }
}

}  // namespace columbus

// columbus-tower.ts:249 the building: a copper prow on the corner, a shopfront storey, bays on the streets, punched party walls
inline void columbusTower_916_kearny(MeshBuilder& out, const Fit& fit) {
  using namespace columbus;
  const std::vector<P2> raw = ccw((fit.ring && fit.ring->size() >= 3) ? *fit.ring : towerRing(fit));
  const std::optional<Nose> nose = fitNose(raw);
  // the arc's share of a full turn decides how many facets it gets, so the drum and the prow agree
  const int arcSeg = nose ? std::max(4, (int)jsRound((DRUM_SEG * (nose->a1 - nose->a0)) / (M_PI * 2))) : 0;
  const std::vector<P2> ring = nose ? noseRing(raw, *nose, arcSeg) : towerRing(fit);
  const double H = fit.height > 1 ? fit.height : std::max(fit.hx, fit.hz) * 3.3;
  const double fh = H / STOREYS;
  // the shopfront storey is the tall one, as it is in every commercial building of the period
  const double ground = fh * 1.15;
  const double R = nose ? nose->r : std::min(fit.hx, fit.hz);
  // columbus-tower.ts:265-275 which edge is what: the arc is the prow; the streets are the two runs it is tangent into
  auto onArc = [&](int i) -> bool {
    if (!nose) return false;
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    auto d = [&](P2 p) -> double { return std::fabs(jsHypot({p.x - nose->cx, p.z - nose->cz}) - nose->r); };
    return d(a) < nose->r * 0.1 && d(b) < nose->r * 0.1;
  };
  // columbus-tower.ts:276-282 the street walls are the two the prow runs tangent into
  const int n = (int)ring.size();
  std::vector<int> arcIdx;
  for (int i = 0; i < n; i++) if (onArc(i)) arcIdx.push_back(i);
  auto inArcIdx = [&](int v) -> bool { return std::find(arcIdx.begin(), arcIdx.end(), v) != arcIdx.end(); };
  int first = arcIdx.empty() ? 0 : arcIdx[0];
  for (int i : arcIdx) if (!inArcIdx((i - 1 + n) % n)) { first = i; break; }
  int last = arcIdx.empty() ? 0 : arcIdx.back();
  for (int i : arcIdx) if (!inArcIdx((i + 1) % n)) { last = i; break; }
  std::vector<int> streets;
  if (nose) {
    streets.push_back((first - 1 + n) % n);
    streets.push_back((last + 1) % n);
  }

  // columbus-tower.ts:284-289 the shopfront storey: a dark glazed front behind a copper frame, and the awning
  TowerFace shopFrame;
  shopFrame.kind = FaceKind::blank;
  shopFrame.wall = COPPER_DARK;
  shopFrame.material = "copper";
  faceBand(out, ring, 0, ground, shopFrame);
  const std::vector<P2> shop = columbus::offsetRing(ring, -R * 0.05);
  TowerFace shopGlass;
  shopGlass.kind = FaceKind::blank;
  shopGlass.wall = GLASS_SHOP;
  shopGlass.material = "glass";
  faceBand(out, shop, ground * 0.16, ground * 0.86, shopGlass);
  // the awning, right round the two streets and the prow
  slab(out, ring, ground * 0.80, ground * 0.93, R * 0.3, AWNING, AWNING, COPPER_DARK, "copper");

  // columbus-tower.ts:291-300 the storeys: bays on the streets, punched wall on the party walls
  TowerFace bayFace;
  bayFace.kind = FaceKind::bays;
  bayFace.wall = COPPER;
  bayFace.glass = GLASS;
  bayFace.floor = fh;
  bayFace.pitch = R * 1.25;
  bayFace.material = "copper";
  bayFace.bay = TowerFace::Bay{R * 0.3, true};
  TowerFace backFace;
  backFace.kind = FaceKind::punched;
  backFace.wall = STUCCO;
  backFace.glass = GLASS;
  backFace.floor = fh;
  backFace.pitch = R * 1.2;
  backFace.solid = 0.5;
  backFace.material = "stucco";
  backFace.head = "architrave";
  for (int i = 0; i < (int)ring.size(); i++) {
    if (onArc(i)) continue;
    const bool isStreet = std::find(streets.begin(), streets.end(), i) != streets.end();
    faceOn(out, ring, i, ground, H - fh * 0.24, isStreet ? bayFace : backFace);
  }

  // columbus-tower.ts:302-342 the prow: spandrels, curved glass, reveals, hoops and mullions, storey by storey
  if (nose) {
    const double a0 = nose->a0;
    const double a1 = nose->a1;
    for (int f = 0; f < STOREYS - 1; f++) {
      const double y0 = ground + f * fh;
      const double y1 = y0 + fh;
      arcBand(out, *nose, a0, a1, arcSeg, y0, y0 + fh * 0.16, R, COPPER, T_COPPER);
      arcBand(out, *nose, a0, a1, arcSeg, y0 + fh * 0.82, y1, R, COPPER, T_COPPER);
      arcBand(out, *nose, a0, a1, arcSeg, y0 + fh * 0.16, y0 + fh * 0.82, R * 0.94, GLASS, T_GLASS);
      // the reveal at the head and the sill of the window band, so the glass reads as set INTO the drum
      for (int k = 0; k < arcSeg; k++) {
        const double b0 = a0 + ((a1 - a0) * k) / arcSeg;
        const double b1 = a0 + ((a1 - a0) * (k + 1)) / arcSeg;
        const std::array<std::pair<double, V3>, 2> reveals = {{{y0 + fh * 0.16, DOWN}, {y0 + fh * 0.82, UP}}};
        for (const auto& rv : reveals) {
          const double y = rv.first;
          const V3 nrm = rv.second;
          const P2 pi = onNose(*nose, b0, R * 0.94);
          const P2 qi = onNose(*nose, b1, R * 0.94);
          const P2 po = onNose(*nose, b0, R);
          const P2 qo = onNose(*nose, b1, R);
          out.quad({V3{pi.x, y, pi.z}, V3{qi.x, y, qi.z}, V3{qo.x, y, qo.z}, V3{po.x, y, po.z}}, nrm, UVQ, COPPER_DARK, T_COPPER);
        }
      }
      // the hoop between this storey and the next: what makes the prow read as stacked rather than smooth
      arcRing(out, *nose, a0, a1, arcSeg, y1 - fh * 0.14, y1 + fh * 0.04, R, R * 0.1, COPPER);
      // a slim mullion on every other facet edge, standing just proud of the glass
      for (int k = 1; k < arcSeg; k += 2) {
        const double ang = a0 + ((a1 - a0) * k) / arcSeg;
        const P2 p = onNose(*nose, ang, R * 0.99);
        box(out, p.x, (y0 + y1) / 2, p.z, R * 0.05, fh * 0.42, R * 0.05, COPPER_LIT, T_COPPER);
      }
    }
  }

  // columbus-tower.ts:344-369 the cornice, the roof, the drum, the dome, the lantern and the spire
  slab(out, ring, H - fh * 0.24, H, R * 0.38, COPPER, COPPER_LIT, COPPER_DARK, "copper");
  capPolygon(out, ring, H, ROOF, 0);

  if (!nose) return;
  const P2 c{nose->cx, nose->cz};
  // the prow carries on above the roof as a drum, a storey of it, with its own small openings
  const double drumTop = H + fh * 1.05;
  const double drumR = R * 0.94;
  prism(out, c.x, c.z, H - fh * 0.1, drumTop, drumR, DRUM_SEG, COPPER, T_COPPER, drumR, false);
  for (int k = 0; k < DRUM_SEG; k += 3) {
    const double ang = ((double)k / DRUM_SEG) * M_PI * 2;
    const P2 p = onNose(*nose, ang, drumR * 1.01);
    box(out, p.x, H + fh * 0.55, p.z, drumR * 0.1, fh * 0.2, drumR * 0.1, GLASS, T_GLASS);
  }
  // the ring cornice the dome springs from, and the little finials standing round it
  auto ringOf = [&](double rr) -> std::vector<P2> {
    std::vector<P2> rs;
    for (int k = 0; k < DRUM_SEG; k++) rs.push_back(onNose(*nose, ((double)k / DRUM_SEG) * M_PI * 2, rr));
    return rs;
  };
  slab(out, ringOf(drumR), drumTop - fh * 0.18, drumTop, R * 0.16, COPPER, COPPER_LIT, COPPER_DARK, "copper");
  for (int k = 0; k < 8; k++) {
    const P2 p = onNose(*nose, ((k + 0.5) / 8) * M_PI * 2, drumR * 1.1);
    box(out, p.x, drumTop + R * 0.1, p.z, R * 0.05, R * 0.1, R * 0.05, COPPER_DARK, T_COPPER);
  }
  // the dome, then the lantern on it: a small drum, a small dome, the gilt ball and the spire
  dome(out, c.x, c.z, drumTop, drumR * 0.98, drumR * 0.82, COPPER, DRUM_SEG);
  const double domeTop = drumTop + drumR * 0.82;
  prism(out, c.x, c.z, domeTop, domeTop + R * 0.26, drumR * 0.34, 12, COPPER_DARK, T_COPPER, drumR * 0.34, false);
  dome(out, c.x, c.z, domeTop + R * 0.26, drumR * 0.36, drumR * 0.3, COPPER, 12);
  const double ballY = domeTop + R * 0.26 + drumR * 0.3;
  prism(out, c.x, c.z, ballY, ballY + R * 0.16, drumR * 0.16, 10, GILT, T_COPPER, drumR * 0.1, true);
  prism(out, c.x, c.z, ballY + R * 0.16, ballY + R * 0.16 + drumR * 0.22, drumR * 0.16, 10, GILT, T_COPPER, 0.01, false);
  // the spire: a needle, and the pennant of a finial at the very top
  const double spireY = ballY + R * 0.16 + drumR * 0.22;
  prism(out, c.x, c.z, spireY, spireY + R * 0.9, R * 0.035, 6, COPPER_DARK, T_COPPER, R * 0.01, false);
}

}  // namespace geo
