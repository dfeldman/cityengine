// landmarks/paris/worship.ts — synagogueLesPortesDeLaPaix (:2471), synagogueRashi (:2584), synagogueMichkenotYaacov (:2695). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_k.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:2454-2470 constants (PP_*)
constexpr double PP_H = 13.6, PP_STEP_H = 10.2, PP_STEP_FRAC = 0.4, PP_DRUM_R = 4.6, PP_DRUM_H = 15.2, PP_PANEL_H = 1.15, PP_DOOR_W = 2.8,
                 PP_DOOR_H = 3.2, PP_RECESS = 0.5, PP_WIN_W = 1.3, PP_WIN_H = 2.4;
// worship.ts:2556-2583 constants (RSH_*)
constexpr double RSH_STREET_X = 0, RSH_STREET_Z = 1, RSH_H = 15.8, RSH_BASE_H = 3.2, RSH_DOOR_U0 = 0.2, RSH_DOOR_U1 = 0.59, RSH_DOOR_H = 3.0,
                 RSH_STAR_U0 = 0.65, RSH_STAR_U1 = 0.78, RSH_STAR_Y0 = 14.0, RSH_BAND_TOP = 12.6, RSH_BAND_D = 0.08;
constexpr double RSH_BANDS[4][3] = {{0, 0.25, 0}, {0.25, 0.7, 1}, {0.7, 0.92, 0}, {0.92, 1, 1}};
constexpr double RSH_WINDOWS[10][5] = {
    {0.09, 0.16, 2.9, 4.2, 0}, {0.11, 0.17, 6.5, 7.9, 0}, {0.34, 0.46, 9.8, 11.3, 1}, {0.36, 0.49, 12.7, 13.8, 2}, {0.51, 0.64, 12.7, 13.8, 2},
    {0.8, 0.9, 3.4, 4.8, 0}, {0.9, 0.99, 5.6, 7.0, 0}, {0.9, 0.99, 8.3, 9.8, 0}, {0.85, 0.94, 11.4, 12.8, 0}, {0.82, 0.9, 14.2, 15.1, 0}};
// worship.ts:2675-2694 constants (MKY_*)
constexpr double MKY_STREET_X = 0, MKY_STREET_Z = 1, MKY_CHORD_DOT = 0.8, MKY_EAVES = 8.2, MKY_RIDGE = 1.4, MKY_ROOF_INSET = 0.45, MKY_GROUND_H = 3.5,
                 MKY_CORNICE_D = 0.22, MKY_DOOR_U0 = 0.37, MKY_DOOR_U1 = 0.6, MKY_DOOR_H = 3.2, MKY_SIDE_U0 = 0.04, MKY_SIDE_U1 = 0.12, MKY_SIDE_H = 2.2,
                 MKY_WINDOW_W = 0.13, MKY_WINDOW_Y0 = 4.4, MKY_WINDOW_Y1 = 6.3, MKY_SIGN_Y = 3.85;
constexpr double MKY_WINDOW_UC[3] = {0.2, 0.48, 0.76};

inline MjFrame mjFrameC(MeshBuilder& out, double cx, double cz, const P2& p, const P2& q) {
  const double L = jsHypot({q.x - p.x, q.z - p.z}), ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
  double nx = -uz, nz = ux;
  if (((p.x + q.x) / 2 - cx) * nx + ((p.z + q.z) / 2 - cz) * nz < 0) { nx = -nx; nz = -nz; }
  return MjFrame{&out, p.x, p.z, L, ux, uz, nx, nz, V3{nx, 0, nz}};
}
}  // namespace worship_more_ts

