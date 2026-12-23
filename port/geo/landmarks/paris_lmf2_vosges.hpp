// lmF2: paris/place-vosges.ts (placeVosges). `// place-vosges.ts:N` tags. Plan data from paris_lmf2_plans.hpp (generated). Names in geo::lmf2::vosges_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "paris_louvre_palace.hpp"
#include "paris_lmf2_plans.hpp"
#include "../gallery.hpp"
#include "../painted_water.hpp"

namespace geo {
namespace lmf2 {
namespace vosges_ts {
using geo::block; using geo::beam; using geo::hex; using geo::shade;
using louvre_palace_ts::cornice;
constexpr double FIXED_ = 0;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// place-vosges.ts:30
constexpr int HOUSES = 9;
constexpr int PAVILION = 4;
constexpr int BAYS = 4;
constexpr int PAV_BAYS = 5;
constexpr double DEPTH = 13.2;
constexpr double OVER = 0.55;
constexpr double FLOOR = 0.5;
constexpr double G = 5.3;
constexpr double ARC_D = 4.8;
constexpr double EAVES = 14.6;
constexpr double RIDGE = 24.6;
constexpr double PAV_EAVES = 16.3;
constexpr double PAV_RIDGE = 26.4;
constexpr double BAL[2] = {5.62, 6.4};
constexpr double F1[2] = {6.4, 9.4};
constexpr double BAND[2] = {10.2, 10.5};
constexpr double F2[2] = {10.9, 13.3};
constexpr double WIN = 0.31;
constexpr double FRAME = 0.3;
constexpr double QUOIN[2] = {0.95, 0.55};
constexpr double QUOIN_H = 0.58;
constexpr double DORMER_W = 1.5;
constexpr double DORMER_H = 2.0;
constexpr double DORMER_FOOT = 0.45;
constexpr double UP_FOOT = 4.7;
constexpr double UP_W = 1.05;
constexpr double COPING = 0.12;
constexpr double STACK = 2.6;
constexpr double BACK_H = EAVES - 0.4;
constexpr double BACK_BAY = 4.4;
constexpr double BACK_ROWS[4] = {1.4, 5.2, 9.0, 12.2};
inline const Rgb BRICK = hex("#a9553b");
inline const Rgb STONE = hex("#ddd3bd");
inline const Rgb STONE_D = shade(STONE, 0.82);
inline const Rgb SLATE = hex("#4a505a");
inline const Rgb SLATE_HI = hex("#58606b");
inline const Rgb GLASS = {0.18, 0.21, 0.26};
inline const Rgb DARK = {0.1, 0.09, 0.09};
inline const Rgb IRON = {0.12, 0.12, 0.13};
constexpr int N_SIDE = 4;
// place-vosges.ts:67
inline double hash(double n) { const double s = jsSin(n * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }

// place-vosges.ts:71
inline void face(MeshBuilder& q, double x0, double x1, double y0, double y1, double d, const Rgb& c) {
  q.quad({{V3{x0, y0, -d}, V3{x1, y0, -d}, V3{x1, y1, -d}, V3{x0, y1, -d}}}, {0, 0, -1}, UVQ, c, FIXED_);
}
inline void tri(MeshBuilder& q, const V3& a, const V3& b, const V3& c, const V3& n, const Rgb& col) { q.quad({{a, b, c, c}}, n, UVQ, col, FIXED_); }
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 normalOf(const V3& a, const V3& b, const V3& c) {
  const V3 u = sub(b, a), v = sub(c, a);
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double lh = jsHypot({n[0], n[1], n[2]});
  const double l = lh == 0 ? 1.0 : lh;
  return {n[0] / l, n[1] / l, n[2] / l};
}
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col, bool up = true) {
  V3 n = normalOf(p[0], p[1], p[2]);
  if ((n[1] < 0) == up) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UVQ, col, FIXED_);
}

struct House { double W; bool pav; double tone; bool endL, endR; };

// place-vosges.ts:95
inline void window(MeshBuilder& q, double x, double bw, double y0, double y1, bool first, bool odd) {
  const double hw = (bw * WIN) / 2;
  const double f = FRAME;
  face(q, x - hw - f, x - hw, y0 - 0.05, y1 + f, 0.08, STONE);
  face(q, x + hw, x + hw + f, y0 - 0.05, y1 + f, 0.08, STONE);
  face(q, x - hw, x + hw, y1, y1 + f, 0.1, STONE);
  block(q, x - hw - f - 0.08, x + hw + f + 0.08, -0.2, 0, y0 - 0.2, y0, STONE);
  face(q, x - hw, x + hw, y0, y1, 0.04, GLASS);
  face(q, x - 0.035, x + 0.035, y0, y1, 0.07, STONE);
  face(q, x - hw, x + hw, y0 + (y1 - y0) * 0.64, y0 + (y1 - y0) * 0.64 + 0.07, 0.07, STONE);
  if (first) {
    const double xa = x - hw - f - 0.18, xb = x + hw + f + 0.18, yt = y1 + f;
    face(q, xa, xb, yt, yt + 0.16, 0.25, STONE);
    if (odd) q.quad({{V3{xa + 0.05, yt + 0.16, -0.28}, V3{xb - 0.05, yt + 0.16, -0.28}, V3{x, yt + 0.72, -0.28}, V3{x, yt + 0.72, -0.28}}}, {0, 0, -1}, UVQ, STONE_D, FIXED_);
    else q.quad({{V3{xa + 0.05, yt + 0.16, -0.28}, V3{xb - 0.05, yt + 0.16, -0.28}, V3{xb - 0.4, yt + 0.42, -0.28}, V3{xa + 0.4, yt + 0.42, -0.28}}}, {0, 0, -1}, UVQ, STONE_D, FIXED_);
    face(q, x - hw - f - 0.1, x + hw + f + 0.1, BAL[0], BAL[0] + 0.1, 0.3, STONE);
    face(q, x - hw - f, x + hw + f, BAL[0] + 0.1, BAL[1] - 0.1, 0.3, IRON);
    face(q, x - hw - f - 0.1, x + hw + f + 0.1, BAL[1] - 0.1, BAL[1] + 0.05, 0.34, STONE);
  } else {
    face(q, x - 0.16, x + 0.16, y1 + 0.02, y1 + f + 0.18, 0.14, STONE);
  }
}

// place-vosges.ts:126
inline void dormer(MeshBuilder& q, double x, double w, double yf, double hh, double eaves, double ridge, double rz, bool round) {
  const double k = (ridge - eaves) / (rz + OVER);
  auto zs = [&](double y) { return -OVER + (y - eaves) / k; };
  const double zf = zs(yf + 0.15);
  const double yh = yf + hh;
  const double ap = yh + (round ? 0.55 : 0.6);
  const double zb = zs(ap);
  const double hw = w / 2;
  face(q, x - hw, x + hw, yf, yh, -zf, STONE);
  face(q, x - hw + 0.28, x + hw - 0.28, yf + 0.22, yh - 0.3, -zf + 0.04, GLASS);
  face(q, x - 0.03, x + 0.03, yf + 0.22, yh - 0.3, -zf + 0.07, STONE);
  if (round) {
    for (int i = 0; i < 4; i++) {
      const double a0 = M_PI * ((double)i / 4), a1 = M_PI * ((double)(i + 1) / 4);
      tri(q, {x, yh, -zf}, {x + jsCos(a0) * hw, yh + jsSin(a0) * 0.6, -zf}, {x + jsCos(a1) * hw, yh + jsSin(a1) * 0.6, -zf}, {0, 0, -1}, STONE);
    }
  } else tri(q, {x - hw - 0.1, yh, -zf}, {x + hw + 0.1, yh, -zf}, {x, ap, -zf}, {0, 0, -1}, STONE);
  for (double s : {-1.0, 1.0}) {
    tri(q, {x + s * hw, yf, -zf}, {x + s * hw, yh, -zf}, {x + s * hw, yh, -zs(yh)}, {s, 0, 0}, SLATE);
    sheet(q, {{V3{x + s * hw, yh, -zf}, V3{x, ap, -zf}, V3{x, ap, -zb}, V3{x + s * hw, yh, -zs(yh)}}}, shade(SLATE, 0.92));
  }
}

// place-vosges.ts:155
inline void stack(MeshBuilder& q, double x, double rz, double ridge) {
  block(q, x - 0.45, x + 0.45, rz - 0.85, rz + 0.85, ridge - 3, ridge + STACK, shade(BRICK, 0.88));
  block(q, x - 0.55, x + 0.55, rz - 0.95, rz + 0.95, ridge + STACK, ridge + STACK + 0.3, STONE);
  block(q, x - 0.5, x + 0.5, rz - 0.9, rz + 0.9, ridge + STACK + 0.3, ridge + STACK + 0.5, shade(STONE, 0.9));
}

// place-vosges.ts:161
inline double roof(MeshBuilder& q, const House& h, double eaves, double ridge) {
  const double W = h.W;
  const double rz = DEPTH / 2;
  const double z0 = -OVER, z1 = DEPTH + OVER;
  const double k = (ridge - eaves) / (rz + OVER);
  const V3 nF = {0, 1 / jsHypot({1, k}), -k / jsHypot({1, k})};
  const V3 nB = {0, 1 / jsHypot({1, k}), k / jsHypot({1, k})};
  if (h.pav) {
    const double hr = std::min((z1 - z0) / 2, W / 2 - 0.05);
    q.quad({{V3{0, eaves, z0}, V3{W, eaves, z0}, V3{W - hr, ridge, rz}, V3{hr, ridge, rz}}}, nF, UVQ, SLATE_HI, FIXED_);
    q.quad({{V3{W, eaves, z1}, V3{0, eaves, z1}, V3{hr, ridge, rz}, V3{W - hr, ridge, rz}}}, nB, UVQ, SLATE, FIXED_);
    tri(q, {0, eaves, z1}, {0, eaves, z0}, {hr, ridge, rz}, {-0.8, 0.6, 0}, shade(SLATE, 0.95));
    tri(q, {W, eaves, z0}, {W, eaves, z1}, {W - hr, ridge, rz}, {0.8, 0.6, 0}, shade(SLATE, 0.95));
    return hr;
  }
  q.quad({{V3{0, eaves, z0}, V3{W, eaves, z0}, V3{W, ridge, rz}, V3{0, ridge, rz}}}, nF, UVQ, SLATE_HI, FIXED_);
  q.quad({{V3{W, eaves, z1}, V3{0, eaves, z1}, V3{0, ridge, rz}, V3{W, ridge, rz}}}, nB, UVQ, SLATE, FIXED_);
  return 0;
}

// place-vosges.ts:183
inline void house(MeshBuilder& q, const House& h, const walks::Ground& street, const std::function<void(MeshBuilder&)>& nearQ) {
  const double W = h.W; const bool pav = h.pav;
  const int nb = pav ? PAV_BAYS : BAYS;
  const double b = W / nb;
  const double eaves = pav ? PAV_EAVES : EAVES;
  const double ridge = pav ? PAV_RIDGE : RIDGE;
  const double lift = eaves - EAVES;
  const Rgb brick = shade(BRICK, h.tone);
  const double y0 = -1.0;
  // the covered walk (port: geo/gallery.hpp; the TS paints flat soffits and a dark back)
  {
    using namespace walks; Spec sp = specOf(Kind::VOSGES); sp.stone = STONE; const Frame f{0, 0, 1, 0, 0, -1}; MeshBuilder near; const Out o{&q, LM_NEAR ? &near : &q, nullptr}; const size_t was = q.vertexCount();
    const walks::Ground flat = [&](double t, double d) { return std::max(-1.6, std::min(1.4, street(t, -d) - FLOOR)); }; const Mine all = [](double, double) { return true; };
    const double D = sp.pier, c = W / 2, big = 1.9, crown = G - sp.crown; std::vector<Pier> ps; std::vector<double> mids;
    if (!pav) for (int i = 0; i <= nb; i++) mids.push_back(i * b); else mids = {0, c - big - D / 2, c + big + D / 2, W};
    for (size_t i = 0; i < mids.size(); i++) { double m = mids[i]; const bool l = i == 0 && h.endL, r = i + 1 == mids.size() && h.endR; if (l) m += D / 2; if (r) m -= D / 2; ps.push_back({m - D / 2 - (l ? 0.12 : 0), m + D / 2 + (r ? 0.12 : 0), i + 1 < mids.size() || h.endR, l, r}); }
    const double rise = std::min((W / nb - D) / 2 * sp.rise, crown - 2.6), impost = crown - rise, yc = G - sp.ceil;
    archWall(o, f, sp, ps, D, impost, rise, G, yc, flat, all);
    for (size_t i = 0; i + 1 < mids.size(); i++) {
      const bool through = pav && i == 1; interior(o, f, sp, mids[i], mids[i + 1], D, ARC_D, yc, flat, i > 0 || !h.endL, true, true, false, (int)i);
      if (!through) backWall(o, f, sp, mids[i], mids[i + 1], -ARC_D, flat((mids[i] + mids[i + 1]) / 2, -ARC_D) + GAL_FLOOR, G, (unsigned)std::lround(h.tone * 9973) + (unsigned)i * 7u);
    }
    for (int e = 0; e < 2; e++) if (e ? h.endR : h.endL) archWall(o, Frame{e ? W : 0, 0, 0, 1, e ? 1.0 : -1.0, 0}, sp, {{0, D, false}, {ARC_D - 0.4, ARC_D + 0.02, true}}, D, impost, rise, G, yc, flat, all);
    nightLight(q, was, f, 0.6); nightLight(near, 0, f, 0.6);
    if (LM_NEAR) nearQ(near);
  }
  cornice(q, 0, W, G - 0.05, G + 0.3, 0.3, STONE);

  face(q, 0, W, G + 0.3, eaves, 0, brick);
  for (double y = G + 0.75; y < eaves - 1; y += 0.9) face(q, 0, W, y, y + 0.04, 0.01, shade(brick, 0.9));
  face(q, 0, W, BAND[0] + lift, BAND[1] + lift, 0.08, STONE);
  for (int i = 0; i < nb; i++) {
    const double x = (i + 0.5) * b;
    window(q, x, b, F1[0] + (pav ? 0.2 : 0), F1[1] + (pav ? 0.5 : 0), true, i % 2 == 0);
    window(q, x, b, F2[0] + lift, F2[1] + lift + (pav ? 0.2 : 0), false, false);
  }
  for (int side : {0, 1}) {
    int k = 0;
    for (double y = G + 0.3; y < eaves - 0.6; y += QUOIN_H, k++) {
      const double w = QUOIN[k % 2];
      const double xa = side == 0 ? 0 : W - w;
      face(q, xa, xa + w, y + 0.03, std::min(y + QUOIN_H - 0.03, eaves - 0.6), 0.07, STONE);
    }
  }
  face(q, 0, W, eaves - 1.1, eaves - 0.58, 0.12, STONE);
  cornice(q, -0.05, W + 0.05, eaves - 0.58, eaves, 0.55, STONE);

  const double rz = DEPTH / 2;
  roof(q, h, eaves, ridge);
  for (int i = 0; i < nb; i++) dormer(q, (i + 0.5) * b, DORMER_W, eaves + DORMER_FOOT, DORMER_H, eaves, ridge, rz, i % 2 == 1);
  for (int i = 1; i < nb; i += 2) dormer(q, (i + 0.5 - (nb == 4 ? 1 : 0)) * b, UP_W, eaves + UP_FOOT, 1.45, eaves, ridge, rz, true);
  if (!pav) {
    for (double x : {0.0, W}) {
      beam(q, {x, eaves + 0.05, -OVER}, {x, ridge + 0.05, rz}, COPING, STONE_D);
      beam(q, {x, ridge + 0.05, rz}, {x, eaves + 0.05, DEPTH + OVER}, COPING, STONE_D);
    }
    stack(q, 0.45, rz, ridge);
    if (h.endR) stack(q, W - 0.45, rz, ridge);
  } else {
    for (double x : {1.4, W - 1.4}) stack(q, x, rz, ridge - 1.2);
    stack(q, W / 2, rz, ridge);
  }

  for (int e = 0; e < 2; e++) {
    const bool end = e == 0 ? h.endL : h.endR;
    const double x = e == 0 ? 0 : W;
    const double nx = e == 0 ? -1 : 1;
    if (!end) continue;
    q.quad({{V3{x, y0, ARC_D}, V3{x, y0, DEPTH}, V3{x, G, DEPTH}, V3{x, G, ARC_D}}}, {nx, 0, 0}, UVQ, brick, FIXED_);   // (the walk's end is open, above)
    q.quad({{V3{x, G, 0}, V3{x, G, DEPTH}, V3{x, eaves, DEPTH}, V3{x, eaves, 0}}}, {nx, 0, 0}, UVQ, brick, FIXED_);
    if (!pav) tri(q, {x, eaves, -OVER}, {x, eaves, DEPTH + OVER}, {x, ridge, rz}, {nx, 0, 0}, brick);
    for (int yi = 1; yi < 4; yi++) for (double zz : {3.2, 9.6}) {
      const double y = BACK_ROWS[yi];
      q.quad({{V3{x + nx * 0.03, y, zz - 0.6}, V3{x + nx * 0.03, y, zz + 0.6}, V3{x + nx * 0.03, y + 1.9, zz + 0.6}, V3{x + nx * 0.03, y + 1.9, zz - 0.6}}}, {nx, 0, 0}, UVQ, GLASS, FIXED_);
    }
  }
}

struct FrontLine { double px, pz, tx, tz, L; };
// place-vosges.ts:285
inline double area(const std::vector<std::array<double, 2>>& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); s += r[i][0] * r[j][1] - r[j][0] * r[i][1]; }
  return s / 2;
}
// place-vosges.ts:293
inline bool onFront(const std::array<double, 2>& a, const std::array<double, 2>& b, const std::vector<FrontLine>& lines) {
  for (const FrontLine& l : lines) {
    auto d = [&](const std::array<double, 2>& p) { return (p[0] - l.px) * l.tz - (p[1] - l.pz) * l.tx; };
    auto s = [&](const std::array<double, 2>& p) { return (p[0] - l.px) * l.tx + (p[1] - l.pz) * l.tz; };
    if (std::abs(d(a)) < 1.5 && std::abs(d(b)) < 1.5 && s(a) > -2 && s(a) < l.L + 2 && s(b) > -2 && s(b) < l.L + 2) return true;
  }
  return false;
}

