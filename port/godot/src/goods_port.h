// goods_port.h — the goods before the shops (geo/shop_goods.hpp) in the game. Worker: GoodsBuilder::tile once a tile, while its walls are at hand -> one gp::Part "goods:<tile>:<kind>" (mat "goods") a kind,
// the far shape in a MultiMesh, so the light sees it like all else. Main thread: goods::node() draws it and swaps in the near shape round the camera. GP_NOGOODS=1 off; GP_GOODSLOG=1 a line a tile.
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
namespace geo { struct CityData; class City; struct DrawnWall; struct MeshBuilder; namespace shop_wish { struct Span; } }
namespace gp {
struct TileGround;
/** the signs' second lines (geo/sign_scripts.hpp), laid from the finished signs: scriptsHere before the first sign is built */
void scriptsHere(const std::string& root, const std::string& city, bool upright);
void scriptLine(geo::MeshBuilder& lines, const geo::DrawnWall& w, const geo::shop_wish::Span& s);
void scriptPart(geo::MeshBuilder& lines, const std::string& key, TileGround& out);
struct GoodsBuilder { void tile(const geo::CityData& cd, geo::City& city, const std::string& root, const std::string& key, int tx, int tz, const std::map<double, std::vector<geo::DrawnWall>>& walls, TileGround& out); };
namespace goods { godot::Node3D* node(const godot::Ref<godot::MultiMesh>& far, int kind, const godot::String& name); }
}  // namespace gp
namespace godot {
class GoodsField : public Node3D {
  GDCLASS(GoodsField, Node3D)
 protected:
  static void _bind_methods() {}
 public:
  void setup(const Ref<MultiMesh>& far, int kind);
  void _process(double dt) override;
 private:
  Ref<MultiMesh> farM, nearM; MultiMeshInstance3D *farN = nullptr, *nearN = nullptr; PackedFloat32Array all; std::vector<uint8_t> isNear; int kind = 0, count = 0; double cx = 0, cz = 0, reach = 0, lastX = 1e18, lastZ = 1e18, wait = 0; bool any = false;
};
}  // namespace godot
