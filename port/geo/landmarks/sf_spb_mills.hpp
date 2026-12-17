// landmarks/sf/showpieces/mills.ts — millsBuilding_3492808, millsTower (lmSPb). Line by line; `// mills.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spb {
namespace mills_ts {

// mills.ts:40
constexpr double FIXED_ = 0;
inline double Tbrick() { return surfaceTag("brick"); }
inline double Tmarble() { return surfaceTag("ashlar"); }
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tmetal() { return surfaceTag("metal"); }
// mills.ts:44
inline const Rgb BRICK{0.88, 0.67, 0.47};
inline const Rgb DEEP{0.74, 0.55, 0.39};
inline const Rgb TRIM{0.86, 0.72, 0.55};
inline const Rgb FRIEZE{0.72, 0.57, 0.42};
inline const Rgb TOWER_BRICK{0.84, 0.67, 0.5};
inline const Rgb MARBLE{0.86, 0.85, 0.81};
inline const Rgb CARVE{0.72, 0.71, 0.67};
inline const Rgb GLASS{0.15, 0.17, 0.2};
inline const Rgb DOOR{0.1, 0.1, 0.11};
inline const Rgb ROOF{0.46, 0.44, 0.41};
// mills.ts:56
constexpr double G = 5.8;
constexpr double B = 10.4;
constexpr double BC = 11.2;

// mills.ts:62
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// mills.ts:75
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// mills.ts:80
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c,
                 double tag = FIXED_, bool lid = true, bool back = false, bool under = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  if (lid) out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  if (under) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}

// mills.ts:92
using Col = std::array<double, 2>;
using Cols = std::vector<Col>;
struct Row { double a, b; Cols cols; };

// mills.ts:95
inline void punched(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const std::vector<Row>& rows, const Rgb& c, double tag) {
  double y = y0;
  for (const Row& r : rows) {
    panel(out, f, u0, u1, o, y, r.a, c, tag);
    double u = u0;
    Cols sorted = r.cols;
    std::stable_sort(sorted.begin(), sorted.end(), [](const Col& p, const Col& q) { return p[0] - q[0] < 0; });
    for (const Col& cc : sorted) {
      const double c0 = cc[0], c1 = cc[1];
      if (c1 <= u0 || c0 >= u1) continue;
      panel(out, f, u, std::max(u0, c0), o, r.a, r.b, c, tag);
      u = std::min(u1, c1);
    }
    panel(out, f, u, u1, o, r.a, r.b, c, tag);
    y = r.b;
  }
  panel(out, f, u0, u1, o, y, y1, c, tag);
}

