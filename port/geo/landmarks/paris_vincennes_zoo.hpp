// landmarks/paris/vincennes/zoo.ts — the Parc zoologique de Paris at Vincennes: la Grande Serre (glass vault), la Grande Volière (rock rampart, masts, net)
// and the Belvédère (lidar rock). Complete line-by-line port; `// zoo.ts:N` tags. Names live in geo::zoo_vincennes_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "paris_venues_bowl.hpp"
#include "paris_vincennes_grand_rocher.hpp"

namespace geo {
namespace zoo_vincennes_ts {

using bowl_ts::quadN;
using enframe::EN;
using enframe::Frame;
using V = V3;

// zoo.ts:17-19
inline const double GLASS_TAG = surfaceTag("glass");
inline const Rgb GLASS = {0.42, 0.52, 0.56}, GLASS_IN = {0.22, 0.27, 0.28}, RIB = hex("#4a524f"), PLINTH = hex("#8c867c"), BAND = hex("#e8e8e4");
// zoo.ts:22-24
constexpr double GS_PLINTH = 0.4, GS_CROWN = 17, GS_POW = 2.6, GS_TOP_F = 0.05, GS_RIB = 0.14, GS_STEP = 3.5, GS_BAND = 0.6;
constexpr int GS_RINGS = 10, GS_BAND_K = 1;
constexpr double GS_IN_GAP = 0.12, GS_RIB_LIFT = 0.1, GS_BAND_LIFT = 0.18;

// zoo.ts:30
inline void grandeSerre(MeshBuilder& out, const Fit& fit) {
  std::vector<P2> given;
  if (fit.ring && fit.ring->size() >= 3) given = *fit.ring;
  else given = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  // the outline walked at an even GS_STEP
  std::vector<P2> ring;
  for (size_t i = 0; i < given.size(); i++) {
    const P2 a = given[i], b = given[(i + 1) % given.size()];
    const double m = jsMax(1, jsRound(jsHypot({b.x - a.x, b.z - a.z}) / GS_STEP));
    for (int j = 0; j < m; j++) ring.push_back({a.x + (b.x - a.x) * j / m, a.z + (b.z - a.z) * j / m});
  }
  const size_t n = ring.size();
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx += p.x;
  for (const P2& p : ring) sz += p.z;
  const P2 c = {sx / n, sz / n};
  // zoo.ts:41 ring k: shrink factor s (1 -> GS_TOP_F), height from a superellipse-ish profile
  struct Lv { double s, y; };
  std::vector<Lv> lv;
  for (int k = 0; k <= GS_RINGS; k++) {
    const double t = (double)k / GS_RINGS, s = 1 - t * (1 - GS_TOP_F);
    lv.push_back({s, GS_PLINTH + (GS_CROWN - GS_PLINTH) * std::pow(1 - std::pow(s, GS_POW), 1 / GS_POW)});
  }
  auto at = [&](const P2& p, int k) -> V { return {c.x + (p.x - c.x) * lv[k].s, lv[k].y, c.z + (p.z - c.z) * lv[k].s}; };
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double ox = (a.x + b.x) / 2 - c.x, oz = (a.z + b.z) / 2 - c.z;
    quadN(out, {{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, GS_PLINTH, b.z}, {a.x, GS_PLINTH, a.z}}}, {ox, 0, oz}, PLINTH);
    for (int k = 0; k < GS_RINGS; k++) {
      const V A = at(a, k), B = at(b, k), B2 = at(b, k + 1), A2 = at(a, k + 1);
      const double up = (k + 0.5) / GS_RINGS * 3;
      quadN(out, {{A, B, B2, A2}}, {ox, up, oz}, GLASS, GLASS_TAG);
      const double L = jsOr1(jsHypot({ox, oz}));
      auto sink = [&](const V& v) -> V { return {v[0] - ox / L * GS_IN_GAP, v[1] - GS_IN_GAP * 0.5, v[2] - oz / L * GS_IN_GAP}; };
      quadN(out, {{sink(A2), sink(B2), sink(B), sink(A)}}, {-ox, -up, -oz}, GLASS_IN);
      // steel: the diamond lattice, a strut across each cell both ways, and the white band low on the skin
      auto liftBy = [&](const V& v, double e) -> V { return {v[0] + ox / L * e, v[1] + e, v[2] + oz / L * e}; };
      auto lift = [&](const V& v) -> V { return liftBy(v, GS_RIB_LIFT); };
      auto strut = [&](const V& p, const V& q) {
        const double dx = q[0] - p[0], dy = q[1] - p[1], dz = q[2] - p[2];
        // across the strut, in the skin: (strut) x (outward)
        double wx = dy * oz / L - dz * up / 3, wy = dz * ox / L - dx * oz / L, wz = dx * up / 3 - dy * ox / L;
        const double wl = jsOr1(jsHypot({wx, wy, wz}));
        wx *= GS_RIB / wl; wy *= GS_RIB / wl; wz *= GS_RIB / wl;
        quadN(out, {{{p[0] - wx, p[1] - wy, p[2] - wz}, {p[0] + wx, p[1] + wy, p[2] + wz}, {q[0] + wx, q[1] + wy, q[2] + wz}, {q[0] - wx, q[1] - wy, q[2] - wz}}}, {ox, up, oz}, RIB);
      };
      strut(lift(A), lift(B2)); strut(lift(B), lift(A2));
      if (k == GS_BAND_K) {
        const V a0 = liftBy(A, GS_BAND_LIFT), b0 = liftBy(B, GS_BAND_LIFT);
        quadN(out, {{a0, b0, {b0[0], b0[1] + GS_BAND, b0[2]}, {a0[0], a0[1] + GS_BAND, a0[2]}}}, {ox, up, oz}, BAND);
      }
    }
    const V T = at(a, GS_RINGS), U = at(b, GS_RINGS);
    const double y = lv[GS_RINGS].y;
    quadN(out, {{T, U, {c.x, y + 0.4, c.z}, {c.x, y + 0.4, c.z}}}, {0, 1, 0}, GLASS);  // crown cap
  }
}

