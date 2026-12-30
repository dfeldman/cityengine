// landmarks/paris/defense3/passages.ts + the canopy() of defense3/small2.ts. `// passages.ts:N`, `// small2.ts:N`.
// cutDeckWays/cutDomeImax need fit.toLocal (+ baseY, ring): without them (a bare fit) they draw nothing, as in the TS.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <functional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"

namespace geo {
namespace paris_d3 {

// passages.ts:15 DeckWay
struct DeckWay { std::string name; double width; std::vector<std::array<double, 3>> pts; };
constexpr double PASS_EXTRA_W = 1.5;  // passages.ts:17
constexpr double PASS_H = 4.6;        // passages.ts:18
constexpr double PASS_BELOW = 0.35;   // passages.ts:19
constexpr double PASS_EXT = 4;        // passages.ts:20
constexpr double PASS_JOIN = 1.2;     // passages.ts:21

inline const std::vector<DeckWay>& deckWays() {  // passages.ts:25 DECK_WAYS
  static const std::vector<DeckWay> W = {
    {"Rue Hoche (edge 1021680)", 6, {{-7213.1, 3343.8, 36.9}, {-7206.9, 3344.5, 37.6}, {-7200.3, 3344.2, 38.6}, {-7193.7, 3344, 39.4}, {-7187.6, 3343.6, 40.1}, {-7181.6, 3343.3, 40.7}, {-7178.4, 3344, 40.6}, {-7175.9, 3345.2, 40.2}, {-7171.6, 3348.3, 40.2}, {-7170.1, 3349.4, 40.3}, {-7169, 3349.6, 40.4}, {-7163.7, 3350.1, 40.2}, {-7158.3, 3350.6, 40.5}, {-7152.9, 3351, 40.7}, {-7145.1, 3351.6, 41.1}, {-7137.4, 3352.1, 41.4}, {-7129.6, 3352.7, 41.8}, {-7121.8, 3353.2, 42.1}, {-7114.1, 3353.8, 41.9}, {-7106.3, 3354.3, 41.6}, {-7098.5, 3354.9, 41.4}, {-7091.9, 3355.3, 41.2}, {-7085.4, 3355.8, 41}, {-7078.8, 3356.2, 40.8}, {-7072.2, 3356.7, 40.5}, {-7068, 3357.2, 40.4}}},
    {"Cours du Triangle a (edge 318071)", 6, {{-6992.4, 3749.1, 32.5}, {-6988, 3753.1, 32}, {-6983.6, 3757.2, 31.6}, {-6980.6, 3763.4, 31}, {-6977.7, 3769.6, 30.2}, {-6974.7, 3775.8, 30.3}, {-6971.7, 3781.9, 33.5}, {-6968.8, 3788.1, 33.9}}},
    {"Cours du Triangle b (edge 318093)", 6, {{-6895, 3776.1, 33.2}, {-6902.4, 3777.3, 32.4}, {-6909.8, 3778.5, 30.1}, {-6917.1, 3779.7, 27.1}, {-6924.5, 3780.9, 26}, {-6931.9, 3782.1, 25.4}, {-6939.3, 3783.3, 24.9}, {-6946.6, 3784.5, 24.9}, {-6954, 3785.7, 27.1}, {-6961.4, 3786.9, 32.9}, {-6968.8, 3788.1, 33.9}}},
    {"Cours du Triangle c (edge 318094)", 6, {{-6968.8, 3788.1, 33.9}, {-6975.6, 3791.2, 32.2}, {-6982.5, 3794.3, 27.8}, {-6989.4, 3797.4, 27.4}, {-6996.3, 3800.5, 28}, {-7003.1, 3803.6, 28.3}, {-7010, 3806.7, 28.5}, {-7016.9, 3809.8, 28.9}, {-7023.8, 3812.9, 29.4}, {-7030.7, 3816, 29.7}, {-7035.9, 3812.1, 29.5}, {-7041.2, 3808.3, 29.3}, {-7046.5, 3804.4, 29.3}, {-7051.8, 3800.5, 29.6}, {-7057.1, 3796.7, 29.6}}},
    {"Bd Devedjian (edge 1021116)", 7, {{-6696.8, 3805.7, 30.1}, {-6692.2, 3808.2, 30.1}, {-6685.9, 3811.5, 30}, {-6679.7, 3814.8, 29.9}, {-6673.4, 3818.1, 29.8}, {-6667.2, 3821.5, 29.7}, {-6660.9, 3824.8, 29.6}, {-6654.7, 3828.1, 29.5}, {-6648.4, 3831.4, 29.4}, {-6642.2, 3834.8, 29.4}, {-6636.1, 3837.6, 29.3}, {-6630, 3840.5, 29.2}, {-6623.9, 3843.3, 29.1}, {-6617.8, 3846.2, 29}, {-6612.9, 3848.2, 28.9}, {-6607.9, 3850.2, 28.9}, {-6602.9, 3852.1, 28.8}, {-6597.2, 3853.5, 28.7}, {-6591.5, 3854.8, 28.7}, {-6585.8, 3856.2, 28.6}, {-6578.6, 3856.7, 28.5}, {-6571.3, 3857.3, 28.4}, {-6564.4, 3857.3, 28.3}, {-6557.6, 3857.4, 28.2}, {-6550.5, 3856.9, 28.1}, {-6543.4, 3856.3, 28}, {-6536.5, 3854.9, 27.9}, {-6529.6, 3853.4, 27.9}, {-6522, 3851.2, 27.8}}},
    {"Passerelle des Bouvets (edge 1021538)", 3, {{-7411.9, 3563.1, 30}, {-7408.3, 3559, 30.7}, {-7404.6, 3554.9, 31.3}, {-7400.7, 3554, 32.3}, {-7400.7, 3554, 32.3}, {-7398.7, 3553.5, 32.3}, {-7396.7, 3553.1, 32.3}, {-7391.4, 3550.2, 32.1}, {-7386.1, 3547.3, 32.1}, {-7379.9, 3542.9, 32.1}, {-7373.6, 3538.4, 32}, {-7368.8, 3535, 31.9}, {-7363.9, 3531.6, 31.9}, {-7358.2, 3530, 31.8}, {-7352.4, 3528.3, 31.8}, {-7344.6, 3527.2, 31.7}, {-7336.7, 3525.9, 31.6}, {-7328.9, 3524.8, 31.5}, {-7321.1, 3523.6, 31.5}, {-7312.9, 3522.3, 31.6}, {-7322.7, 3518.9, 31.4}, {-7329.3, 3516.6, 31.3}, {-7335.8, 3514.3, 31.3}, {-7340, 3512.8, 31.3}, {-7346.3, 3510.8, 31.2}, {-7352.5, 3508.7, 31.2}, {-7358.8, 3506.6, 31.2}, {-7365.1, 3504.5, 31.2}, {-7367.3, 3498.1, 31.1}, {-7369.6, 3491.8, 31.6}, {-7370.5, 3487.8, 34.3}, {-7371.5, 3483.8, 34.1}, {-7373, 3479.7, 33.8}, {-7374.5, 3475.6, 33.5}, {-7378.1, 3469.6, 33}, {-7381.8, 3463.7, 32.7}, {-7383.9, 3459.8, 32.5}, {-7386, 3456, 32.3}, {-7387.1, 3450.7, 31.9}, {-7387.4, 3448.8, 31.8}, {-7387.1, 3446.9, 31.6}, {-7386.6, 3443.4, 31.6}, {-7386.3, 3441.7, 31.4}, {-7389, 3441.3, 31.1}, {-7396.9, 3440.2, 30.1}, {-7404.8, 3439, 29.2}, {-7412.7, 3437.9, 28.1}, {-7420.6, 3436.8, 27.1}, {-7428.3, 3435.5, 26.1}, {-7435.9, 3434.3, 25.8}, {-7443.5, 3433.1, 25.7}, {-7447.4, 3431.8, 25.9}, {-7449.3, 3431.2, 25.9}, {-7449.2, 3427.7, 26}, {-7449.1, 3425.7, 26}, {-7449.1, 3424.1, 26}, {-7448.9, 3420.1, 26}, {-7448.8, 3418.8, 26}, {-7448.6, 3414.8, 26.1}, {-7448.5, 3411.5, 26.1}, {-7448.4, 3409.5, 26.2}, {-7448.2, 3406.8, 26.2}, {-7448.1, 3404.8, 26.3}, {-7448.1, 3404.1, 26.3}, {-7447.9, 3400.1, 26}, {-7447.5, 3393.8, 26.1}, {-7450.3, 3393.3, 26.6}, {-7450.2, 3391.8, 26.7}, {-7450, 3389.1, 26.9}}},
    {"Jardins Boieldieu (edge 1067054)", 4, {{-6855.5, 3043.9, 29.1}, {-6857.7, 3039.7, 29}, {-6859.9, 3035.4, 29}, {-6862, 3031.2, 28.9}, {-6864.2, 3027, 28.8}, {-6866.3, 3022.8, 28.7}, {-6868.5, 3018.5, 28.6}}},
  };
  return W;
}

using Plane = std::array<double, 4>;  // passages.ts:38: dist = a x + b y + c z + d; inside the slot where dist < 0
struct CarveBox { double x0, x1, y0, y1, z0, z1; };
using CV = std::array<double, 12>;  // p(3) n(3) uv(2) colour(4)

// passages.ts:41 inRing
inline bool inRing(const Ring& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  }
  return o;
}

// passages.ts:50 carve: every triangle cut by the slot (the convex region where all planes are < 0): the part inside is dropped
inline void carve(MeshBuilder& out, const std::vector<Plane>& planes, const CarveBox& box) {
  auto vert = [&](uint32_t i) -> CV {
    return CV{out.positions[i * 3], out.positions[i * 3 + 1], out.positions[i * 3 + 2], out.normals[i * 3], out.normals[i * 3 + 1], out.normals[i * 3 + 2],
              out.uvs[i * 2], out.uvs[i * 2 + 1], out.colors[i * 4], out.colors[i * 4 + 1], out.colors[i * 4 + 2], out.colors[i * 4 + 3]};
  };
  auto dist = [](const Plane& pl, const CV& v) { return pl[0] * v[0] + pl[1] * v[1] + pl[2] * v[2] + pl[3]; };
  auto clip = [&](const std::vector<CV>& poly, const Plane& pl, bool keepOut) {  // passages.ts:56
    std::vector<CV> res;
    for (size_t i = 0; i < poly.size(); i++) {
      const CV& a = poly[i];
      const CV& b = poly[(i + 1) % poly.size()];
      const double da = dist(pl, a) * (keepOut ? -1 : 1), db = dist(pl, b) * (keepOut ? -1 : 1);
      if (da < 0) res.push_back(a);
      if ((da < 0) != (db < 0)) {
        const double t = da / (da - db);
        CV c;
        for (int k = 0; k < 12; k++) c[k] = a[k] + (b[k] - a[k]) * t;
        res.push_back(c);
      }
    }
    return res;
  };
  std::vector<uint32_t> keep;
  std::vector<std::vector<CV>> added;
  const std::vector<uint32_t> I = out.indices;
  for (size_t t = 0; t < I.size(); t += 3) {  // passages.ts:70
    const std::vector<CV> vs = {vert(I[t]), vert(I[t + 1]), vert(I[t + 2])};
    auto lo = [&](int k) { return std::min({vs[0][k], vs[1][k], vs[2][k]}); };
    auto hi = [&](int k) { return std::max({vs[0][k], vs[1][k], vs[2][k]}); };
    if (hi(0) < box.x0 || lo(0) > box.x1 || hi(1) < box.y0 || lo(1) > box.y1 || hi(2) < box.z0 || lo(2) > box.z1) { keep.insert(keep.end(), {I[t], I[t + 1], I[t + 2]}); continue; }
    std::vector<CV> rest = vs;
    std::vector<std::vector<CV>> pieces;
    for (const Plane& pl : planes) {
      const std::vector<CV> o = clip(rest, pl, true);  // outside this plane (dist >= 0): survives
      if (o.size() >= 3) pieces.push_back(o);
      rest = clip(rest, pl, false);
      if (rest.size() < 3) { rest.clear(); break; }
    }
    const bool any = rest.size() >= 3;
    if (!any) { keep.insert(keep.end(), {I[t], I[t + 1], I[t + 2]}); continue; }
    added.insert(added.end(), pieces.begin(), pieces.end());
  }
  out.indices = keep;
  for (const auto& poly : added) {
    const uint32_t b = (uint32_t)(out.positions.size() / 3);
    for (const CV& v : poly) {
      out.positions.insert(out.positions.end(), {v[0], v[1], v[2]});
      out.normals.insert(out.normals.end(), {v[3], v[4], v[5]});
      out.uvs.insert(out.uvs.end(), {v[6], v[7]});
      out.colors.insert(out.colors.end(), {v[8], v[9], v[10], v[11]});
    }
    for (uint32_t k = 1; k + 1 < poly.size(); k++) out.indices.insert(out.indices.end(), {b, b + k, b + k + 1});
  }
}

// passages.ts:110 cutDeckWays
inline void cutDeckWays(MeshBuilder& out, const Fit& fit) {
  if (!fit.toLocal || !fit.baseY || !fit.ring || fit.ring->size() < 3) return;
  const Ring& ring = *fit.ring;
  const Rgb side = hex("#262c30"), roof = hex("#3c4448");
  const std::array<V2, 4> UV4 = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  std::vector<std::function<void()>> linings;  // passages.ts:115: drawn after every cut
  for (const DeckWay& way : deckWays()) {
    struct PY { double x, z, y; };
    std::vector<PY> pts;
    for (const auto& q : way.pts) { const P2 l = fit.toLocal(q[0], q[1]); pts.push_back({l.x, l.z, q[2] - *fit.baseY}); }
    const double half = way.width / 2 + PASS_EXTRA_W / 2;
    for (size_t i = 1; i < pts.size(); i++) {
      const PY A = pts[i - 1], B = pts[i];
      const double L = jsHypot({B.x - A.x, B.z - A.z});
      if (L < 0.05) continue;
      if (std::min(A.y, B.y) - PASS_BELOW >= fit.height) continue;  // passages.ts:124
      const double ux = (B.x - A.x) / L, uz = (B.z - A.z) / L, nx = -uz, nz = ux, k = (B.y - A.y) / L;
      const double e0 = i == 1 ? PASS_EXT : PASS_JOIN, e1 = i == pts.size() - 1 ? PASS_EXT : PASS_JOIN;
      auto yAt = [=](double s) { return A.y + k * s; };
      const std::vector<Plane> planes = {
          {nx, 0, nz, -(nx * A.x + nz * A.z) - half},
          {-nx, 0, -nz, nx * A.x + nz * A.z - half},
          {-ux, 0, -uz, ux * A.x + uz * A.z - e0},
          {ux, 0, uz, -(ux * A.x + uz * A.z) - L - e1},
          {k * ux, -1, k * uz, A.y - k * (ux * A.x + uz * A.z) - PASS_BELOW},
          {-k * ux, 1, -k * uz, -A.y + k * (ux * A.x + uz * A.z) - PASS_H},
      };
      std::vector<bool> inside;  // passages.ts:137: 0.25 m steps
      const int n = (int)std::ceil(L / 0.25);
      for (int j = 0; j <= n; j++) { const double s = ((double)j / n) * L; inside.push_back(inRing(ring, A.x + ux * s, A.z + uz * s)); }
      if (std::none_of(inside.begin(), inside.end(), [](bool b) { return b; })) continue;
      const double xs0 = A.x - e0 * ux, xs1 = B.x + e1 * ux, zs0 = A.z - e0 * uz, zs1 = B.z + e1 * uz;
      const double rad = half + 0.5;
      carve(out, planes, {std::min(xs0, xs1) - rad, std::max(xs0, xs1) + rad, std::min(A.y, B.y) - PASS_BELOW - 0.01, std::max(A.y, B.y) + PASS_H + 0.01,
                          std::min(zs0, zs1) - rad, std::max(zs0, zs1) + rad});
      linings.push_back([=, &out]() {
        for (int j = 0; j < n; j++) {
          if (!(inside[j] && inside[j + 1])) continue;
          const double s0 = ((double)j / n) * L, s1 = ((double)(j + 1) / n) * L;
          auto P = [&](double s, double o) { return std::array<double, 2>{A.x + ux * s + nx * o, A.z + uz * s + nz * o}; };
          for (double sg : {1.0, -1.0}) {
            const auto a = P(s0, sg * half), b = P(s1, sg * half);
            const V3 nn = {-nx * sg, 0, -nz * sg};
            out.quad({{{a[0], yAt(s0) - PASS_BELOW, a[1]}, {b[0], yAt(s1) - PASS_BELOW, b[1]}, {b[0], yAt(s1) + PASS_H, b[1]}, {a[0], yAt(s0) + PASS_H, a[1]}}}, nn, UV4, side, FIXED);
          }
          const auto a = P(s0, half), b = P(s1, half), c = P(s1, -half), d = P(s0, -half);
          out.quad({{{a[0], yAt(s0) + PASS_H, a[1]}, {b[0], yAt(s1) + PASS_H, b[1]}, {c[0], yAt(s1) + PASS_H, c[1]}, {d[0], yAt(s0) + PASS_H, d[1]}}}, {0, -1, 0}, UV4, roof, FIXED);
        }
      });
    }
  }
  for (auto& l : linings) l();
}

constexpr double DOME_X = -7050.5, DOME_Z = 3429, DOME_R = 19, DOME_CLEAR = 1;  // passages.ts:152
constexpr int DOME_SIDES = 28;

// passages.ts:160 cutDomeImax
inline void cutDomeImax(MeshBuilder& out, const Fit& fit) {
  if (!fit.toLocal) return;
  const P2 c = fit.toLocal(DOME_X, DOME_Z);
  const double r = DOME_R + DOME_CLEAR;
  std::vector<Plane> planes;
  const double rr = r / jsCos(M_PI / DOME_SIDES);
  for (int i = 0; i < DOME_SIDES; i++) {
    const double a = ((i + 0.5) / DOME_SIDES) * M_PI * 2, nx = jsCos(a), nz = jsSin(a);
    planes.push_back({nx, 0, nz, -(nx * c.x + nz * c.z) - rr * jsCos(M_PI / DOME_SIDES)});
  }
  carve(out, planes, {c.x - rr, c.x + rr, -1e4, 1e4, c.z - rr, c.z + rr});
}

// small2.ts:17 CanopyOpts
struct CanopyOpts {
  double clear = 0;
  std::optional<double> thick, every, postR, lip;
  std::optional<std::string> slab, fascia, post;
};

// small2.ts:38 inside
inline bool insideRing(double x, double z, const Ring& ring) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i];
    const P2& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}

