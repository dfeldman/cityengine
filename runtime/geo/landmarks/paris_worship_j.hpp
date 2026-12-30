// landmarks/paris/worship.ts — egliseSaintSerge (:1937), synagogueMjlf (:2086). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_i.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1912-1935 constants (SSG_*)
constexpr double SSG_EAVES = 8.2, SSG_RIDGE = 13.0, SSG_OVER = 0.45, SSG_ROOF_HW = 0.42, SSG_FRONT_SIGN = -1, SSG_PORCH_D = 5.4, SSG_PORCH_HW = 3.6,
                 SSG_PORCH_FLOOR = 2.2, SSG_PORCH_EAVES = 6.0, SSG_PORCH_RIDGE = 8.6, SSG_STAIR_W = 1.3, SSG_TOWER_W = 3.0, SSG_TOWER_H = 8.6,
                 SSG_TOWER_U = 0.3, SSG_DOME_R = 1.0, SSG_SPIRE_TOP = 20.0, SSG_SPIRE_R = 1.1;
// worship.ts:2068-2085 constants (MJ_*)
constexpr double MJ_LOW_H = 10.6, MJ_TALL_AT = 0.62, MJ_TALL_H = 15.4, MJ_GLASS_H = 2.6, MJ_GLASS_SET = 1.6, MJ_WIN_W = 0.9, MJ_WIN_H = 1.6,
                 MJ_WIN_PITCH = 2.1, MJ_BAND_H = 4.2, MJ_TILE_PITCH = 0.62, MJ_PIER_W = 1.6, MJ_MENORAH_W = 4.2, MJ_MENORAH_H = 3.8, MJ_SIGN_W = 3.4;
constexpr double MJ_STEPS[6] = {0.0, 0.1, 0.17, 0.3, 0.38, 0.5};
constexpr double MJ_STEP_H[6] = {11.4, 12.2, 11.6, 12.8, 12.0, 13.2};
constexpr double MJ_WIN_Y[4] = {2.0, 4.4, 6.8, 9.0};

// worship.ts:2098 frame: a wall edge p->q, local frame (s along, d out), outward normal away from the centroid
struct MjFrame {
  MeshBuilder* out;
  double px, pz, L, ux, uz, nx, nz;
  V3 O;
  V3 P(double s, double y, double d) const { return {px + ux * s + nx * d, y, pz + uz * s + nz * d}; }
  void F(double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag) const {
    OutQuad{*out}({P(s0, y0, d), P(s1, y0, d), P(s1, y1, d), P(s0, y1, d)}, O, col, tag);
  }
};
}  // namespace worship_more_ts

