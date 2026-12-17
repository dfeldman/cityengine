// landmarks/paris/audit/canal-saint-martin.ts (+ canal-saint-martin-reaches.ts) — the Canal Saint-Martin's six iron footbridges and
// the quay walls and lock gates of its three reaches, line-by-line. `// canal-saint-martin.ts:N` tags.
// Public: geo::canal_saint_martin; file-local: geo::canal_saint_martin_ts. Side channels: none. Math.pow -> std::pow, `**2` -> std::pow(x, 2).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace canal_saint_martin_ts {

// canal-saint-martin-reaches.ts:4 One reach: the OSM outline (paris-centre local x,z, flat) and the water level the bake gave it.
struct Reach { std::string name; double level; bool lock; std::vector<double> ring; };
inline const std::vector<Reach>& MARAIS() {
  static const std::vector<Reach> v = {
    {"Bassin des Marais", -1.69, false, {2334.49, 1408.89, 2342.65, 1390.31, 2344.09, 1389.66, 2344.86, 1388.59, 2340.61, 1375.44, 2341.61, 1373.5, 2402.12, 1256.52, 2406.81, 1247.45, 2407.48, 1245.11, 2407.99, 1243.28, 2443.33, 1174.22, 2446.86, 1167.34, 2449.41, 1162.35, 2450.32, 1160.58, 2451.26, 1161.07, 2459.03, 1164.82, 2459.48, 1164.82, 2459.78, 1164.59, 2467.16, 1149.77, 2462.26, 1137.29, 2515.79, 1032.81, 2521.08, 1033.99, 2522.0, 1034.2, 2525.14, 1034.91, 2531.0, 1023.55, 2534.15, 1028.01, 2539.48, 1028.0, 2533.88, 1039.01, 2536.97, 1041.99, 2541.11, 1045.98, 2486.73, 1149.92, 2474.68, 1152.72, 2470.76, 1160.96, 2470.5, 1161.5, 2477.95, 1167.39, 2436.03, 1249.99, 2429.78, 1262.29, 2364.58, 1388.58, 2355.12, 1387.29, 2354.28, 1387.64, 2348.99, 1397.93, 2345.91, 1403.9, 2341.5, 1412.46, 2337.11, 1412.22}},
    {"Écluse du Temple n°7", -1.69, true, {2531.0, 1023.55, 2550.74, 985.59, 2554.09, 989.85, 2559.09, 989.6, 2539.48, 1028.0, 2534.15, 1028.01}},
    {"Écluse du Temple n°8", -1.69, true, {2550.74, 985.59, 2571.35, 945.38, 2574.52, 949.64, 2579.45, 949.5, 2559.09, 989.6, 2554.09, 989.85}},
    {"Temple: the head under the Voûte", -1.69, true, {2571.35, 945.38, 2575.09, 938.11, 2579.41, 940.32, 2583.16, 942.23, 2579.45, 949.5, 2574.52, 949.64}},
  };
  return v;
}
inline const std::vector<Reach>& RECOLLETS() {
  static const std::vector<Reach> v = {
    {"Bassin des Récollets", 3.13, false, {2273.34, 1536.34, 2274.18, 1527.77, 2275.2, 1519.18, 2276.96, 1510.12, 2278.48, 1504.66, 2279.98, 1499.32, 2288.97, 1495.81, 2293.5, 1487.0, 2296.82, 1490.36, 2301.36, 1491.16, 2297.92, 1497.95, 2299.92, 1501.43, 2304.97, 1510.2, 2301.77, 1523.95, 2300.43, 1538.55, 2300.48, 1541.0, 2300.87, 1554.14, 2303.7, 1570.98, 2308.69, 1586.71, 2315.71, 1600.71, 2420.77, 1785.19, 2434.64, 1809.55, 2452.47, 1841.41, 2462.91, 1860.04, 2467.55, 1868.34, 2466.1, 1885.2, 2466.74, 1886.36, 2463.2, 1888.48, 2459.4, 1890.39, 2457.41, 1886.8, 2425.69, 1829.63, 2413.42, 1827.03, 2411.97, 1824.63, 2383.13, 1774.05, 2349.62, 1715.29, 2287.51, 1605.82, 2284.89, 1599.9, 2279.98, 1585.78, 2275.65, 1569.89, 2274.12, 1557.09, 2273.38, 1544.3}},
    {"Écluse des Récollets n°5", 3.13, true, {2293.5, 1487.0, 2314.07, 1447.49, 2316.96, 1450.64, 2321.73, 1451.24, 2301.36, 1491.16, 2296.82, 1490.36}},
    {"Écluse des Récollets n°6", 3.13, true, {2314.07, 1447.49, 2334.49, 1408.89, 2337.11, 1412.22, 2341.5, 1412.46, 2321.73, 1451.24, 2316.96, 1450.64}},
  };
  return v;
}
inline const std::vector<Reach>& COMBAT() {
  static const std::vector<Reach> v = {
    {"Bassin du Combat", 9.55, false, {2512.62, 1983.45, 2517.4, 1983.83, 2519.61, 1979.43, 2523.33, 1986.3, 2525.61, 1987.64, 2530.3, 1988.78, 2536.22, 1990.31, 2563.91, 2039.02, 2607.16, 2115.67, 2607.45, 2129.92, 2602.59, 2134.13, 2598.15, 2138.68, 2585.64, 2131.07, 2556.27, 2079.27, 2540.62, 2051.7, 2513.19, 2003.51, 2514.33, 1999.93, 2516.8, 1992.07, 2516.55, 1990.77}},
  };
  return v;
}

