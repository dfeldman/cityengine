// birds.hpp — assetkit/birdkit (spec.ts, math.ts, geometry.ts, pose.ts, behaviour.ts, draw.ts's bookkeeping) and src/render/birds.ts (the scenery ground birds), engine-free.
// The species table is generated (birds_presets.hpp, port/tools/gen-bird-presets.ts). The TS's Float32Array matrices and vertex streams are float arrays here, with every
// element rounded on store as the TS does; the maths itself runs in doubles through js_trig (V8's sin/cos). Names and structure follow the TS.
// Golden: golden/birds.ts (birdkit's geometry, poses, behaviour, and render/birds.ts's own site decisions over a synthetic city), test tests/birds_test.cpp.
#pragma once
#include "tune.hpp"
#include <cstdlib>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "projection.hpp"

namespace geo {
namespace birds {

// ============================================================ spec.ts
struct Plumage {   // '#rrggbb'; an empty string is the TS's absent field
  std::string head, cheek, eyeStripe, nape, neck, collar, bib, back, breast, belly, wing, wingBar, trailing, streak, primaries, mirrors, tail, tailTip, beak, beakSpot, legs, eye;
};
struct Shape {
  double bodyLen = 0, bodyW = 0, bodyH = 0, stance = 0, headR = 0, headFwd = 0, headUp = 0;
  double neckW = 0.92;      // spec.ts: `s.neckW ?? 0.92`
  double beakLen = 0, beakW = 0, beakHook = 0, tailLen = 0, tailW = 0, wingSpan = 0, wingChord = 0, handShare = 0, legLen = 0;
  double fingers = 0;       // `?? 0`
  double wingReach = 0.75;  // `?? FOLD_TIP`
  double tailRound = 0.5;   // `?? 0.5`
};
struct Habits {
  bool hop = false;         // gait 'hop' (else 'walk')
  double walkSpeed = 0, stride = 0, bob = 0, hopH = 0, groundShare = 0;
  int perch = 2;            // 0 'tree', 1 'roof', 2 'any'
  double flush = 0, flockLo = 1, flockHi = 1, spread = 0;
  double peckRate = 0.9;    // behaviour.ts PECK_RATE
  double pauseLo = 0.6, pauseHi = 3.5;   // PAUSE
  double flapHz = 0, perchLo = 0, perchHi = 0;
};
struct BirdSpec {
  std::string key, name; double length = 0; Shape shape; Plumage colours; Habits habits;
  double mottle = 0.05; bool hasMottle = false;   // geometry.ts MOTTLE
  double tint = 0;
};
enum class Perch { Tree = 0, Roof = 1, Any = 2 };

// ============================================================ math.ts (4x4 matrices in Babylon's layout: row vectors, translation in [12..14], Float32Array)
using M4 = std::array<float, 16>;
inline M4 ident() { M4 m{}; m[0] = m[5] = m[10] = m[15] = 1; return m; }
inline M4 translate(double x, double y, double z) { M4 m = ident(); m[12] = (float)x; m[13] = (float)y; m[14] = (float)z; return m; }
inline M4 scaleM(double x, double y, double z) { M4 m = ident(); m[0] = (float)x; m[5] = (float)y; m[10] = (float)z; return m; }
inline M4 rotX(double a) { M4 m = ident(); const double c = jsCos(a), s = jsSin(a); m[5] = (float)c; m[6] = (float)s; m[9] = (float)-s; m[10] = (float)c; return m; }
inline M4 rotY(double a) { M4 m = ident(); const double c = jsCos(a), s = jsSin(a); m[0] = (float)c; m[2] = (float)-s; m[8] = (float)s; m[10] = (float)c; return m; }
inline M4 rotZ(double a) { M4 m = ident(); const double c = jsCos(a), s = jsSin(a); m[0] = (float)c; m[1] = (float)s; m[4] = (float)-s; m[5] = (float)c; return m; }
/** a then b (row vectors: v·a·b) */
inline M4 mul(const M4& a, const M4& b) {
  M4 r;
  for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
    r[(size_t)(i * 4 + j)] = (float)((double)a[(size_t)(i * 4)] * b[(size_t)j] + (double)a[(size_t)(i * 4 + 1)] * b[(size_t)(4 + j)] + (double)a[(size_t)(i * 4 + 2)] * b[(size_t)(8 + j)] + (double)a[(size_t)(i * 4 + 3)] * b[(size_t)(12 + j)]);
  return r;
}
/** chain left to right: the first is applied first */
inline M4 chain(std::initializer_list<M4> ms) { auto it = ms.begin(); M4 r = *it++; for (; it != ms.end(); ++it) r = mul(r, *it); return r; }
inline std::array<double, 3> apply(const M4& m, double x, double y, double z) {
  return {x * m[0] + y * m[4] + z * m[8] + m[12], x * m[1] + y * m[5] + z * m[9] + m[13], x * m[2] + y * m[6] + z * m[10] + m[14]};
}
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double clamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
inline double smooth(double t) { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); }
/** mulberry32 */
struct Rng {
  uint32_t a = 0;
  explicit Rng(double seed = 0) : a((uint32_t)toUint32(seed)) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(t ^ (t >> 15)), (double)(t | 1));
    t ^= t + (uint32_t)imul((double)(t ^ (t >> 7)), (double)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};
using RGB = std::array<double, 3>;
inline RGB hexRgb(const std::string& h) {
  const long n = std::strtol(h.c_str() + 1, nullptr, 16);
  return {(double)((n >> 16) & 255) / 255, (double)((n >> 8) & 255) / 255, (double)(n & 255) / 255};
}
/** shortest signed angle from a to b */
inline double angleTo(double a, double b) {
  double d = std::fmod(b - a, M_PI * 2);
  if (d > M_PI) d -= M_PI * 2;
  if (d < -M_PI) d += M_PI * 2;
  return d;
}

// ============================================================ geometry.ts
enum Part { P_BODY, P_NECK, P_HEAD, P_TAIL, P_WING_IN_L, P_WING_OUT_L, P_WING_IN_R, P_WING_OUT_R, P_LEG_L, P_LEG_R, P_COUNT };
inline const char* partName(int p) { static const char* n[] = {"body", "neck", "head", "tail", "wingInL", "wingOutL", "wingInR", "wingOutR", "legL", "legR"}; return n[p]; }
struct PartGeometry { std::vector<float> positions, normals, colors; std::vector<uint32_t> indices; };
using BirdGeometry = std::array<PartGeometry, P_COUNT>;

TUNE(int, BODY_SEG, 14); TUNE(int, BODY_RINGS, 11); TUNE(int, HEAD_SEG, 12); TUNE(int, HEAD_RINGS, 9); TUNE(int, NECK_SEG, 10); TUNE(int, NECK_RINGS, 6); TUNE(int, EYE_SEG, 5); TUNE(int, EYE_RINGS, 3); TUNE(int, BEAK_SIDES, 5);
TUNE(double, BODY_TAPER, 0.3); TUNE(double, HEAD_LONG, 1.12);
constexpr double EYE_AT[3] = {0.7, 0.3, 0.55};
TUNE(double, EYE_R, 0.2);
constexpr double BARS[2][2] = {{0.46, 0.55}, {0.68, 0.78}};
constexpr double HAND[4][3] = {{0, 0, 1}, {0.55, 0.06, 0.9}, {0.85, 0.16, 0.7}, {1, 0.34, 0.48}};
TUNE(double, PRIMARIES_FROM, 0.5);
TUNE(double, FOLD_ARM, 0.6); TUNE(double, FOLD_TIP, 0.75); TUNE(double, WRIST_CHORD, 0.88); TUNE(double, TAIL_ROOT, 0.7); TUNE(double, TAIL_BAND, 0.78);
TUNE(double, LEG_R, 0.012); TUNE(double, LEG_MIN, 0.0022); TUNE(double, TOE, 0.09);
TUNE(double, MOTTLE, 0.05);
constexpr int WING_GRID[2] = {5, 12}, HAND_STATIONS = 15, HAND_CHORD = 4, TAIL_GRID[2] = {6, 6};
TUNE(double, NOTCH, 0.06); TUNE(double, FINGER, 0.22); TUNE(double, NOTCHED_FROM, 0.35);

struct Dims {
  double L = 0, bodyY = 0, bodyRx = 0, bodyRy = 0, bodyRz = 0, headR = 0;
  std::array<double, 3> headAt{}, neckAt{};
  double neckR = 0;
  std::array<double, 3> shoulder{}, rump{}, hip{};
  double arm = 0, hand = 0, chord = 0, leg = 0, beak = 0, foldHand = 1;
};
inline Dims dims(const BirdSpec& spec) {
  const double L = spec.length; const Shape& s = spec.shape;
  const double bodyRx = s.bodyW * L, bodyRy = s.bodyH * L, bodyRz = (s.bodyLen / 2) * L;
  const double leg = s.legLen * L + bodyRy * 0.55;
  const double half = s.wingSpan * L;
  Dims d;
  d.L = L; d.bodyY = s.legLen * L + bodyRy * 0.92; d.bodyRx = bodyRx; d.bodyRy = bodyRy; d.bodyRz = bodyRz;
  d.headR = s.headR * L;
  d.headAt = {0, s.headUp * L, s.headFwd * L};
  d.neckAt = {0, bodyRy * 0.35, bodyRz * 0.45};
  d.neckR = s.headR * L * s.neckW;
  d.shoulder = {bodyRx * 0.85, bodyRy * 0.55, bodyRz * 0.32};
  d.rump = {0, -bodyRy * 0.05, -bodyRz * (1 - BODY_TAPER * 0.5) * 0.92};
  d.hip = {bodyRx * 0.42, -bodyRy * 0.4, bodyRz * 0.02};
  d.arm = half * (1 - s.handShare); d.hand = half * s.handShare; d.chord = s.wingChord * L; d.leg = leg; d.foldHand = 1; d.beak = s.beakLen * L;
  const double tailEnd = d.rump[2] - s.tailLen * L * s.wingReach;
  d.foldHand = std::max(0.2, std::min(1.0, (d.shoulder[2] - tailEnd - d.arm * FOLD_ARM) / d.hand));
  return d;
}

namespace gm {
struct Builder {
  std::vector<double> p, n, c; std::vector<uint32_t> i;
  uint32_t vert(double x, double y, double z, double nx, double ny, double nz, const RGB& col) {
    p.insert(p.end(), {x, y, z}); n.insert(n.end(), {nx, ny, nz}); c.insert(c.end(), {col[0], col[1], col[2], 1});
    return (uint32_t)(p.size() / 3 - 1);
  }
  void tri(uint32_t a, uint32_t b, uint32_t c2) { i.insert(i.end(), {a, b, c2}); }
  void quad(uint32_t a, uint32_t b, uint32_t c2, uint32_t d) { tri(a, b, c2); tri(a, c2, d); }
  void ellipsoid(double cx, double cy, double cz, double rx, double ry, double rz, int seg, int rings, const std::function<RGB(double, double, double)>& col,
                 const std::function<double(double, double, double)>& shape = nullptr) {
    const uint32_t base = (uint32_t)(p.size() / 3);
    for (int r = 0; r <= rings; r++) {
      const double th = ((double)r / rings) * M_PI;
      for (int k = 0; k <= seg; k++) {
        const double ph = ((double)k / seg) * M_PI * 2;
        const double ux = jsSin(th) * jsCos(ph), uy = jsSin(th) * jsSin(ph), uz = jsCos(th);
        const double f = shape ? shape(ux, uy, uz) : 1;
        const double nx = ux / rx, ny = uy / ry, nz = uz / rz, nl = jsOr1(jsHypot({nx, ny, nz}));
        vert(cx + ux * rx * f, cy + uy * ry * f, cz + uz * rz * f, nx / nl, ny / nl, nz / nl, col(ux, uy, uz));
      }
    }
    for (int r = 0; r < rings; r++) for (int k = 0; k < seg; k++) {
      const uint32_t a = base + (uint32_t)(r * (seg + 1) + k), b = a + (uint32_t)seg + 1;
      quad(a, b, b + 1, a + 1);
    }
  }
  void grid(int nu, int nv, const std::function<std::array<double, 3>(double, double, int)>& pos, const std::function<RGB(double, double)>& col) {
    const uint32_t base = (uint32_t)(p.size() / 3);
    for (int a = 0; a <= nu; a++) for (int j = 0; j <= nv; j++) {
      const double u = (double)a / nu, v = (double)j / nv; const auto q = pos(u, v, a);
      vert(q[0], q[1], q[2], 0, 1, 0, col(u, v));
    }
    for (int a = 0; a < nu; a++) for (int j = 0; j < nv; j++) {
      const uint32_t b = base + (uint32_t)(a * (nv + 1) + j);
      quad(b, b + (uint32_t)nv + 1, b + (uint32_t)nv + 2, b + 1);
    }
  }
  void rod(const std::array<double, 3>& a, const std::array<double, 3>& b, double r, const RGB& col) {
    const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}; const double l = jsOr1(jsHypot({d[0], d[1], d[2]}));
    const std::array<double, 3> t = {d[0] / l, d[1] / l, d[2] / l};
    const std::array<double, 3> up = std::fabs(t[1]) > 0.9 ? std::array<double, 3>{1, 0, 0} : std::array<double, 3>{0, 1, 0};
    auto cross = [](const std::array<double, 3>& x, const std::array<double, 3>& y) { return std::array<double, 3>{x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]}; };
    auto norm = [](const std::array<double, 3>& x) { const double ll = jsOr1(jsHypot({x[0], x[1], x[2]})); return std::array<double, 3>{x[0] / ll, x[1] / ll, x[2] / ll}; };
    const auto u = norm(cross(t, up)); const auto v = cross(u, t);
    const double corners[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    const uint32_t base = (uint32_t)(p.size() / 3);
    for (const auto* e : {&a, &b}) for (const auto& cv : corners) {
      const double nx = u[0] * cv[0] + v[0] * cv[1], ny = u[1] * cv[0] + v[1] * cv[1], nz = u[2] * cv[0] + v[2] * cv[1];
      vert((*e)[0] + nx * r, (*e)[1] + ny * r, (*e)[2] + nz * r, nx * 0.7, ny * 0.7, nz * 0.7, col);
    }
    for (uint32_t k = 0; k < 4; k++) quad(base + k, base + ((k + 1) % 4), base + 4 + ((k + 1) % 4), base + 4 + k);
  }
  PartGeometry done() const {
    PartGeometry g;
    g.positions.assign(p.begin(), p.end()); g.normals.assign(n.begin(), n.end()); g.colors.assign(c.begin(), c.end()); g.indices = i;
    return g;
  }
};
inline double ss(double e0, double e1, double x) { const double t = std::max(0.0, std::min(1.0, (x - e0) / (e1 - e0))); return t * t * (3 - 2 * t); }
inline RGB mixc(const RGB& a, const RGB& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
inline double hash3(double x, double y, double z) { const double h = jsSin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453; return (h - std::floor(h)) * 2 - 1; }
inline RGB shade(const RGB& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }
}  // namespace gm

// geometry.ts:117 buildBird
inline BirdGeometry buildBird(const BirdSpec& spec) {
  using namespace gm;
  const Plumage& C = spec.colours; const Dims D = dims(spec); const double L = D.L; const Shape& sh = spec.shape;
  const double mot = spec.hasMottle ? spec.mottle : MOTTLE;
  auto H = [&](const std::string& h, const std::string& fallback) { return hexRgb(h.empty() ? fallback : h); };
  const RGB head = hexRgb(C.head), neck = hexRgb(C.neck), back = hexRgb(C.back), breast = hexRgb(C.breast), belly = hexRgb(C.belly);
  const RGB cheek = H(C.cheek, C.head), nape = H(C.nape, C.head);
  const bool hasStripe = !C.eyeStripe.empty(), hasCollar = !C.collar.empty(), hasBib = !C.bib.empty(), hasStreak = !C.streak.empty();
  const RGB stripe = hasStripe ? hexRgb(C.eyeStripe) : RGB{0, 0, 0}, collar = hasCollar ? hexRgb(C.collar) : RGB{0, 0, 0}, bib = hasBib ? hexRgb(C.bib) : RGB{0, 0, 0}, streak = hasStreak ? hexRgb(C.streak) : RGB{0, 0, 0};
  const RGB wing = hexRgb(C.wing);
  const bool hasBar = !C.wingBar.empty(), hasTrailing = !C.trailing.empty(), hasMirrors = !C.mirrors.empty();
  const RGB bar = hasBar ? hexRgb(C.wingBar) : RGB{0, 0, 0}, trailing = hasTrailing ? hexRgb(C.trailing) : RGB{0, 0, 0};
  const RGB prim = hexRgb(C.primaries), mirrors = hasMirrors ? hexRgb(C.mirrors) : RGB{0, 0, 0};
  auto mottle = [&](const RGB& c, double x, double y, double z, double k = 1) { return shade(c, 1 + mot * k * hash3(x * 900 / L, y * 900 / L, z * 900 / L)); };
  auto streaky = [&](const RGB& c, double across, double along, double w) -> RGB {
    return hasStreak && w > 0 ? mixc(c, streak, w * ss(0.35, 0.8, jsSin(across * 9 + jsSin(along * 5) * 1.5)) * ss(-0.2, 0.6, jsSin(along * 7 + across * 3))) : c;
  };

  Builder body;
  body.ellipsoid(0, 0, 0, D.bodyRx, D.bodyRy, D.bodyRz, BODY_SEG, BODY_RINGS, [&](double x, double y, double z) {
    RGB c = belly;
    c = mixc(c, breast, ss(-0.15, 0.45, z) * (1 - ss(-0.1, 0.35, y)));
    c = mixc(c, back, ss(0.0, 0.4, y));
    c = mixc(c, neck, ss(0.5, 0.85, z) * ss(-0.35, 0.2, y));
    if (hasBib) c = mixc(c, bib, ss(0.62, 0.85, z) * ss(-0.45, -0.1, y) * (1 - ss(0.25, 0.5, std::fabs(x))));
    c = streaky(c, x, z, ss(0.1, 0.45, y));
    return mottle(c, x, y, z);
  }, [](double, double, double z) { return z < 0 ? 1 + BODY_TAPER * z : 1.0; });

  Builder neckB;
  neckB.ellipsoid(0, 0, 0.5, 1, 1, 0.62, NECK_SEG, NECK_RINGS, [&](double x, double y, double z) {
    const double t = 0.5 + z * 0.62;
    RGB c = mixc(breast, back, ss(-0.4, 0.4, y));
    c = mixc(c, neck, ss(0.0, 0.4, t));
    c = mixc(c, mixc(head, nape, ss(0.2, -0.4, -y)), ss(0.75, 1.05, t));
    if (hasCollar) c = mixc(c, collar, (1 - ss(0.07, 0.16, std::fabs(t - 0.55))) * ss(-0.1, 0.5, y));
    if (hasBib) c = mixc(c, bib, ss(0.2, 0.7, t) * ss(-0.2, -0.6, y) * ss(0.5, 0.9, 1 - std::fabs(x)));
    return mottle(c, x, y, z);
  });

  Builder headB;
  const double r = D.headR;
  headB.ellipsoid(0, 0, 0, r, r, r * HEAD_LONG, HEAD_SEG, HEAD_RINGS, [&](double x, double y, double z) {
    RGB c = head;
    c = mixc(c, cheek, ss(0.35, 0.75, std::fabs(x)) * (1 - ss(0.05, 0.4, y)));
    c = mixc(c, nape, ss(0.1, -0.55, z) * ss(-0.35, 0.15, y));
    if (hasStripe) c = mixc(c, stripe, (1 - ss(0.08, 0.2, std::fabs(y - 0.3 - z * 0.1))) * ss(0.45, -0.1, z) * ss(0.4, 0.7, std::fabs(x)));
    c = mixc(c, neck, ss(-0.45, -0.85, y) * ss(0.2, -0.5, z));
    if (hasBib) c = mixc(c, bib, ss(-0.25, -0.6, y) * ss(-0.1, 0.35, z));
    return mottle(c, x, y, z, 0.6);
  });
  const RGB eye = hexRgb(C.eye), pupil{0.04, 0.04, 0.04};
  const double el = jsHypot({EYE_AT[0], EYE_AT[1], EYE_AT[2]});
  for (double s : {1.0, -1.0}) {
    const double ex = (EYE_AT[0] / el) * r * 0.9 * s, ey = (EYE_AT[1] / el) * r * 0.9, ez = (EYE_AT[2] / el) * r * HEAD_LONG * 0.9;
    headB.ellipsoid(ex, ey, ez, r * EYE_R, r * EYE_R, r * EYE_R, EYE_SEG + 2, EYE_RINGS + 1, [&](double ux, double, double) { return ux * s > 0.75 ? pupil : eye; });
  }
  const RGB beak = hexRgb(C.beak), spot = C.beakSpot.empty() ? beak : hexRgb(C.beakSpot);
  const double bl = sh.beakLen * L, bw = sh.beakW * L, hook = sh.beakHook;
  const double z0 = r * HEAD_LONG * 0.8, y0 = -r * 0.12;
  const double rings[3][3] = {{z0, y0, bw}, {z0 + bl * 0.65, y0 - bl * hook * 0.12, bw * 0.55}, {z0 + bl, y0 - bl * hook * 0.45, 0}};
  std::vector<uint32_t> ringIdx[3];
  for (int ri = 0; ri < 3; ri++) {
    const double z = rings[ri][0], y = rings[ri][1], w = rings[ri][2];
    for (int k = 0; k < BEAK_SIDES; k++) {
      const double a = ((double)k / BEAK_SIDES) * M_PI * 2;
      const double cx = jsCos(a), cy = jsSin(a);
      ringIdx[ri].push_back(headB.vert(cx * w, y + cy * w * 1.15, z, cx, cy, 0.3, ri == 1 && cy < -0.2 ? spot : beak));
    }
  }
  for (int ri = 0; ri < 2; ri++) for (int k = 0; k < BEAK_SIDES; k++) {
    const uint32_t a = ringIdx[ri][(size_t)k], b = ringIdx[ri][(size_t)((k + 1) % BEAK_SIDES)], c = ringIdx[ri + 1][(size_t)((k + 1) % BEAK_SIDES)], d = ringIdx[ri + 1][(size_t)k];
    headB.quad(a, b, c, d);
  }

  Builder tailB;
  const double tl = sh.tailLen * L, tw0 = D.bodyRx * TAIL_ROOT, tw1 = sh.tailW * L, round = sh.tailRound;
  const RGB tailC = hexRgb(C.tail), tipC = H(C.tailTip, C.tail);
  auto tailEnd = [&](double a) { return tl * (1 - round * 0.25 * a * a); };
  tailB.grid(TAIL_GRID[0], TAIL_GRID[1], [&](double a, double f, int) {
    const double across = a * 2 - 1, w = tw0 + (tw1 - tw0) * f;
    return std::array<double, 3>{across * w, 0.02 * L * (1 - f), -tailEnd(across) * f};
  }, [&](double a, double f) { return mottle(mixc(tailC, tipC, ss(TAIL_BAND - 0.05, TAIL_BAND + 0.05, f)), a, f, 0, 0.6); });

  auto wingIn = [&](double side) {
    Builder b;
    b.grid(WING_GRID[0], WING_GRID[1], [&](double s, double c, int) { return std::array<double, 3>{side * D.arm * s, 0, -D.chord * (1 + (WRIST_CHORD - 1) * s) * c}; }, [&](double s, double c) {
      RGB col = mixc(wing, shade(wing, 0.92), ss(0.6, 1, s) * ss(0.3, 0, c));
      if (hasBar) for (const auto& bb : BARS) {
        const double mid = (bb[0] + bb[1]) / 2 + (s - 0.5) * 0.12 - 0.04 * jsSin(s * M_PI), half = (bb[1] - bb[0]) / 2;
        col = mixc(col, bar, 1 - ss(half * 0.6, half * 1.4, std::fabs(c - mid)));
      }
      if (hasTrailing) col = mixc(col, trailing, ss(0.8, 0.95, c));
      col = streaky(col, c * 2, s * 3, 0.8);
      return mottle(col, s, c, side);
    });
    return b.done();
  };
  const double fingers = sh.fingers;
  auto wingOut = [&](double side) {
    Builder b; const double c1 = D.chord * WRIST_CHORD;
    auto edge = [&](double f, int i) -> std::array<double, 2> {
      int k = 0;
      while (k + 2 < 4 && HAND[k + 1][0] < f) k++;
      const double fa = HAND[k][0], la = HAND[k][1], ta = HAND[k][2], fb = HAND[k + 1][0], lb = HAND[k + 1][1], tb = HAND[k + 1][2];
      const double t = (f - fa) / jsOr1(fb - fa);
      double trail = ta + (tb - ta) * t;
      const double lead = la + (lb - la) * t;
      if (f > NOTCHED_FROM && i % 2 == 1) trail -= (NOTCH + FINGER * fingers * ss(0.55, 0.9, f)) * (trail - lead);
      return {lead, trail};
    };
    b.grid(HAND_STATIONS, HAND_CHORD, [&](double f, double c, int i) {
      const auto e = edge(f, i);
      return std::array<double, 3>{side * D.hand * f, 0, -c1 * (e[0] + (e[1] - e[0]) * c)};
    }, [&](double f, double c) {
      RGB col = mixc(wing, prim, ss(PRIMARIES_FROM - 0.12, PRIMARIES_FROM + 0.12, f + (c - 0.5) * 0.25));
      if (hasTrailing) col = mixc(col, trailing, ss(0.8, 0.95, c) * (1 - ss(0.2, 0.5, f)));
      if (hasMirrors) col = mixc(col, mirrors, 1 - ss(0.05, 0.11, jsHypot({f - 0.9, (c - 0.45) * 0.5})));
      return mottle(col, f, c, side, 0.5);
    });
    return b.done();
  };
  const RGB legs = hexRgb(C.legs);
  auto leg = [&]() {
    Builder b; const double lr = std::max(LEG_MIN, LEG_R * L), foot = -D.leg, toe = TOE * L;
    b.rod({0, 0, 0}, {0, foot, 0}, lr, legs);
    for (double a : {-0.45, 0.0, 0.45}) b.rod({0, foot, 0}, {jsSin(a) * toe, foot, jsCos(a) * toe}, lr * 0.7, legs);
    b.rod({0, foot, 0}, {0, foot, -toe * 0.6}, lr * 0.7, legs);
    return b.done();
  };
  BirdGeometry g;
  g[P_BODY] = body.done(); g[P_NECK] = neckB.done(); g[P_HEAD] = headB.done(); g[P_TAIL] = tailB.done();
  g[P_WING_IN_L] = wingIn(-1); g[P_WING_OUT_L] = wingOut(-1); g[P_WING_IN_R] = wingIn(1); g[P_WING_OUT_R] = wingOut(1); g[P_LEG_L] = leg(); g[P_LEG_R] = leg();
  return g;
}

// ============================================================ pose.ts
struct Pose {
  double x = 0, y = 0, z = 0, heading = 0, pitch = 0, lift = 0, step = 0, stride = 0; bool hop = false;
  double bob = 0, peck = 0, look = 0, open = 0, flap = 0, tuck = 0, fan = 0, size = 1, puff = 0;
};
constexpr double PECK_FWD = 0.35, PECK_PITCH = 1.1, PECK_REACH = 0.85, PECK_BODY = 0.4;
constexpr double FOLD_YAW = M_PI / 2, FOLD_ROLL = -M_PI / 2 * 0.92, FOLD_CHORD = 0.55, FOLD_CROSS = 0.1, FOLD_TUCK = 0.12;
TUNE(double, SPREAD_SWEEP, 0.12); TUNE(double, HAND_FLAP, 0.6); TUNE(double, LEG_SWING, 0.5); TUNE(double, TUCK_SWING, 1.25); TUNE(double, TUCK_LEN, 0.55); TUNE(double, FAN_LIFT, 0.25); TUNE(double, FAN_WIDE, 0.7);

/** a matrix taking the unit tube (along +z, radius 1) from a to b, radius r */
inline M4 tubeM(double ax, double ay, double az, double bx, double by, double bz, double r) {
  double dx = bx - ax, dy = by - ay, dz = bz - az;
  double l = jsHypot({dx, dy, dz});
  if (l == 0 || std::isnan(l)) l = 1e-4;   // `|| 1e-4`
  dx /= l; dy /= l; dz /= l;
  double sx = dz, sy = 0, sz = -dx;
  const double sl = jsOr1(jsHypot({sx, sy, sz}));
  sx /= sl; sz /= sl;
  const double ux = dy * sz - dz * sy, uy = dz * sx - dx * sz, uz = dx * sy - dy * sx;
  M4 m = ident();
  const double v[16] = {sx * r, sy * r, sz * r, 0, ux * r, uy * r, uz * r, 0, dx * l, dy * l, dz * l, 0, ax, ay, az, 1};
  for (int i = 0; i < 16; i++) m[(size_t)i] = (float)v[i];
  return m;
}

/** the bird's parts' matrices for this pose, in Part order, each into `out[i]` at `at * 16` */
inline void writePose(const Dims& d, const Pose& p, double stance, float* const out[P_COUNT], size_t at) {
  const M4 root = chain({scaleM(p.size, p.size, p.size), rotY(p.heading), translate(p.x, p.y, p.z)});
  const double pitch = -stance * (1 - p.open * 0.7) + p.pitch + p.peck * PECK_BODY;
  const M4 bodyLocal = chain({rotX(pitch), translate(0, d.bodyY + p.lift, 0)});
  const M4 body = chain({bodyLocal, root});
  const double restY = d.bodyY + p.lift + d.headAt[1], restZ = d.headAt[2] + p.bob;
  const double hy = lerp(restY, d.headR * 1.1 + d.beak * jsSin(PECK_PITCH) * PECK_REACH, p.peck), hz = lerp(restZ, d.headAt[2] + d.bodyRz * PECK_FWD, p.peck);
  const M4 headLocal = chain({rotX(p.peck * PECK_PITCH), rotY(p.look), translate(0, hy, hz)});
  const M4 head = chain({headLocal, root});
  const auto nb = apply(bodyLocal, d.neckAt[0], d.neckAt[1], d.neckAt[2]);
  const double ex = 0, ey = hy - d.headR * 0.15, ez = hz - d.headR * 0.35;
  const M4 neck = chain({tubeM(nb[0], nb[1], nb[2], ex, ey, ez, d.neckR), root});
  const M4 tail = chain({scaleM(1 + p.fan * FAN_WIDE, 1, 1), rotX(-p.fan * FAN_LIFT), translate(d.rump[0], d.rump[1], d.rump[2]), body});
  const double yaw = lerp(FOLD_YAW, SPREAD_SWEEP, p.open), roll = lerp(FOLD_ROLL, 0, p.open), arm = lerp(FOLD_ARM, 1, p.open);
  const double hand = lerp(d.foldHand, 1, p.open), cw = lerp(FOLD_CHORD, 1, p.open);
  auto wing = [&](double side) {
    const double fl = p.flap * p.open;
    const M4 base = chain({rotX(roll), rotZ(side * fl), rotY(side * yaw), translate(side * d.shoulder[0], d.shoulder[1], d.shoulder[2]), body});
    const M4 inner = chain({scaleM(arm, 1, cw), base});
    const M4 outer = chain({scaleM(hand, 1, cw), rotZ(side * lerp(FOLD_CROSS, fl * HAND_FLAP, p.open)), translate(side * d.arm * arm, (1 - p.open) * FOLD_TUCK * d.bodyRx, 0), base});
    return std::array<M4, 2>{inner, outer};
  };
  const auto L = wing(-1), R = wing(1);
  auto leg = [&](double side) {
    const auto h = apply(bodyLocal, side * d.hip[0], d.hip[1], d.hip[2]);
    const double swing = p.hop ? -jsSin(p.step * M_PI * 2) * 0.35 * p.stride : side * jsSin(p.step * M_PI * 2) * LEG_SWING * p.stride;
    const double reach = std::max(0.3, std::min(1.6, h[1] / d.leg));
    const double len = lerp(reach, TUCK_LEN, p.tuck);
    return chain({scaleM(1, len, 1), rotX(lerp(swing, TUCK_SWING, p.tuck)), translate(h[0], h[1], h[2]), root});
  };
  const M4* mats[P_COUNT];
  const M4 legL = leg(-1), legR = leg(1);
  mats[P_BODY] = &body; mats[P_NECK] = &neck; mats[P_HEAD] = &head; mats[P_TAIL] = &tail; mats[P_WING_IN_L] = &L[0]; mats[P_WING_OUT_L] = &L[1];
  mats[P_WING_IN_R] = &R[0]; mats[P_WING_OUT_R] = &R[1]; mats[P_LEG_L] = &legL; mats[P_LEG_R] = &legR;
  for (int i = 0; i < P_COUNT; i++) std::copy(mats[i]->begin(), mats[i]->end(), out[i] + at * 16);
}

// ============================================================ behaviour.ts
struct Spot { double x = 0, y = 0, z = 0; };
struct BirdWorld {
  /** the height a bird could stand at, or nullopt where it will not */
  std::function<std::optional<double>(double, double)> ground;
  /** a branch or an eave within r of (x, z), or nullopt */
  std::function<std::optional<Spot>(double, double, double, int kind, const std::function<double()>& rnd)> perch;
};
struct Threat { double x, z, speed; };

TUNE(double, FLUSH_REF, 5); TUNE(double, FLUSH_MIN, 0.35); TUNE(double, FLUSH_MAX, 1.6); TUNE(double, FLUSH_TOUCH, 1.1); TUNE(double, ALARM_REACH, 2.5); TUNE(double, ALARM_LAG, 0.45);
TUNE(double, PERCH_ON_FLUSH, 0.25); TUNE(double, PERCH_ON_FLUSH_SHY, 0.7); TUNE(double, FLEE_LO, 4); TUNE(double, FLEE_HI, 11); TUNE(double, FLEE_SPREAD, 0.7); TUNE(double, PERCH_R, 22);
TUNE(double, FLUTTER_SPEED, 5.5); TUNE(double, FLUTTER_MIN_T, 0.7); TUNE(double, ARC, 0.35); TUNE(double, ARC_K, 0.15);
TUNE(double, TAKEOFF, 0.12); TUNE(double, BEAT_SHARE, 0.75); TUNE(double, LAND, 0.22); TUNE(double, FLAP_AMP, 0.95); TUNE(double, GLIDE_FLAP, 0.1); TUNE(double, SETTLE, 1.2); TUNE(double, PERCH_WARY, 2.5);
TUNE(double, WALK_MAX, 1.6); TUNE(double, PECK_RATE, 0.9); TUNE(double, PECK_T, 0.38); TUNE(double, TURN, 5); TUNE(double, TURN_AIR, 9); TUNE(double, LOOK_MAX, 0.9); TUNE(double, LOOK_RATE, 0.6); TUNE(double, BOB_HOLD, 0.7);
TUNE(double, PUFF_MOST, 1); TUNE(double, PUFF_IN, .7); TUNE(double, PUFF_OUT, 7);   // (port) puffed-up birds on their perch
enum class Mode { Ground, Flutter, Perch };

struct Bird {
  const BirdSpec* spec = nullptr; Pose pose; std::array<double, 3> tint{1, 1, 1}; Mode mode = Mode::Ground;
  double bout = 0; bool walking = false; double tx = 0, tz = 0, wait = 0, peckT = -1, lookTo = 0, settle = 0, alarm = -1;
  Spot from, to; double t = 0, dur = 1; bool landOnGround = true;
};

class Flock {
 public:
  std::vector<Bird> birds;
  const BirdSpec* spec; double x, z;
  /** `variants`: plumages and their weights, a bird each; empty = all `spec`. count < 0 = the habits' flock size */
  Flock(const BirdSpec* spec_, double x_, double z_, double seed, BirdWorld world, int count = -1, std::vector<std::pair<const BirdSpec*, double>> variants = {})
      : spec(spec_), x(x_), z(z_), rnd_(seed), world_(std::move(world)), variants_(std::move(variants)) {
    const double lo = spec->habits.flockLo, hi = spec->habits.flockHi;
    const int n = count >= 0 ? count : (int)jsRound(lo + rnd_() * (hi - lo));
    for (int i = 0; i < n; i++) birds.push_back(spawn());
  }

