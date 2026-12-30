// lmT16: sf/ec4-podium.ts (ec4Podium; the shared norm/outward/orientedBox/walls come from sf_ec4_helpers.hpp), sf/federal-building.ts (federalBuilding).
// sign() is a documented no-op (signage side channel). Line-by-line; `// file.ts:N` tags. Names live in geo::lmt16::b_ts. Every helper call is qualified.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "sf_ec4_helpers.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt16 {
namespace b_ts {

// ec4-podium.ts:11
inline const Ring FOOT = {
  {-46.8, 13.7}, {-42.3, -15.2}, {-19, -11.5}, {-17.1, -23.8},
  {47.1, -13.8}, {41.1, -8.1}, {47.2, -1.5}, {19.9, 24.1},
};
inline constexpr int PLAZA_EDGE = 6;
inline constexpr double CORE_X = -12, CORE_Z = 8, CORE_R = 7.4;
inline const Rgb CONCRETE{0.8, 0.77, 0.71};
inline const Rgb CONCRETE_DARK{0.66, 0.63, 0.58};
inline const Rgb PAVING{0.74, 0.71, 0.66};
inline const Rgb GLASS{0.2, 0.25, 0.28};
inline const Rgb SHOP{0.3, 0.33, 0.33};
inline const Rgb HEDGE{0.26, 0.4, 0.2};
inline const Rgb SHRUB{0.33, 0.47, 0.24};
inline const Rgb STEEL{0.24, 0.25, 0.27};
inline const Rgb RAIL_GLASS{0.72, 0.84, 0.84};

// ec4-podium.ts:35 inset
inline Ring ec4Inset(const Ring& ring, double d) {
  const int n = (int)ring.size();
  Ring res;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i];
    const P2 a = ring[(i - 1 + n) % n], b = ring[(i + 1) % n];
    const P2 n1 = sf_ec4_ts::norm(-(p.z - a.z), p.x - a.x), n2 = sf_ec4_ts::norm(-(b.z - p.z), b.x - p.x);
    const double mx = n1.x + n2.x, mz = n1.z + n2.z;
    const double k = d / jsMax(0.35, (mx * n1.x + mz * n1.z));
    res.push_back({p.x + mx * k, p.z + mz * k});
  }
  return res;
}

// ec4-podium.ts:61 soffit
inline void ec4Soffit(MeshBuilder& out, const Ring& outer, const Ring& inner, double y, const Rgb& c, double tag) {
  for (size_t i = 0; i < outer.size(); i++) {
    const size_t j = (i + 1) % outer.size();
    const P2 a{(outer[i].x + inner[i].x) / 2, (outer[i].z + inner[i].z) / 2}, b{(outer[j].x + inner[j].x) / 2, (outer[j].z + inner[j].z) / 2};
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double depth = jsHypot({outer[i].x - inner[i].x, outer[i].z - inner[i].z});
    const P2 u = sf_ec4_ts::norm(b.x - a.x, b.z - a.z);
    sf_ec4_ts::orientedBox(out, (a.x + b.x) / 2, y + 0.12, (a.z + b.z) / 2, L / 2 + depth / 2, 0.12, depth / 2 + 0.05, u.x, u.z, c, tag);
  }
}

// ec4-podium.ts:80 onEdge
inline void ec4OnEdge(MeshBuilder& out, const Ring& ring, int i, double t, double off, double w, double d, double y0, double y1, const Rgb& c, double tag) {
  const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = sf_ec4_ts::outward(ring, i);
  const double tx = b.x - a.x, tz = b.z - a.z, L = jsOr1(jsHypot({tx, tz})), ux = tx / L, uz = tz / L;
  const double cx = a.x + tx * t + o.x * off, cz = a.z + tz * t + o.z * off;
  sf_ec4_ts::orientedBox(out, cx, (y0 + y1) / 2, cz, w / 2, (y1 - y0) / 2, d / 2, ux, uz, c, tag);
}

