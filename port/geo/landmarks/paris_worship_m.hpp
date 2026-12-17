// landmarks/paris/worship.ts — egliseArmenienneIssy (:2808), egliseSaintNicolasBoulogne (:2918), egliseSaintSeraphinSarov (:3021). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_l.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:2790-2806 constants (KAN_*)
constexpr double KAN_W_MAX = 17, KAN_D_MAX = 13.4, KAN_H = 9.6, KAN_INSET_SIDE = 3.0, KAN_INSET_FRONT = 0.7, KAN_INSET_BACK = 1.0, KAN_PIER_U0 = 0.30,
                 KAN_PIER_U1 = 0.47, KAN_PIER_H = 11.2, KAN_PIER_OUT = 0.5, KAN_TOWER_H = 12.8, KAN_STAIR_N = 5, KAN_STAIR_RISE = 0.2, KAN_STAIR_RUN = 0.5,
                 KAN_WIN_W = 0.42, KAN_WIN_PITCH = 1.05;
// worship.ts:2904-2917 constants (SNB_*)
constexpr double SNB_STREET_X = 0, SNB_STREET_Z = 1, SNB_EAVES = 3.5, SNB_RIDGE = 6.6, SNB_OVER = 0.35, SNB_DOOR_W = 1.7, SNB_DOOR_H = 2.6, SNB_WIN_W = 1.5,
                 SNB_WIN_Y0 = 3.0, SNB_WIN_Y1 = 5.0, SNB_ARCH_T = 0.28, SNB_STEPS = 3, SNB_STEP_D = 0.32, SNB_DOME_R = 0.55, SNB_DOME_U = 1.0;
// worship.ts:3007-3020 constants (SSS_*)
constexpr double SSS_STREET_X = 0, SSS_STREET_Z = 1, SSS_EAVES = 3.0, SSS_RIDGE = 4.9, SSS_OVER = 0.4, SSS_HALL = 0.62, SSS_APEX = 4.4, SSS_DOOR_W = 1.0,
                 SSS_DOOR_H = 2.1, SSS_DRUM_R = 0.6, SSS_DRUM_H = 0.9, SSS_DOME_R = 1.05, SSS_DOME_U = 0.4;

// the span of the ring along direction t (worship.ts:2939 spanU)
inline double swSpanU(const Ring& wring, double t) {
  const double c = jsCos(t), s = jsSin(t);
  double mx = -INFINITY, mn = INFINITY;
  for (const P2& p : wring) { const double u = p.x * c + p.z * s; mx = jsMax(mx, u); mn = jsMin(mn, u); }
  return mx - mn;
}
}  // namespace worship_more_ts

