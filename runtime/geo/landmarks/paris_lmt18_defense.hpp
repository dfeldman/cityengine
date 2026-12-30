// landmarks/paris/defense-famous/{ariane,egee,eqho,hopen}.ts — ariane, egee, eqho, hopen. `// ariane.ts:N` etc.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "tower.hpp"
#include "paris_cb21.hpp"
#include "paris_tour_alto.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {
namespace lmt18_defense_ts {
using enframe::EN;
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline double areaR(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return a; }
}  // namespace lmt18_defense_ts

// ariane.ts:28
inline void ariane(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_defense_ts;
  const double GLASSt = surfaceTag("glass");
  const double ARIANE_H = 152, ARIANE_LOBBY_H = 8, ARIANE_FLOOR = 3.9, ARIANE_BAY = 1.8, ARIANE_WIN_W = 0.62, ARIANE_WIN_H = 0.6, ARIANE_PLANT = 5;
  const Ring r = towerRing(fit);
  const double H = fit.height > 120 && fit.height < 180 ? fit.height : ARIANE_H;
  const Rgb frame = hex("#e9ecec"), win = hex("#8e9ca6");
  cb21_ts::band(out, r, 0, ARIANE_LOBBY_H, hex("#4f5a60"), GLASSt);
  cb21_ts::band(out, r, ARIANE_LOBBY_H, H, frame);
  const double y0 = ARIANE_LOBBY_H, y1 = H - ARIANE_PLANT;
  const double floors = jsRound((y1 - y0) / ARIANE_FLOOR), fh = (y1 - y0) / floors;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 2) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    const V3 n = {nx, 0, nz};
    auto P3 = [&](double u, double y) -> V3 { return V3{a.x + tx * u + nx * 0.05, y, a.z + tz * u + nz * 0.05}; };
    const double cols = std::max(1.0, jsRound(L / ARIANE_BAY)), w = L / cols;
    const double ww = w * ARIANE_WIN_W, wh = fh * ARIANE_WIN_H;
    for (int f = 0; f < floors; f++) {
      const double yb = y0 + f * fh + fh * 0.25;
      for (int c = 0; c < cols; c++) {
        const double u = c * w + (w - ww) / 2;
        const double t = 0.9 + hash(c + (double)i * 31, f) * 0.25;
        out.quad({P3(u, yb), P3(u + ww, yb), P3(u + ww, yb + wh), P3(u, yb + wh)}, n, UV, shade(win, t), GLASSt);
      }
    }
  }
  capPolygon(out, r, H, hex("#9da3a5"), 0);
}

// egee.ts:31
inline void egee(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_defense_ts;
  const double METALt = surfaceTag("metal"), GLASSt = surfaceTag("glass");
  const double EGEE_H = 155, EGEE_EDGE_W = 1.6, EGEE_LOBBY_H = 9, EGEE_PARAPET = 3, EGEE_FLOOR = 3.7, EGEE_SHARP = 35;
  const Ring r = towerRing(fit);
  const double H = fit.height > 120 && fit.height < 190 ? fit.height : EGEE_H;
  const Rgb glass = hex("#aebcc6"), grid = hex("#d9dfe2"), edge = hex("#f0f1ef");
  const Ring lobby = cb21_ts::scaleRing(r, 0.95);
  cb21_ts::band(out, lobby, 0, EGEE_LOBBY_H, hex("#4a565e"), GLASSt);
  capPolygon(out, lobby, EGEE_LOBBY_H, hex("#4a565e"), 0);
  { cb21_ts::PrismSkin sk{glass, grid, EGEE_FLOOR, 2.6, 0.25, std::nullopt, 0.08}; cb21_ts::prism(out, r, EGEE_LOBBY_H, H - EGEE_PARAPET, sk); }
  cb21_ts::band(out, r, H - EGEE_PARAPET, H, edge);
  capPolygon(out, r, H - 0.5, shade(edge, 0.7), 0);
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[(i + r.size() - 1) % r.size()], q = r[i], s = r[(i + 1) % r.size()];
    const double a1 = jsAtan2(q.z - p.z, q.x - p.x), a2 = jsAtan2(s.z - q.z, s.x - q.x);
    double d = std::fabs(a2 - a1) * 180 / M_PI; if (d > 180) d = 360 - d;
    if (d < EGEE_SHARP) continue;
    for (int which = 0; which < 2; which++) {
      const P2 o = which == 0 ? p : s; const double t = 1;
      const double L = jsHypot({o.x - q.x, o.z - q.z}); if (L < 0.5) continue;
      const double ux = (o.x - q.x) / L, uz = (o.z - q.z) / L, w = std::min(EGEE_EDGE_W, L / 3) * t;
      const P2 a = {q.x, q.z}, b = {q.x + ux * w, q.z + uz * w};
      const bool oIsS = which == 1;   // o === s
      const P2 A = oIsS ? a : b, B = oIsS ? b : a;
      const double nx = (B.z - A.z) / w, nz = -(B.x - A.x) / w;
      out.quad({V3{A.x + nx * 0.12, EGEE_LOBBY_H, A.z + nz * 0.12}, V3{B.x + nx * 0.12, EGEE_LOBBY_H, B.z + nz * 0.12}, V3{B.x + nx * 0.12, H, B.z + nz * 0.12}, V3{A.x + nx * 0.12, H, A.z + nz * 0.12}}, V3{nx, 0, nz}, UV, edge, METALt);
    }
  }
}

