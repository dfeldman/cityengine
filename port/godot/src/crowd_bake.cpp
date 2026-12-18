// crowd_bake.cpp — see crowd_bake.h. No Godot includes here.
#include "crowd_bake.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "avatarkit/spec.hpp"
#include "avatarkit/mhbody.hpp"
#include "avatarkit/crowd_baked.hpp"
#include "avatarkit/bike.hpp"
#include "avatarkit/ride_clips.hpp"
#include "avatarkit/ride_fit.hpp"
#include "../../geo/street_entertainers_clips.hpp"

namespace cityport {
using namespace geo::avatarkit;

namespace {
constexpr const char* BASE_SKIN_HEX = "#dc9c70";   // crowd-baked.ts:142 BASE_SKIN, the tone the variants are built with
constexpr const char* WHITE = "#ffffff";           // crowd-baked.ts:206: white clothes, neutral hair
constexpr const char* PLAIN_SHOE = "shoes06";      // crowd-baked.ts:215: one plain shoe for everyone

// crowd-baked.ts:206-215 variant(): dressed to be tinted
AvatarSpec dressedToTint(const AvatarSpec& seedSpec) {
  AvatarSpec spec = cloneSpec(seedSpec);   // spec.ts:158 cloneSpec = normalizeSpec(JSON round trip), so the TS's cloneSpec(normalizeSpec(x)) is this
  spec.skin.color = BASE_SKIN_HEX;
  spec.hair.color = WHITE;
  for (auto& c : spec.clothes) c.color = WHITE;
  if (spec.clothes.size() >= 3) spec.clothes.back().id = PLAIN_SHOE;
  return spec;
}

std::string lowTexture(const std::string& path) {   // mhassets.ts:75 texturePath(path, 'low')
  size_t dot = path.rfind('.');
  if (dot == std::string::npos) return path;
  std::string ext = path.substr(dot);
  if (ext != ".jpg" && ext != ".png") return path;
  return path.substr(0, dot) + ".lo" + ext;
}

constexpr int CROWD_TIRE_SIDES = 16;   // tunable: the crowd's cyclists draw their wheels at this many sides (bike.ts: 40); the rider's own bike keeps the TS 40

// rider.ts:166 the player's bike, built around this body's own measurements, merged per moving part (rider.ts mergeBike)
BikeModel riderBike(const BikeFit& fit) {
  using namespace bmesh;
  BikeOptions o; o.name = "riderBike"; o.color = "#c8482f"; o.accent = "#f6f3ea";   // rider.ts:168
  Bike bike(fit, o);
  const int ids[7] = {bike.root, bike.steerNode, bike.wheels[0], bike.wheels[1], bike.crankNode, bike.pedals[0], bike.pedals[1]};
  BikeModel m;
  for (RiderPart& rp : riderBikeParts(bike)) {
    BikePart bp;
    bp.node = -1;
    for (int i = 0; i < 7; i++) if (ids[i] == rp.node) bp.node = i;
    if (bp.node < 0) continue;
    Vector3 off;   // a lone mesh keeps its own position under the node (the pedal boxes: x only)
    if (!rp.merged) off = bike.t.nodes[rp.mesh].position;
    const size_t nv = rp.d.vertices();
    bp.positions.resize(nv * 3); bp.normals.resize(nv * 3); bp.colours.resize(nv * 4);
    for (size_t v = 0; v < nv; v++) {
      bp.positions[v * 3] = (float)(rp.d.pos.v[v * 3] + off.x); bp.positions[v * 3 + 1] = (float)(rp.d.pos.v[v * 3 + 1] + off.y); bp.positions[v * 3 + 2] = (float)(rp.d.pos.v[v * 3 + 2] + off.z);
      for (int k = 0; k < 3; k++) bp.normals[v * 3 + k] = (float)rp.d.nor.v[v * 3 + k];
      const auto& c = bike.mats[(size_t)rp.vertexMaterial[v]].diffuse;
      bp.colours[v * 4] = (float)c[0]; bp.colours[v * 4 + 1] = (float)c[1]; bp.colours[v * 4 + 2] = (float)c[2]; bp.colours[v * 4 + 3] = 1.f;
    }
    bp.indices = rp.d.idx;
    m.parts.push_back(std::move(bp));
  }
  for (int i = 0; i < 7; i++) { const Vector3& p = bike.t.nodes[ids[i]].position; m.pos[i][0] = (float)p.x; m.pos[i][1] = (float)p.y; m.pos[i][2] = (float)p.z; }
  const Matrix& pv = bike.t.nodes[bike.steerNode].pivot;   // the pivot matrix is the translation by -headTop
  m.steerPivot[0] = -pv.m[12]; m.steerPivot[1] = -pv.m[13]; m.steerPivot[2] = -pv.m[14];
  m.steerAxis[0] = (float)bike.steerAxis.x; m.steerAxis[1] = (float)bike.steerAxis.y; m.steerAxis[2] = (float)bike.steerAxis.z;
  m.wheelRadius = fit.wheelRadius;
  m.ok = !m.parts.empty();
  return m;
}

CrowdBody bakeSpec(const AvatarSpec& seedSpec, int index, CrowdGait gait, const char* clip = nullptr, int ridePose = -1) {
  CrowdBody out;
  out.index = index;
  out.gait = (int)gait;
  AvatarSpec spec = dressedToTint(seedSpec);
  out.skinHex = seedSpec.skin.color; out.hairHex = seedSpec.hair.color;
  out.topHex = seedSpec.clothes.size() > 0 && seedSpec.clothes[0].color ? *seedSpec.clothes[0].color : WHITE;
  out.bottomHex = seedSpec.clothes.size() > 1 && seedSpec.clothes[1].color ? *seedSpec.clothes[1].color : WHITE;
  AvatarGeometry g = buildAvatarGeometry(spec, Quality::Low);
  AvatarRig av(g.rig);
  BakedStride bs;
  if (clip) {   // cafe-diners.ts:94 a kit clip baked over its loop (the chair sit), FRAMES frames: the stride's own texture layout, fps = FRAMES / loop
    // two-wheelers.ts:166 a rider: the library with addRideClips applied, the posed body measured (measureRideFit) before the bake runs the clip on
    static const ClipSet rideSet = [] { ClipSet s = loadClips(); addRideClips(s); return s; }();
    BakedClip bc = ridePose >= 0 ? bakeClipLoop(av, rideSet, clip, FRAMES, [&](AvatarRig& a) {
      const RideFit f = measureRideFit(g, a);
      out.rideFit[0] = f.low;
      for (int k = 0; k < 3; k++) { out.rideFit[1 + k] = f.hip[k]; out.rideFit[4 + k] = f.hand[k]; out.rideFit[7 + k] = f.foot[k]; }
      out.pose = ridePose;
    }) : bakeClipLoop(av, loadClips(), clip, FRAMES);
    bs.ok = bc.ok; bs.data = std::move(bc.data); bs.fps = bc.fps; bs.stride = bc.loop; bs.pace = 1;
  } else bs = bakeStride(av, gait);
  if (!bs.ok) return out;
  // crowd-baked.ts:403 a crowd cyclist's own kit bike (cranks level, merged into the body's mesh as rigid props); the rider (index -1) draws his bike separately
  std::vector<MergeSource> props;
  if (gait == CrowdGait::Cycle && index >= 0) {
    bmesh::BikeOptions bo; bo.name = "crowdBike" + std::to_string(index); bo.color = "#ffffff"; bo.accent = "#e8e4da"; bo.tireSides = CROWD_TIRE_SIDES;   // crowd-baked.ts:406
    bmesh::Bike bike(av.animator.fit(), bo);
    props = bmesh::crowdBikeProps(bike);
  }
  if (gait == CrowdGait::Cycle && index < 0) out.bike = riderBike(av.animator.fit());
  MergedGeometry mg = mergedVariantGeometry(g, spec, N_BONES, props);
  out.positions = std::move(mg.positions); out.normals = std::move(mg.normals); out.colours = std::move(mg.colours);
  out.boneIndices = std::move(mg.boneIndices); out.boneWeights = std::move(mg.boneWeights); out.uvs = std::move(mg.uvs);
  out.indices = std::move(mg.indices);
  out.bake = std::move(bs.data);
  out.fps = bs.fps; out.pace = bs.pace; out.stride = bs.stride;
  // the cut-out: hair is the only part with a texture (crowd-baked.ts:817 `cut`)
  for (const ProxyMesh& p : g.proxies) {
    if (p.kind != "hair") continue;
    const geo::Json* t = p.material.find("texture");
    if (t && t->type == geo::Json::Str && !t->s.empty()) out.hairTexture = assetRootRef() + lowTexture(t->s);
  }
  // where the feet are: the lowest skinned vertex over the stride (the TS lifts the walkers 0.155 by hand: crowd-baked.ts:520)
  double lo = 1e9;
  for (int f = 0; f <= FRAMES; f++)
    for (size_t v = 0; v < out.positions.size() / 3; v++) {
      double y = 0;
      for (int k = 0; k < 4; k++) {
        float w = out.boneWeights[v * 4 + k];
        if (w <= 0) continue;
        const float* M = &out.bake[(size_t)f * BONE_MATRIX_FLOATS + (size_t)out.boneIndices[v * 4 + k] * 16];
        const float* P = &out.positions[v * 3];
        y += w * (P[0] * M[1] + P[1] * M[5] + P[2] * M[9] + M[13]);
      }
      lo = std::min(lo, y);
    }
  out.lowestY = lo;
  out.clothes = (spec.clothes.size() > 0 ? spec.clothes[0].id : "") + "+" + (spec.clothes.size() > 1 ? spec.clothes[1].id : "");
  out.ok = true;
  return out;
}
}  // namespace

void crowdWardrobe(const std::string& region) { wardrobeFor(region); }

CrowdBody bakeCrowdBody(int i, bool cycle) {
  // crowd-baked.ts:229 `const seed = 0x6a09e667 ^ (i * 0x9e3779b9)`: the product is a double, ToInt32'd by the xor (i is small: exact)
  const int index = cycle ? 100 + i : i;
  const uint32_t prod = (uint32_t)((uint64_t)index * 0x9e3779b9ull);
  const double seed = (double)(int32_t)(0x6a09e667u ^ prod);
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, cycle ? -1 : i);   // :230
  return bakeSpec(spec, index, crowdGaitOf(i, cycle));
}

