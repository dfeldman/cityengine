// landmarks/sf/civic/van-ness.ts — the Civic Center's Van Ness side: 101 Grove (civicBuilding35176281), Fox Plaza, the old
// High School of Commerce (sfusdAdministration), the Nourse Theater, the Orpheum. Line-by-line port by lmPC, `// van-ness.ts:N`
// tags; cut() runs on runtime/geo/polygon_clipping.hpp. sign() is the documented no-op of signage.hpp. File-local names: geo::van_ness_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../polygon_clipping.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "tower.hpp"

namespace geo {
namespace van_ness_ts {

// van-ness.ts:37 T
struct TagsT { double granite, ashlar, concrete, glass, metal, stucco, terracotta, tile; };
inline const TagsT T{surfaceTag("granite"), surfaceTag("ashlar"), surfaceTag("concrete"), surfaceTag("glass"),
                     surfaceTag("metal"), surfaceTag("stucco"), surfaceTag("terracotta"), surfaceTag("tile")};

// van-ness.ts:44 Edge
struct Edge { P2 a, b; double tx, tz, nx, nz, L, heading; };

// van-ness.ts:47 edgeOf
inline Edge edgeOf(const Ring& r, int i) {
  const int n = (int)r.size();
  const P2 a = r[((i % n) + n) % n];
  const P2 b = r[(((i + 1) % n) + n) % n];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L, jsAtan2(tz, -tx)};
}

// van-ness.ts:57-61
inline P2 at(const Edge& e, double u, double o) { return P2{e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }
inline V3 P3(const Edge& e, double u, double o, double y) { return V3{e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; }
inline double outOf(const Edge& e, const P2& p) { return (p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz; }
inline double along(const Edge& e, const P2& p) { return (p.x - e.a.x) * e.tx + (p.z - e.a.z) * e.tz; }

// van-ness.ts:63 quad
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) {
  out.quad(p, n, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, tag);
}

// van-ness.ts:67 panel
inline void panel(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = 0) {
  van_ness_ts::quad(out, {P3(e, u0, o, y0), P3(e, u1, o, y0), P3(e, u1, o, y1), P3(e, u0, o, y1)}, V3{e.nx, 0, e.nz}, c, tag);
}

// van-ness.ts:75 slab
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
  auto P = [&](double u, double o, double y) { return P3(e, u, o, y); };
  van_ness_ts::quad(out, {P(u0, o1, y0), P(u1, o1, y0), P(u1, o1, y1), P(u0, o1, y1)}, V3{e.nx, 0, e.nz}, c, tag);
  if (o0 > 0) van_ness_ts::quad(out, {P(u1, o0, y0), P(u0, o0, y0), P(u0, o0, y1), P(u1, o0, y1)}, V3{-e.nx, 0, -e.nz}, c, tag);
  van_ness_ts::quad(out, {P(u0, o0, y0), P(u0, o1, y0), P(u0, o1, y1), P(u0, o0, y1)}, V3{-e.tx, 0, -e.tz}, c, tag);
  van_ness_ts::quad(out, {P(u1, o1, y0), P(u1, o0, y0), P(u1, o0, y1), P(u1, o1, y1)}, V3{e.tx, 0, e.tz}, c, tag);
  van_ness_ts::quad(out, {P(u0, o0, y1), P(u0, o1, y1), P(u1, o1, y1), P(u1, o0, y1)}, V3{0, 1, 0}, c, tag);
  van_ness_ts::quad(out, {P(u0, o1, y0), P(u0, o0, y0), P(u1, o0, y0), P(u1, o1, y0)}, V3{0, -1, 0}, c, tag);
}

// van-ness.ts:86 archHead
inline void archHead(MeshBuilder& out, const Edge& e, double uc, double hw, double y, double rise, double o, const Rgb& c, double tag = 0, int seg = 8) {
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg);
    const double a1 = M_PI * ((double)(k + 1) / seg);
    const double u0 = uc - hw * jsCos(a0);
    const double u1 = uc - hw * jsCos(a1);
    van_ness_ts::quad(out, {P3(e, u0, o, y), P3(e, u1, o, y), P3(e, u1, o, y + rise * jsSin(a1)), P3(e, u0, o, y + rise * jsSin(a0))}, V3{e.nx, 0, e.nz}, c, tag);
  }
}

// van-ness.ts:97 archivolt
inline void archivolt(MeshBuilder& out, const Edge& e, double uc, double hw, double y, double rise, double o0, double o1, double w,
                      const Rgb& c, double tag = 0, int seg = 7) {
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg);
    const double a1 = M_PI * ((double)(k + 1) / seg);
    auto p = [&](double a, double r) { return std::array<double, 2>{uc - (hw + r) * jsCos(a), y + (rise + r) * jsSin(a)}; };
    const auto A = p(a0, 0), B = p(a1, 0), C = p(a1, w), D = p(a0, w);
    van_ness_ts::quad(out, {P3(e, A[0], o1, A[1]), P3(e, B[0], o1, B[1]), P3(e, C[0], o1, C[1]), P3(e, D[0], o1, D[1])}, V3{e.nx, 0, e.nz}, c, tag);
    // van-ness.ts:109 the outer face of the ring
    const double am = (a0 + a1) / 2;
    const V3 on{e.nx * 0.2 - e.tx * jsCos(am) * 0.8, jsSin(am) * 0.8, e.nz * 0.2 - e.tz * jsCos(am) * 0.8};
    van_ness_ts::quad(out, {P3(e, D[0], o1, D[1]), P3(e, C[0], o1, C[1]), P3(e, C[0], o0, C[1]), P3(e, D[0], o0, D[1])}, on, c, tag);
  }
}

