// layers_port.h — what ground_port.h adds around the buildTile parts: the J10 layers (render/quays.ts, bridge-structures.ts, stairs.ts), the street tunnels
// (render/tunnels.ts) and the near-field grass (render/grass-mask.ts + grass-near.ts). The geo headers are heavy, so everything lives in layers_port.cpp behind this slim interface.
//   worker thread:  LayerBuilder::init(cityData, city, root) once, LayerBuilder::tile(key, tx, tz, out) per tile -> extra gp::Part's in the tile's TileGround:
//                     quays / bridge-structure / stair meshes (one per material, ordinary cartoon-static materials), tunnel meshes (special 1), the tile's grass raster (special 2)
//   main thread:    makeNode() -> layersRegister / layersNode when it adopts such a part;  GroundMats::frame() -> layersFrame(): the tunnels' visibility from the camera and the
//                   grass window / uniforms.  Per-frame hook for a host that does not call GroundMats::frame (RidePort and CityPort both do): layersFrame(*gmats.L, camTS, seconds).
// Tunables (env, read once): GP_NOLAYERS=1 all off; GP_NOQUAYS / GP_NOTUNNELS / GP_NOGRASS; GP_GRASSQ=high (default medium); GP_DEBUG prints a line per build.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;
struct Part;
struct LayersShared;  // main-thread state shared by the parts of one city (tunnel registry, grass mask, grass nodes): defined in layers_port.cpp

struct LayerBuilder {
  LayerBuilder();
  ~LayerBuilder();
  std::shared_ptr<LayersShared> sh;
  /** once, before any tile (GroundBuilder::init); the tiles stream in through addTile */
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  /** a tile's data arrived (game.ts:1765 onTile(tunnels.add)): when it brings new bores the tunnels are built again; returns the keys of built-or-not tiles whose
   *  tunnel pieces changed (the caller rebuilds the ones already built) */
  std::vector<std::string> addTile(const geo::TileData& td);
  /** one tile's layer meshes, tunnel meshes assigned to it and grass raster, appended to out.parts as packed (not yet meshed) parts */
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  struct Impl;
  std::unique_ptr<Impl> I;
};

/** special 2 (the grass-mask holder): registers the tile's raster, returns an empty node that lives and dies with the tile */
godot::Node3D* layersNode(const Part& p, const godot::String& name);
/** special 1 (a tunnel mesh): remembers the node so layersFrame can enable / disable it */
void layersRegister(const Part& p, godot::Node* node);
/** tunnels.ts:188 hides(edgeId): the edge lies in a tunnel the camera is not in; cars and walkers on it are not drawn */
bool layersHides(const LayersShared& L, double edgeId);
/** tunnels.ts cameraInside (as of the last layersFrame): ground shadow decals are hidden then */
bool layersCameraInside();
/** every frame: camTS = the camera in the TS frame (z negated), seconds = a clock */
void layersFrame(LayersShared& L, const godot::Vector3& camTS, double seconds);
}  // namespace gp
