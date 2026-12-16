// quickmarks_port.h — quickmarks.ts (civic/school/museum flags, church bell towers, hotel flags) and metrosigns.ts (the Guimard
// "METROPOLITAIN" panels) wired as per-tile parts, the way extras_port.h adds its layers.
//   worker thread:  QuickMarksBuilder::init(cityData, city) once; tile(key, out) per tile -> parts "cartoonLandmark" (quickmarks) and "metroSign".
//   main thread:    GroundMats::get builds "metroSign" (ground_port.h). The lettering is a baked texture (port/tools/metrosign-atlas.mjs -> assets/metrosign.png, shaders/metrosign-port.gdshaderinc).
// Tunables: quality.h (quickmarks, metroSigns).
#pragma once
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct QuickMarksBuilder {
  /** once, before any tile (GroundBuilder::init): region from the index (paris = region === 'paris') and the quality switches */
  void init(const geo::CityData& cd, geo::City& city);
  /** one tile's marks and metro panels, appended to out.parts */
  void tile(const std::string& key, TileGround& out);
  const geo::CityData* cd = nullptr;
  geo::City* city = nullptr;
  bool paris = false, doQuick = true, doMetro = true;
};
}  // namespace gp
