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

CrowdBody bakeSpec(const AvatarSpec& seedSpec, int index, CrowdGait gait, const char* clip = nullptr) {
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
    BakedClip bc = bakeClipLoop(av, loadClips(), clip, FRAMES);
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

CrowdBody bakeRiderBody(double seed) {
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, -1);   // game.ts:1801 (dressFor = -1 on the bike)
  return bakeSpec(spec, -1, CrowdGait::Cycle);
}

}  // namespace cityport
