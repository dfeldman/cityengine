// avatarkit/anim.hpp — avatarkit/src/anim/{qmath,ik,pose,poser,animator}.ts and the skeleton half of render/avatar.ts (rebuild: bones linked to nodes; update:
// the pose written onto the nodes), plus Babylon's Skeleton.prepare / _computeTransformMatrices for the 21 bones (bone local = ComposeToRef(1, q, p) as float32,
// final = local * parentFinal, skinning = inverseBind * final; the 22nd matrix is the identity). Same names as the TS, `// file.ts:line` tags per block, the
// maths in the same operation order on doubles (bjs.hpp: Babylon's Vector3/Quaternion/float32 Matrix). Compile with -ffp-contract=off.
// Not ported here: lounge/ride derived clips, expressions/hands (morph targets: no bones), FK (nothing in the poser reads it).
#pragma once
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <stdexcept>
#include <vector>

#include "../json.hpp"
#include "assets.hpp"
#include "bjs.hpp"
#include "mhbody.hpp"

namespace geo {
namespace avatarkit {

using bjs::Matrix;
using bjs::Quaternion;
using bjs::Vector3;

// ---------------------------------------------------------------------------------------------------------------- qmath.ts
inline Vector3 rotate(const Quaternion& q, const Vector3& v) { return bjs::rotateByQuaternion(v, q); }  // qmath.ts:11
inline Quaternion fromTo(const Vector3& a, const Vector3& b) {  // qmath.ts:16
  Vector3 an = a.normalizeToNew(), bn = b.normalizeToNew();
  double d = Vector3::Dot(an, bn);
  if (d < -0.999999) {
    Vector3 axis = Vector3::Cross(Vector3(1, 0, 0), an);
    if (axis.lengthSquared() < 1e-6) axis = Vector3::Cross(Vector3(0, 1, 0), an);
    return Quaternion::RotationAxis(axis.normalize(), M_PI);
  }
  return Quaternion::FromUnitVectors(an, bn);
}
inline Quaternion frameRotation(const Vector3& a1, const Vector3& a2, const Vector3& b1, const Vector3& b2) {  // qmath.ts:36
  Quaternion q1 = fromTo(a1, b1);
  Vector3 b1n = b1.normalizeToNew();
  Vector3 a2r = rotate(q1, a2);
  Vector3 a2p = a2r.subtract(b1n.scale(Vector3::Dot(a2r, b1n)));
  Vector3 b2p = b2.subtract(b1n.scale(Vector3::Dot(b2, b1n)));
  if (a2p.lengthSquared() < 1e-10 || b2p.lengthSquared() < 1e-10) return q1;
  double angle = jsAtan2(Vector3::Dot(Vector3::Cross(a2p, b2p), b1n), Vector3::Dot(a2p, b2p));
  Quaternion q2 = Quaternion::RotationAxis(b1n, angle);
  return q2.multiply(q1);
}
inline Quaternion axisAngle(const Vector3& axis, double angle) { return Quaternion::RotationAxis(axis.normalizeToNew(), angle); }  // qmath.ts:50
inline Quaternion ypr(double yaw, double pitch, double roll) {  // qmath.ts:56
  Quaternion qy = Quaternion::RotationAxis(Vector3(0, 1, 0), yaw);
  Quaternion qx = Quaternion::RotationAxis(Vector3(1, 0, 0), pitch);
  Quaternion qz = Quaternion::RotationAxis(Vector3(0, 0, 1), roll);
  return qy.multiply(qx).multiply(qz);
}
inline Quaternion toLocal(const Quaternion& parentWorld, const Quaternion& world) { return Quaternion::Inverse(parentWorld).multiply(world); }  // qmath.ts:63
inline Quaternion nlerp(const Quaternion& a, const Quaternion& b, double t) {  // qmath.ts:66
  double s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -1 : 1;
  Quaternion out;
  out.set(a.x + (b.x * s - a.x) * t, a.y + (b.y * s - a.y) * t, a.z + (b.z * s - a.z) * t, a.w + (b.w * s - a.w) * t);
  return out.normalize();
}
inline Vector3 fromV3(const V3& a) { return Vector3(a[0], a[1], a[2]); }  // qmath.ts:70

// ---------------------------------------------------------------------------------------------------------------- ik.ts
struct TwoBoneResult { Vector3 mid, end; Quaternion upper, lower; bool reached; };
inline TwoBoneResult solveTwoBone(const Vector3& root, const Vector3& target, double l1, double l2, const Vector3& pole, const Vector3& restDir1, const Vector3& restDir2,
                                  const Vector3& restHinge, double maxStretch = 0.999) {  // ik.ts:22
  Vector3 toT = target.subtract(root);
  double d = toT.length();
  Vector3 dir = d > 1e-9 ? toT.scale(1 / d) : Vector3(0, -1, 0);
  double maxD = (l1 + l2) * maxStretch;
  double minD = std::fabs(l1 - l2) + 1e-4;
  bool reached = d <= maxD && d >= minD;
  d = jsMin(maxD, jsMax(minD, d));
  Vector3 perp = pole.subtract(dir.scale(Vector3::Dot(pole, dir)));
  if (perp.lengthSquared() < 1e-10) {
    perp = Vector3::Cross(dir, Vector3(1, 0, 0));
    if (perp.lengthSquared() < 1e-10) perp = Vector3::Cross(dir, Vector3(0, 0, 1));
  }
  perp.normalize();
  double x = (l1 * l1 - l2 * l2 + d * d) / (2 * d);
  double h = std::sqrt(jsMax(0, l1 * l1 - x * x));
  Vector3 mid = root.add(dir.scale(x)).add(perp.scale(h));
  Vector3 end = root.add(dir.scale(d));
  Vector3 hinge = Vector3::Cross(dir, perp).normalize();
  Quaternion upper = frameRotation(restDir1, restHinge, mid.subtract(root), hinge);
  Quaternion lower = frameRotation(restDir2, restHinge, end.subtract(mid), hinge);
  return {mid, end, upper, lower, reached};
}

// ---------------------------------------------------------------------------------------------------------------- pose.ts
struct RestSkeleton {  // pose.ts:6
  std::array<int, N_BONES> parent{};
  std::array<Vector3, N_BONES> restPos, offset;
  const Rig* rig = nullptr;
  RestSkeleton() = default;
  explicit RestSkeleton(const Rig& r) : rig(&r) {
    for (int i = 0; i < N_BONES; i++) {
      int pi = PARENT[i];
      parent[i] = pi;
      Vector3 pos(r.joints[i][0], r.joints[i][1], r.joints[i][2]);
      restPos[i] = pos;
      offset[i] = pi < 0 ? pos : pos.subtract(restPos[pi]);
    }
  }
  const Vector3& pos(int i) const { return restPos[i]; }
};

struct Pose {  // pose.ts:45
  std::array<Quaternion, N_BONES> rot;
  Vector3 hipsOffset;
  Quaternion& get(int i) { return rot[i]; }
  void set(int i, const Quaternion& q) { rot[i].copyFrom(q); }
  Pose& copyFrom(const Pose& p) { for (int i = 0; i < N_BONES; i++) rot[i].copyFrom(p.rot[i]); hipsOffset.copyFrom(p.hipsOffset); return *this; }
  Pose& blend(const Pose& other, double t) {  // pose.ts:76 this = lerp(this, other, t)
    if (t <= 0) return *this;
    if (t >= 1) return copyFrom(other);
    for (int i = 0; i < N_BONES; i++) rot[i] = nlerp(rot[i], other.rot[i], t);
    Vector3::LerpToRef(hipsOffset, other.hipsOffset, t, hipsOffset);
    return *this;
  }
};

// ---------------------------------------------------------------------------------------------------------------- poser.ts
enum Side { LEFT = 0, RIGHT = 1 };
inline double sgn(Side s) { return s == RIGHT ? 1 : -1; }  // poser.ts:34
constexpr int THIGH_[2] = {THIGH_L, THIGH_R}, SHIN_[2] = {SHIN_L, SHIN_R}, FOOT_[2] = {FOOT_L, FOOT_R}, TOES_[2] = {TOES_L, TOES_R};
constexpr int SHOULDER_[2] = {SHOULDER_L, SHOULDER_R}, UPPERARM_[2] = {UPPERARM_L, UPPERARM_R}, FOREARM_[2] = {FOREARM_L, FOREARM_R}, HAND_[2] = {HAND_L, HAND_R};

inline double clampd(double x, double a, double b) { return x < a ? a : x > b ? b : x; }  // poser.ts:11
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline double smoothstep(double a, double b, double x) { double t = clampd((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }  // poser.ts:30
constexpr double TAU = M_PI * 2;

// poser.ts:42 GRIP_*
inline const Vector3& GRIP_DIR() { static const Vector3 v = Vector3(0.05, -0.5, 1).normalize(); return v; }
inline const Vector3& GRIP_PALM() {
  static const Vector3 v = Vector3(-0.15, -1, 0).subtract(GRIP_DIR().scale(Vector3::Dot(Vector3(-0.15, -1, 0), GRIP_DIR()))).normalize();
  return v;
}
inline const Vector3& GRIP_THUMB() { static const Vector3 v = Vector3::Cross(GRIP_PALM(), GRIP_DIR()).normalize(); return v; }
constexpr double REF_LEG = 0.85;          // poser.ts:46
constexpr double TOE_OUT = 0.05;          // poser.ts:48
constexpr double MAX_RUN_STANCE = 1.05;   // poser.ts:50

struct BikeFit {  // poser.ts:52
  double k = 0;
  Vector3 bb;
  double crank = 0, qFactor = 0;
  Vector3 hip, saddle, grip, wrist;
  double lean = 0, pelvisTilt = 0, wheelRadius = 0, rearZ = 0, frontZ = 0;
};

// JS Number.prototype.toFixed(2) as a string key (ties round up, as the spec's "larger n")
inline std::string toFixed2(double x) {
  char b[512];
  std::snprintf(b, sizeof b, "%.60f", x);
  std::string s = b;
  size_t dot = s.find('.');
  bool neg = s[0] == '-';
  std::string head = s.substr(0, dot + 3), rest = s.substr(dot + 3);
  bool up = !rest.empty() && rest[0] >= '5';  // exact expansion: >= .5 rounds the magnitude up (JS picks the larger n on a tie)
  if (up) {
    int i = (int)head.size() - 1;
    while (i >= 0) {
      if (head[i] == '.' || head[i] == '-') { i--; continue; }
      if (head[i] == '9') { head[i] = '0'; i--; } else { head[i]++; break; }
    }
    if (i < 0) head.insert(neg ? 1 : 0, "1");
  }
  bool zero = true;
  for (char c : head) if (c >= '1' && c <= '9') zero = false;
  if (zero && neg) head.erase(0, 1);  // (-0.001).toFixed(2) is "-0.00" in JS; kept only to compare keys, never negative here
  return head;
}

struct GaitParams {  // poser.ts:70
  double v = 0, runAmt = 0, grade = 0, stride = 0, duty = 0, lift = 0, kick = 0, heelStrike = 0, toeOff = 0, heelOff = 0, landFrac = 0, bob = 0, lean = 0, move = 0;
};
struct FootTarget { Vector3 ankle; double pitch = 0, yaw = 0, toe = 0; bool stance = false; double u = 0; };  // poser.ts:92
struct PelvisMotion { Quaternion rot; double x = 0, yaw = 0, roll = 0; };  // poser.ts:101

class BodyPoser {  // poser.ts:110
 public:
  std::string hipKey;
  std::vector<double> hipTable = std::vector<double>(1, 0.0);
  double L = 0;
  Vector3 restHips, restHipMid;
  Vector3 hip[2], legDir[2], legHinge[2], armDir[2], armHinge[2];
  Quaternion wristFlex[2];
  Vector3 toBall, toHeel;
  BikeFit fit;
  const RestSkeleton* rest = nullptr;

  BodyPoser() = default;
  explicit BodyPoser(const RestSkeleton& r) { init(r); }
  void init(const RestSkeleton& r) {  // poser.ts:134 constructor
    rest = &r;
    const Rig& rig = *r.rig;
    L = rig.thighLen + rig.shinLen;
    restHips = r.pos(HIPS);
    hip[0] = r.pos(THIGH_L); hip[1] = r.pos(THIGH_R);
    restHipMid = hip[0].add(hip[1]).scale(0.5);
    double s = rig.s;
    legDir[0] = fromV3({-rig.legDir[0], rig.legDir[1], rig.legDir[2]});
    legDir[1] = fromV3(rig.legDir);
    armDir[0] = fromV3({-rig.armDir[0], rig.armDir[1], rig.armDir[2]});
    armDir[1] = fromV3(rig.armDir);
    Vector3 fwd(0, 0, 1);
    legHinge[0] = Vector3::Cross(legDir[0], fwd).normalize();
    legHinge[1] = Vector3::Cross(legDir[1], fwd).normalize();
    armHinge[0] = Vector3::Cross(armDir[0], fwd.scale(-1)).normalize();
    armHinge[1] = Vector3::Cross(armDir[1], fwd.scale(-1)).normalize();
    for (int sd = 0; sd < 2; sd++) wristFlex[sd] = axisAngle(Vector3::Cross(armDir[sd], armHinge[sd].scale(-1)), 0.22);
    toBall = r.pos(TOES_R).subtract(r.pos(FOOT_R));
    toHeel = Vector3(0, 0.012 * s - rig.ankleH, -0.075 * s);
    fit = computeFit(0.72);
  }

  // ------------------------------------------------------------------------------------------------ shared parts
  void setHips(Pose& out, const Quaternion& qp, const Vector3& hipMid) {  // poser.ts:158
    out.set(HIPS, qp);
    Vector3 hipsPos = hipMid.add(rotate(qp, restHips.subtract(restHipMid)));
    hipsPos.subtractToRef(restHips, out.hipsOffset);
  }
  Vector3 hipJoint(Pose& out, Side side) {  // poser.ts:164
    const Quaternion& qp = out.get(HIPS);
    return restHips.add(out.hipsOffset).add(rotate(qp, hip[side].subtract(restHips)));
  }
  void leg(Pose& out, Side side, const Vector3& ankle, const Vector3& pole, double pitch, double yaw, double toeBend) {  // poser.ts:170
    const Rig& rig = *rest->rig;
    Quaternion qp = out.get(HIPS);
    TwoBoneResult res = solveTwoBone(hipJoint(out, side), ankle, rig.thighLen, rig.shinLen, pole, legDir[side], legDir[side], legHinge[side]);
    out.set(THIGH_[side], toLocal(qp, res.upper));
    out.set(SHIN_[side], toLocal(res.upper, res.lower));
    Quaternion foot = ypr(yaw, pitch, 0);
    out.set(FOOT_[side], toLocal(res.lower, foot));
    out.set(TOES_[side], axisAngle(Vector3(1, 0, 0), toeBend));
  }
  Vector3 anklePlanted(const Vector3& contact, double pitch, double yaw, double ground = 0) {  // poser.ts:188
    const Vector3& ref = pitch >= ground ? toBall : toHeel;
    Vector3 refPoint = contact.add(rotate(ypr(yaw, ground, 0), ref));
    return refPoint.subtract(rotate(ypr(yaw, pitch, 0), ref));
  }
  void spineChain(Pose& out, const Quaternion& qp, const Quaternion& spineW, const Quaternion& chestW, const Quaternion& neckW, const Quaternion& headW) {  // poser.ts:194
    out.set(SPINE, toLocal(qp, spineW));
    out.set(CHEST, toLocal(spineW, chestW));
    out.set(NECK, toLocal(chestW, neckW));
    out.set(HEAD, toLocal(neckW, headW));
  }
  void armSwing(Pose& out, Side side, const Quaternion& chestW, double swing, double abd, double elbow, double inward, double shrug, double protract = 0) {  // poser.ts:202
    double sx = sgn(side);
    Quaternion shoulderW = chestW.multiply(ypr(-sx * shrug * 0.5 - protract, 0, sx * shrug));
    out.set(SHOULDER_[side], toLocal(chestW, shoulderW));
    Vector3 u = rotate(axisAngle(Vector3(0, 0, 1), sx * abd), Vector3(0, -1, 0));
    u = rotate(axisAngle(Vector3(1, 0, 0), -swing), u);
    u = rotate(chestW, u);
    Vector3 toward = rotate(chestW, Vector3(-sx * inward, 0.15, 1).normalize());
    Vector3 h = Vector3::Cross(toward, u).normalize();
    Vector3 f = rotate(axisAngle(h, -elbow), u);
    Quaternion ua = frameRotation(armDir[side], armHinge[side], u, h);
    Quaternion fa = frameRotation(armDir[side], armHinge[side], f, h);
    out.set(UPPERARM_[side], toLocal(shoulderW, ua));
    out.set(FOREARM_[side], toLocal(ua, fa));
    out.set(HAND_[side], wristFlex[side]);
  }
  Vector3 shoulderJoint(Pose& out, Side side, const Quaternion& chestW) {  // poser.ts:221
    const RestSkeleton& r = *rest;
    const Quaternion& hipsW = out.get(HIPS);
    Vector3 hipsPos = restHips.add(out.hipsOffset);
    Quaternion spineW = hipsW.multiply(out.get(SPINE));
    Vector3 spinePos = hipsPos.add(rotate(hipsW, r.offset[SPINE]));
    Vector3 chestPos = spinePos.add(rotate(spineW, r.offset[CHEST]));
    Quaternion shoulderW = chestW.multiply(out.get(SHOULDER_[side]));
    Vector3 shoulderPos = chestPos.add(rotate(chestW, r.offset[SHOULDER_[side]]));
    return shoulderPos.add(rotate(shoulderW, r.offset[UPPERARM_[side]]));
  }
  void armReach(Pose& out, Side side, const Quaternion& chestW, const Vector3& wrist, const Vector3& pole, const Vector3& handDir, const Vector3& thumb) {  // poser.ts:233
    const Rig& rig = *rest->rig;
    out.set(SHOULDER_[side], Quaternion::Identity());
    Vector3 root = shoulderJoint(out, side, chestW);
    TwoBoneResult res = solveTwoBone(root, wrist, rig.upperArmLen, rig.forearmLen, pole, armDir[side], armDir[side], armHinge[side], 0.995);
    Quaternion shoulderW = chestW.multiply(out.get(SHOULDER_[side]));
    out.set(UPPERARM_[side], toLocal(shoulderW, res.upper));
    out.set(FOREARM_[side], toLocal(res.upper, res.lower));
    Quaternion hand = frameRotation(armDir[side], Vector3(0, 0, 1), handDir, thumb);
    out.set(HAND_[side], toLocal(res.lower, hand));
  }

  // ------------------------------------------------------------------------------------------------ idle
  void idle(Pose& out, double t, double breath = 1) {  // poser.ts:247
    const Rig& rig = *rest->rig;
    double s = rig.s;
    double shift = jsSin(t * 0.42);
    double hipY = restHipMid.y - 0.014 * s - 0.003 * s * jsSin(t * 0.8);
    Quaternion qp = ypr(0.03 * jsSin(t * 0.23), 0.02, 0.022 * shift);
    setHips(out, qp, Vector3(0.012 * s * shift, hipY, 0));
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double sx = sgn(side);
      Vector3 ankle(sx * (rig.hipHalf + 0.018 * s), rig.ankleH, sx * 0.012 * s);
      leg(out, side, ankle, Vector3(sx * 0.15, 0, 1), 0, sx * 0.12, 0);
    }
    double b = jsSin(t * 1.6) * breath;
    Quaternion spineW = qp.multiply(ypr(-0.015 * jsSin(t * 0.23), -0.02 + 0.006 * b, -0.015 * shift));
    Quaternion chestW = ypr(0, 0.005 * b - 0.01, 0);
    double look = 0.14 * jsSin(t * 0.21) * jsSin(t * 0.067 + 1);
    Quaternion neckW = ypr(look * 0.4, 0.02, 0);
    Quaternion headW = ypr(look, 0.04 * jsSin(t * 0.13) - 0.02, 0.02 * jsSin(t * 0.17));
    spineChain(out, qp, spineW, chestW, neckW, headW);
    double abd = armAbduction();
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double ph = side == RIGHT ? 0 : 1.3;
      armSwing(out, side, chestW, 0.04 + 0.025 * jsSin(t * 0.9 + ph), abd, 0.22 + 0.04 * jsSin(t * 0.7 + ph), 0.2, 0.01 * b);
    }
  }
  double armAbduction() {  // poser.ts:274
    const Rig& rig = *rest->rig;
    double armLen = rig.upperArmLen + rig.forearmLen;
    double hands = rig.hipOuter + (0.035 + 0.02 * rig.muscle + 0.015 * rig.build) * rig.s - rig.shoulderHalf;
    double elbowY = rig.joints[UPPERARM_R][1] - rig.upperArmLen;
    double elbows = torsoHalfWidth(rig, elbowY) + (0.05 + 0.015 * rig.build) * rig.s - rig.shoulderHalf;
    return jsMax(jsAsin(jsMin(0.6, jsMax(0, hands / armLen))), jsAsin(jsMin(0.6, jsMax(0, elbows / rig.upperArmLen)))) + 0.02;
  }

  // ------------------------------------------------------------------------------------------------ gait
  GaitParams gaitParams(double speed, double runAmt, double grade) {  // poser.ts:289
    GaitParams g;
    double L_ = L;
    double v = jsMax(0, speed);
    double step = stepLength(v, runAmt);
    double v0 = v * std::sqrt(REF_LEG / L_);
    double runDuty = jsMin(clampd(0.36 - 0.025 * (v0 - 3), 0.27, 0.38), (MAX_RUN_STANCE * L_) / (2 * step));
    g.v = v; g.runAmt = runAmt; g.grade = grade;
    g.stride = 2 * step;
    g.duty = lerpd(0.6, runDuty, runAmt);
    g.lift = lerpd(L_ * (0.05 + 0.025 * jsMin(v, 2)), L_ * (0.1 + 0.03 * jsMin(v, 6)), runAmt);
    g.kick = lerpd(0, L_ * (0.14 + 0.05 * jsMin(v, 6)), runAmt);
    g.heelStrike = lerpd(-0.38, -0.08, runAmt);
    g.toeOff = lerpd(1.0, 1.15, runAmt);
    g.heelOff = lerpd(0.32, 0.3, runAmt);
    g.landFrac = lerpd(0.43, 0.3, runAmt);
    g.bob = 0.03 * L_ * jsMin(1, v) * (1 - runAmt);
    g.lean = lerpd(0.03 + 0.025 * v, 0.1 + 0.022 * jsMin(v, 7), runAmt) + jsAtan(grade) * 0.6;
    g.move = jsMin(1, v / 0.8);
    return g;
  }
  PelvisMotion pelvis(double phase, const GaitParams& g) {  // poser.ts:301
    double p2 = TAU * phase;
    double off = p2 - TAU * g.duty * 0.5;
    double yaw = lerpd(0.07, 0.09, g.runAmt) * g.move * jsCos(p2);
    double roll = -lerpd(0.04, 0.025, g.runAmt) * g.move * jsCos(off);
    double x = -lerpd(0.014, 0.006, g.runAmt) * rest->rig->s * g.move * jsCos(off);
    return {ypr(yaw, g.lean * 0.3, roll), x, yaw, roll};
  }
  FootTarget foot(Side side, double psi, const GaitParams& g) {  // poser.ts:311
    const Rig& rig = *rest->rig;
    double s = rig.s;
    double sx = sgn(side);
    double yaw = sx * TOE_OUT;
    double x = sx * (rig.hipHalf * 0.82 + 0.006 * s);
    double zc = g.duty * g.stride * g.landFrac;
    double gradePitch = -jsAtan(g.grade);
    if (psi < g.duty) {
      double u = psi / g.duty;
      double z = zc - psi * g.stride;
      double pitch = g.heelStrike * (1 - smoothstep(0, lerpd(0.2, 0.16, g.runAmt), u));
      double rise = jsPow(smoothstep(g.heelOff, 1, u), 1.3) * g.toeOff;
      pitch += rise;
      Vector3 contact(x, rig.ankleH + g.grade * z, z);
      Vector3 ankle = anklePlanted(contact, pitch + gradePitch, yaw, gradePitch);
      return {ankle, pitch + gradePitch, yaw, -rise * 0.95, true, u};
    }
    double w = (psi - g.duty) / (1 - g.duty);
    double e = 0.5 - 0.5 * jsCos(M_PI * w);
    double z0 = zc - g.duty * g.stride;
    Vector3 end = anklePlanted(Vector3(x, rig.ankleH + g.grade * z0, z0), g.toeOff + gradePitch, yaw, gradePitch);
    Vector3 land = anklePlanted(Vector3(x, rig.ankleH + g.grade * zc, zc), g.heelStrike + gradePitch, yaw, gradePitch);
    double z = lerpd(end.z, land.z, w) + (e - w) * lerpd(g.stride, land.z - end.z, g.runAmt);
    double eh = lerpd(e, w, g.runAmt);
    double base = lerpd(end.y, land.y, eh) + g.grade * (z - lerpd(end.z, land.z, eh));
    double y = base + g.lift * jsPow(jsSin(M_PI * w), lerpd(1.25, 0.9, g.runAmt)) + g.kick * jsSin(M_PI * jsMin(1, w * 1.6)) * (1 - w);
    double pitch = lerpd(g.toeOff, g.heelStrike, smoothstep(0.0, 0.9, w)) + gradePitch;
    return {Vector3(lerpd(end.x, land.x, e), y, z), pitch, yaw, -0.95 * g.toeOff * (1 - smoothstep(0, 0.5, w)), false, w};
  }
  static std::vector<double> blur(const std::vector<double>& a, int passes) {  // poser.ts:14
    size_t n = a.size();
    std::vector<double> cur = a;
    for (int p = 0; p < passes; p++) {
      std::vector<double> next(n);
      for (size_t i = 0; i < n; i++) next[i] = 0.25 * cur[(i + n - 1) % n] + 0.5 * cur[i] + 0.25 * cur[(i + 1) % n];
      cur = next;
    }
    return cur;
  }
  std::vector<double> hipCurve(const GaitParams& g) {  // poser.ts:348
    const int N = 64;
    double amp = g.bob;
    double T = jsMin(g.stride / jsMax(g.v, 0.01), 0.8), ts = g.duty * T, tf = jsMax(0, 0.5 - g.duty) * T;
    double flightH = (9.81 * tf * tf) / 8, sink = (9.81 * tf * ts) / (2 * M_PI);
    auto runWave = [&](double phase) -> double {
      double s = std::fmod(std::fmod(phase, 0.5) + 0.5, 0.5);
      if (s < g.duty) return -sink * jsSin((M_PI * s) / g.duty);
      double w = (s - g.duty) / (0.5 - g.duty);
      return 4 * flightH * w * (1 - w);
    };
    auto wave = [&](double phase) -> double { return amp * jsCos(4 * M_PI * (phase - 0.25)) + g.runAmt * runWave(phase); };
    std::vector<double> limit(N);
    for (int i = 0; i < N; i++) limit[i] = hipLimit(pelvis((double)i / N, g), feet((double)i / N, g), g);
    double top = restHipMid.y + 0.04 * rest->rig->s;
    for (int i = 0; i < N; i++) top = jsMin(top, limit[i] - wave((double)i / N) - 0.004 * rest->rig->s);
    std::vector<double> cap(N);
    for (int i = 0; i < N; i++) cap[i] = jsMin(top + wave((double)i / N), limit[i]);
    double offs[2] = {std::fmod(g.duty, 1), std::fmod(g.duty + 0.5, 1)};
    for (double off : offs) {
      double x = off * N;
      int i = (int)std::fmod(std::floor(x), N), j = (i + 1) % N;
      double f = x - std::floor(x);
      double over = (1 - f) * cap[i] + f * cap[j] - hipLimit(pelvis(off, g), feet(off, g), g);
      if (over > 0) { cap[i] -= over; cap[j] -= over; }
    }
    std::vector<double> H = blur(cap, 5);
    std::vector<double> excess(N);
    for (int i = 0; i < N; i++) excess[i] = jsMax(0, H[i] - cap[i]);
    std::vector<double> wide(N);
    for (int i = 0; i < N; i++) {
      double m = 0;
      for (int k = -3; k <= 3; k++) m = jsMax(m, excess[(i + k + N) % N]);
      wide[i] = m;
    }
    std::vector<double> fix = blur(wide, 3);
    std::vector<double> out(N);
    for (int i = 0; i < N; i++) out[i] = H[i] - fix[i];
    return out;
  }
  std::array<FootTarget, 2> feet(double phase, const GaitParams& g) {  // poser.ts:411
    return {foot(LEFT, std::fmod(phase, 1), g), foot(RIGHT, std::fmod(phase + 0.5, 1), g)};
  }
  double hipLimit(const PelvisMotion& pm, const std::array<FootTarget, 2>& feet_, const GaitParams& g) {  // poser.ts:421
    double h = INFINITY;
    for (int sd = 0; sd < 2; sd++) {
      const FootTarget& f = feet_[sd];
      double r = L * (lerpd(0.997, 0.99, g.runAmt) - g.runAmt * (0.005 + (f.stance ? 0.055 * jsSin(M_PI * f.u) : 0)));
      Vector3 o = rotate(pm.rot, hip[sd].subtract(restHipMid));
      double horiz = jsMin(r * 0.999, jsHypot({pm.x + o.x - f.ankle.x, o.z - f.ankle.z}));
      h = jsMin(h, f.ankle.y - o.y + std::sqrt(r * r - horiz * horiz));
    }
    return h;
  }
  double hipAt(double phase) {  // poser.ts:437
    const std::vector<double>& H = hipTable;
    int N = (int)H.size();
    double x = (std::fmod(std::fmod(phase, 1) + 1, 1)) * N;
    int i = (int)std::fmod(std::floor(x), N);
    double t = x - std::floor(x);
    double p0 = H[(i + N - 1) % N], p1 = H[i], p2 = H[(i + 1) % N], p3 = H[(i + 2) % N];
    return p1 + 0.5 * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
  }
  void gait(Pose& out, double phase, double speed, double runAmt, double grade, double t) {  // poser.ts:453
    double v = jsMax(0, speed);
    GaitParams g = gaitParams(v, runAmt, grade);
    std::string key = toFixed2(v) + "|" + toFixed2(runAmt) + "|" + toFixed2(grade);
    if (key != hipKey) { hipKey = key; hipTable = hipCurve(g); }
    double lean = g.lean;
    double armAmp = lerpd(0.12 + 0.12 * jsMin(v, 2), 0.36 + 0.05 * jsMin(v, 7), runAmt);
    double elbow = lerpd(0.3 + 0.08 * v, 1.32, runAmt);
    double chestYaw = lerpd(0.12, 0.14, runAmt) * g.move;
    double protract = lerpd(0.09, 0.03, runAmt) * g.move;
    double p2 = TAU * phase;
    PelvisMotion pm = pelvis(phase, g);
    double pelvisYaw = pm.yaw, pelvisRoll = pm.roll;
    Quaternion qp = pm.rot;
    std::array<FootTarget, 2> feet_ = feet(phase, g);
    setHips(out, qp, Vector3(pm.x, jsMin(hipAt(phase), hipLimit(pm, feet_, g)), 0));
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double sx = sgn(side);
      const FootTarget& f = feet_[sd];
      Vector3 pole = rotate(ypr(pelvisYaw, 0, 0), Vector3(sx * 0.08, 0, 1));
      leg(out, side, f.ankle, pole, f.pitch, f.yaw, f.toe);
    }
    Quaternion spineW = qp.multiply(ypr(-pelvisYaw * 0.5, lean * 0.35, -pelvisRoll * 0.5));
    Quaternion chestW = ypr(-chestYaw * jsCos(p2), lean * 0.7, -pelvisRoll * 0.6);
    double nod = 0.02 * jsCos(2 * p2) * (0.5 + runAmt);
    Quaternion neckW = ypr(-chestYaw * jsCos(p2) * 0.5, lean * 0.45, 0);
    Quaternion headW = ypr(0.02 * jsSin(t * 0.3), -0.02 + nod + lerpd(0.02, 0.06, runAmt), 0);
    spineChain(out, qp, spineW, chestW, neckW, headW);
    double abd = armAbduction() + 0.04 * runAmt;
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double sx = sgn(side);
      double fwd = jsPow((1 + sx * jsCos(p2)) / 2, 2);
      double swing = sx * armAmp * jsCos(p2) + lerpd(0.04, 0.08, runAmt);
      double e = elbow + lerpd(0.3, 0.6, runAmt) * fwd;
      double inward = lerpd(0.2, 0.3, runAmt) * (0.15 + 0.85 * fwd);
      armSwing(out, side, chestW, swing, abd, e, inward, 0.03 * runAmt * jsCos(p2) * sx, protract * jsCos(p2));
    }
  }
  double stepLength(double speed, double runAmt) {  // poser.ts:511
    double v = jsMax(0, speed);
    double walk = L * clampd(0.36 + 0.32 * v, 0.36, 0.98);
    double v0 = v * std::sqrt(REF_LEG / L);
    double run = jsMax(walk, (L / REF_LEG) * (v0 / clampd(2.45 + 0.1 * v0, 2.5, 3.3)));
    return lerpd(walk, run, runAmt);
  }