  void update(double dt, const std::vector<Threat>& threats) {
    const Habits& h = spec->habits;
    for (Bird& b : birds) {
      Pose& p = b.pose;
      { const double q = b.tint[0] * 977.0, f = q - std::floor(q), want = b.mode == Mode::Perch ? clamp(f * PUFF_MOST * 1.3 - .3, 0, 1) : 0; p.puff += (want - p.puff) * std::min(1.0, dt * (want > p.puff ? PUFF_IN : PUFF_OUT)); }   // (port) sitting up there, some puff themselves up; no draw of rnd_, the TS's order stays
      if (b.mode == Mode::Ground) {
        const Threat* worst = nullptr;
        for (const Threat& t : threats) {
          const double d = jsHypot({t.x - p.x, t.z - p.z}), reach = h.flush * clamp(t.speed / FLUSH_REF, FLUSH_MIN, FLUSH_MAX);
          if (d < reach || d < FLUSH_TOUCH) { worst = &t; break; }
        }
        if (worst) {
          flush(b, worst->x, worst->z);
          for (Bird& o : birds) if (o.mode == Mode::Ground && o.alarm < 0 && jsHypot({o.pose.x - p.x, o.pose.z - p.z}) < h.spread * ALARM_REACH) {
            o.alarm = rnd_() * ALARM_LAG; o.tx = worst->x; o.tz = worst->z;
          }
          continue;
        }
        if (b.alarm >= 0) { b.alarm -= dt; if (b.alarm < 0) { flush(b, b.tx, b.tz); continue; } }
        b.bout -= dt;
        if (b.bout <= 0 && b.settle <= 0) {
          const auto s = world_.perch(x, z, PERCH_R, h.perch, rndFn());
          if (s) { flutter(b, *s, true); b.bout = between(h.perchLo, h.perchHi); continue; }
          b.bout = groundBout();
        }
        forage(b, dt);
      } else if (b.mode == Mode::Perch) {
        b.bout -= dt;
        lookAbout(b, dt);
        if (b.bout <= 0) {
          bool near = false;
          for (const Threat& t : threats) if (jsHypot({t.x - x, t.z - z}) < h.flush * PERCH_WARY + h.spread) { near = true; break; }
          std::optional<Spot> s;
          if (!near) s = groundSpot();
          if (s) { flutter(b, *s, false); b.bout = groundBout() * (0.5 + rnd_()); } else b.bout = 3 + rnd_() * 5;
        }
      } else fly(b, dt);
    }
  }