// worship.ts:2808 egliseArmenienneIssy
inline void egliseArmenienneIssy(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb slate = hex("#4b5058"), slateD = hex("#3c4148"), roofC = hex("#565b63"), stone = hex("#d3c7a8"), stoneD = hex("#bfb392"),
            glass = hex("#26364a"), dark = hex("#1f1c1a"), gold = hex("#b9953a");
  const double MET = surfaceTag("metal"), CON = surfaceTag("concrete");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:2813-2817
  const int n = (int)ring.size();
  OutQuad quad{out};
  auto dir = [&](int i) -> double { const P2& p = ring[i % n]; const P2& q = ring[(i + 1) % n]; return jsAtan2(q.z - p.z, q.x - p.x); };  // worship.ts:2828
  auto angDiff = [&](double a, double b) -> double { return std::fabs(jsAtan2(jsSin(a - b), jsCos(a - b))); };
  int bStart = 0, bCount = 1; double bLen = 0;
  for (int s = 0; s < n; s++) {
    int cnt = 1; double len = jsHypot({ring[(s + 1) % n].x - ring[s].x, ring[(s + 1) % n].z - ring[s].z});
    while (cnt < n - 1 && angDiff(dir(s + cnt), dir(s)) < 0.14) { const P2& p = ring[(s + cnt) % n]; const P2& q = ring[(s + cnt + 1) % n]; len += jsHypot({q.x - p.x, q.z - p.z}); cnt++; }
    if (cnt > bCount || (cnt == bCount && len > bLen)) { bStart = s; bCount = cnt; bLen = len; }
  }
  const P2 A = ring[bStart], B = ring[(bStart + bCount) % n];
  const double Lab = jsHypot({B.x - A.x, B.z - A.z});
  const double ux = (B.x - A.x) / Lab, uz = (B.z - A.z) / Lab;
  const double ox = uz, oz = -ux;
  double dMax = 0;  // worship.ts:2840
  for (const P2& r : ring) dMax = jsMax(dMax, -((r.x - A.x) * ox + (r.z - A.z) * oz));
  const double W = jsMin(Lab, KAN_W_MAX), D = jsMin(dMax - 0.3, KAN_D_MAX), H = KAN_H;
  auto P = [&](double u, double y, double v) -> V { return {A.x + ux * u - ox * v, y, A.z + uz * u - oz * v}; };
  const V oS = {ox, 0, oz}, oB = {-ox, 0, -oz}, oL = {-ux, 0, -uz}, oR = {ux, 0, uz};
  const double iS = KAN_INSET_SIDE, iF = KAN_INSET_FRONT, iB = KAN_INSET_BACK;  // worship.ts:2846
  const double Y0 = 0, Y1 = 2.6;
  quad({P(0, Y0, 0), P(W, Y0, 0), P(W, Y1, 0), P(0, Y1, 0)}, oS, slate, MET);
  quad({P(0, Y0, D), P(W, Y0, D), P(W, Y1, D), P(0, Y1, D)}, oB, slate, MET);
  quad({P(0, Y0, 0), P(0, Y0, D), P(0, Y1, D), P(0, Y1, 0)}, oL, slate, MET);
  quad({P(W, Y0, 0), P(W, Y0, D), P(W, Y1, D), P(W, Y1, 0)}, oR, slate, MET);
  quad({P(0, Y1, 0), P(W, Y1, 0), P(W - iS, H, iF), P(iS, H, iF)}, V{ox, 0.3, oz}, slate, MET);
  quad({P(0, Y1, D), P(W, Y1, D), P(W - iS, H, D - iB), P(iS, H, D - iB)}, V{-ox, 0.3, -oz}, slateD, MET);
  quad({P(0, Y1, 0), P(0, Y1, D), P(iS, H, D - iB), P(iS, H, iF)}, V{-ux - 0.0, 0.6, -uz}, slateD, MET);
  quad({P(W, Y1, 0), P(W, Y1, D), P(W - iS, H, D - iB), P(W - iS, H, iF)}, V{ux, 0.6, uz}, slateD, MET);
  quad({P(iS, H, iF), P(W - iS, H, iF), P(W - iS, H, D - iB), P(iS, H, D - iB)}, V{0, 1, 0}, roofC, MET);
  auto slit = [&](double u, double y0, double y1) {  // worship.ts:2863
    auto f = [&](double y) -> double { return y <= Y1 ? 0 : (y - Y1) / (H - Y1); };
    auto uu = [&](double y) -> double { return u * (1 - (2 * iS * f(y)) / W) + iS * f(y); };
    auto vv = [&](double y) -> double { return iF * f(y) + 0.05; };
    auto a = [&](double y) -> V { return P(uu(y) - KAN_WIN_W / 2, y, vv(y)); };
    auto b = [&](double y) -> V { return P(uu(y) + KAN_WIN_W / 2, y, vv(y)); };
    quad({a(y0), b(y0), b(y1), a(y1)}, V{ox, 0.3, oz}, glass, 0);
  };
  const double pierU0 = W * KAN_PIER_U0, pierU1 = W * KAN_PIER_U1;  // worship.ts:2871
  for (double u = 1.2; u < W - 1.0; u += KAN_WIN_PITCH) {
    if (u > pierU0 - 0.6 && u < pierU1 + 0.6) continue;
    const bool rightWing = u > pierU1;
    const std::vector<std::array<double, 2>> ys = rightWing ? std::vector<std::array<double, 2>>{{0.5, 2.4}, {3.6, 6.6}} : std::vector<std::array<double, 2>>{{3.6, 6.4}};
    for (const auto& yy : ys) if (!(rightWing == false && u > 3.6 && yy[0] < 1)) slit(u, yy[0], yy[1]);
  }
  for (const auto& uy : {std::array<double, 3>{1.4, 0.5, 2.4}, std::array<double, 3>{2.6, 0.5, 2.4}}) slit(uy[0], uy[1], uy[2]);
  const double pw = pierU1 - pierU0;  // worship.ts:2880
  auto sbox = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& col) {
    quad({P(u0, y0, v0), P(u1, y0, v0), P(u1, y1, v0), P(u0, y1, v0)}, oS, col, CON);
    quad({P(u0, y0, v1), P(u1, y0, v1), P(u1, y1, v1), P(u0, y1, v1)}, oB, col, CON);
    quad({P(u0, y0, v0), P(u0, y0, v1), P(u0, y1, v1), P(u0, y1, v0)}, oL, col, CON);
    quad({P(u1, y0, v0), P(u1, y0, v1), P(u1, y1, v1), P(u1, y1, v0)}, oR, col, CON);
    quad({P(u0, y1, v0), P(u1, y1, v0), P(u1, y1, v1), P(u0, y1, v1)}, V{0, 1, 0}, col, CON);
  };
  sbox(pierU0, pierU1, -KAN_PIER_OUT, 2.4, 0, KAN_PIER_H, stone);
  sbox(pierU0 - 0.15, pierU1 + 0.15, -KAN_PIER_OUT - 0.1, 2.4, KAN_PIER_H - 0.25, KAN_PIER_H + 0.1, stoneD);
  const double fz = -KAN_PIER_OUT - 0.04, uc = (pierU0 + pierU1) / 2;
  quad({P(uc - 0.9, 1.0, fz), P(uc + 0.9, 1.0, fz), P(uc + 0.9, 3.4, fz), P(uc - 0.9, 3.4, fz)}, oS, dark, 0);
  quad({P(uc - 0.06 - 0.12, 7.0, fz), P(uc + 0.18, 7.0, fz), P(uc + 0.18, 10.0, fz), P(uc - 0.18, 10.0, fz)}, oS, stoneD, CON);
  quad({P(uc - 0.9, 8.6, fz), P(uc + 0.9, 8.6, fz), P(uc + 0.9, 9.0, fz), P(uc - 0.9, 9.0, fz)}, oS, stoneD, CON);
  for (const std::array<double, 2> ab : {std::array<double, 2>{uc - pw * 0.4, uc - 0.2}, std::array<double, 2>{uc + 0.2, uc + pw * 0.4}}) {
    const double a = ab[0], b = ab[1];
    quad({P(a, 4.0, fz), P(b, 4.0, fz), P(b, 5.0, fz), P(a, 5.0, fz)}, oS, gold, 0);
  }
  for (int s = 0; s < (int)KAN_STAIR_N; s++) {  // worship.ts:2899
    const double v0 = -KAN_PIER_OUT - (KAN_STAIR_N - s) * KAN_STAIR_RUN;
    sbox(uc - 1.3, uc + 1.3, v0, -KAN_PIER_OUT + 0.02, 0, (s + 1) * KAN_STAIR_RISE, stoneD);
  }
  sbox(pierU0 - 2.0, pierU0 - 0.2, D - 4.5, D - 2.3, H - 0.1, KAN_TOWER_H, stone);
  sbox(pierU1 + 2.2, pierU1 + 4.0, D - 4.5, D - 2.5, H - 0.1, KAN_TOWER_H - 0.6, stone);
  capPolygon(out, ring, 0.05, slateD, CON);  // worship.ts:2903
}