// worship.ts:1937 egliseSaintSerge
inline void egliseSaintSerge(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb brick = hex("#a4553b"), brickD = hex("#7d3f2c"), slate = hex("#4a4d55"), red = hex("#b6402c"), green = hex("#2f6b4a"),
            cream = hex("#d9c27a"), dark = hex("#2a2320"), teal = hex("#4a9aa0"), gold = hex("#d6b04a"), glass = hex("#5a4a52"), wood = hex("#7a4a28");
  const double BRK = surfaceTag("brick"), STU = surfaceTag("stucco"), MET = surfaceTag("metal"), PLK = surfaceTag("planks");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:1942-1946
  const int n = (int)wring.size();
  double th = 0, best = INFINITY;  // worship.ts:1948
  for (double a = 0; a < 90; a += 1) {
    const double r = (a * M_PI) / 180, c = jsCos(r), s = jsSin(r);
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : wring) { const double x = p.x * c + p.z * s, z = -p.x * s + p.z * c; x0 = jsMin(x0, x); x1 = jsMax(x1, x); z0 = jsMin(z0, z); z1 = jsMax(z1, z); }
    if ((x1 - x0) * (z1 - z0) < best) { best = (x1 - x0) * (z1 - z0); th = r; }
  }
  double ct = jsCos(th), st = jsSin(th);
  auto turn = [&]() { Ring rg; for (const P2& r : wring) rg.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct}); return rg; };
  Ring ring = turn();
  auto ext = [&](const Ring& rg) -> std::array<double, 4> {
    double a = INFINITY, b = -INFINITY, c = INFINITY, d = -INFINITY;
    for (const P2& p : rg) { a = jsMin(a, p.x); b = jsMax(b, p.x); c = jsMin(c, p.z); d = jsMax(d, p.z); }
    return {a, b, c, d};
  };
  auto e0 = ext(ring);
  double umin = e0[0], umax = e0[1], vmin = e0[2], vmax = e0[3];
  if (vmax - vmin > umax - umin) {  // worship.ts:1963
    th += M_PI / 2; ct = jsCos(th); st = jsSin(th);
    ring = turn();
    e0 = ext(ring); umin = e0[0]; umax = e0[1]; vmin = e0[2]; vmax = e0[3];
  }
  RotQuad quad{out, ct, st};
  const auto toW = [&](double a, double b) { return quad.toW(a, b); };
  const double vc = (vmin + vmax) / 2, len = umax - umin;  // worship.ts:1969
  const double fs = SSG_FRONT_SIGN, uF = fs < 0 ? umin : umax;
  auto uAt = [&](double t) -> double { return uF - fs * t; };
  auto bx = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& col, double tag) {  // worship.ts:1982
    quad({V{u0, y0, v1}, V{u1, y0, v1}, V{u1, y1, v1}, V{u0, y1, v1}}, V{0, 0, 1}, col, tag);
    quad({V{u0, y0, v0}, V{u1, y0, v0}, V{u1, y1, v0}, V{u0, y1, v0}}, V{0, 0, -1}, col, tag);
    quad({V{u1, y0, v0}, V{u1, y0, v1}, V{u1, y1, v1}, V{u1, y1, v0}}, V{1, 0, 0}, col, tag);
    quad({V{u0, y0, v0}, V{u0, y0, v1}, V{u0, y1, v1}, V{u0, y1, v0}}, V{-1, 0, 0}, col, tag);
    quad({V{u0, y1, v0}, V{u1, y1, v0}, V{u1, y1, v1}, V{u0, y1, v1}}, V{0, 1, 0}, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:1990
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, SSG_EAVES, q.z}, V{p.x, SSG_EAVES, p.z}}, V{(q.z - p.z) / L, 0, -(q.x - p.x) / L}, brick, BRK);
  }
  capPolygon(out, wring, SSG_EAVES, slate, MET);  // worship.ts:1995
  const double hw = (vmax - vmin) * SSG_ROOF_HW + SSG_OVER, ru0 = umin - SSG_OVER, ru1 = umax + SSG_OVER;  // worship.ts:1997
  const double rise = SSG_RIDGE - SSG_EAVES, sl = jsHypot({hw, rise});
  quad({V{ru0, SSG_EAVES - 0.2, vc - hw}, V{ru1, SSG_EAVES - 0.2, vc - hw}, V{ru1, SSG_RIDGE, vc}, V{ru0, SSG_RIDGE, vc}}, V{0, hw / sl, -rise / sl}, slate, MET);
  quad({V{ru0, SSG_EAVES - 0.2, vc + hw}, V{ru1, SSG_EAVES - 0.2, vc + hw}, V{ru1, SSG_RIDGE, vc}, V{ru0, SSG_RIDGE, vc}}, V{0, hw / sl, rise / sl}, slate, MET);
  for (const double ue : {umin, umax}) {  // worship.ts:2001
    const double nx = ue == umin ? -1 : 1;
    quad({V{ue + nx * 0.02, SSG_EAVES, vc - hw + SSG_OVER}, V{ue + nx * 0.02, SSG_EAVES, vc + hw - SSG_OVER}, V{ue + nx * 0.02, SSG_RIDGE, vc}, V{ue + nx * 0.02, SSG_RIDGE, vc}}, V{nx, 0, 0}, brickD, BRK);
  }
  for (const double sg : {-1.0, 1.0}) {  // worship.ts:2006
    const double vb = sg > 0 ? vmax : vmin;
    for (double t = 3.2; t < len - 2; t += 3.0) {
      const double u = uAt(t);
      quad({V{u - 0.5, 2.6, vb + sg * 0.03}, V{u + 0.5, 2.6, vb + sg * 0.03}, V{u + 0.5, 6.6, vb + sg * 0.03}, V{u - 0.5, 6.6, vb + sg * 0.03}}, V{0, 0, sg}, glass, 0);
    }
  }
  const double pu0 = uF, pu1 = uAt(SSG_PORCH_D), pvA = vc - SSG_PORCH_HW, pvB = vc + SSG_PORCH_HW;  // worship.ts:2013
  const double lo = jsMin(pu0, pu1), hi = jsMax(pu0, pu1), nF = fs < 0 ? -1 : 1;
  bx(lo, hi, pvA, pvB, 0, SSG_PORCH_FLOOR, wood, PLK);
  bx(lo - 0.0, hi, pvA + 0.3, pvB - 0.3, SSG_PORCH_FLOOR, SSG_PORCH_EAVES, red, PLK);
  for (const double v : {pvA + 0.15, pvB - 0.15, vc - 1.2, vc + 1.2}) bx(jsMin(uF, uF - nF * 0.0) - 0.1, uF + 0.1 + (fs < 0 ? 0.2 : -0.2), v - 0.1, v + 0.1, SSG_PORCH_FLOOR, SSG_PORCH_EAVES, green, 0);
  const double fu = uF + nF * 0.04;  // worship.ts:2020
  quad({V{fu, SSG_PORCH_FLOOR, vc - 0.8}, V{fu, SSG_PORCH_FLOOR, vc + 0.8}, V{fu, SSG_PORCH_FLOOR + 2.6, vc + 0.8}, V{fu, SSG_PORCH_FLOOR + 2.6, vc - 0.8}}, V{nF, 0, 0}, dark, 0);
  for (int k = 0; k < 14; k++) { const double v = pvA + 0.6 + ((pvB - pvA - 1.2) * k) / 13; quad({V{fu, SSG_PORCH_FLOOR + 3.0, v - 0.05}, V{fu, SSG_PORCH_FLOOR + 3.0, v + 0.05}, V{fu, SSG_PORCH_FLOOR + 4.0, v + 0.05}, V{fu, SSG_PORCH_FLOOR + 4.0, v - 0.05}}, V{nF, 0, 0}, green, 0); }
  const double phw = SSG_PORCH_HW + 0.7, prise = SSG_PORCH_RIDGE - SSG_PORCH_EAVES, psl = jsHypot({phw, prise});  // worship.ts:2024
  const double o0 = uF + nF * 0.7, o1 = uAt(SSG_PORCH_D) + (fs < 0 ? 0.3 : -0.3);
  quad({V{o0, SSG_PORCH_EAVES - 0.1, vc - phw}, V{o1, SSG_PORCH_EAVES - 0.1, vc - phw}, V{o1, SSG_PORCH_RIDGE, vc}, V{o0, SSG_PORCH_RIDGE, vc}}, V{0, phw / psl, -prise / psl}, brickD, MET);
  quad({V{o0, SSG_PORCH_EAVES - 0.1, vc + phw}, V{o1, SSG_PORCH_EAVES - 0.1, vc + phw}, V{o1, SSG_PORCH_RIDGE, vc}, V{o0, SSG_PORCH_RIDGE, vc}}, V{0, phw / psl, prise / psl}, brickD, MET);
  quad({V{uF + nF * 0.6, SSG_PORCH_EAVES - 0.1, vc - phw + 0.2}, V{uF + nF * 0.6, SSG_PORCH_EAVES - 0.1, vc + phw - 0.2}, V{uF + nF * 0.6, SSG_PORCH_RIDGE - 0.15, vc}, V{uF + nF * 0.6, SSG_PORCH_RIDGE - 0.15, vc}}, V{nF, 0, 0}, red, PLK);
  for (const double sg : {-1.0, 1.0}) {  // worship.ts:2030
    const double v0 = vc + sg * (SSG_PORCH_HW - 0.1), v1 = v0 + sg * SSG_STAIR_W, vm = jsMin(v0, v1), vM = jsMax(v0, v1);
    const int steps = 7; const double su = (SSG_PORCH_D - 0.5) / steps;
    for (int k = 0; k < steps; k++) {
      const double a = uF - fs * (0.3 + k * su), b = a - fs * su;
      bx(jsMin(a, b), jsMax(a, b), vm, vM, 0, SSG_PORCH_FLOOR * (steps - k) / steps, wood, PLK);
    }
    bx(lo, hi, v1 - sg * 0.08 - 0.04, v1 - sg * 0.08 + 0.04, SSG_PORCH_FLOOR, SSG_PORCH_FLOOR + 1.0, green, 0);
  }
  const double tu = uAt(len * SSG_TOWER_U), tv = vmin - SSG_TOWER_W * 0.2;  // worship.ts:2040
  bx(tu - SSG_TOWER_W / 2, tu + SSG_TOWER_W / 2, tv - SSG_TOWER_W / 2, tv + SSG_TOWER_W / 2, 0, SSG_TOWER_H, cream, STU);
  for (const double sg : {-1.0, 1.0}) for (const int ax : {0, 1}) {
    const V o = ax ? V{sg, 0, 0} : V{0, 0, sg};
    const std::array<double, 2> c = ax ? std::array<double, 2>{tu + sg * (SSG_TOWER_W / 2 + 0.03), tv} : std::array<double, 2>{tu, tv + sg * (SSG_TOWER_W / 2 + 0.03)};
    const std::array<double, 2> d = ax ? std::array<double, 2>{0, 1} : std::array<double, 2>{1, 0};
    quad({V{c[0] - d[0] * 0.7, SSG_TOWER_H - 2.0, c[1] - d[1] * 0.7}, V{c[0] + d[0] * 0.7, SSG_TOWER_H - 2.0, c[1] + d[1] * 0.7}, V{c[0] + d[0] * 0.7, SSG_TOWER_H - 0.4, c[1] + d[1] * 0.7}, V{c[0] - d[0] * 0.7, SSG_TOWER_H - 0.4, c[1] - d[1] * 0.7}}, o, dark, 0);
  }
  {
    const auto w2 = toW(tu, tv); const double wx = w2[0], wz = w2[1];
    prism(out, wx, wz, SSG_TOWER_H, SSG_TOWER_H + 1.2, SSG_TOWER_W * 0.75, 4, slate, MET, SSG_TOWER_W * 0.3, true, M_PI / 4 + th);
    prism(out, wx, wz, SSG_TOWER_H + 1.2, SSG_TOWER_H + 1.9, 0.5, 8, cream, STU);
    prism(out, wx, wz, SSG_TOWER_H + 1.9, SSG_TOWER_H + 2.5, SSG_DOME_R * 0.9, 12, teal, MET, SSG_DOME_R);
    prism(out, wx, wz, SSG_TOWER_H + 2.5, SSG_TOWER_H + 3.6, SSG_DOME_R, 12, teal, MET, 0.05);
    prism(out, wx, wz, SSG_TOWER_H + 3.6, SSG_TOWER_H + 4.8, 0.05, 4, gold, MET);
    prism(out, wx, wz, SSG_TOWER_H + 4.2, SSG_TOWER_H + 4.3, 0.35, 4, gold, MET);
  }
  {  // worship.ts:2059
    const auto w2 = toW(uAt(len * 0.82), vc); const double wx = w2[0], wz = w2[1];
    prism(out, wx, wz, SSG_RIDGE - 0.5, SSG_RIDGE + 1.0, SSG_SPIRE_R * 1.7, 8, brick, BRK, SSG_SPIRE_R * 1.2);
    prism(out, wx, wz, SSG_RIDGE + 1.0, SSG_SPIRE_TOP, SSG_SPIRE_R * 1.2, 8, slate, MET, 0.05);
  }
}

