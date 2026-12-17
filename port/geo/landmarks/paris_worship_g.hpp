// landmarks/paris/worship.ts — eglisesSaintSava (:1401). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_f.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1382-1400 constants (SS_*)
constexpr double SS_MIN_FRONT = 9, SS_EAVES = 11.2, SS_RIDGE = 16.0, SS_NAVE_D = 15, SS_BELL_TOP = 20.5, SS_PIL_W = 0.8, SS_PIL_OUT = 0.25,
                 SS_DOOR_W = 1.7, SS_DOOR_H = 3.3, SS_REC_W = 4.2, SS_REC_Y = 5.0, SS_REC_H = 5.4, SS_PRES_EAVES = 10.2, SS_PRES_TOP = 14.0,
                 SS_PRES_D = 14, SS_MANSARD_IN = 1.8, SS_WIN_PITCH = 2.6, SS_REST_H = 8.4;
constexpr bool SS_FLIP = false;
}  // namespace worship_more_ts

// worship.ts:1401 eglisesSaintSava
inline void eglisesSaintSava(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#cdbf9c"), trim = hex("#dccfae"), dark = hex("#3b2a22"), slate = hex("#4b4f58"), glass = hex("#2e3a4a"),
            iron = hex("#26262a"), bell = hex("#7d6a3a"), wood = hex("#6b3d22");
  const double MET = surfaceTag("metal");
  using V = V3;
  const Ring ring = swOrientedRing(fit);  // worship.ts:1405
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  auto len = [&](int i) -> double { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; return jsHypot({q.x - p.x, q.z - p.z}); };  // worship.ts:1412
  auto midE = [&](int i) -> std::array<double, 2> { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; return {(p.x + q.x) / 2, (p.z + q.z) / 2}; };
  int back = 0;
  for (int i = 1; i < n; i++) if (len(i) > len(back)) back = i;
  const auto bm = midE(back);
  int fi = -1; double fd = -1;
  for (int i = 0; i < n; i++) {  // worship.ts:1418
    if (i == back || len(i) < SS_MIN_FRONT) continue;
    const auto m = midE(i); const double d = jsHypot({m[0] - bm[0], m[1] - bm[1]});
    if (d > fd) { fd = d; fi = i; }
  }
  if (fi < 0) fi = back;
  const P2 P = ring[fi], Q = ring[(fi + 1) % n];
  const double W0 = len(fi);
  double ux = (Q.x - P.x) / W0, uz = (Q.z - P.z) / W0;  // worship.ts:1427
  const P2 prev = ring[(fi + n - 1) % n], next = ring[(fi + 2) % n];
  auto col = [&](const P2& a, const P2& b) -> double {
    const double l = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    return ((b.x - a.x) * (Q.x - P.x) + (b.z - a.z) * (Q.z - P.z)) / (l * W0);
  };
  P2 org = P;  // worship.ts:1434
  const double qEnd = std::fabs(col(Q, next)), pEnd = std::fabs(col(prev, P));
  if ((pEnd > qEnd) != SS_FLIP) { org = Q; ux = -ux; uz = -uz; }
  double vx = -uz, vz = ux;  // worship.ts:1439
  if ((cx - org.x) * vx + (cz - org.z) * vz < 0) { vx = -vx; vz = -vz; }
  auto pt = [&](double a, double b, double y) -> V { return {org.x + ux * a + vx * b, y, org.z + uz * a + vz * b}; };
  auto dir = [&](double na, double nb, double ny) -> V { return {ux * na + vx * nb, ny, uz * na + vz * nb}; };
  auto Qd = [&](const std::array<V, 4>& p, const V& o, const Rgb& c, double tag = 0) {  // worship.ts:1443
    const double ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
    const double bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2];
    const V cr = {ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
    const std::array<V, 4> pts = cr[0] * o[0] + cr[1] * o[1] + cr[2] * o[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, UVQ, c, tag);
  };
  auto L = [&](const std::array<V, 4>& p, const V& o, const Rgb& c, double tag = 0) {  // worship.ts:1452
    Qd({pt(p[0][0], p[0][1], p[0][2]), pt(p[1][0], p[1][1], p[1][2]), pt(p[2][0], p[2][1], p[2][2]), pt(p[3][0], p[3][1], p[3][2])}, dir(o[0], o[1], o[2]), c, tag);
  };
  const double W = jsMin(W0 - 6, 10), dn = SS_NAVE_D, PW = W0 - W;  // worship.ts:1456
  const V FB = {0, -1, 0};
  L({{{0, 0, 0}, {0, dn, 0}, {0, dn, SS_EAVES}, {0, 0, SS_EAVES}}}, {-1, 0, 0}, stone);  // worship.ts:1458
  L({{{W, 0, 0}, {W, dn, 0}, {W, dn, SS_EAVES}, {W, 0, SS_EAVES}}}, {1, 0, 0}, stone);
  L({{{0, 0, 0}, {W, 0, 0}, {W, 0, SS_EAVES}, {0, 0, SS_EAVES}}}, FB, stone);
  L({{{0, 0, SS_EAVES}, {W, 0, SS_EAVES}, {W / 2, 0, SS_RIDGE}, {W / 2, 0, SS_RIDGE}}}, FB, stone);
  L({{{0, dn, 0}, {W, dn, 0}, {W, dn, SS_EAVES}, {0, dn, SS_EAVES}}}, {0, 1, 0}, stone);
  L({{{0, dn, SS_EAVES}, {W, dn, SS_EAVES}, {W / 2, dn, SS_RIDGE}, {W / 2, dn, SS_RIDGE}}}, {0, 1, 0}, stone);
  const double ov = 0.35;
  L({{{-ov, -ov, SS_EAVES - 0.1}, {W / 2, -ov, SS_RIDGE + 0.1}, {W / 2, dn + ov, SS_RIDGE + 0.1}, {-ov, dn + ov, SS_EAVES - 0.1}}}, {-(SS_RIDGE - SS_EAVES), 0, W / 2}, slate, MET);  // worship.ts:1466
  L({{{W + ov, -ov, SS_EAVES - 0.1}, {W / 2, -ov, SS_RIDGE + 0.1}, {W / 2, dn + ov, SS_RIDGE + 0.1}, {W + ov, dn + ov, SS_EAVES - 0.1}}}, {SS_RIDGE - SS_EAVES, 0, W / 2}, slate, MET);
  for (const int s : {0, 1}) {  // worship.ts:1469
    const double x0 = s ? W + ov : -ov, sg = s ? 1 : -1;
    L({{{x0, -0.2, SS_EAVES - 0.1}, {W / 2, -0.2, SS_RIDGE + 0.1}, {W / 2, -0.2, SS_RIDGE + 0.45}, {x0 + sg * 0.05, -0.2, SS_EAVES + 0.3}}}, FB, trim);
  }
  const double pil[2][2] = {{-0.05, SS_PIL_W}, {W - SS_PIL_W, W + 0.05}};  // worship.ts:1473
  for (const auto& pp : pil) {
    const double a0 = pp[0], a1 = pp[1];
    L({{{a0, -SS_PIL_OUT, 0}, {a1, -SS_PIL_OUT, 0}, {a1, -SS_PIL_OUT, SS_EAVES + 0.4}, {a0, -SS_PIL_OUT, SS_EAVES + 0.4}}}, FB, trim);
    L({{{a0, -SS_PIL_OUT - 0.1, 0}, {a1, -SS_PIL_OUT - 0.1, 0}, {a1, -SS_PIL_OUT - 0.1, 0.2}, {a0, -SS_PIL_OUT - 0.1, 0.2}}}, FB, trim);
  }
  auto F = [&](double a0, double a1, double y0, double y1, double d, const Rgb& c, double tag = 0) {  // worship.ts:1478
    L({{{a0, -d, y0}, {a1, -d, y0}, {a1, -d, y1}, {a0, -d, y1}}}, FB, c, tag);
  };
  auto arch = [&](double ac, double y0, double w, double h, double d, const Rgb& c, bool pointed, double tag = 0) {  // worship.ts:1481
    const double r = w / 2, yb = pointed ? y0 + h - w * 0.9 : y0 + h - r;
    F(ac - r, ac + r, y0, yb, d, c, tag);
    if (pointed) { L({{{ac - r, -d, yb}, {ac + r, -d, yb}, {ac, -d, y0 + h}, {ac, -d, y0 + h}}}, FB, c, tag); return; }
    const int m = 8;
    for (int i = 0; i < m; i++) {
      const double t0 = M_PI * ((double)i / m), t1 = M_PI * ((double)(i + 1) / m);
      L({{{ac + jsCos(t0) * r, -d, yb + jsSin(t0) * r}, {ac + jsCos(t1) * r, -d, yb + jsSin(t1) * r}, {ac, -d, yb}, {ac, -d, yb}}}, FB, c, tag);
    }
  };
  const double ac = W / 2;  // worship.ts:1491
  arch(ac, 0, SS_DOOR_W + 0.7, SS_DOOR_H + 0.6, 0.06, trim, true);
  arch(ac, 0, SS_DOOR_W, SS_DOOR_H, 0.12, wood, true);
  F(ac - 0.04, ac + 0.04, 0, SS_DOOR_H * 0.78, 0.16, dark);
  F(0.2, W - 0.2, SS_REC_Y - 1.0, SS_REC_Y - 0.88, 0.14, trim);
  arch(ac, SS_REC_Y, SS_REC_W + 0.5, SS_REC_H + 0.3, 0.06, trim, false);  // worship.ts:1498
  arch(ac, SS_REC_Y, SS_REC_W, SS_REC_H, 0.1, stone, false);
  const double lan[3][2] = {{-1.25, 0.8}, {0, 1.0}, {1.25, 0.8}};
  for (const auto& l : lan) arch(ac + l[0], SS_REC_Y + 0.4, 0.85, (SS_REC_H - 0.9) * l[1], 0.16, glass, true);
  F(ac - SS_REC_W / 2, ac + SS_REC_W / 2, SS_REC_Y + 0.35, SS_REC_Y + 0.45, 0.18, trim);
  {  // worship.ts:1506 oculus
    const double r = 0.45, cy = SS_RIDGE - 1.7; const int m = 10;
    for (int i = 0; i < m; i++) {
      const double t0 = ((double)i / m) * M_PI * 2, t1 = ((double)(i + 1) / m) * M_PI * 2;
      L({{{ac, -0.1, cy}, {ac + jsCos(t0) * r, -0.1, cy + jsSin(t0) * r}, {ac + jsCos(t1) * r, -0.1, cy + jsSin(t1) * r}, {ac, -0.1, cy}}}, FB, i % 2 ? trim : glass);
    }
  }
  const double a0 = W, a1 = W0, pd = SS_PRES_D;  // worship.ts:1513
  L({{{a0, 0, 0}, {a1, 0, 0}, {a1, 0, SS_PRES_EAVES}, {a0, 0, SS_PRES_EAVES}}}, FB, stone);
  L({{{a1, 0, 0}, {a1, pd, 0}, {a1, pd, SS_PRES_EAVES}, {a1, 0, SS_PRES_EAVES}}}, {1, 0, 0}, stone);
  L({{{a0, pd, 0}, {a1, pd, 0}, {a1, pd, SS_PRES_EAVES}, {a0, pd, SS_PRES_EAVES}}}, {0, 1, 0}, stone);
  F(a0, a1, SS_PRES_EAVES - 0.35, SS_PRES_EAVES + 0.05, 0.18, trim);
  F(a0, a1, 3.55, 3.7, 0.08, trim);
  const double mi = SS_MANSARD_IN;
  L({{{a0 - 0.1, -0.15, SS_PRES_EAVES}, {a1 + 0.1, -0.15, SS_PRES_EAVES}, {a1 + 0.1, mi, SS_PRES_TOP}, {a0 - 0.1, mi, SS_PRES_TOP}}}, {0, -1, 0.7}, slate, MET);  // worship.ts:1521
  L({{{a1 + 0.1, -0.15, SS_PRES_EAVES}, {a1 + 0.1, pd, SS_PRES_EAVES}, {a1 + 0.1, pd - mi, SS_PRES_TOP}, {a1 + 0.1, mi, SS_PRES_TOP}}}, {1, 0, 0.7}, slate, MET);
  L({{{a0 - 0.1, mi, SS_PRES_TOP}, {a1 + 0.1, mi, SS_PRES_TOP}, {a1 + 0.1, pd - mi, SS_PRES_TOP}, {a0 - 0.1, pd - mi, SS_PRES_TOP}}}, {0, 0, 1}, slate, MET);
  const double nw = jsMax(2, jsRound(PW / SS_WIN_PITCH)), pitch = PW / nw;  // worship.ts:1525
  for (int i = 0; i < nw; i++) {
    const double wc = a0 + pitch * (i + 0.5);
    if ((i == nw - 1 && nw > 1) || (nw == 2 && i == 1)) {
      F(wc - 0.6, wc + 0.6, 0, 2.4, 0.1, wood);  // worship.ts:1530
      L({{{wc - 1.2, -1.3, 2.9}, {wc + 1.2, -1.3, 2.9}, {wc + 1.2, 0, 3.7}, {wc - 1.2, 0, 3.7}}}, {0, -0.6, 0.6}, slate, MET);
      L({{{wc - 1.2, -1.3, 2.9}, {wc - 1.2, 0, 3.7}, {wc - 1.2, 0, 2.9}, {wc - 1.2, 0, 2.9}}}, {-1, 0, 0}, trim);
      L({{{wc + 1.2, -1.3, 2.9}, {wc + 1.2, 0, 3.7}, {wc + 1.2, 0, 2.9}, {wc + 1.2, 0, 2.9}}}, {1, 0, 0}, trim);
    } else {
      F(wc - 0.55, wc + 0.55, 0.9, 2.9, 0.1, glass);  // worship.ts:1536
      for (const double bx : {-0.4, -0.13, 0.13, 0.4}) F(wc + bx - 0.02, wc + bx + 0.02, 0.9, 2.9, 0.14, iron, MET);
    }
    F(wc - 0.5, wc + 0.5, 4.6, 6.9, 0.1, glass);  // worship.ts:1539
    F(wc - 0.6, wc + 0.6, 6.9, 7.05, 0.14, trim);
    F(wc - 0.5, wc + 0.5, 7.3, 9.1, 0.1, glass);
    const double dw = 0.55, dy0 = SS_PRES_EAVES + 0.55, dy1 = dy0 + 1.7;  // worship.ts:1543
    L({{{wc - dw, 0.55, dy0}, {wc + dw, 0.55, dy0}, {wc + dw, 0.55, dy1}, {wc - dw, 0.55, dy1}}}, FB, stone);
    L({{{wc - dw, 0.55, dy1}, {wc + dw, 0.55, dy1}, {wc, 0.55, dy1 + 0.6}, {wc, 0.55, dy1 + 0.6}}}, FB, stone);
    L({{{wc - dw + 0.1, 0.5, dy0 + 0.1}, {wc + dw - 0.1, 0.5, dy0 + 0.1}, {wc + dw - 0.1, 0.5, dy1 - 0.1}, {wc - dw + 0.1, 0.5, dy1 - 0.1}}}, FB, glass);
    L({{{wc - dw - 0.1, 0.55, dy1 + 0.0}, {wc, 0.55, dy1 + 0.7}, {wc, 1.8, dy1 + 0.9}, {wc - dw - 0.1, 1.8, dy1 - 0.1}}}, {-0.4, 0, 0.9}, slate, MET);
    L({{{wc + dw + 0.1, 0.55, dy1 + 0.0}, {wc, 0.55, dy1 + 0.7}, {wc, 1.8, dy1 + 0.9}, {wc + dw + 0.1, 1.8, dy1 - 0.1}}}, {0.4, 0, 0.9}, slate, MET);
  }
  for (const double dx : {-1.9, 1.9}) if (W > 7) { F(ac + dx - 0.35, ac + dx + 0.35, 1.2, 3.0, 0.1, glass); }  // worship.ts:1551
  {  // worship.ts:1553 bell turret
    const double tw = 0.9, z0 = 1.2, z1 = z0 + tw * 2, a0t = ac - tw, a1t = ac + tw, yb = SS_RIDGE - 0.2, yt = SS_BELL_TOP - 2.6;
    const std::array<V, 4> sides[4] = {
      {{{a0t, z0, yb}, {a1t, z0, yb}, {a1t, z0, yt}, {a0t, z0, yt}}},
      {{{a0t, z1, yb}, {a1t, z1, yb}, {a1t, z1, yt}, {a0t, z1, yt}}},
      {{{a0t, z0, yb}, {a0t, z1, yb}, {a0t, z1, yt}, {a0t, z0, yt}}},
      {{{a1t, z0, yb}, {a1t, z1, yb}, {a1t, z1, yt}, {a1t, z0, yt}}},
    };
    const V norm[4] = {{0, -1, 0}, {0, 1, 0}, {-1, 0, 0}, {1, 0, 0}};
    for (int i = 0; i < 4; i++) L(sides[i], norm[i], stone);
    L({{{ac - 0.35, z0 - 0.05, yb + 0.7}, {ac + 0.35, z0 - 0.05, yb + 0.7}, {ac + 0.35, z0 - 0.05, yt - 0.3}, {ac - 0.35, z0 - 0.05, yt - 0.3}}}, FB, dark);
    L({{{ac - 0.2, z0 - 0.06, yb + 1.1}, {ac + 0.2, z0 - 0.06, yb + 1.1}, {ac + 0.2, z0 - 0.06, yb + 1.7}, {ac - 0.2, z0 - 0.06, yb + 1.7}}}, FB, bell);
    const V apex = {ac, z0 + tw, SS_BELL_TOP};
    auto cap = [&](const std::array<V, 4>& p, const V& o) { L(p, o, slate, MET); };
    cap({{{a0t - 0.12, z0 - 0.12, yt}, {a1t + 0.12, z0 - 0.12, yt}, apex, apex}}, {0, -1, 0.8});
    cap({{{a0t - 0.12, z1 + 0.12, yt}, {a1t + 0.12, z1 + 0.12, yt}, apex, apex}}, {0, 1, 0.8});
    cap({{{a0t - 0.12, z0 - 0.12, yt}, {a0t - 0.12, z1 + 0.12, yt}, apex, apex}}, {-1, 0, 0.8});
    cap({{{a1t + 0.12, z0 - 0.12, yt}, {a1t + 0.12, z1 + 0.12, yt}, apex, apex}}, {1, 0, 0.8});
  }
  for (int i = 0; i < n; i++) {  // worship.ts:1580
    if (i == fi) continue;
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double l = len(i);
    if (l < 0.05) continue;
    const V o = {(q.z - p.z) / l, 0, -(q.x - p.x) / l};
    Qd({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, SS_REST_H, q.z}, {p.x, SS_REST_H, p.z}}}, o, stone);
  }
  capPolygon(out, ring, SS_REST_H, slate, MET);
}

}  // namespace geo
