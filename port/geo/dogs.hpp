// dogs.hpp — src/render/dog-walks.ts (dogs on leads) and the engine-free half of assetkit/dogkit: spec.ts (normalizeSpec, mixSpecs, rng), rig.ts (the joints), anim.ts (DogAnimator: planted-foot IK).
// STAGE A of the dog port: everything that decides where a dog and its lead are. The dog's MESH (dogkit sdf/shape/ears/surfacenets/geometry/color/eyes/mouth) is not here yet; the ear joints stay at
// their bases (ears.ts moves ear2/ear3, bones nothing here reads), and panting (anim.ts pant, never set by dog-walks) is not ported. Names and structure follow the TS; `// file.ts:N` tags.
// Babylon's skeleton is replayed with avatarkit/bjs.hpp: bone locals are float32 Matrix.Compose(1, yawPitchRoll(rot.y, rot.x, rot.z), position), absolute = local * parent absolute, a bone's
// getAbsolutePosition(body) is its translation through the body's world matrix (root TransformNode: heading about Y, scaled by `grow`).
// The golden (golden/dogs.ts) runs the real DogWalks over a NullEngine scene; the test is tests/dogs_test.cpp.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "avatarkit/bjs.hpp"
#include "avatarkit/jsmath.hpp"
#include "dog_presets.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"