 private:
  Rng rnd_; BirdWorld world_; std::vector<std::pair<const BirdSpec*, double>> variants_;
  std::function<double()> rndFn() { return [this]() { return rnd_(); }; }
  double groundBout() const {
    const Habits& h = spec->habits; const double g = clamp(h.groundShare, 0.02, 0.98), p = (h.perchLo + h.perchHi) / 2;
    return (p * g) / (1 - g);
  }
  double between(double a, double b) { return a + rnd_() * (b - a); }
  const BirdSpec* pickVariant() {
    if (variants_.empty()) return spec;
    double sum = 0; for (const auto& v : variants_) sum += v.second;
    double w = rnd_() * sum;
    for (const auto& v : variants_) { w -= v.second; if (w <= 0) return v.first; }
    return variants_[0].first;
  }
  Bird spawn() {
    const BirdSpec* sp = pickVariant(); const double t = sp->tint;
    const double lum = 1 + (rnd_() - 0.5) * 2 * t;
    std::array<double, 3> tint;
    for (int i = 0; i < 3; i++) tint[(size_t)i] = lum * (1 + (rnd_() - 0.5) * t * 0.5);
    Bird b; b.spec = sp; b.tint = tint; b.mode = Mode::Ground; b.bout = 0; b.walking = false; b.wait = rnd_() * 2; b.peckT = -1; b.lookTo = 0; b.settle = 0; b.alarm = -1;
    Pose& pose = b.pose;
    pose.heading = rnd_() * M_PI * 2;
    std::optional<Spot> perched;
    if (rnd_() > spec->habits.groundShare) perched = world_.perch(x, z, PERCH_R, spec->habits.perch, rndFn());
    if (perched) {
      pose.x = perched->x; pose.y = perched->y; pose.z = perched->z;
      b.mode = Mode::Perch; b.bout = between(spec->habits.perchLo, spec->habits.perchHi) * rnd_();
    } else {
      auto s = groundSpot();
      if (!s) { const auto g = world_.ground(x, z); s = Spot{x, g ? *g : 0, z}; }
      pose.x = s->x; pose.y = s->y; pose.z = s->z;
      b.bout = groundBout() * (0.3 + rnd_() * 1.4);
    }
    return b;
  }
  std::optional<Spot> groundSpot() { return groundSpotAt(x, z, spec->habits.spread); }
  std::optional<Spot> groundSpotAt(double cx, double cz, double r) {
    for (int k = 0; k < 6; k++) {
      const double a = rnd_() * M_PI * 2, d = std::sqrt(rnd_()) * r;
      const double px = cx + jsCos(a) * d, pz = cz + jsSin(a) * d; const auto y = world_.ground(px, pz);
      if (y) return Spot{px, *y, pz};
    }
    return std::nullopt;
  }
  void flutter(Bird& b, const Spot& to, bool landOnPerch) {
    Pose& p = b.pose;
    b.from = {p.x, p.y, p.z}; b.to = to; b.landOnGround = !landOnPerch; b.mode = Mode::Flutter; b.t = 0;
    const double d = jsHypot({to.x - p.x, to.y - p.y, to.z - p.z});
    b.dur = std::max(FLUTTER_MIN_T, d / FLUTTER_SPEED);
    b.peckT = -1; b.walking = false; b.alarm = -1;
    p.peck = 0; p.bob = 0; p.lift = 0;
  }
  void flush(Bird& b, double fx, double fz) {
    const Habits& h = spec->habits;
    if (rnd_() < PERCH_ON_FLUSH + PERCH_ON_FLUSH_SHY * (1 - h.groundShare)) {
      const auto s = world_.perch(b.pose.x, b.pose.z, PERCH_R, h.perch, rndFn());
      if (s) { flutter(b, *s, true); b.bout = between(h.perchLo, h.perchHi); return; }
    }
    const double away = jsAtan2(b.pose.x - fx, b.pose.z - fz), k = std::pow(spec->length / 0.32, 0.4);
    for (int i = 0; i < 5; i++) {
      const double a = away + (rnd_() - 0.5) * 2 * FLEE_SPREAD, d = between(FLEE_LO, FLEE_HI) * k;
      const double px = b.pose.x + jsSin(a) * d, pz = b.pose.z + jsCos(a) * d; const auto y = world_.ground(px, pz);
      if (y) { flutter(b, {px, *y, pz}, false); return; }
    }
    const auto s = world_.perch(b.pose.x, b.pose.z, PERCH_R, 2, rndFn());
    if (s) { flutter(b, *s, true); b.bout = between(h.perchLo, h.perchHi); }
  }
  void lookAbout(Bird& b, double dt) {
    if (rnd_() < LOOK_RATE * dt) b.lookTo = (rnd_() - 0.5) * 2 * LOOK_MAX;
    b.pose.look += (b.lookTo - b.pose.look) * std::min(1.0, dt * 8);
  }
  void forage(Bird& b, double dt) {
    Pose& p = b.pose; const Habits& h = spec->habits;
    p.open = std::max(0.0, p.open - dt / LAND); p.tuck = p.open; p.fan = std::max(0.0, p.fan - dt * 3); p.flap = 0;
    if (b.settle > 0) { b.settle -= dt; p.stride = 0; return; }
    if (b.walking) {
      const double dx = b.tx - p.x, dz = b.tz - p.z, d = jsHypot({dx, dz});
      const double turn = angleTo(p.heading, jsAtan2(dx, dz));
      p.heading += clamp(turn, -TURN * dt, TURN * dt);
      const bool facing = std::fabs(turn) < 0.6;
      double v = facing ? h.walkSpeed : h.walkSpeed * 0.25;
      p.step = std::fmod(p.step + (v * dt) / (h.stride * 2), 1.0);
      if (h.hop) {
        const bool air = p.step < 0.5;
        v = air ? v * 2 : 0;
        p.lift = air ? h.hopH * jsSin(p.step * 2 * M_PI) : 0;
        p.hop = true;
      } else {
        p.hop = false;
        const double s = std::fmod(p.step * 2, 1.0);
        p.bob = h.bob * spec->length * (s < BOB_HOLD ? 0.5 - s / BOB_HOLD : -0.5 + (s - BOB_HOLD) / (1 - BOB_HOLD));
      }
      p.stride = std::min(1.0, p.stride + dt * 6);
      const double step = std::min(d, v * dt), nx = p.x + jsSin(p.heading) * step, nz = p.z + jsCos(p.heading) * step;
      const auto ny = world_.ground(nx, nz);
      if (!ny || d < 0.05) stop(b);
      else { p.x = nx; p.z = nz; p.y = *ny; }
    } else {
      p.stride = std::max(0.0, p.stride - dt * 6); p.lift = 0; p.bob *= std::max(0.0, 1 - dt * 10);
      b.wait -= dt;
      if (b.peckT >= 0) {
        b.peckT += dt / PECK_T;
        p.peck = jsSin(std::min(1.0, b.peckT) * M_PI);
        if (b.peckT >= 1) { b.peckT = -1; p.peck = 0; }
      } else if (rnd_() < h.peckRate * dt) b.peckT = 0;
      else lookAbout(b, dt);
      if (b.wait <= 0 && b.peckT < 0) {
        const double off = jsHypot({p.x - x, p.z - z}), back = off > h.spread;
        const double a = back ? jsAtan2(x - p.x, z - p.z) + (rnd_() - 0.5) : p.heading + (rnd_() - 0.5) * 3;
        const double d = 0.3 + rnd_() * (back ? std::min(off, WALK_MAX * 2) : WALK_MAX);
        b.tx = p.x + jsSin(a) * d; b.tz = p.z + jsCos(a) * d;
        b.walking = true; p.look = 0; b.lookTo = 0;
      }
    }
  }
  void stop(Bird& b) { b.walking = false; b.wait = between(spec->habits.pauseLo, spec->habits.pauseHi); }
  void fly(Bird& b, double dt) {
    Pose& p = b.pose; const Habits& h = spec->habits;
    b.t += dt;
    const double u = clamp(b.t / b.dur, 0, 1); const Spot f = b.from, t = b.to;
    const double d = jsHypot({t.x - f.x, t.z - f.z});
    const double arc = (ARC + ARC_K * d) * 4 * u * (1 - u);
    const double e = lerp(u, smooth(u), 0.5);
    p.x = lerp(f.x, t.x, e); p.z = lerp(f.z, t.z, e); p.y = lerp(f.y, t.y, e) + arc;
    if (d > 0.1) { const double turn = angleTo(p.heading, jsAtan2(t.x - f.x, t.z - f.z)); p.heading += clamp(turn, -TURN_AIR * dt, TURN_AIR * dt); }
    const double left = b.dur - b.t;
    p.open = std::min({1.0, b.t / TAKEOFF, std::max(0.35, left / LAND)});
    p.tuck = std::min(1.0, b.t / TAKEOFF);
    const bool beating = u < BEAT_SHARE;
    p.flap = (beating ? FLAP_AMP : GLIDE_FLAP) * jsSin(b.t * h.flapHz * M_PI * 2) + (beating ? 0.15 : 0.05);
    p.fan = left < LAND * 1.5 ? 1 - left / (LAND * 1.5) : 0;
    p.pitch = u < 0.15 ? -0.25 : u > 0.8 ? -0.35 * (u - 0.8) / 0.2 : 0;
    p.stride = 0; p.look *= 0.9;
    if (u >= 1) {
      p.x = t.x; p.y = t.y; p.z = t.z;
      p.pitch = 0; p.tuck = 0;
      b.mode = b.landOnGround ? Mode::Ground : Mode::Perch;
      b.settle = SETTLE * (0.5 + rnd_());
      if (b.mode == Mode::Ground) stop(b);
      else p.open = 0;
    }
  }
};

// ============================================================ draw.ts (the bookkeeping: each species' per-part matrices and colours, written every frame)
TUNE(int, START_CAP, 32);
struct Kind {
  const BirdSpec* spec = nullptr; Dims dims; std::vector<float> mats[P_COUNT]; std::vector<float> colors; int cap = 0; int n = 0;
  std::vector<const Bird*> who;   // (port) the n birds drawn this frame: bird_skin.hpp bends its own mesh by their poses
};
class Drawer {
 public:
  int drawn = 0;
  /** draw these flocks' birds (only those `show` keeps, when given), and nothing else; `maxDraw` caps the total (mobile) */
  void draw(const std::vector<Flock*>& flocks, const std::function<double(double, double)>& show = nullptr, int maxDraw = 1 << 30) {
    for (auto& kv : kinds_) kv.second.n = 0, kv.second.who.clear();
    drawn = 0;
    for (Flock* f : flocks) for (Bird& b : f->birds) {
      if (drawn >= maxDraw) goto done;
      {
        Kind& k = kind(*b.spec);
        const double size = show ? show(b.pose.x, b.pose.z) : 1;
        if (size <= 0) continue;
        if (k.n >= k.cap) grow(k, k.cap * 2);
        b.pose.size = size;
        float* o[P_COUNT]; for (int i = 0; i < P_COUNT; i++) o[i] = k.mats[i].data();
        writePose(k.dims, b.pose, b.spec->shape.stance, o, (size_t)k.n);
        k.colors[(size_t)k.n * 4] = (float)b.tint[0]; k.colors[(size_t)k.n * 4 + 1] = (float)b.tint[1]; k.colors[(size_t)k.n * 4 + 2] = (float)b.tint[2]; k.colors[(size_t)k.n * 4 + 3] = 1;
        k.who.push_back(&b); k.n++; drawn++;
      }
    }
  done:;
  }
  const std::map<std::string, Kind>& kinds() const { return kinds_; }
 private:
  std::map<std::string, Kind> kinds_;
  Kind& kind(const BirdSpec& spec) {
    auto it = kinds_.find(spec.name);
    if (it != kinds_.end()) return it->second;
    Kind k; k.spec = &spec; k.dims = dims(spec); grow(k, START_CAP);
    return kinds_.emplace(spec.name, std::move(k)).first->second;
  }
  static void grow(Kind& k, int cap) {
    k.cap = cap;
    for (int i = 0; i < P_COUNT; i++) k.mats[i].resize((size_t)cap * 16);
    k.colors.resize((size_t)cap * 4);
  }
};

// ============================================================ render/birds.ts
inline const BirdSpec* preset(const std::string& key);   // defined in birds_presets.hpp (generated)
// the city's squares, each with at most one flock (m)
TUNE(double, CELL, 160);
enum class Site { Street, Park, Water, Forest, Scrub, Coast };
constexpr double CHANCE[6] = {0.28, 0.45, 0.5, 0.9, 0.85, 0.85};              // birds.ts:30 by Site
constexpr int FLOCKS_LO[6] = {1, 1, 1, 2, 2, 2}, FLOCKS_HI[6] = {1, 1, 2, 4, 4, 3};
TUNE(double, ACTIVE, 150); TUNE(double, FORGET, 420); TUNE(double, DRAW, 95); TUNE(double, GROW, 12); TUNE(double, MIN_WALK, 1.4); TUNE(double, KERB, 0.35); TUNE(double, WALL, 0.4); TUNE(double, RANGE, 28); TUNE(double, ROAD_CLEAR, 2.5); TUNE(double, WATERSIDE, 70);
TUNE(int, WATER_RAYS, 8);
constexpr double TREE_UP[2] = {0.5, 0.85}, TREE_OUT[2] = {0.6, 2.2}, ROOF_MAX = 32;
TUNE(int, COLONY_TRIES, 30);
constexpr double COLONY_TREE[2] = {2, 7}, BRIDGE_OFF = 1.5;
TUNE(int, SITE_TRIES, 16);
TUNE(int, TOWN_TRIES, 5); TUNE(double, TOWN_APART, 14); TUNE(double, TOWN_GULLS, .12); TUNE(double, TOWN_CRUMBS, .6); TUNE(double, TOWN_LOW, .7);

struct Colony { const char* region; double lat, lon, r; const char* kind; int flocksLo, flocksHi; };
inline const std::vector<Colony>& colonies() {   // birds.ts:68 the wild parrots of San Francisco
  static const std::vector<Colony> c = {
    {"san-francisco", 37.8022, -122.4056, 140, "redMasked", 2, 3}, {"san-francisco", 37.7957, -122.3935, 120, "redMasked", 1, 2}, {"san-francisco", 37.8058, -122.4308, 150, "redMasked", 1, 2}};
  return c;
}
using Weights = std::vector<std::pair<std::string, double>>;   // insertion order matters (Object.entries)
/** birds.ts:93 WEIGHTS[region][site]: relative weights by region and site (an empty list = the TS's missing key) */
inline const Weights& weightsOf(bool paris, Site site) {
  static const Weights P[6] = {
    {{"pigeon", 6}, {"sparrow", 3}, {"woodPigeon", 2.5}, {"blackbird", 2}, {"crow", 2}, {"magpie", 1.5}, {"dove", 1}, {"starling", 1}, {"jackdaw", 0.5}, {"parakeet", 0.3}, {"chaffinch", 0.3}, {"bhGull", 0.3}, {"greatTit", 0.2}, {"gull", 0.2}},
    {{"woodPigeon", 5}, {"crow", 3.5}, {"blackbird", 3}, {"magpie", 2.5}, {"pigeon", 1}, {"sparrow", 1.5}, {"chaffinch", 1.2}, {"starling", 1}, {"dove", 1}, {"jackdaw", 1}, {"greatTit", 1}, {"robin", 1}, {"parakeet", 1}, {"jay", 0.8}},
    {{"pigeon", 5}, {"bhGull", 3}, {"crow", 2.5}, {"woodPigeon", 2}, {"gull", 1.5}, {"sparrow", 1.5}, {"cormorant", 1}, {"heron", 0.8}, {"jackdaw", 0.5}},
    {{"woodPigeon", 5}, {"chaffinch", 3}, {"blackbird", 3}, {"crow", 3}, {"jay", 2.5}, {"robin", 2.5}, {"greatTit", 2.5}, {"magpie", 1.5}, {"parakeet", 1}, {"starling", 0.5}},
    {{"crow", 3}, {"magpie", 3}, {"woodPigeon", 3}, {"starling", 2}, {"blackbird", 1.5}, {"jackdaw", 1}, {"chaffinch", 1}},
    {}};
  static const Weights S[6] = {
    {{"pigeon", 6}, {"crow", 2.5}, {"sparrow", 2}, {"houseFinch", 2}, {"brewers", 2}, {"starling", 2}, {"mourningDove", 1}, {"gullWestern", 1}, {"whiteCrowned", 0.8}, {"scrubJay", 0.8}, {"junco", 0.5}, {"americanRobin", 0.5}, {"blackPhoebe", 0.4}},
    {{"crow", 4}, {"brewers", 3}, {"gullWestern", 2.5}, {"sparrow", 1.5}, {"mourningDove", 1.5}, {"raven", 1.5}, {"starling", 1.5}, {"americanRobin", 1.5}, {"scrubJay", 1.5}, {"junco", 1.2}, {"whiteCrowned", 1.2}, {"houseFinch", 1}, {"pigeon", 0.5}, {"blackPhoebe", 0.6}},
    {{"gullWestern", 7}, {"pigeon", 3}, {"crow", 2}, {"cormorant", 1.5}, {"raven", 1.5}, {"brewers", 1}, {"greatEgret", 0.6}, {"snowyEgret", 0.5}, {"heron", 0.3}, {"blackPhoebe", 0.3}},
    {{"scrubJay", 3}, {"junco", 3}, {"americanRobin", 2.5}, {"crow", 2.5}, {"raven", 1.5}, {"whiteCrowned", 1.5}, {"mourningDove", 1}, {"blackPhoebe", 0.5}},
    {{"whiteCrowned", 4}, {"raven", 2.5}, {"junco", 2}, {"crow", 2}, {"scrubJay", 2}, {"mourningDove", 1}, {"americanRobin", 1}, {"brewers", 1}, {"starling", 1}},
    {{"gullWestern", 6}, {"raven", 2.5}, {"cormorant", 2}, {"crow", 1}, {"snowyEgret", 0.5}, {"blackPhoebe", 0.5}}};
  const Weights& w = (paris ? P : S)[(int)site];
  if (!w.empty()) return w;
  return (paris ? P : S)[(int)Site::Water];   // `w[zone] ?? w.water`
}
/** birds.ts:123 VARIANTS: each kind's plumages (preset keys), a bird each, with their weights */
inline const std::vector<std::pair<std::string, double>>& variantsOf(const std::string& kind) {
  static const std::map<std::string, std::vector<std::pair<std::string, double>>> V = {
    {"pigeon", {{"pigeon", 0.55}, {"pigeonChecker", 0.25}, {"pigeonDark", 0.1}, {"pigeonPale", 0.1}}}, {"woodPigeon", {{"woodPigeon", 1}}}, {"dove", {{"dove", 1}}}, {"mourningDove", {{"mourningDove", 1}}},
    {"crow", {{"crow", 1}}}, {"raven", {{"raven", 1}}}, {"magpie", {{"magpie", 1}}}, {"blackbird", {{"blackbird", 1}, {"blackbirdHen", 1}}}, {"brewers", {{"brewers", 1}, {"brewersHen", 1}}},
    {"starling", {{"starling", 1}}}, {"gull", {{"gull", 1}}}, {"gullWestern", {{"gullWestern", 1}}}, {"bhGull", {{"bhGull", 1}, {"bhGullHooded", 1}}}, {"sparrow", {{"sparrow", 1}, {"sparrowHen", 1}}},
    {"jackdaw", {{"jackdaw", 1}}}, {"houseFinch", {{"houseFinch", 1}, {"houseFinchHen", 1}}}, {"americanRobin", {{"americanRobin", 1}}}, {"junco", {{"junco", 1}}}, {"whiteCrowned", {{"whiteCrowned", 1}}},
    {"chaffinch", {{"chaffinch", 1}, {"chaffinchHen", 1}}}, {"greatTit", {{"greatTit", 1}}}, {"robin", {{"robin", 1}}}, {"scrubJay", {{"scrubJay", 1}}}, {"jay", {{"jay", 1}}}, {"parakeet", {{"parakeet", 1}}},
    {"blackPhoebe", {{"blackPhoebe", 1}}}, {"heron", {{"heron", 1}}}, {"greatEgret", {{"greatEgret", 1}}}, {"snowyEgret", {{"snowyEgret", 1}}}, {"cormorant", {{"cormorant", 1}}}};
  static const std::vector<std::pair<std::string, double>> none;
  const auto it = V.find(kind);
  return it == V.end() ? none : it->second;
}

/** a street or path of the tiles round (x, z), whole (the TS's PackedEdge, as birds.ts reads it) */
struct Edge { double id = 0; std::vector<double> points; double width = 0, walk = 0; bool foot = false, park = false, onModel = false; bool hasHeights = false; std::vector<double> heights; };
struct Tree { double x, z, height; };
struct Building { std::vector<double> ring; bool hasHeight = false; double height = 0; bool hasMin = false; double minHeight = 0; };
/** what game.ts gives birds.ts: render/city.ts's accessors (BirdCity) */
struct City {
  std::function<std::vector<const Edge*>(double, double)> edgeObjectsNear;
  std::function<std::vector<Tree>(double, double, double)> treesNear;
  std::function<std::vector<const Building*>(double, double)> buildingsNear;
  std::function<bool(double, double)> dryAt;
  std::function<std::vector<std::string>(double, double)> areaKindsAt;
  std::function<double(double, double)> heightAt;   // terrain.heightAt
  double walkUp = 0, landUp = 0;   // (port) how far the drawn pavement and the drawn grass or path lie over heightAt
  struct Low { double x, y, z; bool perch; };   // (port) y above the ground; a bench's back to sit on (perch), or a taken cafe chair, where crumbs fall
  std::function<std::vector<Low>(double, double, double)> lowNear;
  std::function<bool(double, double)> loaded;       // (port) is the tile at (x, z) in? A square is not decided (and cached empty) before its tile arrives; empty = always
};

struct Seg { double ax, az, bx, bz; };
inline double segDist(const Seg& s, double x, double z) {
  const double dx = s.bx - s.ax, dz = s.bz - s.az, l2 = jsOr1(dx * dx + dz * dz);
  const double t = std::max(0.0, std::min(1.0, ((x - s.ax) * dx + (z - s.az) * dz) / l2));
  return jsHypot({x - s.ax - dx * t, z - s.az - dz * t});
}
inline std::vector<Seg> segsOf(const Edge& e) {
  std::vector<Seg> out;
  for (size_t i = 0; i + 3 < e.points.size(); i += 2) out.push_back({e.points[i], e.points[i + 1], e.points[i + 2], e.points[i + 3]});
  return out;
}
inline double nearest(const std::vector<Seg>& segs, double x, double z) { double m = INFINITY; for (const Seg& s : segs) m = std::min(m, segDist(s, x, z)); return m; }
inline bool inRingXZ(const std::vector<double>& ring, double x, double z) {
  bool inside = false;
  for (size_t i = 0, j = ring.size() - 2; i < ring.size(); j = i, i += 2) {
    const double xi = ring[i], zi = ring[i + 1], xj = ring[j], zj = ring[j + 1];
    if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) inside = !inside;
  }
  return inside;
}