// place-vosges.ts:301
inline void backs(MeshBuilder& out, const std::vector<FrontLine>& lines) {
  for (const plan_ts::PlanRing& ent : plan_ts::VOSGES_RINGS) {
    const double head = std::isnan(ent.h) ? BACK_H : ent.h;
    std::vector<Ring> caps;
    for (size_t k = 0; k < ent.rings.size(); k++) {
      const std::vector<double>& flat = ent.rings[k];
      std::vector<std::array<double, 2>> pts;
      for (size_t i = 0; i < flat.size(); i += 2) pts.push_back({flat[i], flat[i + 1]});
      if ((area(pts) > 0) != (k == 0)) std::reverse(pts.begin(), pts.end());
      Ring cr;
      for (const auto& p : pts) cr.push_back({p[0], p[1]});
      caps.push_back(cr);
      const size_t n = pts.size();
      for (size_t i = 0; i < n; i++) {
        const auto& a = pts[i]; const auto& c = pts[(i + 1) % n];
        const double L = jsHypot({c[0] - a[0], c[1] - a[1]});
        if (L < 0.4 || onFront(a, c, lines)) continue;
        const double tx = (c[0] - a[0]) / L, tz = (c[1] - a[1]) / L;
        const V3 N = {tz, 0, -tx};
        out.quad({{V3{a[0], -1, a[1]}, V3{c[0], -1, c[1]}, V3{c[0], head, c[1]}, V3{a[0], head, a[1]}}}, N, UVQ, shade(BRICK, 0.9), FIXED_);
        if (L >= 3) {
          const int nbay = (int)jsMax(1, jsRound((L - 1) / BACK_BAY));
          const double step = (L - 1) / nbay;
          for (int j = 0; j < nbay; j++) {
            const double u = 0.5 + step * (j + 0.5);
            for (double y : BACK_ROWS) {
              auto P = [&](double uu, double yy) -> V3 { return {a[0] + tx * uu + N[0] * 0.04, yy, a[1] + tz * uu + N[2] * 0.04}; };
              out.quad({{P(u - 0.8, y), P(u + 0.8, y), P(u + 0.8, y + 1.9), P(u - 0.8, y + 1.9)}}, N, UVQ, GLASS, FIXED_);
            }
          }
        }
      }
    }
    capPolygonWithHoles(out, caps, head, shade(SLATE, 0.85), FIXED_);
  }
}
}  // namespace vosges_ts

