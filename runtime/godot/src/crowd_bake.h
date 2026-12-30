// crowd_bake — the avatarkit half of the crowd, with no Godot types (avatarkit's bjs.hpp defines Vector3/Quaternion/Matrix, which clash with godot::*).
// Counterpart in the TS: render/crowd-baked.ts BakedCrowd.build / variant (the spec of each body and its one stride bake), plus the merge (mergedVariant).
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace cityport {

// The rider's own bike (avatarkit render/bike.ts via rider.ts mergeBike): one mesh per part that moves, in that part's own frame, vertex colours = the materials' diffuse. Nodes (a Godot
// Node3D each, parented as listed): 0 root, 1 steer (pivots about `steerPivot` on `steerAxis`), 2 rear wheel, 3 front wheel (child of steer), 4 crank, 5 and 6 the pedals (children of crank).
// Babylon frame throughout (the same numbers as the body's vertices): a rotation about +x by a is Godot's Basis(X, a) on the same numbers.
struct BikePart { int node = 0; std::vector<float> positions, normals, colours; std::vector<uint32_t> indices; std::vector<float> uvs; };      // uvs: only the player's own bicycle (geo/city_bike.hpp): its colours are then a material and a colour
struct BikeModel {
  bool ok = false;
  std::vector<BikePart> parts;
  float pos[7][3] = {};                   // each node's position in its parent
  int parent[7] = {-1, 0, 0, 1, 0, 4, 4};
  float steerPivot[3] = {}, steerAxis[3] = {};
  double wheelRadius = 0.34;
  float lampAt[3] = {0, 1.0f, 0.5f}, tailAt[3] = {0, 0.8f, -0.2f}; bool ownLamps = false;   // the bike's lights: on the bar (turns with it), under the saddle
};

// one mesh of the rider's kit body as the kit draws it (avatar.ts: the skin, the eyes, and each MakeHuman proxy with its own texture)
struct RiderPart {
  std::string kind, texture;                 // texture: a file, empty = the tint alone
  std::vector<float> positions, normals, uvs, colours, boneIndices, boneWeights;   // colours: rgba per vertex (the skin's occlusion and complexion), 1 elsewhere
  std::vector<uint32_t> indices;
  float tint[3] = {1, 1, 1};                 // linear, multiplies the texture (avatar.ts tintFor)
  float roughness = 0.8f, cut = 0;           // cut: alpha below this is not drawn (0 = opaque)
  bool face = false;                         // rider.ts RIDER_PERF.faceParts: left out while the camera cannot see the face
};

struct CrowdBody {
  bool ok = false;
  int index = 0;           // crowd-baked.ts:variant `index` (the body's place in the plan; i % 10 < 2 runs)
  int gait = 0;            // 0 walk, 1 run, 2 cycle (geo::avatarkit::CrowdGait), 3 chair, 4 pram, 5 skate (crowd-baked.ts:161)
  double fps = 0, pace = 0, stride = 0, lowestY = 0;
  // the merged mesh (MergedGeometry): float32 as the TS's Float32Array
  std::vector<float> positions, normals, colours, boneIndices, boneWeights, uvs;
  std::vector<uint32_t> indices;
  std::vector<float> bake;     // (FRAMES + 1) frames x 22 matrices x 16 floats = the RGBA32F 88 x 33 texture
  std::string hairTexture;     // file of the hair's cut-out texture (the `.lo` low-quality one), empty = none
  std::string clothes;         // top + bottom ids, for logs
  BikeModel bike;              // the rider only (bakeRiderBody)
  std::vector<RiderPart> parts;                 // the rider only: his own meshes, in place of the merged one
  std::vector<float> standBake; double standFps = 0;   // the rider only: on his feet (Idle_Loop), aboard a cable car (rider.ts:488 setStanding)
  std::vector<float> fpvBake; std::vector<std::array<double, 3>> eyes;   // the rider only: the first-person pose per crank frame, and where his eyes are (rider_view.hpp)
  std::string skinHex, topHex, bottomHex, hairHex;   // the seed spec's own colours (before the tint-white dressing): the rider's look
  int pose = -1;               // a two-wheeler rider (bakeRideBody): 0 stand, 1 seat, 2 moto
  double rideFit[10] = {};     // two-wheeler.ts measureRideFit: low, hip xyz, hand xyz, foot xyz (metres from the root)
  // a street entertainer body (bakeEntertainerBody): street-entertainers.ts Variant's lift and bone points at frame 0 (own frame, after the lift), its frame count
  int entKind = -1, entFrames = 0;
  std::array<float, 63> rest{};     // where the 21 joints are at rest (x, y, z each), for bodies of geo/cast.hpp that take over a baked motion (cast_riders.cpp)
  double lift = 0;             // a wheelchair user's or a skater's root over the ground (0: the walkers' own)
  double entLift = 0, entHead[3] = {}, entHandR[3] = {}, entHandL[3] = {}, entHub[3] = {}, entHips[3] = {};
};

// crowd-baked.ts:1104 wardrobeFor(region): call before the first body
void crowdWardrobe(const std::string& key, double warmShare = -1);
// crowd-baked.ts:230 plan: body `index` of the street crowd, `cycle` = the pedalling variant (index 100 + i there)
CrowdBody bakeCrowdBody(int index, bool cycle);
// crowd-baked.ts:229..252: body `i` of the pram pushers (gait 4), the skaters (5) or the wheelchair users (3), the pram, board or chair merged in (its frame wears the instance's prop colour)
CrowdBody bakeRolling(int i, int gait);
constexpr int ROLLING_BODIES = 2;   // crowd-baked.ts PRAM_BODIES, SKATE_BODIES, CHAIR_BODIES
// beach-crowd.ts:107 body `i` of eight (beachwear, lying or sitting on the ground), cable-riders.ts:68 passenger `i` of four (standing, sitting), buskers.ts:432 the guitarist, accordionist,
// trumpeter and listener (their hands and head at frame 0 in entHandR, entHandL, entHead, entHips (forearm.R), entHub (forearm.L), no lift added): 16 frames, `lift` over the ground
CrowdBody bakeBeachBody(int i);
CrowdBody bakeCableBody(int i);
CrowdBody bakeBuskerBody(int kind);
// cafe-diners.ts:77 diner body `i`: a low-quality kit body in city clothes, the kit's chair sit (Sitting_Idle_Loop) baked over its loop (32 frames; the TS bakes 16), fps = frames / loop
CrowdBody bakeDinerBody(int i);
// two-wheelers.ts:134 two-wheeler rider `i` (counted over the poses in order) in `pose` (0 stand, 1 seat, 2 moto): its ride clip settled, the fit measured, the loop baked
CrowdBody bakeRideBody(int i, int pose);
// street-entertainers.ts:289 build(): body `order` 0..6 (crowd, statue, mime, painter, juggler, unicycle, slackline), its kind's clip (the derived Act_* ones) baked over FRAMES[kind] frames
CrowdBody bakeEntertainerBody(int order);
// game.ts:1799 the rider's own body: cityClothes(randomSpec(seed), seed, -1), the kit's full meshes and textures, pedalling. `fine`: the kit's high quality (desktop), else its medium and the small textures (engine.ts suggestQuality)
CrowdBody bakeRiderBody(double seed, bool fine);

// ---- the machines without anybody on them, for the riders of geo/cast_riding.hpp (cast_riders.cpp). Colours: alpha 1 = takes the machine's own colour, 0 = keeps this one
struct CastBikeFit { double bbY, crank, pedalX, saddleY, saddleZ, gripX, gripY, gripZ, wheel, rear, front; };
BikeModel castBike(const CastBikeFit& f, double size, bool fine);      // the kit's bicycle round those points; fine: the player's own (round tyres, its own colours, alpha 1 everywhere)
struct CastMachines { BikePart pram, chair, chairWheels, board; };      // the pram with its handle at (pramY, pramZ), the wheelchair with its seat's middle over the origin and its big wheels apart (about their axle), the skateboard
CastMachines castMachines(double pramY, double pramZ, double plateZ);

}  // namespace cityport
