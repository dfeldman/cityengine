// avatarkit/holds.hpp — the poses laid over a baked clip: cityengine src/render/crowd-baked.ts handleHold (both hands on a pram's handle), skateStance (a skater on the board), their two-bone
// reach, and avatarkit src/anim/lounge.ts addLoungeClips (people lying and sitting on a beach) with src/presets.ts beachSpec. Same names as the TS; `// file:N` tags.
// The TS works on Babylon nodes' world matrices; here the world position and turn of every bone are composed from the node pose (AvatarRig::nodeQuat / nodePos, which update() writes afresh each
// step, so a pose laid on one baked frame does not leak into the next). Golden: runtime/golden/holds.ts (the lounge clips and beachSpec by value; handleHold and skateStance are not exported by the
// TS, so the test holds them to what they promise: the hands on the handle, the feet over the trucks).
#pragma once
#include "anim.hpp"
#include "props.hpp"

namespace geo {
namespace avatarkit {

// crowd-baked.ts:77..95 (metres, radians)
constexpr double PRAM_REACH = 0.3, PRAM_HANDLE_UP = 0.08, PRAM_HANDS = 0.4, PRAM_WRIST_BACK = 0.065, PRAM_WRIST_UP = 0.025;
constexpr double SKATE_YAW = M_PI / 2, SKATE_CROUCH = 0.1, SKATE_FEET = 0.46, SKATE_ARM_OUT = 0.42, SKATE_ARM_DROP = 0.42, SKATE_SPINE_YAW = -0.25, SKATE_LOOK_YAW = -1.1;

struct PosedNodes {   // computeWorldMatrix over the nodes: each bone's absolute position and turn
  std::array<Vector3, N_BONES> at;
  std::array<Quaternion, N_BONES> turn;
  explicit PosedNodes(const AvatarRig& a) { std::array<Matrix, N_BONES> abs; for (int i = 0; i < N_BONES; i++) { Matrix l; Matrix::ComposeToRef(Vector3(1, 1, 1), a.nodeQuat[i].x, a.nodeQuat[i].y, a.nodeQuat[i].z, a.nodeQuat[i].w, a.nodePos[i], l);
    const int p = PARENT[i]; if (p >= 0) { l.multiplyToRef(abs[p], abs[i]); turn[i] = turn[p].multiply(a.nodeQuat[i]); } else { abs[i] = l; turn[i] = a.nodeQuat[i]; } at[i] = Vector3(abs[i].m[12], abs[i].m[13], abs[i].m[14]); } }
};
struct Limb { int s, parent, upper, fore, end; };
inline std::array<Limb, 2> limbs(const std::string& parent, const std::string& upper, const std::string& fore, const std::string& end) {   // :934 (left, right)
  std::array<Limb, 2> o; int n = 0;
  for (const int s : {1, -1}) { const std::string k = s > 0 ? ".L" : ".R"; o[(size_t)n++] = {s, boneIndex(parent == "hips" ? parent : parent + k), boneIndex(upper + k), boneIndex(fore + k), boneIndex(end + k)}; }
  return o;
}
// :951 twoBone: turn `upper` and `fore` so `end` meets T (root frame), the middle joint bent toward `pole`
inline void twoBone(AvatarRig& a, const PosedNodes& p, const Limb& l, const Vector3& T, Vector3 pole) {
  auto unit = [](Vector3 v) { v.normalize(); return v; };
  const Vector3 S = p.at[(size_t)l.upper], restU = a.nodePos[(size_t)l.fore], restF0 = a.nodePos[(size_t)l.end];
  const double Lu = restU.length(), Lf = restF0.length(); const Vector3 toT = T.subtract(S);
  const double d = jsMax(0.05, jsMin(toT.length(), (Lu + Lf) * 0.999)); const Vector3 u = unit(toT);
  const double along = (Lu * Lu - Lf * Lf + d * d) / (2 * d), h = std::sqrt(jsMax(0, Lu * Lu - along * along));
  pole = unit(pole.subtract(u.scale(Vector3::Dot(pole, u)))); const Vector3 E = S.add(u.scale(along)).add(pole.scale(h));
  const Quaternion qU = Quaternion::FromUnitVectors(unit(restU), unit(E.subtract(S))); const Vector3 restF = rotateByQuaternion(unit(restF0), qU);
  const Quaternion qF = Quaternion::FromUnitVectors(restF, unit(T.subtract(E))).multiply(qU);
  a.nodeQuat[(size_t)l.upper] = Quaternion::Inverse(p.turn[(size_t)l.parent]).multiply(qU); a.nodeQuat[(size_t)l.fore] = Quaternion::Inverse(qU).multiply(qF);
}
inline double sideOf(const PosedNodes& p, const Limb& l) { return jsOr1(jsSign(p.at[(size_t)l.upper].x)) * (p.at[(size_t)l.upper].x == 0 ? l.s : 1); }

// :910 handleHold: the handle rides with the root; start() reads the settled pose, apply() is called on every baked frame
struct HandleHold {
  std::array<Limb, 2> arms = limbs("shoulder", "upperArm", "forearm", "hand"); Vector3 handle;
  void start(const AvatarRig& a) { const PosedNodes p(a); handle = Vector3(0, p.at[HIPS].y + PRAM_HANDLE_UP, p.at[(size_t)arms[0].upper].z + PRAM_REACH); }
  void apply(AvatarRig& a) const { const PosedNodes p(a); for (const Limb& l : arms) { const double side = sideOf(p, l); twoBone(a, p, l, Vector3(side * PRAM_HANDS / 2, handle.y + PRAM_WRIST_UP, handle.z - PRAM_WRIST_BACK), Vector3(side * 0.6, -1, -0.5)); } }
};
// :980 skateStance: side-on to the way it rolls (travel is the body's -x), crouched, the feet over the trucks, looking where it goes
struct SkateStance {
  std::array<Limb, 2> legs = limbs("hips", "thigh", "shin", "foot"), arms = limbs("shoulder", "upperArm", "forearm", "hand"); double ankle = 0;
  void start(const AvatarRig& a) { const PosedNodes p(a); ankle = jsMin(p.at[(size_t)legs[0].end].y, p.at[(size_t)legs[1].end].y); }
  void apply(AvatarRig& a) const {
    a.nodePos[HIPS].y -= SKATE_CROUCH; auto twist = [&](const char* b, double yaw) { Quaternion& q = a.nodeQuat[(size_t)boneIndex(b)]; q = q.multiply(Quaternion::RotationAxis(Vector3(0, 1, 0), yaw)); };
    twist("spine", SKATE_SPINE_YAW); twist("neck", SKATE_LOOK_YAW * 0.4); twist("head", SKATE_LOOK_YAW * 0.6); const PosedNodes p(a);
    for (const Limb& l : legs) { const double side = sideOf(p, l); twoBone(a, p, l, Vector3(side * SKATE_FEET / 2, ankle + bmesh::BOARD_TOP, 0.02), Vector3(side * 0.3, 0, 1)); }
    for (const Limb& l : arms) { const double side = sideOf(p, l); const Vector3 sh = p.at[(size_t)l.upper]; twoBone(a, p, l, Vector3(side * SKATE_ARM_OUT, sh.y - SKATE_ARM_DROP, sh.z + (side > 0 ? 0.12 : -0.08)), Vector3(0, -0.6, -1)); }
  }
};

// ---- lounge.ts ----
constexpr double LYING_HIPS = 0.11, SITTING_HIPS = 0.13;   // :23
inline const std::array<const char*, 4>& LOUNGE_CLIPS() { static const std::array<const char*, 4> c = {"Lie_Back_Loop", "Lie_Front_Loop", "Sit_Ground_Loop", "Sit_Knees_Loop"}; return c; }
inline void addLoungeClips(ClipSet& set) {   // :62
  const Clip *idle = set.find("Idle_Loop"), *sit = set.find("Sitting_Idle_Loop"); if (!idle || !sit || set.find("Lie_Back_Loop")) return;
  const size_t n = set.bones.size(); const double H = set.hipHeight; const Vector3 X(1, 0, 0); using Pose = std::vector<Quaternion>;
  auto slot = [&](const std::string& b) { for (size_t i = 0; i < n; i++) if (set.bones[i] == b) return i; throw std::runtime_error("lounge: no bone " + b); };
  auto aim = [&](const std::string& b, Vector3 dir) { const auto& r = set.restDirs[(size_t)boneIndex(b)]; Vector3 rest(r[0], r[1], r[2]); rest.normalize(); dir.normalize(); return Quaternion::FromUnitVectors(rest, dir); };   // :52
  auto derive = [&](const Clip& src, const std::function<void(Pose&, Vector3&)>& fn) {   // :35
    Clip o; o.frames = src.frames; o.loop = true;
    for (int f = 0; f < src.frames; f++) {
      Pose q(n); for (size_t k = 0; k < n; k++) { const double* a = &src.rot[4 * ((size_t)f * n + k)]; q[k] = Quaternion(a[0], a[1], a[2], a[3]); }
      Vector3 h(src.hips[3 * f], src.hips[3 * f + 1], src.hips[3 * f + 2]); fn(q, h);
      for (Quaternion& v : q) { v.normalize(); o.rot.insert(o.rot.end(), {v.x, v.y, v.z, v.w}); } o.hips.insert(o.hips.end(), {h.x, h.y, h.z});
    }
    return o;
  };
  auto put = [&](Pose& q, const std::string& b, const Vector3& dir) { q[slot(b)] = aim(b, dir); };
  auto legsOut = [&](Pose& q, const Vector3& point) {   // :73
    for (const int s : {1, -1}) { const std::string k = s > 0 ? ".R" : ".L"; const Vector3 toe(s * 0.15 + point.x, point.y, point.z);
      put(q, "thigh" + k, Vector3(s * 0.09, -1, 0)); put(q, "shin" + k, Vector3(s * 0.05, -1, 0.02)); put(q, "foot" + k, toe); put(q, "toes" + k, toe); }
  };
  Clip still = *idle; for (size_t i = 0; i < still.rot.size(); i++) still.rot[i] = idle->rot[i % (n * 4)]; for (size_t i = 0; i < still.hips.size(); i++) still.hips[i] = idle->hips[i % 3];   // :88 lying still
  const Quaternion back = Quaternion::RotationAxis(X, -M_PI / 2), front = Quaternion::RotationAxis(X, M_PI / 2);
  Clip lieBack = derive(still, [&](Pose& q, Vector3& h) { legsOut(q, Vector3(0, -0.25, 1)); for (Quaternion& v : q) v = back.multiply(v); h = Vector3(0, LYING_HIPS - H, 0); });
  Clip lieFront = derive(still, [&](Pose& q, Vector3& h) {
    for (const int s : {1, -1}) { const std::string k = s > 0 ? ".R" : ".L"; put(q, "upperArm" + k, Vector3(s * 0.42, 0.9, 0.12)); put(q, "forearm" + k, Vector3(-s * 0.92, 0.1, 0.38)); put(q, "hand" + k, Vector3(-s * 0.92, 0.1, 0.38)); }
    legsOut(q, Vector3(0, -1, -0.35)); for (Quaternion& v : q) v = front.multiply(v); h = Vector3(0, LYING_HIPS + 0.03 - H, 0);
  });
  Clip sitGround = derive(*sit, [&](Pose& q, Vector3& h) {
    for (const std::string k : {".L", ".R"}) { const Quaternion thigh = q[slot("thigh" + k)], shin = q[slot("shin" + k)], foot = q[slot("foot" + k)], toes = q[slot("toes" + k)], f2 = thigh.multiply(Quaternion::Inverse(shin)).multiply(foot);   // :118 straighten
      q[slot("shin" + k)] = thigh; q[slot("toes" + k)] = f2.multiply(Quaternion::Inverse(foot)).multiply(toes); q[slot("foot" + k)] = f2; }
    h.y = SITTING_HIPS - H;
  });
  Clip sitKnees = derive(*sit, [&](Pose& q, Vector3& h) {
    for (const int s : {1, -1}) { const std::string k = s > 0 ? ".R" : ".L"; put(q, "thigh" + k, Vector3(s * 0.14, 0.62, 0.77)); put(q, "shin" + k, Vector3(s * 0.04, -0.93, 0.36)); put(q, "foot" + k, Vector3(0, -0.2, 1)); put(q, "toes" + k, Vector3(0, -0.2, 1)); }
    h.y = SITTING_HIPS - H;
  });
  set.clips["Lie_Back_Loop"] = std::move(lieBack); set.clips["Lie_Front_Loop"] = std::move(lieFront); set.clips["Sit_Ground_Loop"] = std::move(sitGround); set.clips["Sit_Knees_Loop"] = std::move(sitKnees);
}

// ---- presets.ts:213 beachSpec: randomSpec's body and face, clothes from BEACH_WARDROBE, barefoot ----
inline AvatarSpec beachSpec(double seed) {
  using Outfits = std::vector<std::vector<std::string>>;
  static const Outfits F = {{"mindfront_f_one-piece_swimsuit_01"}, {"punkduck_one_piece_bikini01"}, {"mindfront_bikini_01"}, {"punkduck_bandeau_bikini_bra", "punkduck_bandeau_bikini_slip"},
    {"punkduck_spaghetti_strap_tank_top", "punkduck_female_short_jeans"}, {"joepal_crude_t-shirt_female", "cortu_jeans_shorts"}};
  static const Outfits M = {{"elvs_male_swim_shorts1"}, {"mindfront_male_swimming_trunks_01"}, {"mindfront_male_swimming_trunks_02"}, {"mindfront_male_swimming_trunks_03"},
    {"mindfront_tank_top_01", "elvs_male_swim_shorts1"}, {"elvs_crude_t-shirt_male", "mindfront_male_swimming_trunks_01"}};
  static const std::vector<std::string> COLORS = {"#e03131", "#1f6bff", "#f59f00", "#12b886", "#e64980", "#111111", "#ffffff", "#7048e8", "#fd7e14", "#263066", "#0ca678", "#f8f0e3"};
  const AvatarSpec spec = randomSpec(seed); Rng rng = makeRng((double)((int32_t)(uint32_t)(int64_t)seed ^ 0x5eaf00d));
  const std::vector<std::string> outfit = pickOf(rng, spec.macros[Gender] < 0.5 ? F : M);
  Json j = specToJson(spec), cl = Json::array(); for (const std::string& id : outfit) { Json w = Json::object(); w.set("id", id); w.set("color", pickOf(rng, COLORS)); cl.push(w); }
  j.set("clothes", cl); return normalizeSpec(&j);
}

}  // namespace avatarkit
}  // namespace geo