// van-ness.ts:116 gable
inline void gable(MeshBuilder& out, const Edge& e, double uc, double hw, double y, double rise, double o, const Rgb& c, double tag = 0) {
  const V3 up{e.nx * 0.45, 0.89, e.nz * 0.45};
  van_ness_ts::quad(out, {P3(e, uc - hw, o, y), P3(e, uc + hw, o, y), P3(e, uc, o, y + rise), P3(e, uc, o, y + rise)}, V3{e.nx, 0, e.nz}, c, tag);
  van_ness_ts::quad(out, {P3(e, uc - hw, o, y), P3(e, uc - hw, 0, y), P3(e, uc, 0, y + rise), P3(e, uc, o, y + rise)}, up, c, tag);
  van_ness_ts::quad(out, {P3(e, uc, o, y + rise), P3(e, uc, 0, y + rise), P3(e, uc + hw, 0, y), P3(e, uc + hw, o, y)}, up, c, tag);
}

// van-ness.ts:124 segmental
inline void segmental(MeshBuilder& out, const Edge& e, double uc, double hw, double y, double rise, double o, const Rgb& c, double tag = 0) {
  van_ness_ts::archHead(out, e, uc, hw, y, rise, o, c, tag, 5);
  const V3 up{e.nx * 0.45, 0.89, e.nz * 0.45};
  for (int k = 0; k < 5; k++) {
    const double a0 = M_PI * ((double)k / 5);
    const double a1 = M_PI * ((double)(k + 1) / 5);
    const double u0 = uc - hw * jsCos(a0);
    const double u1 = uc - hw * jsCos(a1);
    const double y0 = y + rise * jsSin(a0);
    const double y1 = y + rise * jsSin(a1);
    van_ness_ts::quad(out, {P3(e, u0, o, y0), P3(e, u0, 0, y0), P3(e, u1, 0, y1), P3(e, u1, o, y1)}, up, c, tag);
  }
}

// van-ness.ts:139 extrude (c a colour or a function of the edge)
using EdgeColour = std::function<Rgb(const Edge&, int)>;
inline void extrude(MeshBuilder& out, const Ring& ring, double y0, double y1, const EdgeColour& c, double tag = 0, std::optional<Rgb> roof = std::nullopt) {
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 0.05) continue;
    van_ness_ts::panel(out, e, 0, e.L, 0, y0, y1, c(e, i), tag);
  }
  if (roof) capPolygon(out, ring, y1, *roof, tag);
}
inline void extrude(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag = 0, std::optional<Rgb> roof = std::nullopt) {
  van_ness_ts::extrude(out, ring, y0, y1, EdgeColour([c](const Edge&, int) { return c; }), tag, roof);
}

// van-ness.ts:149 clip
inline Ring clip(const Ring& ring, const Edge& e, double d, bool far) {
  auto f = [&](const P2& p) { return (far ? 1.0 : -1.0) * (outOf(e, p) + d); };
  Ring res;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& p = ring[i];
    const P2& q = ring[(i + 1) % ring.size()];
    const double fp = f(p);
    const double fq = f(q);
    if (fp <= 0) res.push_back(p);
    if ((fp < 0 && fq > 0) || (fp > 0 && fq < 0)) {
      const double t = fp / (fp - fq);
      res.push_back(P2{p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t});
    }
  }
  Ring kept;
  for (size_t i = 0; i < res.size(); i++) {
    const P2& n = res[(i + 1) % res.size()];
    if (jsHypot({res[i].x - n.x, res[i].z - n.z}) > 0.05) kept.push_back(res[i]);
  }
  return kept;
}

// van-ness.ts:171 cut: the pieces of a ring on one side of a line, as separate anticlockwise polygons (polygon-clipping)
inline std::vector<Ring> cut(const Ring& ring, const Edge& e, double d, bool far) {
  const double B = 2000;
  const double o0 = -d;
  const double o1 = far ? -B : B;
  const std::array<P2, 4> q{at(e, -B, o0), at(e, B, o0), at(e, B, o1), at(e, -B, o1)};
  pc::Ring half;
  for (const P2& p : q) half.push_back({p.x, p.z});
  pc::Ring subj;
  for (const P2& p : ring) subj.push_back({p.x, p.z});
  const pc::MultiPolygon res = pc::intersection(pc::MultiPolygon{pc::Polygon{subj}}, {pc::MultiPolygon{pc::Polygon{half}}});
  std::vector<Ring> outR;
  for (const pc::Polygon& poly : res) {
    Ring r;
    for (const auto& xz : poly[0]) r.push_back(P2{xz[0], xz[1]});
    if (r.size() > 1 && jsHypot({r[0].x - r[r.size() - 1].x, r[0].z - r[r.size() - 1].z}) < 1e-6) r.pop_back();
    double a = 0;
    for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a += r[i].x * r[j].z - r[j].x * r[i].z; }
    if (!(a >= 0)) std::reverse(r.begin(), r.end());
    if (r.size() >= 3) outR.push_back(r);
  }
  return outR;
}

// van-ness.ts:187 areaOf
inline double areaOf(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a += r[i].x * r[j].z - r[j].x * r[i].z; }
  return std::fabs(a) / 2;
}

// van-ness.ts:194 distToRing
inline double distToRing(const Ring& ring, const P2& p) {
  double best = INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    const double u = jsMax(0, jsMin(e.L, along(e, p)));
    const P2 q = at(e, u, 0);
    best = jsMin(best, jsHypot({p.x - q.x, p.z - q.z}));
  }
  return best;
}

// van-ness.ts:205 inside
inline bool inside(const Ring& ring, const P2& p) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i];
    const P2& b = ring[j];
    if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}

// van-ness.ts:215 longestIndex
inline int longestIndex(const Ring& r) {
  int best = 0;
  for (int i = 1; i < (int)r.size(); i++) if (edgeOf(r, i).L > edgeOf(r, best).L) best = i;
  return best;
}