// worship.ts:2918 egliseSaintNicolasBoulogne
inline void egliseSaintNicolasBoulogne(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb cream = hex("#d8c9a2"), roofC = hex("#5a4a3c"), brown = hex("#6a3a22"), wood = hex("#b98a52"), glass = hex("#6a7a8a"),
            teal = hex("#4a9aa0"), gold = hex("#d6b04a"), stone = hex("#9a958a");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal"), PLK = surfaceTag("planks");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:2923-2927
  double th0 = swMinAreaTheta(wring);
  if (swSpanU(wring, th0) < swSpanU(wring, th0 + M_PI / 2)) th0 += M_PI / 2;  // worship.ts:2939
  const double sd = jsCos(th0) * SNB_STREET_X + jsSin(th0) * SNB_STREET_Z;
  const double fs = sd >= 0 ? 1 : -1;
  const double ct = jsCos(th0), st = jsSin(th0);
  RotQuad quad{out, ct, st};
  const auto toW = [&](double a, double b) { return quad.toW(a, b); };
  Ring ring;
  for (const P2& r : wring) ring.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct});
  const auto e0 = swExt4(ring);
  const double umin = e0[0], umax = e0[1], vmin = e0[2], vmax = e0[3];
  const double vc = (vmin + vmax) / 2, uF = fs > 0 ? umax : umin, hw = (vmax - vmin) / 2, nF = fs;
  auto uAt = [&](double t) -> double { return uF - fs * t; };
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {  // worship.ts:2958
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, SNB_EAVES, q.z}, V{p.x, SNB_EAVES, p.z}}, V{(q.z - p.z) / L, 0, -(q.x - p.x) / L}, cream, STU);
  }
  capPolygon(out, wring, SNB_EAVES, roofC, MET);
  const double rhw = hw + SNB_OVER, ru0 = umin - SNB_OVER, ru1 = umax + SNB_OVER, rise = SNB_RIDGE - SNB_EAVES, sl = jsHypot({rhw, rise});
  quad({V{ru0, SNB_EAVES - 0.1, vc - rhw}, V{ru1, SNB_EAVES - 0.1, vc - rhw}, V{ru1, SNB_RIDGE, vc}, V{ru0, SNB_RIDGE, vc}}, V{0, rhw / sl, -rise / sl}, roofC, MET);
  quad({V{ru0, SNB_EAVES - 0.1, vc + rhw}, V{ru1, SNB_EAVES - 0.1, vc + rhw}, V{ru1, SNB_RIDGE, vc}, V{ru0, SNB_RIDGE, vc}}, V{0, rhw / sl, rise / sl}, roofC, MET);
  for (const double ue : {umin, umax}) {
    const double nx = ue == umin ? -1 : 1;
    quad({V{ue + nx * 0.02, SNB_EAVES, vc - hw}, V{ue + nx * 0.02, SNB_EAVES, vc + hw}, V{ue + nx * 0.02, SNB_RIDGE, vc}, V{ue + nx * 0.02, SNB_RIDGE, vc}}, V{nx, 0, 0}, cream, STU);
  }
  const double fu = uF + nF * 0.04, fu2 = uF + nF * 0.07;  // worship.ts:2973
  quad({V{fu, 0.3, vc - SNB_DOOR_W / 2}, V{fu, 0.3, vc + SNB_DOOR_W / 2}, V{fu, 0.3 + SNB_DOOR_H, vc + SNB_DOOR_W / 2}, V{fu, 0.3 + SNB_DOOR_H, vc - SNB_DOOR_W / 2}}, V{nF, 0, 0}, brown, PLK);
  quad({V{fu2, 0.3, vc - 0.03}, V{fu2, 0.3, vc + 0.03}, V{fu2, 0.3 + SNB_DOOR_H, vc + 0.03}, V{fu2, 0.3 + SNB_DOOR_H, vc - 0.03}}, V{nF, 0, 0}, stone, 0);
  quad({V{fu, SNB_WIN_Y0, vc - SNB_WIN_W / 2}, V{fu, SNB_WIN_Y0, vc + SNB_WIN_W / 2}, V{fu, SNB_WIN_Y1, vc + SNB_WIN_W / 2}, V{fu, SNB_WIN_Y1, vc - SNB_WIN_W / 2}}, V{nF, 0, 0}, glass, 0);
  auto arch = [&](double sg) {  // worship.ts:2979
    const std::array<std::array<double, 2>, 5> pts = {{{SNB_DOOR_H + 0.35, SNB_WIN_W / 2 + 0.55}, {SNB_WIN_Y0 + 0.6, SNB_WIN_W / 2 + 0.7}, {SNB_WIN_Y1 - 0.3, SNB_WIN_W / 2 + 0.3}, {SNB_WIN_Y1 + 0.5, SNB_WIN_W / 2 - 0.1}, {SNB_WIN_Y1 + 0.95, 0.12}}};
    for (size_t k = 0; k + 1 < pts.size(); k++) {
      const double y0 = pts[k][0], w0 = pts[k][1], y1 = pts[k + 1][0], w1 = pts[k + 1][1];
      quad({V{fu2, y0, vc + sg * w0}, V{fu2, y0, vc + sg * (w0 + SNB_ARCH_T)}, V{fu2, y1, vc + sg * (w1 + SNB_ARCH_T)}, V{fu2, y1, vc + sg * w1}}, V{nF, 0, 0}, wood, PLK);
    }
    quad({V{fu2, 0.3 + SNB_DOOR_H - 0.2, vc + sg * (SNB_DOOR_W / 2)}, V{fu2, 0.3 + SNB_DOOR_H - 0.2, vc + sg * (SNB_DOOR_W / 2 + SNB_ARCH_T)}, V{fu2, SNB_DOOR_H + 0.35, vc + sg * (SNB_WIN_W / 2 + 0.55 + SNB_ARCH_T)}, V{fu2, SNB_DOOR_H + 0.35, vc + sg * (SNB_WIN_W / 2 + 0.55)}}, V{nF, 0, 0}, wood, PLK);
  };
  arch(-1); arch(1);
  for (int k = 0; k < (int)SNB_STEPS; k++) {  // worship.ts:2989
    const double a = uF, b = uF + nF * SNB_STEP_D * (SNB_STEPS - k);
    const double lo = jsMin(a, b), hi = jsMax(a, b), h = 0.3 * (SNB_STEPS - k) / SNB_STEPS;
    quad({V{lo, h, vc - 1.6}, V{hi, h, vc - 1.6}, V{hi, h, vc + 1.6}, V{lo, h, vc + 1.6}}, V{0, 1, 0}, stone, 0);
    quad({V{b, 0, vc - 1.6}, V{b, 0, vc + 1.6}, V{b, h, vc + 1.6}, V{b, h, vc - 1.6}}, V{nF, 0, 0}, stone, 0);
  }
  {  // worship.ts:2996
    const auto w2 = toW(uAt(SNB_DOME_U), vc); const double wx = w2[0], wz = w2[1], y0 = SNB_RIDGE - 0.2;
    prism(out, wx, wz, y0, y0 + 0.5, SNB_DOME_R * 0.45, 8, cream, STU);
    prism(out, wx, wz, y0 + 0.5, y0 + 0.9, SNB_DOME_R * 0.9, 12, teal, MET, SNB_DOME_R);
    prism(out, wx, wz, y0 + 0.9, y0 + 1.7, SNB_DOME_R, 12, teal, MET, 0.05);
    prism(out, wx, wz, y0 + 1.7, y0 + 2.7, 0.04, 4, gold, MET);
    prism(out, wx, wz, y0 + 2.2, y0 + 2.28, 0.28, 4, gold, MET);
  }
}

