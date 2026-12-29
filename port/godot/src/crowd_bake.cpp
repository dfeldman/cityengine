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
#include "avatarkit/rider_view.hpp"
#include "avatarkit/holds.hpp"
#include "people.hpp"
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
BikeModel riderBike(const BikeFit& fit, bool crowd = false) {
  using namespace bmesh;
  BikeOptions o; o.name = "riderBike"; o.color = "#c8482f"; o.accent = "#f6f3ea";   // rider.ts:168
  if (crowd) { o.color = "#ffffff"; o.accent = "#e8e4da"; o.tireSides = CROWD_TIRE_SIDES; }
  Bike bike(fit, o);
  const int ids[7] = {bike.root, bike.steerNode, bike.wheels[0], bike.wheels[1], bike.crankNode, bike.pedals[0], bike.pedals[1]};
  BikeModel m;
  for (geo::avatarkit::bmesh::RiderPart& rp : riderBikeParts(bike)) {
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
      bp.colours[v * 4] = (float)c[0]; bp.colours[v * 4 + 1] = (float)c[1]; bp.colours[v * 4 + 2] = (float)c[2]; bp.colours[v * 4 + 3] = crowd && rp.vertexMaterial[v] != 0 ? 0.f : 1.f;
    }
    bp.indices = rp.d.idx;
    m.parts.push_back(std::move(bp));
  }
  for (int i = 0; i < 7; i++) { const Vector3& p = bike.t.nodes[ids[i]].position; m.pos[i][0] = (float)p.x; m.pos[i][1] = (float)p.y; m.pos[i][2] = (float)p.z; }
  { const auto &g = fit.grip, &q = fit.saddle; const double l[3] = {0, g.y + 0.035, g.z + 0.02}, t[3] = {0, q.y - 0.10, q.z - 0.07}; for (int i = 0; i < 3; i++) { m.lampAt[i] = (float)l[i]; m.tailAt[i] = (float)t[i]; } }   // bike lights
  const Matrix& pv = bike.t.nodes[bike.steerNode].pivot;   // the pivot matrix is the translation by -headTop
  m.steerPivot[0] = -pv.m[12]; m.steerPivot[1] = -pv.m[13]; m.steerPivot[2] = -pv.m[14];
  m.steerAxis[0] = (float)bike.steerAxis.x; m.steerAxis[1] = (float)bike.steerAxis.y; m.steerAxis[2] = (float)bike.steerAxis.z;
  m.wheelRadius = fit.wheelRadius;
  m.ok = !m.parts.empty();
  return m;
}

// the merged mesh (body, clothes, a simple face, rigid props) and the hair's cut-out texture
void mergeInto(CrowdBody& out, const AvatarGeometry& g, const AvatarSpec& spec, const std::vector<MergeSource>& props = {}) {
  MergedGeometry mg = mergedVariantGeometry(g, spec, N_BONES, props, true);
  out.positions = std::move(mg.positions); out.normals = std::move(mg.normals); out.colours = std::move(mg.colours);
  out.boneIndices = std::move(mg.boneIndices); out.boneWeights = std::move(mg.boneWeights); out.uvs = std::move(mg.uvs);
  out.indices = std::move(mg.indices);
  for (int k = 0; k < N_BONES; k++) for (int e = 0; e < 3; e++) out.rest[(size_t)(k * 3 + e)] = (float)g.rig.joints[(size_t)k][(size_t)e];
  // the cut-out: hair is the only part with a texture (crowd-baked.ts:817 `cut`)
  for (const ProxyMesh& p : g.proxies) {
    if (p.kind != "hair") continue;
    const geo::Json* t = p.material.find("texture");
    if (t && t->type == geo::Json::Str && !t->s.empty()) out.hairTexture = assetRootRef() + lowTexture(t->s);
  }
}
double seedOf(uint32_t k, int i) { return (double)(int32_t)(k ^ (uint32_t)((uint64_t)i * 0x9e3779b9ull)); }   // `k ^ Math.imul(i, 0x9e3779b9)`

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
  // crowd-baked.ts:403 a crowd cyclist's own kit bike (cranks level, merged into the body's mesh as rigid props)
  std::vector<MergeSource> props;
  if (gait == CrowdGait::Cycle) {
    bmesh::BikeOptions bo; bo.name = "crowdBike" + std::to_string(index); bo.color = "#ffffff"; bo.accent = "#e8e4da"; bo.tireSides = CROWD_TIRE_SIDES;   // crowd-baked.ts:406
    bmesh::Bike bike(av.animator.fit(), bo);
    props = bmesh::crowdBikeProps(bike);
  }
  mergeInto(out, g, spec, props); out.bake = std::move(bs.data);
  out.fps = bs.fps; out.pace = bs.pace; out.stride = bs.stride;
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