// zoo.ts:48 OSM's outer way, for the registration only
inline const std::vector<EN> GV_OSM = {{-21, 2}, {-15, -15}, {-14, -16}, {-13, -19}, {-12, -21}, {7, -21}, {18, -15}, {21, -10}, {27, -1}, {34, 3}, {26, 32}, {15, 37}, {-6, 30}, {-14, 25}, {-20, 11}};
// zoo.ts:50 the rampart's outer foot off the ortho, anticlockwise, with its crest height (m) from the MNS: [e, n, h]
inline const std::vector<std::array<double, 3>> GV_RIM = {
  {-11, -21, 1.2}, {0, -21.5, 1.0}, {11, -21, 1.2}, {18, -17, 3}, {23, -11, 8}, {27.5, -2, 11}, {28.5, 8, 11}, {28, 17, 9},
  {25, 27, 7}, {16, 33.5, 6}, {6, 33, 5.5}, {-4.5, 30, 5.5}, {-13, 25, 5.5}, {-18.5, 15, 5}, {-20, 2, 4.5}, {-17, -11, 2.5}};
// zoo.ts:56 OSM's hole: the ponds and the boardwalk, kept clear of rocks
inline const std::vector<EN> GV_HOLE = {{-15, 3}, {-13, 16}, {-5, 21}, {0, 22}, {11, 22}, {14, 20}, {18, 7}, {17, -4}, {10, -10}, {0, -14}, {-7, -13}};
// zoo.ts:58-64
constexpr double GV_STEP = 1.6, GV_W0 = 1.2, GV_WK = 0.45, GV_NOISE = 0.14, GV_JIT = 0.35, GV_IN = 0.6;
constexpr int GV_MASTS = 16, GV_ROOF_RINGS = 6, GV_ROCKS = 14;
constexpr double GV_TIP = 15, GV_LEAN = 5, GV_MAST_R = 0.22, GV_SAG = 2.2, GV_DROOP = 1.4, GV_CABLE = 0.05, GV_ROCK_R = 2.2;
inline const Rgb NETC = hex("#3d4246"), MAST = hex("#c4c8c8"), CABLE = hex("#9aa0a2");
inline const Rgb RAMP = hex("#8f8c86"), RAMP2 = hex("#7c7a75"), VROCK = hex("#8d8a80"), VROCK2 = hex("#6f7060");
inline const double ROCK_TAG = surfaceTag("rock"), NET_TAG = surfaceTag("net");