// canal-saint-martin.ts:23-34 tunables
constexpr double STAIR_RUN = 6.5, STAIR_RISE = 3.3, STEP_H = 0.165;
constexpr double CROWN = 4.4;
constexpr double DECK_HW = 1.35, DECK_T = 0.18;
constexpr double GIRDER_FOOT = 0.55, GIRDER_CROWN_D = 0.7, GIRDER_T = 0.12;
constexpr double RAIL_H = 1.05, RAIL_CELL = 0.75, RAIL_BAR = 0.035;
constexpr double LAMP_H = 4.2, LAMP_OUT = 0.35;
constexpr int SEGS = 28;

// canal-saint-martin.ts:36-40
inline const Rgb STONE = {0.74, 0.7, 0.62};
inline const Rgb TREAD = {0.6, 0.56, 0.5};
inline const Rgb DECK_TOP = {0.42, 0.4, 0.37};
inline const Rgb LAMP = {0.16, 0.18, 0.17};
inline const Rgb GLASS = {0.95, 0.9, 0.7};

// canal-saint-martin.ts:42
struct Passerelle {
  std::array<double, 2> a, b;
  Rgb iron;
  std::optional<Rgb> rail;
  std::optional<double> run;
};

// canal-saint-martin.ts:53-54
inline const Rgb GREEN = {0.13, 0.25, 0.2};
inline const Rgb BLUE_GREEN = {0.16, 0.3, 0.33};

// canal-saint-martin.ts:57 world -> the model's frame
struct FrameR {
  double mx, mz, ux, uz, nx, nz, half;
  const Fit* fit;
  V3 at(double s, double o, double y) const { return {mx + ux * s + nx * o, y, mz + uz * s + nz * o}; }
  double g(double s, double o = 0) const {
    if (!fit->groundAt) return 0.5;
    return fit->groundAt(mx + ux * s + nx * o, mz + uz * s + nz * o);
  }
};
inline FrameR frame(const Fit& fit, const Passerelle& p) {
  const P2 A = fit.toLocal ? fit.toLocal(p.a[0], p.a[1]) : P2{-fit.hx, 0};
  const P2 B = fit.toLocal ? fit.toLocal(p.b[0], p.b[1]) : P2{fit.hx, 0};
  const double mx = (A.x + B.x) / 2, mz = (A.z + B.z) / 2;
  const double L = jsHypot({B.x - A.x, B.z - A.z});
  const double ux = (B.x - A.x) / L, uz = (B.z - A.z) / L;
  const double nx = -uz, nz = ux;
  return {mx, mz, ux, uz, nx, nz, L / 2, &fit};
}