void crowdWardrobe(const std::string& key, double warmShare) { wardrobeFor(key); cityClothesState().warm = warmShare; }

CrowdBody bakeCrowdBody(int i, bool cycle) {
  // crowd-baked.ts:229 `const seed = 0x6a09e667 ^ (i * 0x9e3779b9)`: the product is a double, ToInt32'd by the xor (i is small: exact)
  const int index = cycle ? 100 + i : i;
  const uint32_t prod = (uint32_t)((uint64_t)index * 0x9e3779b9ull);
  const double seed = (double)(int32_t)(0x6a09e667u ^ prod);
  AvatarSpec spec = cityClothes(randomSpec(seed), seed, cycle ? -1 : i);   // :230
  return bakeSpec(spec, index, crowdGaitOf(i, cycle));
}

// crowd-baked.ts:337 variant(pram) and :260 chairVariant('chair' | 'skate')
CrowdBody bakeRolling(int i, int gait) {
  constexpr double CHAIR_HIP_UP = 0.1, CHAIR_HIP_BACK = 0.06;   // :100 the hips over the seat's top, behind its centre
  // The TS takes a walker's feet to be 0.155 under the kit's root and stands the pram, the board and the chair there; the baked soles are at the root itself (lowest skinned point +0.02), so on a
  // pavement (0.15 over the ground) the TS's wheels are buried. Here they stand where the walkers' soles do.
  constexpr double PAVED = 0.155;
  const bool pram = gait == 4, skate = gait == 5;
  const double seed = seedOf(pram ? 0xa54ff53au : skate ? 0x510e527fu : 0x3c6ef372u, i + 1);
  const AvatarSpec spec = dressedToTint(cityClothes(randomSpec(seed), seed, (pram ? 4 : skate ? 8 : 6) + i));
  CrowdBody out; out.index = (pram ? 200 : skate ? 300 : 350) + i; out.gait = gait; out.pace = pram ? BAKE_SPEED : 1;
  const AvatarGeometry g = buildAvatarGeometry(spec, Quality::Low); AvatarRig av(g.rig); std::vector<MergeSource> props; const std::vector<double> white = {1, 1, 1}, dark = {0.07, 0.07, 0.075};
  if (pram) {
    HandleHold h; BakedStride bs = bakeStride(av, CrowdGait::Walk, [&](AvatarRig& a, int f) { if (f < 0) h.start(a); else h.apply(a); }); if (!bs.ok) return out;
    out.bake = std::move(bs.data); out.fps = bs.fps; out.stride = bs.stride;
    const bmesh::PramMeshes p = bmesh::buildPram(h.handle.y, h.handle.z);   // :426
    props = {bmesh::rigidProp(p.body, 0, white, P_FRAME), bmesh::rigidProp(p.dark, 0, dark, P_PLAIN)};
  } else {
    SkateStance s; Vector3 hip; double feetZ = -1e9;
    BakedClip bc = bakeClipLoop(av, loadClips(), skate ? "Idle_Loop" : "Sitting_Idle_Loop", FRAMES, nullptr, 4, false, [&](AvatarRig& a, int f) {
      if (skate) { if (f < 0) s.start(a); else s.apply(a); }
      if (f != 0) return;
      hip = PosedNodes(a).at[HIPS]; std::vector<float> M(BONE_MATRIX_FLOATS); a.boneMatrices(M.data()); const BodyMesh& b = g.body;   // :300 the sat body's furthest reach forward: its toes
      for (size_t v = 0; v < b.positions.size() / 3; v++) { double z = 0; for (int k = 0; k < 4; k++) { const float w = b.boneWeights[v * 4 + k]; if (w <= 0) continue; const float *m = &M[(size_t)b.boneIndices[v * 4 + k] * 16], *p = &b.positions[v * 3]; z += w * (p[0] * m[2] + p[1] * m[6] + p[2] * m[10] + m[14]); } feetZ = std::max(feetZ, z); }
    });
    if (!bc.ok) return out;
    out.bake = std::move(bc.data); out.fps = bc.fps; out.stride = bc.loop; const double seat = skate ? 0 : bmesh::CH_SEAT_Y + CHAIR_HIP_UP - hip.y; out.lift = PAVED + seat;
    if (skate) { const bmesh::SkateboardMeshes b = bmesh::buildSkateboard(); props = {bmesh::rigidProp(b.deck, seat, white, P_FRAME), bmesh::rigidProp(b.gear, seat, {0.78, 0.76, 0.7}, P_PLAIN)}; }
    else { const bmesh::WheelchairMeshes c = bmesh::buildWheelchair(hip.x, hip.z + CHAIR_HIP_BACK + bmesh::CH_SEAT_D / 2 - 0.06, true, feetZ - 0.1); props = {bmesh::rigidProp(c.frame, seat, white, P_FRAME), bmesh::rigidProp(c.dark, seat, dark, P_PLAIN)}; }
  }
  mergeInto(out, g, spec, props); out.ok = true; return out;
}

