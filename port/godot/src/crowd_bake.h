// crowd_bake — the avatarkit half of the crowd, with no Godot types (avatarkit's bjs.hpp defines Vector3/Quaternion/Matrix, which clash with godot::*).
// Counterpart in the TS: render/crowd-baked.ts BakedCrowd.build / variant (the spec of each body and its one stride bake), plus the merge (mergedVariant).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace cityport {

// The rider's own bike (avatarkit render/bike.ts via rider.ts mergeBike): one mesh per part that moves, in that part's own frame, vertex colours = the materials' diffuse. Nodes (a Godot
// Node3D each, parented as listed): 0 root, 1 steer (pivots about `steerPivot` on `steerAxis`), 2 rear wheel, 3 front wheel (child of steer), 4 crank, 5 and 6 the pedals (children of crank).
// Babylon frame throughout (the same numbers as the body's vertices): a rotation about +x by a is Godot's Basis(X, a) on the same numbers.
struct BikePart { int node = 0; std::vector<float> positions, normals, colours; std::vector<uint32_t> indices; };
struct BikeModel {
  bool ok = false;
  std::vector<BikePart> parts;
  float pos[7][3] = {};                   // each node's position in its parent
  int parent[7] = {-1, 0, 0, 1, 0, 4, 4};
  float steerPivot[3] = {}, steerAxis[3] = {};
  double wheelRadius = 0.34;
};

struct CrowdBody {
  bool ok = false;
  int index = 0;           // crowd-baked.ts:variant `index` (the body's place in the plan; i % 10 < 2 runs)
  int gait = 0;            // 0 walk, 1 run, 2 cycle (geo::avatarkit::CrowdGait)
  double fps = 0, pace = 0, stride = 0, lowestY = 0;
  // the merged mesh (MergedGeometry): float32 as the TS's Float32Array
  std::vector<float> positions, normals, colours, boneIndices, boneWeights, uvs;
  std::vector<uint32_t> indices;
  std::vector<float> bake;     // (FRAMES + 1) frames x 22 matrices x 16 floats = the RGBA32F 88 x 33 texture
  std::string hairTexture;     // file of the hair's cut-out texture (the `.lo` low-quality one), empty = none
  std::string clothes;         // top + bottom ids, for logs
  BikeModel bike;              // the rider only (bakeRiderBody)
  std::string skinHex, topHex, bottomHex, hairHex;   // the seed spec's own colours (before the tint-white dressing): the rider's look
  int pose = -1;               // a two-wheeler rider (bakeRideBody): 0 stand, 1 seat, 2 moto
  double rideFit[10] = {};     // two-wheeler.ts measureRideFit: low, hip xyz, hand xyz, foot xyz (metres from the root)
  // a street entertainer body (bakeEntertainerBody): street-entertainers.ts Variant's lift and bone points at frame 0 (own frame, after the lift), its frame count
  int entKind = -1, entFrames = 0;
  double entLift = 0, entHead[3] = {}, entHandR[3] = {}, entHandL[3] = {}, entHub[3] = {}, entHips[3] = {};
};

// crowd-baked.ts:1104 wardrobeFor(region): call before the first body
void crowdWardrobe(const std::string& region);
// crowd-baked.ts:230 plan: body `index` of the street crowd, `cycle` = the pedalling variant (index 100 + i there)
CrowdBody bakeCrowdBody(int index, bool cycle);
// cafe-diners.ts:77 diner body `i`: a low-quality kit body in city clothes, the kit's chair sit (Sitting_Idle_Loop) baked over its loop (32 frames; the TS bakes 16), fps = frames / loop
CrowdBody bakeDinerBody(int i);
// two-wheelers.ts:134 two-wheeler rider `i` (counted over the poses in order) in `pose` (0 stand, 1 seat, 2 moto): its ride clip settled, the fit measured, the loop baked
CrowdBody bakeRideBody(int i, int pose);
// street-entertainers.ts:289 build(): body `order` 0..6 (crowd, statue, mime, painter, juggler, unicycle, slackline), its kind's clip (the derived Act_* ones) baked over FRAMES[kind] frames
CrowdBody bakeEntertainerBody(int order);
// game.ts:1799 the rider's own body: cityClothes(randomSpec(seed), seed, -1), baked as the pedalling variant (white, neutral) so the shader tints it with the instance colours
CrowdBody bakeRiderBody(double seed);

}  // namespace cityport