namespace lmt18_eqho_ts {
using namespace lmt18_defense_ts;
constexpr double EQHO_ROOF = 127, EQHO_TOP = 130, EQHO_HU = 33, EQHO_HV = 15, EQHO_NOTCH_R = 6.5, EQHO_NOTCH_U = -4, EQHO_PODIUM_H = 16, EQHO_LOBBY_H = 6, EQHO_FLOOR = 3.1;
inline const std::vector<EN> OSM = {{-55, -2}, {-51, -4}, {-50, -11}, {-48, -17}, {-44, -23}, {-41, -27}, {-43, -28}, {-43, -29}, {-39, -32}, {-35, -35}, {-31, -37}, {-28, -39}, {-26, -40}, {-22, -41}, {-17, -41}, {-16, -26}, {-12, -26}, {-7, -25}, {-2, -28}, {6, -31}, {12, -34}, {20, -19}, {21, -18}, {28, -22}, {30, -22}, {31, -19}, {32, -17}, {32, -15}, {33, -13}, {33, -11}, {34, -9}, {34, -7}, {34, -5}, {34, -2}, {34, 0}, {34, 2}, {34, 4}, {33, 7}, {33, 9}, {32, 11}, {31, 14}, {31, 16}, {30, 18}, {29, 20}, {28, 22}, {27, 24}, {25, 25}, {24, 27}, {23, 29}, {22, 30}, {20, 32}, {18, 34}, {17, 35}, {15, 36}, {13, 38}, {11, 39}, {9, 40}, {7, 41}, {-3, 20}, {-7, 21}, {-11, 22}, {-16, 22}, {-20, 21}, {-21, 21}, {-26, 23}, {-40, 30}, {-47, 15}, {-46, 14}, {-47, 12}, {-48, 13}};
inline Ring orient(const Ring& r, double sign) { return jsSign(areaR(r)) == jsSign(sign) ? r : Ring(r.rbegin(), r.rend()); }
inline Ring slabPlan(double north) {
  Ring pts = {{-EQHO_HU, -EQHO_HV}, {EQHO_HU, -EQHO_HV}, {EQHO_HU, EQHO_HV}};
  const int N = 8;
  for (int k = 0; k <= N; k++) {
    const double th = (M_PI * k) / N;
    pts.push_back({EQHO_NOTCH_U + EQHO_NOTCH_R * jsCos(th), EQHO_HV - EQHO_NOTCH_R * jsSin(th)});
  }
  pts.push_back({-EQHO_HU, EQHO_HV});
  if (north >= 0) return pts;
  Ring o; for (const P2& p : pts) o.push_back({p.x, -p.z});
  return o;
}
}  // namespace lmt18_eqho_ts

