#pragma once
// avatarkit/rider_view.hpp — src/render/rider.ts: the first-person view of the rider. The pose depends on the crank alone, so the arms' IK (applyViewmodel) and the
// collapsed head (applyHead) are baked once per crank frame beside the ordinary ones, and the eyes' place (eyeAt) with them. All in the body's own frame (+z ahead, y up).
#include <array>
#include <cmath>
#include <vector>
#include "crowd_baked.hpp"
namespace geo {
namespace avatarkit {

// rider.ts:241.. the viewmodel's tunables, metres
constexpr double FPV_SHIFT = 0.65;       // the bike, and so the grips and the hands on them, forward of where they are
constexpr double FPV_HAND_DROP = 0;      // the hands below the grips' shifted place
constexpr double FPV_SH_FWD = 0.6, FPV_SH_DROP = 0.56, FPV_SH_OUT = 0.05;   // the shoulders: out of the bottom of the picture
constexpr double FPV_WRIST_FOLLOW = 0.25;   // how much of the forearm's new slope the wrist follows
constexpr double FPV_ELBOW_OUT = 2;         // the elbows bend out (this much) and down
constexpr double FPV_REACH = 0.94;          // shoulder to wrist as a share of the arm's length
constexpr double FPV_CLIP_Z = 0.35;         // the body is drawn only forward of this
constexpr double FPV_HEAD_SCALE = 1e-3;

struct RiderView {
  std::vector<float> bones;                 // (FRAMES + 1) * BONE_MATRIX_FLOATS, as BakedStride::data
  std::vector<std::array<double, 3>> eye;   // per frame: between the eyes
};

inline RiderView bakeRiderView(const AvatarGeometry& g, const AvatarRig& av, const BakedStride& bs) {
  RiderView out;
  const int frames = FRAMES + 1; constexpr size_t NODE = (size_t)N_BONES * 4 + 3;
  out.bones.assign((size_t)BONE_MATRIX_FLOATS * frames, 0.f); out.eye.resize((size_t)frames);
  // rider.ts:124 the eyes' middle at rest, from the head joint
  V3 rest{0, 0, 0}; const size_t ne = g.eyes.positions.size() / 3;
  for (size_t i = 0; i < ne; i++) for (int k = 0; k < 3; k++) rest[k] += g.eyes.positions[i * 3 + k] / (double)ne;
  const V3 eyeFromHead = sub(rest, g.rig.joints[HEAD]);
  auto at = [](const Matrix& m) { return Vector3(m.m[12], m.m[13], m.m[14]); };
  auto minus = [](const Vector3& a, const Vector3& b) { return Vector3(a.x - b.x, a.y - b.y, a.z - b.z); };
  auto plus = [](const Vector3& a, const Vector3& b, double k) { return Vector3(a.x + b.x * k, a.y + b.y * k, a.z + b.z * k); };
  auto unit = [](const Vector3& a) { const double l = a.length(); return l > 0 ? Vector3(a.x / l, a.y / l, a.z / l) : a; };
  auto about = [](const Matrix& m, const Vector3& p, const Quaternion& q, const Vector3& to) {   // m turned by q about p, p then carried to `to`
    Matrix r, o; Matrix::FromQuaternionToRef(q.x, q.y, q.z, q.w, r); Matrix::Translation(-p.x, -p.y, -p.z).multiplyToRef(r, o); o.multiplyToRef(Matrix::Translation(to.x, to.y, to.z), o); Matrix w; m.multiplyToRef(o, w); return w;
  };
  for (int f = 0; f < frames; f++) {
    const double* nd = &bs.nodes[(size_t)f * NODE];
    std::array<Matrix, N_BONES> local, abs;
    for (int i = 0; i < N_BONES; i++) {
      const double* q = nd + i * 4; Vector3 p = av.nodePos[i]; if (i == HIPS) p = Vector3(nd[N_BONES * 4], nd[N_BONES * 4 + 1], nd[N_BONES * 4 + 2]);
      Matrix::ComposeToRef(Vector3(1, 1, 1), q[0], q[1], q[2], q[3], p, local[i]);
      if (PARENT[i] >= 0) local[i].multiplyToRef(abs[PARENT[i]], abs[i]); else abs[i] = local[i];
    }
    // eyeAt: the offset is added in the body's frame, not turned with the head
    const Vector3 hd = at(abs[HEAD]); out.eye[(size_t)f] = {hd.x + eyeFromHead[0], hd.y + eyeFromHead[1], hd.z + eyeFromHead[2]};
    { Matrix s = Matrix::Identity(); s.m[0] = s.m[5] = s.m[10] = (float)FPV_HEAD_SCALE; s.multiplyToRef(abs[HEAD], abs[HEAD]); }   // applyHead
    for (int side = 0; side < 2; side++) {   // applyViewmodel: L then R
      const int SH = side ? SHOULDER_R : SHOULDER_L, UA = SH + 1, FA = SH + 2, HA = SH + 3; const double sgn = side ? 1 : -1;
      auto below = [&](int from) { for (int i = from; i <= HA; i++) local[i].multiplyToRef(abs[i - 1], abs[i]); };
      const Vector3 H0 = at(abs[HA]); const Matrix handW = abs[HA]; const Vector3 kitFore = unit(minus(H0, at(abs[FA])));
      const Vector3 G(H0.x, H0.y - FPV_HAND_DROP, H0.z + FPV_SHIFT);   // (the kit's hand has no finger bones: it is held by the wrist)
      abs[SH].m[12] += (float)(sgn * FPV_SH_OUT); abs[SH].m[13] -= (float)FPV_SH_DROP; abs[SH].m[14] += (float)FPV_SH_FWD; below(UA);
      Vector3 S = at(abs[UA]); const double la = minus(at(abs[FA]), S).length(), lb = minus(at(abs[HA]), at(abs[FA])).length();
      {   // backed off until the arm reaches FPV_REACH of its length, or the elbow folds up
        const Vector3 v = minus(G, S); const double L = FPV_REACH * (la + lb), t = -v.z + std::sqrt(std::max(0.0, v.z * v.z - v.x * v.x - v.y * v.y - v.z * v.z + L * L));
        if (t > 0) { abs[SH].m[14] -= (float)t; below(UA); S = at(abs[UA]); }
      }
      Quaternion part; Quaternion::SlerpToRef(Quaternion::Identity(), Quaternion::FromUnitVectors(kitFore, unit(minus(G, S))), FPV_WRIST_FOLLOW, part);
      const Vector3 toT = minus(G, S), dir = unit(toT); const double d = std::max(std::fabs(la - lb) + 1e-3, std::min((la + lb) * 0.999, toT.length()));
      const double x = (la * la - lb * lb + d * d) / (2 * d), h = std::sqrt(std::max(0.0, la * la - x * x));
      Vector3 pole = unit(Vector3(sgn * FPV_ELBOW_OUT, -1, 0)); pole = unit(plus(pole, dir, -Vector3::Dot(pole, dir)));
      const Vector3 E = plus(plus(S, dir, x), pole, h), H = plus(S, dir, d);
      abs[UA] = about(abs[UA], S, Quaternion::FromUnitVectors(unit(minus(at(abs[FA]), S)), unit(minus(E, S))), S); below(FA);
      const Vector3 e = at(abs[FA]); abs[FA] = about(abs[FA], e, Quaternion::FromUnitVectors(unit(minus(at(abs[HA]), e)), unit(minus(H, e))), e); below(HA);
      abs[HA] = about(handW, H0, part, at(abs[HA]));
    }
    float* o = &out.bones[(size_t)f * BONE_MATRIX_FLOATS];
    for (int i = 0; i < N_BONES; i++) av.invBind[i].multiplyToArray(abs[i], o + i * 16);
    const Matrix id = Matrix::Identity(); for (int k = 0; k < 16; k++) o[N_BONES * 16 + k] = id.m[k];
  }
  return out;
}

}  // namespace avatarkit
}  // namespace geo
