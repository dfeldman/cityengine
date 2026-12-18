// avatarkit/crowd_baked.hpp — cityengine src/render/crowd-baked.ts, the animation half: one stride of a kit body baked into skinning matrices (variant(), strideOf()), and
// the crowd merge (mergeCrowdGeometry, the part-id classification of mergedVariant, the colour constants) so Godot can build one merged mesh per variant.
// Walk, run and cycle variants (the cyclist's bike prop, prams, skaters and wheelchair sitters are the remaining cases: see README).
//
// How a consumer reads the bake. `BakedStride::data` is FRAMES + 1 = 33 frames of 22 matrices (21 skinning matrices = inverseBind * boneWorld, then the identity that rigid
// props ride on), 352 floats a frame, each matrix 16 floats in Babylon's row-vector convention: out = v * M, so floats 0..11 are the 3x3 basis (rows of 4, last of each row 0)
// and floats 12, 13, 14 the translation, 15 = 1; the frame is Babylon's left-handed one (+Z forward, +Y up, +X the avatar's right hand: spec.ts) with feet at y = 0.
// Babylon uploads them as an RGBA32F texture (width 4*22 = 88 texels, height 33 frames): texel x = 4*bone + row, y = frame, so a Godot RGBA32F image with the same
// layout (or a Texture2D read as `texelFetch(tex, ivec2(4*bone + row, frame), 0)`) feeds the merged mesh's skinning: pos = sum_i w_i * (pos * M_bone_i) over the four
// (boneIndices, boneWeights) per vertex; a rigid prop's vertices carry bone 21 (= N_BONES, the identity), weight 1. Playback (Babylon's bakedVertexAnimation include, per
// instance settings = crowdInstanceSettings): total = FRAMES + 1 = 33, t = time * speed / total, after the first cycle it plays frames 1..32 (the last repeats frame 0), frame
// = floor(mod(fract(t) * n + offset, n)). `fps` = FRAMES / stride at the baked pace, scaled by the walker's own speed / pace.
#pragma once
#include <functional>
#include <vector>

#include "anim.hpp"