namespace {
// a body in one clip over FRAMES frames, resting on its lowest skinned point (beach-crowd.ts variant, cable-riders.ts variant, buskers.ts variant)
CrowdBody bakeStill(int index, const AvatarSpec& spec, const ClipSet& set, const std::string& clip, double maxLoop, const std::function<void(AvatarRig&, int)>& each = nullptr) {
  CrowdBody out; out.index = index; const AvatarGeometry g = buildAvatarGeometry(spec, Quality::Low); AvatarRig av(g.rig);
  BakedClip bc = bakeClipLoop(av, set, clip, FRAMES, nullptr, maxLoop, false, each); if (!bc.ok) return out;
  double low = 1e9; for (int f = 0; f <= FRAMES; f += 4) low = std::min(low, ride_fit_ts::skinnedLowY(g.body, bc.data.data() + (size_t)f * BONE_MATRIX_FLOATS));
  out.lowestY = low; out.lift = std::isfinite(low) ? -low : 0.155; mergeInto(out, g, spec); out.bake = std::move(bc.data); out.fps = bc.fps; out.pace = 1; out.stride = bc.loop; out.ok = true; return out;
}
}  // namespace
CrowdBody bakeBeachBody(int i) {
  static const ClipSet set = [] { ClipSet s = loadClips(); addLoungeClips(s); return s; }();
  AvatarSpec spec = beachSpec(seedOf(0x2545f491u, i + 1)); spec.skin.color = "#dc9c70"; spec.hair.color = "#ffffff"; for (auto& c : spec.clothes) c.color = "#ffffff";
  return bakeStill(500 + i, spec, set, LOUNGE_CLIPS()[(size_t)i % 4], 4);
}
CrowdBody bakeCableBody(int i) { const double seed = seedOf(0x3c6ef372u, i + 1); return bakeStill(520 + i, dressedToTint(cityClothes(randomSpec(seed), seed, 2 + i)), loadClips(), i % 2 == 0 ? "Idle_Loop" : "Sitting_Idle_Loop", 4); }
CrowdBody bakeBuskerBody(int kind) {
  namespace se = geo::street_entertainers; namespace pb = geo::people::busk; constexpr double PAST_WRIST = 0.06;   // buskers.ts:479 the grip is a little past the wrist
  static const ClipSet set = [] {   // buskers.ts:121 POSES
    ClipSet s = loadClips(); const double TAU = 2 * M_PI;
    se::deriveLimbs(s, "Idle_Loop", "Busk_Guitar", [TAU](double t) { const double k = geo::jsSin(TAU * pb::STRUM_N * t) * 0.22; return se::Dirs{{"upperArm.R", {0.15, -0.9, 0.3}}, {"forearm.R", {-0.8, -0.2 + k, 0.55}}, {"upperArm.L", {0.3, -0.75, 0.6}}, {"forearm.L", {0.55, 0.12, 0.85}}}; });
    se::deriveLimbs(s, "Idle_Loop", "Busk_Accordion", [TAU](double t) { const double o = geo::jsSin(TAU * pb::BELLOWS_N * t) * 0.25; return se::Dirs{{"upperArm.R", {0.3, -0.85, 0.35}}, {"forearm.R", {0.05 + o, 0.15, 1}}, {"upperArm.L", {0.3, -0.85, 0.35}}, {"forearm.L", {0.05 + o, 0.15, 1}}}; });
    se::deriveLimbs(s, "Idle_Loop", "Busk_Trumpet", [TAU](double t) { const double b = geo::jsSin(TAU * pb::BOB_N * t) * 0.05; return se::Dirs{{"upperArm.R", {0.3, -0.85, 0.4}}, {"forearm.R", {-0.35, 0.8 + b, 0.5}}, {"upperArm.L", {0.3, -0.85, 0.4}}, {"forearm.L", {-0.35, 0.75 + b, 0.5}}}; });
    return s;
  }();
  static const char* CLIP[4] = {"Busk_Guitar", "Busk_Accordion", "Busk_Trumpet", "Idle_Loop"}; const double seed = seedOf(0x51ed270bu, kind + 3); Vector3 p[5];
  CrowdBody out = bakeStill(530 + kind, dressedToTint(cityClothes(randomSpec(seed), seed, 23 + kind)), set, CLIP[kind], 6, [&](AvatarRig& a, int f) { if (f) return; const PosedNodes n(a); static const char* B[5] = {"hand.R", "hand.L", "head", "forearm.R", "forearm.L"}; for (int k = 0; k < 5; k++) p[k] = n.at[(size_t)boneIndex(B[k])]; });
  auto past = [&](const Vector3& h, const Vector3& fo) { Vector3 d = h.subtract(fo); d.normalize(); return h.add(d.scale(PAST_WRIST)); }; const Vector3 q[5] = {past(p[0], p[3]), past(p[1], p[4]), p[2], p[3], p[4]}; double* o[5] = {out.entHandR, out.entHandL, out.entHead, out.entHips, out.entHub};
  for (int k = 0; k < 5; k++) { o[k][0] = q[k].x; o[k][1] = q[k].y; o[k][2] = q[k].z; } return out;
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
  mergeInto(out, g, spec);
  out.bake = bc.data;
  out.fps = bc.fps; out.pace = 1; out.stride = bc.loop;
  out.lowestY = low;
  out.ok = true;
  return out;
}