// worship.ts:2471 synagogueLesPortesDeLaPaix
inline void synagogueLesPortesDeLaPaix(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb wall = hex("#d3d4d2"), panel = hex("#c6c8c8"), joint = hex("#9a9c9d"), blue = hex("#5c78a8"), gold = hex("#c9a443"),
            glass = hex("#4b5560"), roofc = hex("#8c8d8c");
  const double CON = surfaceTag("concrete"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:2476-2480
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  OutQuad quad{out};
  auto frame = [&](const P2& p, const P2& q) { return mjFrameC(out, cx, cz, p, q); };  // worship.ts:2489
  int bi = 0; double bl = 0;  // worship.ts:2500
  for (int i = 0; i < n; i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z}); if (L > bl) { bl = L; bi = i; } }
  const MjFrame st = frame(ring[bi], ring[(bi + 1) % n]);
  const double L = st.L;
  for (int i = 0; i < n; i++) {  // worship.ts:2504
    const MjFrame f = frame(ring[i], ring[(i + 1) % n]);
    if (i == bi) {
      const double sp = L * PP_STEP_FRAC;
      f.F(0, sp, 0, PP_STEP_H, 0, wall, CON);
      f.F(sp, L, 0, PP_H, 0, wall, CON);
      f.F(0, sp, PP_STEP_H, PP_H, PP_RECESS * 2, wall, CON);
    } else f.F(0, f.L, 0, PP_H, 0, wall, CON);
  }
  capPolygon(out, ring, PP_H, roofc, CON);  // worship.ts:2514
  for (double y = PP_PANEL_H * 2; y < PP_H; y += PP_PANEL_H * 2) st.F(0, L, y - 0.02, y + 0.02, 0.03, joint, CON);
  {  // worship.ts:2518
    const double sc = L - PP_DRUM_R, seg = 14;
    const V c0 = st.P(sc, 0, -PP_DRUM_R * 0.35);
    for (int i = 0; i < seg; i++) {
      const double a0 = (-M_PI / 2) + (i / seg) * (M_PI / 2), a1 = (-M_PI / 2) + ((i + 1) / seg) * (M_PI / 2);
      auto dir = [&](double a) -> std::array<double, 2> { return {st.ux * jsCos(a + M_PI / 2) + st.nx * jsSin(a + M_PI / 2), st.uz * jsCos(a + M_PI / 2) + st.nz * jsSin(a + M_PI / 2)}; };
      const auto d0 = dir(a0), d1 = dir(a1);
      const auto mid = dir((a0 + a1) / 2);
      int k = 0;
      for (double y = 0; y < PP_DRUM_H; y += PP_PANEL_H, k++) {
        const double y1 = jsMin(PP_DRUM_H, y + PP_PANEL_H);
        quad({V{c0[0] + d0[0] * PP_DRUM_R, y, c0[2] + d0[1] * PP_DRUM_R}, V{c0[0] + d1[0] * PP_DRUM_R, y, c0[2] + d1[1] * PP_DRUM_R},
              V{c0[0] + d1[0] * PP_DRUM_R, y1, c0[2] + d1[1] * PP_DRUM_R}, V{c0[0] + d0[0] * PP_DRUM_R, y1, c0[2] + d0[1] * PP_DRUM_R}},
             V{mid[0], 0, mid[1]}, k % 2 ? panel : wall, CON);
      }
    }
    Ring disc = {{c0[0], c0[2]}};  // worship.ts:2536
    for (int i = 0; i <= seg; i++) {
      const double a = (i / seg) * (M_PI / 2) + 0;
      disc.push_back({c0[0] + (st.ux * jsCos(a) + st.nx * jsSin(a)) * PP_DRUM_R, c0[2] + (st.uz * jsCos(a) + st.nz * jsSin(a)) * PP_DRUM_R});
    }
    double da = 0;
    for (size_t i = 0; i < disc.size(); i++) { const P2& p = disc[i]; const P2& q = disc[(i + 1) % disc.size()]; da += p.x * q.z - q.x * p.z; }
    if (da < 0) std::reverse(disc.begin(), disc.end());
    capPolygon(out, disc, PP_DRUM_H, roofc, CON);
  }
  {  // worship.ts:2545
    const double s = jsMin(L * PP_STEP_FRAC * 0.55, L * 0.25);
    st.F(s - PP_DOOR_W * 0.75, s + PP_DOOR_W * 0.75, 0, PP_DOOR_H + 0.9, 0.06, glass, MET);
    st.F(s - PP_DOOR_W / 2, s, 0, PP_DOOR_H, 0.1, blue, MET);
    st.F(s, s + PP_DOOR_W / 2, 0, PP_DOOR_H, 0.1, blue, MET);
    for (int k = -3; k <= 3; k++) st.F(s + k * 0.2 - 0.04, s + k * 0.2 + 0.04, 1.4 + std::pow(std::fabs((double)k) / 3, 2) * 0.4, 2.8, 0.14, gold, MET);
    st.F(s - 0.9, s + 0.9, PP_DOOR_H + 0.5, PP_DOOR_H + 0.62, 0.12, gold, MET);
  }
  for (const double f : {0.5, 0.72}) st.F(L * f - PP_WIN_W / 2, L * f + PP_WIN_W / 2, PP_H - 4.2, PP_H - 4.2 + PP_WIN_H, 0.05, glass, MET);  // worship.ts:2554
}