// van-ness.ts:222 angleBetween
inline double angleBetween(const Edge& p, const Edge& q) {
  return (jsAcos(jsMin(1, std::fabs(p.tx * q.tx + p.tz * q.tz))) * 180) / M_PI;
}

// van-ness.ts:225 hipOn
inline void hipOn(MeshBuilder& out, const Ring& ring, double y, double h, double inset, double eaves, const Rgb& c, double tag) {
  const Ring base = offsetRing(ring, eaves);
  const Ring top = insetRing(ring, inset);
  for (size_t i = 0; i < base.size(); i++) {
    const size_t j = (i + 1) % base.size();
    const Edge e = edgeOf(base, (int)i);
    const double n = jsOr1(jsHypot({h, inset + eaves}));
    van_ness_ts::quad(out, {V3{base[i].x, y, base[i].z}, V3{base[j].x, y, base[j].z}, V3{top[j].x, y + h, top[j].z}, V3{top[i].x, y + h, top[i].z}},
                      V3{(e.nx * h) / n, (inset + eaves) / n, (e.nz * h) / n}, c, tag);
    // van-ness.ts:234 the eaves' soffit
    van_ness_ts::quad(out, {V3{ring[j].x, y, ring[j].z}, V3{base[j].x, y, base[j].z}, V3{base[i].x, y, base[i].z}, V3{ring[i].x, y, ring[i].z}}, V3{0, -1, 0}, c, tag);
  }
  capPolygon(out, top, y + h, c, tag);
}

// ============================================================== 101 GROVE, van-ness.ts:242
inline const Rgb GRANITE{0.75, 0.74, 0.71};
inline const Rgb RUSTIC{0.69, 0.68, 0.65};
inline const Rgb TRIM{0.8, 0.79, 0.76};
inline const Rgb SHADOW{0.46, 0.46, 0.45};
inline const Rgb DEEP{0.3, 0.3, 0.31};
inline const Rgb WINDOW{0.17, 0.19, 0.21};
inline const Rgb IRON{0.12, 0.12, 0.13};