  // ------------------------------------------------------------------------------------------------ cycling
  struct Pedal { Vector3 ankle; double pitch; };
  Pedal pedalAnkle(const BikeFit& fit_, Side side, double a) {  // poser.ts:524
    double s = rest->rig->s;
    Vector3 pedal(sgn(side) * fit_.qFactor, fit_.bb.y + fit_.crank * jsCos(a), fit_.bb.z + fit_.crank * jsSin(a));
    double pitch = 0.2 - 0.13 * jsCos(a) + 0.05 * jsSin(a);
    Quaternion q = ypr(0, pitch, 0);
    Vector3 ball = pedal.add(rotate(q, Vector3(0, 0.018 * s + 0.012, 0)));
    return {ball.subtract(rotate(q, toBall)), pitch};
  }
  Vector3 probeShoulder(const BikeFit& f) {  // poser.ts:608 PoseProbe.shoulder
    const RestSkeleton& r = *rest;
    Quaternion qp = ypr(0, f.pelvisTilt, 0);
    Vector3 hipsPos = f.hip.add(rotate(qp, restHips.subtract(restHipMid)));
    Quaternion spineW = qp.multiply(ypr(0, (f.lean - f.pelvisTilt) * 0.45, 0));
    Quaternion chestW = ypr(0, f.lean * 0.95, 0);
    Vector3 spinePos = hipsPos.add(rotate(qp, r.offset[SPINE]));
    Vector3 chestPos = spinePos.add(rotate(spineW, r.offset[CHEST]));
    Vector3 shoulderPos = chestPos.add(rotate(chestW, r.offset[SHOULDER_R]));
    return shoulderPos.add(rotate(chestW, r.offset[UPPERARM_R]));
  }
  BikeFit computeFit(double lean) {  // poser.ts:533
    const Rig& rig = *rest->rig;
    double s = rig.s;
    double k = clampd(rig.height / 1.75, 0.78, 1.18);
    double crank = 0.17 * k;
    Vector3 bb(0, 0.29 * k, 0);
    double qFactor = rig.hipHalf * 0.72 + 0.045 * s;
    BikeFit f;
    f.k = k; f.bb = bb; f.crank = crank; f.qFactor = qFactor; f.hip = Vector3::Zero(); f.saddle = Vector3::Zero(); f.grip = Vector3::Zero(); f.wrist = Vector3::Zero();
    f.lean = lean; f.pelvisTilt = lean * 0.42; f.wheelRadius = 0.34 * k; f.rearZ = -0.41 * k; f.frontZ = 0.6 * k;
    Vector3 dir(0, jsSin(1.274), -jsCos(1.274));
    double target = 0.93 * L;
    double lo = 0.3 * L, hi = 1.3 * L;
    for (int it = 0; it < 30; it++) {
      double mid = (lo + hi) / 2;
      Vector3 hip_ = bb.add(dir.scale(mid));
      double far = 0;
      for (int i = 0; i < 36; i++) {
        Pedal p = pedalAnkle(f, RIGHT, ((double)i / 36) * TAU);
        far = jsMax(far, Vector3::Distance(Vector3(rig.hipHalf, hip_.y, hip_.z), p.ankle));
      }
      if (far > target) hi = mid; else lo = mid;
    }
    f.hip = bb.add(dir.scale(lo));
    f.saddle = f.hip.add(Vector3(0, -(restHipMid.y - rig.crotchY) * 0.95, -0.03 * s));
    Vector3 shoulder = probeShoulder(f);
    double armLen = rig.upperArmLen + rig.forearmLen;
    double reach = 0.9 * armLen;
    double wy = f.saddle.y + 0.03 * k + 0.055 * s;
    double dy = jsMin(reach * 0.98, shoulder.y - wy);
    double dz = std::sqrt(jsMax(0, reach * reach - dy * dy));
    f.wrist = Vector3(shoulder.x + 0.03 * s, shoulder.y - dy, shoulder.z + dz);
    f.grip = f.wrist.add(GRIP_DIR().scale(0.42 * rig.handLen)).add(GRIP_PALM().scale(0.026 * s));
    return f;
  }
  void cycle(Pose& out, double crank, double effort, double t) {  // poser.ts:571
    const BikeFit& fit_ = fit;
    const Rig& rig = *rest->rig;
    double s = rig.s;
    double rock = (0.015 + 0.035 * effort) * jsSin(crank);
    double bounce = 0.004 * s * jsCos(2 * crank) * (0.3 + effort);
    double lean = fit_.lean + 0.08 * effort;
    Quaternion qp = ypr(0.012 * jsSin(crank), fit_.pelvisTilt + 0.03 * effort, rock);
    setHips(out, qp, fit_.hip.add(Vector3(0, bounce, 0)));
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double sx = sgn(side);
      double a = crank + (side == RIGHT ? 0 : M_PI);
      Pedal p = pedalAnkle(fit_, side, a);
      leg(out, side, p.ankle, Vector3(sx * 0.06, 0.25, 1), p.pitch, 0, 0);
    }
    double breath = jsSin(t * (1.6 + 1.4 * effort));
    Quaternion spineW = qp.multiply(ypr(0, (lean - fit_.pelvisTilt) * 0.45 + 0.005 * breath, -rock * 0.4));
    Quaternion chestW = ypr(-0.02 * jsSin(crank) * (0.5 + effort), lean * 0.95 + 0.004 * breath, -rock * 0.9);
    Quaternion neckW = ypr(0, lean * 0.35, 0);
    Quaternion headW = ypr(0.015 * jsSin(t * 0.4), -0.1, 0);
    spineChain(out, qp, spineW, chestW, neckW, headW);
    for (int sd = 0; sd < 2; sd++) {
      Side side = (Side)sd;
      double sx = sgn(side);
      Vector3 wrist(sx * fit_.wrist.x, fit_.wrist.y, fit_.wrist.z);
      Vector3 handDir(sx * GRIP_DIR().x, GRIP_DIR().y, GRIP_DIR().z);
      Vector3 thumb(sx * GRIP_THUMB().x, GRIP_THUMB().y, GRIP_THUMB().z);
      armReach(out, side, chestW, wrist, Vector3(sx * 1, -0.5, -0.5), handDir, thumb);
    }
  }
};