class Birds {
 public:
  /** `dense`: every square has a flock (?birds=1, for looking at them) */
  Birds(City city, const std::string& region, LatLon origin, bool dense = false) : city_(std::move(city)), region_(region), dense_(dense) {
    Projection proj(origin);
    for (size_t i = 0; i < colonies().size(); i++) {
      const Colony& c = colonies()[i];
      if (region != c.region) continue;
      const Point q = proj.toLocal({c.lat, c.lon});
      cols_.push_back({q.x, q.z, i});
    }
  }
  // knobs (the port's mobile caps; the defaults are the TS's)
  double drawR = DRAW;
  int maxDraw = 1 << 30;
  std::vector<Threat> scares;   // (port) others that frighten them this frame (a test aid so far)
  double town = 0;   // (port, beyond the TS; the game sets it) small parties of pigeons on the pavements, and gulls by the bay: the chance of each of TOWN_TRIES a square
  int cellsPerUpdate = 1 << 30;   // squares decided per update (the Godot side decides one a frame)

  void update(double dt, double atx, double atz) {
    if (haveLast_ && dt > 0) speed_ += (jsHypot({atx - lastX_, atz - lastZ_}) / dt - speed_) * std::min(1.0, dt * 4);
    haveLast_ = true; lastX_ = atx; lastZ_ = atz;
    clock_ -= dt;
    if (clock_ <= 0) { clock_ = 1; decide(atx, atz); }
    work(atx, atz);
    std::vector<Threat> threats = {{atx, atz, speed_}}; threats.insert(threats.end(), scares.begin(), scares.end()); scares.clear();
    live_.clear();
    for (Flock* f : flocksList()) {
      if (jsHypot({f->x - atx, f->z - atz}) > ACTIVE + RANGE) continue;
      f->update(std::min(dt, 0.1), threats);
      live_.push_back(f);
    }
    if (maxDraw < (1 << 29)) std::stable_sort(live_.begin(), live_.end(), [&](Flock* a, Flock* b) { return jsHypot({a->x - atx, a->z - atz}) < jsHypot({b->x - atx, b->z - atz}); });
    const double drawRv = drawR;
    drawer_.draw(live_, [atx, atz, drawRv](double x, double z) {
      const double d = jsHypot({x - atx, z - atz});
      return d > drawRv ? 0.0 : std::min(1.0, (drawRv - d) / GROW);
    }, maxDraw);
  }
  /** every flock decided so far (cells in the order they were decided, then the colonies'): for tools, tests and the stats */
  std::vector<Flock*> flocksList() {
    std::vector<Flock*> out;
    for (Cell& c : cells_) for (Flock& f : c.flocks) out.push_back(&f);
    for (auto& kv : colFlocks_) for (Flock& f : kv.second) out.push_back(&f);
    return out;
  }
  const Drawer& drawer() const { return drawer_; }
  int drawnCount() const { return drawer_.drawn; }
  size_t cellsDecided() const { return cells_.size(); }
  size_t pending() const { return pending_.size(); }
  size_t liveCount() const { return live_.size(); }
  const std::vector<Flock*>& live() const { return live_; }   // PORT-ONLY (sound_scene.hpp)

