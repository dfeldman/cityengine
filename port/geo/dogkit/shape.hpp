// shape.hpp — assetkit/dogkit/src/shape.ts: the body's soft primitives, hung off the rig (torso stations, neck, head, legs, paws, tail, coat volume). Constants are the TS's tuning knobs.
#pragma once
#include <functional>
#include "sdf.hpp"
namespace geo { namespace dogs {
/** fluent PrimSpec builder: a TS object literal's optional keys */
struct PB {
  PrimSpec p;
  PB(const V3& a, const V3& b, double ra, double rb, double k, const std::string& bone, int region) { p.a = a; p.b = b; p.ra = ra; p.rb = rb; p.k = k; p.bone = boneIndexOf(bone); p.region = region; }
  PB& sx(double v) { p.sx = v; return *this; }
  PB& sy(double v) { p.sy = v; return *this; }
  PB& sz(double v) { p.sz = v; return *this; }
  PB& up(const V3& v) { p.up = v; return *this; }
  PB& bone(const std::string& n) { p.bone = boneIndexOf(n); return *this; }
  PB& bone2(const std::string& n) { p.bone2 = boneIndexOf(n); return *this; }
  PB& fur(double v) { p.fur = v; return *this; }
  PB& k(double v) { p.k = v; return *this; }
  PB& sub() { p.sub = true; return *this; }
  operator const PrimSpec&() const { return p; }
};
using PushFn = std::function<void(const PrimSpec&)>;
constexpr double BULK = 0.45;   // shape.ts:20

inline PrimSpec scaleSphere(const V3& c, const V3& r, const V3& up, const V3& fwd, double k, const std::string& bone, int region, double fur) {   // shape.ts:152
  PB b(c, madd(c, fwd, 1e-6), 1, 1, k, bone, region);
  b.sx(r[0]).sy(r[1]).sz(r[2]).up(up).fur(fur); b.p.unit = true;
  return b.p;
}

inline void head(const Rig& rig, const PushFn& push) {   // shape.ts:83
  const DogSpec& sp = rig.spec;
  const Frame& f = rig.headFrame;
  const double sk = rig.skullLen, M = rig.muzzleLen / sk;
  const double sw = sp.skullWidth, nw = sp.snoutWidth, st = sp.stop, jw = sp.jowls;
  auto P = [&](double x, double y, double z) { return fpt(f, {x * sk, y * sk, z * sk}); };
  const V3 up = fdir(f, {0, 1, 0});
  const V3 fwd = f.z;
  const double k = 0.06 * sk;
  const double T = 0.9 + M;
  const double longness = clampd((sp.snoutLength - 0.5) / 1.1);
  auto box = [&](V3 a, V3 b, double bx0, double by0, double bx1, double by1, double round, int region) {
    PB q(P(a[0], a[1], a[2]), P(b[0], b[1], b[2]), 0, 0, k, "head", region);
    q.p.kind = Kind::box; q.p.bx0 = bx0 * sk; q.p.by0 = by0 * sk; q.p.bx1 = bx1 * sk; q.p.by1 = by1 * sk; q.p.round = round * sk; q.up(up).fur(0.2);
    return q;
  };
  auto ell = [&](V3 c, V3 r, int region) {
    const PrimSpec s = scaleSphere(P(c[0], c[1], c[2]), {r[0] * sk, r[1] * sk, r[2] * sk}, up, fwd, k, "head", region, 0.3);
    PB q(s.a, s.b, s.ra, s.rb, s.k, "head", region); q.p = s; return q;
  };
  push(scaleSphere(P(0, 0.11, 0.34), {0.37 * sw * sk, 0.31 * sk, 0.45 * sk}, up, fwd, k * 1.4, "head", R_head, 0.65));
  push(scaleSphere(P(0, 0.04, 0.05), {0.3 * sw * sk, 0.3 * sk, 0.3 * sk}, up, fwd, k * 1.5, "head", R_head, 0.6));
  push(ell({0, 0.18, 0.55}, {0.24 * sw, 0.17, 0.24}, R_head).fur(0.45));
  for (double sx : {-1.0, 1.0}) {
    push(ell({sx * 0.19 * sw, 0.24 + 0.06 * st, 0.72}, {0.13, 0.09, 0.12}, R_brow).fur(0.35).k(k * 0.7));
    push(ell({sx * 0.27 * sw, -0.1, 0.46}, {0.18 * std::sqrt(sw), 0.2, 0.27}, R_cheek).fur(0.45));
  }
  const MouthLine ml = mouthLine(sp.jowls, T);
  const double zC = ml.zC, zMid = ml.zMid, zF = ml.zF, yC = ml.yC, yMid = ml.yMid, yF = ml.yF;
  const double yTop0 = 0.18 - 0.12 * st, yTop1 = yTop0 - 0.01 - 0.02 * longness;
  const double hx0 = 0.27 * nw, hx1 = 0.27 * nw * lerpd(0.85, 0.6, longness);
  const double yBot0 = yMid + 0.06, yBot1 = yF + 0.06;
  push(box({0, (yTop0 + yBot0) / 2 + 0.03, 0.8}, {0, (yTop1 + yBot1) / 2 + 0.03, T - 0.08}, hx0 * 0.78, (yTop0 - yBot0) / 2, hx1 * 0.78, (yTop1 - yBot1) / 2,
            0.8 * std::min(hx1 * 0.78, (yTop1 - yBot1) / 2), R_muzzle).fur(0.15));
  const double lipH = 0.08;
  const double lipMidW = lerpd(hx0, hx1, 0.5) + 0.03 * jw;
  push(box({0, yC + lipH, zC}, {0, yMid + lipH, zMid}, hx0 + 0.02 * jw, lipH, lipMidW, lipH, 0.075, R_lip).fur(0.12));
  push(box({0, yMid + lipH, zMid}, {0, yF + lipH, zF}, lipMidW, lipH, hx1 * 0.95, lipH, 0.075, R_lip).fur(0.12));
  for (double sx : {-1.0, 1.0}) push(ell({sx * hx1 * 0.78, yF + 0.09, T - 0.2}, {0.09 * nw, 0.085, 0.13 * std::min(1.3, M)}, R_lip).fur(0.12));
  push(box({0, yF + 0.1, T - 0.22}, {0, yF + 0.1, T - 0.04}, hx1 * 0.85, 0.1, hx1 * 0.7, 0.095, 0.08, R_lip).fur(0.12));
  const double yN = yTop1 - 0.075;
  push(box({0, yN, T - 0.18}, {0, yN + 0.005, T}, 0.12 * nw, 0.08, 0.135 * nw, 0.092, 0.065, R_nose).k(k * 0.35).fur(0));
  const double jawW0 = hx0 * 0.82, jawW1 = hx1 * 0.55;
  push(box({0, (yC - 0.2) / 2 - 0.06, 0.32}, {0, yMid - 0.1, zMid}, 0.26 * sw, 0.17, lerpd(jawW0, jawW1, 0.5), 0.1, 0.07, R_jaw).bone("jaw").fur(0.25));
  push(box({0, yMid - 0.1, zMid}, {0, yF - 0.08, zF - 0.1}, lerpd(jawW0, jawW1, 0.5), 0.1, jawW1, 0.075, 0.05, R_jaw).bone("jaw").fur(0.2));
  push(ell({0, yF - 0.09, zF - 0.13}, {0.1 * nw, 0.075, 0.08}, R_jaw).bone("jaw").fur(0.15));
  push(ell({0, -0.3, 0.2}, {0.22 * sw, 0.17, 0.25}, R_jaw).bone("jaw").fur(0.6));
  if (jw > 0.25) {
    const double fj = jw - 0.25;
    for (double sx : {-1.0, 1.0}) push(ell({sx * lerpd(hx0, lipMidW, 0.5) * 0.9, yMid - 0.03 - 0.07 * fj, lerpd(zC, zMid, 0.7)}, {0.075, 0.09 + 0.12 * fj, 0.2 + 0.05 * fj}, R_lip).fur(0.1));
  }
  const double ks = 0.012 * sk;
  for (double sx : {-1.0, 1.0}) push(ell({sx * 0.052 * nw, yN - 0.012, T + 0.005}, {0.026 * nw, 0.022, 0.045}, R_nostril).sub().k(ks * 0.6));
  {
    PB q(P(0, yN - 0.02, T + 0.01), P(0, yF + 0.01, T - 0.03), 0, 0, ks * 0.6, "head", R_lip);
    q.p.kind = Kind::box; q.p.bx0 = 0.011 * sk; q.p.by0 = 0.03 * sk; q.p.bx1 = 0.011 * sk; q.p.by1 = 0.03 * sk; q.p.round = 0.008 * sk; q.up(fwd).sub();
    push(q);
  }
}

inline void paw(const PushFn& push, const V3& joint, const V3& tip, double pl, const std::string& bone, double k) {   // shape.ts:195
  const V3 fwd = norm({tip[0] - joint[0], 0, tip[2] - joint[2]});
  const V3 side = {fwd[2], 0, -fwd[0]};
  auto P = [&](double x, double y, double z) { return V3{joint[0] + side[0] * x + fwd[0] * z, y, joint[2] + side[2] * x + fwd[2] * z}; };
  const double kp = k * 0.45;
  push(PB(P(0, 0.2 * pl, -0.05 * pl), P(0, 0.17 * pl, 0.22 * pl), 0.2 * pl, 0.17 * pl, kp, bone, R_paw).sx(1.45).sy(1).fur(0.25));
  const double toes[4][2] = {{-0.21, 0.27}, {-0.075, 0.38}, {0.075, 0.38}, {0.21, 0.27}};
  for (const auto& t : toes) {
    const double x = t[0], z = t[1];
    push(PB(P(x * pl, 0.13 * pl, z * pl - 0.07 * pl), P(x * pl, 0.1 * pl, z * pl + 0.04 * pl), 0.1 * pl, 0.095 * pl, kp * 0.8, bone, R_paw).fur(0.2));
  }
}

inline void legs(const Rig& rig, const PushFn& push, double k, double bone, double bulk) {   // shape.ts:163
  const double D = rig.D, s = rig.s, pawLen = rig.pawLen;
  const auto& j = rig.joints; const auto& tips = rig.tips;
  const double rFore = 0.05 * s * bone;
  for (const char* sideC : {"L", "R"}) {
    const std::string side = sideC;
    const double sx = side == "L" ? -1 : 1;
    auto J = [&](const char* n) { return j.at(std::string(n) + "_" + side); };
    auto out = [&](const V3& p, double d) { return add(p, V3{sx * d, 0, 0}); };
    const V3 upX = {sx, 0, 0};
    push(PB(out(J("scapula"), -0.02 * D), J("upperarm"), 0.1 * D * bulk, 0.12 * D * bulk, k, "scapula_" + side, R_chest).sx(0.42).up(upX));
    push(PB(J("upperarm"), J("forearm"), 0.11 * D * bulk, 0.08 * D * bulk + rFore, k, "upperarm_" + side, R_frontleg).sx(0.55).up(upX).fur(0.8));
    push(PB(lerp3(J("upperarm"), J("forearm"), 0.45), add(J("forearm"), V3{0, 0.05 * D, -0.04 * D}), 0.11 * D * bulk, 0.07 * D * bulk + rFore * 0.8, k, "upperarm_" + side, R_frontleg).sx(0.6).up(upX).fur(0.8));
    push(PB(J("forearm"), J("pastern"), rFore * 1.25, rFore * 0.8, k * 0.7, "forearm_" + side, R_frontleg).sx(0.9).fur(0.45));
    push(PB(J("pastern"), J("frontpaw"), rFore * 0.8, rFore * 0.85, k * 0.7, "pastern_" + side, R_frontleg).sx(1).fur(0.35));
    paw(push, J("frontpaw"), tips.at("frontpaw_" + side), pawLen, "frontpaw_" + side, k);
    const V3 thighMid = lerp3(J("thigh"), J("shin"), 0.4);
    push(PB(add(J("thigh"), V3{0, 0.04 * D, -0.08 * D}), thighMid, 0.27 * D * bulk, 0.23 * D * bulk, k, "thigh_" + side, R_hindleg).sx(0.6).up(upX).fur(1));
    push(PB(add(J("thigh"), V3{0, -0.05 * D, -0.2 * D}), add(lerp3(J("shin"), J("hock"), 0.2), V3{0, 0.02 * D, -0.07 * D}), 0.2 * D * bulk, 0.09 * D * bulk, k, "thigh_" + side, R_hindleg).sx(0.6).up(upX).bone2("shin_" + side).fur(1));
    push(PB(thighMid, J("shin"), 0.2 * D * bulk, 0.1 * D * bulk + rFore, k, "thigh_" + side, R_hindleg).sx(0.65).up(upX).fur(0.9));
    push(PB(J("shin"), J("hock"), 0.1 * D * bulk + rFore, rFore * 0.85, k, "shin_" + side, R_hindleg).sx(0.65).up(upX).fur(0.7));
    push(PB(add(lerp3(J("shin"), J("hock"), 0.15), V3{0, 0, -0.04 * D}), add(lerp3(J("shin"), J("hock"), 0.75), V3{0, 0, -0.03 * D}), 0.08 * D * bulk + rFore * 0.6, rFore * 0.6, k, "shin_" + side, R_hindleg).sx(0.6).up(upX).fur(0.7));
    push(PB(add(J("hock"), V3{0, 0, -rFore * 0.5}), add(J("hock"), V3{0, 0, -rFore * 0.5}), rFore * 0.85, rFore * 0.85, k * 0.6, "hock_" + side, R_hindleg).fur(0.4));
    push(PB(J("hock"), J("hindpaw"), rFore * 0.85, rFore * 0.85, k * 0.7, "hock_" + side, R_hindleg).sx(0.9).fur(0.35));
    paw(push, J("hindpaw"), tips.at("hindpaw_" + side), pawLen * 0.95, "hindpaw_" + side, k);
  }
}

inline void tail(const Rig& rig, const PushFn& push) {   // shape.ts:213
  const DogSpec& sp = rig.spec;
  const double D = rig.D; const auto& j = rig.joints;
  if (sp.tailLength < 0.06) { push(PB(j.at("tail1"), j.at("tail1"), 0.07 * D, 0.07 * D, 0.03 * D, "tail1", R_tail).fur(1)); return; }
  const double r0 = 0.06 * D * sp.tailThickness * std::sqrt(sp.mass);
  std::vector<V3> pts;
  for (int i = 1; i <= TAIL_SEGMENTS; i++) pts.push_back(j.at("tail" + std::to_string(i)));
  pts.push_back(rig.tips.at("tail"));
  for (int i = 0; i < TAIL_SEGMENTS; i++) {
    const double t0 = (double)i / TAIL_SEGMENTS, t1 = (double)(i + 1) / TAIL_SEGMENTS;
    auto r = [&](double t) { return r0 * lerpd(1, 0.25, jsPow(t, 0.8)); };
    PB q(pts[i], pts[i + 1], r(t0), r(t1), 0.025 * D, "tail" + std::to_string(i + 1), R_tail);
    if (i + 1 < TAIL_SEGMENTS) q.bone2("tail" + std::to_string(i + 2));
    push(q.fur(lerpd(1.1, 1.4, t1)));
  }
  push(PB(add(j.at("tail1"), V3{0, 0.0, 0.04 * D}), j.at("tail1"), r0 * 1.3, r0, 0.04 * D, "pelvis", R_rump));
}

inline void coatVolume(const Rig& rig, const PushFn& push, double kBody) {   // shape.ts:236
  const DogSpec& sp = rig.spec;
  const double D = rig.D, hE = rig.hE; const auto& j = rig.joints; const auto& tips = rig.tips;
  const double fl = sp.furLength;
  const double fe = sp.feathering * fl;
  const double kf = kBody * 1.6;
  if (fe > 0.004) {
    push(PB({0, hE + 0.12 * D, j.at("spine3")[2] + 0.2 * D}, {0, hE + 0.16 * D, j.at("spine1")[2]}, 0.1 * D + fe * 0.5, 0.06 * D + fe * 0.3, kf, "spine3", R_feather).sx(2.2).bone2("spine1").fur(0));
    for (const char* sideC : {"L", "R"}) {
      const std::string side = sideC;
      auto J = [&](const char* n) { return j.at(std::string(n) + "_" + side); };
      push(PB(add(J("forearm"), V3{0, -0.02 * D, -0.02 * D - fe * 0.4}), add(J("pastern"), V3{0, 0.08 * D, -fe * 0.2}), fe * 0.45, fe * 0.12, kf, "forearm_" + side, R_feather).sx(0.5).up({0, 0, 1}).fur(0));
      push(PB(add(J("thigh"), V3{0, -0.1 * D, -0.2 * D - fe * 0.4}), add(J("shin"), V3{0, -0.05 * D, -0.3 * D - fe * 0.3}), fe * 0.6, fe * 0.35, kf, "thigh_" + side, R_feather).sx(0.6).up({0, 0, 1}).fur(0));
    }
    if (sp.tailLength > 0.1) {
      for (int i = 2; i <= TAIL_SEGMENTS; i++) {
        const V3 a = j.at("tail" + std::to_string(i)), b = i < TAIL_SEGMENTS ? j.at("tail" + std::to_string(i + 1)) : tips.at("tail");
        const V3 dirv = norm(sub(b, a));
        const V3 below = norm({0, -std::fabs(dirv[2]) - 0.2, dirv[1] * jsSign(jsOr1(-dirv[2])) * 0.3});
        const double t = (double)i / TAIL_SEGMENTS;
        push(PB(madd(a, below, fe * 0.35), madd(b, below, fe * 0.35), fe * 0.4 * (1.2 - t * 0.6), fe * 0.4 * (1.1 - t * 0.6), kf, "tail" + std::to_string(i), R_feather).sx(0.55).up(below).fur(0));
      }
    }
  }
  const double ruff = sp.ruff * fl;
  if (ruff > 0.003) {
    const V3 c = lerp3(j.at("neck1"), j.at("neck2"), 0.45);
    push(PB(add(c, V3{0, -0.02 * D, 0.03 * D}), add(lerp3(j.at("neck1"), j.at("spine3"), 0.5), V3{0, -0.05 * D, 0}), 0.24 * D + ruff * 0.7, 0.3 * D + ruff * 0.5, kf, "neck1", R_neck).sx(0.95).fur(0));
  }
}

inline std::vector<PrimSpec> bodyPrims(const Rig& rig) {   // shape.ts:22
  const DogSpec& sp = rig.spec;
  const double D = rig.D, L = rig.L, hE = rig.hE, s = rig.s, zFront = rig.zFront, zRear = rig.zRear, cw = rig.chestHalfW, hipHalfW = rig.hipHalfW;
  const auto& j = rig.joints;
  const double bulk = std::sqrt(sp.mass);
  const double bone = sp.bone;
  std::vector<PrimSpec> out;
  const double fl = sp.furLength * BULK;
  const double kBody = 0.032 * D;
  const double kLimb = 0.03 * D;
  const PushFn push = [&](const PrimSpec& p) {
    const double f = p.fur.value_or(1) * fl;
    PrimSpec q = p;
    if (p.sub) out.push_back(q);
    else if (p.kind == Kind::box) { q.bx0 = p.bx0.value_or(0) + f; q.bx1 = p.bx1.value_or(0) + f; q.by0 = p.by0.value_or(0) + f; q.by1 = p.by1.value_or(0) + f; q.round = p.round.value_or(0) + f; out.push_back(q); }
    else if (p.unit) { q.sx = p.sx.value_or(1) + f; q.sy = p.sy.value_or(1) + f; q.sz = p.sz.value_or(1) + f; out.push_back(q); }
    else { q.ra = p.ra + f; q.rb = p.rb + f; out.push_back(q); }
  };
  struct Station { double z, y, w, h; const char* bone; int region; };
  const double zW = j.at("spine3")[2];
  const double zHip = j.at("pelvis")[2];
  const double tuck = sp.tuck;
  std::vector<Station> st;
  auto at = [&](double z, double h, double w, const char* b, int region, double drop = 0) { return Station{z, rig.topline(z) - h - drop * D, w, h, b, region}; };
  st.push_back(at(zFront - 0.3 * D, 0.38 * D, 0.72 * cw, "spine3", R_chest, 0.1));
  st.push_back(at(zW - 0.12 * D, 0.5 * D, cw, "spine3", R_chest));
  st.push_back(at(lerpd(zW, zHip, 0.5), lerpd(0.47, 0.4, tuck) * D, 0.95 * cw, "spine2", R_chest));
  st.push_back(at(lerpd(zW, zHip, 0.78), lerpd(0.4, 0.24, tuck) * D, lerpd(0.82, 0.62, tuck) * cw, "spine1", R_belly));
  st.push_back(at(zHip, 0.36 * D, jsMax(hipHalfW * 1.35, 0.6 * cw), "pelvis", R_rump));
  st.push_back(at(zRear + 0.2 * D, 0.3 * D, jsMax(hipHalfW * 1.15, 0.5 * cw), "pelvis", R_rump, 0.06));
  for (size_t i = 0; i < st.size(); i++) {
    const Station& A = st[i];
    if (i == 0 || i == st.size() - 1) push(PB({0, A.y, A.z}, {0, A.y, A.z}, A.h, A.h, kBody, A.bone, A.region).sx(A.w / A.h).sz(0.85));
    if (i + 1 < st.size()) {
      const Station& B = st[i + 1];
      push(PB({0, A.y, A.z}, {0, B.y, B.z}, A.h, B.h, kBody, A.bone, i < 2 ? R_chest : R_belly).sx((A.w / A.h + B.w / B.h) / 2).bone2(B.bone));
    }
  }
  struct Ridge { const char *a, *b, *bn, *bn2; };
  for (const Ridge& r : {Ridge{"spine3", "spine2", "spine3", "spine2"}, Ridge{"spine2", "spine1", "spine2", "spine1"}, Ridge{"spine1", "pelvis", "spine1", "pelvis"}}) {
    const V3 a = j.at(r.a), b = j.at(r.b);
    const double ya = rig.topline(a[2]) - 0.17 * D, yb = rig.topline(b[2]) - 0.17 * D;
    push(PB({0, ya, a[2]}, {0, yb, b[2]}, 0.14 * D, 0.14 * D, kBody, r.bn, R_back).sx(1.4 * cw / D).bone2(r.bn2));
  }
  push(PB({0, hE + 0.18 * D, zW + 0.05 * D}, {0, hE + 0.16 * D, zW - 0.35 * D}, 0.17 * D, 0.15 * D, kBody, "spine3", R_chest).sx(1.5).bone2("spine2"));
  const double nt = sp.neckThickness * bulk;
  const double rn0 = 0.34 * D * nt, rn1 = 0.4 * rig.skullLen * nt + 0.05 * D;
  push(PB(j.at("neck1"), j.at("neck2"), rn0, (rn0 + rn1) / 2, kBody, "neck1", R_neck).sx(0.85).fur(1.15));
  push(PB(j.at("neck2"), j.at("head"), (rn0 + rn1) / 2, rn1, kBody, "neck2", R_neck).sx(0.85).fur(1.1));
  {
    const V3 c = add(j.at("neck1"), V3{0, -0.1 * D, -0.05 * D});
    push(PB(c, c, 0.42 * D, 0.42 * D, kBody, "spine3", R_chest).sx(0.85 * cw / (0.42 * D)));
  }
  if (sp.jowls > 0.2) {
    const double dw = sp.jowls - 0.2;
    push(PB(lerp3(j.at("neck2"), j.at("head"), 0.6), lerp3(j.at("neck1"), j.at("neck2"), 0.6), 0.2 * D * dw, 0.25 * D * dw, kBody, "neck2", R_neck).up({0, 0, 1}));
  }
  head(rig, push);
  legs(rig, push, kLimb, bone, bulk);
  tail(rig, push);
  coatVolume(rig, push, kBody);
  (void)s; (void)L;
  return out;
}
}}