// van-ness.ts:255 grove101
inline void grove101(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const int RL = (int)ring.size();
  const double H = fit.height >= 20 && fit.height <= 30 ? jsMax(fit.height, 22) : 23;
  const double k = H / 23;
  const double yRust = 9 * k;
  const double yBelt = 9.7 * k;
  const double yFrieze = 20.1 * k;
  const double yCor0 = 20.9 * k;
  const double yCor1 = 21.6 * k;
  const double tg = T.granite;

  // van-ness.ts:266 the canted corner
  int corner = -1;
  for (int i = 0; i < RL; i++) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 4 || e.L > 13) continue;
    const Edge p = edgeOf(ring, i - 1);
    const Edge n = edgeOf(ring, i + 1);
    const double ap = angleBetween(e, p);
    const double an = angleBetween(e, n);
    if (p.L > 18 && n.L > 18 && ap > 25 && ap < 65 && an > 25 && an < 65) corner = i;
  }
  std::vector<int> fronts;
  if (corner >= 0) { for (int i : {corner - 1, corner + 1}) fronts.push_back((i + RL) % RL); }
  else fronts.push_back(longestIndex(ring));
  // van-ness.ts:279 Grove: the longer of the two street fronts
  int grove = fronts[0];
  for (int i : fronts) grove = edgeOf(ring, i).L > edgeOf(ring, grove).L ? i : grove;

  van_ness_ts::extrude(out, ring, 0, H, GRANITE, tg, Rgb{0.52, 0.52, 0.51});

  for (int i = 0; i < RL; i++) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 2.5) continue;
    const bool front = std::find(fronts.begin(), fronts.end(), i) != fronts.end() || i == corner;
    // van-ness.ts:287 the rusticated storeys, the plinth, the belt course
    van_ness_ts::slab(out, e, 0, e.L, 0, 0.12, 0, yRust, RUSTIC, tg);
    for (double y = 1.3 * k; y < yRust - 0.2; y += 0.64 * k) van_ness_ts::panel(out, e, 0, e.L, 0.125, y - 0.04, y + 0.04, SHADOW, tg);
    van_ness_ts::slab(out, e, 0, e.L, 0, 0.24, 0, 0.9 * k, Rgb{0.62, 0.61, 0.59}, tg);
    van_ness_ts::slab(out, e, 0, e.L, 0, 0.32, yRust, yBelt, TRIM, tg);
    // van-ness.ts:292 architrave, cornice, modillions, coping
    van_ness_ts::slab(out, e, 0, e.L, 0, 0.16, yFrieze, yFrieze + 0.3 * k, TRIM, tg);
    van_ness_ts::slab(out, e, 0, e.L, 0, 1.0, yCor0, yCor1, TRIM, tg);
    if (front) { EntablatureOpts eo; eo.colour = TRIM; eo.tag = tg; eo.frieze = "modillion"; entablature(out, e.a, e.b, yCor0 - 0.62 * k, 0.7 * k, 0.42, 0, eo); }
    van_ness_ts::slab(out, e, 0, e.L, -0.3, 0.14, H - 0.2, H + 0.08, TRIM, tg);
    if (i == corner) continue;
    if (e.L < 5) continue;

    const double n = jsMax(1, jsRound(e.L / 3.9));
    const double bay = e.L / n;
    const double door = i == grove ? jsRound(n * 0.72 - 0.5) : -1;
    for (int b = 0; b < n; b++) {
      const double u = (b + 0.5) * bay;
      if (b == door) {
        // van-ness.ts:307 the side door on Grove, up its short railed flight
        const double st = 1.05 * k;
        van_ness_ts::slab(out, e, u - 1.25, u + 1.25, 0, 0.2, st, st + 3.9 * k, TRIM, tg);
        van_ness_ts::panel(out, e, u - 0.95, u + 0.95, 0.21, st, st + 3.5 * k, DEEP, tg);
        van_ness_ts::slab(out, e, u - 1.5, u + 1.5, 0, 0.4, st + 3.9 * k, st + 4.3 * k, TRIM, tg);
        StairOpts so; so.from = (u - 1.3) / e.L; so.to = (u + 1.3) / e.L; so.anchor = "top"; so.rail = "both"; so.colour = RUSTIC; so.material = "granite";
        stair(out, e.a, e.b, 0, st, so);
      } else {
        van_ness_ts::panel(out, e, u - 0.68, u + 0.68, 0.14, 1.5 * k, 4.1 * k, WINDOW, T.glass);
      }
      van_ness_ts::panel(out, e, u - 0.68, u + 0.68, 0.14, 5.4 * k, 8.0 * k, WINDOW, T.glass);
      const std::vector<double> yks = b == door ? std::vector<double>{8.0 * k} : std::vector<double>{4.1 * k, 8.0 * k};
      for (double yk : yks) van_ness_ts::slab(out, e, u - 0.24, u + 0.24, 0, 0.24, yk, yk + 0.7 * k, TRIM, tg);

      // van-ness.ts:319 the piano nobile
      const double ya = 10.6 * k;
      const double yb = 13.1 * k;
      const double hw = 0.7;
      if (front) {
        const double t = 0.2;
        van_ness_ts::slab(out, e, u - hw - t, u - hw, 0, 0.12, ya - 0.1, yb + t, TRIM, tg);
        van_ness_ts::slab(out, e, u + hw, u + hw + t, 0, 0.12, ya - 0.1, yb + t, TRIM, tg);
        van_ness_ts::slab(out, e, u - hw - t, u + hw + t, 0, 0.12, yb, yb + t, TRIM, tg);
        van_ness_ts::slab(out, e, u - hw - 0.4, u + hw + 0.4, 0, 0.3, yb + t, yb + t + 0.18, TRIM, tg);
        if (b % 2 == 0) van_ness_ts::gable(out, e, u, hw + 0.5, yb + t + 0.18, 0.62, 0.36, TRIM, tg);
        else van_ness_ts::segmental(out, e, u, hw + 0.5, yb + t + 0.18, 0.52, 0.36, TRIM, tg);
        // van-ness.ts:331 a balconette under every third window, the rest a plain sill
        if (b % 3 == 1) {
          van_ness_ts::slab(out, e, u - 1.15, u + 1.15, 0, 0.75, ya - 0.32, ya - 0.1, TRIM, tg);
          for (double s : {-1.0, 1.0}) van_ness_ts::slab(out, e, u + s * 0.9 - 0.12, u + s * 0.9 + 0.12, 0, 0.6, ya - 0.95, ya - 0.32, TRIM, tg);
          van_ness_ts::panel(out, e, u - 1.1, u + 1.1, 0.72, ya - 0.1, ya + 0.85, IRON, T.metal);
        } else {
          van_ness_ts::slab(out, e, u - hw - 0.3, u + hw + 0.3, 0, 0.22, ya - 0.28, ya - 0.08, TRIM, tg);
        }
      } else {
        van_ness_ts::slab(out, e, u - hw - 0.2, u + hw + 0.2, 0, 0.18, ya - 0.26, ya - 0.08, TRIM, tg);
      }
      van_ness_ts::panel(out, e, u - hw, u + hw, 0.04, ya, yb, WINDOW, T.glass);
      // van-ness.ts:343 the two plainer storeys, the attic's small windows
      van_ness_ts::panel(out, e, u - 0.84, u + 0.84, 0.02, 14.2 * k, 16.95 * k, TRIM, tg);
      van_ness_ts::panel(out, e, u - 0.64, u + 0.64, 0.04, 14.4 * k, 16.75 * k, WINDOW, T.glass);
      van_ness_ts::slab(out, e, u - 0.9, u + 0.9, 0, 0.18, 14.05 * k, 14.25 * k, TRIM, tg);
      van_ness_ts::panel(out, e, u - 0.6, u + 0.6, 0.04, 17.7 * k, 19.5 * k, WINDOW, T.glass);
      van_ness_ts::slab(out, e, u - 0.75, u + 0.75, 0, 0.15, 17.55 * k, 17.72 * k, TRIM, tg);
    }
  }

  if (corner < 0) return;
  // van-ness.ts:353 the canted corner: portal, oculus, balcony, balustrade, flagpole
  const Edge e = edgeOf(ring, corner);
  const double uc = e.L / 2;
  const double hw = jsMin(1.75, e.L * 0.24);
  const double spring = 5.3 * k;
  van_ness_ts::slab(out, e, uc - hw - 0.75, uc + hw + 0.75, 0, 0.2, 0, spring + hw + 0.9, RUSTIC, tg);
  van_ness_ts::panel(out, e, uc - hw, uc + hw, 0.21, 0, spring, DEEP, tg);
  van_ness_ts::archHead(out, e, uc, hw, spring, hw, 0.21, DEEP, tg, 10);
  van_ness_ts::archivolt(out, e, uc, hw, spring, hw, 0.2, 0.42, 0.55, TRIM, tg, 9);
  for (double s : {-1.0, 1.0}) van_ness_ts::slab(out, e, uc + s * (hw + 0.27) - 0.28, uc + s * (hw + 0.27) + 0.28, 0, 0.4, 0, spring, TRIM, tg);
  van_ness_ts::panel(out, e, uc - hw * 0.62, uc + hw * 0.62, 0.23, 0.45, 4.3 * k, Rgb{0.12, 0.11, 0.1}, T.metal);
  van_ness_ts::slab(out, e, uc - hw, uc + hw, 0.2, 0.33, 4.3 * k, 4.55 * k, TRIM, tg);
  {
    const double cy = spring + hw * 0.45;
    const double r0 = jsMin(0.8, hw * 0.5);
    struct RC { double r; Rgb c; double o; };
    for (const RC& rc : {RC{r0 + 0.22, TRIM, 0.24}, RC{r0, IRON, 0.26}}) {
      for (int s = 0; s < 12; s++) {
        const double a0 = ((double)s / 12) * M_PI * 2;
        const double a1 = ((double)(s + 1) / 12) * M_PI * 2;
        van_ness_ts::quad(out, {P3(e, uc, rc.o, cy), P3(e, uc + jsCos(a1) * rc.r, rc.o, cy + jsSin(a1) * rc.r), P3(e, uc + jsCos(a0) * rc.r, rc.o, cy + jsSin(a0) * rc.r), P3(e, uc, rc.o, cy)},
                          V3{e.nx, 0, e.nz}, rc.c, rc.c == IRON ? T.glass : tg);
      }
    }
  }
  // van-ness.ts:378 the steps up to it
  { StairOpts so; so.from = 0.12; so.to = 0.88; so.anchor = "top"; so.colour = RUSTIC; so.material = "granite"; stair(out, e.a, e.b, 0, 0.45, so); }
  // van-ness.ts:380 the balcony across the corner, the tall window
  const double yB = yBelt;
  van_ness_ts::slab(out, e, 0.2, e.L - 0.2, 0, 1.1, yB, yB + 0.3, TRIM, tg);
  for (double u : {0.9, e.L - 0.9}) van_ness_ts::slab(out, e, u - 0.2, u + 0.2, 0, 0.9, yB - 1.1, yB, TRIM, tg);
  van_ness_ts::slab(out, e, 0.25, e.L - 0.25, 0.85, 1.1, yB + 1.15, yB + 1.35, TRIM, tg);
  for (double u = 0.45; u < e.L - 0.3; u += 0.36) van_ness_ts::slab(out, e, u - 0.08, u + 0.08, 0.9, 1.06, yB + 0.3, yB + 1.15, TRIM, tg);
  van_ness_ts::slab(out, e, uc - 1.25, uc + 1.25, 0, 0.16, yB + 0.4, 13.6 * k, TRIM, tg);
  for (double sg : {-1.0, 1.0}) van_ness_ts::slab(out, e, uc + sg * 1.35 - 0.22, uc + sg * 1.35 + 0.22, 0, 0.32, yB + 0.4, 13.6 * k, TRIM, tg);
  van_ness_ts::panel(out, e, uc - 0.85, uc + 0.85, 0.17, yB + 0.5, 13.3 * k, WINDOW, T.glass);
  van_ness_ts::slab(out, e, uc - 1.5, uc + 1.5, 0, 0.36, 13.6 * k, 13.85 * k, TRIM, tg);
  van_ness_ts::segmental(out, e, uc, 1.5, 13.85 * k, 0.6, 0.36, TRIM, tg);
  van_ness_ts::panel(out, e, uc - 0.75, uc + 0.75, 0.04, 15.0 * k, 16.95 * k, WINDOW, T.glass);
  van_ness_ts::panel(out, e, uc - 0.6, uc + 0.6, 0.04, 17.7 * k, 19.5 * k, WINDOW, T.glass);
  // van-ness.ts:394 the balustrade over the corner and a few metres round it
  struct Run { int i; double u0, u1; };
  for (const Run& rn : {Run{corner, 0, e.L}, Run{fronts[0], jsMax(0, edgeOf(ring, fronts[0]).L - 7), edgeOf(ring, fronts[0]).L}, Run{fronts[1], 0, 7}}) {
    const Edge f = edgeOf(ring, rn.i);
    van_ness_ts::panel(out, f, rn.u0, rn.u1, 0.16, yCor1 + 0.25, H - 0.2, SHADOW, tg);
    van_ness_ts::slab(out, f, rn.u0, rn.u1, 0, 0.3, yCor1, yCor1 + 0.25, TRIM, tg);
    const double nb = jsMax(2, jsRound((rn.u1 - rn.u0) / 0.5));
    for (int j = 0; j < nb; j++) {
      const double u = rn.u0 + ((j + 0.5) * (rn.u1 - rn.u0)) / nb;
      van_ness_ts::slab(out, f, u - 0.09, u + 0.09, 0.1, 0.28, yCor1 + 0.25, H - 0.2, TRIM, tg);
    }
  }
  // van-ness.ts:405 the flagpole, the national and the state flag
  const P2 fp = at(e, uc, -2);
  prism(out, fp.x, fp.z, H, H + 10, 0.09, 6, Rgb{0.85, 0.85, 0.84}, T.metal, 0.05);
  Edge fe = e;
  fe.a = fp;
  auto flag = [&](double y, const Rgb& c, const Rgb& stripe) {
    van_ness_ts::slab(out, fe, 0.1, 1.9, -0.02, 0.02, y, y + 1.1, c, 0);
    van_ness_ts::slab(out, fe, 0.1, 1.9, -0.025, 0.025, y, y + 0.22, stripe, 0);
  };
  flag(H + 8.6, Rgb{0.78, 0.22, 0.22}, Rgb{0.92, 0.92, 0.9});
  van_ness_ts::slab(out, fe, 0.1, 0.85, -0.03, 0.03, H + 9.2, H + 9.7, Rgb{0.18, 0.22, 0.45}, 0);
  flag(H + 7.2, Rgb{0.93, 0.92, 0.88}, Rgb{0.72, 0.2, 0.18});
}

