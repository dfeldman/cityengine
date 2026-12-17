// lmT5b batch 7: sf/garfield.ts (garfieldMonument), sf/marquis.ts (marriottMarquis_missionAt4th). `// file.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "sf_lmt1.hpp"

namespace geo {
namespace sf_lmt5_b7_ts {

// ---- garfield.ts
namespace gf {
constexpr Rgb GRANITE{0.60, 0.59, 0.56};  // garfield.ts:14
constexpr Rgb PINK{0.62, 0.48, 0.43};
constexpr Rgb BRONZE{0.29, 0.26, 0.21};
constexpr Rgb PATINA{0.27, 0.30, 0.25};
constexpr Rgb LAWN{0.13, 0.22, 0.08};
constexpr double TERRACE_R = 6.4, TERRACE_H = 0.8;

// garfield.ts:75 trophy
inline void trophy(MeshBuilder& out, double s, double y, double face, double m) {
  const double x = s * (face + 0.04);
  for (const double a : {-0.9, -0.45, 0.45, 0.9}) {
    strut(out, {x, y - 0.45, 0}, {x, y + 0.2 + jsCos(a) * 0.25, jsSin(a) * 0.55}, 0.06, 0.04, PATINA, m);
  }
  box(out, x + s * 0.04, y, 0, 0.05, 0.22, 0.09, BRONZE, m);
  box(out, x + s * 0.05, y + 0.27, 0, 0.05, 0.06, 0.05, BRONZE, m);
  for (const double w : {-1.0, 1.0}) {
    strut(out, {x + s * 0.03, y + 0.08, w * 0.06}, {x + s * 0.03, y + 0.42, w * 0.5}, 0.05, 0.16, BRONZE, m);
    strut(out, {x + s * 0.03, y + 0.42, w * 0.5}, {x + s * 0.03, y + 0.18, w * 0.62}, 0.05, 0.1, BRONZE, m);
  }
}

// garfield.ts:92 taper
inline void taper(MeshBuilder& out, double y0, double y1, double a, double b, const Rgb& c, double tag) {
  const double sl = (a - b) / (y1 - y0);
  const double n = jsHypot({1, sl});
  struct Side { V3 nn; int kind; };
  const Side sides[4] = {{{0, sl / n, -1 / n}, 0}, {{0, sl / n, 1 / n}, 1}, {{1 / n, sl / n, 0}, 2}, {{-1 / n, sl / n, 0}, 3}};
  for (const Side& sd : sides) {
    auto f = [&](double u, double v) -> std::pair<double, double> {
      switch (sd.kind) {
        case 0: return {u, -v};
        case 1: return {-u, v};
        case 2: return {v, u};
        default: return {-v, -u};
      }
    };
    auto P = [&](double u, double w, double y) -> V3 { const auto xz = f(u * w, w); return {xz.first, y, xz.second}; };
    out.quad({{P(-1, a, y0), P(1, a, y0), P(1, b, y1), P(-1, b, y1)}}, sd.nn, UVQ, c, tag);
  }
  out.quad({{V3{-b, y1, -b}, V3{b, y1, -b}, V3{b, y1, b}, V3{-b, y1, b}}}, {0, 1, 0}, UVQ, c, tag);
}

// garfield.ts:110 star
inline void star(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, double tag) {
  for (int k = 0; k < 5; k++) {
    const double a = M_PI / 2 + (k * 2 * M_PI) / 5;
    auto p = [&](double ang, double rr) -> V3 { return {x + jsCos(ang) * rr, y + jsSin(ang) * rr, z}; };
    out.quad({{p(a - M_PI / 5, r * 0.4), p(a, r), p(a + M_PI / 5, r * 0.4), V3{x, y, z}}}, {0, 0, -1}, UVQ, c, tag);
  }
}

// garfield.ts:118 FONT
inline const std::map<char, std::vector<std::array<double, 4>>>& FONT() {
  static const std::map<char, std::vector<std::array<double, 4>>> f = {
    {'G', {{0.9, 1, 0.1, 1}, {0.1, 1, 0.1, 0}, {0.1, 0, 0.9, 0}, {0.9, 0, 0.9, 0.45}, {0.9, 0.45, 0.5, 0.45}}},
    {'A', {{0, 0, 0.5, 1}, {0.5, 1, 1, 0}, {0.25, 0.45, 0.75, 0.45}}},
    {'R', {{0.1, 0, 0.1, 1}, {0.1, 1, 0.85, 1}, {0.85, 1, 0.85, 0.5}, {0.85, 0.5, 0.1, 0.5}, {0.4, 0.5, 0.9, 0}}},
    {'F', {{0.15, 0, 0.15, 1}, {0.15, 1, 0.9, 1}, {0.15, 0.5, 0.7, 0.5}}},
    {'I', {{0.5, 0, 0.5, 1}}},
    {'E', {{0.15, 0, 0.15, 1}, {0.15, 1, 0.9, 1}, {0.15, 0.5, 0.7, 0.5}, {0.15, 0, 0.9, 0}}},
    {'L', {{0.15, 1, 0.15, 0}, {0.15, 0, 0.9, 0}}},
    {'D', {{0.15, 0, 0.15, 1}, {0.15, 1, 0.7, 1}, {0.7, 1, 0.9, 0.75}, {0.9, 0.75, 0.9, 0.25}, {0.9, 0.25, 0.7, 0}, {0.7, 0, 0.15, 0}}},
  };
  return f;
}
// garfield.ts:130 letters
inline void letters(MeshBuilder& out, const std::string& text, double cx, double y, double z, double h, double tag) {
  const double w = h * 0.72, gap = h * 0.22, total = text.size() * w + (text.size() - 1) * gap;
  const double sw = h * 0.16;
  for (size_t i = 0; i < text.size(); i++) {
    const double x0 = cx - total / 2 + i * (w + gap);
    const auto it = FONT().find(text[i]);
    if (it == FONT().end()) continue;
    for (const auto& s : it->second) {
      strut(out, {x0 + s[0] * w, y + s[1] * h, z}, {x0 + s[2] * w, y + s[3] * h, z}, sw, 0.05, Rgb{0.66, 0.65, 0.62}, tag);
    }
  }
}
}  // namespace gf

// garfield.ts:30
inline void garfieldMonument(MeshBuilder& out, const Fit& fit) {
  using namespace gf;
  const double g = surfaceTag("granite"), m = surfaceTag("metal");
  const double y0 = fit.groundAt ? fit.groundAt(0, 0) : 0.5;
  prism(out, 0, 0, y0 - 0.6, y0 + TERRACE_H, TERRACE_R, 28, PINK, g, TERRACE_R, false);
  for (int i = 0; i < 28; i++) {
    const double a0 = ((double)i / 28) * M_PI * 2, a1 = ((double)(i + 1) / 28) * M_PI * 2;
    auto P = [&](double a, double r) -> V3 { return {jsSin(a) * r, y0 + TERRACE_H, jsCos(a) * r}; };
    out.quad({{P(a0, TERRACE_R - 0.5), P(a1, TERRACE_R - 0.5), P(a1, TERRACE_R), P(a0, TERRACE_R)}}, {0, 1, 0}, UVQ, PINK, g);
    out.quad({{P(a0, 0), P(a1, 0), P(a1, TERRACE_R - 0.5), P(a0, TERRACE_R - 0.5)}}, {0, 1, 0}, UVQ, LAWN, 0);
  }
  double y = y0 + TERRACE_H;
  const double steps[3][2] = {{4.7, 0.7}, {4.1, 0.35}, {2.6, 0.3}};
  for (const auto& st : steps) {
    const double w = st[0], h = st[1];
    box(out, 0, y + h / 2, 0, w / 2, h / 2, w / 2, GRANITE, g);
    y += h;
  }
  box(out, 0, y + 0.2, 0, 0.9, 0.2, 0.9, GRANITE, g);
  y += 0.4;
  taper(out, y, y + 2.1, 0.8, 0.72, GRANITE, g);
  const double dieY = y;
  y += 2.1;
  box(out, 0, y + 0.16, 0, 0.78, 0.16, 0.78, GRANITE, g);
  y += 0.32;
  box(out, 0, y + 0.12, 0, 0.98, 0.12, 0.98, GRANITE, g);
  box(out, 0, y + 0.3, 0, 1.06, 0.06, 1.06, GRANITE, g);
  y += 0.36;
  box(out, 0, y + 0.12, 0, 0.62, 0.12, 0.62, GRANITE, g);
  y += 0.24;
  box(out, 0, y + 0.04, 0, 0.55, 0.04, 0.5, BRONZE, m);
  y += 0.08;
  letters(out, "GARFIELD", 0, dieY + 1.3, -0.77 - 0.02 - 0.07 * 0.25, 0.17, g);
  for (const double s : {-1.0, 1.0}) star(out, s * 0.42, dieY + 2.26, -0.79, 0.09, BRONZE, m);
  for (const double s : {-1.0, 1.0}) trophy(out, s, dieY + 1.15, 0.74, m);
}

// ---- marquis.ts
namespace mq {
constexpr Rgb ROOF{0.45, 0.45, 0.46};  // marquis.ts:13
constexpr Rgb CREAM{0.86, 0.83, 0.76};
constexpr Rgb JUKE{0.38, 0.55, 0.74};
constexpr Rgb JUKE_DARK{0.3, 0.46, 0.64};

// marquis.ts:19 heightOf
inline double heightOf(const Fit& fit, double h) { return (fit.height > 0.6 * h && fit.height < 1.6 * h) ? fit.height : h; }

// marquis.ts:25 clipSquare
inline Ring clipSquare(const Ring& ring, const P2& c, double ax, double az, double s) {
  auto toUV = [&](const P2& p) -> P2 { return {(p.x - c.x) * ax + (p.z - c.z) * az, -(p.x - c.x) * az + (p.z - c.z) * ax}; };
  auto fromUV = [&](const P2& q) -> P2 { return {c.x + q.x * ax - q.z * az, c.z + q.x * az + q.z * ax}; };
  Ring poly;
  for (const P2& p : ring) poly.push_back(toUV(p));
  for (int pl = 0; pl < 4; pl++) {
    auto f = [&](const P2& q) -> double {
      switch (pl) { case 0: return s - q.x; case 1: return s + q.x; case 2: return s - q.z; default: return s + q.z; }
    };
    Ring out;
    for (size_t i = 0; i < poly.size(); i++) {
      const P2 a = poly[i], b = poly[(i + 1) % poly.size()];
      const double fa = f(a), fb = f(b);
      if (fa >= 0) out.push_back(a);
      if ((fa >= 0) != (fb >= 0)) { const double t = fa / (fa - fb); out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}); }
    }
    poly = out;
    if (poly.size() < 3) return {};
  }
  Ring clean;
  for (const P2& q : poly) {
    if (clean.empty() || jsHypot({q.x - clean.back().x, q.z - clean.back().z}) > 0.3) clean.push_back(q);
  }
  if (clean.size() > 2 && jsHypot({clean[0].x - clean.back().x, clean[0].z - clean.back().z}) < 0.3) clean.pop_back();
  if (clean.size() < 3) return {};
  Ring r;
  for (const P2& q : clean) r.push_back(fromUV(q));
  return r;
}

// marquis.ts:51 arch
inline void arch(MeshBuilder& out, const EdgeAt& e, double r, double y) {
  const P2 m = e.mid;
  const int seg = 12;
  auto P = [&](double a, double rr) -> V3 { return {m.x + e.tx * jsCos(a) * rr + e.nx * 0.15, y + jsSin(a) * rr, m.z + e.tz * jsCos(a) * rr + e.nz * 0.15}; };
  const std::array<V2, 4> UVA = {{{0, 0}, {0, 1}, {1, 1}, {1, 0}}};
  for (int k = 0; k < seg; k++) {
    const double a0 = ((double)k / seg) * M_PI, a1 = ((double)(k + 1) / seg) * M_PI;
    for (const double s : {1.0, -1.0}) {
      std::array<V3, 4> quad = {P(a0, 0), P(a0, r), P(a1, r), P(a1, 0)};
      if (!(s > 0)) quad = {quad[3], quad[2], quad[1], quad[0]};
      out.quad(quad, {e.nx * s, 0, e.nz * s}, UVA, k % 2 ? JUKE : JUKE_DARK, surfaceTag("glass"));
    }
    if (k > 0) for (const double s2 : {1.0, -1.0}) {
      const V3 a = P(a0, 0.6), b = P(a0, r);
      out.quad({{a, b, V3{b[0] + e.nx * 0.1 * s2, b[1], b[2] + e.nz * 0.1 * s2}, V3{a[0] + e.nx * 0.1 * s2, a[1], a[2] + e.nz * 0.1 * s2}}}, {e.tx, 0, e.tz}, UVA, CREAM, 0);
    }
    for (const double s : {1.0, -1.0}) {
      std::array<V3, 4> q = {P(a0, r), P(a0, r + 0.5), P(a1, r + 0.5), P(a1, r)};
      if (!(s > 0)) q = {q[3], q[2], q[1], q[0]};
      out.quad(q, {e.nx * s, 0, e.nz * s}, UVA, CREAM, 0);
    }
  }
}
}  // namespace mq