// worship.ts:3021 egliseSaintSeraphinSarov
inline void egliseSaintSeraphinSarov(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb brown = hex("#5a3420"), zinc = hex("#4c5258"), white = hex("#e8e6df"), blue = hex("#8fa6c4"), gold = hex("#d6b04a"), glass = hex("#4a5a66");
  const double PLK = surfaceTag("planks"), MET = surfaceTag("metal"), STU = surfaceTag("stucco");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:3026-3030
  double th0 = swMinAreaTheta(wring);
  if (swSpanU(wring, th0) < swSpanU(wring, th0 + M_PI / 2)) th0 += M_PI / 2;  // worship.ts:3041
  const double fs = jsCos(th0) * SSS_STREET_X + jsSin(th0) * SSS_STREET_Z >= 0 ? 1 : -1;
  const double ct = jsCos(th0), st = jsSin(th0);
  RotQuad quad{out, ct, st};
  const auto toW = [&](double a, double b) { return quad.toW(a, b); };
  Ring ring;
  for (const P2& r : wring) ring.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct});
  const auto e0 = swExt4(ring);
  const double umin = e0[0], umax = e0[1], vmin = e0[2], vmax = e0[3];
  const double vc = (vmin + vmax) / 2, uF = fs > 0 ? umax : umin, uB = fs > 0 ? umin : umax, hw = (vmax - vmin) / 2;
  auto uAt = [&](double t) -> double { return uF - fs * t * (umax - umin); };
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {  // worship.ts:3061
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, SSS_EAVES, q.z}, V{p.x, SSS_EAVES, p.z}}, V{(q.z - p.z) / L, 0, -(q.x - p.x) / L}, brown, PLK);
  }
  capPolygon(out, wring, SSS_EAVES, zinc, MET);
  const double uJ = uAt(SSS_HALL), lo = jsMin(uF, uJ) - (fs > 0 ? 0 : 0), hi = jsMax(uF, uJ);
  const double ru0 = lo - (uF < uJ ? SSS_OVER : 0), ru1 = hi + (uF > uJ ? SSS_OVER : 0);
  const double rhw = hw + SSS_OVER, rise = SSS_RIDGE - SSS_EAVES, sl = jsHypot({rhw, rise});
  quad({V{ru0, SSS_EAVES - 0.1, vc - rhw}, V{ru1, SSS_EAVES - 0.1, vc - rhw}, V{ru1, SSS_RIDGE, vc}, V{ru0, SSS_RIDGE, vc}}, V{0, rhw / sl, -rise / sl}, zinc, MET);
  quad({V{ru0, SSS_EAVES - 0.1, vc + rhw}, V{ru1, SSS_EAVES - 0.1, vc + rhw}, V{ru1, SSS_RIDGE, vc}, V{ru0, SSS_RIDGE, vc}}, V{0, rhw / sl, rise / sl}, zinc, MET);
  const double nF = fs, fu = uF + nF * 0.03;  // worship.ts:3073
  quad({V{fu, SSS_EAVES, vc - hw}, V{fu, SSS_EAVES, vc + hw}, V{fu, SSS_RIDGE, vc}, V{fu, SSS_RIDGE, vc}}, V{nF, 0, 0}, brown, PLK);
  quad({V{fu, 0, vc - SSS_DOOR_W / 2}, V{fu, 0, vc + SSS_DOOR_W / 2}, V{fu, SSS_DOOR_H, vc + SSS_DOOR_W / 2}, V{fu, SSS_DOOR_H, vc - SSS_DOOR_W / 2}}, V{nF, 0, 0}, hex("#7a4a2a"), PLK);
  quad({V{fu + nF * 0.01, 1.4, vc - 0.3}, V{fu + nF * 0.01, 1.4, vc + 0.3}, V{fu + nF * 0.01, 1.9, vc + 0.3}, V{fu + nF * 0.01, 1.9, vc - 0.3}}, V{nF, 0, 0}, glass, 0);
  {  // worship.ts:3079
    const double a0 = uB, a1 = uJ, aw = hw + SSS_OVER;
    auto ex = [&](double a) -> double { return a + (a0 < a1 ? -1 : 1) * SSS_OVER * (a == a0 ? 1 : 0); };
    const double um = (a0 + a1) / 2, ee0 = ex(a0), ee1 = a1;
    const std::array<std::array<double, 2>, 4> c4 = {{{ee0, vc - aw}, {ee1, vc - aw}, {ee1, vc + aw}, {ee0, vc + aw}}};
    for (int i = 0; i < 4; i++) {
      const auto& p = c4[i]; const auto& q = c4[(i + 1) % 4]; const double L = jsHypot({q[0] - p[0], q[1] - p[1]});
      quad({V{p[0], SSS_EAVES - 0.1, p[1]}, V{q[0], SSS_EAVES - 0.1, q[1]}, V{um, SSS_APEX, vc}, V{um, SSS_APEX, vc}}, V{(q[1] - p[1]) / L, 0.5, -(q[0] - p[0]) / L}, zinc, MET);
    }
    const auto w2 = toW(um, vc); const double wx = w2[0], wz = w2[1];
    prism(out, wx, wz, SSS_APEX, SSS_APEX + 0.9, 0.035, 4, gold, MET);
    prism(out, wx, wz, SSS_APEX + 0.55, SSS_APEX + 0.6, 0.22, 4, gold, MET);
  }
  {  // worship.ts:3095
    const auto w2 = toW(uAt(SSS_DOME_U * SSS_HALL), vc); const double wx = w2[0], wz = w2[1], y0 = SSS_RIDGE - 0.1;
    prism(out, wx, wz, y0, y0 + SSS_DRUM_H, SSS_DRUM_R, 12, white, STU);
    prism(out, wx, wz, y0 + SSS_DRUM_H, y0 + SSS_DRUM_H + 0.6, SSS_DOME_R * 0.9, 14, blue, MET, SSS_DOME_R);
    prism(out, wx, wz, y0 + SSS_DRUM_H + 0.6, y0 + SSS_DRUM_H + 1.4, SSS_DOME_R, 14, blue, MET, 0.06);
    prism(out, wx, wz, y0 + SSS_DRUM_H + 1.4, y0 + SSS_DRUM_H + 2.5, 0.04, 4, gold, MET);
    prism(out, wx, wz, y0 + SSS_DRUM_H + 2.0, y0 + SSS_DRUM_H + 2.08, 0.3, 4, gold, MET);
  }
}
}  // namespace geo
