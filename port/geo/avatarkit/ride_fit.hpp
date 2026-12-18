// ride_fit.hpp -- avatarkit src/render/two-wheeler.ts measureRideFit: a posed avatar's lowest point, hip joint, wrist mean and ankle mean (metres from its root), from which the two-wheeler's
// deck / seat / bars are built (geo/two_wheelers.hpp mountFor). Same names as the TS; `// two-wheeler.ts:N` tags.
// Babylon runs this on the posed `.body` mesh: bone.getAbsolutePosition(body) (the skeleton's absolute matrices through the body's world matrix, the identity here: the avatar root sits at the
// origin, unscaled, and the golden checks it) and body.refreshBoundingInfo({ applySkeleton: true }) (abstractMesh.pure.js ApplySkeleton, float32 matrices, then the min of the skinned float32
// positions). Both are replayed here in the same float32 / double steps.
#pragma once
#include <array>
#include <cmath>
#include "anim.hpp"
#include "mhbody.hpp"

namespace geo {
namespace avatarkit {

struct RideFit { double low = 0; std::array<double, 3> hip{}, hand{}, foot{}; };  // two-wheeler.ts:24

namespace ride_fit_ts {
// math.vector.pure.js:6369 FromFloat32ArrayToRefScaled + :5595 addToSelf + :2184 TransformCoordinatesFromFloatsToRef, over the body's vertices (ApplySkeleton, four influences; only y is wanted: x and z do not reach the minimum)
inline double skinnedLowY(const BodyMesh& b, const float* skeletonMatrices) {
  double low = 0;
  const size_t nv = b.positions.size() / 3;
  for (size_t v = 0; v < nv; v++) {
    float fm[16] = {};
    for (int inf = 0; inf < 4; inf++) {
      const float weight = b.boneWeights[v * 4 + inf];
      if (weight > 0) {
        const float* a = skeletonMatrices + (size_t)std::floor((double)b.boneIndices[v * 4 + inf]) * 16;
        for (int k = 0; k < 16; k++) { const float t = (float)((double)a[k] * (double)weight); fm[k] = (float)((double)fm[k] + (double)t); }
      }
    }
    const double x = b.positions[v * 3], y = b.positions[v * 3 + 1], z = b.positions[v * 3 + 2];
    const double ry = x * fm[1] + y * fm[5] + z * fm[9] + fm[13];
    const double rw = 1 / (x * fm[3] + y * fm[7] + z * fm[11] + fm[15]);
    const double out = (double)(float)(ry * rw);   // tempVector.toArray(data, index): stored in the Float32Array
    if (v == 0 || out < low) low = out;
  }
  return low;
}
}  // namespace ride_fit_ts

// two-wheeler.ts:44 measureRideFit(avatar): pose it first (play the clip and update)
inline RideFit measureRideFit(const AvatarGeometry& g, const AvatarRig& av) {
  using namespace ride_fit_ts;
  // the skeleton's absolute matrices (bone.computeAbsoluteMatrices: local * parent absolute) and its skinning matrices
  std::array<Matrix, N_BONES> abs;
  for (int i = 0; i < N_BONES; i++) {
    Matrix local;
    Matrix::ComposeToRef(Vector3(1, 1, 1), av.nodeQuat[i].x, av.nodeQuat[i].y, av.nodeQuat[i].z, av.nodeQuat[i].w, av.nodePos[i], local);
    const int p = PARENT[i];
    if (p >= 0) local.multiplyToRef(abs[p], abs[i]); else abs[i] = local;
  }
  std::vector<float> skel(BONE_MATRIX_FLOATS);
  av.boneMatrices(skel.data());
  auto at = [&](const char* name) -> std::array<double, 3> { const Matrix& m = abs[boneIndex(name)]; return {(double)m.m[12], (double)m.m[13], (double)m.m[14]}; };  // :53 (root and body world = identity)
  auto pair = [](const std::array<double, 3>& a, const std::array<double, 3>& b) -> std::array<double, 3> { return {(std::fabs(a[0]) + std::fabs(b[0])) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2}; };  // :57
  RideFit f;
  f.low = skinnedLowY(g.body, skel.data());   // :55 body.refreshBoundingInfo({ applySkeleton: true }) .minimumWorld.y - root.y
  f.hip = at("hips");
  f.hand = pair(at("hand.R"), at("hand.L"));
  f.foot = pair(at("foot.R"), at("foot.L"));
  return f;
}

}  // namespace avatarkit
}  // namespace geo