// small2.ts:46 canopy
inline void canopy(MeshBuilder& out, const Fit& fit, const CanopyOpts& o) {
  const Ring ring = towerRing(fit);
  const double thick = o.thick.value_or(0.35), every = o.every.value_or(7), pr = o.postR.value_or(0.16);
  const Rgb slab = hex(o.slab.value_or("#8d9094")), fascia = hex(o.fascia.value_or("#c9cbcc")), post = hex(o.post.value_or("#6d7276"));
  const double y0 = o.clear, y1 = o.clear + thick;
  capPolygon(out, ring, y1, slab, 0);
  const Rgb under = {slab[0] * 0.8, slab[1] * 0.8, slab[2] * 0.8};  // small2.ts:92 shadeRgb
  capPolygon(out, ring, y0, under, 0);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i];
    const P2& b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const V3 n = {(b.z - a.z) / L, 0, -(b.x - a.x) / L};
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, fascia, 0);
    const int k = (int)std::max(1.0, jsRound(L / every));
    for (int s = 0; s < k; s++) {
      const double t = (double)s / k;
      const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
      box(out, x - n[0] * pr * 1.5, y0 / 2, z - n[2] * pr * 1.5, pr, y0 / 2, pr, post, 0);
    }
  }
  double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;  // small2.ts:74
  for (const P2& p : ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
  const double step = every * 1.3;
  if (std::min(x1 - x0, z1 - z0) > step * 1.5) {
    int n = 0;
    for (double x = x0 + step; x < x1 - step * 0.6 && n < 40; x += step)
      for (double z = z0 + step; z < z1 - step * 0.6 && n < 40; z += step)
        if (insideRing(x, z, ring)) { box(out, x, y0 / 2, z, pr, y0 / 2, pr, post, 0); n++; }
  }
}

}  // namespace paris_d3
}  // namespace geo
