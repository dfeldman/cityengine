// critters.hpp — assetkit/critterkit (spec.ts, geometry.ts, pose.ts, behaviour.ts, draw.ts's bookkeeping; math.ts is birds.hpp's) and src/render/critters.ts (the scenery small mammals), engine-free.
// The species table is generated (critters_presets.hpp, port/tools/gen-critter-presets.ts). As birds.hpp: the TS's Float32Array matrices and vertex streams are float arrays here, rounded on store,
// the maths runs in doubles through js_trig / js_atrig (V8's sin, cos, atan2, acos, asin). Names and structure follow the TS; every rnd() call keeps its JS order.
// Golden: golden/critters.ts (critterkit's geometry, poses, Group behaviour, and render/critters.ts's own site decisions over a synthetic city), test tests/critters_test.cpp.
#pragma once
#include "tune.hpp"
#include <cstdlib>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "birds.hpp"
#include "avatarkit/jsmath.hpp"

namespace geo {
namespace critters {
using birds::M4; using birds::ident; using birds::translate; using birds::scaleM; using birds::rotX; using birds::rotY; using birds::rotZ; using birds::mul; using birds::chain; using birds::apply;
using birds::lerp; using birds::clamp; using birds::Rng; using birds::RGB; using birds::hexRgb; using birds::angleTo;
using birds::Edge; using birds::Building; using birds::City; using birds::Seg; using birds::segDist; using birds::segsOf; using birds::nearest; using birds::inRingXZ; using birds::Threat;
constexpr double TAU = M_PI * 2;

// ============================================================ spec.ts
enum class GaitName { walk, trot, hop, bound, gallop };
enum class Family { squirrel, rabbit, canid, cat };
enum class Activity { wander, dash, graze, sniff, sitUp, eat, dig, sit, lie, groom, look, pounce, climb };
struct Coat {   // '#rrggbb'; an empty string is the TS's absent field
  std::string back, flank, belly, head, muzzle, bib, eyeRing, ear, earInner, earTip, legs, paws, tail, tailTip, tailUnder, nose, eye, stripes, dorsal;
  double stripeK = 0.7, grizzle = 0;
  std::vector<std::pair<std::string, double>> patches;
};
struct Build {
  double chestLen = 0, chestW = 0, chestH = 0, hipLen = 0, hipW = 0, hipH = 0, neckLen = 0, neckW = 0, neckUp = 0, headR = 0, headLong = 0, snoutLen = 0, snoutR = 0, snoutDrop = 0, headPitch = 0,
         eyeR = 0, eyeSide = 0, earLen = 0, earW = 0, earPoint = 0, earSpread = 0, earBack = 0, armU = 0, armL = 0, armR = 0, pawR = 0, thigh = 0, shin = 0, foot = 0, thighR = 0, heel = 0,
         tailLen = 0, tailR = 0, tailBush = 0, tailFat = 0, tailCarry = 0, tailCurl = 0, sitAngle = 0, upAngle = 0, tailSit = 0;
};
struct Gait { std::array<double, 4> phase; double duty, cycle, speed, top, lift, bounce; int bounces; double bounceAt, flex, flexAt, rock, hindReach; };
struct Habits {
  Family family = Family::squirrel; GaitName slow = GaitName::walk, quick = GaitName::walk, run = GaitName::walk;
  double slowSpeed = 0, quickSpeed = 0, runSpeed = 0, turn = 0;
  std::vector<std::pair<Activity, double>> activities;   // insertion order matters (Object.entries)
  double bout[2] = {0, 0};
  double flush = 0, wary = 0, flee[2] = {0, 0}, group[2] = {0, 0}, range = 0, flick = 0;
};
struct CritterSpec {
  std::string key, name; double length = 0; Build build; Coat coat; std::vector<std::pair<GaitName, Gait>> gaits; Habits habits; bool hasMottle = false; double mottle = 0; double tint = 0;
  const Gait* gait(GaitName n) const { for (const auto& kv : gaits) if (kv.first == n) return &kv.second; return nullptr; }
};

// ============================================================ geometry.ts
enum Part { P_CHEST, P_HIPS, P_NECK, P_HEAD, P_EAR_L, P_EAR_R, P_TAIL0, P_TAIL1, P_TAIL2, P_TAIL3, P_ARM_UL, P_ARM_LL, P_ARM_UR, P_ARM_LR, P_THIGH_L, P_SHIN_L, P_FOOT_L, P_THIGH_R, P_SHIN_R, P_FOOT_R, P_COUNT };
inline const char* partName(int p) {
  static const char* n[] = {"chest", "hips", "neck", "head", "earL", "earR", "tail0", "tail1", "tail2", "tail3", "armUL", "armLL", "armUR", "armLR", "thighL", "shinL", "footL", "thighR", "shinR", "footR"};
  return n[p];
}
constexpr int TAIL_SEGS = 4;
struct PartGeometry { std::vector<float> positions, normals, colors; std::vector<uint32_t> indices; };
using CritterGeometry = std::array<PartGeometry, P_COUNT>;
using V3 = std::array<double, 3>;

constexpr int BODY_SEG = 14, BODY_RINGS = 10, HEAD_SEG = 12, HEAD_RINGS = 8, LATHE_SEG = 8, EAR_GRID[2] = {4, 6};
TUNE(double, BODY_REACH, 0.6); TUNE(double, HIP_TAPER, 0.18);
constexpr double SHOULDER[3] = {0.5, -0.35, 0.3}, HIP[3] = {0.55, -0.15, -0.3};
constexpr double NECK_BASE[2] = {0.35, 0.72}, TAIL_ROOT[2] = {0.4, -0.9};
TUNE(double, FRONT_STRAIGHT, 0.94); TUNE(double, HIND_STRAIGHT, 0.84); TUNE(double, TIP_ROOT, 0.45); TUNE(double, TIP_BUSH, 0.25);

struct Dims {
  double L = 0; V3 chest{}; double chestZ = 0; V3 hips{}; double hipsZ = 0; V3 neckAt{}; double neckLen = 0, neckR = 0, headR = 0; V3 earAt{}, shoulder{}, hip{};
  double armU = 0, armL = 0, thigh = 0, shin = 0, foot = 0; V3 tailAt{}; double tailSeg = 0, standY = 0, standPitch = 0, shoulderY = 0, hipY = 0;
};
// geometry.ts:62 dims
inline Dims dims(const CritterSpec& spec) {
  const double L = spec.length; const Build& b = spec.build;
  const V3 chest = {b.chestW * L, b.chestH * L, (b.chestLen / 2) * L};
  const V3 hips = {b.hipW * L, b.hipH * L, (b.hipLen / 2) * L};
  const double chestZ = chest[2] * BODY_REACH, hipsZ = -hips[2] * BODY_REACH;
  const V3 shoulder = {chest[0] * SHOULDER[0], chest[1] * SHOULDER[1], chestZ + chest[2] * SHOULDER[2]};
  const V3 hip = {hips[0] * HIP[0], hips[1] * HIP[1], hipsZ + hips[2] * HIP[2]};
  const double shoulderY = (b.armU + b.armL) * L * FRONT_STRAIGHT;
  const double hipY = (b.thigh + b.shin) * L * HIND_STRAIGHT + b.foot * L * jsSin(b.heel);
  const double A = shoulder[1] - hip[1], B = shoulder[2] - hip[2], R = jsHypot({A, B}), phi = jsAtan2(B, A);
  const double standPitch = jsAcos(std::max(-1.0, std::min(1.0, (shoulderY - hipY) / R))) - phi;
  const double c = jsCos(standPitch), s = jsSin(standPitch);
  const double standY = shoulderY - (shoulder[1] * c - shoulder[2] * s);
  const double headR = b.headR * L;
  Dims d;
  d.L = L; d.chest = chest; d.chestZ = chestZ; d.hips = hips; d.hipsZ = hipsZ;
  d.neckAt = {0, chest[1] * NECK_BASE[0], chestZ + chest[2] * NECK_BASE[1]};
  d.neckLen = b.neckLen * L; d.neckR = headR * b.neckW; d.headR = headR;
  d.earAt = {headR * jsSin(b.earSpread) * 0.8, headR * jsCos(b.earSpread) * 0.8, -headR * b.headLong * 0.15};
  d.shoulder = shoulder; d.hip = hip;
  d.armU = b.armU * L; d.armL = b.armL * L; d.thigh = b.thigh * L; d.shin = b.shin * L; d.foot = b.foot * L;
  d.tailAt = {0, hips[1] * TAIL_ROOT[0], hipsZ + hips[2] * TAIL_ROOT[1]};
  d.tailSeg = (b.tailLen * L) / TAIL_SEGS;
  d.standY = standY; d.standPitch = standPitch; d.shoulderY = shoulderY; d.hipY = hipY;
  return d;
}

namespace gm {
using birds::gm::ss; using birds::gm::mixc; using birds::gm::hash3; using birds::gm::shade;
struct Builder {
  std::vector<double> p, n, c; std::vector<uint32_t> i;
  uint32_t vert(double x, double y, double z, double nx, double ny, double nz, const RGB& col) {
    p.insert(p.end(), {x, y, z}); n.insert(n.end(), {nx, ny, nz}); c.insert(c.end(), {col[0], col[1], col[2], 1});
    return (uint32_t)(p.size() / 3 - 1);
  }
  void quad(uint32_t a, uint32_t b, uint32_t c2, uint32_t d) { i.insert(i.end(), {a, b, c2, a, c2, d}); }
  // geometry.ts:96 an ellipsoid, poles on ±z; `shape` scales the radius by direction; `col(pos, dir)` colours it
  void ellipsoid(const V3& c, const V3& r, int seg, int rings, const std::function<RGB(const V3&, const V3&)>& col, const std::function<double(const V3&)>& shape = nullptr) {
    const uint32_t base = (uint32_t)(p.size() / 3);
    for (int k = 0; k <= rings; k++) {
      const double th = ((double)k / rings) * M_PI;
      for (int j = 0; j <= seg; j++) {
        const double ph = ((double)j / seg) * M_PI * 2;
        const V3 u = {jsSin(th) * jsCos(ph), jsSin(th) * jsSin(ph), jsCos(th)};
        const double f = shape ? shape(u) : 1;
        const V3 q = {c[0] + u[0] * r[0] * f, c[1] + u[1] * r[1] * f, c[2] + u[2] * r[2] * f};
        const double nx = u[0] / r[0], ny = u[1] / r[1], nz = u[2] / r[2], nl = jsOr1(jsHypot({nx, ny, nz}));
        vert(q[0], q[1], q[2], nx / nl, ny / nl, nz / nl, col(q, u));
      }
    }
    for (int k = 0; k < rings; k++) for (int j = 0; j < seg; j++) {
      const uint32_t a = base + (uint32_t)(k * (seg + 1) + j), b = a + (uint32_t)seg + 1;
      quad(a, b, b + 1, a + 1);
    }
  }
  // geometry.ts:117 a lathed tube: stations (distance along, radius) down −y (axis 'y') or back along −z (axis 'z'), shifted sideways by bend(d)
  void lathe(const std::vector<std::array<double, 2>>& st, char axis, const std::function<RGB(double, const V3&)>& col, const std::function<double(double)>& bend = nullptr, int seg = LATHE_SEG) {
    const uint32_t base = (uint32_t)(p.size() / 3);
    const double d0 = st.front()[0], d1 = st.back()[0];
    for (const auto& dr : st) {
      const double d = dr[0], r = dr[1];
      const double t = (d - d0) / jsOr1(d1 - d0), o = bend ? bend(d) : 0;
      for (int j = 0; j <= seg; j++) {
        const double a = ((double)j / seg) * M_PI * 2, ca = jsCos(a), sa = jsSin(a);
        const V3 dir = axis == 'y' ? V3{ca, 0, sa} : V3{ca, sa, 0};
        const V3 pos = axis == 'y' ? V3{ca * r, -d, sa * r + o} : V3{ca * r, sa * r + o, -d};
        vert(pos[0], pos[1], pos[2], dir[0], dir[1], dir[2], col(t, dir));
      }
    }
    for (size_t k = 0; k + 1 < st.size(); k++) for (int j = 0; j < seg; j++) {
      const uint32_t a = base + (uint32_t)(k * (size_t)(seg + 1) + (size_t)j), b = a + (uint32_t)seg + 1;
      quad(a, a + 1, b + 1, b);
    }
  }
  // geometry.ts:134 a grid nu × nv; `pos(u, v)` places each vertex, `col(u, v)` colours it
  void grid(int nu, int nv, const std::function<V3(double, double)>& pos, const std::function<RGB(double, double)>& col, const V3& normal) {
    const uint32_t base = (uint32_t)(p.size() / 3);
    for (int a = 0; a <= nu; a++) for (int j = 0; j <= nv; j++) {
      const double u = (double)a / nu, v = (double)j / nv; const V3 q = pos(u, v);
      vert(q[0], q[1], q[2], normal[0], normal[1], normal[2], col(u, v));
    }
    for (int a = 0; a < nu; a++) for (int j = 0; j < nv; j++) {
      const uint32_t b = base + (uint32_t)(a * (nv + 1) + j);
      quad(b, b + (uint32_t)nv + 1, b + (uint32_t)nv + 2, b + 1);
    }
  }
  PartGeometry done() const {
    PartGeometry g;
    g.positions.assign(p.begin(), p.end()); g.normals.assign(n.begin(), n.end()); g.colors.assign(c.begin(), c.end()); g.indices = i;
    return g;
  }
};
/** smooth blobs in −1…1, a few per animal, for patches: a sum of sines, so their edges curve */
inline double blobs(double x, double y, double z, double seed) {
  return (jsSin(x * 1.7 + seed) * jsCos(z * 1.3 - seed * 0.7) + jsSin(y * 2.1 + z * 0.9 + seed * 1.3) + jsCos(x * 0.8 - y * 1.6 + seed * 2.1)) / 2.4;
}
}  // namespace gm

TUNE(double, MOTTLE, 0.05); TUNE(double, PATCH_EDGE, 0.1);
// geometry.ts:154 buildCritter
inline CritterGeometry buildCritter(const CritterSpec& spec) {
  using namespace gm;
  const Coat& C = spec.coat; const Dims D = dims(spec); const double L = D.L; const Build& b = spec.build;
  const double mot = spec.hasMottle ? spec.mottle : MOTTLE;
  auto H = [](const std::string& h, const std::string& fb) -> RGB { return hexRgb(h.empty() ? fb : h); };
  const RGB back = hexRgb(C.back), belly = hexRgb(C.belly), flank = !C.flank.empty() ? hexRgb(C.flank) : mixc(back, belly, 0.4);
  const RGB bib = H(C.bib, C.belly);
  const bool hasDorsal = !C.dorsal.empty(), hasStripes = !C.stripes.empty();
  const RGB dorsal = hasDorsal ? hexRgb(C.dorsal) : RGB{0, 0, 0}, stripes = hasStripes ? hexRgb(C.stripes) : RGB{0, 0, 0};
  const double sk = C.stripeK;
  struct Patch { RGB c; double k, seed; };
  std::vector<Patch> patches; { size_t i = 0; for (const auto& pk : C.patches) { patches.push_back({hexRgb(pk.first), pk.second, (double)i * 2.39 + 0.7}); i++; } }
  const double griz = C.grizzle;
  /** pattern space: metres scaled to the animal, so a kitten and a tom carry the same stripes */
  auto P = [L](const V3& p) -> V3 { return {p[0] / L * 6, p[1] / L * 6, p[2] / L * 6}; };
  auto fur = [&](const RGB& c, const V3& p, double k = 1) -> RGB {
    const V3 q = P(p);
    RGB o = c;
    for (const Patch& pt : patches) { const double th = 1 - pt.k * 2; o = mixc(o, pt.c, ss(th - PATCH_EDGE, th + PATCH_EDGE, blobs(q[0], q[1], q[2], pt.seed))); }
    const double g = griz != 0 ? 1 + griz * hash3(q[0] * 37, q[1] * 37, q[2] * 37) : 1;
    return shade(o, g * (1 + mot * k * hash3(q[0] * 60, q[1] * 60, q[2] * 60)));
  };
  /** tabby stripes: bands round the body, wobbling, strongest on the back and flanks */
  auto striped = [&](const RGB& c, const V3& p, double up, double along) -> RGB {
    if (!hasStripes) return c;
    const V3 q = P(p);
    const double band = jsSin(along * 2.6 + jsSin(q[0] * 2.2 + q[1] * 1.7) * 0.9 + jsSin(q[2] * 0.7) * 0.6);
    return mixc(c, stripes, sk * ss(0.25, 0.7, band) * ss(-0.55, 0.1, up));
  };

  // the body: back on top, flanks, belly underneath, a bib on the chest's front; a dark line down the spine
  auto bodyCol = [&](bool front) {
    return std::function<RGB(const V3&, const V3&)>([&, front](const V3& p, const V3& u) -> RGB {
      RGB c = mixc(back, flank, ss(0.6, 0.1, u[1]));
      c = mixc(c, belly, ss(-0.2, -0.65, u[1]));
      if (front) c = mixc(c, bib, ss(0.45, 0.85, u[2]) * ss(0.35, -0.2, u[1]));
      if (hasDorsal) c = mixc(c, dorsal, ss(0.8, 0.95, u[1]) * 0.85);
      c = striped(c, p, u[1], p[2] / L * 6);
      return fur(c, p);
    });
  };
  Builder chest, hips;
  chest.ellipsoid({0, 0, D.chestZ}, D.chest, BODY_SEG, BODY_RINGS, bodyCol(true));
  hips.ellipsoid({0, 0, D.hipsZ}, D.hips, BODY_SEG, BODY_RINGS, bodyCol(false), [](const V3& u) { return u[2] < 0 ? 1 + HIP_TAPER * u[2] : 1.0; });

  // the neck: back colour on top, bib below
  Builder neck;
  const RGB head = hexRgb(C.head), muzzle = H(C.muzzle, C.head);
  neck.ellipsoid({0, 0, 0.5}, {1, 1, 0.65}, 10, 6, [&](const V3& p, const V3& u) -> RGB {
    return fur(mixc(mixc(back, head, ss(0.3, 0.9, p[2])), bib, ss(0.1, -0.6, u[1])), {p[0] * L, p[1] * L, p[2] * L + D.neckAt[2]}, 0.6);
  });

  // the head: skull, a snout and nose, eyes (an eye ring), the muzzle's colour on the snout and the chin
  Builder hb; const double r = D.headR, hl = b.headLong;
  const bool hasEyeRing = !C.eyeRing.empty(); const RGB eyeRing = hasEyeRing ? hexRgb(C.eyeRing) : RGB{0, 0, 0};
  const V3 ec = [&] { const double a = b.eyeSide * M_PI / 2 * 0.9; return V3{jsSin(a), 0.32, jsCos(a)}; }();
  const double el = jsHypot({ec[0], ec[1], ec[2]});
  const V3 eyeDir = {ec[0] / el, ec[1] / el, ec[2] / el};
  hb.ellipsoid({0, 0, 0}, {r, r * 0.92, r * hl}, HEAD_SEG, HEAD_RINGS, [&](const V3& p, const V3& u) -> RGB {
    RGB c = mixc(head, muzzle, ss(-0.05, -0.55, u[1]) * ss(-0.3, 0.35, u[2]));
    if (hasEyeRing) {
      const double d = jsHypot({std::fabs(u[0]) - eyeDir[0], u[1] - eyeDir[1], u[2] - eyeDir[2]});
      c = mixc(c, eyeRing, 1 - ss(b.eyeR * 1.1, b.eyeR * 1.8, d));
    }
    return fur(c, p, 0.6);
  });
  const double sl = b.snoutLen * L, sr = b.snoutR * L, z0 = r * hl * 0.45, drop = b.snoutDrop * r;
  const std::vector<std::array<double, 2>> snoutSt = {{0, sr * 1.15}, {sl * 0.35, sr * 0.95}, {sl * 0.75, sr * 0.72}, {sl, sr * 0.5}, {sl * 1.04, 0}};
  {
    // a 'z' lathe runs back (−z): build it, then flip it forward
    Builder s;
    s.lathe(snoutSt, 'z', [&](double t, const V3& d) -> RGB { return fur(mixc(mixc(head, muzzle, ss(0.2, 0.7, t)), muzzle, ss(0.1, -0.6, d[1])), {d[0] * sr, d[1] * sr, t * sl}, 0.4); },
            [&](double dd) { return -drop * (dd / jsOr1(sl)) * (dd / jsOr1(sl)); });
    for (size_t k = 0; k < s.p.size(); k += 3) { s.p[k + 2] = -s.p[k + 2] + z0; s.n[k + 2] = -s.n[k + 2]; s.p[k + 1] -= r * 0.1; }
    // the flip turns the winding inside out
    for (size_t k = 0; k < s.i.size(); k += 3) std::swap(s.i[k], s.i[k + 1]);
    const uint32_t off = (uint32_t)(hb.p.size() / 3);
    hb.p.insert(hb.p.end(), s.p.begin(), s.p.end()); hb.n.insert(hb.n.end(), s.n.begin(), s.n.end()); hb.c.insert(hb.c.end(), s.c.begin(), s.c.end());
    for (uint32_t i2 : s.i) hb.i.push_back(i2 + off);
  }
  const RGB nose = hexRgb(C.nose); const double nr = std::max(sr * 0.42, L * 0.006);
  hb.ellipsoid({0, -r * 0.1 - drop + nr * 0.25, z0 + sl * 0.98}, {nr * 1.1, nr * 0.8, nr * 0.7}, 6, 4, [&](const V3&, const V3&) { return nose; });
  const RGB eye = hexRgb(C.eye), pupil = {0.03, 0.03, 0.03}; const double er = r * b.eyeR;
  for (double s : {1.0, -1.0}) {
    const V3 c = {eyeDir[0] * r * 0.88 * s, eyeDir[1] * r * 0.85, eyeDir[2] * r * hl * 0.88};
    hb.ellipsoid(c, {er, er, er}, 7, 5, [&, s](const V3&, const V3& u) { return u[0] * s * eyeDir[0] + u[2] * eyeDir[2] > 0.72 ? pupil : eye; });
  }

  // ears: an outer leaf in the ear's colour, an inner one inset and forward in its inner colour
  const RGB ear = hexRgb(C.ear), earIn = hexRgb(C.earInner); const bool hasEarTip = !C.earTip.empty(); const RGB earTip = hasEarTip ? hexRgb(C.earTip) : RGB{0, 0, 0};
  const double el2 = b.earLen * L, ew = b.earW * L, pt = b.earPoint;
  auto earB = [&]() {
    Builder B;
    auto w = [&](double v) { return ew * ((1 - pt) * std::sqrt(std::max(0.0, 1 - v * v)) * (1 - v * 0.25) + pt * (1 - v)); };
    auto cup = [&](double u, double v) { const double t = u * 2 - 1; return -(1 - t * t) * w(v) * 0.45; };
    B.grid(EAR_GRID[0], EAR_GRID[1], [&](double u, double v) { return V3{(u * 2 - 1) * w(v), v * el2, cup(u, v) - ew * 0.04}; },
           [&](double, double v) -> RGB { return hasEarTip ? mixc(ear, earTip, ss(0.55, 0.85, v)) : ear; }, {0, 0, -1});
    B.grid(EAR_GRID[0], EAR_GRID[1], [&](double u, double v) { return V3{(u * 2 - 1) * w(v) * 0.72, v * el2 * 0.88 + el2 * 0.04, cup(u, v) * 0.8}; }, [&](double, double) -> RGB { return earIn; }, {0, 0, 1});
    return B.done();
  };

  // the tail: four lathed segments, each a little longer than its share so they overlap at the joints
  const RGB tailC = hexRgb(C.tail), tipC = H(C.tailTip, C.tail); const bool hasUnder = !C.tailUnder.empty(); const RGB under = hasUnder ? hexRgb(C.tailUnder) : RGB{0, 0, 0};
  const double tr = b.tailR * L, bush = b.tailBush * L, tip = tr * TIP_ROOT + bush * TIP_BUSH;
  auto radius = [&](double t) { return t < b.tailFat ? tr + (bush - tr) * ss(0, 1, t / jsOr1(b.tailFat)) : bush + (tip - bush) * ss(0, 1, (t - b.tailFat) / jsOr1(1 - b.tailFat)); };
  std::vector<PartGeometry> tails;
  for (int k = 0; k < TAIL_SEGS; k++) {
    Builder B; const double seg = D.tailSeg; std::vector<std::array<double, 2>> st;
    const bool last = k == TAIL_SEGS - 1;
    for (int j = -1; j <= 5; j++) {
      const double f = (double)j / 4, d = f * seg, t = std::max(0.0, std::min(1.0, (k + f) / TAIL_SEGS));
      double rr = radius(t);
      if (j == -1) rr *= 0.6;
      if (last && j == 5) rr = 0;
      if (last && j == 4) rr *= 0.7;
      st.push_back({j == -1 ? -radius(t) * 0.5 : j == 5 ? (last ? seg + tip * 0.6 : seg + radius(t) * 0.5) : d, rr});
    }
    B.lathe(st, 'z', [&, k](double t, const V3& d) -> RGB {
      const double u = std::max(0.0, std::min(1.0, (k + t) / TAIL_SEGS));
      RGB c = mixc(tailC, tipC, ss(0.72, 0.9, u));
      if (hasUnder) c = mixc(c, under, ss(0.05, -0.6, d[1]));
      if (hasStripes) c = mixc(c, stripes, sk * ss(0.3, 0.7, jsSin(u * 22)) * ss(0.85, 0.7, u));
      if (hasDorsal) c = mixc(c, dorsal, ss(0.6, 0.95, d[1]) * 0.6 * (1 - u));
      return fur(c, {d[0] * tr, d[1] * tr, -u * 3 * L}, 0.8);
    }, [](double) { return 0.0; }, 9);
    tails.push_back(B.done());
  }

  // legs: the leg colour to the paws; thighs and upper arms take the flank's at the top
  const RGB legs = hexRgb(C.legs), paws = H(C.paws, C.legs);
  auto legCol = [&](const RGB& top, double from, double to) {
    return std::function<RGB(double, const V3&)>([&, top, from, to](double t, const V3& d) -> RGB {
      RGB c = mixc(top, legs, ss(0, 0.6, t));
      c = mixc(c, paws, ss(from, to, t));
      c = striped(c, {d[0] * L * 0.1, -t * L * 0.3, d[2] * L * 0.1}, 0, t * 6);
      return fur(c, {d[0] * 0.1, t * 0.4, d[2] * 0.1});
    });
  };
  const double armR = b.armR * L, pawR = b.pawR * L, thR = b.thighR * L;
  auto armU = [&]() { Builder B; B.lathe({{-armR * 0.6, armR * 0.4}, {0, armR}, {D.armU * 0.5, armR * 0.8}, {D.armU, armR * 0.58}}, 'y', legCol(flank, 2, 3)); return B.done(); };
  auto armL = [&]() {
    Builder B;
    B.lathe({{-armR * 0.2, armR * 0.55}, {D.armL * 0.5, armR * 0.5}, {D.armL - pawR * 1.2, pawR * 0.75}}, 'y', legCol(legs, 0.3, 0.9));
    B.ellipsoid({0, -D.armL + pawR * 0.62, pawR * 0.45}, {pawR, pawR * 0.62, pawR * 1.35}, 8, 5, [&](const V3&, const V3&) { return fur(paws, {0, -1, 0}, 0.5); });
    return B.done();
  };
  auto thigh = [&]() {
    Builder B;
    B.lathe({{-thR * 0.7, thR * 0.45}, {-thR * 0.2, thR}, {D.thigh * 0.45, thR * 0.85}, {D.thigh, thR * 0.42}}, 'y', legCol(flank, 2, 3), [&](double d) { return thR * 0.25 * jsSin(std::max(0.0, d) / D.thigh * M_PI); });
    return B.done();
  };
  auto shin = [&]() { Builder B; B.lathe({{-thR * 0.25, thR * 0.42}, {D.shin * 0.4, thR * 0.36}, {D.shin, thR * 0.26}}, 'y', legCol(legs, 0.6, 1)); return B.done(); };
  auto foot = [&]() {
    Builder B;
    B.lathe({{-thR * 0.2, thR * 0.26}, {D.foot * 0.6, pawR * 0.75}, {D.foot - pawR * 0.6, pawR * 0.8}}, 'y', legCol(paws, 0, 0.6));
    B.ellipsoid({0, -D.foot + pawR * 0.8, 0}, {pawR * 0.95, pawR * 1.1, pawR * 0.62}, 8, 5, [&](const V3&, const V3&) { return fur(paws, {0, -2, 0}, 0.5); });
    return B.done();
  };

  CritterGeometry g;
  g[P_CHEST] = chest.done(); g[P_HIPS] = hips.done(); g[P_NECK] = neck.done(); g[P_HEAD] = hb.done(); g[P_EAR_L] = earB(); g[P_EAR_R] = earB();
  g[P_TAIL0] = tails[0]; g[P_TAIL1] = tails[1]; g[P_TAIL2] = tails[2]; g[P_TAIL3] = tails[3];
  g[P_ARM_UL] = armU(); g[P_ARM_LL] = armL(); g[P_ARM_UR] = armU(); g[P_ARM_LR] = armL();
  g[P_THIGH_L] = thigh(); g[P_SHIN_L] = shin(); g[P_FOOT_L] = foot(); g[P_THIGH_R] = thigh(); g[P_SHIN_R] = shin(); g[P_FOOT_R] = foot();
  return g;
}

// ============================================================ pose.ts
struct Pose {
  double x = 0, y = 0, z = 0, heading = 0, surface = 0, spin = 0; GaitName gait = GaitName::walk; double phase = 0, stride = 0, move = 0, lift = 0, pitch = 0;
  double crouch = 0, sit = 0, up = 0, lie = 0, sniff = 0, look = 0, lookUp = 0, chew = 0, groom = 0, dig = 0, ears = 0, earTurn = 0, tailUp = 0, tailWave = 0, air = 0, clock = 0, size = 1;
};
TUNE(double, STRIDE_GROW, 0.45);
// pose.ts:90 the distance a cycle of this gait covers at v (m)
inline double strideFor(const CritterSpec& spec, GaitName gait, double v) {
  const Gait& g = *spec.gait(gait);
  return g.cycle * spec.length * std::pow(std::max(0.2, v / g.speed), STRIDE_GROW);
}
TUNE(double, CROUCH_DROP, 0.38); TUNE(double, SIT_HIPS, 1.1); TUNE(double, SIT_RUMP, 0.92); TUNE(double, SIT_HIP_Y, 0.6); TUNE(double, SIT_HOCK, 0.3); TUNE(double, UP_HIP_Y, 0.55); TUNE(double, SIT_NECK, 0.55); TUNE(double, SNIFF_Y, 0.65); TUNE(double, CHEW_NOD, 0.12); TUNE(double, CHEW_HZ, 5);
TUNE(double, EAR_PRICK, 0.3); TUNE(double, EAR_FLAT, 1.25); TUNE(double, EAR_SPLAY, 0.5); TUNE(double, TAIL_HZ, 1.4); TUNE(double, TAIL_LAG, 0.9); TUNE(double, TAIL_LIFT_STEP, 0.2);
TUNE(int, TAIL_LIFT_TRIES, 8);
constexpr double TOE_FWD = 0.85, SWING_FLEX = 0.55, HANDS[2] = {0.5, 0.42}, LEAP_FRONT[2] = {0.55, 0.7}, LEAP_HIND[2] = {0.45, -0.75}, DIG_REACH = 0.3, DIG_HZ = 6;
constexpr double LEGS_SIDE[4] = {-1, 1, -1, 1};
constexpr bool LEGS_FRONT[4] = {true, true, false, false};

namespace pz {
inline std::array<double, 2> dir(double a) { return {-jsCos(a), jsSin(a)}; }
inline double ang(double dy, double dz) { return jsAtan2(dz, -dy); }
struct IK { double a1, a2, ky, kz; };
/** two-bone IK in the side plane: the upper and lower angles (0 = straight down, + forward) to reach t from j; `bend` +1 puts the middle joint forward (a knee), −1 back (an elbow) */
inline IK ik(double jy, double jz, double ty, double tz, double a, double b, double bend) {
  const double dy = ty - jy, dz = tz - jz; double d0 = jsHypot({dy, dz}); d0 = d0 == 0 || std::isnan(d0) ? 1e-5 : d0;
  const double d = clamp(d0, std::fabs(a - b) * 1.02 + 1e-4, (a + b) * 0.999);
  const double base = ang(dy, dz);
  const double A = jsAcos(clamp((a * a + d * d - b * b) / (2 * a * d), -1, 1));
  double p1 = base + bend * A;
  auto kd = dir(p1); double ky = kd[0], kz = kd[1];
  // folded low (lying, sitting), a middle joint that would go into the ground bends the other way
  if (jy + ky * a < 0) { p1 = base - bend * A; kd = dir(p1); ky = kd[0]; kz = kd[1]; }
  const double Ky = jy + ky * a, Kz = jz + kz * a;
  const double Ty = jy + (dy / d0) * d, Tz = jz + (dz / d0) * d;
  return {p1, ang(Ty - Ky, Tz - Kz), Ky, Kz};
}
/** a segment hanging from (x, y, z) at angle a (0 down, + forward), in the root frame */
inline M4 seg(double a, double x, double y, double z, const M4& root) { return chain({rotX(-a), translate(x, y, z), root}); }
/** the matrix taking the unit tube (along +z, radius 1) from a to b, radius r */
inline M4 tube(double ax, double ay, double az, double bx, double by, double bz, double r) {
  double dx = bx - ax, dy = by - ay, dz = bz - az;
  double l = jsHypot({dx, dy, dz}); if (l == 0 || std::isnan(l)) l = 1e-4;
  dx /= l; dy /= l; dz /= l;
  double sx = dz, sz = -dx;
  const double sl = jsOr1(jsHypot({sx, sz}));
  sx /= sl; sz /= sl;
  const double ux = dy * sz, uy = dz * sx - dx * sz, uz = -dy * sx;
  M4 m;
  const double v[16] = {sx * r, 0, sz * r, 0, ux * r, uy * r, uz * r, 0, dx * l, dy * l, dz * l, 0, ax, ay, az, 1};
  for (int i = 0; i < 16; i++) m[(size_t)i] = (float)v[i];
  return m;
}
}  // namespace pz

// pose.ts:135 this pose's parts' matrices, in Part order, each into out[i] at `at * 16`
inline void writePose(const CritterSpec& spec, const Dims& d, const Pose& p, float* const out[P_COUNT], size_t at) {
  using namespace pz;
  const Build& b = spec.build; const double L = d.L;
  const M4 root = chain({scaleM(p.size, p.size, p.size), rotY(p.spin), rotX(p.surface), rotY(p.heading), translate(p.x, p.y, p.z)});
  const Gait* gp = spec.gait(p.gait); if (!gp) gp = &spec.gaits.front().second;
  const Gait& g = *gp;
  const double m = clamp(p.move, 0, 1);
  const double bounce = g.bounce * L * m * (0.5 + 0.5 * jsCos(TAU * g.bounces * (p.phase - g.bounceAt)));
  const double fl = jsCos(TAU * (p.phase - g.flexAt));
  const double flex = g.flex * m * fl, rock = g.rock * m * fl;
  const double sit = clamp(std::max(p.sit, p.up), 0, 1), up = clamp(p.up, 0, 1), lie = clamp(p.lie, 0, 1) * (1 - sit);
  const double stand = (1 - sit) * (1 - lie);

  // sniffing: if the neck cannot reach the ground the chest tips down to it (the forelegs bend under it by IK)
  const double neckTopY = d.standY + d.neckAt[1] - d.neckAt[2] * jsSin(d.standPitch);
  const double shortv = std::max(0.0, neckTopY - d.neckLen * 0.9 - d.headR * (SNIFF_Y + 0.6));
  const double sniffTip = p.sniff * jsAtan2(shortv, d.neckAt[2] - d.hip[2]) * stand;
  const double sitTip = sit * b.sitAngle + up * (b.upAngle - b.sitAngle);
  const double chestPitch = d.standPitch * stand + flex + rock + p.pitch + sniffTip - sitTip;
  const double hipsPitch = d.standPitch * stand - flex + rock + p.pitch - sitTip * SIT_HIPS * (1 - up * 0.6);

  // the waist's height: standing (crouched, bouncing), sitting (the hip joint near the ground), or lying (belly down)
  auto hj = [&](double pitch) { return d.hip[1] * jsCos(pitch) - d.hip[2] * jsSin(pitch); };
  const double yStand = d.standY * (1 - CROUCH_DROP * p.crouch) + bounce;
  // sitting rests on the rump (the hips' lowest point on the ground); up on the haunches stands on the hind feet
  const double ch = jsCos(hipsPitch), sh = jsSin(hipsPitch);
  const double rump = jsHypot({d.hips[1] * ch, d.hips[2] * sh}) * SIT_RUMP + d.hipsZ * sh;
  const double ySit = lerp(std::max(rump, d.thigh * SIT_HIP_Y - hj(hipsPitch)), (d.thigh + d.shin) * UP_HIP_Y + d.foot * jsSin(b.heel) * 0.5 - hj(hipsPitch), up);
  const double yLie = std::max(d.chest[1], d.hips[1]) * 0.92;
  const double wy = lerp(lerp(yStand, ySit, sit), yLie, lie) + p.lift;
  const M4 chestL = chain({rotX(chestPitch), translate(0, wy, 0)}), hipsL = chain({rotX(hipsPitch), translate(0, wy, 0)});
  const M4 chest = chain({chestL, root}), hips = chain({hipsL, root});

  // neck and head: the neck swings from its base on the chest; the head keeps nearly level whatever the body does
  const auto nb = apply(chestL, d.neckAt[0], d.neckAt[1], d.neckAt[2]);
  const double nx = nb[0], ny = nb[1], nz = nb[2];
  double na = b.neckUp + sitTip * SIT_NECK + p.lookUp * 0.5 - p.crouch * 0.25;
  const double sniffA = avatarkit::jsAsin(clamp((d.headR * SNIFF_Y - ny) / d.neckLen, -1, 1));
  na = lerp(na, sniffA, p.sniff);
  const double ny2 = p.look * 0.45;
  const double hx = nx + jsSin(ny2) * jsCos(na) * d.neckLen, hy = ny + jsSin(na) * d.neckLen, hz = nz + jsCos(ny2) * jsCos(na) * d.neckLen;
  const double nod = p.chew * CHEW_NOD * jsSin(p.clock * CHEW_HZ * TAU);
  const double headPitch = b.headPitch + p.sniff * 0.75 - p.lookUp + nod + p.groom * 0.35 + p.crouch * 0.1;
  const M4 headL = chain({rotX(headPitch), rotY(p.look), translate(hx, hy, hz)});
  const M4 head = chain({headL, root});
  const M4 neck = chain({tube(nx, ny, nz, hx, hy - d.headR * 0.1, hz - d.headR * b.headLong * 0.3, d.neckR), root});

  // ears
  const double earBack = b.earBack + (p.ears < 0 ? -p.ears * EAR_FLAT : -p.ears * EAR_PRICK);
  auto ear = [&](double side) {
    return chain({rotY(side * p.earTurn), rotZ(-side * b.earSpread * EAR_SPLAY * (1 + std::max(0.0, -p.ears) * 0.6)), rotX(-earBack), translate(side * d.earAt[0], d.earAt[1], d.earAt[2]), head});
  };

  // tail: four segments from the rump, carried, curled and swaying, each a beat behind the one before
  std::array<M4, TAIL_SEGS> tails;
  M4 prev = chain({translate(d.tailAt[0], d.tailAt[1], d.tailAt[2]), hipsL});
  const double clearY = b.tailBush * L * 0.6;
  for (int k = 0; k < TAIL_SEGS; k++) {
    const double sway = p.tailWave * jsSin(p.clock * TAIL_HZ * TAU - k * TAIL_LAG) * (0.35 + 0.3 * k);
    double lift = k == 0 ? b.tailCarry + p.tailUp + sitTip * b.tailSit : b.tailCurl;
    const M4 at = k == 0 ? prev : chain({translate(0, 0, -d.tailSeg), prev});
    M4 mk = chain({rotX(lift), rotY(sway), at});
    // a tail lies along the ground rather than through it
    for (int t = 0; t < TAIL_LIFT_TRIES && apply(mk, 0, 0, -d.tailSeg)[1] < clearY && apply(mk, 0, 0, 0)[1] >= clearY * 0.5; t++) {
      lift += TAIL_LIFT_STEP; mk = chain({rotX(lift), rotY(sway), at});
    }
    tails[(size_t)k] = chain({mk, root}); prev = mk;
  }

  // legs: where each foot is, then IK
  const double S = p.stride * m, duty = g.duty;
  std::vector<M4> legs;
  for (int i = 0; i < 4; i++) {
    const double side = LEGS_SIDE[i]; const bool front = LEGS_FRONT[i];
    const auto jp = apply(front ? chestL : hipsL, side * (front ? d.shoulder[0] : d.hip[0]), front ? d.shoulder[1] : d.hip[1], front ? d.shoulder[2] : d.hip[2]);
    const double jx = jp[0], jy = jp[1], jz = jp[2];
    // the foot's place in the cycle: stance slides it back, swing lifts it forward
    const double u = std::fmod(std::fmod(p.phase + g.phase[(size_t)i], 1.0) + 1, 1.0);
    double off, lift = 0, swing = 0;
    if (u < duty) off = S * duty * (0.5 - u / duty);
    else { const double w = (u - duty) / (1 - duty); off = S * duty * (-0.5 + w); swing = jsSin(w * M_PI); lift = swing * g.lift * m * (front ? d.armU + d.armL : d.thigh + d.shin); }
    if (!front) off += g.hindReach * S;
    const double len = front ? d.armU + d.armL : d.thigh + d.shin;
    double fy = lift, fz = jz + off;
    if (front) {
      // lying: forepaws out in front; sitting up: held to the chest; digging: scrabbling; grooming (right): to the face
      fz += lie * len * 0.55 + sit * (1 - up) * len * 0.12;
      const double hy0 = jy - len * HANDS[0], hz0 = jz + len * HANDS[1];
      fy = lerp(fy, hy0, up); fz = lerp(fz, hz0, up);
      if (p.dig > 0) {
        const double s = jsSin(p.clock * DIG_HZ * TAU + (side > 0 ? M_PI : 0));
        fz += s * DIG_REACH * len * p.dig; fy += std::max(0.0, s) * 0.15 * len * p.dig;
      }
      if (side > 0 && p.groom > 0) {
        const auto gq = apply(headL, 0, -d.headR * 0.9, d.headR * b.headLong * 0.6);
        fy = lerp(fy, gq[1], p.groom); fz = lerp(fz, gq[2] - d.headR * 0.5, p.groom);
      }
      fy = lerp(fy, jy - len * LEAP_FRONT[0], p.air); fz = lerp(fz, jz + len * LEAP_FRONT[1], p.air);
      const IK k = ik(jy, jz, fy, fz, d.armU, d.armL, -1);
      legs.push_back(seg(k.a1, jx, jy, jz, root)); legs.push_back(seg(k.a2, jx, k.ky, k.kz, root));
    } else {
      // the toe; the heel behind it at the foot's angle (flat on the ground sitting or lying, flexed in swing)
      const double fold = std::max(sit * (1 - up), lie);
      double heel = lerp(b.heel, 0.05, std::max(sit * (1 - up * 0.7), lie)) + swing * SWING_FLEX * m;
      fz += d.foot * jsCos(b.heel) * TOE_FWD;
      fz = lerp(fz, jz + d.thigh * SIT_HOCK + d.foot, fold);
      fy = lerp(fy, jy - (d.thigh + d.shin) * LEAP_HIND[0], p.air); fz = lerp(fz, jz + len * LEAP_HIND[1], p.air);
      heel = lerp(heel, 1.3, p.air);
      const double heY = fy + d.foot * jsSin(heel), heZ = fz - d.foot * jsCos(heel);
      const IK k = ik(jy, jz, heY, heZ, d.thigh, d.shin, 1);
      // the shin ends where IK could reach; the foot runs from there to the toe
      const auto e = dir(k.a2); const double Hy = k.ky + e[0] * d.shin, Hz = k.kz + e[1] * d.shin;
      legs.push_back(seg(k.a1, jx, jy, jz, root)); legs.push_back(seg(k.a2, jx, k.ky, k.kz, root)); legs.push_back(seg(ang(fy - Hy, fz - Hz), jx, Hy, Hz, root));
    }
  }
  // legs: armUL, armLL, armUR, armLR, thighL, shinL, footL, thighR, shinR, footR
  const M4* mats[P_COUNT] = {&chest, &hips, &neck, &head, nullptr, nullptr, &tails[0], &tails[1], &tails[2], &tails[3], &legs[0], &legs[1], &legs[2], &legs[3], &legs[4], &legs[5], &legs[6], &legs[7], &legs[8], &legs[9]};
  const M4 earL = ear(-1), earR = ear(1);
  mats[P_EAR_L] = &earL; mats[P_EAR_R] = &earR;
  for (int i = 0; i < P_COUNT; i++) std::copy(mats[i]->begin(), mats[i]->end(), out[i] + at * 16);
}
inline Pose restPose() { return Pose(); }

// ============================================================ behaviour.ts
struct CTree { double x = 0, z = 0, y = 0, height = 0, r = 0; };   // y: ground at its foot; r: trunk radius
struct CritterWorld {
  /** the height an animal could stand at, or nullopt where it will not go (water, a roadway, inside a building) */
  std::function<std::optional<double>(double, double)> ground;
  /** a tree within r of (x, z), nearest first, or nullopt; an empty function is the TS's absent `tree?` */
  std::function<std::optional<CTree>(double, double, double)> tree;
};
constexpr double FLUSH_REF = 5, FLUSH_MIN = 0.4, FLUSH_MAX = 1.6, TOUCH = 1.2, ALARM_REACH = 1.5, ALARM_LAG = 0.5, TREE_R = 25, CLIMB_SHARE = 0.4, CLIMB_H[2] = {1.8, 5}, CLIMB_V = 2.4, DESCEND_V = 1.1;
constexpr double MOUNT_T = 0.18, TURN_T = 0.35, PERCH_T[2] = {4, 12}, ARRIVE = 0.12, DASH[2] = {1, 4.5}, JINK = 0.7, JINK_HZ = 1.6;
constexpr double POUNCE_WAIT[2] = {1.2, 3}, POUNCE_LEN[2] = {0.8, 1.5}, POUNCE_H = 0.65, POUNCE_T = 0.8, POUNCE_DIG = 1.5, TAIL_STREAM = 1.1, LOOK_RATE = 0.5, LOOK_MAX = 0.9, BOLD_SHARE = 0.55, BOLD_TOUCH = 1.6;
inline double easeOf(Family f) { return f == Family::squirrel ? 12 : f == Family::rabbit ? 8 : f == Family::canid ? 4 : 3; }
inline double accelOf(Family f) { return f == Family::squirrel ? 14 : f == Family::rabbit ? 10 : f == Family::canid ? 3 : 4; }

enum class State { wander, dash, graze, sniff, sitUp, eat, dig, sit, lie, groom, look, pounce, climb, flee, freeze, watch, toTree, mount, up, perch, turn, down, dismount };
/** the postures a state asks for; anything left out eases back to 0 */
struct Want { double sit = 0, up = 0, lie = 0, crouch = 0, sniff = 0, groom = 0, dig = 0, chew = 0, ears = 0, tailUp = 0, tailWave = 0, lookUp = 0, earTurn = 0; };
struct Critter {
  const CritterSpec* spec = nullptr; Pose pose; std::array<double, 3> tint{1, 1, 1}; State state = State::look;
  double t = 0, dur = 0, tx = 0, tz = 0, v = 0; Want want; double lookTo = 0;
  std::optional<CTree> tree; double climbTo = 0, around = 0, alarm = -1, ax = 0, az = 0, fx = 0, fz = 0, fy = 0; bool bold = false; double flick = 0;
};

class Group {
 public:
  std::vector<Critter> critters;
  const CritterSpec* spec; double x, z;
  /** `variants`: coats and their weights, an animal each (a cat colony's tabbies, blacks and calicos); else all `spec`. count < 0 = the habits' group size */
  Group(const CritterSpec* spec_, double x_, double z_, double seed, CritterWorld world, int count = -1, std::vector<std::pair<const CritterSpec*, double>> variants = {})
      : spec(spec_), x(x_), z(z_), rnd_(seed), world_(std::move(world)), variants_(std::move(variants)) {
    const double lo = spec->habits.group[0], hi = spec->habits.group[1];
    const int n = count >= 0 ? count : (int)jsRound(lo + rnd_() * (hi - lo));
    for (int i = 0; i < n; i++) critters.push_back(spawn());
  }
  /** behaviour.ts:162 */
  void update(double dt, const std::vector<Threat>& threats) {
    dt = std::min(dt, 0.1);
    for (Critter& c : critters) {
      const Habits& h = c.spec->habits; Pose& p = c.pose;
      p.clock += dt; c.t += dt;
      // the nearest threat, and how near it is against this one's flush distance
      const Threat* near = nullptr; double nd = INFINITY;
      for (const Threat& t : threats) { const double d = jsHypot({t.x - p.x, t.z - p.z}); if (d < nd) { nd = d; near = &t; } }
      const double reach = near ? h.flush * clamp(near->speed / FLUSH_REF, FLUSH_MIN, FLUSH_MAX) : 0;
      const bool aloft = c.state == State::toTree || c.state == State::mount || c.state == State::up || c.state == State::perch || c.state == State::turn || c.state == State::down || c.state == State::dismount;
      if (near && !aloft && c.state != State::flee) {
        const bool scared = c.bold ? nd < BOLD_TOUCH : (nd < reach || nd < TOUCH);
        if (scared) {
          flee(c, near->x, near->z, nd < reach * 0.5);
          for (Critter& o : critters) if (&o != &c && o.alarm < 0 && jsHypot({o.pose.x - p.x, o.pose.z - p.z}) < h.range * ALARM_REACH) {
            o.alarm = rnd_() * ALARM_LAG; o.ax = near->x; o.az = near->z;
          }
        } else if (nd < reach * h.wary && c.state != State::watch && c.state != State::freeze) set(c, State::watch, 2);
      }
      if (c.alarm >= 0 && !aloft && c.state != State::flee) { c.alarm -= dt; if (c.alarm < 0 && !c.bold) flee(c, c.ax, c.az, false); }
      act(c, dt, near, nd, reach);
      ease(c, dt);
    }
  }