// worship.ts:2584 synagogueRashi
inline void synagogueRashi(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb green = hex("#8a9a7e"), pale = hex("#d2cebd"), stone = hex("#b5ad9b"), dark = hex("#3b2d29"), glass = hex("#2c3238"),
            wood = hex("#b78b4c"), white = hex("#e6e4da"), iron = hex("#2a2a2c"), roofc = hex("#7e7f7c"), side = hex("#a8a597");
  const double CON = surfaceTag("concrete"), STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring wring = swOrientedRing(fit);  // worship.ts:2589-2594
  const int n = (int)wring.size();
  const double th0 = swMinAreaTheta(wring);
  double th = th0, bd = -INFINITY;  // worship.ts:2607
  for (int k = 0; k < 4; k++) {
    const double t = th0 + (k * M_PI) / 2, d = jsSin(t) * RSH_STREET_X - jsCos(t) * RSH_STREET_Z;
    if (d > bd) { bd = d; th = t; }
  }
  const double ct = jsCos(th), st = jsSin(th);
  RotQuad quad{out, ct, st};
  Ring ring;
  for (const P2& r : wring) ring.push_back({r.x * ct + r.z * st, -r.x * st + r.z * ct});
  const auto e0 = swExt4(ring);
  const double umin = e0[0], umax = e0[1], vmin = e0[2];
  const double W = umax - umin;
  for (int i = 0; i < n; i++) {  // worship.ts:2625
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({V{p.x, 0, p.z}, V{q.x, 0, q.z}, V{q.x, RSH_H, q.z}, V{p.x, RSH_H, p.z}}, o, side, CON);
  }
  {
    Ring cr;
    for (const P2& r : ring) { const auto t = quad.toW(r.x, r.z); cr.push_back({t[0], t[1]}); }
    capPolygon(out, cr, RSH_H, roofc, CON);
  }
  const double vF = vmin;  // worship.ts:2632
  auto F = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = 0) {
    quad({V{umin + u0 * W, y0, vF - d}, V{umin + u1 * W, y0, vF - d}, V{umin + u1 * W, y1, vF - d}, V{umin + u0 * W, y1, vF - d}}, V{0, 0, -1}, col, tag);
  };
  for (const auto& bnd : RSH_BANDS) { const double a = bnd[0], b = bnd[1], k = bnd[2]; F(a, b, RSH_BASE_H, RSH_BAND_TOP, k ? RSH_BAND_D : 0.03, k ? pale : green, CON); }
  F(0, 1, RSH_BAND_TOP, RSH_H, 0.03, green, CON);
  F(0, 1, 0, RSH_BASE_H, 0.1, stone, STU);
  for (double y = 0.8; y < RSH_BASE_H; y += 0.8) F(0, 1, y - 0.015, y + 0.015, 0.115, hex("#8d867a"), STU);
  F(0, 1, RSH_H - 0.2, RSH_H, 0.12, pale, CON);
  F(RSH_STAR_U0, RSH_STAR_U1, RSH_STAR_Y0, RSH_H - 0.2, 0.1, pale, CON);  // worship.ts:2642
  {
    const double cu = (RSH_STAR_U0 + RSH_STAR_U1) / 2, cy = (RSH_STAR_Y0 + RSH_H - 0.2) / 2, r = 0.4 * jsMin((RSH_STAR_U1 - RSH_STAR_U0) * W, RSH_H - 0.2 - RSH_STAR_Y0);
    for (const double s : {1.0, -1.0}) {
      std::array<V, 3> pts;
      for (int k = 0; k < 3; k++) { const double a = s * M_PI / 2 + (k * 2 * M_PI) / 3; pts[k] = {umin + cu * W + jsCos(a) * r, cy + jsSin(a) * r, vF - 0.13}; }
      quad({pts[0], pts[1], pts[2], pts[2]}, V{0, 0, -1}, hex("#8d8878"), CON);
    }
  }
  const double du = (RSH_DOOR_U0 + RSH_DOOR_U1) / 2;  // worship.ts:2651
  F(RSH_DOOR_U0 - 0.015, RSH_DOOR_U1 + 0.015, 0, RSH_DOOR_H + 0.15, 0.12, hex("#9b9486"), STU);
  F(RSH_DOOR_U0, du - 0.004, 0, RSH_DOOR_H, 0.15, dark, MET);
  F(du + 0.004, RSH_DOOR_U1, 0, RSH_DOOR_H, 0.15, dark, MET);
  F(RSH_DOOR_U0 + 0.03, RSH_DOOR_U0 + 0.06, 1.0, 1.3, 0.17, iron, MET);
  for (const auto& w : RSH_WINDOWS) {  // worship.ts:2657
    const double a = w[0], b = w[1], y0 = w[2], y1 = w[3], kind = w[4];
    const Rgb fr = kind == 1 ? wood : kind == 2 ? white : pale;
    F(a - 0.008, b + 0.008, y0 - 0.1, y1 + 0.1, 0.1, fr, kind == 1 ? MET : STU);
    F(a, b, y0, y1, 0.13, glass);
    if (kind == 0) { for (int k = 1; k < 5; k++) F(a + ((b - a) * k) / 5 - 0.002, a + ((b - a) * k) / 5 + 0.002, y0, y1, 0.15, iron, MET); }
    else F((a + b) / 2 - 0.003, (a + b) / 2 + 0.003, y0, y1, 0.15, fr, MET);
  }
}