namespace {
constexpr double RIDER_GRIP = 0.7;            // avatar.ts:195 the hands close round the bars
constexpr float PROXY_CUT = 0.4f;             // avatar.ts:412 alphaCutOff
constexpr float EYE_GLOSS = 0.12f;            // the eyeball's roughness: the kit's 0.35 under a clear cornea of 0.05, in one
constexpr double SKIN_FLOOR[3] = {0.085, 0.038, 0.03};   // materials.ts:46 FLOOR
double linear(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }
std::array<double, 3> hexRgb(const std::string& h) { std::array<double, 3> c{1, 1, 1}; if (h.size() >= 7) for (int k = 0; k < 3; k++) c[k] = (double)std::strtol(h.substr(1 + 2 * k, 2).c_str(), nullptr, 16) / 255.0; return c; }
void tintOf(RiderPart& p, const std::string& hex, double scale = 1, const double* add = nullptr) { const auto c = hexRgb(hex); for (int k = 0; k < 3; k++) p.tint[k] = (float)(linear(c[k]) * scale + (add ? add[k] : 0)); }
std::string kitTexture(const std::string& path, bool fine) { return path.empty() ? path : assetRootRef() + (fine ? path : lowTexture(path)); }
// materials.ts:125 the skin's photograph: the chosen one, else MakeHuman's own young skin of this sex nearest the colour
std::string skinPhoto(const AvatarSpec& spec) {
  const geo::Json j = geo::Json::parse(akReadFile(assetRootRef() + "index.json"));
  const auto want = hexRgb(spec.skin.color); const char* sex = spec.macros[Gender] < 0.5 ? "female" : "male"; std::string best; double dist = 1e9;
  auto text = [](const geo::Json& a, const char* k) { const geo::Json* v = a.find(k); return v && v->type == geo::Json::Str ? v->s : std::string(); };
  for (const geo::Json& a : j.find("assets")->a) {
    if (text(a, "kind") != "skin" || text(a, "texture").empty()) continue;
    if (spec.skin.texture && text(a, "id") == *spec.skin.texture) return text(a, "texture");
    const geo::Json* au = a.find("auto"); const geo::Json* tags = a.find("tags"); if (!au || au->type != geo::Json::Bool || !au->b || text(a, "tone").empty() || !tags || tags->a.empty() || tags->a[0].s != sex) continue;
    const auto t = hexRgb(text(a, "tone")); double d = 0; for (int k = 0; k < 3; k++) d += (t[k] - want[k]) * (t[k] - want[k]); if (d < dist) { dist = d; best = text(a, "texture"); }
  }
  return best;
}
template <class M> RiderPart riderPart(const M& m, const std::string& kind, const F32& uvs) {
  RiderPart p; p.kind = kind; p.positions = m.positions; p.normals = m.normals; p.indices = m.indices; p.boneIndices = m.boneIndices; p.boneWeights = m.boneWeights; p.uvs = uvs; p.colours.assign(m.positions.size() / 3 * 4, 1.f); return p;
}
}  // namespace