namespace geo {
namespace avatarkit {

constexpr double BAKE_SPEED = 1.35;      // crowd-baked.ts:60
constexpr int FRAMES = 32;               // :62
constexpr double CYCLE_CADENCE = 70;     // :71
constexpr double CYCLE_SPEED = 4.2;      // :72
constexpr double RUN_SPEED = 3.0;        // :335 (variant(): the athletic variants' pace)
constexpr double CYCLE_EFFORT = 0.3;     // :360
// :140 the part ids written into the merged mesh's vertex colour alpha
constexpr int P_SKIN = 0, P_TOP = 1, P_BOTTOM = 2, P_HAIR = 3, P_PLAIN = 4, P_FRAME = 5;
constexpr double MERGE_HAIR_ALPHA = 0.4;                           // :119
constexpr std::array<double, 3> EYE_COLOUR = {0.12, 0.1, 0.09};    // :122
constexpr std::array<double, 3> SHOE_COLOUR = {0.07, 0.065, 0.06}; // :124
constexpr double CLOTH_SHADE = 0.85, SKIN_SHADE = 1;               // :127-128
constexpr bool MERGE_HAIR_CUT = true, MERGE_EYES = true;           // :117,121
constexpr double HAIR_SHADE = 0.8;                                 // :130

// crowd-baked.ts:654 packRgb: an 8-bit-per-channel colour in one float, r + 256 g + 65536 b (exact in a float32; the instance colour's four floats are skin, top, bottom, hair)
inline double packRgb(double r, double g, double b) {
  auto q = [](double x) { return jsRound(jsMin(1, jsMax(0, x)) * 255); };
  return q(r) + 256 * q(g) + 65536 * q(b);
}
// crowd-baked.ts:514 an instance's bakedVertexAnimationSettingsInstanced: [from, to, offset, speed]; offset = (id * 7.31) % FRAMES; speed = fps * walkerSpeed / pace
// (a chair / skateboard body plays at its own fps)
inline std::array<float, 4> crowdInstanceSettings(double walkerId, double fps, double walkerSpeed, double pace, bool ownPace = false) {
  return {0.f, (float)FRAMES, (float)std::fmod(walkerId * 7.31, FRAMES), (float)(ownPace ? fps : fps * (walkerSpeed / pace))};
}

enum class CrowdGait { Walk, Run, Cycle };

// :335 gait of a variant: `index % 10 < 2 ? 'run' : 'walk'`, cyclists are built apart (variant(spec, index, cycle=true))
inline CrowdGait crowdGaitOf(int index, bool cycle = false) { return cycle ? CrowdGait::Cycle : index % 10 < 2 ? CrowdGait::Run : CrowdGait::Walk; }
inline double crowdPace(CrowdGait g) { return g == CrowdGait::Cycle ? CYCLE_SPEED : g == CrowdGait::Run ? RUN_SPEED : BAKE_SPEED; }

// :1008 strideOf — one stride of the kit's walk (or run) at this pace, found by watching its gait phase wrap
inline double strideOf(AvatarRig& avatar, double pace) {
  avatar.setMotion(MotionPatch().mode(MotionMode::Walk).speed(pace));
  avatar.animator.snap();
  for (int i = 0; i < 90; i++) avatar.update(1.0 / 60);
  double step = 1.0 / 600;
  double t = 0;
  int wraps = 0;
  double start = 0;
  double last = avatar.animator.gaitPhase();
  while (wraps < 2 && t < 5) {
    avatar.update(step);
    t += step;
    double p = avatar.animator.gaitPhase();
    if (p < last) { wraps++; if (wraps == 1) start = t; }
    last = p;
  }
  return t - start;
}

struct BakedStride {
  bool ok = false;
  double stride = 0, pace = 0, fps = 0;
  CrowdGait gait = CrowdGait::Walk;
  int frames = FRAMES + 1, floatsPerFrame = BONE_MATRIX_FLOATS;
  std::vector<float> data;  // (FRAMES + 1) * 352
  std::vector<double> nodes;  // per frame: 21 quaternions (x y z w) then the hips node's position (87 doubles): the posed skeleton behind each frame
};

// :335-390 variant(): the walk / run / cycle stride bake (the part of it that touches the skeleton)
inline BakedStride bakeStride(AvatarRig& avatar, CrowdGait gait) {
  BakedStride out;
  bool cycle = gait == CrowdGait::Cycle;
  out.gait = gait;
  out.pace = crowdPace(gait);
  double stride = cycle ? 60 / CYCLE_CADENCE : strideOf(avatar, out.pace);
  if (!(stride > 0.2 && stride < 3)) return out;
  auto pose = [&](int f) {
    if (cycle) avatar.setMotion(MotionPatch().mode(MotionMode::Cycle).speed(out.pace).cadence(CYCLE_CADENCE).crank(((double)f / FRAMES) * M_PI * 2).effort(CYCLE_EFFORT));
  };
  if (cycle) {
    pose(0);
    avatar.animator.snap();
    for (int i = 0; i < 90; i++) { pose(i % FRAMES); avatar.update(1.0 / 60); }
    pose(0);
    avatar.update(1.0 / 600);
  }
  out.data.assign((size_t)BONE_MATRIX_FLOATS * (FRAMES + 1), 0.f);
  double dt = stride / FRAMES;
  for (int f = 0; f <= FRAMES; f++) {
    if (f > 0) { pose(f); avatar.update(dt); }
    avatar.boneMatrices(out.data.data() + (size_t)f * BONE_MATRIX_FLOATS);
    for (int i = 0; i < N_BONES; i++) { const Quaternion& q = avatar.nodeQuat[i]; out.nodes.insert(out.nodes.end(), {q.x, q.y, q.z, q.w}); }
    out.nodes.insert(out.nodes.end(), {avatar.nodePos[HIPS].x, avatar.nodePos[HIPS].y, avatar.nodePos[HIPS].z});
  }
  out.stride = stride;
  out.fps = FRAMES / stride;
  out.ok = true;
  return out;
}


// crowd-baked.ts:258 chairVariant (FRAMES = 32) and cafe-diners.ts:94 variant (FRAMES = 16): a kit clip (Sitting_Idle_Loop, Idle_Loop, ...) baked over its loop. `loop` is the
// clip's length in seconds clamped to 1..4; fps = frames / loop. Not ported: the wheelchair / skateboard props and skateStance (Babylon world matrices), and the café's
// skinned-bounds `lift` (the lowest skinned vertex).
struct BakedClip { bool ok = false; double loop = 0, fps = 0; int frames = 0; std::vector<float> data; std::vector<double> nodes; };
// `settled`: called once the clip has played its 40 settling frames and before the bake runs on (two-wheelers.ts:183 measures the rider's fit there)
// `maxLoop`: the loop's cap in seconds (the café's and the riders' 4; street-entertainers.ts:352 bakes up to 6); `still`: the frozen pose (street-entertainers.ts:354: loop 1, every frame at dt 0)
inline BakedClip bakeClipLoop(AvatarRig& avatar, const ClipSet& set, const std::string& clip, int frames, const std::function<void(AvatarRig&)>& settled = nullptr, double maxLoop = 4, bool still = false) {
  BakedClip out;
  avatar.animator.useClips(&set);
  avatar.animator.play(clip);
  for (int i = 0; i < 40; i++) avatar.update(1.0 / 60);
  if (settled) settled(avatar);
  const Clip* c = set.find(clip);
  out.loop = still ? 1 : jsMin(maxLoop, jsMax(1, (c ? c->frames : 60) / set.fps));
  out.frames = frames;
  out.data.assign((size_t)BONE_MATRIX_FLOATS * (frames + 1), 0.f);
  for (int f = 0; f <= frames; f++) {
    if (f > 0) avatar.update(still ? 0 : out.loop / frames);
    avatar.boneMatrices(out.data.data() + (size_t)f * BONE_MATRIX_FLOATS);
    for (int i = 0; i < N_BONES; i++) { const Quaternion& q = avatar.nodeQuat[i]; out.nodes.insert(out.nodes.end(), {q.x, q.y, q.z, q.w}); }
    out.nodes.insert(out.nodes.end(), {avatar.nodePos[HIPS].x, avatar.nodePos[HIPS].y, avatar.nodePos[HIPS].z});
  }
  out.fps = frames / out.loop;
  out.ok = true;
  return out;
}

// ---------------------------------------------------------------------------------------------------------------- the merge
// render/avatar.ts:469 skinTone: the body's vertex colour (baked occlusion times the complexion), float32
inline F32 skinTone(const BodyMesh& d, const AvatarSpec& spec) {
  F32 c(d.ao.size() * 4);
  double redness = spec.skin.redness, blotchiness = spec.skin.blotchiness, beard = spec.skin.beard;
  const F32& t = d.tone;
  bool hasTone = !t.empty();
  for (size_t i = 0; i < d.ao.size(); i++) {
    double o = 0.3 + 0.7 * d.ao[i];
    double r = 1, g = 1, b = 1;
    if (hasTone) {
      double red = t[4 * i] * redness * 2, shade = t[4 * i + 1], bd = t[4 * i + 2] * beard, bl = t[4 * i + 3] * blotchiness * 0.07;
      r = (1 + 0.05 * red - 0.05 * shade - 0.14 * bd) * (1 + bl);
      g = (1 - 0.1 * red - 0.08 * shade - 0.1 * bd) * (1 + bl * 0.8);
      b = (1 - 0.08 * red - 0.03 * shade - 0.02 * bd) * (1 + bl * 0.6);
    }
    c[4 * i] = (float)(o * r); c[4 * i + 1] = (float)(o * g); c[4 * i + 2] = (float)(o * b); c[4 * i + 3] = 1;
  }
  return c;
}

// :662 MergeSource (positions etc. are float32 as the TS's Float32Array.from; a flat colour (3) or one rgba per vertex)
struct MergeSource {
  F32 positions, normals;
  U32 indices;
  bool hasBones = false;
  F32 boneIndices, boneWeights;
  std::vector<double> colour;  // 3 values (flat) or 4 per vertex
  double shade = 1;
  int part = 0;
  F32 uvs;  // empty = none
};
struct MergedGeometry { F32 positions, normals, colours, boneIndices, boneWeights, uvs; U32 indices; };

// :679 mergeCrowdGeometry
inline MergedGeometry mergeCrowdGeometry(const std::vector<MergeSource>& sources, double identityBone) {
  size_t nv = 0, ni = 0;
  for (auto& s : sources) { nv += s.positions.size() / 3; ni += s.indices.size(); }
  MergedGeometry g;
  g.positions.assign(nv * 3, 0.f); g.normals.assign(nv * 3, 0.f); g.colours.assign(nv * 4, 0.f);
  g.boneIndices.assign(nv * 4, 0.f); g.boneWeights.assign(nv * 4, 0.f); g.uvs.assign(nv * 2, 0.f);
  g.indices.assign(ni, 0u);
  size_t v0 = 0, i0 = 0;
  for (auto& s : sources) {
    size_t n = s.positions.size() / 3;
    std::copy(s.positions.begin(), s.positions.end(), g.positions.begin() + v0 * 3);
    if (s.normals.size() == n * 3) std::copy(s.normals.begin(), s.normals.end(), g.normals.begin() + v0 * 3);
    if (s.hasBones) {
      std::copy(s.boneIndices.begin(), s.boneIndices.end(), g.boneIndices.begin() + v0 * 4);
      std::copy(s.boneWeights.begin(), s.boneWeights.end(), g.boneWeights.begin() + v0 * 4);
    }
    if (!s.uvs.empty() && s.uvs.size() == n * 2) std::copy(s.uvs.begin(), s.uvs.end(), g.uvs.begin() + v0 * 2);
    double k = s.shade;
    bool flat = s.colour.size() == 3;
    for (size_t v = 0; v < n; v++) {
      size_t o = (v0 + v) * 4;
      if (!s.hasBones) { g.boneIndices[o] = (float)identityBone; g.boneWeights[o] = 1; }
      size_t c = flat ? 0 : v * 4;
      g.colours[o] = (float)(s.colour[c] * k);
      g.colours[o + 1] = (float)(s.colour[c + 1] * k);
      g.colours[o + 2] = (float)(s.colour[c + 2] * k);
      g.colours[o + 3] = (float)s.part;
    }
    for (size_t i = 0; i < s.indices.size(); i++) g.indices[i0 + i] = s.indices[i] + (uint32_t)v0;
    v0 += n;
    i0 += s.indices.size();
  }
  return g;
}

// :785 mergedVariant (geometry only): the kit's meshes in the avatar's order (body, eyes, cornea, then the proxies) classified into the part ids; dropped: cornea,
// eyebrows, eyelashes, tongue, teeth. `props` are rigid parts already in the body's frame (a bike, pram, chair), each a MergeSource with hasBones = false.
inline MergedGeometry mergedVariantGeometry(const AvatarGeometry& g, const AvatarSpec& spec, int identityBone, const std::vector<MergeSource>& props = {}) {
  std::vector<MergeSource> sources;
  std::string topId = spec.clothes.size() > 0 ? spec.clothes[0].id : "";
  std::string bottomId = spec.clothes.size() > 1 ? spec.clothes[1].id : "";
  auto add = [&](const MeshPart& m, int part, std::vector<double> colour, double shade, const F32* uvs) {
    MergeSource s;
    s.positions = m.positions; s.normals = m.normals; s.indices = m.indices;
    s.hasBones = true; s.boneIndices = m.boneIndices; s.boneWeights = m.boneWeights;
    s.colour = std::move(colour); s.shade = shade; s.part = part;
    if (uvs) s.uvs = *uvs;
    sources.push_back(std::move(s));
  };
  // body (:808 P_SKIN: the occlusion/complexion colour when the buffer matches, else white)
  {
    F32 ao = g.body.ao.empty() ? F32() : skinTone(g.body, spec);
    std::vector<double> colour;
    if (!ao.empty() && ao.size() == (g.body.positions.size() / 3) * 4) colour.assign(ao.begin(), ao.end()); else colour = {1, 1, 1};
    add(g.body, P_SKIN, colour, SKIN_SHADE, nullptr);
  }
  if (MERGE_EYES) add(g.eyes, P_PLAIN, {EYE_COLOUR[0], EYE_COLOUR[1], EYE_COLOUR[2]}, 1, nullptr);
  for (const ProxyMesh& p : g.proxies) {
    bool isHair = p.kind == "hair";
    int part;
    if (isHair) part = P_HAIR;
    else if (p.kind == "eyebrows" || p.kind == "eyelashes" || p.kind == "tongue" || p.kind == "teeth") continue;
    else if (!topId.empty() && p.kind == "clothes" && p.id == topId) part = P_TOP;
    else if (!bottomId.empty() && p.kind == "clothes" && p.id == bottomId) part = P_BOTTOM;
    else part = P_PLAIN;
    bool tex = false;
    if (isHair) { const Json* t = p.material.find("texture"); tex = t && t->type == Json::Str && !t->s.empty(); }
    bool cut = isHair && MERGE_HAIR_CUT && tex;
    std::vector<double> colour = part == P_PLAIN ? std::vector<double>{SHOE_COLOUR[0], SHOE_COLOUR[1], SHOE_COLOUR[2]} : std::vector<double>{1, 1, 1};
    double shade = part == P_TOP || part == P_BOTTOM ? CLOTH_SHADE : part == P_HAIR ? (MERGE_HAIR_CUT ? 1 : HAIR_SHADE) : 1;
    add(p, part, colour, shade, cut ? &p.uvs : nullptr);
  }
  for (auto& pr : props) sources.push_back(pr);
  return mergeCrowdGeometry(sources, identityBone);
}

}  // namespace avatarkit
}  // namespace geo