// canal-saint-martin.ts:70 a quad and its back
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const Rgb& c, double tag) {
  const double d1[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  const double d2[3] = {p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]};
  V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
  const double l = jsHypot({n[0], n[1], n[2]});
  if (l < 1e-9) return;
  n = {n[0] / l, n[1] / l, n[2] / l};
  out.quad(p, n, UVQ, c, tag);
  out.quad({{p[3], p[2], p[1], p[0]}}, {-n[0], -n[1], -n[2]}, UVQ, c, tag);
}

// canal-saint-martin.ts:83 a footbridge between the feet of its two flights
inline void passerelle(MeshBuilder& out, const Fit& fit, const Passerelle& p) {
  const double met = surfaceTag("metal"), ash = surfaceTag("ashlar");
  const FrameR fr = frame(fit, p);
  auto at = [&](double s, double o, double y) { return fr.at(s, o, y); };
  auto g = [&](double s, double o = 0) { return fr.g(s, o); };
  const double half = fr.half;
  const double run = std::min(p.run ? *p.run : STAIR_RUN, half * 0.42);
  const double gA = g(-half), gB = g(half);
  const double top = std::max(gA, gB);
  const double yTopA = gA + STAIR_RISE + (top - gA), yTopB = gB + STAIR_RISE + (top - gB);
  const double yTop = std::max(yTopA, yTopB);
  const double crown = top + CROWN;
  const double a = half - run;
  auto deck = [&](double s) -> double {  // canal-saint-martin.ts:94
    if (s <= -a) return gA + ((s + half) / run) * (yTop - gA);
    if (s >= a) return gB + ((half - s) / run) * (yTop - gB);
    return yTop + (crown - yTop) * (1 - std::pow(s / a, 2));
  };
  const double sp = a + run * GIRDER_FOOT;  // canal-saint-martin.ts:101
  auto soffit = [&](double s) -> double {
    const double f = std::max(0.0, 1 - std::pow(s / sp, 2));
    const double foot = s < 0 ? g(-sp) : g(sp);
    return foot + (crown - GIRDER_CROWN_D - foot) * std::pow(f, 0.55);
  };
  const Rgb iron = p.iron;
  const Rgb rail = p.rail ? *p.rail : p.iron;  // canal-saint-martin.ts:107

  for (int i = 0; i < SEGS; i++) {  // canal-saint-martin.ts:110 the hump: deck slab and the two plate girders
    const double s0 = -a + (2 * a * i) / SEGS, s1 = -a + (2 * a * (i + 1)) / SEGS;
    const double y0 = deck(s0), y1 = deck(s1);
    quad(out, {{at(s0, -DECK_HW, y0), at(s1, -DECK_HW, y1), at(s1, DECK_HW, y1), at(s0, DECK_HW, y0)}}, DECK_TOP, surfaceTag("planks"));
    quad(out, {{at(s0, -DECK_HW, y0 - DECK_T), at(s1, -DECK_HW, y1 - DECK_T), at(s1, DECK_HW, y1 - DECK_T), at(s0, DECK_HW, y0 - DECK_T)}}, iron, met);
  }
  const int GS = SEGS + 8;  // canal-saint-martin.ts:116
  for (int i = 0; i < GS; i++) {
    const double s0 = -sp + (2 * sp * i) / GS, s1 = -sp + (2 * sp * (i + 1)) / GS;
    const double t0 = deck(s0) - 0.05, t1 = deck(s1) - 0.05;
    const double b0 = std::min(soffit(s0), t0 - 0.25), b1 = std::min(soffit(s1), t1 - 0.25);
    for (double o : {-DECK_HW - 0.02, DECK_HW + 0.02}) {  // canal-saint-martin.ts:121
      for (double d : {-GIRDER_T / 2, GIRDER_T / 2}) quad(out, {{at(s0, o + d, b0), at(s1, o + d, b1), at(s1, o + d, t1), at(s0, o + d, t0)}}, iron, met);
      quad(out, {{at(s0, o - GIRDER_T / 2, b0), at(s1, o - GIRDER_T / 2, b1), at(s1, o + GIRDER_T / 2, b1), at(s0, o + GIRDER_T / 2, b0)}}, iron, met);
    }
    if (i % 6 == 3) strut(out, at(s0, -DECK_HW, b0 + 0.15), at(s0, DECK_HW, b0 + 0.15), 0.1, 0.1, iron, met);  // canal-saint-martin.ts:126
  }

  for (int side : {-1, 1}) {  // canal-saint-martin.ts:130 the flights
    const double gEnd = side < 0 ? gA : gB;
    const double n = std::max(4.0, jsRound((yTop - gEnd) / STEP_H));
    for (int k = 0; k < n; k++) {
      const double sOut = side * (half - (run * k) / n), sIn = side * (half - (run * (k + 1)) / n);
      const double sm = (sOut + sIn) / 2;
      const double yT = gEnd + ((k + 1) * (yTop - gEnd)) / n;
      const bool onGirder = std::abs(sm) < sp;
      const double y0 = onGirder ? yT - 0.12 : g(sm) - 0.3;
      auto pts = [&](double o, double y, double s) { return at(s, o, y); };
      std::vector<std::array<V3, 4>> faces = {
        {{pts(-DECK_HW, yT, sOut), pts(DECK_HW, yT, sOut), pts(DECK_HW, yT, sIn), pts(-DECK_HW, yT, sIn)}},
        {{pts(-DECK_HW, y0, sOut), pts(DECK_HW, y0, sOut), pts(DECK_HW, yT, sOut), pts(-DECK_HW, yT, sOut)}},
      };
      if (!onGirder) {  // canal-saint-martin.ts:143
        faces.push_back({{pts(-DECK_HW - 0.15, y0, sOut), pts(-DECK_HW - 0.15, y0, sIn), pts(-DECK_HW - 0.15, yT + 0.25, sIn), pts(-DECK_HW - 0.15, yT + 0.25, sOut)}});
        faces.push_back({{pts(DECK_HW + 0.15, y0, sOut), pts(DECK_HW + 0.15, y0, sIn), pts(DECK_HW + 0.15, yT + 0.25, sIn), pts(DECK_HW + 0.15, yT + 0.25, sOut)}});
      }
      for (const auto& f : faces) quad(out, f, onGirder ? TREAD : STONE, onGirder ? met : ash);  // canal-saint-martin.ts:147
    }
    for (int o : {-1, 1}) {  // canal-saint-martin.ts:150 the plinth and candelabra at the flight's foot
      const double s = side * (half - 0.3);
      const V3 base = at(s, o * (DECK_HW + LAMP_OUT), g(s, o * (DECK_HW + LAMP_OUT)));
      box(out, base[0], base[1] + 0.45, base[2], 0.35, 0.55, 0.35, STONE, ash);
      prism(out, base[0], base[2], base[1] + 1.0, base[1] + LAMP_H, 0.09, 6, LAMP, met, 0.06);
      prism(out, base[0], base[2], base[1] + 1.0, base[1] + 1.6, 0.16, 8, LAMP, met, 0.1);
      prism(out, base[0], base[2], base[1] + LAMP_H, base[1] + LAMP_H + 0.5, 0.17, 6, GLASS, surfaceTag("glass"), 0.22);
      prism(out, base[0], base[2], base[1] + LAMP_H + 0.5, base[1] + LAMP_H + 0.7, 0.24, 6, LAMP, met, 0.04);
    }
  }

  const double total = 2 * half;  // canal-saint-martin.ts:162 the railings
  const double cells = std::max(8.0, jsRound(total / RAIL_CELL));
  for (double o : {-DECK_HW + 0.03, DECK_HW - 0.03}) {
    std::optional<V3> prevB, prevT;
    for (int i = 0; i <= cells; i++) {
      const double s = -half + (total * i) / cells;
      const double y = deck(s);
      const V3 b = at(s, o, y + 0.1), t = at(s, o, y + RAIL_H);
      if (prevB && prevT) {  // canal-saint-martin.ts:170
        strut(out, *prevT, t, 0.06, 0.05, rail, met, false);
        strut(out, *prevB, b, RAIL_BAR, RAIL_BAR, rail, met, false);
        strut(out, *prevB, t, RAIL_BAR, RAIL_BAR, rail, met, false);
        strut(out, *prevT, b, RAIL_BAR, RAIL_BAR, rail, met, false);
      }
      if (i % 3 == 0) strut(out, at(s, o, y), t, 0.05, 0.05, rail, met, false);  // canal-saint-martin.ts:176
      prevB = b; prevT = t;
    }
  }
}

