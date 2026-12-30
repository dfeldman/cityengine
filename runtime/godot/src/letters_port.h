// letters_port.h — large lettering with depth (geo/letters3d.hpp): the famous name signs of runtime/assets/signs/letters.json (geo/letter_signs.hpp), and the landmarks' own big flat or stroke-drawn
// names set in real typefaces that stand off the wall.
//   worker thread:  LettersBuilder::init once; host(out, landmark) right after a landmark's mesh is pushed: the signs that hang on it; tile(key) after the tile's buildings: the signs on
//                   ordinary buildings. Each finds its wall or roof by rays against those meshes. -> one gp::Part "letters3d:<name>", mat "letters3d" (shaders/letters-port.gdshaderinc)
//   main thread:    ground_port.h GroundMats builds the material and gives it the time
// GP_NOLETTERS=1 off; GP_LETTERLOG=1 one line a sign: its place, gap to the host, height, facing (tests/letters_check.py reads them).
#pragma once
#include <map>
#include <memory>
#include <string>
namespace geo { struct CityData; class City; struct MeshBuilder; struct PlacedSign; }
namespace gp {
struct TileGround;
struct LettersBuilder {
  LettersBuilder(); ~LettersBuilder();
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  void host(const std::string& landmark, TileGround& out);   // the landmark's mesh is the last part of `out`
  void tile(const std::string& key, int tx, int tz, const std::map<std::string, geo::MeshBuilder>& walls, TileGround& out);
  struct Impl; std::unique_ptr<Impl> I;
};
namespace letters {
/** a landmark's own flat sign, big enough to have depth: drawn into `o` (true), or left to the caller (false). A sign that letters.json replaces is taken and not drawn */
bool flat(const std::string& landmark, const geo::PlacedSign& p, double scale, geo::MeshBuilder& o);
void push(const std::string& name, geo::MeshBuilder& o, TileGround& out);
}
}  // namespace gp
