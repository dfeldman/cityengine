#pragma once
// cuffs.hpp: sleeves end at the wrist. The outfits came with sleeves 5 to 20 cm past the wrist joint, moved by the hand and curled with its fingers: no hand to be seen. For every outfit and level (mend.hpp's file(), after the mending):
// a sleeve that reaches past the wrist is drawn back along the forearm until its end lies CUFF_END past the joint, is slimmed towards the wrist, and moves with the forearm alone, so that the cuff stays open round the hand. Measured by tests/hands_test.cpp.
#include "cast_riding.hpp"
namespace cuffs {
using namespace geo::cast;
constexpr float CUFF_END = .004f, FROM = .25f, SLIM_FROM = .05f, SLIM_FULL = .55f, WIDE_ELBOW = .060f, WIDE_WRIST = .041f, SOFT = .6f, NEAR = .16f, FOREARM_ONLY = .55f, OVER = .22f;      // m past the wrist; shares of the forearm: from where cloth is drawn back, slimmed; m on a 1.75 m body: how far cloth may stand off the bone; the share of that left as it is; m: farther off is no sleeve; from this share on no hand moves it; m past the wrist: farther is no sleeve
inline float armShare(const Vertex& v, int side) { const int a = side ? UPPERARM_B : UPPERARM_A; const float w[3] = {v.w[0] / 255.f, v.w[1] / 255.f, std::max(0.f, 1 - (v.w[0] + v.w[1]) / 255.f)}; float s = 0; for (int k = 0; k < 3; k++) if (v.bone[k] >= a && v.bone[k] <= a + 2) s += w[k]; return s; }
inline bool isCloth(const Vertex& v) { return v.mat == CLOTH || (v.mat >= DYE_A && v.mat < DYE_A + SLOTS); }
/** true if anything moved */
inline bool level(const Person& P, Mesh& m) {
  bool did = false; const float k = handSize(P);
  for (int s = 0; s < 2; s++) { const int h = s ? HAND_B : HAND_A, f = h - 1; const Vec E = P.joint[f], D = P.joint[h] - E; const float L = len(D); const Vec d = D * (1 / L); float far = -1; std::vector<int> in;
    for (size_t i = 0; i < m.v.size(); i++) if (const Vertex& v = m.v[i]; isCloth(v) && armShare(v, s) > .5f) { const Vec q = Vec{v.p[0], v.p[1], v.p[2]} - E; const float a = dot(q, d); if (a < 0 || a > L + OVER || len(q - d * a) > NEAR) continue; in.push_back((int)i); far = std::max(far, a); }
    if (far < L * .8f) continue;      // a short sleeve
    const float a0 = L * FROM, end = L + CUFF_END, pull = far > end ? (end - a0) / (far - a0) : 1;
    for (int i : in) { Vertex& v = m.v[(size_t)i]; const Vec q = Vec{v.p[0], v.p[1], v.p[2]} - E; const float a = dot(q, d), b = a > a0 ? a0 + (a - a0) * pull : a, t = b / L; Vec r = q - d * a; const float R = len(r), W = (WIDE_ELBOW + (WIDE_WRIST - WIDE_ELBOW) * std::min(t, 1.f)) * k, lo = W * SOFT, x = R > lo ? lo + (W - lo) * (1 - std::exp((lo - R) / (W - lo))) : R, u = smooth(SLIM_FROM, SLIM_FULL, t); if (R > 1e-5f) r = r * ((R + (x - R) * u) / R);
      const Vec o = E + d * b + r; did |= len(o - Vec{v.p[0], v.p[1], v.p[2]}) > 5e-4f; v.p[0] = o.x; v.p[1] = o.y; v.p[2] = o.z;
      if (t > FOREARM_ONLY) for (int e = 0; e < 3; e++) if (v.bone[e] == h) v.bone[e] = (uint8_t)f, did = true; } }
  return did;
}
}  // namespace cuffs
