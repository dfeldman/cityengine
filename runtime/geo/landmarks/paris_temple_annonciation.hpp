// landmarks/paris/protestant.ts — Temple de l'Annonciation (Passy, Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace temple_annonciation_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:  AN constants (OSM way/81792421, simplified, E/N)
const std::vector<EN> AN_RING = {{-21.99, 3.81}, {-0.36, -10.76}, {3.77, -14.86}, {17.06, -0.71}, {-11.82, 18.99}};
const EN AN_FA = {-21.99, 3.81}, AN_FB = {-11.82, 18.99};     // the street front, south to north (outward = NW)
const Rgb AN_MEUL = {0.58, 0.40, 0.24};
const Rgb AN_MEUL_SIDE = {0.60, 0.46, 0.31};
const Rgb AN_CREAM = {0.80, 0.74, 0.60};
const Rgb AN_SLATE = {0.30, 0.32, 0.36};
constexpr double AN_GW = 11.7;            // gable width (the nave)
constexpr double AN_NAVE_D = 26.0;        // nave depth behind the front
constexpr double AN_EAVE = 10.4;          // nave eaves (gable shoulders)
constexpr double AN_RIDGE = 13.4;         // ridge
constexpr double AN_WING_H = 7.6;         // lower wings
constexpr double AN_PIL_W = 0.9;          // corner pilaster width
constexpr double AN_BAND_Y1 = 3.9;        // the two cream bands across the front
constexpr double AN_BAND_Y2 = 6.6;
constexpr double AN_ROSE_Y = 9.0;
constexpr double AN_ROSE_R = 2.4;
constexpr double AN_PORCH_W = 6.0;
constexpr double AN_PORCH_D = 1.7;        // porch projection
constexpr int AN_PORCH_STEPS = 5;
constexpr double AN_STEP = 0.18;
constexpr double AN_ARCH_R = 2.3;         // porch arch radius
constexpr double AN_ARCH_SPRING = 3.2;
constexpr double AN_HOOD_Y = 5.9;         // hood eaves
constexpr double AN_HOOD_RISE = 1.7;
constexpr double AN_COL_R = 0.36;
constexpr double AN_COL_DX = 2.35;
constexpr double AN_COL_H = 3.4;
constexpr double AN_DOOR_W = 2.0;
constexpr double AN_DOOR_H = 2.6;
constexpr double AN_BELL_W = 1.6;         // belfry
constexpr double AN_BELL_H = 3.2;
constexpr double AN_BELL_CAP = 1.5;
constexpr int AN_TEETH = 7;               // cream steps along each rake
constexpr double AN_WIN_PITCH = 4.3;
constexpr double AN_WIN_W = 1.5;
constexpr double AN_WIN_Y = 2.6;
constexpr double AN_WIN_H = 4.8;

}  // namespace temple_annonciation_ts