namespace geo {
namespace dogs {
using avatarkit::bjs::Matrix; using avatarkit::bjs::Quaternion; using avatarkit::bjs::Vector3;
using avatarkit::jsPow; using avatarkit::jsExp;
using V3 = std::array<double, 3>;
constexpr double DEG = M_PI / 180;

// ============================================================ V8's Math.cbrt (base/ieee754.cc, FreeBSD s_cbrt.c)
inline double jsCbrt(double x) {
  const uint32_t B1 = 715094163, B2 = 696219795;
  const double P0 = 1.87595182427177009643, P1 = -1.88497979543377169875, P2 = 1.621429720105354466140, P3 = -0.758397934778766047437, P4 = 0.145996192886612446982;
  uint64_t xb; std::memcpy(&xb, &x, 8);
  int32_t hx = (int32_t)(xb >> 32); uint32_t low = (uint32_t)xb;
  const uint32_t sign = (uint32_t)hx & 0x80000000u; hx = (int32_t)((uint32_t)hx ^ sign);
  if (hx >= 0x7ff00000) return x + x;
  double t = 0.0;
  auto words = [](uint32_t hi, uint32_t lo) { uint64_t b = ((uint64_t)hi << 32) | lo; double d; std::memcpy(&d, &b, 8); return d; };
  if (hx < 0x00100000) {
    if (((uint32_t)hx | low) == 0) return x;
    t = words(0x43500000u, 0); t *= x;
    uint64_t tb; std::memcpy(&tb, &t, 8); const uint32_t high = (uint32_t)(tb >> 32);
    t = words(sign | ((high & 0x7fffffffu) / 3 + B2), 0);
  } else t = words(sign | ((uint32_t)hx / 3 + B1), 0);
  double r = (t * t) * (t / x);
  t = t * ((P0 + r * (P1 + r * P2)) + ((r * r) * r) * (P3 + r * P4));
  uint64_t u; std::memcpy(&u, &t, 8); u = (u + 0x80000000ull) & 0xffffffffc0000000ull; std::memcpy(&t, &u, 8);
  const double s = t * t; r = x / s; const double w = t + t; r = (r - t) / (w + r); t = t + t * r;
  return t;
}

// ============================================================ math.ts
inline double clampd(double x, double a = 0, double b = 1) { return x < a ? a : x > b ? b : x; }
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline V3 add(const V3& a, const V3& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline double len(const V3& a) { return jsHypot({a[0], a[1], a[2]}); }
inline V3 norm(const V3& a) { const double l = jsOr1(len(a)); return {a[0] / l, a[1] / l, a[2] / l}; }
inline V3 lerp3(const V3& a, const V3& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
inline V3 madd(const V3& a, const V3& b, double s) { return {a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s}; }
inline V3 mirrorX(const V3& a) { return {-a[0], a[1], a[2]}; }
struct Frame { V3 o, x, y, z; };
inline Frame frameFrom(const V3& o, const V3& fwd, const V3& upHint = {0, 1, 0}) {
  const V3 z = norm(fwd);
  V3 x = cross(upHint, z);
  if (len(x) < 1e-6) x = cross({0, 0, 1}, z);
  x = norm(x);
  const V3 y = cross(z, x);
  return {o, x, y, z};
}
inline V3 fpt(const Frame& f, const V3& l) {
  return {f.o[0] + f.x[0] * l[0] + f.y[0] * l[1] + f.z[0] * l[2], f.o[1] + f.x[1] * l[0] + f.y[1] * l[1] + f.z[1] * l[2], f.o[2] + f.x[2] * l[0] + f.y[2] * l[1] + f.z[2] * l[2]};
}

// ============================================================ spec.ts
inline DogSpec normalizeSpec(DogSpec s) {   // spec.ts:174 (the coat pattern and colours already valid here)
  for (const ParamInfo& q : PARAMS()) {
    const double v = s.*(q.m);
    s.*(q.m) = std::isfinite(v) ? std::min(q.max, jsMax(q.min, v)) : q.def;
  }
  s.seed = std::isfinite(s.seed) ? std::floor(s.seed) : 1;
  return s;
}
inline DogSpec mixSpecs(const DogSpec& a, const DogSpec& b, double t) {   // spec.ts:193
  DogSpec out = t < 0.5 ? a : b;
  for (const ParamInfo& q : PARAMS()) out.*(q.m) = a.*(q.m) + (b.*(q.m) - a.*(q.m)) * t;
  out.coatPattern = t < 0.5 ? a.coatPattern : b.coatPattern;
  return out;
}
struct Rng {   // spec.ts rng (mulberry32)
  uint32_t a;
  explicit Rng(double seed) { const uint32_t s = toUint32(seed); a = s ? s : 0x9e3779b9u; }
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};

// ============================================================ rig.ts
TUNE(int, TAIL_SEGMENTS, 6);
inline const std::vector<std::string>& BONES() {
  static const std::vector<std::string> B = [] {
    std::vector<std::string> v = {"root", "pelvis", "spine1", "spine2", "spine3", "neck1", "neck2", "head", "jaw", "tongue1", "tongue2"};
    for (int i = 1; i <= TAIL_SEGMENTS; i++) v.push_back("tail" + std::to_string(i));
    for (const char* s : {"L", "R"}) for (const char* n : {"scapula_", "upperarm_", "forearm_", "pastern_", "frontpaw_"}) v.push_back(std::string(n) + s);
    for (const char* s : {"L", "R"}) for (const char* n : {"thigh_", "shin_", "hock_", "hindpaw_"}) v.push_back(std::string(n) + s);
    for (const char* s : {"L", "R"}) for (const char* n : {"ear1_", "ear2_", "ear3_"}) v.push_back(std::string(n) + s);
    return v;
  }();
  return B;
}
inline std::string parentOf(const std::string& n) {   // PARENT; "" = none
  if (n == "root") return "";
  static const std::map<std::string, std::string> P = {{"pelvis", "root"}, {"spine1", "pelvis"}, {"spine2", "spine1"}, {"spine3", "spine2"}, {"neck1", "spine3"}, {"neck2", "neck1"}, {"head", "neck2"},
                                                       {"jaw", "head"}, {"tongue1", "jaw"}, {"tongue2", "tongue1"}, {"tail1", "pelvis"}};
  auto it = P.find(n);
  if (it != P.end()) return it->second;
  if (n.compare(0, 4, "tail") == 0) return "tail" + std::to_string(n[4] - '0' - 1);
  const std::string side = n.substr(n.size() - 1);
  const std::string base = n.substr(0, n.size() - 2);
  if (base == "scapula") return "spine3";
  if (base == "upperarm") return "scapula_" + side; if (base == "forearm") return "upperarm_" + side; if (base == "pastern") return "forearm_" + side; if (base == "frontpaw") return "pastern_" + side;
  if (base == "thigh") return "pelvis";
  if (base == "shin") return "thigh_" + side; if (base == "hock") return "shin_" + side; if (base == "hindpaw") return "hock_" + side;
  if (base == "ear1") return "head";
  if (base == "ear2") return "ear1_" + side; if (base == "ear3") return "ear2_" + side;
  return "";
}
struct MouthLine { double zC, zMid, zF, yC, yMid, yF; };
inline MouthLine mouthLine(double jowls, double T) {   // rig.ts:188
  return {0.64, 0.74 + 0.32 * (T - 0.74), T - 0.05, -0.17 - 0.05 * jowls, -0.26 - 0.14 * jowls, -0.25 - 0.07 * jowls};
}
struct Rig {   // rig.ts Rig; the fields after `joints` are the mesh half's (dogkit/*.hpp): the TS reads them off the same object
  double H, L, D, hE, s; std::map<std::string, V3> joints;
  DogSpec spec; std::map<std::string, V3> tips; double zFront = 0, zRear = 0, chestHalfW = 0, hipHalfW = 0;
  double zW = 0, croupTop = 0;   // topline(z) captures these by value (the lambda lives in the struct)
  double topline(double z) const { const double t = clampd((zW - z) / (zW - (zRear + 0.15 * D))); return lerpd(H, croupTop, t) - 0.03 * D * jsSin(M_PI * t); }
  Frame headFrame{}; double skullLen = 0, muzzleLen = 0, pawLen = 0, tailLen = 0; V3 earBase[2] = {};   // earBase: L, R
};
inline Rig buildRig(const DogSpec& spec) {   // rig.ts:69 (joints only; the ear chains are ears.ts's)
  const double H = spec.height, L = spec.length * H, hE = spec.legLength * H, D = H - hE;
  const double s = H * jsCbrt(spec.length * spec.mass);
  const double bulk = std::sqrt(spec.mass);
  const double zFront = L / 2, zRear = -L / 2;
  const double zW = zFront - 0.45 * D;
  const double croupTop = H * (1 - spec.backSlope);
  auto topline = [&](double z) {
    const double t = clampd((zW - z) / (zW - (zRear + 0.15 * D)));
    return lerpd(H, croupTop, t) - 0.03 * D * jsSin(M_PI * t);
  };
  const double chestHalfW = 0.3 * D * spec.chestWidth * bulk;
  const double hipHalfW = 0.23 * D * std::sqrt(spec.chestWidth) * bulk;
  const double pawLen = 0.16 * s * spec.pawSize * std::sqrt(spec.bone);
  std::map<std::string, V3> j;
  const double zHip = zRear + 0.42 * D;
  j["root"] = {0, 0, 0};
  j["pelvis"] = {0, croupTop - 0.17 * D, zHip};
  const double z1 = lerpd(zHip, zW, 0.3), z2 = lerpd(zHip, zW, 0.66);
  j["spine1"] = {0, topline(z1) - 0.14 * D, z1};
  j["spine2"] = {0, topline(z2) - 0.17 * D, z2};
  j["spine3"] = {0, H - 0.22 * D, zW};
  const double neckLen = 0.16 * (H + s) * spec.neckLength;
  const double na = spec.neckAngle * DEG;
  j["neck1"] = {0, H - 0.3 * D, zW + 0.14 * D};
  const V3 neckDir = {0, jsSin(na), jsCos(na)};
  j["head"] = madd(j["neck1"], neckDir, neckLen);
  j["neck2"] = add(lerp3(j["neck1"], j["head"], 0.5), V3{0, 0.06 * neckLen * jsCos(na), -0.06 * neckLen * jsSin(na)});
  const double skullLen = 0.2 * jsPow(s, 0.6) * spec.headSize;
  const double muzzleLen = skullLen * spec.snoutLength * 0.72;
  const double pitch = (8 + 0.15 * (spec.neckAngle - 42)) * DEG;
  const Frame headFrame = frameFrom(j["head"], {0, -jsSin(pitch), jsCos(pitch)});
  j["jaw"] = fpt(headFrame, {0, -0.22 * skullLen, 0.42 * skullLen});
  std::map<std::string, V3> tips;
  tips["nose"] = fpt(headFrame, {0, -0.02 * skullLen, skullLen * 0.92 + muzzleLen});
  tips["jaw"] = fpt(headFrame, {0, -0.3 * skullLen, skullLen * 0.85 + muzzleLen * 0.92});
  V3 earBase[2];
  {
    const double T = 0.9 + muzzleLen / skullLen;
    const MouthLine m = mouthLine(spec.jowls, T);
    j["tongue1"] = fpt(headFrame, {0 * skullLen, ((m.yC + m.yMid) / 2 - 0.06 * 1) * skullLen, (m.zC + 0.06) * skullLen});
    j["tongue2"] = fpt(headFrame, {0 * skullLen, (m.yMid - 0.05) * skullLen, ((m.zMid + m.zF) / 2) * skullLen});
    tips["tongue2"] = fpt(headFrame, {0 * skullLen, (m.yF - 0.04) * skullLen, (m.zF - 0.06) * skullLen});
  }
  for (const char* side : {"L", "R"}) {
    const double sx = std::string(side) == "L" ? -1 : 1;
    const double high = spec.earLift;
    const V3 b = fpt(headFrame, {sx * skullLen * spec.skullWidth * lerpd(0.33, 0.25, high), skullLen * lerpd(0.36, 0.38, high), skullLen * lerpd(0.2, 0.34, high)});
    earBase[sx < 0 ? 0 : 1] = b;
    for (const char* n : {"ear1_", "ear2_", "ear3_"}) j[std::string(n) + side] = b;
  }
  const double tailLen = spec.tailLength * L;
  j["tail1"] = {0, croupTop - 0.13 * D, zRear + 0.06 * D};
  {
    const int N = TAIL_SEGMENTS;
    const double segLen = tailLen / N;
    double a = lerpd(-75, 85, (spec.tailCarriage + 1) / 2) * DEG;
    const double curlPerSeg = (spec.tailCurl * 290 * DEG) / N;
    const double sabre = (1 - spec.tailCurl) * clampd(-spec.tailCarriage + 0.3) * 9 * DEG;
    V3 p = j["tail1"];
    for (int i = 1; i <= N; i++) {
      const V3 dir = {0, jsSin(a), -jsCos(a)};
      const V3 q = madd(p, dir, segLen);
      if (i < N) j["tail" + std::to_string(i + 1)] = q; else tips["tail"] = q;
      p = q;
      a += curlPerSeg + sabre * ((double)i / N);
    }
    if (spec.tailCurl > 0.3) {
      for (int i = 3; i <= N; i++) { const std::string k = "tail" + std::to_string(i); j[k] = add(j[k], V3{0.08 * D * (spec.tailCurl - 0.3) * (i - 2) / N, 0, 0}); }
      tips["tail"] = add(tips["tail"], V3{0.08 * D * (spec.tailCurl - 0.3), 0, 0});
    }
  }
  for (const char* side : {"L", "R"}) {
    const bool left = std::string(side) == "L";
    auto m = [&](const V3& p) { return left ? mirrorX(p) : p; };
    const double elbowZ = zW - 0.06 * D;
    const double carpusY = 0.28 * hE + 0.25 * pawLen;
    const std::string S = side;
    j["scapula_" + S] = m({chestHalfW * 0.45, H - 0.1 * D, zW - 0.06 * D});
    j["upperarm_" + S] = m({chestHalfW * 0.56, hE + 0.6 * D, zFront - 0.07 * D});
    j["forearm_" + S] = m({chestHalfW * 0.62, hE + 0.02 * D, elbowZ});
    j["pastern_" + S] = m({chestHalfW * 0.62, carpusY, elbowZ + 0.02 * H});
    j["frontpaw_" + S] = m({chestHalfW * 0.62, 0.3 * pawLen, elbowZ + 0.02 * H + 0.22 * carpusY});
    tips["frontpaw_" + S] = add(j["frontpaw_" + S], V3{0, -0.25 * pawLen, 0.62 * pawLen});
    const double hipY = croupTop - 0.5 * D;
    const double hockY = 0.45 * hE + 0.03 * H;
    const double ang = spec.angulation;
    const double drop = hipY - hockY;
    const double hockZ = zHip - (0.3 + 0.3 * ang) * drop;
    j["thigh_" + S] = m({hipHalfW, hipY, zHip});
    j["shin_" + S] = m({hipHalfW * 1.08, hockY + (0.55 - 0.05 * ang) * drop, zHip + (0.08 + 0.24 * ang) * drop});
    j["hock_" + S] = m({hipHalfW * 0.95, hockY, hockZ});
    j["hindpaw_" + S] = m({hipHalfW * 0.95, 0.3 * pawLen, hockZ + 0.04 * hockY});
    tips["hindpaw_" + S] = add(j["hindpaw_" + S], V3{0, -0.25 * pawLen, 0.58 * pawLen});
  }
  Rig r{H, L, D, hE, s, j};
  r.spec = spec; r.tips = tips; r.zFront = zFront; r.zRear = zRear; r.chestHalfW = chestHalfW; r.hipHalfW = hipHalfW; r.zW = zW; r.croupTop = croupTop;
  r.headFrame = headFrame; r.skullLen = skullLen; r.muzzleLen = muzzleLen; r.pawLen = pawLen; r.tailLen = tailLen; r.earBase[0] = earBase[0]; r.earBase[1] = earBase[1];
  return r;
}

// ============================================================ the skeleton (dog.ts: Bone locals are the offsets from the parent joint; babylon's Bone, replayed)
struct BoneInfo { std::string name; int parent; V3 position; };
inline std::vector<BoneInfo> boneInfos(const DogSpec& spec) {   // geometry.ts:359
  const Rig rig = buildRig(spec);
  std::vector<BoneInfo> out;
  std::map<std::string, int> idx;
  for (const std::string& n : BONES()) { idx[n] = (int)out.size(); const std::string p = parentOf(n); out.push_back({n, p.empty() ? -1 : idx[p], rig.joints.at(n)}); }
  return out;
}
struct Skel {
  std::vector<BoneInfo> info;
  std::map<std::string, int> idx;
  std::vector<Vector3> position, rotation;
  std::vector<Matrix> abs, local;
  std::vector<char> dirty;   // Bone._needToCompose: only a rotation set marks a bone (anim.ts mutates pelvis.position in place, which does not: its bob never reaches the matrices)
  int at(const std::string& n) const { return idx.at(n); }
  explicit Skel(const std::vector<BoneInfo>& bones) : info(bones) {   // dog.ts:60
    std::vector<Matrix> local_;
    for (size_t i = 0; i < bones.size(); i++) {
      idx[bones[i].name] = (int)i;
      const V3 pp = bones[i].parent >= 0 ? bones[bones[i].parent].position : V3{0, 0, 0};
      const Matrix local = Matrix::Translation(bones[i].position[0] - pp[0], bones[i].position[1] - pp[1], bones[i].position[2] - pp[2]);
      position.push_back(Vector3(local.m[12], local.m[13], local.m[14]));
      rotation.push_back(Vector3(0, 0, 0));
      local_.push_back(local);
    }
    this->local = local_;
    dirty.assign(bones.size(), 0);
    abs.assign(bones.size(), Matrix::Identity());
  }
  static Quaternion ypr(double yaw, double pitch, double roll) {   // Quaternion.RotationYawPitchRollToRef :4938
    const double hr = roll * 0.5, hp = pitch * 0.5, hy = yaw * 0.5;
    const double sr = jsSin(hr), cr = jsCos(hr), sp = jsSin(hp), cp = jsCos(hp), sy = jsSin(hy), cy = jsCos(hy);
    return Quaternion(cy * sp * cr + sy * cp * sr, sy * cp * cr - cy * sp * sr, cy * cp * sr - sy * sp * cr, cy * cp * cr + sy * sp * sr);
  }
  void computeAbsolute() {   // skeleton.computeAbsoluteMatrices(true): local * parent absolute
    for (size_t i = 0; i < info.size(); i++) {
      if (dirty[i]) {
        const Quaternion q = ypr(rotation[i].y, rotation[i].x, rotation[i].z);
        Matrix::ComposeToRef(Vector3(1, 1, 1), q.x, q.y, q.z, q.w, position[i], local[i]);
        dirty[i] = 0;
      }
      if (info[i].parent >= 0) local[i].multiplyToRef(abs[info[i].parent], abs[i]); else abs[i] = local[i];
    }
  }
  // bone.getAbsolutePosition(body)
  Vector3 absolutePosition(const std::string& n, const Matrix& world) const {
    Matrix t;   // Bone.getPositionToRef(WORLD, tNode): absolute * the node's world matrix, translation row
    abs[at(n)].multiplyToRef(world, t);
    return Vector3(t.m[12], t.m[13], t.m[14]);
  }
};

// ============================================================ anim.ts
enum class Gait { stand, walk, trot };
struct GaitDef { double phase[4]; double duty, stride, freqMul, lift, bounce; };   // phase order: hind_L, front_L, hind_R, front_R keyed by name below
inline double gaitPhase(Gait g, const std::string& key) {
  if (g == Gait::walk) return key == "hind_L" ? 0 : key == "front_L" ? 0.25 : key == "hind_R" ? 0.5 : 0.75;
  return key == "front_L" ? 0 : key == "hind_R" ? 0 : 0.5;   // trot: front_L, hind_R together; front_R, hind_L together
}
inline GaitDef gaitDef(Gait g) { return g == Gait::trot ? GaitDef{{}, 0.5, 0.95, 1.45, 1.3, 0.034} : GaitDef{{}, 0.64, 0.62, 1, 1, 0.022}; }
struct Leg {
  std::string key; bool front; std::string bones[4];
  double T[2], F[2], L1, L2, L3, a1, a2, a3;
};
inline double ang(double y, double z) { return jsAtan2(z, -y); }
inline void dirOf(double a, double out[2]) { out[0] = -jsCos(a); out[1] = jsSin(a); }

class DogAnimator {
 public:
  Gait gait = Gait::stand;
  double wag = 0.5, look = 0, frequency, naturalFrequency;
  DogAnimator(Skel& skel, const DogSpec& spec) : skel_(&skel), spec_(spec) {   // anim.ts:62
    const double legLen = spec.height * spec.legLength + 0.35 * spec.height * (1 - spec.legLength);
    frequency = 0.95 * std::sqrt(0.35 / jsMax(0.08, legLen));
    naturalFrequency = frequency;
    auto P = [&](const std::string& n, double out[2]) { const V3& p = skel.info[skel.at(n)].position; out[0] = p[1]; out[1] = p[2]; };
    for (const char* side : {"L", "R"}) {
      for (bool front : {true, false}) {
        Leg leg; const std::string S = side;
        if (front) { leg.bones[0] = "upperarm_" + S; leg.bones[1] = "forearm_" + S; leg.bones[2] = "pastern_" + S; leg.bones[3] = "frontpaw_" + S; }
        else { leg.bones[0] = "thigh_" + S; leg.bones[1] = "shin_" + S; leg.bones[2] = "hock_" + S; leg.bones[3] = "hindpaw_" + S; }
        double M[2], W[2];
        P(leg.bones[0], leg.T); P(leg.bones[1], M); P(leg.bones[2], W); P(leg.bones[3], leg.F);
        const double v1[2] = {M[0] - leg.T[0], M[1] - leg.T[1]}, v2[2] = {W[0] - M[0], W[1] - M[1]}, v3[2] = {leg.F[0] - W[0], leg.F[1] - W[1]};
        leg.key = std::string(front ? "front_" : "hind_") + S; leg.front = front;
        leg.L1 = jsHypot({v1[0], v1[1]}); leg.L2 = jsHypot({v2[0], v2[1]}); leg.L3 = jsHypot({v3[0], v3[1]});
        leg.a1 = ang(v1[0], v1[1]); leg.a2 = ang(v2[0], v2[1]); leg.a3 = ang(v3[0], v3[1]);
        legs_.push_back(leg);
      }
    }
    restPelvis_ = skel.position[skel.at("pelvis")];
  }
  void matchSpeed(double v, double still = 0.08, double trotAt = 1.4) {   // anim.ts:116
    if (v < still) { gait = Gait::stand; return; }
    const double H = spec_.height;
    const double walkF = v / (gaitDef(Gait::walk).stride * H);
    const double limit = naturalFrequency * trotAt * (gait == Gait::trot ? 0.85 : 1);
    gait = walkF > limit ? Gait::trot : Gait::walk;
    const GaitDef def = gaitDef(gait);
    frequency = v / (def.stride * H * def.freqMul);
  }
  void update(double dt) {   // anim.ts:127 (panting, never set by dog-walks, is left out)
    Skel& d = *skel_;
    const double H = spec_.height;
    t_ += dt;
    if (gait != Gait::stand) { def_ = gaitDef(gait); defGait_ = gait; }
    const double target = gait == Gait::stand ? 0 : 1;
    blend_ += (target - blend_) * jsMin(1, dt * 3);
    const double g = blend_;
    const double freq = frequency * def_.freqMul;
    cycle_ += dt * freq;
    const double cyc = cycle_;
    const double S = def_.stride * H * g;
    const double duty = def_.duty;
    const double bob = (0.5 - 0.5 * jsCos(4 * M_PI * cyc)) * def_.bounce * H * g - 0.5 * def_.bounce * H * g;
    const double rock = jsSin(4 * M_PI * cyc + 0.8) * 0.03 * g;
    const double breathe = jsSin(t_ * 2 * M_PI * 0.35) * (1 - g);
    {
      Vector3& p = d.position[d.at("pelvis")];
      p.copyFrom(restPelvis_); p.x += 0; p.y += bob; p.z += 0;
    }
    set("spine1", rock * 0.5, jsSin(2 * M_PI * cyc) * 0.035 * g, 0);
    set("spine2", breathe * 0.012, 0, jsSin(2 * M_PI * cyc) * 0.02 * g);
    set("spine3", -breathe * 0.01, -jsSin(2 * M_PI * cyc) * 0.035 * g, -jsSin(2 * M_PI * cyc) * 0.02 * g);
    for (const Leg& leg : legs_) {
      const double ph = std::fmod(std::fmod(cyc + gaitPhase(defGait_, leg.key), 1.0) + 1, 1.0);
      double fz, fy, low, toe;
      if (ph < duty) {
        const double s = ph / duty;
        fz = leg.F[1] + S * (0.5 - s);
        fy = leg.F[0];
        const double push = jsMax(0, (s - 0.75) / 0.25);
        low = leg.a3 - (leg.front ? 0.5 : 0.35) * push * push * g;
        toe = 0;
      } else {
        const double s = (ph - duty) / (1 - duty);
        const double e = s * s * (3 - 2 * s);
        fz = leg.F[1] + S * (e - 0.5);
        const double lift = jsSin(M_PI * s);
        fy = leg.F[0] + lift * (0.05 * H + 0.12 * leg.L2) * def_.lift * g;
        low = leg.a3 - (leg.front ? 1.4 : 0.6) * jsSin(M_PI * jsMin(1, s * 1.25)) * g;
        toe = -0.5 * lift * g;
      }
      double ld[2]; dirOf(low, ld);
      const double W[2] = {fy - ld[0] * leg.L3, fz - ld[1] * leg.L3};
      const double T[2] = {leg.T[0] + bob, leg.T[1]};
      const double dy = W[0] - T[0], dz = W[1] - T[1];
      const double dist = jsMin(leg.L1 + leg.L2 - 1e-5, jsMax(std::fabs(leg.L1 - leg.L2) + 1e-5, jsHypot({dy, dz})));
      const double phiD = ang(dy, dz);
      const double alpha = jsAcos(jsMin(1, jsMax(-1, (leg.L1 * leg.L1 + dist * dist - leg.L2 * leg.L2) / (2 * leg.L1 * dist))));
      const double a1 = leg.front ? phiD - alpha : phiD + alpha;
      double m1[2]; dirOf(a1, m1);
      const double M[2] = {T[0] + m1[0] * leg.L1, T[1] + m1[1] * leg.L1};
      const double a2 = ang(W[0] - M[0], W[1] - M[1]);
      const double t1 = a1 - leg.a1;
      const double t2 = a2 - leg.a2 - t1;
      const double t3 = low - leg.a3 - t1 - t2;
      set(leg.bones[0], t1, 0, 0);
      set(leg.bones[1], t2, 0, 0);
      set(leg.bones[2], t3, 0, 0);
      set(leg.bones[3], -(t1 + t2 + t3) + toe, 0, 0);
      if (leg.front) { std::string sc = leg.bones[0]; sc.replace(0, 8, "scapula"); set(sc, t1 * 0.25, 0, 0); }
    }
    lookNow_ += (look - lookNow_) * jsMin(1, dt * 3);
    const double nod = jsCos(4 * M_PI * cyc - 0.9) * g;
    set("neck1", nod * 0.05 - rock * 0.5, lookNow_ * 0.4, 0);
    set("neck2", 0, lookNow_ * 0.3, 0);
    set("head", -nod * 0.035, lookNow_ * 0.3, 0);
    const double wf = 2.2 + 3.5 * wag;
    for (int i = 1; i <= TAIL_SEGMENTS; i++) {
      const double w = jsSin(t_ * wf * 2 * M_PI - i * 0.5) * wag * 0.2 * (0.35 + (double)i / TAIL_SEGMENTS);
      set("tail" + std::to_string(i), i == 1 ? 0.15 * g : 0, w, 0);
    }
    const double ef = (1 - spec_.earLift) * 0.25 + 0.03;
    for (const char* sd : {"L", "R"}) {
      const bool L = std::string(sd) == "L";
      const double e = jsSin(4 * M_PI * cyc - 1.4 + (L ? 0 : 0.5)) * ef * g;
      set(std::string("ear2_") + sd, 0, 0, L ? -e : e);
      set(std::string("ear3_") + sd, 0, 0, (L ? -e : e) * 0.6);
    }
  }

 private:
  Skel* skel_;
  DogSpec spec_;
  double t_ = 0, cycle_ = 0, blend_ = 0, lookNow_ = 0;
  GaitDef def_ = gaitDef(Gait::walk);
  Gait defGait_ = Gait::walk;
  std::vector<Leg> legs_;
  Vector3 restPelvis_;
  void set(const std::string& bone, double x, double y, double z) { const int i = skel_->at(bone); skel_->rotation[i] = Vector3(-x, y, z); skel_->dirty[i] = 1; }   // anim.ts:228 (pitch is negated once)
};

// ============================================================ dog-walks.ts
namespace dw {
TUNE(int, MAX_DOGS, 20);
TUNE(double, RANGE, 70); TUNE(double, GROW, 8); TUNE(double, LEASH, 1.3); TUNE(double, LEASH_R, 0.01);
TUNE(int, LEASH_N, 12);
TUNE(double, LEASH_MIN_SPAN, 0.12); TUNE(double, LEASH_A_MAX, 60); TUNE(double, COLLAR, 0.35);
struct Hand { double up, out, fwd; };
constexpr Hand HAND = {0.8, 0.24, 0.12};
TUNE(double, AHEAD, 0.25); TUNE(double, WANDER_ALONG, 0.35); TUNE(double, WANDER_ACROSS, 0.12); TUNE(double, WANDER_RATE, 0.45); TUNE(double, SNIFF_BACK, 0.9); TUNE(double, SNIFF_RATE, 0.09); TUNE(double, FEET, 0.155); TUNE(double, FOLLOW, 3.2); TUNE(double, TURN, 5);
}  // namespace dw

/** the bits of sim/crowd.ts's Walker that dog-walks reads */
struct WalkerIn {
  int id = 0;
  double atx = 0, atz = 0, heading = 0, height = 1;
  std::optional<double> y; bool park = false; std::optional<double> level;
  bool hasDog = false; int dogSeed = 0; int dogSide = 1;
  bool hasDogAt = false; double dogAtX = 0, dogAtZ = 0; std::optional<double> dogLead;
};
/** terrain, as dog-walks asks it: heightAt / rawHeightAt (null terrain = 0) */
struct GroundFn { std::function<double(double, double)> heightAt, rawHeightAt; };

struct Breed { std::string name; DogSpec spec; double weights[2]; bool geometry = false; std::vector<BoneInfo> bones; std::vector<std::unique_ptr<Skel>> free; };
struct Walking {
  std::unique_ptr<Skel> skel; std::unique_ptr<DogAnimator> anim; Breed* breed = nullptr;
  Vector3 pos; double heading = 0; double ph[3] = {0, 0, 0}; double t = 0; double hand[2] = {0, 0}; double lead[2] = {0, 0}; bool hasLead = false;
  Matrix rootWorld;
  std::vector<Vector3> path;   // the lead, last frame (the tube's path)
  bool leashOn = false; double grow = 1; int seed = 0;   // seed: the dog's, for the lead's colour (dog-walks.ts LEASH_COLOURS[seed % 7])
};

class DogWalks {
 public:
  explicit DogWalks(const std::string& region = "") : paris_(region == "paris") {   // dog-walks.ts:90
    static const struct { const char* n; double p, s; } ROSTER[] = {{"labrador", 2, 4}, {"golden", 1.5, 3}, {"jackRussell", 3, 1.5}, {"dachshund", 2.5, 1.5}, {"beagle", 2, 1.5}, {"borderCollie", 1.5, 2},
      {"aussie", 0.8, 2.5}, {"corgi", 1.5, 2}, {"germanShepherd", 1.2, 1.5}, {"husky", 0.5, 1.5}, {"dalmatian", 0.6, 0.6}, {"greyhound", 0.8, 0.6}, {"rottweiler", 0.5, 0.6}, {"newfoundland", 0.3, 0.4}};
    for (const auto& r : ROSTER) { auto b = std::make_unique<Breed>(); b->name = r.n; b->spec = preset(r.n); b->weights[0] = r.p; b->weights[1] = r.s; breeds_.push_back(std::move(b)); }
    Rng r(20261120);
    const auto& names = presetList();
    for (int i = 0; i < 4; i++) {   // MUTTS, each as common as MUTT_WEIGHT
      const size_t ia = (size_t)toInt32(r() * (double)names.size()), ib = (size_t)toInt32(r() * (double)names.size());
      const double t = 0.3 + r() * 0.4;
      DogSpec m = mixSpecs(names[ia].second, names[ib].second, t);
      for (const ParamInfo& q : PARAMS()) m.*(q.m) += (r() - 0.5) * (q.max - q.min) * 0.12;
      m.seed = (double)toInt32(r() * 200);
      auto b = std::make_unique<Breed>(); b->name = "mutt" + std::to_string(i); b->spec = normalizeSpec(m); b->weights[0] = b->weights[1] = 1.5; breeds_.push_back(std::move(b));
    }
    for (auto& b : breeds_) b->bones = boneInfos(b->spec);
  }
  std::vector<std::unique_ptr<Breed>>& breeds() { return breeds_; }
  /** the worker has meshed this breed (the stage-A tests mark every breed ready) */
  void setGeometryReady(size_t i, bool on = true) { breeds_[i]->geometry = on; }
  int drawnCount = 0;
  int maxDogs = dw::MAX_DOGS;   // dog-walks.ts MAX_DOGS (a quality knob here: gq::cfg().dogMax)
  /** the worker meshed this breed: its skeleton is the geometry's (ears.ts / mouth.ts moved the ear and tongue joints), then the breed is drawable */
  void setBreedMeshed(size_t i, std::vector<BoneInfo> bones) { breeds_[i]->bones = std::move(bones); breeds_[i]->geometry = true; }
  /** the live dogs, in the order they were acquired (the Godot layer draws them) */
  const std::vector<std::pair<int, std::unique_ptr<Walking>>>& live() const { return walking_; }
  /** where walker id's dog and the hand on its lead are now, if drawn (the rider's bump check) */
  bool where(int id, double& x, double& z, double& heading, double hand[2]) const {
    for (const auto& kv : walking_) if (kv.first == id) {
      const Walking& k = *kv.second;
      if (std::isnan(k.pos.x)) return false;
      x = k.pos.x; z = k.pos.z; heading = k.heading; hand[0] = k.hand[0]; hand[1] = k.hand[1]; return true;
    }
    return false;
  }
  const Walking* walkingOf(int id) const { for (const auto& kv : walking_) if (kv.first == id) return kv.second.get(); return nullptr; }
  size_t walkingCount() const { return walking_.size(); }

  Breed* breedOf(double seed) {   // :129
    double total = 0;
    for (auto& b : breeds_) total += weight(*b);
    double x = std::fmod(seed * 9301 + 49297, 233280) / 233280 * total;
    Breed* pick = breeds_[0].get();
    for (auto& b : breeds_) { x -= weight(*b); if (x <= 0) { pick = b.get(); break; } }
    return pick->geometry ? pick : nullptr;
  }
  void update(double dt, const std::vector<WalkerIn>& walkers, double riderX, double riderZ, const GroundFn* terrain, const std::set<int>* drawn = nullptr) {   // :140
    struct Near { const WalkerIn* w; double d; };
    std::vector<Near> near;
    for (const WalkerIn& w : walkers) {
      if (!w.hasDog || !w.hasDogAt || (drawn && !drawn->count(w.id))) continue;
      const double d = jsHypot({w.atx - riderX, w.atz - riderZ});
      if (d < dw::RANGE) near.push_back({&w, d});
    }
    std::stable_sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
    if ((int)near.size() > maxDogs) near.resize(maxDogs);
    std::set<int> keep;
    for (const Near& n : near) keep.insert(n.w->id);
    for (size_t i = 0; i < walking_.size();) {
      if (!keep.count(walking_[i].first)) { release(*walking_[i].second); walking_.erase(walking_.begin() + i); } else i++;
    }
    for (const Near& n : near) {
      Walking* k = nullptr;
      for (auto& kv : walking_) if (kv.first == n.w->id) k = kv.second.get();
      if (!k) {
        Breed* b = breedOf(n.w->dogSeed);
        if (!b) continue;
        walking_.push_back({n.w->id, acquire(*n.w, *b)});
        k = walking_.back().second.get();
      }
      step(*k, *n.w, dt, n.d, terrain);
    }
    drawnCount = (int)walking_.size();
  }

 private:
  bool paris_;
  std::vector<std::unique_ptr<Breed>> breeds_;
  std::vector<std::pair<int, std::unique_ptr<Walking>>> walking_;
  double weight(const Breed& b) const { return b.weights[paris_ ? 0 : 1]; }

  std::unique_ptr<Walking> acquire(const WalkerIn& w, Breed& b) {   // :171
    const int seed = w.dogSeed;
    auto k = std::make_unique<Walking>();
    if (!b.free.empty()) { k->skel = std::move(b.free.back()); b.free.pop_back(); }
    else k->skel = std::make_unique<Skel>(b.bones);
    k->anim = std::make_unique<DogAnimator>(*k->skel, b.spec);
    k->anim->wag = 0.4 + (double)((seed >> 3) % 5) * 0.12;
    k->breed = &b; k->seed = seed;
    k->pos = Vector3(NAN, 0, 0);
    k->heading = w.heading;
    k->ph[0] = (double)(seed % 628) / 100; k->ph[1] = (double)((seed >> 4) % 628) / 100; k->ph[2] = (double)((seed >> 8) % 628) / 100;
    k->hand[0] = w.atx; k->hand[1] = w.atz;
    return k;
  }
  void release(Walking& k) { k.breed->free.push_back(std::move(k.skel)); }

  double ground(const WalkerIn& w, double x, double z, const GroundFn* terrain) const {   // :199
    double base;
    if (w.y) base = *w.y;
    else if (w.park) base = terrain ? terrain->rawHeightAt(x, z) : 0;
    else { const double g = terrain ? terrain->heightAt(x, z) : 0; base = (w.level && std::fabs(g - *w.level) > 1.5) ? *w.level : g; }
    return base + dw::FEET;
  }

  void step(Walking& k, const WalkerIn& w, double dt, double dist, const GroundFn* terrain) {   // :203
    using namespace dw;
    const double h = w.heading;
    const double fx = jsSin(h), fz = jsCos(h);
    const double rx = jsCos(h), rz = -jsSin(h);
    const double side = w.dogSide;
    const double size = 0.94 + (w.height - 0.9) * 0.5;
    k.t += dt;
    const double p0 = k.ph[0], p1 = k.ph[1], p2 = k.ph[2];
    const double sniff = jsPow(jsMax(0, jsSin(k.t * SNIFF_RATE + p2)), 8) * SNIFF_BACK;
    const double along = AHEAD + (w.dogLead ? *w.dogLead : 0) + jsSin(k.t * WANDER_RATE + p0) * WANDER_ALONG - sniff;
    const double across = jsSin(k.t * WANDER_RATE * 0.63 + p1) * WANDER_ACROSS;
    double tx = w.dogAtX + fx * along + rx * across;
    double tz = w.dogAtZ + fz * along + rz * across;
    const double handX = w.atx + rx * side * HAND.out * size + fx * HAND.fwd * size;
    const double handZ = w.atz + rz * side * HAND.out * size + fz * HAND.fwd * size;
    const double reach = LEASH * 0.9;
    auto clamp = [&](double x, double z, double out[2]) {
      const double dx = x - handX, dz = z - handZ, l = jsHypot({dx, dz});
      if (l > reach) { out[0] = handX + dx / l * reach; out[1] = handZ + dz / l * reach; } else { out[0] = x; out[1] = z; }
    };
    double c[2];
    clamp(tx, tz, c); tx = c[0]; tz = c[1];
    k.hand[0] = handX; k.hand[1] = handZ;
    Vector3& p = k.pos;
    double vx = 0, vz = 0;
    if (std::isnan(p.x) || dt <= 0) { p.x = tx; p.z = tz; }
    else {
      const double a = 1 - jsExp(-dt * FOLLOW);
      double n[2]; clamp(p.x + (tx - p.x) * a, p.z + (tz - p.z) * a, n);
      vx = (n[0] - p.x) / dt; vz = (n[1] - p.z) / dt;
      p.x = n[0]; p.z = n[1];
    }
    const double speed = jsHypot({vx, vz});
    const double want = speed > 0.2 ? jsAtan2(vx, vz) : h;
    double dh = want - k.heading;
    dh = jsAtan2(jsSin(dh), jsCos(dh));
    k.heading += jsMax(-TURN * dt, jsMin(TURN * dt, dh));
    k.anim->matchSpeed(speed);
    k.anim->look = jsMax(-0.5, jsMin(0.5, -side * 0.25 + jsSin(k.t * 0.3 + p1) * 0.3));
    k.anim->update(dt);
    p.y = ground(w, p.x, p.z, terrain);
    const double grow = jsMin(1, jsMax(0, (RANGE - dist) / GROW));
    k.grow = grow;
    // root.position = p, rotation.y = heading, scaling = grow: its world matrix (the body is its identity-local child)
    const Quaternion q = Skel::ypr(k.heading, 0, 0);
    Matrix::ComposeToRef(Vector3(grow, grow, grow), q.x, q.y, q.z, q.w, p, k.rootWorld);
    k.skel->computeAbsolute();
    const Vector3 n2 = k.skel->absolutePosition("neck2", k.rootWorld), hd = k.skel->absolutePosition("head", k.rootWorld);
    Vector3 collar(0, 0, 0);
    collar.x = n2.x + (hd.x - n2.x) * COLLAR; collar.y = n2.y + (hd.y - n2.y) * COLLAR; collar.z = n2.z + (hd.z - n2.z) * COLLAR;   // Vector3.Lerp
    const Vector3 hand(handX, ground(w, w.atx, w.atz, terrain) + HAND.up * size, handZ);
    const double ux = collar.x - hand.x, uz = collar.z - hand.z;
    const double hl = jsHypot({ux, uz});
    const double span = jsMax(LEASH_MIN_SPAN, hl);
    const double dirX = hl > 1e-4 ? ux / hl : jsSin(k.heading), dirZ = hl > 1e-4 ? uz / hl : jsCos(k.heading);
    const double dy = collar.y - hand.y;
    const double floor = p.y + LEASH_R;
    auto pts = [&](double a, std::vector<Vector3>* out) {
      double len = 0, px = 0, py = 0;
      for (int i = 0; i <= LEASH_N; i++) {
        const double s = (double)i / LEASH_N, x = span * s;
        const double y = jsMax(floor - hand.y, dy * s + a * x * (x - span) * grow);
        if (i > 0) len += jsHypot({x - px, y - py});
        px = x; py = y;
        const double xw = hl * s + (span - hl) * 2 * s * (1 - s);
        if (out) out->push_back(Vector3(hand.x + dirX * xw, hand.y + y, hand.z + dirZ * xw));
      }
      return len;
    };
    double lo = 0, hi = LEASH_A_MAX;
    if (pts(0, nullptr) < LEASH) {
      for (int it = 0; it < 18; it++) { const double mid = (lo + hi) / 2; if (pts(mid, nullptr) < LEASH) lo = mid; else hi = mid; }
    }
    k.lead[0] = jsHypot({hl, dy}); k.lead[1] = lo; k.hasLead = true;
    k.path.clear();
    pts(lo, &k.path);
    k.leashOn = grow > 0.05;
  }
};

}  // namespace dogs
}  // namespace geo