struct RimPt { double e, n, h; };
struct EnPt { double e, n; };

// zoo.ts:68
inline void grandeVoliere(MeshBuilder& out, const Fit& fit) {
  const Frame F = enframe::registerRingEN(GV_OSM, fit);
  const double y0 = F.y0;
  // P takes an ABSOLUTE local y
  auto P = [&](double e, double n, double y) -> V { const P2 q = F.xz(e, n); return {q.x, y, q.z}; };
  auto gnd = [&](double e, double n) -> double { if (!fit.groundAt) return y0; const P2 q = F.xz(e, n); return fit.groundAt(q.x, q.z); };
  auto Q = [&](const std::array<V, 4>& q, const V& hint, const Rgb& c, double tag = 0) { quadN(out, q, F.n(hint), c, tag); };
  auto two = [&](const std::array<V, 4>& q, const V& hint, const Rgb& c, double tag = 0) {
    Q(q, hint, c, tag);
    Q({{q[3], q[2], q[1], q[0]}}, {-hint[0], -hint[1], -hint[2]}, c, tag);
  };
  double seed = 11;
  auto rnd = [&]() -> double { seed = std::fmod(seed * 16807, 2147483647); return seed / 2147483647; };
  // the rim walked at an even step, each point with its crest height and its inward normal
  std::vector<RimPt> rim;
  for (size_t i = 0; i < GV_RIM.size(); i++) {
    const auto& a = GV_RIM[i]; const auto& b = GV_RIM[(i + 1) % GV_RIM.size()];
    const double m = jsMax(1, jsRound(jsHypot({b[0] - a[0], b[1] - a[1]}) / GV_STEP));
    for (int j = 0; j < m; j++) { const double t = j / m; rim.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}); }
  }
  // zoo.ts:117 the rim kept GV_IN inside OSM's outline (fit.ring)
  if (fit.ring && fit.ring->size() >= 3) {
    const std::vector<P2>& ring = *fit.ring;
    auto inRing = [&](double x, double z) -> bool {
      bool o = false;
      for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        const P2 a = ring[i], b = ring[j];
        if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) o = !o;
      }
      return o;
    };
    auto edgeD = [&](double x, double z) -> double {
      double d = INFINITY;
      for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        const P2 a = ring[j], b = ring[i];
        const double dx = b.x - a.x, dz = b.z - a.z, t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
        d = jsMin(d, jsHypot({x - a.x - dx * t, z - a.z - dz * t}));
      }
      return d;
    };
    double se = 0, sn = 0;
    for (const RimPt& p : rim) se += p.e;
    for (const RimPt& p : rim) sn += p.n;
    const double me = se / rim.size(), mn = sn / rim.size();
    for (RimPt& p : rim) {
      for (double s = 1; s > 0.5; s -= 0.01) {
        const double e = me + (p.e - me) * s, n = mn + (p.n - mn) * s;
        const P2 q = F.xz(e, n);
        if (inRing(q.x, q.z) && edgeD(q.x, q.z) >= GV_IN) { p.e = e; p.n = n; break; }
      }
    }
  }
  const int N = (int)rim.size();
  std::vector<EnPt> inward;
  for (int i = 0; i < N; i++) {
    const RimPt& a = rim[(i + N - 1) % N]; const RimPt& b = rim[(i + 1) % N];
    const double te = b.e - a.e, tn = b.n - a.n, L = jsOr1(jsHypot({te, tn}));
    inward.push_back({-tn / L, te / L});  // left of an anticlockwise walk: inside
  }
  // the masts' and the net's heights are over the mean ground round the rim
  double sy = 0;
  for (const RimPt& p : rim) sy += gnd(p.e, p.n);
  const double yT = sy / N;
  double sce = 0, scn = 0;
  for (const RimPt& p : rim) sce += p.e;
  for (const RimPt& p : rim) scn += p.n;
  const double ce = sce / N, cn = scn / N;
  // RAMPART: a lofted section at each rim point
  const double SEC_W[5] = {0, 0.18, 0.5, 0.82, 1}, SEC_H[5] = {0, 0.82, 1, 0.86, 0};
  auto wave = [&](double s, double ph) -> double { return 0.6 * jsSin(s * 0.55 + ph) + 0.4 * jsSin(s * 1.37 + 2.1 * ph); };
  std::vector<std::array<V, 5>> sec;
  for (int i = 0; i < N; i++) {
    const RimPt& p = rim[i];
    const double s = i * GV_STEP, h = jsMax(0.8, p.h * (1 + GV_NOISE * wave(s, 0.7))), w = GV_W0 + GV_WK * p.h, j = GV_JIT * wave(s, 2.3), g = gnd(p.e, p.n);
    std::array<V, 5> row;
    for (int k = 0; k < 5; k++) {
      const double f = SEC_W[k];
      const double off = f * w - (k == 0 ? j : 0);
      const double y = (k == 0 || k == 4) ? g - 0.4 : g + SEC_H[k] * h * ((k == 1 || k == 3) ? 0.97 + 0.08 * wave(s, 4.1 + k) : 1);
      row[k] = P(p.e + inward[i].e * off, p.n + inward[i].n * off, y);
    }
    sec.push_back(row);
  }
  for (int i = 0; i < N; i++) {
    const auto& A = sec[i]; const auto& B = sec[(i + 1) % N]; const EnPt io = inward[i];
    for (int k = 0; k < 4; k++) {
      const V outv = k < 2 ? V{-io.e, 0.6 + k * 0.4, -io.n} : V{io.e, 1.4 - (k - 2) * 0.6, io.n};
      Q({{A[k], B[k], B[k + 1], A[k + 1]}}, outv, (i + k) % 3 ? RAMP : RAMP2, ROCK_TAG);
    }
  }
  // the crest line the net is anchored along
  struct Crest { double e, n, y; };
  std::vector<Crest> crest;
  for (int i = 0; i < N; i++) { const RimPt& p = rim[i]; const double w = GV_W0 + GV_WK * p.h; crest.push_back({p.e + inward[i].e * w * 0.55, p.n + inward[i].n * w * 0.55, gnd(p.e, p.n) + p.h * 0.97}); }
  // MASTS, evenly round the rim by index
  std::vector<int> mi;
  for (int k = 0; k < GV_MASTS; k++) mi.push_back((int)jsRound((double)k * N / GV_MASTS) % N);
  std::vector<RimPt> tips;
  for (int i : mi) {
    const Crest& c = crest[i];
    const double de = ce - c.e, dn = cn - c.n, L = jsOr1(jsHypot({de, dn}));
    tips.push_back({c.e + de / L * GV_LEAN, c.n + dn / L * GV_LEAN, GV_TIP});
  }
  auto tube = [&](const V& a, const V& b, double r, const Rgb& col) {
    const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, L = jsOr1(jsHypot({d[0], d[1], d[2]}));
    const double u[3] = {d[0] / L, d[1] / L, d[2] / L};
    const double s0[3] = {std::fabs(u[1]) < 0.9 ? 0.0 : 1.0, std::fabs(u[1]) < 0.9 ? 1.0 : 0.0, 0.0};
    double px[3] = {u[1] * s0[2] - u[2] * s0[1], u[2] * s0[0] - u[0] * s0[2], u[0] * s0[1] - u[1] * s0[0]};
    const double pl = jsHypot({px[0], px[1], px[2]});
    for (double& x : px) x = x / pl;
    const double py[3] = {u[1] * px[2] - u[2] * px[1], u[2] * px[0] - u[0] * px[2], u[0] * px[1] - u[1] * px[0]};
    auto ringAt = [&](const V& o, int k) -> V {
      const double t = k * M_PI / 3, c = jsCos(t) * r, s = jsSin(t) * r;
      return {o[0] + px[0] * c + py[0] * s, o[1] + px[1] * c + py[1] * s, o[2] + px[2] * c + py[2] * s};
    };
    for (int k = 0; k < 6; k++) {
      const double t = (k + 0.5) * M_PI / 3;
      const V hint = {px[0] * jsCos(t) + py[0] * jsSin(t), px[1] * jsCos(t) + py[1] * jsSin(t), px[2] * jsCos(t) + py[2] * jsSin(t)};
      quadN(out, {{ringAt(a, k), ringAt(a, k + 1), ringAt(b, k + 1), ringAt(b, k)}}, hint, col);
    }
  };
  for (int k = 0; k < GV_MASTS; k++) {
    const Crest& c = crest[mi[k]]; const RimPt& t = tips[k];
    tube(P(c.e, c.n, c.y - 0.5), P(t.e, t.n, yT + t.h + 0.3), GV_MAST_R, MAST);
  }
  // the NET's top edge: tip to tip along each bay, drooping between
  std::vector<RimPt> edge(N);
  for (int k = 0; k < GV_MASTS; k++) {
    const int i0 = mi[k], i1 = mi[(k + 1) % GV_MASTS];
    int span = (i1 - i0 + N) % N; if (span == 0) span = N;
    const RimPt a = tips[k], b = tips[(k + 1) % GV_MASTS];
    for (int j = 0; j < span; j++) { const double t = (double)j / span; edge[(i0 + j) % N] = {a.e + (b.e - a.e) * t, a.n + (b.n - a.n) * t, GV_TIP - GV_DROOP * jsSin(M_PI * t)}; }
  }
  // the sides: crest up to the edge; the roof: the edge drawn in to the middle, sagging
  double ER = -INFINITY;
  for (const RimPt& p : edge) ER = jsMax(ER, jsHypot({p.e - ce, p.n - cn}));
  auto roofAt = [&](const RimPt& p, int r) -> V {
    const double s = 1 - (double)r / GV_ROOF_RINGS * 0.97, e = ce + (p.e - ce) * s, n = cn + (p.n - cn) * s;
    const double sag = GV_SAG * (1 - std::pow(jsHypot({e - ce, n - cn}) / ER, 2));
    return P(e, n, yT + p.h * s + (GV_TIP - GV_DROOP * 0.5) * (1 - s) - sag);
  };
  for (int i = 0; i < N; i++) {
    const int j = (i + 1) % N;
    const Crest c0 = crest[i], c1 = crest[j]; const RimPt e0 = edge[i], e1 = edge[j]; const EnPt io = inward[i];
    two({{P(c0.e, c0.n, c0.y), P(c1.e, c1.n, c1.y), P(e1.e, e1.n, yT + e1.h), P(e0.e, e0.n, yT + e0.h)}}, {-io.e, 0.3, -io.n}, NETC, NET_TAG);
    for (int r = 0; r < GV_ROOF_RINGS; r++) two({{roofAt(e0, r), roofAt(e1, r), roofAt(e1, r + 1), roofAt(e0, r + 1)}}, {0, 1, 0}, NETC, NET_TAG);
  }
  // cables
  auto cable = [&](const V& a, const V& b) {
    const double d[2] = {b[0] - a[0], b[2] - a[2]}, L = jsOr1(jsHypot({d[0], d[1]})), wx = -d[1] / L * GV_CABLE, wz = d[0] / L * GV_CABLE;
    two({{{a[0] - wx, a[1], a[2] - wz}, {a[0] + wx, a[1], a[2] + wz}, {b[0] + wx, b[1], b[2] + wz}, {b[0] - wx, b[1], b[2] - wz}}}, {0, 1, 0}, CABLE);
  };
  for (int i = 0; i < N; i++) { const RimPt a = edge[i], b = edge[(i + 1) % N]; cable(P(a.e, a.n, yT + a.h), P(b.e, b.n, yT + b.h)); }
  for (int i : mi) for (int r = 0; r < GV_ROOF_RINGS; r++) cable(roofAt(edge[i], r), roofAt(edge[i], r + 1));
  // ROCKS between the rampart and the ponds
  auto inside = [&](const std::vector<EN>& poly, double e, double n) -> bool {
    bool r = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
      if ((poly[i][1] > n) != (poly[j][1] > n) && e < (poly[j][0] - poly[i][0]) * (n - poly[i][1]) / (poly[j][1] - poly[i][1]) + poly[i][0]) r = !r;
    return r;
  };
  std::vector<EN> inner;
  for (int i = 0; i < N; i++) { const RimPt& p = rim[i]; const double w = GV_W0 + GV_WK * p.h; inner.push_back({p.e + inward[i].e * (w + 0.5), p.n + inward[i].n * (w + 0.5)}); }
  int placed = 0;
  for (int tries = 0; tries < 900 && placed < GV_ROCKS; tries++) {
    const double e = -20 + rnd() * 50, n = -22 + rnd() * 56, r = GV_ROCK_R * (0.5 + rnd());
    if (!inside(inner, e, n) || inside(GV_HOLE, e, n)) continue;
    placed++;
    const double hh = r * (0.6 + rnd() * 0.8);
    const int K = 7;
    const double phase = rnd() * 6;
    for (int i = 0; i < K; i++) {
      const double a0 = phase + (double)i / K * 2 * M_PI, a1 = phase + (double)(i + 1) / K * 2 * M_PI;
      const double r0 = r * (0.8 + rnd() * 0.4), r1 = r * (0.8 + rnd() * 0.4), am = (a0 + a1) / 2;
      const double g = gnd(e, n);
      const double tx = e + (rnd() - 0.5) * r * 0.3, tz = n + (rnd() - 0.5) * r * 0.3;
      const V top = P(tx, tz, g + hh);
      Q({{P(e + jsCos(a0) * r0, n + jsSin(a0) * r0, g - 0.3), P(e + jsCos(a1) * r1, n + jsSin(a1) * r1, g - 0.3), top, top}}, {jsCos(am), 0.7, jsSin(am)}, i % 2 ? VROCK : VROCK2, ROCK_TAG);
    }
  }
}