// ec4-podium.ts:104 piers
inline void ec4Piers(MeshBuilder& out, const Ring& ring, double pitch, double y0, double y1, double size, const Rgb& c, double tag, const std::function<bool(int)>& skip = nullptr) {
  for (int i = 0; i < (int)ring.size(); i++) {
    if (skip && skip(i)) continue;
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = jsMax(1, jsRound(L / pitch));
    for (int k = 0; k <= n; k++) ec4OnEdge(out, ring, i, k / n, size / 2 - 0.05, size, size, y0, y1, c, tag);
  }
}

// ec4-podium.ts:113 planters
inline void ec4Planters(MeshBuilder& out, const Ring& ring, double y, double tag) {
  for (int i = 0; i < (int)ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 3) continue;
    ec4OnEdge(out, ring, i, 0.5, -0.6, L - 1.2, 1.2, y, y + 0.95, CONCRETE, tag);
    ec4OnEdge(out, ring, i, 0.5, -0.6, L - 1.6, 0.9, y + 0.95, y + 1.35, HEDGE, 0);
    const double n = std::floor(L / 4.5);
    for (int k = 1; k < n; k++) ec4OnEdge(out, ring, i, k / n, -0.6, 1.3, 1.0, y + 1.2, y + 2.1 + ((k * 7) % 3) * 0.25, SHRUB, 0);
  }
}