 private:
  Rng rnd_; CritterWorld world_; std::vector<std::pair<const CritterSpec*, double>> variants_;
  double between(const double (&r)[2]) { return between(r[0], r[1]); }
  double between(double a, double b) { return a + rnd_() * (b - a); }
  // behaviour.ts:104
  Critter spawn() {
    const CritterSpec* sp = spec;
    if (!variants_.empty()) {
      double sum = 0; for (const auto& kv : variants_) sum += kv.second;
      double w = rnd_() * sum;
      for (const auto& kv : variants_) { w -= kv.second; if (w <= 0) { sp = kv.first; break; } }
    }
    const double t = sp->tint;
    const double lum = 1 + (rnd_() - 0.5) * 2 * t;
    std::array<double, 3> tint;
    for (int i = 0; i < 3; i++) tint[(size_t)i] = lum * (1 + (rnd_() - 0.5) * t * 0.4);
    Pose pose = restPose();
    pose.heading = rnd_() * M_PI * 2;
    pose.gait = sp->habits.slow;
    double sx, sy, sz;
    if (const auto s = spot()) { sx = (*s)[0]; sy = (*s)[1]; sz = (*s)[2]; } else { sx = x; const auto gnd = world_.ground(x, z); sy = gnd ? *gnd : 0; sz = z; }
    pose.x = sx; pose.y = sy; pose.z = sz;
    Critter c;
    c.spec = sp; c.pose = pose; c.tint = tint; c.state = State::look; c.t = 0; c.dur = rnd_() * 2; c.tx = sx; c.tz = sz;
    c.bold = sp->habits.family == Family::cat && rnd_() < BOLD_SHARE;
    next(c);
    c.t = rnd_() * c.dur;
    return c;
  }
  /** a standable spot within the group's range */
  std::optional<std::array<double, 3>> spot(double cx, double cz, double r) {
    for (int k = 0; k < 8; k++) {
      const double a = rnd_() * M_PI * 2, d = std::sqrt(rnd_()) * r;
      const double px = cx + jsCos(a) * d, pz = cz + jsSin(a) * d; const auto py = world_.ground(px, pz);
      if (py) return std::array<double, 3>{px, *py, pz};
    }
    return std::nullopt;
  }
  std::optional<std::array<double, 3>> spot() { return spot(x, z, spec->habits.range); }
  void set(Critter& c, State state, double dur) { c.state = state; c.t = 0; c.dur = dur; }
  /** pick the next activity by the habit weights */
  void next(Critter& c) {
    const Habits& h = c.spec->habits;
    std::vector<std::pair<Activity, double>> acts;
    for (const auto& kv : h.activities) if (kv.first != Activity::climb || (bool)world_.tree) acts.push_back(kv);
    double sum = 0; for (const auto& kv : acts) sum += kv.second;
    double w = rnd_() * sum;
    Activity act = acts.empty() ? Activity::look : acts[0].first;
    for (const auto& kv : acts) { w -= kv.second; if (w <= 0) { act = kv.first; break; } }
    set(c, (State)(int)act, between(h.bout));
    Pose& p = c.pose;
    if (act == Activity::wander || act == Activity::sniff || act == Activity::dash) {
      const bool back = jsHypot({p.x - x, p.z - z}) > h.range * 0.8;
      std::optional<std::array<double, 3>> s;   // x, _, z
      if (act == Activity::dash) { const double a = p.heading + (rnd_() - 0.5) * 2.4, d = between(DASH); s = std::array<double, 3>{p.x + jsSin(a) * d, 0, p.z + jsCos(a) * d}; }
      else if (back) s = spot(x, z, h.range * 0.5);
      else s = spot(p.x, p.z, std::min(h.range, act == Activity::sniff ? 5.0 : 9.0));
      if (s) { c.tx = (*s)[0]; c.tz = (*s)[2]; } else set(c, State::look, 2);
    } else if (act == Activity::climb) {
      std::optional<CTree> t; if (world_.tree) t = world_.tree(p.x, p.z, TREE_R);
      if (t) toTree(c, *t); else set(c, State::sitUp, 3);
    } else if (act == Activity::pounce) {
      const double a = p.heading + (rnd_() - 0.5) * 1.2, d = between(POUNCE_LEN);
      c.fx = p.x + jsSin(a) * d; c.fz = p.z + jsCos(a) * d; c.fy = between(POUNCE_WAIT);
      if (!world_.ground(c.fx, c.fz)) set(c, State::look, 2);
    }
  }
  void toTree(Critter& c, const CTree& t) {
    const double a = jsAtan2(c.pose.x - t.x, c.pose.z - t.z);
    c.tree = t; c.around = a;
    c.tx = t.x + jsSin(a) * (t.r + 0.02); c.tz = t.z + jsCos(a) * (t.r + 0.02);
    c.climbTo = clamp(t.height * CLIMB_SHARE, CLIMB_H[0], CLIMB_H[1]) * (0.7 + rnd_() * 0.3);
    set(c, State::toTree, 30);
  }
  /** set it off, away from (fx, fz) */
  void flee(Critter& c, double fx, double fz, bool close) {
    const Habits& h = c.spec->habits; Pose& p = c.pose;
    if (h.family == Family::squirrel) {
      std::optional<CTree> t; if (world_.tree) t = world_.tree(p.x, p.z, TREE_R);
      if (t) { toTree(c, *t); return; }
    }
    const double away = jsAtan2(p.x - fx, p.z - fz);
    for (int k = 0; k < 6; k++) {
      const double a = away + (rnd_() - 0.5) * (k + 1) * 0.5, d = between(h.flee);
      const double px = p.x + jsSin(a) * d, pz = p.z + jsCos(a) * d;
      if (world_.ground(px, pz)) { c.tx = px; c.tz = pz; c.fx = close ? 1 : 0; set(c, State::flee, 20); return; }
    }
    set(c, State::watch, 3);
  }
  /** move toward (tx, tz) at `speed` in `gait`; true once there (or blocked) */
  bool go(Critter& c, double dt, double speed, GaitName gait) { return go(c, dt, speed, gait, c.tx, c.tz); }
  bool go(Critter& c, double dt, double speed, GaitName gait, double tx, double tz) {
    Pose& p = c.pose; const Habits& h = c.spec->habits;
    const double dx = tx - p.x, dz = tz - p.z, d = jsHypot({dx, dz});
    if (d < ARRIVE) { stand(c, dt); return true; }
    const double turn = angleTo(p.heading, jsAtan2(dx, dz));
    p.heading += clamp(turn, -h.turn * dt, h.turn * dt);
    const double want = std::fabs(turn) > 1.2 ? speed * 0.3 : speed * std::min(1.0, d / 0.5 + 0.3);
    c.v += (want - c.v) * std::min(1.0, dt * accelOf(h.family));
    stride(c, dt, gait);
    const double step = std::min(d, c.v * dt), nx = p.x + jsSin(p.heading) * step, nz = p.z + jsCos(p.heading) * step;
    const auto ny = world_.ground(nx, nz);
    if (!ny) { stand(c, dt); return true; }
    p.x = nx; p.z = nz; p.y = *ny;
    return false;
  }
  /** the legs keep pace with c.v in this gait */
  void stride(Critter& c, double dt, GaitName gait) {
    Pose& p = c.pose;
    if (!c.spec->gait(gait)) gait = c.spec->habits.slow;
    p.gait = gait;
    p.stride = strideFor(*c.spec, gait, std::max(0.05, c.v));
    p.phase = std::fmod(p.phase + (c.v * dt) / p.stride, 1.0);
    p.move = std::min(1.0, p.move + dt * 6);
  }
  void stand(Critter& c, double dt) {
    Pose& p = c.pose;
    c.v = 0;
    p.move = std::max(0.0, p.move - dt * 5);
    if (p.move > 0) p.phase = std::fmod(p.phase + dt * 0.8, 1.0);
  }
  void lookAbout(Critter& c, double dt, double rate = LOOK_RATE) {
    if (rnd_() < rate * dt) c.lookTo = (rnd_() - 0.5) * 2 * LOOK_MAX;
  }
  GaitName gaitFor(const Critter& c, double v) {
    const Habits& h = c.spec->habits;
    return v <= (h.slowSpeed + h.quickSpeed) / 2 ? h.slow : v <= (h.quickSpeed + h.runSpeed) / 2 ? h.quick : h.run;
  }
  // behaviour.ts:259
  void act(Critter& c, double dt, const Threat* near, double nd, double reach) {
    const Habits& h = c.spec->habits; Pose& p = c.pose; const Family fam = h.family;
    c.want = Want(); Want& w = c.want;
    auto done = [&]() { next(c); };
    switch (c.state) {
      case State::wander: {
        const double v = fam == Family::canid && c.dur > 6 ? h.quickSpeed : h.slowSpeed;
        if (fam == Family::cat) w.tailUp = 0.9;
        lookAbout(c, dt, 0.2);
        if (go(c, dt, v, gaitFor(c, v)) || c.t > c.dur * 2) done();
        break;
      }
      case State::dash: {
        w.tailUp = 0.3;
        if (go(c, dt, h.quickSpeed, h.quick)) { const bool sitUp = rnd_() < 0.5; set(c, sitUp ? State::sitUp : State::look, between(0.6, 2.5)); }
        break;
      }
      case State::sniff: {
        w.sniff = 1; w.ears = 0.3;
        if (go(c, dt, h.slowSpeed * 0.55, h.slow) || c.t > c.dur) done();
        break;
      }
      case State::graze: {
        stand(c, dt);
        w.sniff = 0.85; w.chew = 1;
        w.earTurn = jsSin(p.clock * 0.7) * 0.3;
        // a hop on now and then
        if (rnd_() < dt * 0.25) { const double a = p.heading + (rnd_() - 0.5) * 1.5; c.tx = p.x + jsSin(a) * 0.4; c.tz = p.z + jsCos(a) * 0.4; c.fx = 1; }
        if (c.fx == 1 && go(c, dt, h.slowSpeed, h.slow)) c.fx = 0;
        if (c.t > c.dur) done();
        break;
      }
      case State::sitUp: case State::eat: {
        stand(c, dt);
        w.up = fam == Family::squirrel || fam == Family::rabbit ? 1 : 0; w.sit = 1; w.ears = 1;
        if (c.state == State::eat) { w.chew = 1; w.lookUp = -0.35; } else lookAbout(c, dt, 1);
        if (c.t > c.dur) done();
        break;
      }
      case State::dig: {
        stand(c, dt);
        w.sniff = 0.7; w.dig = 1; w.tailUp = 0.2;
        if (c.t > c.dur) done();
        break;
      }
      case State::sit: {
        stand(c, dt);
        w.sit = 1; w.tailUp = fam == Family::cat ? -0.3 : 0; w.tailWave = fam == Family::cat ? 0.25 : 0;
        lookAbout(c, dt, 0.3);
        if (c.t > c.dur) done();
        break;
      }
      case State::lie: {
        stand(c, dt);
        w.lie = 1; w.lookUp = -0.15; w.tailWave = fam == Family::cat ? 0.12 : 0;
        lookAbout(c, dt, 0.15);
        if (c.t > c.dur * 1.5) done();
        break;
      }
      case State::groom: {
        stand(c, dt);
        w.sit = 1; w.groom = 0.75 + 0.25 * jsSin(p.clock * 4); c.lookTo = 0.15;
        if (fam == Family::rabbit) { w.groom = 0; w.up = 0.6; w.lookUp = -0.5; }
        if (c.t > c.dur) done();
        break;
      }
      case State::look: {
        stand(c, dt);
        w.ears = 0.6;
        lookAbout(c, dt, 0.9);
        if (c.t > c.dur) done();
        break;
      }
      case State::pounce: {
        // still, ears on a spot ahead; then up and over, front paws first; then nose in the grass
        const double lunge = c.fy, a = jsAtan2(c.fx - p.x, c.fz - p.z);
        if (c.t < lunge) {
          stand(c, dt);
          p.heading += clamp(angleTo(p.heading, a), -2 * dt, 2 * dt);
          w.ears = 1; w.crouch = 0.25; w.lookUp = -0.45; w.sniff = 0.1; c.lookTo = 0.25 * jsSin(c.t * 2);
          c.ax = p.x; c.az = p.z;
        } else if (c.t < lunge + POUNCE_T) {
          const double u = (c.t - lunge) / POUNCE_T;
          p.x = lerp(c.ax, c.fx, u); p.z = lerp(c.az, c.fz, u);
          { const auto gy = world_.ground(p.x, p.z); p.y = gy ? *gy : p.y; }
          p.lift = POUNCE_H * 4 * u * (1 - u); p.pitch = lerp(-0.7, 1.1, u); p.air = jsSin(u * M_PI);
          w.ears = 1; w.tailUp = 0.4;
        } else {
          p.lift = 0; p.pitch *= std::max(0.0, 1 - dt * 6); p.air = 0;
          w.sniff = 1; w.crouch = 0.4; w.dig = c.t < lunge + POUNCE_T + 0.6 ? 0.8 : 0;
          if (c.t > lunge + POUNCE_T + POUNCE_DIG) { p.pitch = 0; done(); }
        }
        break;
      }
      case State::watch: case State::freeze: {
        stand(c, dt);
        const bool frozen = c.state == State::freeze;
        if (near) c.lookTo = clamp(angleTo(p.heading, jsAtan2(near->x - p.x, near->z - p.z)), -1.3, 1.3);
        if (frozen) { w.crouch = 1; w.ears = -0.7; } else {
          w.ears = 1;
          if (fam == Family::squirrel || fam == Family::rabbit) { w.up = 1; w.sit = 1; }
          else if (fam == Family::cat || c.t > 2) w.sit = 1;
        }
        const bool gone = !near || nd > reach * h.wary * 1.2;
        if (c.t > c.dur && gone) done();
        break;
      }
      case State::flee: {
        const double run = fam == Family::canid ? (c.fx == 1 ? h.runSpeed : h.quickSpeed) : fam == Family::cat ? (c.bold ? h.slowSpeed * 1.6 : h.runSpeed * 0.7) : h.runSpeed;
        if (fam == Family::rabbit) {
          // the zig-zag: aim off the line to the target by a swinging angle
          const double base = jsAtan2(c.tx - p.x, c.tz - p.z), d = jsHypot({c.tx - p.x, c.tz - p.z}), j = base + JINK * jsSign(jsSin(c.t * JINK_HZ * M_PI * 2));
          w.ears = -0.8; w.tailUp = 0.6;
          if (go(c, dt, run, h.run, p.x + jsSin(j) * std::min(d, 2.0), p.z + jsCos(j) * std::min(d, 2.0)) || d < 0.6) set(c, State::freeze, between(3, 8));
          break;
        }
        if (fam == Family::canid && near) { c.lookTo = clamp(angleTo(p.heading, jsAtan2(near->x - p.x, near->z - p.z)), -1.1, 1.1); w.tailUp = -0.25; }
        if (fam == Family::cat) { w.crouch = 0.45; w.ears = -0.5; }
        if (fam == Family::squirrel) w.tailUp = -TAIL_STREAM;
        if (go(c, dt, run, gaitFor(c, run))) set(c, State::watch, between(2, 5));
        break;
      }
      // up a tree: run to the trunk, onto it, up it, cling there; turn round, down head first, off at the bottom
      case State::toTree: {
        w.tailUp = -TAIL_STREAM * 0.7;
        if (go(c, dt, near && nd < reach * 2 ? h.runSpeed : h.quickSpeed, h.quick)) {
          const CTree& t = *c.tree;
          p.heading = jsAtan2(t.x - p.x, t.z - p.z); p.x = c.tx; p.z = c.tz; p.y = t.y;
          set(c, State::mount, MOUNT_T);
        }
        break;
      }
      case State::mount: {
        p.surface = -M_PI / 2 * clamp(c.t / MOUNT_T, 0, 1);
        if (c.t >= MOUNT_T) { p.surface = -M_PI / 2; set(c, State::up, 20); }
        break;
      }
      case State::up: {
        c.v += (CLIMB_V - c.v) * std::min(1.0, dt * accelOf(Family::squirrel));
        stride(c, dt, h.quick);
        p.y += c.v * dt;
        w.tailUp = -0.6;
        if (p.y - c.tree->y >= c.climbTo) set(c, State::perch, between(PERCH_T));
        break;
      }
      case State::perch: {
        stand(c, dt);
        w.ears = 1; w.tailUp = -0.2;
        if (near) c.lookTo = clamp(angleTo(p.heading + M_PI, jsAtan2(near->x - p.x, near->z - p.z)), -1, 1);
        if (near && nd < reach * h.wary) c.t = std::min(c.t, 0.0);
        if (c.t > c.dur) set(c, State::turn, TURN_T);
        break;
      }
      case State::turn: {
        p.spin = M_PI * clamp(c.t / TURN_T, 0, 1);
        if (c.t >= TURN_T) {
          // nose down on the trunk is the same frame as tipped the other way, facing away from it
          p.spin = 0; p.surface = M_PI / 2; p.heading += M_PI;
          set(c, State::down, 20);
        }
        break;
      }
      case State::down: {
        c.v += (DESCEND_V - c.v) * std::min(1.0, dt * accelOf(Family::squirrel));
        stride(c, dt, h.slow);
        p.y -= c.v * dt;
        w.tailUp = 0.3;
        if (p.y <= c.tree->y + 0.02) { p.y = c.tree->y; set(c, State::dismount, MOUNT_T * 1.5); }
        break;
      }
      case State::dismount: {
        stand(c, dt);
        p.surface = M_PI / 2 * (1 - clamp(c.t / (MOUNT_T * 1.5), 0, 1));
        // step clear of the trunk as it levels out
        const CTree t = *c.tree; const double out = t.r + 0.02 + c.spec->length * 0.6 * clamp(c.t / (MOUNT_T * 1.5), 0, 1);
        p.x = t.x + jsSin(c.around) * out; p.z = t.z + jsCos(c.around) * out;
        if (c.t >= MOUNT_T * 1.5) {
          p.surface = 0; c.tree.reset(); set(c, State::dash, 3);
          const double a = c.around + (rnd_() - 0.5); c.tx = p.x + jsSin(a) * 2; c.tz = p.z + jsCos(a) * 2;
        }
        break;
      }
      default: break;
    }
    // squirrels flick their tails, more so watching
    if (fam == Family::squirrel && c.state != State::flee && c.state != State::toTree) {
      const double rate = h.flick * (c.state == State::watch || c.state == State::perch ? 4 : 1);
      if (c.flick <= 0 && rnd_() < rate * dt) c.flick = 0.35;
      if (c.flick > 0) { c.flick -= dt; w.tailUp = w.tailUp + jsSin((0.35 - c.flick) / 0.35 * M_PI * 2) * 0.5; }
    }
    // the ears twitch now and then
    if (rnd_() < dt * 0.3) w.earTurn = w.earTurn + (rnd_() - 0.5) * 0.6;
  }
  void ease(Critter& c, double dt) {
    Pose& p = c.pose; const double k = std::min(1.0, dt * easeOf(c.spec->habits.family));
    const Want& w = c.want;
    p.sit += (w.sit - p.sit) * k; p.up += (w.up - p.up) * k; p.lie += (w.lie - p.lie) * k; p.crouch += (w.crouch - p.crouch) * k; p.sniff += (w.sniff - p.sniff) * k;
    p.groom += (w.groom - p.groom) * k; p.dig += (w.dig - p.dig) * k; p.chew += (w.chew - p.chew) * k; p.ears += (w.ears - p.ears) * k; p.tailUp += (w.tailUp - p.tailUp) * k;
    p.tailWave += (w.tailWave - p.tailWave) * k; p.lookUp += (w.lookUp - p.lookUp) * k; p.earTurn += (w.earTurn - p.earTurn) * k;
    p.look += (c.lookTo - p.look) * std::min(1.0, dt * 6);
  }
};

// ============================================================ draw.ts (the bookkeeping: each species' per-part matrices and colours, written every frame)
TUNE(int, START_CAP, 8);
struct Kind { const CritterSpec* spec = nullptr; Dims dims; std::vector<float> mats[P_COUNT]; std::vector<float> colors; int cap = 0; int n = 0; };
class Drawer {
 public:
  int drawn = 0;
  /** draw these groups' animals (only those `show` keeps, when given), and nothing else; `maxDraw` caps the total (mobile) */
  void draw(const std::vector<Group*>& groups, const std::function<double(double, double)>& show = nullptr, int maxDraw = 1 << 30) {
    for (auto& kv : kinds_) kv.second.n = 0;
    drawn = 0;
    for (Group* f : groups) for (Critter& b : f->critters) {
      if (drawn >= maxDraw) return;
      Kind& k = kind(*b.spec);
      const double size = show ? show(b.pose.x, b.pose.z) : 1;
      if (size <= 0) continue;
      if (k.n >= k.cap) grow(k, k.cap * 2);
      b.pose.size = size;
      float* o[P_COUNT]; for (int i = 0; i < P_COUNT; i++) o[i] = k.mats[i].data();
      writePose(*b.spec, k.dims, b.pose, o, (size_t)k.n);
      k.colors[(size_t)k.n * 4] = (float)b.tint[0]; k.colors[(size_t)k.n * 4 + 1] = (float)b.tint[1]; k.colors[(size_t)k.n * 4 + 2] = (float)b.tint[2]; k.colors[(size_t)k.n * 4 + 3] = 1;
      k.n++; drawn++;
    }
  }
  const std::map<std::string, Kind>& kinds() const { return kinds_; }
 private:
  std::map<std::string, Kind> kinds_;
  Kind& kind(const CritterSpec& spec) {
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

// ============================================================ render/critters.ts
inline const CritterSpec* preset(const std::string& key);   // defined in critters_presets.hpp (generated)
inline const std::vector<std::pair<std::string, double>>& catCoats();   // likewise
enum class Site { street, park, forest, scrub };
TUNE(double, CELL, 140);
constexpr double CHANCE[4] = {0.35, 0.65, 0.85, 0.75};
constexpr int GROUPS_LO[4] = {1, 1, 1, 1}, GROUPS_HI[4] = {2, 3, 3, 2};
TUNE(double, ACTIVE, 130); TUNE(double, FORGET, 380); TUNE(double, DRAW, 75); TUNE(double, GROW, 10); TUNE(double, MIN_WALK, 1.6); TUNE(double, KERB, 0.3); TUNE(double, WALL, 0.3); TUNE(double, ROAD_CLEAR, 3); TUNE(double, SQUIRREL_TREE, 35); TUNE(double, SQUIRREL_BARE, 0.35); TUNE(double, TRUNK_R, 0.12); TUNE(double, TRUNK_K, 0.012);
TUNE(double, WORLD_PAD, 10); TUNE(double, BRIDGE_OFF, 1.5); TUNE(double, APART, 25);
TUNE(int, SITE_TRIES, 16); TUNE(int, COLONY_TRIES, 40);
using Weights = std::vector<std::pair<std::string, double>>;   // insertion order matters (Object.entries)
inline bool isSquirrel(const std::string& k) { return k == "squirrelSF" || k == "squirrelParis"; }
/** critters.ts:82 WEIGHTS[region][site] */
inline const Weights& weightsOf(bool paris, Site site) {
  static const Weights P[4] = {{{"squirrelParis", 1}}, {{"squirrelParis", 6}, {"rabbit", 0.6}, {"redFox", 0.1}}, {{"squirrelParis", 4}, {"rabbit", 2}, {"redFox", 1.2}}, {{"rabbit", 4}, {"redFox", 1}, {"squirrelParis", 3}}};
  static const Weights S[4] = {{{"squirrelSF", 1}},
                               {{"squirrelSF", 6}, {"brushRabbit", 0.3}, {"coyote", 0.25}, {"grayFox", 0.1}},
                               {{"squirrelSF", 3.5}, {"brushRabbit", 1.2}, {"grayFox", 0.8}, {"coyote", 1}, {"redFox", 0.2}},
                               {{"brushRabbit", 2.5}, {"jackrabbit", 0.8}, {"coyote", 1.3}, {"grayFox", 0.5}, {"redFox", 0.2}, {"squirrelSF", 3.5}}};
  return (paris ? P : S)[(int)site];
}
/** critters.ts:96 VARIANTS: each kind's coats (preset keys) with their weights */
inline const std::vector<std::pair<std::string, double>>& variantsOf(const std::string& kind) {
  static const std::map<std::string, std::vector<std::pair<std::string, double>>> V = {
    {"squirrelSF", {{"greySquirrel", 0.65}, {"foxSquirrel", 0.35}}}, {"squirrelParis", {{"redSquirrel", 0.7}, {"redSquirrelDark", 0.3}}}, {"rabbit", {{"rabbit", 1}}}, {"brushRabbit", {{"brushRabbit", 1}}},
    {"jackrabbit", {{"jackrabbit", 1}}}, {"redFox", {{"redFox", 1}}}, {"grayFox", {{"grayFox", 1}}}, {"coyote", {{"coyote", 1}}}};
  return V.at(kind);
}
struct Colony { const char* region; double lat, lon, r; int groupsLo, groupsHi; };
/** critters.ts:117 the feral cats of Montmartre's and Père-Lachaise's cemeteries */
inline const std::vector<Colony>& colonies() {
  static const std::vector<Colony> c = {{"river-town", 48.88671, 2.33033, 220, 3, 5}, {"river-town", 48.86118, 2.39363, 320, 4, 6}};
  return c;
}
inline double reachOf(const CritterSpec& s) { return s.habits.range + s.habits.flee[1] + WORLD_PAD; }

class Critters {
 public:
  /** `dense`: every square has a group (?critters=1, for looking at them). `City` is birds.hpp's: its treesNear is the bake's trees (x, z, height) */
  Critters(City city, const std::string& region, LatLon origin, bool dense = false) : city_(std::move(city)), region_(region), dense_(dense) {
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
  int cellsPerUpdate = 1 << 30;   // squares decided per update (the Godot side decides one a frame)

  void update(double dt, double atx, double atz) {
    if (haveLast_ && dt > 0) speed_ += (jsHypot({atx - lastX_, atz - lastZ_}) / dt - speed_) * std::min(1.0, dt * 4);
    haveLast_ = true; lastX_ = atx; lastZ_ = atz;
    clock_ -= dt;
    if (clock_ <= 0) { clock_ = 1; decide(atx, atz); }
    work(atx, atz);
    const std::vector<Threat> threats = {{atx, atz, speed_}};
    live_.clear();
    for (Group* g : groupsList()) {
      if (jsHypot({g->x - atx, g->z - atz}) > ACTIVE + g->spec->habits.range) continue;
      g->update(std::min(dt, 0.1), threats);
      live_.push_back(g);
    }
    if (maxDraw < (1 << 29)) std::stable_sort(live_.begin(), live_.end(), [&](Group* a, Group* b) { return jsHypot({a->x - atx, a->z - atz}) < jsHypot({b->x - atx, b->z - atz}); });
    const double drawRv = drawR;
    drawer_.draw(live_, [atx, atz, drawRv](double x, double z) {
      const double d = jsHypot({x - atx, z - atz});
      return d > drawRv ? 0.0 : std::min(1.0, (drawRv - d) / GROW);
    }, maxDraw);
  }
  /** every group decided so far (cells in the order they were decided, then the colonies'): for tools, tests and the stats */
  std::vector<Group*> groupsList() {
    std::vector<Group*> out;
    for (Cell& c : cells_) for (Group& g : c.groups) out.push_back(&g);
    for (auto& kv : colGroups_) for (Group& g : kv.second) out.push_back(&g);
    return out;
  }
  const Drawer& drawer() const { return drawer_; }
  int drawnCount() const { return drawer_.drawn; }
  size_t cellsDecided() const { return cells_.size(); }
  size_t liveCount() const { return live_.size(); }

 private:
  struct Cell { int cx, cz; std::vector<Group> groups; };
  struct Col { double x, z; size_t idx; };
  City city_; std::string region_; bool dense_;
  std::vector<Col> cols_; std::vector<std::pair<size_t, std::vector<Group>>> colGroups_;
  std::vector<Cell> cells_; std::vector<std::pair<int, int>> pending_;
  Drawer drawer_; std::vector<Group*> live_;
  double clock_ = 0, speed_ = 0, lastX_ = 0, lastZ_ = 0; bool haveLast_ = false;
  bool hasCell(int cx, int cz) const { for (const Cell& c : cells_) if (c.cx == cx && c.cz == cz) return true; return false; }
  bool paris() const { return region_ == "river-town"; }

  // critters.ts:175 decide the squares round the rider, forget the far ones (the new squares are queued: `work` decides them)
  void decide(double atx, double atz) {
    cells_.erase(std::remove_if(cells_.begin(), cells_.end(), [&](const Cell& c) { return jsHypot({(c.cx + 0.5) * CELL - atx, (c.cz + 0.5) * CELL - atz}) > FORGET; }), cells_.end());
    for (size_t i = 0; i < cols_.size(); i++) {
      const Col& col = cols_[i];
      const double d = jsHypot({col.x - atx, col.z - atz}); const Colony& c = colonies()[col.idx];
      auto it = std::find_if(colGroups_.begin(), colGroups_.end(), [&](const auto& kv) { return kv.first == i; });
      if (d > FORGET + c.r) { if (it != colGroups_.end()) colGroups_.erase(it); }
      else if (d < ACTIVE + c.r && it == colGroups_.end()) colGroups_.push_back({i, colony(col, (int)i)});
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

  /** critters.ts:196 a square's groups (often none): the same every time it is decided */
  std::vector<Group> site(int cx, int cz) {
    const uint32_t seed = (uint32_t)imul(cx, 83492791) ^ (uint32_t)imul(cz, 2654435761.0) ^ (paris() ? 0xc417u : 0x5c11u);
    Rng r((double)seed);
    const double x0 = cx * CELL, z0 = cz * CELL;
    std::vector<Group> out;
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
      const double o = off ? e.width / 2 + 2 + r() * 6 : e.width / 2 + e.walk / 2;
      const double hx = ex + (-dz / l) * o * side, hz = ez + (dx / l) * o * side;
      if (!city_.dryAt(hx, hz)) continue;
      const Site zn = zone(e, hx, hz);
      if (want < 0) {
        const int lo = GROUPS_LO[(int)zn], hi = GROUPS_HI[(int)zn];
        const bool has = dense_ || r() < CHANCE[(int)zn];
        want = has ? lo + (int)std::floor(r() * (hi - lo + 1)) : 0;
        if (want == 0) return out;
      }
      bool near = false;
      for (const Group& g : out) if (jsHypot({g.x - hx, g.z - hz}) < APART) { near = true; break; }
      if (near) continue;
      auto trees = std::make_shared<std::vector<CTree>>(this->trees(hx, hz, SQUIRREL_TREE + 30));
      bool treed = false;
      for (const CTree& tr : *trees) if (jsHypot({tr.x - hx, tr.z - hz}) < SQUIRREL_TREE) { treed = true; break; }
      const std::string kind = pick(zn, r, treed);
      std::vector<std::pair<const CritterSpec*, double>> v;
      for (const auto& kv : variantsOf(kind)) v.push_back({preset(kv.first), kv.second});
      CritterWorld world = off ? parkWorld(hx, hz, reachOf(*v[0].first), trees) : streetWorld(e, hx, hz, reachOf(*v[0].first), trees);
      if (!world.ground(hx, hz)) continue;
      const double gseed = (double)((int32_t)(seed ^ 0x9e3779b9u)) + i;
      out.emplace_back(v[0].first, hx, hz, gseed, std::move(world), -1, v);
    }
    return out;
  }

  /** critters.ts:236 a colony's groups */
  std::vector<Group> colony(const Col& col, int i) {
    const Colony& c = colonies()[col.idx];
    const uint32_t seed = (uint32_t)(0xca75 + i * 7919);
    Rng r((double)seed);
    const int want = c.groupsLo + (int)std::floor(r() * (c.groupsHi - c.groupsLo + 1));
    std::vector<Group> out;
    std::vector<std::pair<const CritterSpec*, double>> variants;
    for (const auto& kv : catCoats()) variants.push_back({preset(kv.first), kv.second});
    const CritterSpec* spec = variants[0].first;
    for (int k = 0; k < COLONY_TRIES && (int)out.size() < want; k++) {
      const double a = r() * M_PI * 2, d = std::sqrt(r()) * c.r;
      const double hx = col.x + jsCos(a) * d, hz = col.z + jsSin(a) * d;
      bool near = false;
      for (const Group& g : out) if (jsHypot({g.x - hx, g.z - hz}) < APART) { near = true; break; }
      if (near) continue;
      CritterWorld world = parkWorld(hx, hz, reachOf(*spec), std::make_shared<std::vector<CTree>>());
      if (!world.ground(hx, hz)) continue;
      out.emplace_back(spec, hx, hz, (double)(seed + (uint32_t)k), std::move(world), -1, variants);
    }
    return out;
  }

  Site zone(const Edge& e, double x, double z) {
    if (!e.park) return e.foot ? Site::park : Site::street;
    const std::vector<std::string> kinds = city_.areaKindsAt(x, z);
    return std::find(kinds.begin(), kinds.end(), "wood") != kinds.end() ? Site::forest : Site::scrub;
  }
  /** a kind for this zone; squirrels at SQUIRREL_BARE weight without a tree at hand */
  /** test aid GP_CRITTER="heron,robin": only these, turn about, wherever they would come */
  static const std::vector<std::string>& asked() {
    static const std::vector<std::string> v = [] { std::vector<std::string> o; const char* s = std::getenv("GP_CRITTER"); std::string w; for (; s && *s; s++) { if (*s == ',') { o.push_back(w); w.clear(); } else w += *s; } if (!w.empty()) o.push_back(w); return o; }();
    return v;
  }
  std::string pick(Site zn, Rng& r, bool treed) {
    if (!asked().empty()) return asked()[std::min(asked().size() - 1, (size_t)(r() * asked().size()))];
    const Weights& w = weightsOf(paris(), zn);
    std::vector<std::pair<std::string, double>> all;
    for (const auto& kv : w) all.push_back({kv.first, treed || !isSquirrel(kv.first) ? kv.second : kv.second * SQUIRREL_BARE});
    double sum = 0; for (const auto& kv : all) sum += kv.second;
    double n = r() * sum;
    for (const auto& kv : all) { n -= kv.second; if (n <= 0) return kv.first; }
    return all[0].first;
  }
  /** the bake's trees near a spot, as critterkit wants them */
  std::vector<CTree> trees(double x, double z, double r) {
    std::vector<CTree> out;
    for (const birds::Tree& t : city_.treesNear(x, z, r)) out.push_back({t.x, t.z, city_.heightAt(t.x, t.z), t.height, TRUNK_R + TRUNK_K * t.height});
    return out;
  }
  static std::function<std::optional<CTree>(double, double, double)> treeOf(std::shared_ptr<std::vector<CTree>> trees) {
    return [trees](double x, double z, double r) -> std::optional<CTree> {
      const CTree* best = nullptr; double bd = r;
      for (const CTree& t : *trees) { const double d = jsHypot({t.x - x, t.z - z}); if (d < bd) { bd = d; best = &t; } }
      return best ? std::optional<CTree>(*best) : std::nullopt;
    };
  }
  /** critters.ts:274 the pavements of this street, both sides */
  CritterWorld streetWorld(const Edge& e, double hx, double hz, double range, std::shared_ptr<std::vector<CTree>> trees) {
    auto segs = std::make_shared<std::vector<Seg>>(segsOf(e));
    const double inner = e.width / 2 + KERB, outer = e.width / 2 + e.walk - WALL;
    CritterWorld w;
    w.ground = [this, segs, inner, outer, hx, hz, range](double x, double z) -> std::optional<double> {
      if (jsHypot({x - hx, z - hz}) > range) return std::nullopt;
      const double d = nearest(*segs, x, z);
      return d >= inner && d <= outer ? std::optional<double>(city_.heightAt(x, z)) : std::nullopt;
    };
    w.tree = treeOf(trees);
    return w;
  }
  /** critters.ts:288 dry land, clear of the roads and out of the buildings */
  CritterWorld parkWorld(double hx, double hz, double range, std::shared_ptr<std::vector<CTree>> trees) {
    struct Road { std::vector<Seg> segs; double clear; };
    auto roads = std::make_shared<std::vector<Road>>();
    for (const Edge* e : city_.edgeObjectsNear(hx, hz)) {
      if (e->foot || e->park) continue;
      Road rd{segsOf(*e), e->width / 2 + e->walk + ROAD_CLEAR};
      if (nearest(rd.segs, hx, hz) < range + rd.clear + 10) roads->push_back(std::move(rd));
    }
    auto blds = std::make_shared<std::vector<std::vector<double>>>();
    for (const Building* b : city_.buildingsNear(hx, hz)) {
      if (!((b->hasMin ? b->minHeight : 0) < 2)) continue;
      bool some = false;
      for (size_t i = 0; i < b->ring.size(); i++) if (i % 2 == 0 && jsHypot({b->ring[i] - hx, b->ring[i + 1] - hz}) < range + 40) { some = true; break; }
      if (some) blds->push_back(b->ring);
    }
    CritterWorld w;
    w.ground = [this, roads, blds, hx, hz, range](double x, double z) -> std::optional<double> {
      if (jsHypot({x - hx, z - hz}) > range || !city_.dryAt(x, z)) return std::nullopt;
      for (const Road& rd : *roads) if (nearest(rd.segs, x, z) < rd.clear) return std::nullopt;
      for (const auto& ring : *blds) if (inRingXZ(ring, x, z)) return std::nullopt;
      return city_.heightAt(x, z);
    };
    if (!trees->empty()) w.tree = treeOf(trees);
    return w;
  }
};
}  // namespace critters
}  // namespace geo