// marquis.ts:76
inline void marriottMarquis_missionAt4th(MeshBuilder& out, const Fit& fit) {
  using namespace mq;
  const double H = heightOf(fit, 133);
  const Ring ring = towerRing(fit);
  double sx = 0, sz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    const double a = jsAtan2(e.tz, e.tx) * 4;
    sx += jsCos(a) * e.L; sz += jsSin(a) * e.L;
  }
  const double th = jsAtan2(sz, sx) / 4;
  const double ax = jsCos(th), az = jsSin(th);
  double A = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];
    const double k = p.x * q.z - q.x * p.z;
    A += k; cx += (p.x + q.x) * k; cz += (p.z + q.z) * k;
  }
  const P2 c = std::fabs(A) > 1e-6 ? P2{cx / (3 * A), cz / (3 * A)} : P2{0, 0};
  double D = 0;
  for (const P2& p : ring) D = jsMax(jsMax(D, std::fabs((p.x - c.x) * ax + (p.z - c.z) * az)), std::fabs(-(p.x - c.x) * az + (p.z - c.z) * ax));
  TowerFace face = lmt1::TFB(FaceKind::bands, CREAM).glass(Rgb{0.34, 0.47, 0.62}).floor(3.1).solid(0.42).mat("ashlar");
  const int TIERS = 6;
  double tierS[TIERS], tierTop[TIERS];
  for (int k = 0; k < TIERS; k++) { tierS[k] = D * (1 - 0.115 * k) + 0.01; tierTop[k] = H * (0.36 + 0.1 * k); }
  const double coreTop = H * 0.9;
  tierTop[TIERS - 1] = coreTop;
  double y0 = 0;
  std::vector<Ring> rings;
  for (int k = 0; k < TIERS; k++) {
    const Ring r = k == 0 ? ring : clipSquare(ring, c, ax, az, tierS[k]);
    if (r.size() < 3) break;
    rings.push_back(r);
    faceBand(out, r, y0, tierTop[k], face);
    capPolygon(out, r, tierTop[k], ROOF, 0);
    y0 = tierTop[k];
  }
  if (rings.empty()) return;
  const Ring core = rings.back();
  const Ring crown = offsetRing(core, -1);
  {
    TowerFace cf = lmt1::TFB(FaceKind::curtain, JUKE).glass(JUKE).floor(3.2).pitch(1.8).solid(0.08).glassIsWall();
    faceBand(out, crown, coreTop, H, cf);
  }
  capPolygon(out, crown, H, ROOF, 0);
  for (size_t i = 0; i < crown.size(); i++) {
    const EdgeAt e = edgeAt(crown, (int)i);
    if (e.L < 10) continue;
    arch(out, e, jsMin(e.L * 0.47, 13), H);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "garfieldMonument") garfieldMonument(out, f);
  else if (k == "marriottMarquis_missionAt4th") marriottMarquis_missionAt4th(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "garfieldMonument" || k == "marriottMarquis_missionAt4th"; }

}  // namespace sf_lmt5_b7_ts
}  // namespace geo