// ---------------------------------------------------------------------------------------------------------------- clips.ts
// Motion clips (Quaternius' Universal Animation Library, public/mh/anim/ual.json) retargeted onto our rig. loadClips() also runs lounge.ts addLoungeClips in the TS (the
// derived Lie_*/Sit_* clips) and the game calls addRideClips for two-wheelers: neither is ported (the crowd and the cafe diners play native clips only).
struct Clip { int frames = 0; bool loop = false; std::vector<double> rot, hips; };  // clips.ts:18
struct ClipSet {  // clips.ts:30
  std::string source;
  double fps = 30, hipHeight = 1;
  std::vector<std::string> bones;
  std::array<V3, N_BONES> restDirs{};
  std::map<std::string, Clip> clips;
  const Clip* find(const std::string& n) const { auto it = clips.find(n); return it == clips.end() ? nullptr : &it->second; }
};
inline ClipSet loadClipSet(const std::string& path) {  // clips.ts:41 loadClips (readJson('anim/ual.json'), no lounge clips)
  Json j = Json::parse(akReadFile(path));
  ClipSet s;
  s.source = j["source"].s; s.fps = j["fps"].n; s.hipHeight = j["hipHeight"].n;
  for (auto& b : j["bones"].a) s.bones.push_back(b.s);
  for (int i = 0; i < N_BONES; i++) { const Json& d = j["restDirs"][BONES[i]]; s.restDirs[i] = {d[0].n, d[1].n, d[2].n}; }
  for (auto& kv : j["clips"].o) {
    Clip c; c.frames = (int)kv.second["frames"].n; c.loop = kv.second["loop"].b;
    for (auto& x : kv.second["rot"].a) c.rot.push_back(x.n);
    for (auto& x : kv.second["hips"].a) c.hips.push_back(x.n);
    s.clips[kv.first] = std::move(c);
  }
  return s;
}
inline const ClipSet& loadClips() { static ClipSet s = loadClipSet(assetRootRef() + "anim/ual.json"); return s; }

