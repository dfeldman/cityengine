// lmT9: sf/civic/un-plaza.ts (unPlazaFederal, unPlazaFountain, civicCenterCafe). Line-by-line; `// un-plaza.ts:N` tags.
// out.water pushes (pool/jet/splash/sheet) go to MeshBuilder.water; the fountain lift moves the mesh positions and the water.
#pragma once
#include <set>
#include "sf_lmt9_common.hpp"

namespace geo {
namespace lmt9 {
namespace unp_ts {

using V3 = geo::V3;

// un-plaza.ts:38
struct Edge { P2 a, b; double tx, tz, nx, nz, L, heading; };
inline Edge edgeOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L, jsAtan2(tz, -tx)};
}
inline P2 at(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }  // :46
// :49
inline void quadOn(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  const P2 A = at(e, u0, o);
  const P2 B = at(e, u1, o);
  out.quad({{{A.x, y0, A.z}, {B.x, y0, B.z}, {B.x, y1, B.z}, {A.x, y1, A.z}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
}
// :55
inline void blockOn(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
  const P2 m = at(e, (u0 + u1) / 2, (o0 + o1) / 2);
  boxAlong(out, m.x, (y0 + y1) / 2, m.z, std::fabs(u1 - u0) / 2, (y1 - y0) / 2, std::fabs(o1 - o0) / 2, e.heading, c, tag);
}
// :60
inline void archOn(MeshBuilder& out, const Edge& e, double u, double y0, double w, double h, double o, const Rgb& c, double tag = 0) {
  const double spring = y0 + h - w / 2;
  quadOn(out, e, u - w / 2, u + w / 2, y0, spring, o, c, tag);
  const int n = 6;
  for (int i = 0; i < n; i++) {
    const double a0 = M_PI - ((double)i / n) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / n) * M_PI;
    auto p = [&](double a) -> V3 { const P2 q = at(e, u + jsCos(a) * w / 2, o); return {q.x, spring + jsSin(a) * w / 2, q.z}; };
    const P2 c0 = at(e, u, o);
    out.quad({{{c0.x, spring, c0.z}, p(a0), p(a1), {c0.x, spring, c0.z}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
  }
}

inline const Rgb GRANITE{0.8, 0.79, 0.76}, RUSTIC{0.75, 0.74, 0.71}, PLINTH{0.6, 0.6, 0.58}, LOGGIA{0.56, 0.56, 0.54}, JOINT{0.52, 0.52, 0.5};
inline const Rgb TRIM{0.86, 0.85, 0.82}, DARK{0.2, 0.22, 0.25}, DOOR{0.14, 0.15, 0.17}, LEAD{0.5, 0.53, 0.55}, BRONZE{0.42, 0.38, 0.28};
constexpr double BASE = 10.2, BELT = 10.8, COL_TOP = 19.6, FRIEZE_TOP = 22.4, CORNICE = 23.4, ATTIC = 27.0, BAL = 28.0, RIDGE = 31.2, BAY = 4.4;  // :85
inline double Tg() { return surfaceTag("granite"); }

// :96
struct Front { int front; std::vector<std::vector<int>> arcs; };
inline Front findFront(const Ring& ring) {
  const int n = (int)ring.size();
  auto len = [&](int i) { const P2 a = ring[(i + n) % n]; const P2 b = ring[(i + 1 + n) % n]; return jsHypot({b.x - a.x, b.z - a.z}); };
  int front = -1;
  double best = 0;
  for (int i = 0; i < n; i++) {
    if (len(i) > 25 && len(i - 1) < 6 && len(i + 1) < 6 && len(i) > best) { best = len(i); front = i; }
  }
  if (front < 0) {
    double lo = INFINITY;
    for (int i = 0; i < n; i++) { const Edge e = edgeOf(ring[i], ring[(i + 1) % n]); if (e.nz < lo) { lo = e.nz; front = i; } }
    return {front, {}};
  }
  std::vector<std::vector<int>> arcs;
  for (const int dir : {-1, 1}) {
    std::vector<int> verts{dir < 0 ? front : (front + 1) % n};
    int i = dir < 0 ? front - 1 : front + 1;
    for (int k = 0; k < 8 && len(i) < 6; k++) {
      verts.push_back(dir < 0 ? (i + n) % n : (i + 1 + n) % n);
      i += dir;
    }
    if (verts.size() >= 3) arcs.push_back(verts);
  }
  return {front, arcs};
}

// :302
inline void balustrade(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double o, bool piers) {
  const double tag = Tg();
  const double L = u1 - u0;
  if (L < 0.8) return;
  const double h = y1 - y0;
  blockOn(out, e, u0, u1, o - 0.25, o + 0.25, y0, y0 + h * 0.18, TRIM, tag);
  blockOn(out, e, u0, u1, o - 0.28, o + 0.28, y1 - h * 0.16, y1, TRIM, tag);
  quadOn(out, e, u0, u1, y0 + h * 0.18, y1 - h * 0.16, o - 0.1, JOINT, tag);
  const double nB = jsMax(1, jsRound(L / 0.62));
  for (int k = 0; k < nB; k++) {
    const double u = u0 + (((double)k + 0.5) / nB) * L;
    quadOn(out, e, u - 0.15, u + 0.15, y0 + h * 0.18, y1 - h * 0.16, o + 0.12, TRIM, tag);
  }
  if (piers) {
    const double nP = jsMax(1, jsRound(L / BAY));
    for (int k = 0; k <= nP; k++) {
      const double u = u0 + (k / nP) * L;
      blockOn(out, e, jsMax(u0, u - 0.3), jsMin(u1, u + 0.3), o - 0.3, o + 0.3, y0, y1 + 0.08, TRIM, tag);
    }
  }
}
// :325
inline void prismOnWall(MeshBuilder& out, const P2& p, const Edge& e, double y, double r, const Rgb& c) {
  const int n = 10;
  const double tag = Tg();
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    auto q = [&](double a) -> V3 { return {p.x + e.tx * jsCos(a) * r + e.nx * 0.12, y + jsSin(a) * r, p.z + e.tz * jsCos(a) * r + e.nz * 0.12}; };
    out.quad({{{p.x + e.nx * 0.12, y, p.z + e.nz * 0.12}, q(a1), q(a0), {p.x + e.nx * 0.12, y, p.z + e.nz * 0.12}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
  }
}

// :124
inline void unPlazaFederal(MeshBuilder& out, const Fit& fit) {
  const double T_granite = surfaceTag("granite"), T_metal = surfaceTag("metal"), T_glass = surfaceTag("glass");
  const Ring raw = towerRing(fit);
  Ring ring = lmt9::simplifyRing(raw, 0.35);
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i]; const P2 b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const int n = (int)ring.size();
  const Front fr = findFront(ring);
  const int front = fr.front;
  const auto& arcs = fr.arcs;
  const Edge F = edgeOf(ring[front], ring[(front + 1) % n]);
  std::set<int> arcEdge;
  for (const auto& arc : arcs) for (size_t k = 0; k + 1 < arc.size(); k++) {
    const int i = arc[k]; const int j = arc[k + 1];
    arcEdge.insert((j == (i + 1) % n) ? i : j);
  }

  const double END = jsMin(9.5, F.L * 0.12);
  const double DEEP = 2.8;
  const double COL_O = -0.7;
  const double nCols = jsMax(4, jsRound((F.L - 2 * END) / BAY) + 1);
  const double uc0 = END;
  const double uc1 = F.L - END;
  const double pitch = (uc1 - uc0) / (nCols - 1);

  faceBand(out, offsetRing(ring, 0.12), 0, 0.9, tface(FaceKind::blank, PLINTH, "granite"));
  faceBand(out, ring, 0.9, BASE, tface(FaceKind::blank, RUSTIC, "granite"));
  faceBand(out, offsetRing(ring, 0.22), BASE, BELT, tface(FaceKind::blank, TRIM, "granite"));
  capPolygon(out, offsetRing(ring, 0.22), BELT, TRIM, T_granite);
  Ring upper;
  for (int i = 0; i < n; i++) {
    upper.push_back(ring[i]);
    if (i == front) { upper.push_back(at(F, uc0, 0)); upper.push_back(at(F, uc0, -DEEP)); upper.push_back(at(F, uc1, -DEEP)); upper.push_back(at(F, uc1, 0)); }
  }
  faceBand(out, upper, BELT, COL_TOP, tface(FaceKind::blank, GRANITE, "granite"));
  quadOn(out, F, uc0, uc1, BELT, COL_TOP, -DEEP + 0.02, LOGGIA, T_granite);
  faceBand(out, ring, COL_TOP, FRIEZE_TOP, tface(FaceKind::blank, GRANITE, "granite"));
  blockOn(out, F, uc0, uc1, -DEEP - 0.05, -0.02, COL_TOP, FRIEZE_TOP - 0.05, LOGGIA, T_granite);
  faceBand(out, offsetRing(ring, 0.2), COL_TOP, COL_TOP + 0.7, tface(FaceKind::blank, TRIM, "granite"));
  faceBand(out, offsetRing(ring, 0.9), FRIEZE_TOP + 0.35, CORNICE, tface(FaceKind::blank, TRIM, "granite"));
  faceBand(out, offsetRing(ring, 0.45), FRIEZE_TOP, FRIEZE_TOP + 0.35, tface(FaceKind::blank, GRANITE, "granite"));
  capPolygon(out, offsetRing(ring, 0.9), CORNICE, GRANITE, T_granite);
  const Ring attic = offsetRing(ring, -1.1);
  faceBand(out, attic, CORNICE, ATTIC, tface(FaceKind::blank, GRANITE, "granite"));
  faceBand(out, offsetRing(ring, -0.8), ATTIC - 0.45, ATTIC, tface(FaceKind::blank, TRIM, "granite"));
  const Ring roofRing = offsetRing(ring, -1.6);
  capPolygon(out, attic, ATTIC, LEAD, T_metal);
  stripRoof(out, roofRing, ATTIC, RIDGE - ATTIC, LEAD, "metal");

  for (int i = 0; i < n; i++) {
    const Edge e = edgeOf(ring[i], ring[(i + 1) % n]);
    if (e.L < 2.5) continue;
    const bool isArc = arcEdge.count(i) > 0;
    for (double y = 1.5; y < BASE - 0.2; y += 0.62) quadOn(out, e, 0.05, e.L - 0.05, y, y + 0.08, 0.025, JOINT, T_granite);
    const Edge ae = edgeOf(attic[i], attic[(i + 1) % n]);
    balustrade(out, ae, 0, ae.L, ATTIC, BAL, 0, true);
    if (isArc) continue;
    const double nb = jsMax(1, jsRound(e.L / BAY));
    const double bw = e.L / nb;
    for (const double u : {0.7, e.L - 0.7}) blockOn(out, e, u - 0.7, u + 0.7, -0.1, 0.18, BELT, COL_TOP, GRANITE, T_granite);
    for (int k = 0; k < nb; k++) {
      const double u = (k + 0.5) * bw;
      const bool inLoggia = i == front && u > uc0 && u < uc1;
      const bool centre = i == front && std::fabs(u - F.L / 2) < bw * 1.6;
      if (!centre) {
        quadOn(out, e, u - 1.05, u + 1.05, 1.3, 4.9, 0.05, TRIM, T_granite);
        quadOn(out, e, u - 0.8, u + 0.8, 1.5, 4.7, 0.07, DARK, T_glass);
      }
      if (!centre) {
        quadOn(out, e, u - 0.95, u + 0.95, 6.3, 9.3, 0.05, TRIM, T_granite);
        quadOn(out, e, u - 0.75, u + 0.75, 6.5, 9.1, 0.07, DARK, T_glass);
      }
      const double o = inLoggia ? -DEEP + 0.03 : 0;
      quadOn(out, e, u - 0.95, u + 0.95, 11.3, 14.6, o + 0.04, TRIM, T_granite);
      quadOn(out, e, u - 0.75, u + 0.75, 11.5, 14.4, o + 0.06, DARK, T_glass);
      quadOn(out, e, u - 0.75, u + 0.75, 15.6, 18.6, o + 0.06, DARK, T_glass);
      if (!inLoggia) blockOn(out, e, u - 1.0, u + 1.0, 0, 0.35, 11.0, 11.5, TRIM, T_granite);
      quadOn(out, e, u - 0.6, u + 0.6, 20.6, 21.8, 0.06, DARK, T_glass);
      quadOn(out, ae, (u / e.L) * ae.L - 0.5, (u / e.L) * ae.L + 0.5, 24.4, 25.6, 0.04, DARK, T_glass);
    }
  }

  for (int k = 0; k < nCols; k++) {
    const double u = uc0 + k * pitch;
    const P2 p = at(F, u, COL_O);
    ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid; co.tag = T_granite; co.heading = F.heading;
    classicalColumn(out, p.x, p.z, BELT, COL_TOP, 0.58, GRANITE, co);
    blockOn(out, F, u - 0.65, u + 0.65, -DEEP, -DEEP + 0.25, BELT, COL_TOP, GRANITE, T_granite);
    if (k < nCols - 1) balustrade(out, F, u + 0.7, u + pitch - 0.7, BELT, BELT + 1.05, COL_O, false);
  }
  for (const double u : {uc0 - 0.9, uc1 + 0.9}) blockOn(out, F, u - 0.9, u + 0.9, -0.05, 0.15, BELT, COL_TOP, GRANITE, T_granite);

  for (const double s : {-1.0, 0.0, 1.0}) {
    const double u = F.L / 2 + s * 4.4;
    archOn(out, F, u, 0.6, 3.4, 6.2, 0.06, TRIM, T_granite);
    archOn(out, F, u, 0.6, 2.7, 5.6, 0.09, DOOR, T_glass);
    blockOn(out, F, u - 0.35, u + 0.35, 0, 0.2, 6.2, 7.1, TRIM, T_granite);
  }
  blockOn(out, F, F.L / 2 - 0.8, F.L / 2 + 0.8, 0, 0.25, 7.3, 9.3, TRIM, T_granite);
  for (const double s : {-1.0, 1.0}) {
    const P2 m = at(F, F.L / 2 + s * 4.4, 0.12);
    prismOnWall(out, m, F, 7.9, 0.75, BRONZE);
  }
  const double SW = 8.6;
  for (int k = 0; k < 4; k++) blockOn(out, F, F.L / 2 - SW, F.L / 2 + SW, 0, 2.6 - k * 0.6, k * 0.15, (k + 1) * 0.15, TRIM, T_granite);
  for (const double s : {-1.0, 1.0}) blockOn(out, F, F.L / 2 + s * (SW + 0.5) - 0.5, F.L / 2 + s * (SW + 0.5) + 0.5, 0, 2.8, 0, 1.0, GRANITE, T_granite);

  for (const auto& arc : arcs) {
    Ring pts;
    for (const int i : arc) pts.push_back(ring[i]);
    const P2 p0 = pts[0];
    const P2 pN = pts[pts.size() - 1];
    const Edge chord = edgeOf(p0, pN);
    const P2 mid = pts[(size_t)std::floor(pts.size() / 2.0)];
    std::vector<Edge> facets;
    for (size_t k = 0; k + 1 < pts.size(); k++) {
      const bool forward = arc[k + 1] == (arc[k] + 1) % n;
      facets.push_back(forward ? edgeOf(pts[k], pts[k + 1]) : edgeOf(pts[k + 1], pts[k]));
    }
    P2 nrm{-chord.nx, -chord.nz};
    double cx = 0, cz = 0;
    for (const P2& q : ring) { cx += q.x; cz += q.z; }
    cx /= n; cz /= n;
    if ((mid.x - cx) * nrm.x + (mid.z - cz) * nrm.z < 0) { nrm.x = -nrm.x; nrm.z = -nrm.z; }
    const Edge ce{{mid.x + nrm.z * 1.5, mid.z - nrm.x * 1.5}, mid, -nrm.z, nrm.x, nrm.x, nrm.z, 1.5, jsAtan2(nrm.x, nrm.z)};
    archOn(out, ce, 1.5, 0, 3.6, 6.4, 0.25, TRIM, T_granite);
    archOn(out, ce, 1.5, 0, 2.8, 5.8, 0.3, DOOR, T_glass);
    prismOnWall(out, at(ce, 1.5, 0.3), ce, 8.1, 0.95, TRIM);
    quadOn(out, ce, 0.6, 2.4, 11.4, 14.4, 0.25, DARK, T_glass);
    quadOn(out, ce, 0.6, 2.4, 15.6, 18.6, 0.25, DARK, T_glass);
    quadOn(out, ce, 0.9, 2.1, 20.6, 21.8, 0.25, DARK, T_glass);
    for (const Edge& f : facets) {
      if (f.L < 1.2) continue;
      quadOn(out, f, f.L / 2 - 0.55, f.L / 2 + 0.55, 6.5, 9.1, 0.07, DARK, T_glass);
    }
    for (const P2 v : {pts[1], pts[pts.size() - 2]}) {
      const P2 q{v.x + nrm.x * 0.75, v.z + nrm.z * 0.75};
      ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid; co.tag = T_granite; co.heading = ce.heading;
      classicalColumn(out, q.x, q.z, BELT, COL_TOP, 0.58, GRANITE, co);
    }
  }

  const P2 fp = at(F, F.L / 2, -6);
  strut(out, V3{fp.x, BAL, fp.z}, V3{fp.x, BAL + 9, fp.z}, 0.14, 0.14, Rgb{0.85, 0.85, 0.83}, T_metal, false);
  box(out, fp.x, BAL + 9.05, fp.z, 0.16, 0.08, 0.16, Rgb{0.8, 0.68, 0.3}, T_metal);
}

// :350
inline void unPlazaFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb PALE{0.8, 0.78, 0.73}, BUFF{0.76, 0.68, 0.56}, WET{0.66, 0.55, 0.42}, SPLIT{0.66, 0.63, 0.58}, FLOOR{0.26, 0.27, 0.25};
  const double st = surfaceTag("granite");
  const double sx = jsMax(0.6, fit.hx / 17);
  const double sz = jsMax(0.6, fit.hz / 12.5);
  const Ring ring = towerRing(fit);
  const size_t v0 = out.positions.size(), w0 = out.water.size();

  const double COPE = 0.5;
  faceBand(out, ring, 0, COPE, tface(FaceKind::blank, PALE, "granite"));
  const std::vector<Ring> steps = {offsetRing(ring, -1.0), offsetRing(ring, -1.5), offsetRing(ring, -2.0), offsetRing(ring, -2.4)};
  capPolygonWithHoles(out, std::vector<Ring>{ring, steps[0]}, COPE, PALE, st);
  double y = COPE;
  for (int k = 0; k < 3; k++) {
    { Ring rv = steps[k]; std::reverse(rv.begin(), rv.end()); faceBand(out, rv, y - 0.12, y, tface(FaceKind::blank, SPLIT, "granite")); }
    y -= 0.12;
    capPolygonWithHoles(out, std::vector<Ring>{steps[k], steps[k + 1]}, y, PALE, st);
  }
  { Ring rv = steps[3]; std::reverse(rv.begin(), rv.end()); faceBand(out, rv, y - 0.06, y, tface(FaceKind::blank, SPLIT, "granite")); }
  y -= 0.06;
  const double W = y;
  const double F = W - 0.06;
  capPolygon(out, steps[3], F, FLOOR, 0);
  out.water.push_back(water::poolF(steps[3], W, {0.22, 0.32, 0.32}));  // :381

  auto blk = [&](double u, double v, double hw, double hd, double y0, double y1, const Rgb& c, double tag) {
    const double b = y0 == 0 ? F : y0;
    box(out, u * sx, (b + y1) / 2, v * sz, hw * sx, (y1 - b) / 2, hd * sz, c, tag);
  };
  struct B { double u, v, hw, hd, y0, y1; const Rgb* c; };
  const B BLOCKS[] = {
    {-13.6, 8.6, 1.7, 0.6, 0, 4.6, &PALE}, {-11.0, 9.3, 1.3, 1.1, 0, 3.8, &PALE}, {-14.9, 4.6, 0.7, 1.9, 0, 4.1, &PALE},
    {-12.3, 5.4, 1.7, 1.3, 0, 2.5, &BUFF}, {-12.5, 5.6, 1.2, 0.9, 2.5, 3.2, &BUFF}, {-8.7, 6.9, 1.5, 1.2, 0, 2.1, &BUFF},
    {-8.3, 10.0, 1.8, 0.8, 0, 3.0, &PALE}, {-5.2, 9.9, 1.5, 0.9, 0, 3.4, &PALE}, {-14.0, -1.4, 1.3, 1.9, 0, 2.4, &PALE},
    {-6.0, 3.4, 2.0, 1.4, 0, 1.5, &WET}, {-5.6, 3.6, 1.5, 1.0, 1.5, 2.5, &BUFF}, {-3.0, 6.1, 1.4, 1.6, 0, 2.8, &BUFF},
    {-2.7, 6.3, 1.0, 1.0, 2.8, 3.4, &PALE}, {0.2, 2.9, 1.2, 1.2, 0, 1.2, &WET}, {0.6, 7.4, 2.2, 1.2, 0, 2.1, &BUFF},
    {-4.4, -0.2, 1.0, 1.0, 0, 0.8, &WET}, {-1.4, -1.6, 0.9, 1.3, 0, 1.0, &WET}, {2.9, 0.4, 1.0, 0.8, 0, 0.7, &WET},
    {7.0, 5.2, 1.1, 1.1, 0, 1.4, &WET}, {7.6, 4.6, 3.4, 2.2, 1.4, 2.5, &PALE}, {11.6, 7.6, 1.0, 1.3, 0, 1.0, &WET},
    {11.9, 7.0, 3.0, 2.6, 1.0, 1.9, &PALE}, {13.4, 2.0, 2.2, 1.6, 0, 1.2, &PALE}, {13.6, 2.2, 1.6, 1.1, 1.2, 1.6, &PALE},
    {5.2, 9.7, 2.6, 0.9, 0, 3.1, &PALE}, {9.8, 10.2, 1.6, 0.8, 0, 2.2, &BUFF},
    {-9.0, -2.2, 1.2, 0.9, 0, 0.9, &WET}, {-11.3, -6.0, 2.4, 1.4, 0, 1.3, &BUFF}, {5.6, -3.0, 1.3, 1.0, 0, 0.8, &WET},
    {9.6, -5.6, 2.8, 1.2, 0, 0.6, &PALE}, {1.5, -6.5, 1.6, 1.0, 0, 0.5, &WET},
    {2.6, 4.6, 1.3, 1.1, 0, 1.8, &BUFF}, {3.0, 4.9, 0.9, 0.7, 1.8, 2.4, &PALE}, {-8.6, 2.6, 1.0, 1.4, 0, 1.2, &WET},
    {8.6, 0.6, 1.4, 1.2, 0, 1.0, &WET}, {-0.8, 10.2, 1.4, 0.8, 0, 2.6, &PALE}, {15.0, 8.8, 1.3, 2.0, 0, 2.7, &PALE},
  };
  for (const B& b : BLOCKS) {
    blk(b.u, b.v, b.hw, b.hd, b.y0, b.y1, *b.c, st);
    if (b.y0 == 0 && b.c != &WET) blk(b.u, b.v, b.hw + 0.02, b.hd + 0.02, 0, jsMin(0.7, b.y1 * 0.4), WET, st);
    if (b.y0 > 0.5 && b.c == &PALE) blk(b.u, b.v, b.hw + 0.03, b.hd + 0.03, b.y0 + 0.05, b.y0 + 0.35, SPLIT, st);
  }
  strut(out, V3{-8.2 * sx, 1.7, -4.4 * sz}, V3{-2.6 * sx, W + 0.1, -5.0 * sz}, 1.7 * sz, 0.6, WET, st);
  {  // :424-446 the jets, arcs and sheets
    const double Gv = 9.81;
    const double jets[5][4] = {{0.2, 2.9, 1.2, 3.4}, {-4.4, -0.2, 0.8, 2.6}, {-1.4, -1.6, 1.0, 2.2}, {2.9, 0.4, 0.7, 3.0}, {5.6, -3.0, 0.8, 2.4}};
    for (const auto& j : jets) {
      const double u = j[0], v = j[1], top = j[2], h = j[3];
      out.water.push_back(water::jetF({u * sx, top + 0.01, v * sz}, {0, std::sqrt(2 * Gv * h), 0}, 0.08, 0.55, true, top + 0.01));
      out.water.push_back(water::splashF({u * sx, top + 0.02, v * sz}, 0.8));
    }
    const double arcsOf[4][5] = {{-5.6, 3.6, 2.5, 0.9, 2.6}, {7.6, 4.6, 2.5, -2.0, 3.5}, {-2.7, 6.3, 3.4, -1.0, 4.0}, {11.9, 7.0, 1.9, -2.6, 3.0}};
    for (const auto& a : arcsOf) {
      const double u = a[0], v = a[1], top = a[2], du = a[3], dv = a[4];
      const double h = 1.1, T = std::sqrt((2 * h) / Gv) + std::sqrt((2 * (h + top - W)) / Gv);
      out.water.push_back(water::jetF({u * sx, top, v * sz}, {(du * sx) / T, std::sqrt(2 * Gv * h), (dv * sz) / T}, 0.09, 0.3, true, W));
      out.water.push_back(water::splashF({(u + du) * sx, W + 0.01, (v + dv) * sz}, 0.7));
    }
    struct Sh { double u, v, hw, hd, top, to; };
    const Sh sheets[5] = {{-5.6, 3.6, 1.5, 1.0, 2.5, W}, {7.6, 4.6, 3.4, 2.2, 2.5, W}, {11.9, 7.0, 3.0, 2.6, 1.9, W}, {-12.5, 5.6, 1.2, 0.9, 3.2, 2.5}, {-12.3, 5.4, 1.7, 1.3, 2.5, W}};
    for (const Sh& s : sheets) {
      const double z = (s.v - s.hd) * sz - 0.02;
      out.water.push_back(water::sheetF({(s.u - s.hw * 0.75) * sx, s.top + 0.01, z}, {(s.u + s.hw * 0.75) * sx, s.top + 0.01, z}, 0.6, s.top - s.to));
      if (s.to == W) out.water.push_back(water::splashF({s.u * sx, W + 0.01, z - 0.4}, jsMin(1.6, s.hw * sx * 0.7)));
    }
  }

  if (!fit.groundAt) return;
  double lift = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];
    for (int k = 0; k < 4; k++) lift = jsMax(lift, fit.groundAt(p.x + ((q.x - p.x) * k) / 4, p.z + ((q.z - p.z) * k) / 4));
  }
  if (lift <= 0.02) return;
  for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += lift;
  for (size_t i = w0; i < out.water.size(); i++) {  // :460
    water::Feature& f = out.water[i];
    if (f.kind == water::Feature::Pool) f.y += lift;
    else if (f.kind == water::Feature::Sheet) { f.a[1] += lift; f.b[1] += lift; }
    else f.at[1] += lift;
  }
  faceBand(out, ring, -0.3, lift, tface(FaceKind::blank, PALE, "granite"));
}

// :479
inline void civicCenterCafe(MeshBuilder& out, const Fit& fit) {
  const Rgb STEEL{0.78, 0.79, 0.8}, GLASS{0.32, 0.4, 0.44}, FRAME{0.25, 0.26, 0.27}, WARM{0.86, 0.72, 0.5};
  const double metal = surfaceTag("metal");
  const Ring ring = towerRing(fit);
  const double H = 3.7;
  faceBand(out, ring, 0.15, H - 0.35, cface(FRAME, GLASS, 1.2, H - 0.5, "metal"));
  faceBand(out, ring, 0, 0.15, tface(FaceKind::blank, FRAME, "metal"));
  const Ring roof = offsetRing(ring, 0.6);
  faceBand(out, roof, H - 0.35, H, tface(FaceKind::blank, STEEL, "metal"));
  capPolygon(out, roof, H, Rgb{0.7, 0.71, 0.72}, metal);
  capPolygon(out, ring, H - 0.35, Rgb{0.9, 0.88, 0.84}, 0);
  const Ring inner = offsetRing(ring, -0.8);
  faceBand(out, inner, 0, 1.05, tface(FaceKind::blank, WARM, "planks"));
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring[i], ring[(i + 1) % ring.size()]);
    if (e.L < 2) continue;
    for (const double u : {0.25, e.L - 0.25}) blockOn(out, e, u - 0.12, u + 0.12, 0.05, 1.0, 0.05, H - 0.4, STEEL, metal);
  }
  size_t li = 0;
  for (size_t i = 1; i < ring.size(); i++) if (edgeOf(ring[i], ring[(i + 1) % ring.size()]).L > edgeOf(ring[li], ring[(li + 1) % ring.size()]).L) li = i;
  const Edge front = edgeOf(ring[li], ring[(li + 1) % ring.size()]);
  const double nT = jsMax(2, std::floor(front.L / 2.6));
  for (int k = 0; k < nT; k++) {
    const P2 p = at(front, (((double)k + 0.5) / nT) * front.L, 3.2);
    box(out, p.x, 0.37, p.z, 0.05, 0.37, 0.05, FRAME, metal);
    box(out, p.x, 0.75, p.z, 0.35, 0.02, 0.35, STEEL, metal);
  }
}

}  // namespace unp_ts

inline bool hasUnPlaza(const std::string& k) { return k == "unPlazaFederal" || k == "unPlazaFountain" || k == "civicCenterCafe"; }
inline bool buildUnPlaza(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "unPlazaFederal") { unp_ts::unPlazaFederal(out, fit); return true; }
  if (k == "unPlazaFountain") { unp_ts::unPlazaFountain(out, fit); return true; }
  if (k == "civicCenterCafe") { unp_ts::civicCenterCafe(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