// place-vosges.ts:329
inline void placeVosges(MeshBuilder& out, const Fit&) {
  using namespace vosges_ts;
  const size_t first = out.positions.size() / 3, first2 = walks::LM_NEAR ? walks::LM_NEAR->vertexCount() : 0;
  std::vector<FrontLine> lines;
  for (int k = 0; k < N_SIDE; k++) {
    const double* A = plan_ts::VOSGES_CORNERS[k];
    const double* B = plan_ts::VOSGES_CORNERS[(k + 1) % N_SIDE];
    const double L = jsHypot({B[0] - A[0], B[1] - A[1]});
    const double t[2] = {(B[0] - A[0]) / L, (B[1] - A[1]) / L};
    lines.push_back({A[0], A[1], t[0], t[1], L});
    const double in[2] = {-t[1], t[0]};   // into the houses: how along() lays z
    const double t0 = plan_ts::VOSGES_RUNS[k][0], t1 = plan_ts::VOSGES_RUNS[k][1];
    const double W = (t1 - t0) / HOUSES;
    bool pas = false;
    for (const auto& ps : plan_ts::VOSGES_PASSAGES) if (ps[0] == k) { pas = true; break; }
    for (int i = 0; i < HOUSES; i++) {
      const double a = t0 + i * W, c = a + W;
      auto P = [&](double s) -> louvre_palace_ts::P { return {A[0] + t[0] * s, A[1] + t[1] * s}; };
      const bool pav = pas && i == PAVILION;
      const House hs = {W, pav, 0.93 + 0.14 * hash(k * HOUSES + i), i == 0, i == HOUSES - 1};
      louvre_palace_ts::along(out, P(a), P(c), [&](MeshBuilder& q, double) { house(q, hs, [&](double x, double z) { return painted_water::GROUND ? painted_water::GROUND(A[0] + t[0] * (a + x) + in[0] * z, A[1] + t[1] * (a + x) + in[1] * z) : 0.0; }, [&](MeshBuilder& n) { louvre_palace_ts::into(*walks::LM_NEAR, n, P(a), t[0], t[1]); }); });
    }
  }
  backs(out, lines);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
  if (walks::LM_NEAR) for (size_t i = first2; i < walks::LM_NEAR->vertexCount(); i++) walks::LM_NEAR->positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmf2
}  // namespace geo