// ============================================================== THE HIGH SCHOOL OF COMMERCE, van-ness.ts:574
inline const Rgb SCHOOL{0.85, 0.81, 0.71};
inline const Rgb SCHOOL_DARK{0.74, 0.69, 0.58};
inline const Rgb PLATERESQUE{0.72, 0.64, 0.49};
inline const Rgb SASH{0.2, 0.22, 0.23};
inline const Rgb ROOF_TILE{0.64, 0.32, 0.22};

// van-ness.ts:585 sfusd
inline void sfusd(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const int RL = (int)ring.size();
  const double Hm = fit.height >= 14 && fit.height <= 20 ? fit.height : 15.5;
  const double ts = T.stucco;
  // van-ness.ts:589 Hayes: the longest edge; Van Ness: the outer line square to it with the most wall along it
  const Edge eH = edgeOf(ring, longestIndex(ring));
  auto s = [&](const P2& p) { return along(eH, p); };
  double smin = INFINITY;
  double smax = -INFINITY;
  for (const P2& p : ring) { smin = jsMin(smin, s(p)); smax = jsMax(smax, s(p)); }
  double atMin = 0;
  double atMax = 0;
  for (int i = 0; i < RL; i++) {
    const Edge e = edgeOf(ring, i);
    if (angleBetween(e, eH) < 70) continue;
    const double sm = s(P2{(e.a.x + e.b.x) / 2, (e.a.z + e.b.z) / 2});
    if (sm - smin < 2) atMin += e.L;
    if (smax - sm < 2) atMax += e.L;
  }
  const bool vnMin = atMin >= atMax;
  const double sv = vnMin ? smin : smax;
  // van-ness.ts:606 the Van Ness line as an edge of its own
  const P2 c0 = at(eH, sv, 0);
  const Edge eV = vnMin
      ? Edge{c0, at(eH, sv, -1), -eH.nx, -eH.nz, -eH.tx, -eH.tz, 1, jsAtan2(-eH.tx, -eH.tz)}
      : Edge{c0, at(eH, sv, -1), -eH.nx, -eH.nz, eH.tx, eH.tz, 1, jsAtan2(eH.tx, eH.tz)};
  const double dV = 22.9;
  const double dH = 16.5;
  const std::vector<Ring> tallV = van_ness_ts::cut(ring, eV, dV, false);
  std::vector<Ring> tallH;
  std::vector<Ring> lows;
  for (const Ring& r : van_ness_ts::cut(ring, eV, dV, true)) {
    for (Ring& q : van_ness_ts::cut(r, eH, dH, false)) tallH.push_back(q);
    for (Ring& q : van_ness_ts::cut(r, eH, dH, true)) lows.push_back(q);
  }
  const double yLow = jsMin(6.5, Hm * 0.42);

  // van-ness.ts:622 the low wing
  for (const Ring& low : lows) {
    if (van_ness_ts::areaOf(low) < 25) continue;
    van_ness_ts::extrude(out, low, 0, yLow, SCHOOL, ts);
    for (int i = 0; i < (int)low.size(); i++) {
      const Edge e = edgeOf(low, i);
      if (e.L < 4 || van_ness_ts::distToRing(ring, at(e, e.L / 2, 0)) > 0.3) continue;
      const double n = jsMax(1, jsRound(e.L / 4.2));
      for (int b = 0; b < n; b++) {
        const double u = ((b + 0.5) * e.L) / n;
        van_ness_ts::slab(out, e, u - 1.35, u + 1.35, 0, 0.12, 1.3, 5.0, SCHOOL_DARK, ts);
        van_ness_ts::panel(out, e, u - 1.15, u + 1.15, 0.13, 1.5, 4.8, SASH, T.glass);
        for (double q : {-0.38, 0.38}) van_ness_ts::panel(out, e, u + q - 0.04, u + q + 0.04, 0.14, 1.5, 4.8, Rgb{0.75, 0.74, 0.7}, T.metal);
        for (double y : {2.6, 3.7}) van_ness_ts::panel(out, e, u - 1.15, u + 1.15, 0.14, y - 0.04, y + 0.04, Rgb{0.75, 0.74, 0.7}, T.metal);
        van_ness_ts::slab(out, e, u - 1.5, u + 1.5, 0, 0.3, 1.1, 1.3, SCHOOL, ts);
      }
      van_ness_ts::slab(out, e, 0, e.L, 0, 0.18, 0, 0.7, SCHOOL_DARK, ts);
    }
    van_ness_ts::hipOn(out, low, yLow, 2.2, 3.5, 0.6, ROOF_TILE, T.tile);
  }

  // van-ness.ts:643 the tall L
  std::vector<Ring> tallPolys;
  for (const Ring& r : tallV) if (van_ness_ts::areaOf(r) > 10) tallPolys.push_back(r);
  for (const Ring& r : tallH) if (van_ness_ts::areaOf(r) > 10) tallPolys.push_back(r);
  for (const Ring& poly : tallPolys) van_ness_ts::extrude(out, poly, 0, Hm, SCHOOL, ts, Rgb{0.6, 0.58, 0.55});
  const std::array<double, 3> fl{1.5, 5.9, 10.1};
  const double fh = 3.1;
  auto dressEdge = [&](const Edge& e, double o, bool pin) {
    const double n = jsMax(1, jsRound(e.L / 5.6));
    const double bay = e.L / n;
    van_ness_ts::slab(out, e, 0, e.L, o, o + 0.2, 0, 1.2, SCHOOL_DARK, ts);
    for (int b = 0; b <= n; b++) {
      const double u = b * bay;
      const double u0 = jsMax(0, u - 0.38);
      const double u1 = jsMin(e.L, u + 0.38);
      van_ness_ts::slab(out, e, u0, u1, o, o + 0.24, 1.2, Hm - 2.5, SCHOOL, ts);
      van_ness_ts::slab(out, e, u0 - 0.08, u1 + 0.08, o, o + 0.34, Hm - 3.2, Hm - 2.4, PLATERESQUE, T.terracotta);
      if (pin) prism(out, at(e, u, o + 0.15).x, at(e, u, o + 0.15).z, Hm, Hm + 1.7, 0.26, 4, SCHOOL, ts, 0.03);
    }
    for (int b = 0; b < n; b++) {
      const double uc = (b + 0.5) * bay;
      for (int fi = 0; fi < 3; fi++) {
        const double y = fl[fi];
        for (double q : {-1.0, 0.0, 1.0}) {
          const double u = uc + q * bay * 0.25;
          van_ness_ts::panel(out, e, u - bay * 0.1, u + bay * 0.1, o + 0.03, y + 0.3, y + fh, SASH, T.glass);
          van_ness_ts::panel(out, e, u - 0.03, u + 0.03, o + 0.04, y + 0.3, y + fh, Rgb{0.82, 0.8, 0.74}, T.metal);
          van_ness_ts::panel(out, e, u - bay * 0.1, u + bay * 0.1, o + 0.04, y + fh * 0.62, y + fh * 0.62 + 0.06, Rgb{0.82, 0.8, 0.74}, T.metal);
        }
        van_ness_ts::slab(out, e, uc - bay * 0.38, uc + bay * 0.38, o, o + 0.18, y + 0.1, y + 0.3, SCHOOL, ts);
        // van-ness.ts:670 the carved spandrel panels under the top storey
        if (fi == 2) van_ness_ts::panel(out, e, uc - bay * 0.36, uc + bay * 0.36, o + 0.02, y - 0.95, y - 0.05, PLATERESQUE, T.terracotta);
      }
    }
    // van-ness.ts:674 the Plateresque frieze, the cornice, the parapet
    van_ness_ts::panel(out, e, 0, e.L, o + 0.02, Hm - 2.4, Hm - 1.5, PLATERESQUE, T.terracotta);
    van_ness_ts::slab(out, e, 0, e.L, o, o + 0.5, Hm - 1.5, Hm - 1.2, SCHOOL, ts);
    van_ness_ts::slab(out, e, 0, e.L, o - 0.2, o + 0.12, Hm - 0.15, Hm + 0.08, SCHOOL_DARK, ts);
  };
  for (size_t pi = 0; pi < tallPolys.size(); pi++) {
    const Ring& poly = tallPolys[pi];
    for (int i = 0; i < (int)poly.size(); i++) {
      const Edge e = edgeOf(poly, i);
      if (e.L < 4) continue;
      const P2 mid = at(e, e.L / 2, 0);
      const P2 probe = at(e, e.L / 2, 1.5);
      // van-ness.ts:685 a face against the other tall wing is inside the building
      bool against = false;
      for (size_t qi = 0; qi < tallPolys.size() && !against; qi++) against = qi != pi && van_ness_ts::inside(tallPolys[qi], probe);
      if (against) continue;
      const bool outer = van_ness_ts::distToRing(ring, mid) < 0.3 && (std::fabs(outOf(eV, mid)) < 2 || std::fabs(outOf(eH, mid)) < 2);
      dressEdge(e, 0, outer);
    }
  }

  // van-ness.ts:692 the centre pavilion on Van Ness
  int best = -1;
  double bestScore = -INFINITY;
  double tMin = INFINITY;
  double tMax = -INFINITY;
  for (int i = 0; i < RL; i++) {
    const Edge e = edgeOf(ring, i);
    if (angleBetween(e, eH) < 70 || std::fabs(outOf(eV, at(e, e.L / 2, 0))) > 2) continue;
    for (const P2& p : {e.a, e.b}) { const double t = outOf(eH, p); tMin = jsMin(tMin, t); tMax = jsMax(tMax, t); }
  }
  const double tMid = (tMin + tMax) / 2;
  for (int i = 0; i < RL; i++) {
    const Edge e = edgeOf(ring, i);
    if (angleBetween(e, eH) < 70 || std::fabs(outOf(eV, at(e, e.L / 2, 0))) > 2) continue;
    const double ta = outOf(eH, e.a);
    const double tb = outOf(eH, e.b);
    const double covers = (tMid - jsMin(ta, tb)) * (jsMax(ta, tb) - tMid);
    const double score = covers > 0 ? 1000 + e.L : e.L;
    if (score > bestScore) { bestScore = score; best = i; }
  }
  if (best >= 0) {
    const Edge e = edgeOf(ring, best);
    const double ta = outOf(eH, e.a);
    const double uMid = jsMax(6.6, jsMin(e.L - 6.6, std::fabs(tMid - ta)));
    const double hw = jsMin(6.5, e.L / 2);
    const double Hp = Hm + 3.4;
    Edge ep = e;
    ep.a = at(e, uMid - hw, 0);
    ep.b = at(e, uMid + hw, 0);
    ep.L = 2 * hw;
    van_ness_ts::slab(out, ep, 0, ep.L, 0, 0.7, 0, Hp, SCHOOL, ts);
    // van-ness.ts:721 its own front
    for (double y : fl) {
      if (y < 4) continue;
      for (double q : {-1.0, 0.0, 1.0}) {
        const double u = hw + q * 1.6;
        van_ness_ts::panel(out, ep, u - 0.55, u + 0.55, 0.73, y + 0.3, y + fh, SASH, T.glass);
        van_ness_ts::panel(out, ep, u - 0.03, u + 0.03, 0.74, y + 0.3, y + fh, Rgb{0.82, 0.8, 0.74}, T.metal);
      }
      van_ness_ts::slab(out, ep, hw - 2.5, hw + 2.5, 0.7, 0.9, y + 0.1, y + 0.3, SCHOOL, ts);
    }
    // van-ness.ts:731 the frontispiece, buttresses with pinnacles
    van_ness_ts::panel(out, ep, hw - 2.9, hw + 2.9, 0.72, 0.6, Hp - 1.2, PLATERESQUE, T.terracotta);
    for (double u : {0.55, ep.L - 0.55}) {
      van_ness_ts::slab(out, ep, u - 0.55, u + 0.55, 0.7, 1.1, 0, Hp + 0.4, SCHOOL, ts);
      van_ness_ts::slab(out, ep, u - 0.6, u + 0.6, 0.7, 1.15, Hm - 3.2, Hm - 2.4, PLATERESQUE, T.terracotta);
      const P2 p = at(ep, u, 0.9);
      prism(out, p.x, p.z, Hp + 0.4, Hp + 3.2, 0.42, 4, SCHOOL, ts, 0.04);
    }
    for (double u : {hw - 3.1, hw + 3.1}) {
      const P2 p = at(ep, u, 0.85);
      prism(out, p.x, p.z, Hp - 0.6, Hp + 2.2, 0.3, 4, SCHOOL, ts, 0.03);
    }
    van_ness_ts::panel(out, ep, 0, ep.L, 0.73, Hp - 2.3, Hp - 1.3, PLATERESQUE, T.terracotta);
    van_ness_ts::slab(out, ep, -0.2, ep.L + 0.2, 0.7, 1.25, Hp - 1.3, Hp - 1.0, SCHOOL, ts);
    // van-ness.ts:745 the crest
    van_ness_ts::slab(out, ep, hw - 3.5, hw + 3.5, 0.3, 0.75, Hp, Hp + 0.9, SCHOOL, ts);
    van_ness_ts::slab(out, ep, hw - 1.6, hw + 1.6, 0.3, 0.75, Hp + 0.9, Hp + 1.8, SCHOOL, ts);
    // van-ness.ts:748 the deep round-arched portal
    const double pw = 2.0;
    const double spring = 4.2;
    van_ness_ts::panel(out, ep, hw - pw, hw + pw, 0.75, 0, spring, Rgb{0.3, 0.27, 0.23}, ts);
    van_ness_ts::archHead(out, ep, hw, pw, spring, pw, 0.75, Rgb{0.3, 0.27, 0.23}, ts, 10);
    van_ness_ts::archivolt(out, ep, hw, pw, spring, pw, 0.7, 1.05, 0.55, SCHOOL, ts, 9);
    for (double sgn : {-1.0, 1.0}) van_ness_ts::slab(out, ep, hw + sgn * (pw + 0.3) - 0.3, hw + sgn * (pw + 0.3) + 0.3, 0.7, 1.05, 0, spring, SCHOOL, ts);
    van_ness_ts::panel(out, ep, hw - 1.3, hw + 1.3, 0.78, 0.6, 3.6, Rgb{0.16, 0.12, 0.09}, T.metal);
    const P2 f0 = at(ep, 0, 1.05);
    const P2 f1 = at(ep, ep.L, 1.05);
    StairOpts so; so.from = (hw - 2.6) / ep.L; so.to = (hw + 2.6) / ep.L; so.anchor = "top"; so.colour = Rgb{0.7, 0.68, 0.63}; so.material = "granite";
    stair(out, f0, f1, 0, 0.6, so);
  }

  // van-ness.ts:761 the little bell tower near the Hayes corner
  const P2 c = at(eH, sv, 0);
  const double inV = vnMin ? 1 : -1;
  const P2 tc2{c.x + eH.tx * inV * 6.5 - eH.nx * 6, c.z + eH.tz * inV * 6.5 - eH.nz * 6};
  const double r = 2.4;
  const Ring sq{
      P2{tc2.x - eH.tx * r - eH.nx * r, tc2.z - eH.tz * r - eH.nz * r},
      P2{tc2.x + eH.tx * r - eH.nx * r, tc2.z + eH.tz * r - eH.nz * r},
      P2{tc2.x + eH.tx * r + eH.nx * r, tc2.z + eH.tz * r + eH.nz * r},
      P2{tc2.x - eH.tx * r + eH.nx * r, tc2.z - eH.tz * r + eH.nz * r},
  };
  double area = 0;
  for (int i = 0; i < 4; i++) area += sq[i].x * sq[(i + 1) % 4].z - sq[(i + 1) % 4].x * sq[i].z;
  Ring tower = sq;
  if (!(area >= 0)) std::reverse(tower.begin(), tower.end());
  const double yT0 = Hm;
  const double yT1 = Hm + 6.2;
  van_ness_ts::extrude(out, tower, yT0 - 0.5, yT1, SCHOOL, ts);
  for (int i = 0; i < 4; i++) {
    const Edge e = edgeOf(tower, i);
    for (double u : {e.L * 0.3, e.L * 0.7}) {
      van_ness_ts::panel(out, e, u - 0.5, u + 0.5, 0.03, yT0 + 1.4, yT0 + 3.9, Rgb{0.14, 0.13, 0.12}, ts);
      van_ness_ts::archHead(out, e, u, 0.5, yT0 + 3.9, 0.5, 0.03, Rgb{0.14, 0.13, 0.12}, ts, 6);
    }
    van_ness_ts::slab(out, e, -0.2, e.L + 0.2, 0, 0.3, yT1 - 1.1, yT1 - 0.8, SCHOOL, ts);
    van_ness_ts::panel(out, e, 0, e.L, 0.02, yT1 - 1.9, yT1 - 1.1, PLATERESQUE, T.terracotta);
    const P2 p = at(e, 0, 0);
    prism(out, p.x, p.z, yT1, yT1 + 1.1, 0.2, 4, SCHOOL, ts, 0.03);
  }
  capPolygon(out, tower, yT1, SCHOOL, ts);
  prism(out, tc2.x, tc2.z, yT1, yT1 + 2.6, r * 0.95, 8, ROOF_TILE, T.tile, 0.15);
  prism(out, tc2.x, tc2.z, yT1 + 2.6, yT1 + 3.6, 0.1, 4, Rgb{0.4, 0.38, 0.32}, T.metal, 0.04);
}

//@@BUILDERS@@

}  // namespace van_ness_ts
}  // namespace geo