// zoo.ts:255 OSM way/280560862, the Belvedere (registration only)
inline const std::vector<EN> BV_OSM = {{-17, 23}, {-16, 19}, {-13, 14}, {-12, 12}, {-12, 11}, {-10, 10}, {-6, 5}, {-5, 3}, {-9, 1}, {-11, -2}, {-14, -5}, {-12, -11}, {0, -19}, {7, -21}, {24, -24}, {25, -15}, {21, -11}, {19, -12}, {18, -12}, {12, -9}, {9, -7}, {5, -6}, {4, -4}, {-3, 3}, {6, 13}, {6, 15}, {-14, 28}};
constexpr double BV_E0 = -20, BV_N0 = 26;
inline const std::vector<std::string> BV_HF = {
  "000430000000000000000000",
  "004211100000000000000000",
  "001111120000000000000000",
  "001111211100000000000000",
  "000111232120000000000000",
  "000111124411200000000000",
  "000011112444100000000000",
  "000011111444200000000000",
  "000001244442000000000000",
  "000000144430000000000000",
  "000000045400000000000000",
  "000000006000000000000000",
  "0000000aa000000000000000",
  "0000009a8a00000000000000",
  "00000a944490000000000000",
  "0000a9444699000000000000",
  "0000a4444999900000000000",
  "0000ab446999971100000000",
  "00001a879999999380000000",
  "0000089a999999aaabb0c000",
  "00000001388899a9a97eed00",
  "00000000578869aab7deeec0",
  "00000000001111aabcdeeea0",
  "0000000000001119acdded70",
  "00000000000000000aabdd50",
  "000000000000000000000000"};

// zoo.ts:262
inline void belvedere(MeshBuilder& out, const Fit& fit) { grand_rocher_ts::rockField(out, enframe::registerRingEN(BV_OSM, fit), BV_HF, BV_E0, BV_N0); }

}  // namespace zoo_vincennes_ts

inline void grandeSerre(MeshBuilder& out, const Fit& fit) { zoo_vincennes_ts::grandeSerre(out, fit); }
inline void grandeVoliere(MeshBuilder& out, const Fit& fit) { zoo_vincennes_ts::grandeVoliere(out, fit); }
inline void belvedere(MeshBuilder& out, const Fit& fit) { zoo_vincennes_ts::belvedere(out, fit); }

}  // namespace geo