class ClipRetarget {  // clips.ts:56
 public:
  std::array<Quaternion, N_BONES> align, world;
  std::array<int, N_BONES> slot{};
  double hipScale = 1;
  Quaternion qa, qb;
  const ClipSet* set;

  ClipRetarget(const ClipSet& set_, const Rig& rig) : set(&set_) {
    for (int i = 0; i < N_BONES; i++) slot[i] = -1;
    for (size_t i = 0; i < set->bones.size(); i++) { int b = boneIndex(set->bones[i]); if (b >= 0) slot[b] = (int)i; }
    // each bone's direction: toward its child's joint; leaves continue their parent's (clips.ts:46)
    int tip[N_BONES], leafFrom[N_BONES];
    for (int i = 0; i < N_BONES; i++) tip[i] = leafFrom[i] = -1;
    tip[HIPS] = SPINE; tip[SPINE] = CHEST; tip[CHEST] = NECK; tip[NECK] = HEAD;
    tip[SHOULDER_R] = UPPERARM_R; tip[UPPERARM_R] = FOREARM_R; tip[FOREARM_R] = HAND_R;
    tip[SHOULDER_L] = UPPERARM_L; tip[UPPERARM_L] = FOREARM_L; tip[FOREARM_L] = HAND_L;
    tip[THIGH_R] = SHIN_R; tip[SHIN_R] = FOOT_R; tip[FOOT_R] = TOES_R;
    tip[THIGH_L] = SHIN_L; tip[SHIN_L] = FOOT_L; tip[FOOT_L] = TOES_L;
    leafFrom[HEAD] = NECK; leafFrom[HAND_R] = FOREARM_R; leafFrom[HAND_L] = FOREARM_L; leafFrom[TOES_R] = FOOT_R; leafFrom[TOES_L] = FOOT_L;
    bool limb[N_BONES] = {};
    for (int b : {UPPERARM_L, UPPERARM_R, FOREARM_L, FOREARM_R, HAND_L, HAND_R, THIGH_L, THIGH_R, SHIN_L, SHIN_R, FOOT_L, FOOT_R, TOES_L, TOES_R}) limb[b] = true;
    for (int b = 0; b < N_BONES; b++) {
      int from = leafFrom[b] >= 0 ? leafFrom[b] : b, to = leafFrom[b] >= 0 ? b : tip[b];
      const V3& jt = rig.joints[to]; const V3& jf = rig.joints[from];
      Vector3 ours = Vector3(jt[0] - jf[0], jt[1] - jf[1], jt[2] - jf[2]).normalize();
      Vector3 theirs = Vector3(set->restDirs[b][0], set->restDirs[b][1], set->restDirs[b][2]).normalize();
      Quaternion q;
      if (limb[b]) q = Quaternion::FromUnitVectors(ours, theirs);
      align[b] = q;
      world[b] = Quaternion();
    }
    hipScale = rig.joints[HIPS][1] / set->hipHeight;
  }
  bool has(const std::string& n) const { return set->find(n) != nullptr; }
  double duration(const std::string& n) const { const Clip* c = set->find(n); return c ? c->frames / set->fps : 0; }  // clips.ts:99
  // clips.ts:105 pose: the clip's pose at time t (loops wrap, others hold their last frame) into `out`
  void pose(Pose& out, const std::string& name, double t) {
    const Clip* c = set->find(name);
    if (!c) return;
    size_t n = set->bones.size();
    double f = t * set->fps;
    f = c->loop ? std::fmod(std::fmod(f, c->frames) + c->frames, c->frames) : jsMax(0, jsMin(c->frames - 1, f));
    int f0 = (int)std::floor(f), f1 = c->loop ? (f0 + 1) % c->frames : (int)jsMin(c->frames - 1, f0 + 1);
    double u = f - f0;
    for (int b = 0; b < N_BONES; b++) {
      size_t k = slot[b];
      size_t a = 4 * (f0 * n + k), z = 4 * (f1 * n + k);
      qa.set(c->rot[a], c->rot[a + 1], c->rot[a + 2], c->rot[a + 3]);
      qb.set(c->rot[z], c->rot[z + 1], c->rot[z + 2], c->rot[z + 3]);
      Quaternion& w = world[b];
      Quaternion::SlerpToRef(qa, qb, u, w);
      w.multiplyToRef(align[b], w);
      int p = PARENT[b];
      Quaternion& local = out.rot[b];
      if (p >= 0) { local = Quaternion::Inverse(world[p]); local.multiplyToRef(w, local); }
      else local.copyFrom(w);
    }
    size_t h0 = 3 * f0, h1 = 3 * f1;
    out.hipsOffset.set((c->hips[h0] + (c->hips[h1] - c->hips[h0]) * u) * hipScale, (c->hips[h0 + 1] + (c->hips[h1 + 1] - c->hips[h0 + 1]) * u) * hipScale,
                       (c->hips[h0 + 2] + (c->hips[h1 + 2] - c->hips[h0 + 2]) * u) * hipScale);
  }
};

