// street_entertainers_clips.hpp — src/render/street-entertainers.ts:155-220 deriveLimbs, legTo, addActClips: the acts' poses, derived from the clip library's idle and walk (limb bones' world
// rotations rewritten per frame). Same names as the TS; `// street-entertainers.ts:N` tags. Compile with -ffp-contract=off.
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "avatarkit/anim.hpp"
#include "street_entertainers.hpp"

namespace geo {
namespace street_entertainers {

namespace clips_detail {
using AV3 = avatarkit::Vector3;
// :140 Limb / Dirs: direction by "limb.R|L" in the character's frame (+z forward, x outward for that side, y up), in the order the TS object literal gives them
using Dirs = std::vector<std::pair<std::string, V3>>;
inline const char* childOf(const std::string& limb) { return limb == "forearm" ? "hand" : limb == "foot" ? "toes" : nullptr; }   // :141 CHILD
}  // namespace clips_detail
using clips_detail::Dirs;

// :143 deriveLimbs(set, srcName, name, dirs): a clip from `src` with limbs set by `dirs(t)`; t runs 0..1 over the clip
inline void deriveLimbs(avatarkit::ClipSet& set, const std::string& srcName, const std::string& name, const std::function<Dirs(double)>& dirs) {
  using namespace avatarkit;
  const Clip* srcP = set.find(srcName);
  if (!srcP || set.find(name)) return;
  const Clip src = *srcP;
  const size_t n = set.bones.size();
  auto restOf = [&](const std::string& b) -> const std::array<double, 3>* { const int i = boneIndex(b); return i < 0 ? nullptr : &set.restDirs[(size_t)i]; };
  const auto* up = restOf("upperArm.R");
  const double outR = jsOr1(up ? jsSign((*up)[0]) : 1.0);   // Math.sign(rest['upperArm.R']?.[0] ?? 1) || 1
  std::vector<double> rot = src.rot;
  for (int f = 0; f < src.frames; f++) {
    for (const auto& [bone, d] : dirs((double)f / src.frames)) {
      const size_t dot = bone.find('.');
      const std::string limb = bone.substr(0, dot), sideKey = bone.substr(dot + 1);
      const double side = sideKey == "R" ? outR : -outR;
      Vector3 want(d[0] * side, d[1], d[2]);
      want.normalize();
      std::vector<std::string> bs{bone};
      if (const char* c = clips_detail::childOf(limb)) bs.push_back(std::string(c) + "." + sideKey);
      for (const std::string& b : bs) {
        size_t k = n;
        for (size_t i = 0; i < n; i++) if (set.bones[i] == b) { k = i; break; }
        const auto* r = restOf(b);
        if (k == n || !r) continue;
        Vector3 from((*r)[0], (*r)[1], (*r)[2]);
        from.normalize();
        const Quaternion q = Quaternion::FromUnitVectors(from, want);
        const size_t a = 4 * ((size_t)f * n + k);
        rot[a] = q.x; rot[a + 1] = q.y; rot[a + 2] = q.z; rot[a + 3] = q.w;
      }
    }
  }
  Clip c; c.frames = src.frames; c.loop = true; c.rot = std::move(rot); c.hips = src.hips;
  set.clips[name] = std::move(c);
}

struct Leg { V3 thigh, shin; };
// :170 legTo(fy, fz): two-bone IK in the sagittal plane, equal thigh and shin, legs one unit long: the thigh and shin directions to a foot at (fy, fz) from the hip, knee forward
inline Leg legTo(double fy, double fz) {
  const double d = jsMin(0.999, jsHypot({fy, fz}));
  const double t = jsAtan2(fy, fz) + jsAcos(d);
  const double ky = 0.5 * jsSin(t), kz = 0.5 * jsCos(t);
  return {{0.06, jsSin(t), jsCos(t)}, {0.02, fy - ky, fz - kz}};
}

// :177 addActClips(set)
inline void addActClips(avatarkit::ClipSet& set) {
  // the mime: both hands flat on the wall at face height, the pair sliding along it and back, the palms pressing
  deriveLimbs(set, "Idle_Loop", "Act_Mime", [](double t) {
    const double s = jsSin(TAU * 2 * t) * 0.3, p = jsMax(0, jsSin(TAU * 4 * t)) * 0.08;
    return Dirs{{"upperArm.R", {0.32 + s, 0.0, 1}}, {"forearm.R", {0.12 + s, 0.85, 0.5 + p}}, {"upperArm.L", {0.32 - s, 0.0, 1}}, {"forearm.L", {0.12 - s, 0.85, 0.5 + p}}};
  });
  // the juggler: elbows in at the waist, forearms forward, pumping in turn
  deriveLimbs(set, "Idle_Loop", "Act_Juggle", [](double t) {
    const double a = jsSin(TAU * 8 * t) * 0.32;
    return Dirs{{"upperArm.R", {0.18, -0.92, 0.25}}, {"forearm.R", {0.28, 0.2 + a, 1}}, {"upperArm.L", {0.18, -0.92, 0.25}}, {"forearm.L", {0.28, 0.2 - a, 1}}};
  });
  // the painter: the brush arm reaching to the canvas and dabbing, the palette arm out low
  deriveLimbs(set, "Idle_Loop", "Act_Paint", [](double t) {
    const double d = jsSin(TAU * 6 * t) * 0.12, e = jsSin(TAU * 2 * t) * 0.18;
    return Dirs{{"upperArm.R", {0.2, -0.4 + e * 0.5, 0.85}}, {"forearm.R", {-0.15 + e, 0.35 + d, 1}}, {"upperArm.L", {0.35, -0.85, 0.3}}, {"forearm.L", {0.5, -0.05, 1}}};
  });
  // the slackliner: the walk with the arms out level, wavering
  deriveLimbs(set, "Walk_Loop", "Act_Balance", [](double t) {
    const double w = jsSin(TAU * t) * 0.18;
    return Dirs{{"upperArm.R", {1, -0.1 + w, 0.05}}, {"forearm.R", {1, 0.05 + w, 0.1}}, {"upperArm.L", {1, -0.1 - w, 0.05}}, {"forearm.L", {1, 0.05 - w, 0.1}}};
  });
  // the unicyclist: upright on the idle, arms out wavering, the feet round the pedal circle under the hips
  deriveLimbs(set, "Idle_Loop", "Act_Unicycle", [](double t) {
    Dirs out;
    const char* sides[2] = {"R", "L"}; const double phs[2] = {0, 3.141592653589793};
    for (int i = 0; i < 2; i++) {
      const double a = TAU * UNI_TURNS * t + phs[i];
      const Leg leg = legTo(-UNI_HUB + UNI_CRANK * jsSin(a), UNI_CRANK * jsCos(a));
      const std::string side = sides[i];
      out.push_back({"thigh." + side, leg.thigh});
      out.push_back({"shin." + side, leg.shin});
      out.push_back({"foot." + side, {0.05, -0.25, 1}});
    }
    const double w = jsSin(TAU * t) * 0.22, v = jsSin(TAU * 3 * t) * 0.08;
    out.push_back({"upperArm.R", {1, -0.2 + w, 0.15}}); out.push_back({"forearm.R", {1, -0.05 + w + v, 0.25}});
    out.push_back({"upperArm.L", {1, -0.2 - w, 0.15}}); out.push_back({"forearm.L", {1, -0.05 - w - v, 0.25}});
    return out;
  });
}

}  // namespace street_entertainers
}  // namespace geo