// canal-saint-martin.ts:184 the footbridges, by OSM name
inline Passerelle birkin() { return {{2516.5, 1027.3}, {2545.3, 1041.7}, GREEN, std::nullopt, std::nullopt}; }
inline Passerelle schneider() { return {{2458.6, 1141.7}, {2486.6, 1156.4}, GREEN, std::nullopt, std::nullopt}; }
inline Passerelle riva() { return {{2403.8, 1247.2}, {2432.9, 1261.1}, GREEN, std::nullopt, std::nullopt}; }
inline Passerelle arletty() { return {{2324.3, 1403.4}, {2352.0, 1417.0}, BLUE_GREEN, Rgb{0.82, 0.84, 0.82}, std::nullopt}; }
inline Passerelle morgan() { return {{2285.9, 1487.7}, {2305.5, 1497.9}, GREEN, std::nullopt, 5.6}; }
inline Passerelle villette() { return {{2843.3, 2580.9}, {2865.5, 2568.7}, GREEN, std::nullopt, std::nullopt}; }

// canal-saint-martin.ts:210-220 quay walls and lock gates
constexpr double QW_SINK = 0.8, QW_THICK = 1.8, QW_COPE = 0.12, QW_PIECE = 4;
constexpr double QW_SMOOTH = 10, QW_CLAMP = 0.7;
constexpr double GATE_SNAP = 2.5;
constexpr double GATE_T = 0.45, GATE_WALK = 0.7, LOCK_RAIL_H = 1.0;
inline const Rgb QW_STONE = {0.66, 0.62, 0.55};
inline const Rgb QW_COPING = {0.5, 0.48, 0.44};
inline const Rgb GATE_WOOD = {0.15, 0.2, 0.17};
inline const Rgb LOCK_GREEN = {0.18, 0.36, 0.26};