// ---------------------------------------------------------------------------------------------------------------- animator.ts
enum class MotionMode { Idle, Walk, Run, Cycle };
struct Motion {  // animator.ts:12
  MotionMode mode = MotionMode::Idle;
  double speed = 0, cadence = 0;
  bool hasCrank = false;
  double crank = 0;  // (null in the TS: hasCrank false)
  double effort = 0.3, grade = 0;
};
// Partial<Motion>: only the fields a caller names
struct MotionPatch {
  bool m_mode = false, m_speed = false, m_cadence = false, m_crank = false, m_effort = false, m_grade = false;
  Motion v;
  MotionPatch& mode(MotionMode x) { m_mode = true; v.mode = x; return *this; }
  MotionPatch& speed(double x) { m_speed = true; v.speed = x; return *this; }
  MotionPatch& cadence(double x) { m_cadence = true; v.cadence = x; return *this; }
  MotionPatch& crank(double x) { m_crank = true; v.hasCrank = true; v.crank = x; return *this; }
  MotionPatch& effort(double x) { m_effort = true; v.effort = x; return *this; }
  MotionPatch& grade(double x) { m_grade = true; v.grade = x; return *this; }
};

inline double approachd(double x, double target, double rate, double dt) { return x + (target - x) * (1 - jsExp(-rate * dt)); }  // animator.ts:32