// eqho.ts:60
inline void eqho(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_eqho_ts;
  using tour_alto_ts::walls; using tour_alto_ts::skin; using tour_alto_ts::centroid; using tour_alto_ts::scaleAbout;
  const enframe::Frame F = enframe::registerRing(OSM, fit);
  const Ring given = towerRing(fit); const double sense = areaR(given) >= 0 ? 1 : -1;
  const double H = fit.height > 115 && fit.height < 145 ? fit.height : EQHO_TOP;
  const double roof = H * (EQHO_ROOF / EQHO_TOP);
  walls(out, given, 0, EQHO_PODIUM_H, hex("#9aa2a5"));
  capPolygon(out, given, EQHO_PODIUM_H, hex("#9aa2a5"), 0);
  const Ring plan = orient(slabPlan(F.n(V3{0, 1, 0})[2]), sense);
  const P2 c = centroid(plan);
  walls(out, scaleAbout(plan, c, 0.96), EQHO_PODIUM_H, EQHO_PODIUM_H + EQHO_LOBBY_H, hex("#5d6a71"));
  skin(out, [&](double) { return plan; }, EQHO_PODIUM_H + EQHO_LOBBY_H, roof, EQHO_FLOOR, 3.2, hex("#b8c3ca"), hex("#e2ded4"), 1.0, 0.16);
  for (const size_t i : {size_t(0), size_t(1), size_t(2), plan.size() - 1}) {
    const P2 p = plan[i], q = plan[(i + 1) % plan.size()], o = plan[(i + plan.size() - 1) % plan.size()];
    const double dq = jsHypot({q.x - p.x, q.z - p.z}), dO = jsHypot({o.x - p.x, o.z - p.z});
    const P2 A = {p.x + ((q.x - p.x) / dq) * 2.6, p.z + ((q.z - p.z) / dq) * 2.6};
    const P2 B = {p.x + ((o.x - p.x) / dO) * 2.6, p.z + ((o.z - p.z) / dO) * 2.6};
    const Ring quad = {B, p, A, P2{A.x + B.x - p.x, A.z + B.z - p.z}};
    const Ring box = scaleAbout(orient(quad, sense), centroid(quad), 1.06);
    walls(out, box, EQHO_PODIUM_H, roof + 1.2, hex("#c9cbc8"));
  }
  walls(out, plan, roof, roof + 1.2, hex("#e2ded4"));
  capPolygon(out, plan, roof + 0.3, hex("#8c9497"), 0);
  const Ring plant = scaleAbout(plan, c, 0.45);
  walls(out, plant, roof, H, hex("#b3b8b9"));
  capPolygon(out, plant, H, hex("#8c9497"), 0);
}

namespace lmt18_hopen_ts {
using namespace lmt18_defense_ts;
constexpr double HOPEN_H = 153, HOPEN_MAST = 14, HOPEN_LOBBY_H = 10, HOPEN_FLOOR = 3.5, HOPEN_PANE = 3.0, HOPEN_SLANT = 0.55, HOPEN_MULLION = 0.5, HOPEN_V_W = 9, HOPEN_V_D = 5, HOPEN_PAV_H = 6;
constexpr int HOPEN_ZIG = 6;
inline const std::vector<EN> HOPEN_PAV = {{4, -24}, {20, -24}, {20, -13}, {4, -13}};
inline const EN HOPEN_MAST_AT = {-9, 3};
inline const std::vector<EN> OSM = {{-11, -6}, {-4, -16}, {-8, -34}, {38, -26}, {27, -10}, {25, -8}, {15, 6}, {13, 9}, {2, 25}, {-6, 18}, {-7, 18}, {-8, 12}, {-9, 5}, {-10, 5}, {-10, 4}, {-10, 3}, {-10, 2}, {-11, -2}};
struct Grooved { Ring ring; int v; };
inline Grooved grooved(const Ring& r) {
  int li = 0; double lb = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 a = r[i], b = r[(i + 1) % r.size()]; const double L = jsHypot({b.x - a.x, b.z - a.z}); if (L > lb) { lb = L; li = (int)i; } }
  const P2 a = r[li], b = r[(li + 1) % r.size()];
  const double tx = (b.x - a.x) / lb, tz = (b.z - a.z) / lb, nx = tz, nz = -tx;
  const double m = lb / 2, w = std::min(HOPEN_V_W, lb * 0.4) / 2;
  const Ring pts = {{a.x + tx * (m - w), a.z + tz * (m - w)}, {a.x + tx * m - nx * HOPEN_V_D, a.z + tz * m - nz * HOPEN_V_D}, {a.x + tx * (m + w), a.z + tz * (m + w)}};
  Ring ring(r.begin(), r.begin() + li + 1);
  ring.insert(ring.end(), pts.begin(), pts.end());
  ring.insert(ring.end(), r.begin() + li + 1, r.end());
  return {ring, li + 2};
}
}  // namespace lmt18_hopen_ts