// canal-saint-martin.ts:222
inline void canalQuays(MeshBuilder& out, const Fit& fit, const std::vector<Reach>& reaches) {
  const double x0 = reaches.empty() ? 0 : reaches[0].ring[0], z0 = reaches.empty() ? 0 : reaches[0].ring[1];
  const double base = fit.baseY ? *fit.baseY : 0;
  const double ash = surfaceTag("ashlar"), met = surfaceTag("metal");
  auto toL = [&](double x, double z) -> P2 { return fit.toLocal ? fit.toLocal(x, z) : P2{x - x0, z - z0}; };  // canal-saint-martin.ts:227
  double dry = 0;
  auto gl = [&](double x, double z) -> double { const P2 q = toL(x, z); return fit.groundAt ? fit.groundAt(q.x, q.z) : dry; };
  std::vector<const Reach*> all;  // canal-saint-martin.ts:232 Object.values(CANAL_REACHES).flat()
  for (const std::vector<Reach>* v : {&MARAIS(), &RECOLLETS(), &COMBAT()}) for (const Reach& r : *v) all.push_back(&r);
  auto P = [&](double x, double y, double z) -> V3 { const P2 q = toL(x, z); return {q.x, y, q.z}; };
  for (const Reach& r : reaches) {  // canal-saint-martin.ts:234
    const int n = (int)(r.ring.size() / 2);
    double area = 0;
    for (int i = 0; i < n; i++) { const int j = (i + 1) % n; area += r.ring[2 * i] * r.ring[2 * j + 1] - r.ring[2 * j] * r.ring[2 * i + 1]; }
    const double sgn = area > 0 ? 1 : -1;
    const double wy = r.level - base;
    dry = r.level + 3;
    std::vector<double> meds;  // canal-saint-martin.ts:243
    for (int i = 0; i < n; i++) {
      const int j = (i + 1) % n;
      const double mx = (r.ring[2 * i] + r.ring[2 * j]) / 2, mz = (r.ring[2 * i + 1] + r.ring[2 * j + 1]) / 2;
      meds.push_back(gl(mx, mz));
    }
    std::sort(meds.begin(), meds.end());
    const double med = meds[meds.size() >> 1] - base;
    auto bank = [&](double x, double z, double ux, double uz, double ox, double oz) -> double {  // canal-saint-martin.ts:250
      double h = 0;
      for (int k = -2; k <= 2; k++) h += gl(x + ux * k * QW_SMOOTH / 4 + ox * QW_THICK, z + uz * k * QW_SMOOTH / 4 + oz * QW_THICK);
      return std::min(med + QW_CLAMP, std::max(med - QW_CLAMP, h / 5 - base)) + QW_COPE;
    };
    auto nearOther = [&](double x, double z) -> const Reach* {  // canal-saint-martin.ts:255
      for (const Reach* o : all) {
        if (o == &r) continue;
        bool hit = false;
        for (size_t k = 0; k < o->ring.size(); k += 2) if (jsHypot({o->ring[k] - x, o->ring[k + 1] - z}) < GATE_SNAP) { hit = true; break; }
        if (hit) return o;
      }
      return nullptr;
    };
    for (int i = 0; i < n; i++) {  // canal-saint-martin.ts:261
      const int j = (i + 1) % n;
      const double ax = r.ring[2 * i], az = r.ring[2 * i + 1], bx = r.ring[2 * j], bz = r.ring[2 * j + 1];
      const double len = jsHypot({bx - ax, bz - az});
      if (len < 0.2) continue;
      const double ux = (bx - ax) / len, uz = (bz - az) / len;
      const double ox = uz * sgn, oz = -ux * sgn;
      const Reach* oa = nearOther(ax, az);
      const Reach* ob = nearOther(bx, bz);
      if (oa && oa == ob) {  // canal-saint-martin.ts:269
        const auto idx = [&](const Reach* q) { return (int)(std::find(all.begin(), all.end(), q) - all.begin()); };
        if (idx(oa) < idx(&r)) continue;  // canal-saint-martin.ts:271
        const double top = std::max(gl(ax + ox * 2, az + oz * 2), gl(bx + ox * 2, bz + oz * 2)) - base;  // canal-saint-martin.ts:273
        const double low = std::min(r.level, oa->level) - base - QW_SINK;
        const double mx = (ax + bx) / 2 - ox * 0.9, mz = (az + bz) / 2 - oz * 0.9;
        for (const std::array<double, 2>& sxz : {std::array<double, 2>{ax, az}, {bx, bz}}) {  // canal-saint-martin.ts:276
          const double sx = sxz[0], sz = sxz[1];
          const double ex = mx - sx, ez = mz - sz, el = jsHypot({ex, ez});
          const double px = (-ez / el) * GATE_T / 2, pz = (ex / el) * GATE_T / 2;
          for (double d : {-1.0, 1.0}) quad(out, {{P(sx + px * d, low, sz + pz * d), P(mx + px * d, low, mz + pz * d), P(mx + px * d, top, mz + pz * d), P(sx + px * d, top, sz + pz * d)}}, GATE_WOOD, surfaceTag("planks"));
          const double wx = (-ez / el) * GATE_WALK / 2, wz = (ex / el) * GATE_WALK / 2;
          quad(out, {{P(sx - wx, top + 0.05, sz - wz), P(mx - wx, top + 0.05, mz - wz), P(mx + wx, top + 0.05, mz + wz), P(sx + wx, top + 0.05, sz + wz)}}, {0.35, 0.32, 0.28}, surfaceTag("planks"));  // canal-saint-martin.ts:281
          for (double d : {-1.0, 1.0}) {  // canal-saint-martin.ts:282
            strut(out, P(sx + wx * d, top + LOCK_RAIL_H, sz + wz * d), P(mx + wx * d, top + LOCK_RAIL_H, mz + wz * d), 0.05, 0.05, LOCK_GREEN, met, false);
            for (double t = 0; t <= 1.001; t += 0.25) strut(out, P(sx + ex * t + wx * d, top + 0.05, sz + ez * t + wz * d), P(sx + ex * t + wx * d, top + LOCK_RAIL_H, sz + ez * t + wz * d), 0.05, 0.05, LOCK_GREEN, met, false);
          }
          const double qx = sx + ox * 1.6, qz = sz + oz * 1.6;  // canal-saint-martin.ts:287
          prism(out, P(qx, 0, qz)[0], P(qx, 0, qz)[2], top, top + 1.1, 0.16, 6, LOCK_GREEN, met);
        }
        continue;
      }
      const double pieces = std::max(1.0, std::ceil(len / QW_PIECE));  // canal-saint-martin.ts:292
      for (int k = 0; k < pieces; k++) {
        const double t0 = k / pieces, t1 = (k + 1) / pieces;
        const double xa = ax + (bx - ax) * t0, za = az + (bz - az) * t0, xb = ax + (bx - ax) * t1, zb = az + (bz - az) * t1;
        const double h0 = bank(xa, za, ux, uz, ox, oz), h1 = bank(xb, zb, ux, uz, ox, oz);
        if (std::max(h0, h1) < wy + 0.25) continue;
        const double b0 = wy - QW_SINK;
        quad(out, {{P(xa, b0, za), P(xb, b0, zb), P(xb, h1, zb), P(xa, h0, za)}}, QW_STONE, ash);  // canal-saint-martin.ts:299
        quad(out, {{P(xa, h0, za), P(xb, h1, zb), P(xb + ox * QW_THICK, h1, zb + oz * QW_THICK), P(xa + ox * QW_THICK, h0, za + oz * QW_THICK)}}, QW_COPING, ash);
        quad(out, {{P(xa, h0 - 0.25, za), P(xb, h1 - 0.25, zb), P(xb, h1, zb), P(xa, h0, za)}}, QW_COPING, ash);
        if (r.lock) {  // canal-saint-martin.ts:302
          const double rx = ox * 0.4, rz = oz * 0.4;
          strut(out, P(xa + rx, h0 + LOCK_RAIL_H, za + rz), P(xb + rx, h1 + LOCK_RAIL_H, zb + rz), 0.05, 0.05, LOCK_GREEN, met, false);
          strut(out, P(xa + rx, h0 + 0.15, za + rz), P(xb + rx, h1 + 0.15, zb + rz), 0.04, 0.04, LOCK_GREEN, met, false);
          strut(out, P(xa + rx, h0, za + rz), P(xa + rx, h0 + LOCK_RAIL_H, za + rz), 0.06, 0.06, LOCK_GREEN, met, false);
        }
      }
    }
  }
}

}  // namespace canal_saint_martin_ts