class Animator {  // animator.ts:34
 public:
  Motion motion;
  RestSkeleton rest;
  BodyPoser poser;
  Pose out, a, b, c;
  double time = 0, phase = 0, crankAngle = 0, speed = 0, runW = 0, cycleW = 0;
  bool bound = false;
  const Rig* rig = nullptr;

  void bind(const Rig& r) {  // animator.ts:59
    bool keepCycle = bound;
    rest = RestSkeleton(r);
    poser.init(rest);
    out = Pose(); a = Pose(); b = Pose(); c = Pose();
    rig = &r;
    clips = clipSet ? std::make_unique<ClipRetarget>(*clipSet, r) : nullptr;  // animator.ts:68
    if (!keepCycle) cycleW = motion.mode == MotionMode::Cycle ? 1 : 0;
    bound = true;
  }
  void set(const MotionPatch& p) {  // animator.ts:104
    if (p.m_mode) motion.mode = p.v.mode;
    if (p.m_speed) motion.speed = p.v.speed;
    if (p.m_cadence) motion.cadence = p.v.cadence;
    if (p.m_crank) { motion.hasCrank = true; motion.crank = p.v.crank; }
    if (p.m_effort) motion.effort = p.v.effort;
    if (p.m_grade) motion.grade = p.v.grade;
  }
  const BikeFit& fit() const { return poser.fit; }
  double crank() const { return crankAngle; }
  double cycling() const { return cycleW; }
  double gaitPhase() const { return phase; }
  void snap() {  // animator.ts:136
    const Motion& m = motion;
    cycleW = m.mode == MotionMode::Cycle ? 1 : 0;
    speed = m.mode == MotionMode::Idle ? 0 : m.speed;
    runW = runTarget(speed);
  }
  double runTarget(double sp) const {  // animator.ts:143
    switch (motion.mode) {
      case MotionMode::Run: return smoothstep(0.4, 1.0, sp);
      case MotionMode::Walk: return smoothstep(2.4, 2.9, sp);
      default: return 0;
    }
  }
  // motion clips (animator.ts:50): one plays over the procedural pose, fading in and out
  struct ClipState { std::string name; double t = 0, speed = 1; };
  const ClipSet* clipSet = nullptr;
  std::unique_ptr<ClipRetarget> clips;
  std::shared_ptr<ClipState> clip, lastClip = std::make_shared<ClipState>();  // (shared: the TS's lastClip is the very object clip was)
  std::vector<std::string> queue;
  double clipW = 0;
  void useClips(const ClipSet* cs) {  // animator.ts:85
    clipSet = cs;
    clips = cs && rig ? std::make_unique<ClipRetarget>(*cs, *rig) : nullptr;
  }
  // animator.ts:97 play: names in order (one-shots run straight into the next); empty stops
  void play(const std::vector<std::string>& names, bool hasSpeed = false, double spd = 1) {
    if (names.empty()) { clip = nullptr; queue.clear(); return; }
    for (auto& n : names) if (!clipSet || !clipSet->find(n)) throw std::runtime_error("no motion clip " + n + " (useClips first)");
    queue.assign(names.begin() + 1, names.end());
    if (clip && clip->name == names[0]) { if (hasSpeed) clip->speed = spd; return; }
    clip = std::make_shared<ClipState>(); clip->name = names[0]; clip->t = 0; clip->speed = hasSpeed ? spd : 1;
  }
  void play(const std::string& name) { play(std::vector<std::string>{name}); }
  Pose& update(double dt);    // animator.ts:151
};