// worship.ts:2086 synagogueMjlf
inline void synagogueMjlf(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#cbbfa8"), stoneD = hex("#b6aa92"), tile = hex("#eef0ee"), grout = hex("#c9ccc9"), red = hex("#b3281f"),
            dark = hex("#2a2d33"), glass = hex("#3f6a94"), navy = hex("#1d2640"), roofc = hex("#8a857b");
  const double CON = surfaceTag("concrete"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:2091-2095
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  OutQuad quad{out};
  auto frame = [&](const P2& p, const P2& q) -> MjFrame {  // worship.ts:2106
    const double L = jsHypot({q.x - p.x, q.z - p.z}), ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
    double nx = -uz, nz = ux;
    if (((p.x + q.x) / 2 - cx) * nx + ((p.z + q.z) / 2 - cz) * nz < 0) { nx = -nx; nz = -nz; }
    return MjFrame{&out, p.x, p.z, L, ux, uz, nx, nz, V{nx, 0, nz}};
  };
  int bi = 0; double bl = 0;  // worship.ts:2120
  for (int i = 0; i < n; i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z}); if (L > bl) { bl = L; bi = i; } }
  const P2 a = ring[bi], b = ring[(bi + 1) % n];
  const MjFrame st = frame(a, b), end = frame(ring[(bi + n - 1) % n], a);
  const double L = st.L;
  for (int i = 0; i < n; i++) {  // worship.ts:2126
    if (i == (bi + n - 1) % n) continue;
    const MjFrame f = frame(ring[i], ring[(i + 1) % n]);
    f.F(0, f.L, 0, MJ_LOW_H, 0, stone, CON);
  }
  capPolygon(out, ring, MJ_LOW_H, roofc, CON);
  {  // worship.ts:2133
    const double E = end.L;
    end.F(0, E, 0, MJ_LOW_H, 0, tile, CON);
    for (double s = MJ_TILE_PITCH; s < E; s += MJ_TILE_PITCH) end.F(s - 0.015, s + 0.015, 0, MJ_LOW_H, 0.01, grout, CON);
    for (double y = MJ_TILE_PITCH; y < MJ_LOW_H; y += MJ_TILE_PITCH) end.F(0, E, y - 0.015, y + 0.015, 0.01, grout, CON);
    end.F(E - MJ_PIER_W, E, 0, MJ_LOW_H, 0.05, red, CON);
    const double mc = E * 0.4, t = 0.16, mh = MJ_MENORAH_H, y0 = 5.0;
    for (int k = -3; k <= 3; k++) {
      const double x = mc + (k * MJ_MENORAH_W) / 7, drop = std::pow(std::fabs((double)k) / 3, 2) * mh * 0.45;
      end.F(x - t / 2, x + t / 2, y0 + drop + mh * 0.1, y0 + mh, 0.04, navy, MET);
    }
    const double seg = 16;
    for (int i = 0; i < seg; i++) {
      const double u0 = (i / seg) * 2 - 1, u1 = ((i + 1) / seg) * 2 - 1;
      const double x0 = mc + (u0 * MJ_MENORAH_W * 3) / 7, x1 = mc + (u1 * MJ_MENORAH_W * 3) / 7;
      const double yy0 = y0 + mh * 0.1 + (u0 * u0) * mh * 0.45, yy1 = y0 + mh * 0.1 + (u1 * u1) * mh * 0.45;
      quad({end.P(x0, yy0 - t / 2, 0.04), end.P(x1, yy1 - t / 2, 0.04), end.P(x1, yy1 + t / 2, 0.04), end.P(x0, yy0 + t / 2, 0.04)}, end.O, navy, MET);
    }
    end.F(mc - t / 2, mc + t / 2, y0 - 1.0, y0 + mh * 0.1, 0.04, navy, MET);
  }
  for (int i = 0; i < 6; i++) {  // worship.ts:2157
    const double s0 = MJ_STEPS[i] * L, s1 = (i + 1 < 6 ? MJ_STEPS[i + 1] : MJ_TALL_AT) * L;
    if (MJ_STEP_H[i] > MJ_LOW_H) {
      const double d = 0.0;
      st.F(s0, s1, MJ_LOW_H, MJ_STEP_H[i], d, stoneD, CON);
      quad({st.P(s0, MJ_STEP_H[i], 0), st.P(s1, MJ_STEP_H[i], 0), st.P(s1, MJ_STEP_H[i], -3), st.P(s0, MJ_STEP_H[i], -3)}, V{0, 1, 0}, roofc, CON);
    }
  }
  {  // worship.ts:2167
    const double s0 = 0.08 * L, s1 = MJ_TALL_AT * L - 0.3, g = MJ_GLASS_SET, y0 = MJ_STEP_H[3] + 0.0;
    st.F(s0, s1, y0, y0 + MJ_GLASS_H, -g, glass, MET);
    for (double s = s0 + 1.1; s < s1; s += 1.1) st.F(s - 0.03, s + 0.03, y0, y0 + MJ_GLASS_H, -g + 0.02, dark, MET);
    st.F(s0, s1, y0 + MJ_GLASS_H, y0 + MJ_GLASS_H + 0.15, -g + 0.02, dark, MET);
  }
  {  // worship.ts:2174
    const double s0 = MJ_TALL_AT * L;
    st.F(s0, L, MJ_LOW_H, MJ_TALL_H, 0.15, stone, CON);
    st.F(s0 - 0.15, s0, MJ_LOW_H, MJ_TALL_H, 0.15, stoneD, CON);
    quad({st.P(s0, MJ_TALL_H, 0.15), st.P(L, MJ_TALL_H, 0.15), st.P(L, MJ_TALL_H, -4), st.P(s0, MJ_TALL_H, -4)}, V{0, 1, 0}, roofc, CON);
    for (double y = 2.4; y < MJ_TALL_H; y += 2.4) st.F(s0, L, y - 0.02, y + 0.02, 0.17, stoneD, CON);
    const double sc = s0 + (L - s0) * 0.5;
    st.F(sc - MJ_SIGN_W / 2, sc + MJ_SIGN_W / 2, MJ_TALL_H - 1.8, MJ_TALL_H - 0.9, 0.2, navy, MET);
    st.F(L - 1.2, L - 0.5, MJ_TALL_H - 1.7, MJ_TALL_H - 1.0, 0.2, navy, MET);
    st.F(s0 + 0.4, L - 0.2, 0.3, MJ_BAND_H, 0.2, glass, MET);
    for (double s = s0 + 1.8; s < L - 0.2; s += 1.8) st.F(s - 0.04, s + 0.04, 0.3, MJ_BAND_H, 0.22, dark, MET);
  }
  const double wEnd = MJ_TALL_AT * L - 0.5;  // worship.ts:2188
  int k = 0;
  for (double s = 1.2; s + MJ_WIN_W < wEnd; s += MJ_WIN_PITCH, k++) {
    for (int r = 0; r < 4; r++) {
      if ((k + r) % 2) continue;
      const double y = MJ_WIN_Y[r];
      st.F(s, s + MJ_WIN_W, y, y + MJ_WIN_H, 0.04, dark, MET);
      st.F(s - 0.08, s + MJ_WIN_W + 0.08, y - 0.1, y, 0.08, stoneD, CON);
    }
  }
}
}  // namespace geo