// mills.ts:112
inline std::vector<std::array<double, 2>> semi(double m, double r, double spring, int seg) {
  std::vector<std::array<double, 2>> pts;
  for (int i = 0; i <= seg; i++) {
    const double a = M_PI - (M_PI * i) / seg;
    pts.push_back({m + r * jsCos(a), spring + r * jsSin(a)});
  }
  return pts;
}
// mills.ts:121
inline void archHead(MeshBuilder& out, const Fr& f, double m, double r, double half, double spring, double yTop, double o, const Rgb& c, double tag, int seg) {
  const auto S = semi(m, r, spring, seg);
  for (int i = 0; i < seg; i++) {
    const double ua = S[i][0], ya = S[i][1];
    const double ub = S[i + 1][0], yb = S[i + 1][1];
    out.quad({P(f, ua, o, ya), P(f, ub, o, yb), P(f, ub, o, yTop), P(f, ua, o, yTop)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  }
  panel(out, f, m - half, m - r, o, spring, yTop, c, tag);
  panel(out, f, m + r, m + half, o, spring, yTop, c, tag);
}
// mills.ts:132
inline void ring(MeshBuilder& out, const Fr& f, double m, double r0, double r1, double spring, double o, const Rgb& c, double tag, int seg) {
  const auto A = semi(m, r0, spring, seg);
  const auto Bp = semi(m, r1, spring, seg);
  for (int i = 0; i < seg; i++) {
    out.quad({P(f, A[i][0], o, A[i][1]), P(f, A[i + 1][0], o, A[i + 1][1]), P(f, Bp[i + 1][0], o, Bp[i + 1][1]), P(f, Bp[i][0], o, Bp[i][1])},
             V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// mills.ts:141
inline void colonnette(MeshBuilder& out, const Fr& f, double u, double o, double y0, double y1, double r, const Rgb& c, double tag) {
  const P2 p = pt(f, u, o);
  prism(out, p.x, p.z, y0, y1, r, r > 0.3 ? 8 : 6, c, tag, r, false);
}

// mills.ts:150
struct Ends { bool own0, own1, cut0, cut1; };
inline void band(MeshBuilder& out, const Fr& f, const Ends& e, double o0, double o1, double y0, double y1, const Rgb& c, double tag, bool back = false) {
  const double u0 = e.cut0 ? -o0 : 0;
  const double u1 = e.cut1 ? f.L + o0 : f.L;
  slab(out, f, u0, u1, o0, o1, y0, y1, c, tag, true, back, o1 > 0.05);
  if (o1 > 0.05 && e.own0) slab(out, f, -o1, 0, 0, o1, y0, y1, c, tag, true, false, true);
  if (o1 > 0.05 && e.own1) slab(out, f, f.L, f.L + o1, 0, o1, y0, y1, c, tag, true, false, true);
}

// mills.ts:159
inline std::vector<P2> ccw(const std::vector<P2>& raw) {
  double a = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& p = raw[i]; const P2& q = raw[(i + 1) % raw.size()]; a += p.x * q.z - q.x * p.z; }
  if (a >= 0) return raw;
  std::vector<P2> r(raw.rbegin(), raw.rend());
  return r;
}
inline std::vector<P2> ringOf(const Fit& fit) {
  return ccw(fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}});
}

// mills.ts:170
constexpr double S3 = 14.6;
constexpr double A0 = 15.1;
constexpr double AS = 3.75;
constexpr double SPRING = 31.4;
constexpr double YA = 33.85;
constexpr double YF = 35.05;
constexpr double S9 = 38.6;
constexpr double S9B = 39.3;
constexpr double S10 = 42.6;
constexpr double CORN = 43.4;
constexpr double CORN_TOP = 44.25;
constexpr double ROOF_Y = 44.9;
constexpr double PARAPET = 45.2;

inline Cols cat(Cols a, const Cols& b) { a.insert(a.end(), b.begin(), b.end()); return a; }

inline void montgomeryArch(MeshBuilder& out, const Fr& f, double m, double drop, double sill);

// mills.ts:185
inline void millsFront(MeshBuilder& out, const Fr& f, const Ends& ends, bool portal, double drop, double sill) {
  const double L = f.L;
  const double pav = std::max(6.0, std::min(8.0, 0.13 * L));
  const double n = std::max(1.0, jsRound((L - 2 * pav) / 4.4));
  const double b = (L - 2 * pav) / n;
  const double pw = std::min(1.35, b * 0.27);
  const double R = (b - pw) / 2;
  const double w2 = std::min(0.95, R * 0.52);
  auto mid = [&](double i) { return pav + (i + 0.5) * b; };
  auto pavCols = [&](double hw) {
    Cols r;
    for (double k : {0.3, 0.7}) { r.push_back({pav * k - hw, pav * k + hw}); r.push_back({L - pav * k - hw, L - pav * k + hw}); }
    return r;
  };
  auto bayCols = [&](double hw) {
    Cols r;
    for (int i = 0; i < n; i++) r.push_back({mid(i) - hw, mid(i) + hw});
    return r;
  };
  auto pairCols = [&](double hw) {
    Cols r;
    for (int i = 0; i < n; i++) { r.push_back({mid(i) - b * 0.22 - hw, mid(i) - b * 0.22 + hw}); r.push_back({mid(i) + b * 0.22 - hw, mid(i) + b * 0.22 + hw}); }
    return r;
  };

  panel(out, f, 0, L, -0.8, -drop, S10, GLASS);

  // mills.ts:203
  const double pm = L / 2;
  const double PH = 5.6;
  const Cols ground = cat(pavCols(0.95), bayCols(std::min(1.7, b / 2 - 0.6)));
  const Cols mezz = cat(pavCols(0.75), bayCols(std::min(0.85, b * 0.2)));
  auto clear = [&](const Cols& cols) {
    if (!portal) return cols;
    Cols r;
    for (const Col& q : cols) if (q[1] < pm - PH - 0.3 || q[0] > pm + PH + 0.3) r.push_back(q);
    return r;
  };
  const std::vector<Row> baseRows{{0.5, G - 0.6, clear(ground)}, {G + 0.9, B - 0.9, clear(mezz)}};
  if (portal) {
    punched(out, f, 0, pm - PH, 0.05, -drop, B, baseRows, MARBLE, Tmarble());
    punched(out, f, pm + PH, L, 0.05, -drop, B, baseRows, MARBLE, Tmarble());
    montgomeryArch(out, f, pm, drop, sill);
  } else {
    punched(out, f, 0, L, 0.05, -drop, B, baseRows, MARBLE, Tmarble());
  }
  band(out, f, ends, -0.2, 0.2, -drop, 0.45, MARBLE, Tmarble());
  for (const Col& q : baseRows[1].cols) slab(out, f, q[0] - 0.15, q[1] + 0.15, 0.05, 0.22, G + 0.75, G + 0.9, MARBLE, Tmarble());
  band(out, f, ends, -0.5, 0.65, B, BC, MARBLE, Tmarble());

  // mills.ts:222
  punched(out, f, 0, L, 0, BC, S3, {{BC + 0.75, S3 - 0.45, cat(pavCols(0.7), bayCols(w2))}}, BRICK, Tbrick());
  band(out, f, ends, -0.5, 0.18, S3, A0, TRIM, Tterra());

  // mills.ts:226
  auto arcRows = [&](const std::function<Cols(int)>& hw) {
    std::vector<Row> rows;
    for (int k = 0; k < 5; k++) rows.push_back({A0 + k * AS + 0.75, A0 + (k + 1) * AS - 0.4, hw(k)});
    return rows;
  };
  punched(out, f, 0, pav, 0, A0, YA, arcRows([&](int) { Cols r; for (const Col& q : pavCols(0.7)) if (q[0] < pav) r.push_back(q); return r; }), BRICK, Tbrick());
  punched(out, f, L - pav, L, 0, A0, YA, arcRows([&](int) { Cols r; for (const Col& q : pavCols(0.7)) if (q[0] > L - pav) r.push_back(q); return r; }), BRICK, Tbrick());

  // mills.ts:232
  for (int i = 0; i < n; i++) {
    const double m = mid(i);
    std::vector<Row> rows = arcRows([&](int) { return Cols{{m - w2, m + w2}}; });
    rows[4] = {A0 + 4 * AS + 0.7, SPRING, Cols{{m - w2, m + w2}}};
    punched(out, f, m - R, m + R, -0.45, A0, SPRING, rows, DEEP, Tbrick());
    (ring)(out, f, m, w2, R, SPRING, -0.45, DEEP, Tbrick(), 5);
    (ring)(out, f, m, R, R + 0.35, SPRING, -0.12, TRIM, Tterra(), 6);
    archHead(out, f, m, R + 0.35, b / 2, SPRING, YA, 0, BRICK, Tbrick(), 6);
    slab(out, f, m - R - 0.01, m + R + 0.01, -0.45, 0, A0, A0 + 0.01, DEEP, Tbrick(), true);
  }
  // mills.ts:244
  for (int i = 0; i <= n; i++) {
    const double u = pav + i * b;
    const double u0 = i == 0 ? u : u - pw / 2;
    const double u1 = i == n ? u : u + pw / 2;
    slab(out, f, u0, u1, -0.45, 0, A0, SPRING, BRICK, Tbrick(), false);
    const bool end = i == 0 || i == n;
    colonnette(out, f, end ? u + (i == 0 ? 0.28 : -0.28) : u, 0.02, A0 + 0.4, SPRING - 0.45, end ? 0.24 : 0.4, BRICK, Tbrick());
    slab(out, f, std::max(u0, u - 0.65) - 0.05, std::min(u1, u + 0.65) + 0.05, -0.1, 0.32, SPRING - 0.45, SPRING, FRIEZE, Tterra(), true, false, true);
    slab(out, f, std::max(u0, u - 0.65) - 0.05, std::min(u1, u + 0.65) + 0.05, -0.1, 0.32, A0, A0 + 0.4, FRIEZE, Tterra(), true);
  }

  // mills.ts:257
  band(out, f, ends, -0.5, 0.14, YA, YF, FRIEZE, Tterra());
  punched(out, f, 0, L, 0, YF, S9, {{YF + 0.6, S9 - 0.45, cat(pavCols(0.7), bayCols(w2))}}, BRICK, Tbrick());
  band(out, f, ends, -0.5, 0.32, S9, S9B, TRIM, Tterra());
  punched(out, f, 0, L, 0, S9B, S10, {{S9B + 0.6, S10 - 0.5, cat(pavCols(0.6), pairCols(0.55))}}, BRICK, Tbrick());

  // mills.ts:263
  band(out, f, ends, -0.5, 0.3, S10, CORN, TRIM, Tterra());
  for (double u = 0.8; u < L - 0.5; u += 1.45) slab(out, f, u - 0.13, u + 0.13, 0.3, 1.05, CORN - 0.5, CORN, TRIM, Tterra(), false, false, true);
  band(out, f, ends, -0.5, 1.2, CORN, CORN_TOP, TRIM, Tterra());
  band(out, f, ends, -0.45, 0.02, CORN_TOP, PARAPET, BRICK, Tbrick(), true);
}

// mills.ts:270
inline void montgomeryArch(MeshBuilder& out, const Fr& f, double m, double drop, double sill) {
  const double r = 2.7;
  const double sp = 4.6;
  const double rO = 4.4;
  const double W = 5.6;
  panel(out, f, m - r, m + r, -0.35, -drop, sp + r, DOOR);
  slab(out, f, m - r, m + r, -0.35, -0.2, sp - 1.25, sp - 1.05, CARVE, Tmarble(), true, false, true);
  slab(out, f, m - 0.07, m + 0.07, -0.35, -0.25, sill, sp - 1.25, CARVE, Tmarble(), false);
  slab(out, f, m - r - 0.01, m - r, -0.35, 0.05, -drop, sp, MARBLE, Tmarble(), false);
  slab(out, f, m + r, m + r + 0.01, -0.35, 0.05, -drop, sp, MARBLE, Tmarble(), false);
  (ring)(out, f, m, r, r + 0.5, sp, 0.05, CARVE, Tmarble(), 8);
  (ring)(out, f, m, r + 0.5, r + 1.05, sp, 0.16, MARBLE, Tmarble(), 8);
  (ring)(out, f, m, r + 1.05, rO, sp, 0.27, CARVE, Tmarble(), 8);
  (ring)(out, f, m, rO, rO + 0.35, sp, 0.4, MARBLE, Tmarble(), 8);
  archHead(out, f, m, rO + 0.35, W, sp, B, 0.32, MARBLE, Tmarble(), 8);
  slab(out, f, m - W, m - W + 0.01, 0.05, 0.32, sp, B, MARBLE, Tmarble(), false);
  slab(out, f, m + W - 0.01, m + W, 0.05, 0.32, sp, B, MARBLE, Tmarble(), false);
  for (double s : {-1.0, 1.0}) {
    const double a = s < 0 ? m - W : m + rO + 0.35;
    const double c = s < 0 ? m - rO - 0.35 : m + W;
    slab(out, f, a, c, 0.05, 0.32, -drop, sp, MARBLE, Tmarble(), false);
    const double j0 = s < 0 ? m - rO - 0.35 : m + r;
    const double j1 = s < 0 ? m - r : m + rO + 0.35;
    panel(out, f, j0, j1, 0.05, -drop, sp, CARVE, Tmarble());
    for (int k = 0; k < 4; k++) colonnette(out, f, m + s * (r + 0.25 + k * 0.47), 0.15, 0.7, sp - 0.55, 0.17, MARBLE, Tmarble());
    slab(out, f, j0, j1, 0.05, 0.38, -drop, 0.7, MARBLE, Tmarble(), true);
    slab(out, f, std::min(a, j0) - 0.05, std::max(c, j1) + 0.05, 0.05, 0.45, sp - 0.55, sp, CARVE, Tmarble(), true, false, true);
  }
  slab(out, f, m - r - 0.4, m + r + 0.4, -0.35, 0.7, -drop, sill + 0.16, MARBLE, Tmarble(), true);
}

// mills.ts:308
inline void plainWall(MeshBuilder& out, const Fr& f, double y1, double drop, double inset, const Rgb& c, bool windows) {
  panel(out, f, 0, f.L, -inset, -drop, y1, c, Tbrick());
  if (!windows) return;
  const double n = std::max(1.0, jsRound(f.L / 3.2));
  const double b = f.L / n;
  for (int k = 0; k < 8; k++) {
    const double y = BC + 0.7 + k * 3.8;
    if (y + 2 > y1 - 1.5) break;
    for (int i = 0; i < n; i++) panel(out, f, i * b + b / 2 - 0.65, i * b + b / 2 + 0.65, 0.03, y, y + 2.0, GLASS);
  }
}

// mills.ts:320
inline void millsBuilding(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> ring0 = lmt9::simplifyRing(ringOf(fit), 0.5);
  const int N = (int)ring0.size();
  auto len = [&](int i) { return frameOf(ring0[(i + N) % N], ring0[(i + 1 + N) % N]).L; };
  int bush = 0;
  for (int i = 1; i < N; i++) if (len(i) > len(bush)) bush = i;
  const int prev = (bush - 1 + N) % N;
  const int next = (bush + 1) % N;
  const int mont = len(prev) >= len(next) ? prev : next;
  const int east = mont == prev ? next : prev;
  const Fr FB = frameOf(ring0[bush], ring0[next]);
  const Fr FM = frameOf(ring0[mont], ring0[(mont + 1) % N]);
  // mills.ts:336
  const bool montFirst = mont == prev;
  const P2 corner = pt(FB, montFirst ? FB.L : 0, 2);
  const P2 door = pt(FM, FM.L / 2, 2);
  const double drop = fit.groundAt ? std::max(0.0, std::min(6.0, fit.groundAt(corner.x, corner.z))) : 0;
  const double sill = fit.groundAt ? std::max(0.0, std::min(1.2, fit.groundAt(door.x, door.z) - drop)) : 0;
  const size_t v0 = out.positions.size();

  // mills.ts:344
  const Ends bushEnds{montFirst, !montFirst, false, false};
  const Ends montEnds{false, false, !montFirst, montFirst};
  millsFront(out, FB, bushEnds, false, drop, 0);
  millsFront(out, FM, montEnds, true, drop, sill);
  for (int i = 0; i < N; i++) {
    if (i == bush || i == mont) continue;
    const Fr f = frameOf(ring0[i], ring0[(i + 1) % N]);
    if (i == east) plainWall(out, f, ROOF_Y, drop, 0.23, BRICK, false);
    else plainWall(out, f, PARAPET, drop, 0, BRICK, f.L > 4);
  }
  capPolygon(out, ring0, ROOF_Y, ROOF, Tbrick());

  // mills.ts:358
  double dMax = 0;
  for (const P2& p : ring0) dMax = jsMax(dMax, -((p.x - FB.ox) * FB.nx + (p.z - FB.oz) * FB.nz));
  const double uc = FB.L * 0.45;
  const double dc = dMax * 0.5;
  slab(out, FB, uc - 5, uc + 5, -dc - 3, -dc + 3, ROOF_Y, ROOF_Y + 2.8, BRICK, Tbrick(), true, true);
  const P2 fp = pt(FB, uc, -dc);
  prism(out, fp.x, fp.z, ROOF_Y + 2.8, ROOF_Y + 14, 0.09, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);

  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

// mills.ts:372
constexpr double E = 0.05;

// mills.ts:374
inline void towerFace(MeshBuilder& out, const Fr& f, const Ends& ends, bool shortEnd, double H, double drop) {
  const double L = f.L;
  const double n = shortEnd ? 3 : std::max(2.0, jsRound(L / 4.4));
  const double b = L / n;
  const double pitch = (H - 4 - BC) / 20;
  auto top = [&](double k) { return BC + (k - 2) * pitch; };
  const double pw = std::min(1.1, b * 0.25);
  const double r = (b - pw) / 2;
  const double crown = top(21) - 0.35;
  const double spring = crown - r;
  auto mid = [&](double i) { return (i + 0.5) * b; };
  auto cols = [&](double hw) { Cols c; for (int i = 0; i < n; i++) c.push_back({mid(i) - hw, mid(i) + hw}); return c; };
  auto pairs = [&](double hw) {
    Cols c;
    for (int i = 0; i < n; i++) { c.push_back({mid(i) - b * 0.22 - hw, mid(i) - b * 0.22 + hw}); c.push_back({mid(i) + b * 0.22 - hw, mid(i) + b * 0.22 + hw}); }
    return c;
  };

  panel(out, f, 0, L, -0.75, -drop, top(22), GLASS);
  // mills.ts:390
  punched(out, f, 0, L, 0.1, -drop, B, {{0.4, G - 0.5, cols(b / 2 - 0.65)}, {G + 0.9, B - 0.8, cols(std::min(0.95, b * 0.21))}}, MARBLE, Tmarble());
  band(out, f, ends, -0.2, 0.25, -drop, 0.45, MARBLE, Tmarble());
  for (const Col& q : cols(std::min(0.95, b * 0.21))) slab(out, f, q[0] - 0.15, q[1] + 0.15, 0.1, 0.27, G + 0.75, G + 0.9, MARBLE, Tmarble());
  if (shortEnd) {
    const double m = mid(1);
    for (double s : {-1.0, 1.0}) {
      const double u = m + s * (b / 2);
      slab(out, f, u - 0.45, u + 0.45, 0.1, 0.32, -drop, G, MARBLE, Tmarble(), false);
      slab(out, f, u - 0.6, u + 0.6, 0.1, 0.42, G - 0.55, G, CARVE, Tmarble(), true, false, true);
    }
    slab(out, f, m - b / 2 + 0.45, m + b / 2 - 0.45, 0.1, 0.25, G - 1.4, G - 0.5, MARBLE, Tmarble(), true, false, true);
    slab(out, f, m - 1.1, m + 1.1, 0.1, 0.6, -drop, 0.16, MARBLE, Tmarble(), true);
  }
  band(out, f, ends, -0.5, 0.65 + E, B + E, BC + E, MARBLE, Tmarble());

  // mills.ts:406
  punched(out, f, 0, L, 0, BC + E, top(3), {{BC + 0.75, top(3) - 0.45, cols(b / 2 - 0.8)}}, TOWER_BRICK, Tbrick());
  band(out, f, ends, -0.5, 0.2 + E, top(3), top(3) + 0.4, FRIEZE, Tterra());

  // mills.ts:410
  const double y0 = top(3) + 0.4;
  for (int k = 4; k <= 19; k++) panel(out, f, 0, L, -0.3, top(k) - 0.3, top(k) + 0.85, DEEP, Tbrick());
  for (int i = 0; i < n; i++) {
    const double m = mid(i);
    panel(out, f, m - 0.18, m + 0.18, -0.22, y0, spring + r * 0.7, TOWER_BRICK, Tbrick());
    archHead(out, f, m, r, b / 2, spring, top(21), 0, TOWER_BRICK, Tbrick(), 5);
  }
  for (int i = 0; i <= n; i++) {
    const bool end = i == 0 || i == n;
    const double half = end ? pw * 0.7 : pw / 2;
    const double a = std::max(i == 0 && ends.cut0 ? 0.76 : 0, i * b - half);
    const double c = std::min(i == n && ends.cut1 ? L - 0.76 : L, i * b + half);
    if (c > a + 0.05) slab(out, f, a, c, -0.75, 0, y0, spring, TOWER_BRICK, Tbrick(), false);
  }

  // mills.ts:427
  band(out, f, ends, -0.5, 0.15 + E, top(21), top(21) + 0.8, FRIEZE, Tterra());
  punched(out, f, 0, L, 0, top(21) + 0.8, top(22), {{top(21) + 1.3, top(22) - 0.5, pairs(0.5)}}, TOWER_BRICK, Tbrick());
  band(out, f, ends, -0.5, 0.3 + E, top(22), top(22) + 0.8, TRIM, Tterra());
  for (double u = 0.8; u < L - 0.5; u += 1.45) slab(out, f, u - 0.13, u + 0.13, 0.3 + E, 1.05, top(22) + 0.3, top(22) + 0.8, TRIM, Tterra(), false, false, true);
  band(out, f, ends, -0.5, 1.2 + E, top(22) + 0.8, top(22) + 1.65, TRIM, Tterra());
  band(out, f, ends, -0.45, 0.02, top(22) + 1.65, top(22) + 2.6, TOWER_BRICK, Tbrick(), true);
}

// mills.ts:435
inline void millsTower(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> ring0 = lmt9::simplifyRing(ringOf(fit), 0.5);
  const int N = (int)ring0.size();
  const double H = (fit.height == 0 || std::isnan(fit.height)) ? 92 : fit.height;
  std::vector<Fr> frames;
  for (int i = 0; i < N; i++) frames.push_back(frameOf(ring0[i], ring0[(i + 1) % N]));
  double longest = -INFINITY;
  for (const Fr& f : frames) longest = jsMax(longest, f.L);
  std::vector<bool> shortE;
  for (const Fr& f : frames) shortE.push_back(f.L < longest * 0.6);
  double drop = 0;
  if (fit.groundAt) {
    auto at = [&](const Fr& f, double u) { const P2 p = pt(f, u, 1.5); return fit.groundAt(p.x, p.z); };
    std::vector<Fr> ends;
    for (int i = 0; i < N; i++) if (shortE[i]) ends.push_back(frames[i]);
    std::stable_sort(ends.begin(), ends.end(), [&](const Fr& p, const Fr& q) { return at(p, p.L / 2) - at(q, q.L / 2) < 0; });
    drop = !ends.empty() ? std::max(0.0, std::min(6.0, std::max(at(ends[0], 0), at(ends[0], ends[0].L)))) : 0;
  }
  const size_t v0 = out.positions.size();
  for (int i = 0; i < N; i++) {
    const Fr& f = frames[i];
    const Ends ends = shortE[i] ? Ends{true, true, false, false} : Ends{false, false, true, true};
    towerFace(out, f, ends, shortE[i], H, drop);
  }
  capPolygon(out, ring0, H - 4 + 1.55, ROOF, Tbrick());
  P2 c{0, 0};
  for (const P2& p : ring0) c = {c.x + p.x / N, c.z + p.z / N};
  prism(out, c.x, c.z, H - 4 + 1.55, H + 6, 0.08, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);
  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

}  // namespace mills_ts
}  // namespace spb
}  // namespace geo