// ec4-podium.ts:124
inline void ec4Podium(MeshBuilder& out, const Fit&) {
  const double conc = surfaceTag("concrete"), glass = surfaceTag("glass");
  const double T1 = 5.2, T2 = 10.4, T3 = 14.4, TOP = 16.2;
  const Ring r1 = FOOT, r2 = ec4Inset(FOOT, 3.6), r3 = ec4Inset(FOOT, 7.4), roof = ec4Inset(FOOT, 5.4);

  sf_ec4_ts::walls(out, ec4Inset(r1, 0.9), 0, T1 - 1.3, SHOP, glass);
  sf_ec4_ts::walls(out, r1, T1 - 1.3, T1, CONCRETE, conc);
  ec4Piers(out, r1, 6.5, 0, T1 - 1.3, 0.9, CONCRETE, conc, [](int i) { return i == PLAZA_EDGE; });
  ec4Soffit(out, r1, ec4Inset(r1, 0.9), T1 - 1.3, CONCRETE_DARK, conc);
  capPolygon(out, r1, T1, PAVING, conc);
  ec4Planters(out, r1, T1, conc);

  sf_ec4_ts::walls(out, r2, T1, T1 + 0.8, CONCRETE, conc);
  sf_ec4_ts::walls(out, r2, T1 + 0.8, T2 - 1.0, GLASS, glass);
  sf_ec4_ts::walls(out, r2, T2 - 1.0, T2, CONCRETE, conc);
  ec4Piers(out, r2, 3, T1 + 0.8, T2 - 1.0, 0.2, CONCRETE_DARK, conc);
  capPolygon(out, r2, T2, PAVING, conc);
  ec4Planters(out, r2, T2, conc);

  sf_ec4_ts::walls(out, r3, T2, T3, GLASS, glass);
  ec4Piers(out, r3, 5, T2, T3, 0.45, CONCRETE, conc);
  ec4Soffit(out, roof, r3, T3, CONCRETE_DARK, conc);
  sf_ec4_ts::walls(out, roof, T3, TOP, CONCRETE, conc);
  capPolygon(out, roof, TOP, CONCRETE_DARK, conc);
  sf_ec4_ts::walls(out, ec4Inset(roof, -0.05), T3 + 0.55, T3 + 0.62, CONCRETE_DARK, conc);

  prism(out, CORE_X, CORE_Z, 0, 24, CORE_R, 20, CONCRETE, conc);
  for (double y = 3.6; y < 24; y += 3.6) prism(out, CORE_X, CORE_Z, y - 0.18, y, CORE_R + 0.12, 20, CONCRETE_DARK, conc);
  for (int k = 0; k < 6; k++) {
    const double a = ((double)k / 6) * M_PI * 2 + 0.3;
    box(out, CORE_X + jsCos(a) * (CORE_R + 0.02), 18, CORE_Z + jsSin(a) * (CORE_R + 0.02), 0.25, 5.5, 0.25, GLASS, glass);
  }

  const P2 a = FOOT[PLAZA_EDGE], b = FOOT[(PLAZA_EDGE + 1) % FOOT.size()];
  const P2 n = sf_ec4_ts::outward(FOOT, PLAZA_EDGE), t = sf_ec4_ts::norm(b.x - a.x, b.z - a.z);
  const P2 M{(a.x + b.x) / 2, (a.z + b.z) / 2};
  const P2 landing{M.x + n.x * 1.8, M.z + n.z * 1.8};
  sf_ec4_ts::orientedBox(out, landing.x, T1 - 0.3, landing.z, 3.2, 0.3, 1.8, t.x, t.z, CONCRETE, conc);
  const P2 C{M.x + n.x * 7.5, M.z + n.z * 7.5};
  const double R = 5.6, STEPS = 30;
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < STEPS; i++) {
      const double th = 0.32 + (i / (STEPS - 1)) * 1.9;
      const P2 dir{-n.x * jsCos(th) + s * t.x * jsSin(th), -n.z * jsCos(th) + s * t.z * jsSin(th)};
      const double y = T1 - 0.18 - (i + 1) * (T1 - 0.18) / STEPS;
      const double px = C.x + dir.x * R, pz = C.z + dir.z * R;
      sf_ec4_ts::orientedBox(out, px, y + 0.09, pz, 0.24, 0.09, 1.2, -dir.z, dir.x, CONCRETE, conc);
      sf_ec4_ts::orientedBox(out, px, jsMax(0.2, y - 0.25), pz, 0.24, jsMin(0.35, y), 0.9, -dir.z, dir.x, CONCRETE_DARK, conc);
      for (double e : {-1.25, 1.25}) {
        const double gx = C.x + dir.x * (R + e), gz = C.z + dir.z * (R + e);
        sf_ec4_ts::orientedBox(out, gx, y + 0.18 + 0.5, gz, 0.2, 0.5, 0.025, -dir.z, dir.x, RAIL_GLASS, glass);
        sf_ec4_ts::orientedBox(out, gx, y + 0.18 + 1.02, gz, 0.2, 0.025, 0.04, -dir.z, dir.x, STEEL, surfaceTag("metal"));
      }
    }
  }
  {  // ec4-podium.ts:189
    SignSpec ss; ss.type = "flat"; ss.text = "HARBOR VIEW"; ss.h = 0.55; ss.face = "grotesque"; ss.colour = Rgb{0.22, 0.2, 0.18}; ss.lit = "none";
    SignPlace w; w.ring = ec4Inset(FOOT, 3.6); w.edge = PLAZA_EDGE; w.y = T2 - 0.5; w.along = 0.3;
    sign(out, ss, w);
  }
  {  // ec4-podium.ts:191
    SignSpec ss; ss.type = "flat"; ss.text = "SENS RESTAURANT"; ss.h = 0.6; ss.face = "grotesque"; ss.colour = Rgb{0.35, 0.3, 0.26}; ss.lit = "none";
    SignPlace w; w.ring = ec4Inset(FOOT, 5.4); w.edge = PLAZA_EDGE; w.y = T3 + 1.1; w.along = 0.5;
    sign(out, ss, w);
  }

  const P2 G{C.x + n.x * 7.5, C.z + n.z * 7.5};
  const double SPAN = 5.5, RISE = 6.2;
  bool havePrev = false;
  V3 prev{0, 0, 0};
  for (int k = 0; k <= 20; k++) {
    const double u = -1 + (2.0 * k) / 20;
    const V3 cur{G.x + t.x * SPAN * u, RISE * std::sqrt(jsMax(0, 1 - u * u)), G.z + t.z * SPAN * u};
    if (havePrev) beam(out, prev, cur, 0.14, STEEL);
    prev = cur; havePrev = true;
  }
  sf_ec4_ts::orientedBox(out, G.x, RISE - 1.25, G.z, SPAN * 0.62, 0.42, 0.06, t.x, t.z, STEEL, surfaceTag("metal"));
  const double heading = jsAtan2(n.x, n.z);  // ec4-podium.ts:204
  for (const double s : {1.0, -1.0}) {  // ec4-podium.ts:205
    SignSpec ss; ss.type = "flat"; ss.text = "EMBARCADERO CENTER"; ss.h = 0.36; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.96, 0.95, 0.9}; ss.lit = "none";
    sign(out, ss, signPoint(G.x + n.x * 0.08 * s, RISE - 1.25, G.z + n.z * 0.08 * s, s > 0 ? heading : heading + SIGN_PI));
  }
}

