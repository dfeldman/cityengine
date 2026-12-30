// statues_port.h — render/statues.ts + render/vases.ts + render/paris/roundabout-monuments.ts (geo/statues.hpp, geo/vases.hpp) on the Godot side.
//   StatuesBuilder  worker thread, per tile (like arcades_port): the procedural pedestals of the statues standing in the tile and the Paris roundabout monuments in it
//                   -> up to two gp::Part's, mat "cartoonLandmark". init() reads the manifests (<city>-statues.json or <region>-statues.json + its -img2glb.json), places every
//                   entry that has its own lat/lon on the city's terrain, and keeps the generic street figures 6 m off each (game.ts:1218 noFigureNear; 1.5 m off a vase).
//   StatuePool      main thread, a registered Node3D: the photo-made GLB statues standing on those pedestals, by distance (statues.ts Statues.update: the nearest within each one's
//                   range, MAX_LOADED distinct files, MAX_PLACED copies; LOD files by lodRanges with hysteresis). Each file is read OFF the main thread by GLTFDocument on a
//                   WorkerThreadPool task (one tick adopts at most PLACE_PER_TICK copies, so no frame stalls); a copy is a duplicate() sharing the file's meshes and materials.
//                   Also Versailles's vases (vases.ts): the cells are built on a task, adopted a cell a tick, shown near / far / hidden by distance.
// Files read: <kit>/<path from runtime/assets/statue-models-<region>.json> (assetkit's img2glb/{paris,guided}/<id>/<id>.lod<N>.glb, .assetmgr/modelpack/<id>.lod<N>.glb) and
// <repo>/public/models/<model> (the hand-made GLBs). GP_STATUE_ASSETLOG=<file> appends every file actually read, for a later asset manager. <kit> = $ASSETKIT_DIR or /Users/dfeldman/assetkit.
// Tunables: quality.h statues / vases / statueRange / statueMaxLoaded / statueMaxPlaced / statueLodMin; env GP_NOSTATUES=1 turns it all off, GP_DEBUG a line per tile.
// A statue ATTACHED to a procedural landmark (`attach.to`, 282 Paris / 52 SF) is placed once its host is: ground_port.h calls StatuesBuilder::host() for every landmark it resolves
// (the placed-list record of landmarks.ts:1858: x, y, z, rotation), which runs geo::statues::attachPlace on each statue naming it; the pool adopts the result on its next tick.
// Only hosts the port builds (landmarks_port.cpp's table) ever report, so the others stay unplaced (their pedestal-less figures need the host's frame).
#pragma once
#include <atomic>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include <godot_cpp/classes/gltf_document_extension.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;
struct GroundMats;
struct StatuesShared;

/** studio_port.cpp: a statue as the manifest names it, and which landmark it is fixed to */
struct StatueName { std::string id, name, host; double height = 0; std::vector<double> ranges; };
struct StatueSpot { double x = 0, y = 0, z = 0, ground = 0; };
struct StatuesBuilder {
  StatuesBuilder();
  ~StatuesBuilder();
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  std::shared_ptr<StatuesShared> shared() const;
  long pedestals() const;   // built so far (totals over the tiles built)
  long monuments() const;
  long entries() const;     // in the manifest(s)
  long placed() const;      // with a place: their own lat/lon, or (attached) their host's frame once it is placed
  long attached() const;    // entries with `attach.to`
  long attachedPlaced() const;  // of those, how many have their host's frame so far
  bool hosts(const std::string& name) const;   // whether a statue stands on this landmark
  /** landmarks.ts:1858 a landmark was placed (the TS's `placed` list record): every statue attached to `name` gets its place (worker thread; the pool picks it up) */
  void host(const std::string& name, double x, double y, double z, double rotation);
  /** the manifest's `replaces`: this landmark's stand-in is not built, a model stands there */
  bool replaces(const std::string& name) const;
  // studio_port.cpp: the list, where one stands (once its host is placed), and only these drawn (by their numbers in the list; null: all)
  std::vector<StatueName> names() const;
  std::optional<StatueSpot> placeOf(size_t i) const;
  void only(std::shared_ptr<const std::set<size_t>> which);
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp

namespace godot {
/** assetkit's img2glb files list KHR_mesh_quantization as required (positions / normals / uvs in 16-bit integers); GLTFDocument decodes any accessor type, but refuses a file that
 *  requires an extension nobody claims. This claims it. */
class StatueGltfExt : public GLTFDocumentExtension {
  GDCLASS(StatueGltfExt, GLTFDocumentExtension)
 protected:
  static void _bind_methods() {}
 public:
  PackedStringArray _get_supported_extensions() override { PackedStringArray a; a.push_back("KHR_mesh_quantization"); return a; }
};
class StatuePool : public Node3D {
  GDCLASS(StatuePool, Node3D)
  struct Impl;
  std::unique_ptr<Impl> I;
 protected:
  static void _bind_methods();
 public:
  StatuePool();
  ~StatuePool();
  void setup(std::shared_ptr<gp::StatuesShared> sh, gp::GroundMats* mats);
  /** one frame: (x, z) is the rider; every 250 ms the pool places, loads and lets go */
  void tick(double dt, double x, double z);
  void _load(int job);
  void _vases();
  bool settled() const;      // at the last look every statue in range stood there, or has no file
  void ask();                // look again at the next tick
  bool sizeOf(const std::string& id, double& top, double& half, int64_t& tris) const;   // of a statue that stands there now: its top (world), half its width, its triangles
  int copies() const;        // GLB statues in the scene now
  int copiesMax() const;
  int files() const;         // distinct model files held
  int filesMax() const;
  int failed() const;        // slots whose file could not be read
  long loads() const;        // files read so far
  int vaseCount() const;
  int vaseCellsShown() const;
  double tickMsMax() const;
  double adoptMsMax() const;
};
void statueGltfExtRegister();   // first StatuePool
void statueGltfExtRelease();    // register_types.cpp term (SCENE level)
}  // namespace godot