// protestant.ts:865 templeAnnonciation
inline void templeAnnonciation(MeshBuilder& out, const Fit& fit) {
  using namespace temple_annonciation_ts;
  const enframe::Frame F = enframe::registerRing(AN_RING, fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb cream = AN_CREAM;
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };
  const double L = jsHypot({AN_FB[0] - AN_FA[0], AN_FB[1] - AN_FA[1]});
  const EN fu = {(AN_FB[0] - AN_FA[0]) / L, (AN_FB[1] - AN_FA[1]) / L}, fn = {-fu[1], fu[0]};
  auto EN_ = [&](double u, double v) -> EN { return {AN_FA[0] + fu[0] * u + fn[0] * v, AN_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double mid = AN_GW / 2;
  double area2 = 0;
  for (size_t i = 0; i < AN_RING.size(); i++) { const EN& p = AN_RING[i]; const EN& q = AN_RING[(i + 1) % AN_RING.size()]; area2 += p[0] * q[1] - q[0] * p[1]; }
  const double sa = area2 > 0 ? 1 : -1;
  auto uOf = [&](double e, double n) -> double { return (e - AN_FA[0]) * fu[0] + (n - AN_FA[1]) * fu[1]; };

  // protestant.ts:878 the plot: low wings under a flat slate top, and the nave with its gabled roof
  pr(AN_RING, 0, AN_WING_H, AN_MEUL_SIDE, AN_SLATE, 0.9, 0.12);
  auto ridgeAt = [&](double e, double n) -> double { return AN_EAVE + (AN_RIDGE - AN_EAVE) * jsMax(0, 1 - std::fabs(uOf(e, n) - mid) / mid); };
  pr(rect(0, AN_GW, -AN_NAVE_D, 0), 0, ridgeAt, AN_MEUL, AN_SLATE, 0.5, 0.18);

  // protestant.ts:883 front: cream plinth, corner pilasters, two bands, stepped rake
  T.poly({P(0, 0.12, 0), P(AN_GW, 0.12, 0), P(AN_GW, 0.12, 0.9), P(0, 0.12, 0.9)}, tone(cream, 0.95), hint);
  for (const double u0 : {0.0, AN_GW - AN_PIL_W}) pr(rect(u0, u0 + AN_PIL_W, 0, 0.18), 0, AN_EAVE - 0.4, tone(cream, 1.03), tone(cream, 0.9));
  for (const double y : {AN_BAND_Y1, AN_BAND_Y2}) T.poly({P(AN_PIL_W, 0.1, y), P(AN_GW - AN_PIL_W, 0.1, y), P(AN_GW - AN_PIL_W, 0.1, y + 0.32), P(AN_PIL_W, 0.1, y + 0.32)}, tone(cream, 1.04), hint);
  for (int s : {0, 1}) {                                                     // the rake band, and the steps against the meulière
    const double uA = s ? AN_GW : 0, uB = mid;
    T.poly({P(uA, 0.16, AN_EAVE - 0.5), P(uB, 0.16, AN_RIDGE - 0.5), P(uB, 0.16, AN_RIDGE + 0.1), P(uA, 0.16, AN_EAVE + 0.1)}, tone(cream, 1.06), hint);
    for (int k = 1; k <= AN_TEETH; k++) {
      const double t = double(k) / (AN_TEETH + 1), u = uA + (uB - uA) * t, y = AN_EAVE + (AN_RIDGE - AN_EAVE) * t - 0.5, w = (mid / (AN_TEETH + 1)) * 0.5 * (s ? -1 : 1);
      T.poly({P(u, 0.13, y - 0.55), P(u + w, 0.13, y - 0.55), P(u + w, 0.13, y), P(u, 0.13, y)}, tone(cream, 0.98), hint);
    }
  }
  T.poly({P(mid - 0.45, 0.1, AN_RIDGE - 1.7), P(mid + 0.45, 0.1, AN_RIDGE - 1.7), P(mid + 0.45, 0.1, AN_RIDGE - 1.2), P(mid - 0.45, 0.1, AN_RIDGE - 1.2)}, tone(cream, 0.9), hint);  // date plaque

  // protestant.ts:905 rose window: cream ring, dark glass, eight spokes, hub
  auto disc = [&](double r, double v, const Rgb& col, int n = 28) {
    std::vector<V3> pts;
    for (int i = 0; i < n; i++) { const double a = (double(i) / n) * protestant_ts::PI * 2; pts.push_back(P(mid + jsCos(a) * r, v, AN_ROSE_Y + jsSin(a) * r)); }
    T.poly(pts, col, hint);
  };
  disc(AN_ROSE_R + 0.45, 0.14, tone(cream, 1.08));
  disc(AN_ROSE_R, 0.18, Rgb{0.14, 0.17, 0.24});
  for (int i = 0; i < 8; i++) {
    const double a = (double(i) / 8) * protestant_ts::PI * 2, c = jsCos(a), s = jsSin(a), w = 0.11;
    auto q = [&](double r, double o) -> V3 { return P(mid + c * r - s * o, 0.22, AN_ROSE_Y + s * r + c * o); };
    T.poly({q(0.4, -w), q(AN_ROSE_R, -w), q(AN_ROSE_R, w), q(0.4, w)}, tone(cream, 1.05), hint);
  }
  disc(AN_ROSE_R * 0.62, 0.2, Rgb{0.14, 0.17, 0.24});
  disc(0.5, 0.25, tone(cream, 1.08));
  for (int i = 0; i < 8; i++) {                                              // inner ring of lobes
    const double a = (double(i) / 8) * protestant_ts::PI * 2 + protestant_ts::PI / 8;
    const double c = jsCos(a) * AN_ROSE_R * 0.66, s = jsSin(a) * AN_ROSE_R * 0.66;
    std::vector<V3> pts;
    for (int j = 0; j < 8; j++) { const double b = (double(j) / 8) * protestant_ts::PI * 2; pts.push_back(P(mid + c + jsCos(b) * 0.28, 0.26, AN_ROSE_Y + s + jsSin(b) * 0.28)); }
    T.poly(pts, Rgb{0.22, 0.28, 0.4}, hint);
  }

  // protestant.ts:926 porch: round arch (open vault), cream frame, hood gable, two free columns, steps, door with a gilded fanlight
  const double pm = mid, py0 = AN_ARCH_SPRING;
  auto rim = [&](double r0, double r1, double v, const Rgb& col) {
    const int n = 14;
    for (int i = 0; i < n; i++) {
      const double a0 = (double(i) / n) * protestant_ts::PI, a1 = (double(i + 1) / n) * protestant_ts::PI;
      T.poly({P(pm + jsCos(a0) * r0, v, py0 + jsSin(a0) * r0), P(pm + jsCos(a0) * r1, v, py0 + jsSin(a0) * r1), P(pm + jsCos(a1) * r1, v, py0 + jsSin(a1) * r1), P(pm + jsCos(a1) * r0, v, py0 + jsSin(a1) * r0)}, col, hint);
    }
  };
  const double sh = AN_PORCH_STEPS * AN_STEP;
  pr(rect(pm - AN_PORCH_W / 2, pm - AN_ARCH_R, 0, AN_PORCH_D), 0, py0, tone(cream, 1.0), tone(cream, 0.9));     // flanking piers
  pr(rect(pm + AN_ARCH_R, pm + AN_PORCH_W / 2, 0, AN_PORCH_D), 0, py0, tone(cream, 1.0), tone(cream, 0.9));
  T.poly({P(pm - AN_ARCH_R, 0.05, sh), P(pm + AN_ARCH_R, 0.05, sh), P(pm + AN_ARCH_R, 0.05, py0), P(pm - AN_ARCH_R, 0.05, py0)}, tone(cream, 0.7), hint);   // recess back wall
  std::vector<V3> back;
  for (int i = 0; i <= 14; i++) { const double a = (double(i) / 14) * protestant_ts::PI; back.push_back(P(pm + jsCos(a) * AN_ARCH_R, 0.05, py0 + jsSin(a) * AN_ARCH_R)); }
  T.poly(back, tone(cream, 0.7), hint);
  for (int i = 0; i < 14; i++) {                                              // the barrel vault soffit
    const double a0 = (double(i) / 14) * protestant_ts::PI, a1 = (double(i + 1) / 14) * protestant_ts::PI, am = (a0 + a1) / 2;
    auto q = [&](double a, double v) -> V3 { return P(pm + jsCos(a) * AN_ARCH_R, v, py0 + jsSin(a) * AN_ARCH_R); };
    const V3 inward = P(pm, 0, py0), here = q(am, 0);
    T.poly({q(a0, 0.05), q(a0, AN_PORCH_D), q(a1, AN_PORCH_D), q(a1, 0.05)}, tone(cream, 0.78 + 0.1 * jsSin(am)), {inward[0] - here[0], inward[1] - here[1], inward[2] - here[2]});
  }
  rim(AN_ARCH_R, AN_ARCH_R + 0.55, AN_PORCH_D + 0.02, tone(cream, 1.1));
  for (int s : {-1, 1}) T.poly({P(pm + s * AN_ARCH_R, AN_PORCH_D + 0.02, 0.9), P(pm + s * (AN_ARCH_R + 0.55), AN_PORCH_D + 0.02, 0.9), P(pm + s * (AN_ARCH_R + 0.55), AN_PORCH_D + 0.02, py0), P(pm + s * AN_ARCH_R, AN_PORCH_D + 0.02, py0)}, tone(cream, 1.1), hint);
  auto hoodAt = [&](double e, double n) -> double { return AN_HOOD_Y + AN_HOOD_RISE * jsMax(0, 1 - std::fabs(uOf(e, n) - pm) / (AN_PORCH_W / 2 + 0.2)); };
  pr(rect(pm - AN_PORCH_W / 2 - 0.2, pm + AN_PORCH_W / 2 + 0.2, 0, AN_PORCH_D + 0.25), AN_HOOD_Y - 0.4, hoodAt, tone(cream, 1.08), tone(cream, 0.72));
  for (int s : {-1, 1}) {
    const EN c = EN_(pm + s * AN_COL_DX, AN_PORCH_D - 0.15);
    pr(protestant_ts::rectPoly(c, AN_COL_R * 1.35, 8), 0, AN_STEP * AN_PORCH_STEPS * 0 + 0.35, tone(cream, 1.04), std::nullopt);
    pr(protestant_ts::rectPoly(c, AN_COL_R, 10), 0.35, AN_COL_H, tone(cream, 1.02), tone(cream, 0.9));
    pr(protestant_ts::rectPoly(c, AN_COL_R * 1.5, 8), AN_COL_H, AN_COL_H + 0.42, tone(cream, 1.1), tone(cream, 0.95));
  }
  for (int k = 0; k < AN_PORCH_STEPS; k++) {                                  // steps down to the street
    const double d = AN_PORCH_D + 0.9 - (double(k) * 1.0) / AN_PORCH_STEPS * 0.6;
    pr(rect(pm - 2.2 - k * 0.04, pm + 2.2 + k * 0.04, 0, d + (AN_PORCH_STEPS - k) * 0.24), 0, AN_STEP * (AN_PORCH_STEPS - k), tone(cream, 0.95), tone(cream, 1.0));
  }
  const double dy0 = sh, dh = AN_DOOR_H, dw = AN_DOOR_W / 2;
  T.poly({P(pm - dw, 0.1, dy0), P(pm + dw, 0.1, dy0), P(pm + dw, 0.1, dy0 + dh), P(pm - dw, 0.1, dy0 + dh)}, Rgb{0.1, 0.11, 0.1}, hint);
  std::vector<V3> fan = {P(pm - dw, 0.1, dy0 + dh + 0.1), P(pm + dw, 0.1, dy0 + dh + 0.1)};
  for (int i = 0; i <= 10; i++) { const double a = (double(i) / 10) * protestant_ts::PI; fan.push_back(P(pm + jsCos(a) * dw, 0.1, dy0 + dh + 0.1 + jsSin(a) * dw * 0.95)); }
  T.poly(fan, Rgb{0.72, 0.52, 0.18}, hint);

  // protestant.ts:968 belfry on the ridge: a cream box with a round-arched louvred opening, a pyramid cap and a cross
  const double b0 = AN_RIDGE - 0.4, b1 = b0 + AN_BELL_H, bw = AN_BELL_W / 2;
  pr(rect(mid - bw, mid + bw, -0.2, -0.2 - AN_BELL_W), b0, b1, tone(cream, 1.04), tone(cream, 0.9));
  const double bc = mid, by = b0 + 1.2;
  const std::vector<std::pair<double, V3>> louvres = {{-0.18, hint}, {-0.22 - AN_BELL_W, V3{-fn[0], -fn[1], 0}}};
  for (const auto& vh : louvres) {
    const double v = vh.first;
    std::vector<V3> pts = {P(bc - 0.4, v, by), P(bc + 0.4, v, by)};
    for (int i = 0; i <= 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(P(bc + jsCos(a) * 0.4, v, by + 1.0 + jsSin(a) * 0.4)); }
    T.poly(pts, Rgb{0.12, 0.1, 0.09}, vh.second);
  }
  auto capAt = [&](double e, double n) -> double {
    const EN o = EN_(0, 0);
    const double d = jsMax(std::fabs(uOf(e, n) - mid), std::fabs((e - o[0]) * fn[0] + (n - o[1]) * fn[1] + 0.2 + bw)) / (bw + 0.25);
    return b1 + AN_BELL_CAP * jsMax(0, 1 - d);
  };
  pr(rect(mid - bw - 0.25, mid + bw + 0.25, -0.2 + 0.25, -0.2 - AN_BELL_W - 0.25), b1 - 0.1, capAt, tone(cream, 1.08), tone(cream, 0.72));
  const V3 cx = P(mid, -0.2 - bw, b1 + AN_BELL_CAP);
  T.poly({{cx[0] - fu[0] * 0.05, cx[1] - fu[1] * 0.05, cx[2]}, {cx[0] + fu[0] * 0.05, cx[1] + fu[1] * 0.05, cx[2]}, {cx[0] + fu[0] * 0.05, cx[1] + fu[1] * 0.05, cx[2] + 0.8}, {cx[0] - fu[0] * 0.05, cx[1] - fu[1] * 0.05, cx[2] + 0.8}}, Rgb{0.5, 0.45, 0.35}, hint);
  T.poly({{cx[0] - fu[0] * 0.28, cx[1] - fu[1] * 0.28, cx[2] + 0.5}, {cx[0] + fu[0] * 0.28, cx[1] + fu[1] * 0.28, cx[2] + 0.5}, {cx[0] + fu[0] * 0.28, cx[1] + fu[1] * 0.28, cx[2] + 0.6}, {cx[0] - fu[0] * 0.28, cx[1] - fu[1] * 0.28, cx[2] + 0.6}}, Rgb{0.5, 0.45, 0.35}, hint);

  // protestant.ts:990 round-arched windows along the long walls
  auto rw = [&](const EN& c, const EN& u, const EN& nrm, double y0, double w, double h, const Rgb& col, double off) {
    const double r = w / 2;
    auto q = [&](double t, double y) -> V3 { return {c[0] + u[0] * t + nrm[0] * off, c[1] + u[1] * t + nrm[1] * off, y}; };
    std::vector<V3> pts = {q(-r, y0), q(r, y0)};
    for (int i = 0; i <= 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(q(jsCos(a) * r, y0 + h - r + jsSin(a) * r)); }
    T.poly(pts, col, {nrm[0], nrm[1], 0});
  };
  for (size_t i = 0; i < AN_RING.size(); i++) {
    const EN a = AN_RING[i], b = AN_RING[(i + 1) % AN_RING.size()];
    const double Le = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (Le < 8) continue;
    const EN u = {(b[0] - a[0]) / Le, (b[1] - a[1]) / Le}, nrm = {u[1] * sa, -u[0] * sa};
    if (nrm[0] * fn[0] + nrm[1] * fn[1] > 0.8) continue;                       // the front itself
    const double nb = jsMax(1, std::floor((Le - 2) / AN_WIN_PITCH));
    for (int k = 0; k < (int)nb; k++) {
      const double t = (Le - (nb - 1) * AN_WIN_PITCH) / 2 + k * AN_WIN_PITCH;
      const EN c = {a[0] + u[0] * t, a[1] + u[1] * t};
      rw(c, u, nrm, AN_WIN_Y - 0.15, AN_WIN_W + 0.5, AN_WIN_H + 0.3, tone(cream, 1.06), 0.04);
      rw(c, u, nrm, AN_WIN_Y, AN_WIN_W, AN_WIN_H, Rgb{0.16, 0.2, 0.28}, 0.08);
    }
  }
}

}  // namespace geo
