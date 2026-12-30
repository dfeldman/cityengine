// landmarks/sf/showpieces/haas-lilienthal.ts — haasLilienthalHouse (lmT32). Line by line; `// haas-lilienthal.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spc {
namespace haas_ts {

// haas-lilienthal.ts:38
constexpr double FIXED_ = 0;
inline double Tclap() { return surfaceTag("clapboard"); }
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Tbrick() { return surfaceTag("brick"); }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// haas-lilienthal.ts:45 today's sage body, its paler trim, the darker accents, the shingles in the gables
inline const Rgb BODY{0.47, 0.52, 0.48};
inline const Rgb TRIM{0.6, 0.65, 0.62};
inline const Rgb ACCENT{0.33, 0.38, 0.35};
inline const Rgb SHINGLE{0.42, 0.47, 0.44};
inline const Rgb BASE{0.55, 0.59, 0.56};
inline const Rgb GLASS{0.13, 0.15, 0.17};
inline const Rgb DOOR{0.24, 0.17, 0.12};
inline const Rgb ROOF{0.33, 0.31, 0.31};
inline const Rgb CONE{0.27, 0.23, 0.22};
inline const Rgb CHIMNEY{0.55, 0.27, 0.2};
inline const Rgb WALL{0.6, 0.62, 0.6};
inline const Rgb IRON{0.12, 0.13, 0.13};

// haas-lilienthal.ts:58
inline void hquad(MeshBuilder& o, const std::array<V3, 4>& p, const Rgb& c, double tag = FIXED_) {
  const double ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
  const double bx = p[3][0] - p[0][0], by = p[3][1] - p[0][1], bz = p[3][2] - p[0][2];
  double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
  const double l = jsOr1(jsHypot({nx, ny, nz}));
  nx /= l; ny /= l; nz /= l;
  o.quad(p, {nx, ny, nz}, UV, c, tag);
}

// haas-lilienthal.ts:72 gable options
struct GableOpts { bool panel = true; bool shelf = true; std::optional<double> brackets; };

// haas-lilienthal.ts:72 a gable end facing -z at z = 0, centred on x = 0
inline MeshBuilder hgable(double hw, double h, double y0, const GableOpts& o = {}) {
  MeshBuilder g;
  hquad(g, {{{hw, y0, 0.02}, {-hw, y0, 0.02}, {0, y0 + h, 0.02}, {0, y0 + h, 0.02}}}, SHINGLE, Tclap());   // :75
  for (int k = 0; k < 3; k++) {   // :77
    const double y = y0 + h * (0.14 + k * 0.17);
    const double w = hw * (1 - (y - y0) / h) - 0.15;
    if (w < 0.3) break;
    box(g, 0, y, -0.02, w, 0.22, 0.03, k % 2 ? ACCENT : SHINGLE, FIXED_);
    box(g, 0, y + 0.27, -0.03, w, 0.04, 0.04, TRIM, FIXED_);
  }
  for (double s : {-1.0, 1.0}) beam(g, {s * (hw + 0.25), y0 - 0.12, -0.12}, {0, y0 + h + 0.12, -0.12}, 0.07, TRIM, 0.18);   // :85
  box(g, 0, y0 + h * 0.62, -0.1, 0.07, h * 0.38 + 0.45, 0.07, TRIM, FIXED_);
  box(g, 0, y0 + h + 0.55, -0.1, 0.12, 0.14, 0.12, TRIM, FIXED_);
  if (o.panel) box(g, 0, y0 + h * 0.66, -0.06, jsMin(0.9, hw * 0.22), h * 0.11, 0.04, TRIM, FIXED_);   // :88
  if (o.shelf) {   // :89
    box(g, 0, y0 + 0.05, -0.2, hw + 0.15, 0.1, 0.24, TRIM, FIXED_);
    const double n = o.brackets ? *o.brackets : jsMax(2, jsRound(hw / 0.9));
    for (int k = 0; k <= n; k++) box(g, -hw + 0.3 + ((2 * hw - 0.6) * k) / n, y0 - 0.25, -0.17, 0.06, 0.2, 0.17, TRIM, FIXED_);
  }
  return g;
}

// haas-lilienthal.ts:99 a window on a wall plane
inline void hwin(MeshBuilder& o, Face face, double plane, double t, double y0, double w, double h) {
  pane(o, face, plane, t, y0 - 0.12, w + 0.3, h + 0.2, TRIM, 0.04);
  pane(o, face, plane, t, y0, w, h, GLASS, 0.07);
  const double out = face == Face::mz || face == Face::mx ? -1 : 1;
  const double off = 0.13 * out;
  if (face == Face::mz || face == Face::pz) box(o, t, y0 + h + 0.2, plane + off, w / 2 + 0.25, 0.08, 0.1, TRIM, FIXED_);
  else box(o, plane + off, y0 + h + 0.2, t, 0.1, 0.08, w / 2 + 0.25, TRIM, FIXED_);
}

// haas-lilienthal.ts:109 windows evenly along a wall
inline void hwinRow(MeshBuilder& o, Face face, double plane, double t0, double t1, const std::vector<double>& sills, double h,
                    double pitch = 2.6, double w = 1.0) {
  if (t1 - t0 < 1.4) return;
  const double n = jsMax(1, std::floor((t1 - t0) / pitch));
  for (double y : sills) for (int i = 0; i < n; i++) (hwin)(o, face, plane, t0 + ((t1 - t0) * (i + 0.5)) / n, y, w, h);
}

// haas-lilienthal.ts:117 mirror a builder across x, flipping its windings
inline void hmirrorX(MeshBuilder& part) {
  for (size_t i = 0; i < part.positions.size(); i += 3) { part.positions[i] = -part.positions[i]; part.normals[i] = -part.normals[i]; }
  for (size_t i = 0; i < part.indices.size(); i += 3) { const uint32_t t = part.indices[i + 1]; part.indices[i + 1] = part.indices[i + 2]; part.indices[i + 2] = t; }
}

// Math.max(...xs) / Math.min(...xs)
inline double hmaxOf(const std::vector<double>& xs) { double m = -std::numeric_limits<double>::infinity(); for (double v : xs) m = jsMax(m, v); return m; }
inline double hminOf(const std::vector<double>& xs) { double m = std::numeric_limits<double>::infinity(); for (double v : xs) m = jsMin(m, v); return m; }
inline std::vector<double> hxs(const std::vector<P2>& q) { std::vector<double> r; for (const auto& p : q) r.push_back(p.x); return r; }
inline std::vector<double> hzs(const std::vector<P2>& q) { std::vector<double> r; for (const auto& p : q) r.push_back(p.z); return r; }
template <class F> std::vector<P2> hfilter(const std::vector<P2>& q, F f) { std::vector<P2> r; for (const auto& p : q) if (f(p)) r.push_back(p); return r; }

struct HEdge { P2 a, b; double L, nx, nz, mx, mz; };

// haas-lilienthal.ts:122
inline void haas(MeshBuilder& out, const Fit& fit) {
  // ---- the frame
  std::vector<P2> ring = fit.ring && fit.ring->size() >= 4 ? *fit.ring : std::vector<P2>{
    {-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};   // :124
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());   // :129
  double C = 0, S = 0;   // :131
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z}), t = jsAtan2(b.z - a.z, b.x - a.x);
    C += L * jsCos(4 * t); S += L * jsSin(4 * t);
  }
  auto turn = [](const std::vector<P2>& q, double a) {   // :145
    std::vector<P2> r;
    for (const auto& p : q) r.push_back({p.x * jsCos(a) + p.z * jsSin(a), -p.x * jsSin(a) + p.z * jsCos(a)});
    return r;
  };
  auto span = [](const std::vector<P2>& q) -> double { return q.size() ? (hmaxOf)(hxs(q)) - (hminOf)(hxs(q)) : 0; };   // :146
  double beta = jsAtan2(S, C) / 4, best = -std::numeric_limits<double>::infinity();   // :147
  for (int k = 0; k < 4; k++) {
    const double a = jsAtan2(S, C) / 4 + (k * M_PI) / 2;
    const std::vector<P2> q = turn(ring, a);
    const double z0 = (hminOf)(hzs(q)), z1 = (hmaxOf)(hzs(q)), d = z1 - z0;
    const double score = (d >= span(q) ? 100 : 0) + span(hfilter(q, [&](const P2& p) { return p.z > z1 - 0.4 * d; }))
      - span(hfilter(q, [&](const P2& p) { return p.z < z0 + 0.25 * d; }))
      - 0.01 * std::fabs(jsAtan2(jsSin(a), jsCos(a)));
    if (score > best) { best = score; beta = a; }
  }
  const double cb = jsCos(beta), sn = jsSin(beta);   // :156
  std::vector<P2> P = turn(ring, beta);
  const double zMin = (hminOf)(hzs(P)), zMax = (hmaxOf)(hzs(P));
  const double D = zMax - zMin;
  auto mean = [](const std::vector<P2>& q) -> double { double t = 0; for (const auto& p : q) t = t + p.x; return t / jsMax(1, (double)q.size()); };   // :161
  const bool mirror = mean(hfilter(P, [&](const P2& p) { return p.z > zMin + 0.6 * D; })) > mean(hfilter(P, [&](const P2& p) { return p.z < zMin + 0.3 * D; })) + 0.5;
  if (mirror) { for (auto& p : P) p.x = -p.x; std::reverse(P.begin(), P.end()); }   // :163
  auto toModel = [&](double x, double z) -> P2 {   // :164
    const double mx = mirror ? -x : x;
    return {mx * cb - z * sn, mx * sn + z * cb};
  };
  auto ground = [&](double x, double z, double d) -> double {   // :168
    if (!fit.groundAt) return d;
    const P2 m = toModel(x, z);
    return fit.groundAt(m.x, m.z);
  };
  std::vector<HEdge> E;   // :174 the edges with their outward normals (dz, -dx)
  for (size_t i = 0; i < P.size(); i++) {
    const P2 a = P[i], b = P[(i + 1) % P.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    HEdge e{a, b, L, (b.z - a.z) / L, -(b.x - a.x) / L, (a.x + b.x) / 2, (a.z + b.z) / 2};
    if (e.L > 0.4) E.push_back(e);
  }
  auto efilter = [&](auto f) { std::vector<HEdge> r; for (const auto& e : E) if (f(e)) r.push_back(e); return r; };
  auto byLdesc = [](std::vector<HEdge> v) { std::stable_sort(v.begin(), v.end(), [](const HEdge& p, const HEdge& q) { return q.L - p.L < 0; }); return v; };
  const double wP = zMin;   // :180
  const std::vector<HEdge> south = efilter([&](const HEdge& e) { return e.nx < -0.9 && e.mz > wP + 0.1 * D && e.mz < wP + 0.62 * D; });
  double uS;
  if (south.size()) {
    double sa = 0, sb = 0;
    for (const auto& e : south) sa = sa + e.mx * e.L;
    for (const auto& e : south) sb = sb + e.L;
    uS = sa / sb;
  } else uS = (hminOf)(hxs(P)) + 3;
  const std::vector<HEdge> north = byLdesc(efilter([&](const HEdge& e) { return e.nx > 0.9 && e.mz > wP + 0.1 * D && e.mz < wP + 0.8 * D; }));
  const double uN = north.size() ? north[0].mx : (hmaxOf)(hxs(P));   // :185
  std::vector<double> fronts;   // :187
  for (const auto& e : E) if (e.nz < -0.9 && e.mx > uS && e.mx < uN) fronts.push_back(e.mz);
  std::stable_sort(fronts.begin(), fronts.end(), [](double p, double q) { return p - q < 0; });
  double wF = wP + 1.8;
  for (double z : fronts) if (z > wP + 0.8 && z < wP + 3.5) { wF = z; break; }
  const std::vector<HEdge> porchEdges = byLdesc(efilter([&](const HEdge& e) { return e.nz < -0.9 && e.mz < wP + 0.4; }));   // :189
  const HEdge* porchEdge = porchEdges.size() ? &porchEdges[0] : nullptr;
  double uP0 = porchEdge ? jsMin(porchEdge->a.x, porchEdge->b.x) : uN - 5;
  double uP1 = porchEdge ? jsMax(porchEdge->a.x, porchEdge->b.x) : uN;
  if (uP1 - uP0 > 0.55 * (uN - uS)) uP0 = uP1 - 0.45 * (uN - uS);
  uP1 = jsMin(uP1, uN);
  const double mid = (uS + uN) / 2;   // :195
  std::vector<double> backs;
  for (const auto& p : P) if (p.x > mid + 0.5) backs.push_back(p.z);
  const double wR = jsMax(wF + 8, backs.size() ? (hmaxOf)(backs) : zMax);
  const std::vector<P2> wingPts = hfilter(P, [&](const P2& p) { return p.x < uS - 2; });   // :199
  const bool hasWing = wingPts.size() >= 2;
  const double uW = hasWing ? (hminOf)(hxs(wingPts)) : uS;
  const double wW = hasWing ? (hminOf)(hzs(wingPts)) : wR;
  const double wB = zMax;
  std::vector<double> rearU;
  for (const auto& p : P) if (p.z > wR + 0.5) rearU.push_back(p.x);
  const double uWn = jsMax(uS + 1, rearU.size() ? (hmaxOf)(rearU) : uS + 1);
  const std::vector<P2> nb = hfilter(P, [&](const P2& p) { return p.x > uN + 0.6; });   // :207
  const std::vector<HEdge> sBays = byLdesc(efilter([&](const HEdge& e) { return e.nx < -0.9 && e.mx < uS - 0.5 && e.mx > uS - 2.5 && e.mz < wW - 1; }));
  const HEdge* sBay = sBays.size() ? &sBays[0] : nullptr;

  // ---- heights :212
  const double G = jsMax(0, jsMin(2.5, fit.grade ? *fit.grade : 0.4));
  const double B = G + 2.7;
  const double F2 = B + 4.15;
  const double EV = F2 + 4.2;
  const double RISE = 5.8;
  const std::vector<double> sills1 = {B + 0.75}, sills2 = {F2 + 0.7};
  std::vector<double> sills12 = sills1; sills12.insert(sills12.end(), sills2.begin(), sills2.end());
  const double WH = 2.5;

  MeshBuilder o;   // :221

  // ---- the body :224
  auto body = [&](double x0, double x1, double z0, double z1, double y1) {
    box(o, (x0 + x1) / 2, y1 / 2, (z0 + z1) / 2, (x1 - x0) / 2, y1 / 2, (z1 - z0) / 2, BODY, Tclap());
    box(o, (x0 + x1) / 2, B / 2, (z0 + z1) / 2, (x1 - x0) / 2 + 0.06, B / 2, (z1 - z0) / 2 + 0.06, BASE, Tstucco());
    box(o, (x0 + x1) / 2, B + 0.05, (z0 + z1) / 2, (x1 - x0) / 2 + 0.12, 0.12, (z1 - z0) / 2 + 0.12, TRIM, FIXED_);
    if (y1 > F2 + 1) box(o, (x0 + x1) / 2, F2, (z0 + z1) / 2, (x1 - x0) / 2 + 0.14, 0.16, (z1 - z0) / 2 + 0.14, TRIM, FIXED_);
    box(o, (x0 + x1) / 2, y1 - 0.2, (z0 + z1) / 2, (x1 - x0) / 2 + 0.35, 0.22, (z1 - z0) / 2 + 0.35, TRIM, FIXED_);
  };
  body(uS, uN, wF, wR, EV);   // :233
  if (hasWing) body(uW, uWn, wW, wB, EV);
  if (nb.size() >= 2) {   // :235
    const double z0 = (hminOf)(hzs(nb)), z1 = (hmaxOf)(hzs(nb)), x1 = (hmaxOf)(hxs(nb));
    body(uN - 0.2, x1, z0, z1, F2 + 3.6);
    roof(o, uN - 0.2, x1 + 0.3, z0 - 0.3, z1 + 0.3, F2 + 3.6, 1.2, (x1 - uN) / 2 + 0.25, 0.8, ROOF);
    (hwinRow)(o, Face::px, x1, z0 + 0.4, z1 - 0.4, sills12, WH, 2.2);
  }

  // ---- the roofs :242
  const double hwMain = (uN - uS) / 2 + 0.4;
  roof(o, uS - 0.4, uN + 0.4, wF - 0.35, wR + 0.4, EV, RISE, hwMain, hwMain, ROOF);
  const double TR = 2.15;   // :247
  const double tu = uS + TR - 0.15, tw = wF + TR - 0.5;
  const double fg0 = tu, fg1 = uN + 0.4, fhw = (fg1 - fg0) / 2, fmid = (fg0 + fg1) / 2, FRISE = RISE + 0.5;
  roof(o, fg0, fg1, wF - 0.35, wF + fhw + 2, EV, FRISE, fhw, 0, ROOF);
  { GableOpts go; go.brackets = 6; placed(o, (hgable)(fhw, FRISE, EV, go), 0, fmid, wF - 0.42); }
  if (hasWing) {   // :252
    const double hw = (uWn - uW) / 2 + 0.4, cx = (uW + uWn) / 2;
    roof(o, uW - 0.4, uWn + 0.4, wW + 1, wB + 0.4, EV, RISE * 0.8, hw, hw, ROOF);
    roof(o, uW - 0.4, uWn + 0.4, wW - 0.35, wW + hw + 1.5, EV, RISE * 0.8, hw, 0, ROOF);
    placed(o, (hgable)(hw, RISE * 0.8, EV, {}), 0, cx, wW - 0.42);
    const double bw = jsMin(1.8, hw * 0.4);   // :258
    box(o, cx, (B + EV - 0.6) / 2, wW - 0.55, bw, (EV - 0.6 - B) / 2, 0.55, BODY, Tclap());
    box(o, cx, EV - 0.5, wW - 0.6, bw + 0.2, 0.15, 0.68, TRIM, FIXED_);
    for (double y : {B + 0.75, F2 + 0.7}) (hwin)(o, Face::mz, wW - 1.1, cx, y, bw * 1.2, WH);
    (hwinRow)(o, Face::mz, wW, uW + 0.3, cx - bw - 0.3, sills12, WH, 2.4);
    (hwinRow)(o, Face::mx, uW, wW + 0.6, wB - 0.6, sills12, WH, 2.8);
    (hwinRow)(o, Face::pz, wB, uW + 0.6, uWn - 0.6, {F2 + 0.7}, WH, 2.8);
  }
  // :267 the south gable over its bay, and the bay
  const bool hasSb = sBay != nullptr;
  const double sbU = hasSb ? sBay->mx : 0, sbZ0 = hasSb ? jsMin(sBay->a.z, sBay->b.z) : 0, sbZ1 = hasSb ? jsMax(sBay->a.z, sBay->b.z) : 0;
  const double sgz0 = hasSb ? sbZ0 : wF + 0.45 * (wR - wF), sgz1 = hasSb ? sbZ1 : wF + 0.65 * (wR - wF);
  const double sgu = hasSb ? sbU : uS - 1;
  {
    const double hw = (sgz1 - sgz0) / 2 + 0.3, cz = (sgz0 + sgz1) / 2;   // :272
    box(o, (sgu + uS) / 2, EV / 2, cz, (uS - sgu) / 2 + 0.05, EV / 2, (sgz1 - sgz0) / 2, BODY, Tclap());
    box(o, (sgu + uS) / 2, B / 2, cz, (uS - sgu) / 2 + 0.1, B / 2, (sgz1 - sgz0) / 2 + 0.06, BASE, Tstucco());
    box(o, sgu, EV - 0.2, cz, 0.35, 0.22, (sgz1 - sgz0) / 2 + 0.35, TRIM, FIXED_);
    box(o, sgu, F2, cz, 0.14, 0.16, (sgz1 - sgz0) / 2 + 0.14, TRIM, FIXED_);
    roof(o, sgu - 0.4, mid, cz - hw, cz + hw, EV, RISE * 0.82, 0, hw, ROOF);
    placed(o, (hgable)(hw, RISE * 0.82, EV, {}), M_PI / 2, sgu - 0.42, cz);
    (hwinRow)(o, Face::mx, sgu, sgz0 + 0.3, sgz1 - 0.3, sills12, WH, 2.0);
    pane(o, Face::mx, sgu - 0.42, cz, EV + 1.0, 0.9, 1.5, GLASS, 0.08);
  }
  // :283 the red-brick chimney
  const double chz = (wF + 4.5 + sgz0) / 2;
  box(o, uS - 0.45, (EV + RISE + 0.6) / 2, chz, 0.55, (EV + RISE + 0.6) / 2, 0.75, CHIMNEY, Tbrick());
  box(o, uS - 0.45, EV + RISE + 0.75, chz, 0.68, 0.18, 0.88, CHIMNEY, Tbrick());
  (hwinRow)(o, Face::mx, uS, wF + 4.8, chz - 1.0, sills12, WH, 2.4);   // :288
  (hwinRow)(o, Face::mx, uS, chz + 1.0, sgz0 - 0.2, sills12, WH, 2.4);
  (hwinRow)(o, Face::mx, uS, sgz1 + 0.3, (hasWing ? wW : wR) - 0.3, sills12, WH, 2.6);
  {
    const double nz0 = nb.size() >= 2 ? (hminOf)(hzs(nb)) : wF + 5;   // :292
    const double nz1 = nb.size() >= 2 ? (hmaxOf)(hzs(nb)) : wF + 5;
    (hwinRow)(o, Face::px, uN, wF + 2.2, nz0 - 0.3, sills12, WH, 2.4);
    (hwinRow)(o, Face::px, uN, nz1 + 0.3, wR - 0.5, sills12, WH, 2.8);
    (hwinRow)(o, Face::pz, wR, uWn + 0.5, uN - 0.5, sills12, WH, 2.8);
  }

  // ---- the tower :300
  const double TOP = EV + 5.0;
  prism(o, tu, tw, 0, B, TR + 0.06, 12, BASE, Tstucco());
  prism(o, tu, tw, B, TOP, TR, 12, BODY, Tclap(), TR, false);
  {
    const double rows[5][3] = {{B, 0.12, 0.14}, {F2, 0.16, 0.18}, {EV - 0.25, 0.35, 0.25}, {TOP - 1.25, 0.08, 0.7}, {TOP - 0.15, 0.4, 0.22}};
    for (const auto& r : rows) {
      const double y = r[0], d = r[1], h = r[2];
      prism(o, tu, tw, y - h, y + h, TR + d, 12, y > TOP - 2 && h > 0.5 ? TRIM : TRIM, FIXED_, TR + d, false);
    }
  }
  prism(o, tu, tw, TOP - 1.0, TOP - 0.5, TR + 0.1, 12, ACCENT, FIXED_, TR + 0.1, false);   // :308
  auto tsash = [&](double y0, double h, double w) {   // :310
    for (int k = 0; k < 12; k++) {
      const double a = ((k + 0.5) / 12) * M_PI * 2;
      const double nx = jsSin(a), nz = jsCos(a);
      if (nz > 0.5 && nx > -0.2) continue;
      MeshBuilder f;
      pane(f, Face::mz, -(TR * jsCos(M_PI / 12)), 0, y0 - 0.1, w + 0.2, h + 0.18, TRIM, 0.03);
      pane(f, Face::mz, -(TR * jsCos(M_PI / 12)), 0, y0, w, h, GLASS, 0.06);
      placed(o, f, a + M_PI, tu, tw);
    }
  };
  tsash(B + 0.75, WH, 0.72);   // :321
  tsash(F2 + 0.7, WH, 0.72);
  tsash(EV + 0.6, 1.5, 0.6);
  for (int k = 0; k < 4; k++) {   // :325
    const double a = M_PI + k * (M_PI / 2) - M_PI / 4;
    MeshBuilder d;
    box(d, 0, TOP + 0.7, -TR + 0.05, 0.5, 0.85, 0.35, TRIM, FIXED_);
    pane(d, Face::mz, -TR - 0.3, 0, TOP + 0.15, 0.55, 1.05, GLASS, 0.06);
    roof(d, -0.65, 0.65, -TR - 0.35, -TR + 0.6, TOP + 1.55, 0.75, 0.65, 0, ROOF);
    (hquad)(d, {{{0.62, TOP + 1.55, -TR - 0.38}, {-0.62, TOP + 1.55, -TR - 0.38}, {0, TOP + 2.25, -TR - 0.38}, {0, TOP + 2.25, -TR - 0.38}}}, TRIM);
    placed(o, d, a, tu, tw);
  }
  prism(o, tu, tw, TOP + 0.05, TOP + 5.3, TR + 0.45, 12, CONE, FIXED_, 0.16);   // :335
  prism(o, tu, tw, TOP + 5.0, TOP + 5.6, 0.3, 8, TRIM, FIXED_, 0.22);
  prism(o, tu, tw, TOP + 5.6, TOP + 6.0, 0.22, 8, TRIM, FIXED_, 0.1);
  prism(o, tu, tw, TOP + 6.0, TOP + 6.6, 0.12, 6, ACCENT, FIXED_, 0.02);

  // ---- the Franklin front :340
  const double cu0 = tu + TR, cu1 = uP0;
  if (cu1 - cu0 > 1.2) {
    (hwin)(o, Face::mz, wF, (cu0 + cu1) / 2, B + 0.75, jsMin(1.1, cu1 - cu0 - 0.6), WH);
    (hwin)(o, Face::mz, wF, (cu0 + cu1) / 2, F2 + 0.7, jsMin(1.1, cu1 - cu0 - 0.6), WH);
  }
  (hwin)(o, Face::mz, wF, (uP0 + uP1) / 2 - 0.75, F2 + 0.7, 0.95, WH);   // :348
  (hwin)(o, Face::mz, wF, (uP0 + uP1) / 2 + 0.75, F2 + 0.7, 0.95, WH);
  box(o, (uP0 + uP1) / 2, F2 + 2.0, wF - 0.08, 0.25, 0.9, 0.05, TRIM, FIXED_);
  {   // :352 the loggia
    const double lw = jsMin(3.8, fhw * 0.7), lu = fmid, z = wF - 0.45;
    const double y0 = EV + 0.15, h = 2.1;
    pane(o, Face::mz, z + 0.03, lu, y0, lw, h - 0.4, GLASS, 0.0);
    for (int k = 0; k < 7; k++) {
      const double t0 = ((double)k / 7) * M_PI, t1 = ((double)(k + 1) / 7) * M_PI;
      beam(o, {lu + jsCos(t0) * lw / 2, y0 + h - 0.4 + jsSin(t0) * 0.55, z - 0.05}, {lu + jsCos(t1) * lw / 2, y0 + h - 0.4 + jsSin(t1) * 0.55, z - 0.05}, 0.1, TRIM, 0.08);
    }
    pane(o, Face::mz, z + 0.03, lu, y0 + h - 0.4, lw * 0.8, 0.45, GLASS, 0.0);
    for (double s : {-1.0, 1.0}) box(o, lu + s * (lw / 2 + 0.1), y0 + (h - 0.4) / 2, z - 0.05, 0.12, (h - 0.4) / 2, 0.1, TRIM, FIXED_);
    box(o, lu, y0 - 0.1, z - 0.55, lw / 2 + 0.5, 0.12, 0.5, TRIM, FIXED_);   // :364
    box(o, lu, y0 + 0.85, z - 0.95, lw / 2 + 0.5, 0.06, 0.08, TRIM, FIXED_);
    box(o, lu, y0 + 0.42, z - 0.95, lw / 2 + 0.45, 0.33, 0.03, ACCENT, FIXED_);
    for (int k = 0; k <= 6; k++) box(o, lu - lw / 2 - 0.4 + ((lw + 0.8) * k) / 6, y0 + 0.42, z - 0.98, 0.05, 0.38, 0.05, TRIM, FIXED_);
    for (double s : {-1.0, 1.0}) box(o, lu + s * (lw / 2 + 0.2), y0 - 0.5, z - 0.4, 0.08, 0.3, 0.4, TRIM, FIXED_);
  }
  {   // :371 the entrance porch
    const double pw = uP1 - uP0, pc = (uP0 + uP1) / 2, depth = wF - wP;
    const double ptop = B + 3.3;
    box(o, pc, B / 2, (wP + wF) / 2, pw / 2, B / 2, depth / 2 + 0.02, BASE, Tstucco());
    box(o, pc, B + 0.06, (wP + wF) / 2, pw / 2 + 0.08, 0.08, depth / 2 + 0.06, TRIM, FIXED_);
    for (double s : {-1.0, 1.0}) {
      box(o, pc + s * (pw / 2 - 0.22), (B + ptop) / 2, wP + 0.22, 0.2, (ptop - B) / 2, 0.2, TRIM, FIXED_);
      box(o, pc + s * (pw / 2 - 0.22), B + 0.5, wP + 0.22, 0.27, 0.5, 0.27, TRIM, FIXED_);
    }
    box(o, pc, ptop + 0.3, wP + 0.1, pw / 2 + 0.1, 0.32, 0.12, TRIM, FIXED_);   // :381
    box(o, pc, ptop + 0.3, (wP + wF) / 2, pw / 2 + 0.1, 0.32, depth / 2, BODY, Tclap());
    const double ar = pw / 2 - 0.42;
    for (int k = 0; k < 6; k++) {
      const double t0 = ((double)k / 6) * M_PI, t1 = ((double)(k + 1) / 6) * M_PI;
      beam(o, {pc + jsCos(t0) * ar, ptop - 0.9 + jsSin(t0) * 0.85, wP + 0.12}, {pc + jsCos(t1) * ar, ptop - 0.9 + jsSin(t1) * 0.85, wP + 0.12}, 0.1, TRIM, 0.1);
    }
    for (double s : {-1.0, 1.0}) box(o, pc + s * (ar - 0.25), ptop - 0.25, wP + 0.12, 0.4, 0.3, 0.06, BODY, Tclap());   // :389
    roof(o, uP0 - 0.15, uP1 + 0.15, wP - 0.25, wF, ptop + 0.6, 1.6, pw / 2 + 0.15, 0, ROOF);   // :391
    { GableOpts go; go.panel = false; go.brackets = 3; placed(o, (hgable)(pw / 2 + 0.15, 1.6, ptop + 0.6, go), 0, pc, wP - 0.3); }
    const double land = 1.45;   // :394
    {
      const double a = uP0 + land, b = uP1 - 0.4;
      if (b - a > 0.4) {
        box(o, (a + b) / 2, B + 0.95, wP + 0.15, (b - a) / 2, 0.06, 0.08, TRIM, FIXED_);
        box(o, (a + b) / 2, B + 0.5, wP + 0.17, (b - a) / 2, 0.38, 0.02, ACCENT, FIXED_);
        const double n = jsMax(1, jsRound((b - a) / 0.35));
        for (int k = 0; k <= n; k++) box(o, a + ((b - a) * k) / n, B + 0.5, wP + 0.14, 0.04, 0.4, 0.04, TRIM, FIXED_);
      }
    }
    pane(o, Face::mz, wF, pc, B, 1.9, 3.15, TRIM, 0.03);   // :405
    pane(o, Face::mz, wF, pc, B + 0.02, 1.6, 2.5, DOOR, 0.06);
    pane(o, Face::mz, wF, pc, B + 2.62, 1.6, 0.45, GLASS, 0.06);
    for (double s : {-1.0, 1.0}) box(o, pc + s * 1.3, B + 1.9, wF - 0.15, 0.1, 0.18, 0.1, IRON, FIXED_);

    // ---- the steps and the wall :411
    const double sd = 1.35, zo = wP - sd;
    const double landing0 = uP0 - 0.1;
    const double gS = ground(landing0 - 3, wP - 0.7, G);
    const double rise = B - gS;
    const double n = jsMax(4, jsRound(rise / 0.19));
    const double tread = jsMin(0.3, jsMax(0.24, (landing0 - (tu - TR) - 0.3) / n)), run = n * tread;
    const double foot = landing0 - run;
    box(o, uP0 + land / 2 - 0.05, (gS - 0.3 + B) / 2, wP - sd / 2, land / 2 + 0.05, (B - gS + 0.3) / 2, sd / 2, BASE, Tstucco());   // :426
    for (int k = 0; k < n; k++) {
      const double top = gS + (rise * (k + 1)) / n;
      const double x0 = foot + k * tread;
      box(o, (x0 + landing0) / 2, (gS - 0.3 + top) / 2, wP - sd / 2, (landing0 - x0) / 2, (top - gS + 0.3) / 2, sd / 2, BASE, Tstucco());
    }
    beam(o, {foot + 0.2, gS + 0.95, zo - 0.12}, {landing0, B + 0.95, zo - 0.12}, 0.12, TRIM, 0.08);   // :433
    MeshBuilder side;
    (hquad)(side, {{{foot, gS - 0.3, 0}, {landing0, gS - 0.3, 0}, {landing0, B + 0.9, 0}, {foot, gS + 0.9, 0}}}, BASE, Tstucco());
    placed(o, side, 0, 0, zo - 0.04);
    box(o, foot + 0.1, (gS - 0.3 + gS + 1.1) / 2, zo - 0.12, 0.24, 0.7, 0.24, BASE, Tstucco());
    box(o, foot + 0.1, gS + 1.15, zo - 0.12, 0.3, 0.06, 0.3, TRIM, FIXED_);
    box(o, uP0 + land / 2 - 0.05, B + 0.95, zo - 0.08, land / 2 + 0.1, 0.06, 0.08, TRIM, FIXED_);
    box(o, uP0 + land / 2 - 0.05, B + 0.5, zo - 0.06, land / 2 + 0.05, 0.4, 0.03, ACCENT, FIXED_);
    const double wz = zo;   // :442
    const double a0 = uW - 0.2, b0 = foot - 0.35;
    if (b0 - a0 > 0.5) {
      const double segs = jsMax(1, jsRound((b0 - a0) / 5));
      for (int k = 0; k < segs; k++) {
        const double x0 = a0 + ((b0 - a0) * k) / segs, x1 = a0 + ((b0 - a0) * (k + 1)) / segs;
        const double g = ground((x0 + x1) / 2, wz, G);
        box(o, (x0 + x1) / 2, g + 0.25, wz, (x1 - x0) / 2, 0.75, 0.2, WALL, Tstucco());
        box(o, (x0 + x1) / 2, g + 1.03, wz, (x1 - x0) / 2 + 0.02, 0.04, 0.24, TRIM, FIXED_);
        box(o, (x0 + x1) / 2, g + 1.75, wz, (x1 - x0) / 2, 0.03, 0.02, IRON, FIXED_);
        for (int j = 0; j <= 4; j++) box(o, x0 + ((x1 - x0) * j) / 4, g + 1.4, wz, 0.025, 0.35, 0.025, IRON, FIXED_);
      }
    }
  }

  // ---- into the model's frame :457
  if (mirror) (hmirrorX)(o);
  const double c = jsCos(-beta), s = jsSin(-beta);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < o.positions.size(); i += 3) {
    const double px = o.positions[i], pz = o.positions[i + 2], nx = o.normals[i], nz = o.normals[i + 2];
    out.positions.insert(out.positions.end(), {px * c + pz * s, o.positions[i + 1], -px * s + pz * c});
    out.normals.insert(out.normals.end(), {nx * c + nz * s, o.normals[i + 1], -nx * s + nz * c});
  }
  for (double v : o.uvs) out.uvs.push_back(v);
  for (double v : o.colors) out.colors.push_back(v);
  for (uint32_t i : o.indices) out.indices.push_back(base + i);
}

}  // namespace haas_ts
}  // namespace spc
}  // namespace geo