inline Pose& Animator::update(double dt) {
  const Motion& m = motion;
  time += dt;
  double t = time;
  cycleW = jsMin(1, jsMax(0, cycleW + (m.mode == MotionMode::Cycle ? dt : -dt) / 0.35));
  double targetSpeed = m.mode == MotionMode::Idle || m.mode == MotionMode::Cycle ? 0 : jsMax(0, m.speed);
  speed = approachd(speed, targetSpeed, 5, dt);
  runW = approachd(runW, runTarget(speed), 4, dt);
  double moveW = smoothstep(0.02, 0.3, speed);
  if (speed > 0.005) {
    double stride = 2 * poser.stepLength(speed, runW);
    phase = std::fmod(phase + (dt * speed) / stride, 1);
  }
  if (m.hasCrank && std::isfinite(m.crank)) crankAngle = m.crank;
  else crankAngle = std::fmod(crankAngle + (dt * jsMax(0, m.cadence) * M_PI * 2) / 60, M_PI * 2);
  if (cycleW < 1) {
    poser.idle(out, t, 1 + m.effort);
    if (moveW > 0) {
      poser.gait(a, phase, speed, runW, m.grade, t);
      out.blend(a, moveW);
    }
  }
  if (cycleW > 0) {
    poser.cycle(b, crankAngle, m.effort, t);
    if (cycleW >= 1) out.copyFrom(b);
    else out.blend(b, smoothstep(0, 1, cycleW));
  }
  // a motion clip over it all (animator.ts:176)
  if (clip && clips) {
    clip->t += dt * clip->speed;
    const Clip* cl = clipSet->find(clip->name);
    if (!cl->loop && clip->t >= clips->duration(clip->name)) {
      if (!queue.empty()) { auto nx = std::make_shared<ClipState>(); nx->name = queue.front(); nx->t = 0; nx->speed = clip->speed; queue.erase(queue.begin()); clip = nx; }
      else clip = nullptr;
    }
  }
  clipW = jsMin(1, jsMax(0, clipW + (clip ? dt : -dt) / 0.25));
  if (clipW > 0 && clips) {
    const ClipState& cs = clip ? *clip : *lastClip;
    clips->pose(c, cs.name, cs.t);
    if (clip) lastClip = clip;
    if (clipW >= 1) out.copyFrom(c);
    else out.blend(c, smoothstep(0, 1, clipW));
  }
  return out;
}