// hopen.ts:50
inline void hopen(MeshBuilder& out, const Fit& fit) {
  using namespace lmt18_hopen_ts;
  using tour_alto_ts::walls; using tour_alto_ts::centroid; using tour_alto_ts::scaleAbout;
  const double GLASSt = surfaceTag("glass"), METALt = surfaceTag("metal");
  const enframe::Frame F = enframe::registerRing(OSM, fit);
  const Ring base = towerRing(fit);
  const double H = fit.height > 135 && fit.height < 175 ? fit.height : HOPEN_H;
  const Grooved gr = grooved(base); const Ring& ring = gr.ring; const int v = gr.v;
  const Rgb glass = hex("#5a82a8"), frame = hex("#eef0ef");
  const P2 c = centroid(base);
  walls(out, scaleAbout(base, c, 0.95), 0, HOPEN_LOBBY_H, hex("#4e5b63"), GLASSt);
  capPolygon(out, base, HOPEN_LOBBY_H, hex("#4e5b63"), 0);
  const double y0 = HOPEN_LOBBY_H, n = jsRound((H - y0) / HOPEN_FLOOR), fh = (H - y0) / n;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    const V3 N = {nx, 0, nz};
    const bool inV = (int)i == v - 1 || (int)i == v;
    auto P3 = [&](double u, double y, double o) -> V3 { return V3{a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    for (int k = 0; k < n; k++) {
      const double ya = y0 + k * fh, yb = ya + fh;
      const double tone = inV ? 0.62 : 0.9 + hash(a.x + k, a.z) * 0.18;
      out.quad({P3(0, ya, 0), P3(L, ya, 0), P3(L, yb, 0), P3(0, yb, 0)}, N, UV, shade(glass, tone), GLASSt);
      out.quad({P3(0, ya, 0.1), P3(L, ya, 0.1), P3(L, ya + (inV ? 1.1 : 0.35), 0.1), P3(0, ya + (inV ? 1.1 : 0.35), 0.1)}, N, UV, inV ? shade(frame, 0.85) : frame, METALt);
    }
    if (inV) continue;
    const double cols = std::max(1.0, jsRound(L / HOPEN_PANE)), w = L / cols, s = HOPEN_SLANT * w, hw = HOPEN_MULLION / 2;
    for (int k = 0; k < n; k++) {
      const double ya = y0 + k * fh, yb = ya + fh;
      const double blk = std::floor((double)k / HOPEN_ZIG); const int ph = k % HOPEN_ZIG;
      const double dir = std::fmod(blk, 2.0) == 0 ? 1 : -1;
      const double off0 = dir > 0 ? ph * s : (HOPEN_ZIG - ph) * s;
      for (int cc = -1; cc <= cols; cc++) {
        const double u0 = cc * w + std::fmod(off0, w), ub = u0 + dir * s;
        if (u0 < hw || u0 > L - hw || ub < hw || ub > L - hw) continue;
        out.quad({P3(u0 - hw, ya, 0.18), P3(u0 + hw, ya, 0.18), P3(ub + hw, yb, 0.18), P3(ub - hw, yb, 0.18)}, N, UV, frame, METALt);
      }
    }
    out.quad({P3(0, y0, 0.2), P3(0.7, y0, 0.2), P3(0.7, H, 0.2), P3(0, H, 0.2)}, N, UV, frame, METALt);
  }
  walls(out, ring, H, H + 1.5, frame);
  capPolygon(out, ring, H + 0.2, hex("#9aa1a3"), 0);
  Ring pav; for (const EN& en : HOPEN_PAV) { const P2 q = F.xz(en[0], en[1]); pav.push_back(q); }
  const Ring pr = areaR(pav) >= 0 ? pav : Ring(pav.rbegin(), pav.rend());
  walls(out, pr, H, H + HOPEN_PAV_H, shade(glass, 0.8), GLASSt);
  capPolygon(out, pr, H + HOPEN_PAV_H, frame, 0);
  const P2 m = F.xz(HOPEN_MAST_AT[0], HOPEN_MAST_AT[1]);
  const Ring mr = {{m.x - 0.4, m.z - 0.4}, {m.x + 0.4, m.z - 0.4}, {m.x + 0.4, m.z + 0.4}, {m.x - 0.4, m.z + 0.4}};
  walls(out, mr, H, H + HOPEN_MAST, hex("#c8cccc"));
}
}  // namespace geo
