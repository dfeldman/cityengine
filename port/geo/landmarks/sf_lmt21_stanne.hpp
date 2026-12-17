// lmT21: sf/st-anne.ts (stAnneOfTheSunset_850_Judah). Line-by-line; `// st-anne.ts:N`. File-local names in geo::sf_lmt21_stanne_ts.
#pragma once
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "church.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt21_stanne_ts {

const Rgb PINK{0.91, 0.60, 0.52}, PINK_DEEP{0.80, 0.50, 0.44}, WHITE{0.97, 0.95, 0.90}, TILE{0.60, 0.29, 0.20}, GLASS_C{0.14, 0.16, 0.22};  // :32
const Rgb COPPER{0.36, 0.56, 0.46}, STEP{0.78, 0.76, 0.72}, IRON{0.2, 0.2, 0.22};  // :37
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // :40

struct Pt3 { double a, b, c; };
using church_ts::lancet; using church_ts::gableEnd; using church_ts::crossFinial; using church_ts::roseWindow;
using church_ts::portal; using church_ts::PortalOpts; using church_ts::RoseOpts;

// :42
inline void stAnneOfTheSunset_850_Judah(MeshBuilder& out, const Fit& fit) {
  const double ST = surfaceTag("stucco"), TR = surfaceTag("terracotta"), TL = surfaceTag("tile"), MT = surfaceTag("metal");
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);

  Ring ring;  // :48
  if (fit.ring && fit.ring->size() >= 3) { for (const P2& p : *fit.ring) ring.push_back({p.x, p.z}); }
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && jsHypot({ring[0].x - ring.back().x, ring[0].z - ring.back().z}) < 0.3) ring.pop_back();
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double tx = e.tx, tz = e.tz, nx = e.nx, nz = e.nz;
  const double H = e.heading;
  const double HT = jsAtan2(tx, tz);
  struct UO { double u, o; };
  std::vector<UO> uo;
  for (const P2& p : ring) uo.push_back({(p.x - e.mid.x) * tx + (p.z - e.mid.z) * tz, (p.x - e.mid.x) * nx + (p.z - e.mid.z) * nz});
  double oMax = -INFINITY, oMin = INFINITY;
  for (const UO& q : uo) { oMax = jsMax(oMax, q.o); oMin = jsMin(oMin, q.o); }
  struct Span { bool ok; double a, b; };
  const auto widthAt = [&](double o) -> Span {  // :54
    const double oo = o + oMax;
    std::vector<double> us;
    for (size_t i = 0; i < uo.size(); i++) {
      const UO& a = uo[i]; const UO& b = uo[(i + 1) % uo.size()];
      if ((a.o <= oo && b.o > oo) || (b.o <= oo && a.o > oo)) us.push_back(a.u + ((oo - a.o) / (b.o - a.o)) * (b.u - a.u));
    }
    if (us.size() < 2) return {false, 0, 0};
    double lo = INFINITY, hi = -INFINITY;
    for (double v : us) { lo = jsMin(lo, v); hi = jsMax(hi, v); }
    return {true, lo, hi};
  };
  const double depth = oMax - oMin;
  const Span nw = widthAt(-jsMin(16, depth * 0.2));
  const double nW0 = nw.ok ? nw.a : -13.5, nW1 = nw.ok ? nw.b : 13.5;
  const double uC = (nW0 + nW1) / 2;
  const auto P = [&](double u, double o, double y) -> V3 { return {e.mid.x + tx * (uC + u) + nx * (oMax + o), y, e.mid.z + tz * (uC + u) + nz * (oMax + o)}; };  // :69
  const auto at = [&](double u, double o) -> P2 { const V3 p = P(u, o, 0); return {p[0], p[2]}; };
  const auto dirUO = [&](double hd) -> std::array<double, 2> { return {jsSin(hd) * tx + jsCos(hd) * tz, jsSin(hd) * nx + jsCos(hd) * nz}; };  // :73
  const auto slab = [&](double u, double o, double y0, double y1, double w, double d, const Rgb& c, double tag) {  // :74
    const V3 p = P(u, o, 0);
    boxAlong(out, p[0], (y0 + y1) / 2, p[2], w / 2, (y1 - y0) / 2, d / 2, H, c, tag);
  };
  const auto quad = [&](const std::vector<Pt3>& pts, const Rgb& c, double tag, const std::optional<V3>& outward = std::nullopt) {  // :79
    std::array<V3, 4> p;
    for (int i = 0; i < 4; i++) p[i] = P(pts[i].a, pts[i].b, pts[i].c);
    const V3 a{p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
    const int k = (p[2][0] == p[3][0] && p[2][2] == p[3][2] && p[2][1] == p[3][1]) ? 2 : 3;
    const V3 b{p[k][0] - p[0][0], p[k][1] - p[0][1], p[k][2] - p[0][2]};
    V3 n{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    const double L = jsOr1(jsHypot({n[0], n[1], n[2]}));
    n = {n[0] / L, n[1] / L, n[2] / L};
    const double cx = (p[0][0] + p[1][0] + p[2][0] + p[3][0]) / 4, cz = (p[0][2] + p[1][2] + p[2][2] + p[3][2]) / 4;
    const double ox = outward ? cx - (*outward)[0] : 0, oz = outward ? cz - (*outward)[2] : 0;
    if (n[1] < -0.01 || (outward && n[0] * ox + n[2] * oz < 0)) { std::reverse(p.begin(), p.end()); n = {-n[0], -n[1], -n[2]}; }
    out.quad({p[0], p[1], p[2], p[3]}, n, UV, c, tag);
  };
  const auto colonette = [&](double u, double o, double y0, double y1, double r, const Rgb& c) {  // :99
    const V3 p = P(u, o, 0);
    prism(out, p[0], p[2], y0, y1, r, 6, c, TR);
    box(out, p[0], y1 + 0.08, p[2], r * 1.6, 0.08, r * 1.6, c, TR);
    box(out, p[0], y0 + 0.06, p[2], r * 1.5, 0.06, r * 1.5, c, TR);
  };
  const auto corbelTable = [&](double u0, double o0, double u1, double o1, double heading, double y) {  // :106
    const double L = jsHypot({u1 - u0, o1 - o0});
    const double n = jsMax(1, jsRound(L / 0.9));
    const auto d = dirUO(heading);
    const double ox = d[0], oz = d[1];
    for (int i = 0; i < (int)n; i++) {
      const double t = (i + 0.5) / n;
      const V3 p = P(u0 + (u1 - u0) * t + ox * 0.18, o0 + (o1 - o0) * t + oz * 0.18, 0);
      boxAlong(out, p[0], y - 0.55, p[2], 0.16, 0.22, 0.2, heading, WHITE, TR);
    }
    const V3 pm = P((u0 + u1) / 2 + ox * 0.12, (o0 + o1) / 2 + oz * 0.12, 0);
    boxAlong(out, pm[0], y - 0.15, pm[2], L / 2 + 0.2, 0.18, 0.16, heading, WHITE, TR);
  };
  const auto polyDrum = [&](double u, double o, double y0, double y1, double r0, double r1, int n, const Rgb& c, double tag, bool cap = false) {  // :120
    const auto pt = [&](int k, double r, double y) -> Pt3 {
      const double a = ((k + 0.5) / n) * M_PI * 2;
      return {u + jsSin(a) * r, o + jsCos(a) * r, y};
    };
    const V3 axis = P(u, o, 0);
    for (int k = 0; k < n; k++) {
      if (r1 < 0.01) quad({pt(k, r0, y0), pt(k + 1, r0, y0), {u, o, y1}, {u, o, y1}}, c, tag, axis);
      else quad({pt(k, r0, y0), pt(k + 1, r0, y0), pt(k + 1, r1, y1), pt(k, r1, y1)}, c, tag, axis);
    }
    if (cap && r1 >= 0.01) for (int k = 0; k < n; k++) quad({pt(k, r1, y1), {u, o, y1}, pt(k + 1, r1, y1), pt(k + 1, r1, y1)}, c, tag);
  };

  const double FO = -3.6;  // :134
  const double T = 3.0, NH = 8.3, UT = NH + T;
  const double AH = jsMin(14.5, jsMax(11.5, (nW1 - nW0) / 2));
  const Span fwS = widthAt(-5);
  const double fW0 = fwS.ok ? fwS.a : -19.3, fW1 = fwS.ok ? fwS.b : 19.3;
  const double chapelR = jsMin(UT + T + 2.5 + 3, jsMax(UT + T + 2.5, fW1 - uC));
  const double chapelLx = jsMax(-(UT + T + 6), jsMin(-(UT + T + 2.5), fW0 - uC));
  double oT0 = NAN, oT1 = NAN;
  for (double o = -8; o > oMin - oMax + 4; o -= 1) {  // :142
    const Span w = widthAt(o);
    if (!w.ok) continue;
    const bool wide = w.b - w.a > nW1 - nW0 + 6;
    if (wide && std::isnan(oT0)) oT0 = o;
    if (wide) oT1 = o;
  }
  if (std::isnan(oT0) || oT1 > oT0 - 8) { oT0 = -jsMax(20, depth * 0.5); oT1 = oT0 - jsMin(21, depth * 0.28); }
  const double oTm = (oT0 + oT1) / 2;
  const Span twS = widthAt(oTm);
  const double tw0 = twS.ok ? twS.a : uC - 21, tw1 = twS.ok ? twS.b : uC + 19;
  const double tL = jsMax(-26, jsMin(-(AH + 1), tw0 - uC)), tR = jsMin(26, jsMax(AH + 1, tw1 - uC));
  const double oEnd = oMin - oMax;
  const Span rwS = widthAt(jsMax(oEnd + 2, oT1 - 6));
  const double rw0 = rwS.ok ? rwS.a : uC - 17, rw1 = rwS.ok ? rwS.b : uC + 14;
  const double rL = jsMax(-26, jsMin(-6, rw0 - uC)), rR = jsMin(26, jsMax(6, rw1 - uC));

  const double EAVE = 21.0, RIDGE = 27.4, AISLE = 11.0;  // :160
  slab(0, (FO + oT0) / 2, -3, EAVE, 2 * NH, oT0 - FO, PINK, ST);
  for (double s : {-1.0, 1.0}) {
    const double uA = s * (NH + AH) / 2;
    slab(uA, (FO - 8 + oT0) / 2, -3, AISLE, AH - NH, oT0 - (FO - 8), PINK, ST);
    const double AL = AISLE + 3.5;
    quad({{s * NH, FO - 8, AL}, {s * NH, oT0, AL}, {s * (AH + 0.4), oT0, AISLE}, {s * (AH + 0.4), FO - 8, AISLE}}, TILE, TL, P(0, oTm, 0));
    quad({{s * NH, FO - 8 + 0.02, AL}, {s * (AH + 0.4), FO - 8 + 0.02, AISLE}, {s * NH, FO - 8 + 0.02, AISLE}, {s * NH, FO - 8 + 0.02, AISLE}}, PINK, ST, P(0, oTm, 0));
    const double hd = s > 0 ? HT : HT + M_PI;
    corbelTable(s * AH, FO - 8, s * AH, oT0, hd, AISLE);
    corbelTable(s * NH, FO, s * NH, oT0, hd, EAVE);
    const double bays = jsMax(2, jsMin(9, jsRound((oT0 - FO - 2) / 4.6)));
    for (int k = 0; k < (int)bays; k++) {
      const double o = FO - 2 + ((k + 0.5) / bays) * (oT0 - FO + 2);
      for (double d : {-0.75, 0.75}) lancet(out, at(s * (NH + 0.05), o + d), hd, 15.2, 1.0, 4.4, "round", WHITE, GLASS_C);
      lancet(out, at(s * (AH + 0.05), o), hd, 3.6, 1.4, 4.6, "round", WHITE, GLASS_C);
    }
  }
  {  // :183
    const double us0[2] = {chapelLx, UT + T}, us1[2] = {-(UT + T), chapelR};
    for (int ci = 0; ci < 2; ci++) {
      const double u0 = us0[ci], u1 = us1[ci];
      if (u1 - u0 < 1) continue;
      const double um = (u0 + u1) / 2;
      slab(um, FO - 1 - 4, -3, AISLE, u1 - u0, 8, PINK, ST);
      corbelTable(u0, FO - 1, u1, FO - 1, H, AISLE);
      const double outer = u0 < 0 ? u0 : u1;
      corbelTable(outer, FO - 1, outer, FO - 9, u0 < 0 ? HT + M_PI : HT, AISLE);
      lancet(out, at(um, FO - 1 + 0.05), H, 3.8, 1.5, 5.0, "round", WHITE, GLASS_C);
      lancet(out, at(outer + (u0 < 0 ? -0.05 : 0.05), FO - 5), u0 < 0 ? HT + M_PI : HT, 3.8, 1.3, 4.4, "round", WHITE, GLASS_C);
    }
  }
  quad({{-NH - 0.5, FO + 0.2, EAVE}, {-NH - 0.5, oT1, EAVE}, {0, oT1, RIDGE}, {0, FO + 0.2, RIDGE}}, TILE, TL);  // :195
  quad({{0, FO + 0.2, RIDGE}, {0, oT1, RIDGE}, {NH + 0.5, oT1, EAVE}, {NH + 0.5, FO + 0.2, EAVE}}, TILE, TL);

  slab(0, FO - 0.3, -3, EAVE, 2 * NH + 0.2, 0.6, PINK, ST);  // :199
  gableEnd(out, at(0, FO), H, NH + 0.1, EAVE, 29.6 - EAVE, PINK, "stucco", WHITE);
  crossFinial(out, at(0, FO - 0.2), 29.6, 1.6, COPPER);
  const double NX = FO + 1.6;
  slab(0, (FO + NX) / 2, -3, 9.0, 2 * NH, NX - FO, PINK, ST);
  { PortalOpts po; po.orders = 3; portal(out, at(0, NX), H, 4.2, 6.6, "round", WHITE, po); }
  for (double s : {-1.0, 1.0}) { PortalOpts po; po.orders = 2; portal(out, at(s * 5.7, NX), H, 2.9, 5.2, "round", WHITE, po); }
  for (double u : {-3.1, 3.1, -8.0, 8.0}) colonette(u, NX + 0.3, G, 6.2, 0.22, WHITE);
  for (double u : {-5.7, 5.7}) slab(u, NX + 0.1, 6.1, 6.9, 3.6, 0.3, WHITE, TR);
  slab(0, NX + 0.1, 8.3, 9.0, 2 * NH + 0.2, 0.45, WHITE, TR);
  corbelTable(-NH, NX, NH, NX, H, 8.4);
  quad({{-NH - 0.4, NX + 0.45, 9.0}, {NH + 0.4, NX + 0.45, 9.0}, {NH, FO + 0.1, 10.7}, {-NH, FO + 0.1, 10.7}}, TILE, TL);  // :203
  quad({{-3.4, NX + 0.5, 9.0}, {3.4, NX + 0.5, 9.0}, {0, NX + 0.5, 11.6}, {0, NX + 0.5, 11.6}}, PINK, ST);
  for (double s : {-1.0, 1.0}) {
    if (s > 0) quad({{0, NX + 0.55, 11.7}, {0, FO, 12.6}, {3.6, FO, 10.7}, {3.6, NX + 0.55, 8.9}}, TILE, TL);
    else quad({{-3.6, NX + 0.55, 8.9}, {-3.6, FO, 10.7}, {0, FO, 12.6}, {0, NX + 0.55, 11.7}}, TILE, TL);
  }
  const int RISERS = 12; const double RISE = 0.15, TREAD = 0.32;  // :210
  for (int k = 0; k < RISERS; k++) slab(0, NX + 0.2 + (RISERS - k) * TREAD - TREAD / 2, G, G + (k + 1) * RISE, 2 * NH + 1 - k * 0.06, TREAD, STEP, surfaceTag("concrete"));
  const auto stepTop = [&](double o) -> double { return G + jsMax(0, jsMin(RISERS, RISERS - (o - NX - 0.2) / TREAD)) * RISE; };
  for (double u : {-5.9, -1.5, 1.5, 5.9}) {
    for (int k = 0; k < 4; k++) { const double o = NX + 0.4 + k * 1.2; const double y = stepTop(o); const V3 p = P(u, o, 0); box(out, p[0], (y + y + 0.95) / 2, p[2], 0.03, 0.475, 0.03, IRON, MT); }
    const V3 a = P(u, NX + 0.4, stepTop(NX + 0.4) + 0.95), b = P(u, NX + 4.0, stepTop(NX + 4.0) + 0.95);
    const V3 m{(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2};
    const double L = jsHypot({a[0] - b[0], a[1] - b[1], a[2] - b[2]});
    const V3 dir{(b[0] - a[0]) / L, (b[1] - a[1]) / L, (b[2] - a[2]) / L};
    const V3 sx{-dir[2], 0, dir[0]};
    out.quad({V3{m[0] - dir[0] * L / 2 - sx[0] * 0.03, m[1] - dir[1] * L / 2, m[2] - dir[2] * L / 2 - sx[2] * 0.03},
              V3{m[0] + dir[0] * L / 2 - sx[0] * 0.03, m[1] + dir[1] * L / 2, m[2] + dir[2] * L / 2 - sx[2] * 0.03},
              V3{m[0] + dir[0] * L / 2 + sx[0] * 0.03, m[1] + dir[1] * L / 2 + 0.05, m[2] + dir[2] * L / 2 + sx[2] * 0.03},
              V3{m[0] - dir[0] * L / 2 + sx[0] * 0.03, m[1] - dir[1] * L / 2 + 0.05, m[2] - dir[2] * L / 2 + sx[2] * 0.03}}, V3{0, 1, 0}, UV, IRON, MT);
  }
  { RoseOpts ro; ro.spokes = 12; ro.wheel = true; ro.glass = GLASS_C; roseWindow(out, at(0, FO), H, 15.8, 3.0, WHITE, ro); }  // :231
  for (int i = 0; i < 24; i++) {
    const double a0 = (i / 24.0) * M_PI * 2, a1 = ((i + 1) / 24.0) * M_PI * 2;
    quad({{jsCos(a0) * 3.3, FO + 0.1, 15.8 + jsSin(a0) * 3.3}, {jsCos(a0) * 3.8, FO + 0.1, 15.8 + jsSin(a0) * 3.8},
          {jsCos(a1) * 3.8, FO + 0.1, 15.8 + jsSin(a1) * 3.8}, {jsCos(a1) * 3.3, FO + 0.1, 15.8 + jsSin(a1) * 3.3}}, WHITE, TR);
  }
  slab(0, FO + 0.08, 20.0, 22.6, 13.0, 0.1, PINK_DEEP, ST);  // :238
  for (int k = 0; k <= 8; k++) { const double u = -6 + k * 1.5; if (std::fabs(u) > 1.2) colonette(u, FO + 0.3, 20.0, 22.6, 0.16, WHITE); }
  slab(0, FO + 0.3, 22.6, 23.3, 13.4, 0.6, WHITE, TR);
  slab(0, FO + 0.3, 19.5, 20.0, 13.4, 0.6, WHITE, TR);
  slab(0, FO + 0.45, 19.5, 23.3, 2.8, 0.9, WHITE, TR);
  slab(0, FO + 0.9, 20.2, 22.7, 1.3, 0.1, GLASS_C, 0);
  quad({{-1.8, FO + 0.9, 23.3}, {1.8, FO + 0.9, 23.3}, {0, FO + 0.9, 24.5}, {0, FO + 0.9, 24.5}}, WHITE, TR);
  quad({{-1.8, FO + 0.9, 23.3}, {0, FO + 0.9, 24.5}, {0, FO, 24.5}, {-1.8, FO, 23.3}}, TILE, TL);
  quad({{1.8, FO, 23.3}, {0, FO, 24.5}, {0, FO + 0.9, 24.5}, {1.8, FO + 0.9, 23.3}}, TILE, TL);

  for (double s : {-1.0, 1.0}) {  // :248
    const double uT = s * UT, oT = -T;
    slab(uT, oT, -3, 36.8, 2 * T, 2 * T, PINK, ST);
    for (double y : {22.3, 30.8}) slab(uT, oT, y, y + 0.35, 2 * T + 0.3, 2 * T + 0.3, WHITE, TR);
    corbelTable(uT - T, 0, uT + T, 0, H, 36.8);
    corbelTable(uT + T, 0, uT + T, -2 * T, HT, 36.8);
    corbelTable(uT + T, -2 * T, uT - T, -2 * T, H + M_PI, 36.8);
    corbelTable(uT - T, -2 * T, uT - T, 0, HT + M_PI, 36.8);
    slab(uT, oT, 36.8, 37.6, 2 * T + 0.7, 2 * T + 0.7, WHITE, TR);
    const double r = T + 0.45, y0 = 37.6, y1 = 42.6;
    const double c[4][2] = {{uT - r, oT - r}, {uT + r, oT - r}, {uT + r, oT + r}, {uT - r, oT + r}};
    for (int k = 0; k < 4; k++) quad({{c[k][0], c[k][1], y0}, {c[(k + 1) % 4][0], c[(k + 1) % 4][1], y0}, {uT, oT, y1}, {uT, oT, y1}}, TILE, TL, P(uT, oT, 0));
    { const V3 p = P(uT, oT, 0); prism(out, p[0], p[2], y1 - 0.1, y1 + 0.5, 0.25, 8, COPPER, MT, 0.12); }
    crossFinial(out, at(uT, oT), y1 + 0.4, 1.5, COPPER);
    struct FaceD { double fu, fo, hd; };
    const FaceD faces[4] = {{uT, 0, H}, {uT + s * T, oT, s > 0 ? HT : HT + M_PI}, {uT, -2 * T, H + M_PI}, {uT - s * T, oT, s > 0 ? HT + M_PI : HT}};
    for (int fi = 0; fi < 4; fi++) {
      const double fu = faces[fi].fu, fo = faces[fi].fo, hd = faces[fi].hd;
      const auto dd = dirUO(hd);
      const double ox = dd[0], oz = dd[1];
      const auto face = [&](double d, double pr) -> P2 { return at(fu + oz * d + ox * pr, fo - ox * d + oz * pr); };
      if (fi < 2) for (double d : {-0.8, 0.8}) lancet(out, face(d, 0.05), hd, 11.0, 0.7, 3.6, "round", WHITE, GLASS_C);
      const double ybh[2][2] = {{23.2, 4.0}, {31.8, 4.6}};
      for (int bi = 0; bi < 2; bi++) {
        const double yb = ybh[bi][0], h = ybh[bi][1];
        const P2 p = face(0, 0.03);
        boxAlong(out, p.x, yb + h / 2 + 0.3, p.z, 2.55, h / 2 + 0.3, 0.03, hd, PINK_DEEP, ST);
        for (double d : {-1.6, 0.0, 1.6}) lancet(out, face(d, 0.08), hd, yb, 1.15, h, "round", WHITE, GLASS_C);
        for (double d : {-2.4, -0.8, 0.8, 2.4}) { const P2 q = face(d, 0.28); prism(out, q.x, q.z, yb, yb + h * 0.62, 0.15, 6, WHITE, TR); }
      }
      for (double d : {-1.1, 1.1}) { RoseOpts ro; ro.spokes = 2; ro.glass = GLASS_C; roseWindow(out, face(d, 0.05), hd, 29.4, 0.45, WHITE, ro); }
    }
  }

  slab((tL + tR) / 2, oTm, -3, EAVE, tR - tL, oT0 - oT1, PINK, ST);  // :281
  quad({{tL - 0.5, oT0 + 0.5, EAVE}, {tR + 0.5, oT0 + 0.5, EAVE}, {tR + 0.5, oTm, RIDGE}, {tL - 0.5, oTm, RIDGE}}, TILE, TL);
  quad({{tL - 0.5, oTm, RIDGE}, {tR + 0.5, oTm, RIDGE}, {tR + 0.5, oT1 - 0.5, EAVE}, {tL - 0.5, oT1 - 0.5, EAVE}}, TILE, TL);
  {
    const double tu[2] = {tL, tR}, thd[2] = {HT + M_PI, HT};
    for (int ti = 0; ti < 2; ti++) {
      const double u = tu[ti], hd = thd[ti];
      const double sgn = hd == HT ? 1 : -1;
      gableEnd(out, at(u + sgn * 0.02, oTm), hd, (oT0 - oT1) / 2 + 0.3, EAVE, RIDGE - EAVE, PINK, "stucco", WHITE);
      { RoseOpts ro; ro.spokes = 8; ro.glass = GLASS_C; roseWindow(out, at(u + sgn * 0.06, oTm), hd, EAVE + 2.8, 1.8, WHITE, ro); }
      corbelTable(u, oT0, u, oT1, hd, EAVE);
      for (double d : {-4.5, 0.0, 4.5}) lancet(out, at(u + sgn * 0.05, oTm + d), hd, 7.5, 1.5, 7.0, "round", WHITE, GLASS_C);
      for (double d : {-7.5, -2.5, 2.5, 7.5}) lancet(out, at(u + sgn * 0.05, oTm + d), hd, 2.0, 1.2, 3.2, "round", WHITE, GLASS_C);
    }
  }
  {
    const double oo[2] = {oT0, oT1}, ohd[2] = {H, H + M_PI};
    for (int oi = 0; oi < 2; oi++) {
      const double o = oo[oi], hd = ohd[oi];
      const double ua[2] = {tL, AH}, ub[2] = {-AH, tR};
      for (int ui = 0; ui < 2; ui++) {
        const double u0 = ua[ui], u1 = ub[ui];
        if (u1 - u0 < 2) continue;
        corbelTable(hd == H ? u0 : u1, o, hd == H ? u1 : u0, o, hd, EAVE);
        const double n = jsMax(1, jsRound((u1 - u0) / 4));
        for (int k = 0; k < (int)n; k++) lancet(out, at(u0 + ((k + 0.5) / n) * (u1 - u0), o + (hd == H ? 0.05 : -0.05)), hd, 8, 1.3, 6, "round", WHITE, GLASS_C);
      }
    }
  }
  const double DR = jsMin(8.2, (oT0 - oT1) / 2 - 1.5);  // :305
  const double DT = 31.6;
  polyDrum(0, oTm, EAVE - 1, DT, DR, DR, 8, PINK, ST);
  for (int k = 0; k < 8; k++) {
    const double am = (k / 8.0) * M_PI * 2;
    const auto dd = dirUO(H + am);
    const double ox = dd[0], oz = dd[1], rf = DR * jsCos(M_PI / 8);
    const double fu = jsSin(am) * rf, fo = oTm + jsCos(am) * rf;
    for (double d : {-1.3, 1.3}) lancet(out, at(fu + ox * 0.05 + oz * d, fo + oz * 0.05 - ox * d), H + am, DT - 4.2, 1.1, 3.0, "round", WHITE, GLASS_C);
  }
  polyDrum(0, oTm, DT - 0.7, DT, DR + 0.25, DR + 0.25, 8, WHITE, TR);
  polyDrum(0, oTm, DT, DT + 0.3, DR + 0.6, DR + 0.6, 8, WHITE, TR, true);
  polyDrum(0, oTm, DT + 0.3, DT + 3.6, DR + 0.6, 1.6, 8, TILE, TL, true);
  polyDrum(0, oTm, DT + 3.6, DT + 5.9, 1.45, 1.45, 8, PINK, ST);
  for (int k = 0; k < 8; k++) {
    const double a = ((k + 0.5) / 8) * M_PI * 2, am = (k / 8.0) * M_PI * 2;
    const V3 q = P(jsSin(am) * 1.47, oTm + jsCos(am) * 1.47, 0);
    boxAlong(out, q[0], DT + 4.75, q[2], 0.38, 0.85, 0.03, H + am, GLASS_C, 0);
    const V3 c = P(jsSin(a) * 1.5, oTm + jsCos(a) * 1.5, 0);
    prism(out, c[0], c[2], DT + 3.7, DT + 5.8, 0.12, 6, WHITE, TR);
  }
  polyDrum(0, oTm, DT + 5.9, DT + 6.25, 1.9, 1.9, 8, WHITE, TR, true);
  polyDrum(0, oTm, DT + 6.25, DT + 7.9, 1.9, 0.0, 8, TILE, TL);
  crossFinial(out, at(0, oTm), DT + 7.9, 1.2, COPPER);

  const double RA = jsMin(7.5, (tR - tL) * 0.2), RB = RA + 3.0;  // :335
  const double rearD = oT1 - oEnd;
  slab((rL + rR) / 2, (oT1 + oEnd) / 2, -3, 8.0, rR - rL, rearD, PINK, ST);
  corbelTable(rR, oT1, rR, oEnd, HT, 8.0);
  corbelTable(rL, oEnd, rL, oT1, HT + M_PI, 8.0);
  corbelTable(rR, oEnd, rL, oEnd, H + M_PI, 8.0);
  {
    const double ru[2] = {rR, rL}, rhd[2] = {HT, HT + M_PI};
    for (int ri = 0; ri < 2; ri++) {
      const double u = ru[ri], hd = rhd[ri];
      const double n = jsMax(1, jsMin(8, jsRound(rearD / 3.2)));
      for (int k = 0; k < (int)n; k++) for (double y : {1.6, 4.6}) {
        const P2 p = at(u + (hd == HT ? 0.03 : -0.03), oT1 - ((k + 0.5) / n) * rearD);
        boxAlong(out, p.x, y + 0.9, p.z, 0.7, 0.9, 0.03, hd, GLASS_C, 0);
      }
    }
  }
  {
    const double n = jsMax(1, jsMin(12, jsRound((rR - rL) / 3.2)));
    for (int k = 0; k < (int)n; k++) for (double y : {1.6, 4.6}) {
      const P2 p = at(rL + ((k + 0.5) / n) * (rR - rL), oEnd - 0.03);
      boxAlong(out, p.x, y + 0.9, p.z, 0.7, 0.9, 0.03, H + M_PI, GLASS_C, 0);
    }
  }
  using WinFn = std::function<void(double, double, double, double)>;
  const auto apseRing = [&](double r, int n, double y0, double y1, const Rgb& c, double tag, const WinFn& win) {  // :362
    for (int k = 0; k < n; k++) {
      const double a0 = -M_PI / 2 + (k / (double)n) * M_PI, a1 = -M_PI / 2 + ((k + 1) / (double)n) * M_PI;
      const double p0[2] = {r * jsSin(a0), oT1 - r * jsCos(a0)}, p1[2] = {r * jsSin(a1), oT1 - r * jsCos(a1)};
      quad({{p0[0], p0[1], y0}, {p1[0], p1[1], y0}, {p1[0], p1[1], y1}, {p0[0], p0[1], y1}}, c, tag, P(0, oT1, 0));
      if (win) {
        const double am = (a0 + a1) / 2;
        const double dx = jsSin(am), dz = -jsCos(am);
        const double hd = jsAtan2(tx * dx + nx * dz, tz * dx + nz * dz);
        win(r * jsSin(am) + dx * 0.05, oT1 - r * jsCos(am) + dz * 0.05, hd, jsHypot({p1[0] - p0[0], p1[1] - p0[1]}));
      }
    }
  };
  apseRing(RB, 11, -3, AISLE, PINK, ST, [&](double u, double o, double hd, double w) { lancet(out, at(u, o), hd, 3.6, jsMin(1.4, w * 0.45), 4.4, "round", WHITE, GLASS_C); });
  apseRing(RB + 0.2, 11, AISLE - 0.5, AISLE, WHITE, TR, WinFn());
  for (int k = 0; k < 11; k++) {
    const double a0 = -M_PI / 2 + (k / 11.0) * M_PI, a1 = -M_PI / 2 + ((k + 1) / 11.0) * M_PI;
    const double ro = RB + 0.4, ri = RA + 0.3, AT = AISLE + 2.4;
    quad({{ro * jsSin(a0), oT1 - ro * jsCos(a0), AISLE}, {ro * jsSin(a1), oT1 - ro * jsCos(a1), AISLE},
          {ri * jsSin(a1), oT1 - ri * jsCos(a1), AT}, {ri * jsSin(a0), oT1 - ri * jsCos(a0), AT}}, TILE, TL, P(0, oT1, 0));
  }
  const double APSE = 20.0;
  apseRing(RA, 9, AISLE - 1, APSE, PINK, ST, [&](double u, double o, double hd, double w) { lancet(out, at(u, o), hd, 13.6, jsMin(2.3, w * 0.6), 5.6, "round", WHITE, PINK_DEEP); });
  apseRing(RA + 0.25, 9, APSE - 0.6, APSE, WHITE, TR, WinFn());
  for (int k = 0; k < 9; k++) {
    const double a0 = -M_PI / 2 + (k / 9.0) * M_PI, a1 = -M_PI / 2 + ((k + 1) / 9.0) * M_PI;
    quad({{(RA + 0.5) * jsSin(a0), oT1 - (RA + 0.5) * jsCos(a0), APSE}, {(RA + 0.5) * jsSin(a1), oT1 - (RA + 0.5) * jsCos(a1), APSE}, {0, oT1 + 1.5, 25.0}, {0, oT1 + 1.5, 25.0}}, TILE, TL, P(0, oT1, 0));
  }
  crossFinial(out, at(0, oT1 + 1.5), 25.0, 1.0, COPPER);
}

}  // namespace sf_lmt21_stanne_ts
}  // namespace geo