namespace canal_saint_martin {
namespace T = canal_saint_martin_ts;
// canal-saint-martin.ts:193
inline void canalPasserelleBirkin(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::birkin()); }
// canal-saint-martin.ts:194
inline void canalPasserelleSchneider(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::schneider()); }
// canal-saint-martin.ts:195
inline void canalPasserelleRiva(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::riva()); }
// canal-saint-martin.ts:196
inline void canalPasserelleArletty(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::arletty()); }
// canal-saint-martin.ts:197
inline void canalPasserelleMorgan(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::morgan()); }
// canal-saint-martin.ts:198
inline void canalPasserelleVillette(MeshBuilder& out, const Fit& fit) { T::passerelle(out, fit, T::villette()); }
// canal-saint-martin.ts:313
inline void canalQuaysMarais(MeshBuilder& out, const Fit& fit) { T::canalQuays(out, fit, T::MARAIS()); }
// canal-saint-martin.ts:314
inline void canalQuaysRecollets(MeshBuilder& out, const Fit& fit) { T::canalQuays(out, fit, T::RECOLLETS()); }
// canal-saint-martin.ts:315
inline void canalQuaysCombat(MeshBuilder& out, const Fit& fit) { T::canalQuays(out, fit, T::COMBAT()); }

}  // namespace canal_saint_martin
}  // namespace geo