CrowdBody bakeDinerBody(int i) {
  // cafe-diners.ts:77 `0x6a09e667 ^ Math.imul(i + 1, 0x9e3779b9)`, cityClothes(randomSpec(seed), seed, 5 + i), the chair sit
  const uint32_t prod = (uint32_t)((uint64_t)(i + 1) * 0x9e3779b9ull);
  const double seed = (double)(int32_t)(0x6a09e667u ^ prod);
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, 5 + i);
  return bakeSpec(spec, 200 + i, CrowdGait::Walk, "Sitting_Idle_Loop");
}

CrowdBody bakeRideBody(int i, int pose) {
  // two-wheelers.ts:134 `0x2545f491 ^ Math.imul(i + 1, 0x9e3779b9)`, cityClothes(randomSpec(seed), seed, 3 + i); the ride clip of the pose (ride.ts:20 RIDE_CLIPS)
  const uint32_t prod = (uint32_t)((uint64_t)(i + 1) * 0x9e3779b9ull);
  const double seed = (double)(int32_t)(0x2545f491u ^ prod);
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, 3 + i);
  const RideClipNames& rc = RIDE_CLIPS();
  return bakeSpec(spec, 300 + i, CrowdGait::Walk, pose == 0 ? rc.stand : pose == 1 ? rc.seat : rc.moto, pose);
}