// federal-building.ts:9
inline constexpr double UC = -50, VC = 55;
inline V3 P3f(double u, double y, double v) { return {u - UC, y, -(v - VC)}; }
inline const Rgb MESH{0.7, 0.67, 0.61}, MESH_PROUD{0.76, 0.73, 0.67}, PANEL{0.82, 0.8, 0.75}, SLOT{0.13, 0.14, 0.15}, DARK{0.07, 0.08, 0.09};
inline const Rgb F_GLASS{0.24, 0.3, 0.33}, TEAL{0.2, 0.42, 0.4}, F_CONCRETE{0.6, 0.6, 0.58}, F_STEEL{0.24, 0.25, 0.27}, WHITE{0.84, 0.84, 0.82}, F_ROOF{0.34, 0.34, 0.33};

// federal-building.ts:25
inline double topF(double u) {
  const double t = jsMax(0, jsMin(1, (u + 110) / 110));
  return 63 + 4 * t + 10 * std::pow(jsMax(0, (u + 40) / 40), 1.6);
}

// federal-building.ts:30
inline void federalBuilding(MeshBuilder& out, const Fit&) {
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass"), conc = surfaceTag("concrete");
  const double skin = conc;
  const auto quad = [&](const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& colour, double tag, bool both = true) {
    const V3 pa = P3f(a[0], a[1], a[2]), pb = P3f(b[0], b[1], b[2]), pc = P3f(c[0], c[1], c[2]), pd = P3f(d[0], d[1], d[2]);
    const double e1[3] = {pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]}, e2[3] = {pd[0] - pa[0], pd[1] - pa[1], pd[2] - pa[2]};
    V3 n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    if (both && n[1] < 0) n = {-n[0], -n[1], -n[2]};
    out.quad({{pa, pb, pc, pd}}, n, UVQ, colour, tag);
  };
  const auto B = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& colour, double tag) {
    const V3 c = P3f((u0 + u1) / 2, (y0 + y1) / 2, (v0 + v1) / 2);
    box(out, c[0], c[1], c[2], std::fabs(u1 - u0) / 2, std::fabs(y1 - y0) / 2, std::fabs(v1 - v0) / 2, colour, tag);
  };
  const auto S = [&](const V3& a, const V3& b, double w, double h, const Rgb& colour, double tag) { strut(out, P3f(a[0], a[1], a[2]), P3f(b[0], b[1], b[2]), w, h, colour, tag); };

  const double U0 = -110, U1 = 0, V0 = 0, V1 = 22, BASE = 9, ROOFY = 60;
  B(U0 + 2, U1 - 3, V0 + 2, V1 - 2.5, 0, BASE, F_GLASS, glass);
  B(U0, U1, V0, V1 - 5, BASE, ROOFY, MESH, skin);
  B(U0, -57, V1 - 5, V1, BASE, ROOFY, MESH, skin);
  B(-45, U1, V1 - 5, V1, BASE, ROOFY, MESH, skin);
  B(-57, -45, V1 - 5, V1, BASE, 36, MESH, skin);
  B(-57, -45, V1 - 5, V1, 47, ROOFY, MESH, skin);
  quad({U0, ROOFY + 0.02, V0}, {U1, ROOFY + 0.02, V0}, {U1, ROOFY + 0.02, V1}, {U0, ROOFY + 0.02, V1}, F_ROOF, conc, false);

  const double OPEN_u0 = -57, OPEN_u1 = -45, OPEN_y0 = 36, OPEN_y1 = 47;
  const double LIGHT_u0 = -76, LIGHT_u1 = -60;
  const double FOLD_TOP = -36, FOLD_BOT = -45;
  const auto fold = [&](double y) -> double { return FOLD_BOT + (FOLD_TOP - FOLD_BOT) * (y - OPEN_y1) / (topF(FOLD_TOP) - OPEN_y1); };
  const double FACE = V1 + 0.05;
  for (double u = U0; u < U1 - 0.01; u += 2) {
    const double u1 = jsMin(U1, u + 2);
    const bool inOpen = u1 > OPEN_u0 + 0.01 && u < OPEN_u1 - 0.01;
    std::vector<std::array<double, 2>> spans;
    if (inOpen) spans = {{BASE, OPEN_y0}, {OPEN_y1, topF(u)}};
    else spans = {{BASE, topF(u)}};
    for (const auto& sp : spans) {
      const double y0 = sp[0], y1 = sp[1];
      const double t1 = y1 == topF(u) ? topF(u1) : y1;
      const double proud = u >= FOLD_BOT && y0 >= OPEN_y1 - 0.01 ? 1.2 : 0;
      quad({u, y0, FACE + proud}, {u1, y0, FACE + proud}, {u1, t1, FACE + proud}, {u, y1, FACE + proud}, proud != 0 ? MESH_PROUD : MESH, skin, false);
    }
  }
  for (double u = U0 + 4; u < U1; u += 8) {
    const double h = topF(u);
    if (h < ROOFY + 1.5) continue;
    S({u, ROOFY, V1 - 6}, {u, h - 0.5, V1 - 0.2}, 0.25, 0.25, F_STEEL, metal);
    S({u, ROOFY, V1 - 0.3}, {u + 4, h - 0.5, V1 - 0.3}, 0.18, 0.18, F_STEEL, metal);
  }
  for (double u = U0 + 2; u < U1 - 1; u += 6) {
    const double h = ROOFY + (topF(u) - ROOFY) * 0.55 + 2.5;
    S({u, ROOFY, V0 + 0.3}, {u, h, V0 + 0.3}, 0.18, 0.18, F_STEEL, metal);
    S({u, ROOFY, V0 + 0.3}, {jsMin(U1 - 1, u + 6), h, V0 + 0.3}, 0.12, 0.12, F_STEEL, metal);
    S({u, h, V0 + 0.3}, {u, h, V0 + 8}, 0.14, 0.14, F_STEEL, metal);
  }
  S({U0 + 2, ROOFY + 2.5 + (topF(U0 + 2) - ROOFY) * 0.55, V0 + 0.3}, {U1 - 4, ROOFY + 2.5 + (topF(U1 - 4) - ROOFY) * 0.55, V0 + 0.3}, 0.22, 0.22, F_STEEL, metal);
  quad({-10, topF(-10), V1 + 0.1}, {U1 + 5, topF(U1) + 1.5, V1 + 0.1}, {U1 + 5, topF(U1) + 1.5, V0 - 0.1}, {-10, topF(-10) - 2, V0 - 0.1}, MESH_PROUD, skin);
  B(U1 - 3, U1 + 4, V0 + 2, V1 - 2, topF(U1) - 10, topF(U1) - 1, F_GLASS, glass);
  for (double v : {V0 + 2, V1 - 2}) S({U1 + 4, topF(U1) - 10, v}, {U1 + 5, topF(U1) + 1.5, v}, 0.2, 0.2, F_STEEL, metal);

  quad({LIGHT_u0, BASE + 4, FACE + 0.12}, {LIGHT_u1, BASE + 4, FACE + 0.12}, {LIGHT_u1, topF(LIGHT_u1), FACE + 0.12}, {LIGHT_u0, topF(LIGHT_u0), FACE + 0.12}, PANEL, skin, false);
  const double wu = (LIGHT_u0 + LIGHT_u1) / 2 - 1.5;
  for (double y : {17.0, 29.0, 40.0, 51.0}) {
    B(wu - 2.3, wu + 2.3, FACE, FACE + 1.6, y, y + 4.4, {0.9, 0.9, 0.88}, metal);
    B(wu - 1.7, wu + 1.7, FACE + 1.6, FACE + 1.68, y + 0.6, y + 3.8, {0.2, 0.26, 0.3}, glass);
  }

  B(OPEN_u0, OPEN_u1, V1 - 5, V1 - 4.9, OPEN_y0, OPEN_y1, DARK, 0);
  for (double u : {OPEN_u0, OPEN_u1}) B(u - 0.1, u + 0.1, V1 - 5, FACE, OPEN_y0, OPEN_y1, {0.16, 0.17, 0.18}, 0);
  B(OPEN_u0, OPEN_u1, V1 - 5, FACE + 0.6, OPEN_y0 - 0.4, OPEN_y0, F_CONCRETE, conc);
  B(OPEN_u0, OPEN_u1, V1 - 5, FACE, OPEN_y1 - 0.5, OPEN_y1, {0.2, 0.2, 0.21}, 0);
  B(OPEN_u0, OPEN_u1, FACE + 0.5, FACE + 0.6, OPEN_y0, OPEN_y0 + 1.1, F_STEEL, metal);
  for (double y = OPEN_y1; y < topF(FOLD_TOP) - 0.01; y += 2) {
    const double y1 = jsMin(topF(FOLD_TOP), y + 2);
    quad({fold(y) - 1.4, y, FACE + 0.15}, {fold(y), y, FACE + 0.15}, {fold(y1), y1, FACE + 0.15}, {fold(y1) - 1.4, y1, FACE + 0.15}, DARK, 0, false);
    quad({fold(y), y, FACE}, {fold(y), y, FACE + 1.25}, {fold(y1), y1, FACE + 1.25}, {fold(y1), y1, FACE}, MESH_PROUD, skin);
  }
  S({fold(OPEN_y1) - 0.7, OPEN_y1, FACE + 0.6}, {fold(topF(FOLD_TOP) - 3) - 0.7, topF(FOLD_TOP) - 3, FACE + 0.6}, 0.35, 0.35, {0.05, 0.05, 0.06}, 0);

  double seed = 90;
  const auto rnd = [&]() -> double { seed = (double)(toInt32(seed * 1103515245 + 12345) & 0x7fffffff); return std::fmod(seed, 10000) / 10000; };
  for (double y = BASE + 3; y < 62; y += 3.6) {
    double u = U0 + 1 + rnd() * 3;
    while (u < U1 - 2) {
      const double len = 3 + rnd() * 11;
      const double u1 = jsMin(U1 - 1.5, u + len);
      const auto clear = [&](double a, double b) -> bool { return b <= LIGHT_u0 - 0.5 || a >= LIGHT_u1 + 0.5; };
      const bool nearOpen = y > OPEN_y0 - 2 && y < OPEN_y1 + 1 && u1 > OPEN_u0 - 1 && u < OPEN_u1 + 1;
      if (rnd() < 0.62 && clear(u, u1) && !nearOpen && y + 1 < topF(u) - 2) {
        const double proud = u >= FOLD_BOT && y >= OPEN_y1 ? 1.2 : 0;
        B(u, u1, FACE + proud, FACE + proud + 0.08, y, y + 0.9 + rnd() * 0.5, SLOT, 0);
      }
      u = u1 + 1.5 + rnd() * 5;
    }
  }

  const Rgb BACK{0.17, 0.23, 0.23};
  quad({U1, BASE, V0 - 0.05}, {U0, BASE, V0 - 0.05}, {U0, ROOFY, V0 - 0.05}, {U1, ROOFY, V0 - 0.05}, BACK, 0, false);
  B(-66, -54, V0 - 0.12, V0 - 0.06, 26, 46, {0.12, 0.15, 0.16}, 0);
  for (double y = BASE + 3.6; y < ROOFY; y += 3.6) B(U0, U1, V0 - 1.3, V0 - 0.05, y - 0.12, y, {0.5, 0.52, 0.52}, metal);
  for (double u = U0 + 1.2; u < U1; u += 2.4) B(u - 0.05, u + 0.05, V0 - 1.3, V0 - 0.05, BASE, ROOFY, {0.55, 0.6, 0.6}, glass);
  B(U0 - 0.2, U0, V0 + 1, V1 - 1, 0, topF(U0) - 1, TEAL, glass);
  for (double y = 3.6; y < topF(U0) - 1; y += 3.6) B(U0 - 0.3, U0, V0 + 1, V1 - 1, y, y + 0.15, {0.15, 0.2, 0.2}, metal);

  quad({U0 + 6, BASE + 4, V1}, {U1 - 6, BASE + 4, V1}, {U1 - 6, BASE - 1, V1 + 6}, {U0 + 6, BASE - 1, V1 + 6}, {0.46, 0.46, 0.45}, metal);
  for (double u = U0 + 8; u < U1 - 6; u += 12) S({u, 0, V1 + 5.5}, {u, BASE - 1, V1 + 5.5}, 0.2, 0.2, F_STEEL, metal);
  B(U1 + 1.4, U1 + 1.6, V0 - 3, V1 + 4, 0, 7, {0.32, 0.4, 0.44}, glass);
  for (double v = V0 - 3; v <= V1 + 4; v += 2.5) B(U1 + 1.35, U1 + 1.65, v - 0.05, v + 0.05, 0, 7, F_STEEL, metal);
  B(U1 + 1.2, U1 + 1.8, V0 - 3, V1 + 4, 7, 7.3, F_STEEL, metal);
  S({U1 + 5.5, 0, V1 + 1}, {U1 - 1, 15, V1 - 4}, 2.2, 1.6, {0.66, 0.66, 0.64}, conc);
  S({U1 + 5.5, 0, V1 + 1}, {U1 + 2.5, 6, V1 + 4.5}, 1.4, 1.2, {0.62, 0.62, 0.6}, conc);

  B(U1 + 4, U1 + 7.5, 30, 96, 0, 4.4, F_CONCRETE, conc);
  const Rgb CAN{0.36, 0.35, 0.33};
  const auto ridge = [&](double v) -> V3 { return {U1 - 9 - (v - 28) * 0.05, 17 - (v - 28) * 0.11, v}; };
  const auto east = [&](double v) -> V3 { return {U1 + 6, 4.6 + (std::fmod(jsRound(v) / 12, 2)) * 1.2, v}; };
  const auto west = [&](double v) -> V3 { return {U1 - 34, 1.2 + (std::fmod(jsRound(v) / 12, 2)) * 3.5, v}; };
  for (double v = 28; v < 94; v += 11) {
    const double v1 = v + 11;
    const double crease = std::fmod((v - 28) / 11, 2) == 0 ? 1.5 : -1.5;
    const V3 r0 = ridge(v), r1 = ridge(v1);
    const V3 e0 = east(v), e1 = east(v1), w0 = west(v), w1 = west(v1);
    const V3 em{(r0[0] + e0[0]) / 2, (r0[1] + e0[1]) / 2 + crease, v + 5.5};
    const V3 wm{(r0[0] + w0[0]) / 2, (r0[1] + w0[1]) / 2 - crease, v + 5.5};
    quad(r0, e0, em, em, CAN, conc); quad(e0, e1, em, em, CAN, conc); quad(e1, r1, em, em, CAN, conc); quad(r1, r0, em, em, CAN, conc);
    quad(r0, w0, wm, wm, CAN, conc); quad(w0, w1, wm, wm, CAN, conc); quad(w1, r1, wm, wm, CAN, conc); quad(r1, r0, wm, wm, CAN, conc);
    S({r0[0], 0, v}, r0, 0.3, 0.3, F_STEEL, metal);
    S({r0[0] - 6, 0, v + 5}, {r0[0], r0[1] - 0.5, v}, 0.2, 0.2, F_STEEL, metal);
    S({r0[0] + 6, 4.4, v + 5}, {r0[0], r0[1] - 0.5, v}, 0.2, 0.2, F_STEEL, metal);
  }
  const V3 re = ridge(94), ee = east(94), we = west(94);
  const V3 rb{re[0], 0, 94};
  const std::array<std::array<V3, 2>, 6> pairs = {{{re, ee}, {re, we}, {ee, we}, {rb, re}, {rb, ee}, {rb, we}}};
  for (const auto& ab : pairs) S(ab[0], ab[1], 0.25, 0.25, F_STEEL, metal);
  B(-21, -2, 80, 100, 0, 4.6, F_GLASS, glass);
  B(-21.4, -1.6, 79.6, 100.4, 4.6, 5.1, {0.3, 0.3, 0.3}, metal);
  B(-21.6, U1 + 7.5, 100, 102, 0, 4.4, F_CONCRETE, conc);
  B(-2, U1 + 4, 80, 100, 0, 4.4, F_CONCRETE, conc);

  const double Au0 = -101, Au1 = -68, Av0 = 30, Av1 = 100, Ah = 18;
  B(Au0, Au1, Av0, Av1, 0, Ah, WHITE, conc);
  quad({Au0, Ah + 0.02, Av0}, {Au1, Ah + 0.02, Av0}, {Au1, Ah + 0.02, Av1}, {Au0, Ah + 0.02, Av1}, F_ROOF, conc, false);
  for (const auto& q : {std::array<double, 4>{Au0 + 6, Au0 + 12, Av0 + 10, Av0 + 30}, std::array<double, 4>{Au0 + 16, Au0 + 26, Av0 + 40, Av0 + 52}}) B(q[0], q[1], q[2], q[3], Ah, Ah + 1.6, {0.7, 0.7, 0.68}, conc);
  B(Au1, Au1 + 0.15, Av0 + 3, Av1 - 3, 0.5, Ah - 1.2, {0.26, 0.34, 0.38}, glass);
  for (double v = Av0 + 3; v <= Av1 - 3; v += 3) B(Au1 + 0.1, Au1 + 0.3, v - 0.07, v + 0.07, 0.5, Ah - 1.2, {0.85, 0.85, 0.84}, metal);
  for (double y = 4.2; y < Ah - 1; y += 4.2) B(Au1 + 0.1, Au1 + 0.35, Av0 + 3, Av1 - 3, y - 0.1, y + 0.1, {0.85, 0.85, 0.84}, metal);
  B(Au0 + 3, Au1 - 3, Av1, Av1 + 0.15, 0.5, 9, {0.26, 0.34, 0.38}, glass);
}

}  // namespace b_ts

inline bool hasB(const std::string& k) { return k == "ec4Podium" || k == "federalBuilding"; }
inline bool buildB(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "ec4Podium") b_ts::ec4Podium(out, fit);
  else if (k == "federalBuilding") b_ts::federalBuilding(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