// worship.ts:2695 synagogueMichkenotYaacov
inline void synagogueMichkenotYaacov(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb ochre = hex("#e2cd94"), cream = hex("#e4dfc8"), jointc = hex("#c9b479"), white = hex("#ecebe4"), glass = hex("#2c3338"),
            wood = hex("#dcc79c"), iron = hex("#24211f"), side = hex("#dcd6bd"), roofc = hex("#6d7176"), rail = hex("#cfd0cc");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:2700-2705
  const int n = (int)ring.size();
  const double sl = jsHypot({MKY_STREET_X, MKY_STREET_Z}), sx = MKY_STREET_X / sl, sz = MKY_STREET_Z / sl;
  struct E { P2 p, q; double L, nx, nz; };
  auto edge = [&](int i) -> E {
    const P2 p = ring[i % n], q = ring[(i + 1) % n];
    double L = jsHypot({q.x - p.x, q.z - p.z}); if (L == 0 || std::isnan(L)) L = 1;
    return {p, q, L, (q.z - p.z) / L, -(q.x - p.x) / L};
  };
  auto dotE = [&](int i) -> double { const E e = edge(i); return e.nx * sx + e.nz * sz; };
  int seed = 0; double bs = -INFINITY;  // worship.ts:2710
  for (int i = 0; i < n; i++) { const double s = jsRound(dotE(i) * 20) * 1000 + edge(i).L; if (s > bs) { bs = s; seed = i; } }
  int a = seed, b = seed;
  for (int k = 0; k < n && dotE(a - 1 + n) >= MKY_CHORD_DOT && a - 1 + n != b + n; k++) a = (a - 1 + n) % n;
  for (int k = 0; k < n && dotE(b + 1) >= MKY_CHORD_DOT && (b + 1) % n != a; k++) b = (b + 1) % n;
  const P2 A = edge(a).p;
  const P2 B = edge(b).q;
  const double W = jsHypot({B.x - A.x, B.z - A.z});
  const double ux = (B.x - A.x) / W, uz = (B.z - A.z) / W;
  const double nx = uz, nz = -ux;
  OutQuad quad{out};
  for (int i = 0; i < n; i++) {  // worship.ts:2727
    const E e = edge(i);
    quad({V{e.p.x, 0, e.p.z}, V{e.q.x, 0, e.q.z}, V{e.q.x, MKY_EAVES, e.q.z}, V{e.p.x, MKY_EAVES, e.p.z}}, V{e.nx, 0, e.nz}, side, STU);
  }
  capPolygon(out, ring, MKY_EAVES, roofc, MET);
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  Ring inner;
  for (const P2& r : ring) { const double dx = cx - r.x, dz = cz - r.z; double d = jsHypot({dx, dz}); if (d == 0 || std::isnan(d)) d = 1; const double k = jsMin(MKY_ROOF_INSET, d * 0.45) / d; inner.push_back({r.x + dx * k, r.z + dz * k}); }
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const P2& p2 = inner[i]; const P2& q2 = inner[(i + 1) % n];
    double L = jsHypot({q.x - p.x, q.z - p.z}); if (L == 0 || std::isnan(L)) L = 1;
    quad({V{p.x, MKY_EAVES, p.z}, V{q.x, MKY_EAVES, q.z}, V{q2.x, MKY_EAVES + MKY_RIDGE, q2.z}, V{p2.x, MKY_EAVES + MKY_RIDGE, p2.z}}, V{(q.z - p.z) / L, 0.5, -(q.x - p.x) / L}, roofc, MET);
  }
  capPolygon(out, inner, MKY_EAVES + MKY_RIDGE, roofc, MET);
  auto F = [&](double u0, double u1, double y0, double y1, double d, const Rgb& col, double tag = 0) {  // worship.ts:2743
    auto g = [&](double u, double y) -> V { return {A.x + ux * u * W + nx * d, y, A.z + uz * u * W + nz * d}; };
    quad({g(u0, y0), g(u1, y0), g(u1, y1), g(u0, y1)}, V{nx, 0, nz}, col, tag);
  };
  F(0, 1, MKY_GROUND_H, MKY_EAVES, 0.06, cream, STU);
  F(0, 1, 0, MKY_GROUND_H, 0.1, ochre, STU);
  for (double y = 0.7; y < MKY_GROUND_H - 0.3; y += 0.7) F(0, 1, y - 0.015, y + 0.015, 0.115, jointc, STU);
  F(0, 1, MKY_GROUND_H - 0.05, MKY_GROUND_H + 0.15, MKY_CORNICE_D, ochre, STU);
  F(0, 1, MKY_EAVES - 0.25, MKY_EAVES, 0.14, white, STU);
  const double du = (MKY_DOOR_U0 + MKY_DOOR_U1) / 2, dw = (MKY_DOOR_U1 - MKY_DOOR_U0);  // worship.ts:2755
  F(MKY_DOOR_U0 - 0.012, MKY_DOOR_U1 + 0.012, 0, MKY_DOOR_H + 0.18, 0.14, white, STU);
  F(MKY_DOOR_U0, du - 0.003, 0, MKY_DOOR_H, 0.17, wood, MET);
  F(du + 0.003, MKY_DOOR_U1, 0, MKY_DOOR_H, 0.17, wood, MET);
  for (const double s : {-1.0, 1.0}) {
    const double c = du + s * dw * 0.25;
    F(c - dw * 0.17, c + dw * 0.17, MKY_DOOR_H - 1.15, MKY_DOOR_H - 0.3, 0.19, glass);
    F(c - dw * 0.15, c + dw * 0.15, MKY_DOOR_H - 1.0, MKY_DOOR_H - 0.45, 0.21, iron, MET);
    F(c - dw * 0.15, c + dw * 0.15, 1.2, 1.9, 0.19, iron, MET);
    F(c - dw * 0.15, c + dw * 0.15, 0.3, 0.9, 0.19, iron, MET);
  }
  F(MKY_SIDE_U0 - 0.008, MKY_SIDE_U1 + 0.008, 0, MKY_SIDE_H + 0.1, 0.12, white, STU);  // worship.ts:2768
  F(MKY_SIDE_U0, MKY_SIDE_U1, 0, MKY_SIDE_H, 0.15, hex("#d5c196"), MET);
  for (const double c : MKY_WINDOW_UC) {
    const double u0 = c - MKY_WINDOW_W / 2, u1 = c + MKY_WINDOW_W / 2, e = 0.012;
    F(u0 - e, u1 + e, MKY_WINDOW_Y0 - 0.1, MKY_WINDOW_Y1 + 0.12, 0.1, white, STU);
    F(u0, u1, MKY_WINDOW_Y0, MKY_WINDOW_Y1, 0.13, glass);
    F(c - 0.003, c + 0.003, MKY_WINDOW_Y0, MKY_WINDOW_Y1, 0.15, white, MET);
    F(u0, u1, MKY_WINDOW_Y0 + 0.45, MKY_WINDOW_Y0 + 0.52, 0.17, rail, MET);
    F(u0, u1, MKY_WINDOW_Y0 + 0.9, MKY_WINDOW_Y0 + 0.97, 0.17, rail, MET);
  }
  F(du - 0.17, du + 0.17, MKY_SIGN_Y, MKY_SIGN_Y + 0.28, 0.12, iron, MET);  // worship.ts:2780
  for (const double s : {1.0, -1.0}) {
    const double r = 0.3; std::array<V, 3> pts;
    for (int k = 0; k < 3; k++) { const double t = s * M_PI / 2 + (k * 2 * M_PI) / 3; pts[k] = {A.x + ux * du * W + nx * 0.13 + ux * jsCos(t) * r, MKY_SIGN_Y + 0.75 + jsSin(t) * r, A.z + uz * du * W + nz * 0.13 + uz * jsCos(t) * r}; }
    quad({pts[0], pts[1], pts[2], pts[2]}, V{nx, 0, nz}, iron, MET);
  }
  (void)cream;
}
}  // namespace geo