CrowdBody bakeRiderBody(double seed, bool fine) {
  const AvatarSpec spec = cityClothes(randomSpec(seed), seed, -1);   // game.ts:1801 (dressFor = -1 on the bike)
  CrowdBody out; out.index = -1; out.gait = (int)CrowdGait::Cycle;
  const AvatarGeometry g = buildAvatarGeometry(spec, fine ? Quality::High : Quality::Medium, RIDER_GRIP);
  AvatarRig av(g.rig); BakedStride bs = bakeStride(av, CrowdGait::Cycle); if (!bs.ok) return out;
  out.bike = riderBike(av.animator.fit());
  { RiderView v = bakeRiderView(g, av, bs); out.fpvBake = std::move(v.bones); out.eyes = std::move(v.eye); }
  out.bake = std::move(bs.data); out.fps = bs.fps; out.pace = bs.pace; out.stride = bs.stride;
  { BakedClip bc = bakeClipLoop(av, loadClips(), "Idle_Loop", FRAMES); if (bc.ok) { out.standBake = std::move(bc.data); out.standFps = bc.fps; } }
  {   // the skin (materials.ts:113: the photograph holds half its ratio to its own median, so twice the colour gives the colour)
    RiderPart p = riderPart(g.body, "skin", g.body.uvs); const F32 tone = skinTone(g.body, spec); if (tone.size() == p.colours.size()) p.colours = tone;
    p.texture = kitTexture(skinPhoto(spec), fine); tintOf(p, spec.skin.color, 2, SKIN_FLOOR); if (std::getenv("GP_RIDERLOG")) std::fprintf(stderr, "RIDER skin=%s photo=%s tint=%.3f,%.3f,%.3f tone=%zu/%zu first=%.2f,%.2f,%.2f\n", spec.skin.color.c_str(), p.texture.c_str(), p.tint[0], p.tint[1], p.tint[2], tone.size(), p.colours.size(), p.colours[0], p.colours[1], p.colours[2]); p.roughness = (float)std::min(1.0, 1.35 - 0.7 * spec.skin.shine) * 0.6f; out.parts.push_back(std::move(p));   // (0.6: the roughness map's middle)
  }
  { RiderPart p = riderPart(g.eyes, "eyes", g.eyes.uvs); p.texture = kitTexture("tex/eyes/" + spec.eyes + ".jpg", true); p.roughness = EYE_GLOSS; p.face = true; out.parts.push_back(std::move(p)); }
  for (const ProxyMesh& m : g.proxies) {   // avatar.ts:389 proxyMaterial, :456 refreshLook's tints
    RiderPart p = riderPart(m, m.kind, m.uvs); auto text = [&](const char* k) { const geo::Json* v = m.material.find(k); return v && v->type == geo::Json::Str ? v->s : std::string(); };
    auto flag = [&](const char* k) { const geo::Json* v = m.material.find(k); return v && v->type == geo::Json::Bool && v->b; };
    p.texture = kitTexture(text("texture"), fine); p.cut = flag("transparent") ? PROXY_CUT : 0.f;
    const bool strands = m.kind == "hair" || m.kind == "eyebrows" || m.kind == "eyelashes"; p.roughness = strands ? 0.66f : m.kind == "teeth" ? 0.3f : m.kind == "tongue" ? 0.45f : 0.8f; p.face = m.kind != "hair" && m.kind != "clothes";
    std::string hex; if (m.kind == "hair" || m.kind == "eyebrows") hex = spec.hair.color; else if (m.kind == "clothes") for (const Worn& c : spec.clothes) if (c.id == m.id && c.color) hex = *c.color;
    if (m.kind == "teeth") { p.tint[0] = 0.78f; p.tint[1] = 0.74f; p.tint[2] = 0.66f; } else if (m.kind == "tongue") p.tint[0] = p.tint[1] = p.tint[2] = 0.9f;
    else if (const std::string own = text("baseColor"); !own.empty()) { if (flag("tintable")) tintOf(p, hex.empty() ? own : hex, 2); }   // (a patterned garment is worn as photographed)
    else if (!hex.empty()) tintOf(p, hex);
    out.parts.push_back(std::move(p));
  }
  out.ok = true;
  return out;
}