// ---------------------------------------------------------------------------------------------------------------- render/avatar.ts: the skeleton
// A Babylon Skeleton of the 21 bones, each linked to a TransformNode whose local position / rotation quaternion the animation writes (avatar.ts:343 rebuild,
// :193 update); skeleton.prepare() copies them into the bones' local matrices and _computeTransformMatrices multiplies it out.
constexpr int BONE_MATRIX_FLOATS = (N_BONES + 1) * 16;  // 22 matrices: the 21 bones then the identity (skeleton.js:422)

class AvatarRig {
 public:
  Rig rig;
  Animator animator;
  std::array<Vector3, N_BONES> nodePos;
  std::array<Quaternion, N_BONES> nodeQuat;
  std::array<Matrix, N_BONES> invBind;

  AvatarRig() = default;
  explicit AvatarRig(const Rig& r) { rebuild(r); }
  AvatarRig(const AvatarRig&) = delete;
  AvatarRig& operator=(const AvatarRig&) = delete;
  void rebuild(const Rig& r) {  // avatar.ts:343
    rig = r;
    std::array<Matrix, N_BONES> absBind;
    for (int i = 0; i < N_BONES; i++) {
      int p = PARENT[i];
      V3 j = rig.joints[i], pj = p >= 0 ? rig.joints[p] : V3{0, 0, 0};
      Matrix bind = Matrix::Translation(j[0] - pj[0], j[1] - pj[1], j[2] - pj[2]);
      if (p >= 0) bind.multiplyToRef(absBind[p], absBind[i]); else absBind[i] = bind;
      absBind[i].invertToRef(invBind[i]);
      nodePos[i].set(j[0] - pj[0], j[1] - pj[1], j[2] - pj[2]);
      nodeQuat[i] = Quaternion::Identity();
    }
    animator.bind(rig);
  }
  void setMotion(const MotionPatch& m) { animator.set(m); }
  void update(double dt) {  // avatar.ts:193 (blink / hand morphs touch no bone)
    const Pose& pose = animator.update(jsMin(dt, 0.1));
    for (int i = 0; i < N_BONES; i++) nodeQuat[i].copyFrom(pose.rot[i]);
    const V3& hrest = rig.joints[HIPS];
    nodePos[HIPS].set(hrest[0] + pose.hipsOffset.x, hrest[1] + pose.hipsOffset.y, hrest[2] + pose.hipsOffset.z);
  }
  // skeleton.prepare(true) + getTransformMatrices: (bones+1) * 16 floats
  void boneMatrices(float* outm) const {
    std::array<Matrix, N_BONES> fin;
    for (int i = 0; i < N_BONES; i++) {
      Matrix local;
      Matrix::ComposeToRef(Vector3(1, 1, 1), nodeQuat[i].x, nodeQuat[i].y, nodeQuat[i].z, nodeQuat[i].w, nodePos[i], local);  // bone.js _compose
      int p = PARENT[i];
      if (p >= 0) local.multiplyToRef(fin[p], fin[i]); else fin[i] = local;
      invBind[i].multiplyToArray(fin[i], outm + i * 16);
    }
    Matrix id = Matrix::Identity();
    for (int k = 0; k < 16; k++) outm[N_BONES * 16 + k] = id.m[k];
  }
};

}  // namespace avatarkit
}  // namespace geo