// street-entertainers.ts:313 variant(seedSpec, kind, set): one body per kind (low quality, dressed to be tinted), its clip baked over its loop, then measured
CrowdBody bakeEntertainerBody(int order) {
  namespace se = geo::street_entertainers;
  static const int KINDS[7] = {se::K_CROWD, se::K_STATUE, se::K_MIME, se::K_PAINTER, se::K_JUGGLER, se::K_UNICYCLE, se::K_SLACKLINE};   // :299 kinds
  static const ClipSet actSet = [] { ClipSet s = loadClips(); se::addActClips(s); return s; }();   // :288 loadClips + addActClips
  const int kind = KINDS[order];
  CrowdBody out;
  out.index = 400 + order; out.entKind = kind; out.gait = (int)CrowdGait::Walk;
  const uint32_t prod = (uint32_t)((uint64_t)(order + 7) * 0x9e3779b9ull);
  const double seed = (double)(int32_t)(0x3c6ef372u ^ prod);   // :302 0x3c6ef372 ^ Math.imul(i + 7, 0x9e3779b9)
  const AvatarSpec seedSpec = cityClothes(randomSpec(seed), seed, 11 + order);
  AvatarSpec spec = dressedToTint(seedSpec);   // :316..: skin #dc9c70, hair and clothes white, shoes06 on the last of 3+
  AvatarGeometry g = buildAvatarGeometry(spec, Quality::Low);
  AvatarRig av(g.rig);
  const int frames = se::FRAMES[kind];
  const bool still = kind == se::K_STATUE;
  std::array<double, 3> pts[6] = {};   // head, handR, handL, footR, footL, hips at frame 0 (:343)
  auto settled = [&](AvatarRig& a) {
    std::array<Matrix, N_BONES> abs;   // bone.getAbsolutePosition(body): the skeleton's absolute matrices, the body's world the identity (measureRideFit)
    for (int i = 0; i < N_BONES; i++) {
      Matrix local;
      Matrix::ComposeToRef(Vector3(1, 1, 1), a.nodeQuat[i].x, a.nodeQuat[i].y, a.nodeQuat[i].z, a.nodeQuat[i].w, a.nodePos[i], local);
      const int p = PARENT[i];
      if (p >= 0) local.multiplyToRef(abs[p], abs[i]); else abs[i] = local;
    }
    static const char* NAMES[6] = {"head", "hand.R", "hand.L", "foot.R", "foot.L", "hips"};
    for (int k = 0; k < 6; k++) { const Matrix& m = abs[boneIndex(NAMES[k])]; pts[k] = {(double)m.m[12], (double)m.m[13], (double)m.m[14]}; }
  };
  const BakedClip bc = bakeClipLoop(av, actSet, se::CLIP[kind], frames, settled, 6, still);   // :330 loop = min(6, max(1, clip frames / fps)); the statue 1 at dt 0
  if (!bc.ok) return out;
  // :352 the body's lowest skinned point every 4th frame (refreshBoundingInfo applySkeleton), the body mesh alone; the lift puts it on the ground
  double low = 1e9; bool any = false;
  for (int f = 0; f <= frames; f += 4) { low = std::min(low, ride_fit_ts::skinnedLowY(g.body, bc.data.data() + (size_t)f * BONE_MATRIX_FLOATS)); any = true; }
  out.entLift = any && std::isfinite(low) ? -low : 0.155;
  out.entFrames = frames;
  const double L = out.entLift;
  auto up = [&](const std::array<double, 3>& p, double* o) { o[0] = p[0]; o[1] = p[1] + L; o[2] = p[2]; };   // :384 up(v) = v + (0, lift, 0)
  up(pts[0], out.entHead); up(pts[1], out.entHandR); up(pts[2], out.entHandL); up(pts[5], out.entHips);
  // :397 the pedals are under the balls of the feet, a little below the ankles; the hub is midway between them
  out.entHub[0] = 0;   // hub.x = 0
  out.entHub[1] = (pts[3][1] + pts[4][1]) * 0.5 + L + -0.06;
  out.entHub[2] = (pts[3][2] + pts[4][2]) * 0.5 + 0.06;
  // the merged mesh, as bakeSpec does
  MergedGeometry mg = mergedVariantGeometry(g, spec, N_BONES, {});
  out.positions = std::move(mg.positions); out.normals = std::move(mg.normals); out.colours = std::move(mg.colours);
  out.boneIndices = std::move(mg.boneIndices); out.boneWeights = std::move(mg.boneWeights); out.uvs = std::move(mg.uvs);
  out.indices = std::move(mg.indices);
  out.bake = bc.data;
  out.fps = bc.fps; out.pace = 1; out.stride = bc.loop;
  for (const ProxyMesh& p : g.proxies) {
    if (p.kind != "hair") continue;
    const geo::Json* t = p.material.find("texture");
    if (t && t->type == geo::Json::Str && !t->s.empty()) out.hairTexture = assetRootRef() + lowTexture(t->s);
  }
  out.lowestY = low;
  out.ok = true;
  return out;
}

CrowdBody bakeRiderBody(double seed) {
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, -1);   // game.ts:1801 (dressFor = -1 on the bike)
  return bakeSpec(spec, -1, CrowdGait::Cycle);
}

}  // namespace cityport