// ---- the machines alone (crowd_bake.h)
BikeModel castBike(const CastBikeFit& c, double size, bool fine) {
  BikeFit f; f.k = size; f.bb = Vector3(0, c.bbY * size, 0); f.crank = c.crank * size; f.qFactor = c.pedalX * size; f.saddle = Vector3(0, c.saddleY * size, c.saddleZ * size); f.hip = Vector3(0, (c.saddleY + .09) * size, c.saddleZ * size); f.grip = Vector3(c.gripX * size, c.gripY * size, c.gripZ * size);
  f.wrist = Vector3(c.gripX * size, (c.gripY + .05) * size, (c.gripZ - .06) * size); f.lean = .4; f.pelvisTilt = .17; f.wheelRadius = c.wheel * size; f.rearZ = c.rear * size; f.frontZ = c.front * size; return riderBike(f, !fine);
}
CastMachines castMachines(double pramY, double pramZ, double plateZ) {
  CastMachines o; const std::array<float, 4> own{1, 1, 1, 1}, dark{.07f, .07f, .075f, 0}, gear{.78f, .76f, .7f, 0};
  auto add = [](BikePart& to, const bmesh::MeshData& d, const std::array<float, 4>& c, const std::function<bool(double, double, double)>& in = nullptr, double dy = 0, double dz = 0) {
    std::vector<int> at(d.pos.v.size() / 3, -1); auto keep = [&](uint32_t i) { return !in || in(d.pos.v[i * 3], d.pos.v[i * 3 + 1], d.pos.v[i * 3 + 2]); };
    for (size_t t = 0; t + 2 < d.idx.size(); t += 3) { if (!keep(d.idx[t]) || !keep(d.idx[t + 1]) || !keep(d.idx[t + 2])) continue; for (int k = 0; k < 3; k++) { const uint32_t i = d.idx[t + (size_t)k]; if (at[i] < 0) { at[i] = (int)(to.positions.size() / 3); const double q[3] = {d.pos.v[i * 3], d.pos.v[i * 3 + 1] - dy, d.pos.v[i * 3 + 2] - dz}; for (int e = 0; e < 3; e++) { to.positions.push_back((float)q[e]); to.normals.push_back((float)d.nor.v[i * 3 + (uint32_t)e]); } for (float v : c) to.colours.push_back(v); } to.indices.push_back((uint32_t)at[i]); } } };
  const bmesh::PramMeshes p = bmesh::buildPram(pramY, pramZ); add(o.pram, p.body, own); add(o.pram, p.dark, dark);
  const bmesh::WheelchairMeshes w = bmesh::buildWheelchair(0, 0, true, plateZ); const double az = -bmesh::CH_WHEEL_BACK, R = bmesh::CH_WHEEL_R; auto wheel = [&](double x, double y, double z) { return std::fabs(x) > bmesh::CH_WHEEL_X - .025 && std::hypot(y - R, z - az) < R + .02; }; auto rest = [&](double x, double y, double z) { return !wheel(x, y, z); };
  add(o.chairWheels, w.frame, {.62f, .63f, .65f, 0}, wheel, R, az); add(o.chairWheels, w.dark, dark, wheel, R, az); add(o.chair, w.frame, own, rest); add(o.chair, w.dark, dark, rest);
  const bmesh::SkateboardMeshes b = bmesh::buildSkateboard(); add(o.board, b.deck, own); add(o.board, b.gear, gear); return o;
}

}  // namespace cityport