 private:
  struct Cell { int cx, cz; std::vector<Flock> flocks; };
  struct Col { double x, z; size_t idx; };
  City city_; std::string region_; bool dense_;
  std::vector<Col> cols_; std::vector<std::pair<size_t, std::vector<Flock>>> colFlocks_;
  std::vector<Cell> cells_; std::vector<std::pair<int, int>> pending_;
  Drawer drawer_; std::vector<Flock*> live_;
  double clock_ = 0, speed_ = 0, lastX_ = 0, lastZ_ = 0; bool haveLast_ = false;

  bool hasCell(int cx, int cz) const { for (const Cell& c : cells_) if (c.cx == cx && c.cz == cz) return true; return false; }
  bool paris() const { return region_ == "paris"; }

  /** birds.ts:264 decide the squares round the rider, forget the far ones (the new squares are queued: `work` decides them) */
  void decide(double atx, double atz) {
    cells_.erase(std::remove_if(cells_.begin(), cells_.end(), [&](const Cell& c) { return jsHypot({(c.cx + 0.5) * CELL - atx, (c.cz + 0.5) * CELL - atz}) > FORGET; }), cells_.end());
    for (size_t i = 0; i < cols_.size(); i++) {
      const Col& col = cols_[i];
      const double d = jsHypot({col.x - atx, col.z - atz}); const Colony& c = colonies()[col.idx];
      auto it = std::find_if(colFlocks_.begin(), colFlocks_.end(), [&](const auto& kv) { return kv.first == i; });
      if (d > FORGET + c.r) { if (it != colFlocks_.end()) colFlocks_.erase(it); }
      else if (d < ACTIVE + c.r && it == colFlocks_.end()) colFlocks_.push_back({i, colony(col, (int)i)});
    }
    pending_.clear();
    const int r = (int)std::ceil(ACTIVE / CELL);
    const int c0 = (int)std::floor(atx / CELL), c1 = (int)std::floor(atz / CELL);
    for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
      const int cx = c0 + dx, cz = c1 + dz;
      if (hasCell(cx, cz)) continue;
      if (jsHypot({(cx + 0.5) * CELL - atx, (cz + 0.5) * CELL - atz}) > ACTIVE + CELL * 0.71) continue;
      pending_.push_back({cx, cz});
    }
  }
  /** decide up to cellsPerUpdate queued squares */
  void work(double atx, double atz) {
    int budget = cellsPerUpdate;
    size_t used = 0;
    while (used < pending_.size() && budget > 0) {
      const auto [cx, cz] = pending_[used++];
      if (hasCell(cx, cz)) continue;
      if (jsHypot({(cx + 0.5) * CELL - atx, (cz + 0.5) * CELL - atz}) > FORGET) continue;
      if (city_.loaded && !city_.loaded((cx + 0.5) * CELL, (cz + 0.5) * CELL)) continue;   // its tile is not in yet: try again at the next decide
      budget--;
      cells_.push_back({cx, cz, site(cx, cz)});
    }
    pending_.erase(pending_.begin(), pending_.begin() + (long)used);
  }

  /** birds.ts:293 a square's flocks (often none): the same every time the square is decided */
  std::vector<Flock> site(int cx, int cz) {
    std::vector<Flock> out = siteTS(cx, cz); if (town <= 0 || !asked().empty()) return out;
    Rng r((double)((uint32_t)imul(cx, 83492791) ^ (uint32_t)imul(cz, 41729377) ^ 0x7091u)); const double x0 = cx * CELL, z0 = cz * CELL; const std::vector<const Edge*> near = city_.edgeObjectsNear(x0 + CELL / 2, z0 + CELL / 2); if (near.empty()) return out;
    for (int k = 0, tries = 0; k < TOWN_TRIES && tries < 60; tries++) {
      const Edge& e = *near[(size_t)std::floor(r() * (double)near.size())]; const size_t np = e.points.size() / 2; const double t = r(), sd = r() < .5 ? 1 : -1, go = r(), off = r(), which = r(), size = r(), lowU = r(), lowV = r(); if (np < 2 || e.onModel) continue;
      const size_t j = (size_t)std::floor(off * (double)(np - 1)); const double ax = e.points[j * 2], az = e.points[j * 2 + 1], dx = e.points[j * 2 + 2] - ax, dz = e.points[j * 2 + 3] - az, l = jsOr1(jsHypot({dx, dz})), x = ax + dx * t, z = az + dz * t; if (x < x0 || x >= x0 + CELL || z < z0 || z >= z0 + CELL) continue;
      const bool path = e.foot || e.park; if (!path && e.walk < MIN_WALK) continue; if (e.hasHeights && std::fabs(e.heights[j] - city_.heightAt(ax, az)) > BRIDGE_OFF) continue; k++; if (go > town) continue;
      const double o = path ? e.width / 2 + 1 + off * 3 : e.width / 2 + e.walk * .5; double hx = x - dz / l * o * sd, hz = z + dx / l * o * sd;
      if (city_.lowNear && lowU < TOWN_CRUMBS) { const auto low = city_.lowNear(hx, hz, 30); if (!low.empty()) { const auto& q = low[(size_t)std::floor(lowV * (double)low.size())]; hx = q.x; hz = q.z; } }   // rather by a bench or a cafe
      const Site zn = zone(e, hx, hz); if (zn == Site::Forest || zn == Site::Scrub) continue;
      bool close = false; for (const Flock& f : out) if (jsHypot({f.x - hx, f.z - hz}) < TOWN_APART) close = true; if (close) continue; BirdWorld w = path ? parkWorld(hx, hz) : streetWorld(e, hx, hz); if (!w.ground(hx, hz)) continue;
      if (city_.lowNear) w.perch = [this, high = w.perch](double px, double pz, double r, int kind, const std::function<double()>& rnd) -> std::optional<Spot> {
        if (rnd() < TOWN_LOW) { std::vector<City::Low> q; for (const auto& s : city_.lowNear(px, pz, 14)) if (s.perch) q.push_back(s); if (!q.empty()) { const auto& s = q[(size_t)std::floor(rnd() * (double)q.size())]; return Spot{s.x, city_.heightAt(s.x, s.z) + s.y, s.z}; } }
        return high(px, pz, r, kind, rnd); };
     
      const bool gull = !paris() && which < (zn == Site::Water || zn == Site::Coast ? .6 : TOWN_GULLS); std::vector<std::pair<const BirdSpec*, double>> v; for (const auto& kv : variantsOf(gull ? "gullWestern" : "pigeon")) v.push_back({preset(kv.first), kv.second});
      out.emplace_back(v[0].first, hx, hz, r() * 4e9, std::move(w), gull ? 1 + (int)(size * 4) : 3 + (int)(size * size * 12), v);
    }
    return out;
  }
  std::vector<Flock> siteTS(int cx, int cz) {
    const uint32_t seed = (uint32_t)imul(cx, 73856093) ^ (uint32_t)imul(cz, 19349663) ^ (paris() ? 0x5eedu : 0xb1d5u);
    Rng r((double)seed);
    const double x0 = cx * CELL, z0 = cz * CELL;
    std::vector<Flock> out;
    std::vector<const Edge*> edges;
    for (const Edge* e : city_.edgeObjectsNear(x0 + CELL / 2, z0 + CELL / 2)) {
      if (e->onModel) continue;
      const std::vector<double>& q = e->points;
      bool inCell = false;
      for (size_t i = 0; i + 1 < q.size(); i += 2) if (q[i] >= x0 && q[i] < x0 + CELL && q[i + 1] >= z0 && q[i + 1] < z0 + CELL) { inCell = true; break; }
      if (inCell) edges.push_back(e);
    }
    if (edges.empty()) return out;
    int want = -1;
    for (int i = 0; i < SITE_TRIES * 3 && (want < 0 || (int)out.size() < want); i++) {
      const Edge& e = *edges[(size_t)std::floor(r() * (double)edges.size())];
      const size_t np = e.points.size() / 2;
      if (np < 2) continue;
      const size_t j = (size_t)std::floor(r() * (double)(np - 1)); const double t = r();
      auto PX = [&](size_t k) { return e.points[k * 2]; }; auto PZ = [&](size_t k) { return e.points[k * 2 + 1]; };
      const double ex = PX(j) + (PX(j + 1) - PX(j)) * t, ez = PZ(j) + (PZ(j + 1) - PZ(j)) * t;
      if (ex < x0 || ex >= x0 + CELL || ez < z0 || ez >= z0 + CELL) continue;
      if (e.hasHeights && std::fabs(e.heights[j] - city_.heightAt(PX(j), PZ(j))) > BRIDGE_OFF) continue;
      const bool off = e.foot || e.park;
      if (!off && e.walk < MIN_WALK) continue;
      const double dx = PX(j + 1) - PX(j), dz = PZ(j + 1) - PZ(j), l = jsOr1(jsHypot({dx, dz})); const double side = r() < 0.5 ? 1 : -1;
      const double o = off ? e.width / 2 + 1.5 + r() * 4 : e.width / 2 + e.walk / 2;
      const double hx = ex + (-dz / l) * o * side, hz = ez + (dx / l) * o * side;
      const Site zone = this->zone(e, hx, hz);
      if (want < 0) {
        const int lo = FLOCKS_LO[(int)zone], hi = FLOCKS_HI[(int)zone];
        const bool has = dense_ || r() < CHANCE[(int)zone];
        want = has ? lo + (int)std::floor(r() * (hi - lo + 1)) : 0;
        if (want == 0) return out;
      }
      BirdWorld world = off ? parkWorld(hx, hz) : streetWorld(e, hx, hz);
      if (!world.ground(hx, hz)) continue;
      bool near = false;
      for (const Flock& f : out) if (jsHypot({f.x - hx, f.z - hz}) < RANGE) { near = true; break; }
      if (near) continue;
      const std::string kind = pick(zone, r);
      std::string vkind = kind;
      std::vector<std::pair<const BirdSpec*, double>> v;
      if (kind == "cormorant" && !paris()) v.push_back({preset("cormorantSF"), 1});
      else for (const auto& kv : variantsOf(kind)) v.push_back({preset(kv.first), kv.second});
      if (v.empty() || !v[0].first) { const BirdSpec* one = preset(kind); if (!one) continue; v = {{one, 1}}; }   // (a colony bird asked for by GP_BIRD has no variants)
      const double fseed = (double)((int32_t)(seed ^ 0x9e3779b9u)) + i;
      out.emplace_back(v[0].first, hx, hz, fseed, std::move(world), -1, v);
    }
    return out;
  }

  /** birds.ts:340 a colony's flocks: on open ground clear of the roads and the buildings, somewhere within its radius */
  std::vector<Flock> colony(const Col& col, int i) {
    const Colony& c = colonies()[col.idx];
    const uint32_t seed = (uint32_t)(0xc010 + i * 7919);
    Rng r((double)seed);
    const BirdSpec* kind = preset(c.kind);
    const int want = c.flocksLo + (int)std::floor(r() * (c.flocksHi - c.flocksLo + 1));
    std::vector<Flock> out;
    std::vector<Tree> trees;
    if (kind->habits.perch == 0) trees = city_.treesNear(col.x, col.z, c.r);
    for (int k = 0; k < COLONY_TRIES && (int)out.size() < want; k++) {
      const double a = r() * M_PI * 2;
      const Tree* t = nullptr;
      if (!trees.empty()) t = &trees[(size_t)std::floor(r() * (double)trees.size())];
      const double d = t ? COLONY_TREE[0] + r() * (COLONY_TREE[1] - COLONY_TREE[0]) : std::sqrt(r()) * c.r;
      const double hx = (t ? t->x : col.x) + jsCos(a) * d, hz = (t ? t->z : col.z) + jsSin(a) * d;
      bool near = false;
      for (const Flock& f : out) if (jsHypot({f.x - hx, f.z - hz}) < RANGE) { near = true; break; }
      if (near) continue;
      BirdWorld world = parkWorld(hx, hz);
      if (!world.ground(hx, hz)) continue;
      out.emplace_back(kind, hx, hz, (double)(seed + (uint32_t)k), std::move(world));
    }
    return out;
  }

  /** birds.ts:360 which zone a spot beside this way is in */
  Site zone(const Edge& e, double x, double z) {
    bool wet = false;
    for (int k = 0; k < WATER_RAYS && !wet; k++) {
      const double a = ((double)k / WATER_RAYS) * M_PI * 2;
      wet = !city_.dryAt(x + jsCos(a) * WATERSIDE, z + jsSin(a) * WATERSIDE);
    }
    const std::vector<std::string> kinds = city_.areaKindsAt(x, z); const bool sf = !paris();
    auto has = [&](const char* k) { return std::find(kinds.begin(), kinds.end(), k) != kinds.end(); };
    if (sf && wet && (has("sand") || has("dirt") || e.park)) return Site::Coast;
    if (!e.park) return wet ? Site::Water : e.foot ? Site::Park : Site::Street;
    if (wet) return Site::Water;
    return has("wood") ? Site::Forest : Site::Scrub;
  }
  /** test aid GP_BIRD="heron,robin": only these, turn about, wherever they would come */
  static const std::vector<std::string>& asked() {
    static const std::vector<std::string> v = [] { std::vector<std::string> o; const char* s = std::getenv("GP_BIRD"); std::string w; for (; s && *s; s++) { if (*s == ',') { o.push_back(w); w.clear(); } else w += *s; } if (!w.empty()) o.push_back(w); return o; }();
    return v;
  }
  std::string pick(Site zone, Rng& r) {
    if (!asked().empty()) return asked()[std::min(asked().size() - 1, (size_t)(r() * asked().size()))];
    const Weights& all = weightsOf(paris(), zone);
    double sum = 0; for (const auto& kv : all) sum += kv.second;
    double n = r() * sum;
    for (const auto& kv : all) { n -= kv.second; if (n <= 0) return kv.first; }
    return all[0].first;
  }

  /** birds.ts:393 the pavements of this street, both sides, near the flock */
  BirdWorld streetWorld(const Edge& e, double hx, double hz) {
    auto segs = std::make_shared<std::vector<Seg>>(segsOf(e));
    const double inner = e.width / 2 + KERB, outer = e.width / 2 + e.walk - WALL;
    BirdWorld w;
    w.ground = [this, segs, inner, outer, hx, hz](double x, double z) -> std::optional<double> {
      if (jsHypot({x - hx, z - hz}) > RANGE) return std::nullopt;
      const double d = nearest(*segs, x, z);
      return d >= inner && d <= outer ? std::optional<double>(city_.heightAt(x, z) + city_.walkUp) : std::nullopt;
    };
    w.perch = [this](double x, double z, double r, int kind, const std::function<double()>& rnd) { return perch(x, z, r, kind, rnd); };
    return w;
  }
  /** birds.ts:408 dry land in the park, clear of the roads and out of the buildings */
  BirdWorld parkWorld(double hx, double hz) {
    struct Road { std::vector<Seg> segs; double clear; };
    auto roads = std::make_shared<std::vector<Road>>();
    for (const Edge* e : city_.edgeObjectsNear(hx, hz)) {
      if (e->foot || e->park) continue;
      Road rd{segsOf(*e), e->width / 2 + e->walk + ROAD_CLEAR};
      if (nearest(rd.segs, hx, hz) < RANGE + rd.clear + 10) roads->push_back(std::move(rd));
    }
    auto blds = std::make_shared<std::vector<std::vector<double>>>();
    for (const Building* b : city_.buildingsNear(hx, hz)) {
      if (!((b->hasMin ? b->minHeight : 0) < 2)) continue;
      bool some = false;
      for (size_t i = 0; i < b->ring.size(); i++) if (i % 2 == 0 && jsHypot({b->ring[i] - hx, b->ring[i + 1] - hz}) < RANGE + 40) { some = true; break; }
      if (some) blds->push_back(b->ring);
    }
    BirdWorld w;
    w.ground = [this, roads, blds, hx, hz](double x, double z) -> std::optional<double> {
      if (jsHypot({x - hx, z - hz}) > RANGE || !city_.dryAt(x, z)) return std::nullopt;
      for (const Road& rd : *roads) if (nearest(rd.segs, x, z) < rd.clear) return std::nullopt;
      for (const auto& ring : *blds) if (inRingXZ(ring, x, z)) return std::nullopt;
      return city_.heightAt(x, z) + city_.landUp;
    };
    w.perch = [this](double x, double z, double r, int kind, const std::function<double()>& rnd) { return perch(x, z, r, kind, rnd); };
    return w;
  }
  /** birds.ts:428 a branch or an eave within r of (x, z) */
  std::optional<Spot> perch(double x, double z, double r, int kind, const std::function<double()>& rnd) {
    auto tree = [&]() -> std::optional<Spot> {
      const std::vector<Tree> ts = city_.treesNear(x, z, r);
      if (ts.empty()) return std::nullopt;
      const Tree& t = ts[(size_t)std::floor(rnd() * (double)ts.size())];
      const double a = rnd() * M_PI * 2, o = TREE_OUT[0] + rnd() * (TREE_OUT[1] - TREE_OUT[0]);
      const double px = t.x + jsCos(a) * o, pz = t.z + jsSin(a) * o;
      return Spot{px, city_.heightAt(t.x, t.z) + t.height * (TREE_UP[0] + rnd() * (TREE_UP[1] - TREE_UP[0])), pz};
    };
    auto roof = [&]() -> std::optional<Spot> {
      std::vector<std::array<double, 5>> eaves;
      for (const Building* b : city_.buildingsNear(x, z)) {
        const double h = b->hasHeight ? b->height : 0;
        if (!h || h > ROOF_MAX || (b->hasMin ? b->minHeight : 0) > 0) continue;
        const std::vector<double>& g = b->ring;
        for (size_t i = 0; i + 3 < g.size(); i += 2) {
          const double mx = (g[i] + g[i + 2]) / 2, mz = (g[i + 1] + g[i + 3]) / 2;
          if (jsHypot({mx - x, mz - z}) < r) eaves.push_back({g[i], g[i + 1], g[i + 2], g[i + 3], h});
        }
      }
      if (eaves.empty()) return std::nullopt;
      const auto& ev = eaves[(size_t)std::floor(rnd() * (double)eaves.size())];
      const double t = 0.15 + rnd() * 0.7;
      const double px = ev[0] + (ev[2] - ev[0]) * t, pz = ev[1] + (ev[3] - ev[1]) * t;
      return Spot{px, city_.heightAt(px, pz) + ev[4], pz};
    };
    if (kind == 0) { auto s = tree(); return s ? s : roof(); }
    if (kind == 1) { auto s = roof(); return s ? s : tree(); }
    if (rnd() < 0.5) { auto s = tree(); return s ? s : roof(); }
    auto s = roof(); return s ? s : tree();
  }
};
}  // namespace birds
}  // namespace geo
