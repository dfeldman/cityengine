// ride_clips.hpp — avatarkit src/anim/ride.ts (addRideClips): the riding poses of the two-wheelers, derived from the clip library when it loads (the standing kick-scooter pose, the
// seated vespa pose = the library's own Driving_Loop, and the motorcycle pose = Driving_Loop leaned forward with the legs folded to the pegs). Same names as the TS; `// ride.ts:N` tags.
#pragma once
#include <set>
#include <string>
#include <unordered_map>
#include "anim.hpp"

namespace geo {
namespace avatarkit {

struct RideClipNames { const char *stand = "Scoot_Stand_Loop", *seat = "Driving_Loop", *moto = "Moto_Seat_Loop"; };   // ride.ts:20 RIDE_CLIPS
inline const RideClipNames& RIDE_CLIPS() { static const RideClipNames n; return n; }

namespace ride_ts {
// ride.ts:23 STAND: the standing pose's limbs, as directions in the source frame (+z ahead, the right side +x); `s` is +1 right, -1 left
constexpr double STAND_footAhead = 0.1, STAND_footBehind = -0.12;
inline Vector3 STAND_upperArm(double s) { return Vector3(s * 0.16, -0.62, 0.77); }
inline Vector3 STAND_forearm(double s) { return Vector3(-s * 0.1, -0.2, 0.97); }
inline Vector3 STAND_hand(double s) { return Vector3(-s * 0.05, -0.3, 0.95); }
// ride.ts:33 MOTO: the upper body's forward lean (rad), and the legs' directions (source frame)
constexpr double MOTO_lean = 0.28;
inline Vector3 MOTO_thigh(double s) { return Vector3(s * 0.22, -0.3, 0.93); }
inline Vector3 MOTO_shin(double s) { return Vector3(s * 0.04, -0.88, -0.48); }
inline Vector3 MOTO_foot(double s) { return Vector3(s * 0.08, -0.25, 1); }
inline bool endsWith(const std::string& s, const char* t) { const std::string u(t); return s.size() >= u.size() && s.compare(s.size() - u.size(), u.size(), u) == 0; }
inline bool startsWith(const std::string& s, const char* t) { return s.rfind(t, 0) == 0; }
}  // namespace ride_ts

// ride.ts:39 addRideClips(set): add the riding clips to a loaded library (idempotent)
inline ClipSet& addRideClips(ClipSet& set) {
  using namespace ride_ts;
  const Clip* idleP = set.find("Idle_Loop");
  if (!idleP || set.find(RIDE_CLIPS().stand)) return set;
  const Clip idle = *idleP;
  const size_t n = set.bones.size();
  auto aim = [&](const std::string& bone, Vector3 d) -> Quaternion {   // :42
    const int bi = boneIndex(bone);
    Vector3 rest(set.restDirs[bi][0], set.restDirs[bi][1], set.restDirs[bi][2]);
    rest.normalize();
    return Quaternion::FromUnitVectors(rest, d.normalize());
  };
  std::unordered_map<std::string, Vector3> dirs;   // :48
  for (double s : {1.0, -1.0}) {
    const std::string side = s > 0 ? "R" : "L";
    const double ahead = s > 0 ? STAND_footAhead : STAND_footBehind;
    dirs["thigh." + side] = Vector3(s * 0.02, -1, ahead);
    dirs["shin." + side] = Vector3(s * 0.01, -1, ahead * 0.8);
    dirs["foot." + side] = Vector3(s * 0.05, -0.3, 1);
    dirs["toes." + side] = Vector3(s * 0.05, -0.1, 1);
    dirs["upperArm." + side] = STAND_upperArm(s);
    dirs["forearm." + side] = STAND_forearm(s);
    dirs["hand." + side] = STAND_hand(s);
  }
  std::unordered_map<size_t, Quaternion> fixed;   // :60
  for (size_t k = 0; k < n; k++) { auto it = dirs.find(set.bones[k]); if (it != dirs.end()) fixed[k] = aim(set.bones[k], it->second); }
  const int frames = idle.frames;
  std::vector<double> rot((size_t)frames * n * 4);
  for (int f = 0; f < frames; f++) {
    for (size_t k = 0; k < n; k++) {
      const size_t a = 4 * ((size_t)f * n + k);
      auto it = fixed.find(k);
      // the rest (spine, neck, head) from the idle as it runs: the rider breathes and looks about
      if (it != fixed.end()) { const Quaternion& q = it->second; rot[a] = q.x; rot[a + 1] = q.y; rot[a + 2] = q.z; rot[a + 3] = q.w; }
      else for (int i = 0; i < 4; i++) rot[a + i] = idle.rot[a + i];
    }
  }
  Clip clip; clip.frames = frames; clip.loop = true; clip.rot = std::move(rot);
  clip.hips.resize((size_t)frames * 3);
  for (size_t i = 0; i < clip.hips.size(); i++) clip.hips[i] = idle.hips[i % 3];
  set.clips[RIDE_CLIPS().stand] = std::move(clip);
  const Clip* driveP = set.find("Driving_Loop");   // :80
  if (driveP) {
    const Clip drive = *driveP;
    const Quaternion lean = Quaternion::RotationAxis(Vector3(1, 0, 0), MOTO_lean);
    std::unordered_map<size_t, Quaternion> legs;
    for (size_t k = 0; k < n; k++) {
      const std::string& b = set.bones[k];
      const double side = endsWith(b, ".R") ? 1 : -1;
      if (startsWith(b, "thigh.")) legs[k] = aim(b, MOTO_thigh(side));
      else if (startsWith(b, "shin.")) legs[k] = aim(b, MOTO_shin(side));
      else if (startsWith(b, "foot.") || startsWith(b, "toes.")) legs[k] = aim(b, MOTO_foot(side));
    }
    static const char* UPPER[] = {"spine", "chest", "neck", "head", "shoulder.L", "upperArm.L", "forearm.L", "hand.L", "shoulder.R", "upperArm.R", "forearm.R", "hand.R"};
    std::set<size_t> upper;
    for (size_t k = 0; k < n; k++) for (const char* u : UPPER) if (set.bones[k] == u) upper.insert(k);
    std::vector<double> r2((size_t)drive.frames * n * 4);
    for (int f = 0; f < drive.frames; f++) {
      for (size_t k = 0; k < n; k++) {
        const size_t a = 4 * ((size_t)f * n + k);
        auto it = legs.find(k);
        Quaternion q = it != legs.end() ? it->second : Quaternion(drive.rot[a], drive.rot[a + 1], drive.rot[a + 2], drive.rot[a + 3]);
        if (upper.count(k)) q = lean.multiply(q);
        r2[a] = q.x; r2[a + 1] = q.y; r2[a + 2] = q.z; r2[a + 3] = q.w;
      }
    }
    Clip m; m.frames = drive.frames; m.loop = true; m.rot = std::move(r2); m.hips = drive.hips;
    set.clips[RIDE_CLIPS().moto] = std::move(m);
  }
  return set;
}

}  // namespace avatarkit
}  // namespace geo
