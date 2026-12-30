// landmarks/sf/flower-gardens.ts and landmarks/paris/batch6/flower-gardens.ts — the gardenBuilder() rows: each a garden
// outline in lat/lon with its layoutGarden options (SF: the Rose Garden and the Tulip Garden; Paris: five rose gardens and
// two iris beds). The shared builder is rose::gardenBuilder (flower_gardens.hpp). Line-by-line; `// flower-gardens.ts:N` tags.
// The row table was transcribed from the TS literals (rings and options) by a generator script, not typed by hand.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "../flower_gardens.hpp"
#include "fit.hpp"

namespace geo {
namespace sf_flower_gardens_ts {  // file-local TS names (flower-gardens.ts)

// :135 rose::GardenLayout literal: absent options are NAN (the FLOWER defaults), as in flower_gardens.hpp
inline rose::GardenLayout layout(rose::Flower f, double bed, double walk, double margin, double cross, double crossW, rose::GroundKind g,
                           bool across, double turn, double seed) {
  rose::GardenLayout o;
  o.flower = f;
  o.bed = bed;
  o.walk = walk;
  o.margin = margin;
  o.cross = cross;
  o.crossW = crossW;
  o.ground = g;
  o.across = across;
  o.turn = turn;
  o.seed = seed;
  return o;
}

// The rows: key, lat, lon of the gardenBuilder call, its outline ring as [lat, lon] pairs, and its options.
struct FgRow {
  std::string key;
  double lat;
  double lon;
  std::vector<std::array<double, 2>> ring;
  rose::GardenLayout o;
};

inline const std::vector<FgRow>& rows() {
  static const std::vector<FgRow> R = {
    {"ggpRoseGarden", 37.772, -122.47145, {{37.7726132, -122.4715294}, {37.7722146, -122.4713336}, {37.7717249, -122.4710037}, {37.7715913, -122.4708911}, {37.771498, -122.4710842}, {37.7717376, -122.4712559}, {37.7717185, -122.4713122}, {37.7717143, -122.4713658}, {37.7717185, -122.4714168}, {37.7717334, -122.471457}, {37.7717524, -122.4714946}, {37.7717864, -122.4715402}, {37.7718288, -122.4715589}, {37.7718712, -122.471567}, {37.7719093, -122.471567}, {37.7719602, -122.4715428}, {37.7719984, -122.4714999}, {37.7720281, -122.4714409}, {37.77245, -122.4716877}, {37.7725115, -122.4716957}, {37.7725517, -122.4716743}, {37.772592, -122.4716314}, {37.7726132, -122.4715294}},
     layout(rose::Flower::Rose, 4, 2.2, 1.6, 24, 2.2, rose::GroundKind::Lawn, false, 0, 31)},
    {"ggpTulipGarden", 37.77025, -122.50925, {{37.7704252, -122.5092869}, {37.7704573, -122.5092845}, {37.7704637, -122.5092595}, {37.7704663, -122.5092313}, {37.7704621, -122.509207}, {37.7704528, -122.5091801}, {37.7704388, -122.5091518}, {37.7704132, -122.5091068}, {37.7703862, -122.5090451}, {37.7703733, -122.5090229}, {37.7703606, -122.5090098}, {37.770348, -122.5090027}, {37.7703325, -122.5090035}, {37.7701932, -122.5090578}, {37.7700808, -122.5091328}, {37.7700679, -122.5091462}, {37.7700463, -122.5091957}, {37.7700494, -122.5092172}, {37.7700667, -122.5092686}, {37.7700888, -122.5093193}, {37.7700879, -122.5093562}, {37.770105, -122.509421}, {37.7701877, -122.5093808}, {37.7702386, -122.5093647}, {37.770281, -122.509362}, {37.7703213, -122.5093995}, {37.770334, -122.5093513}, {37.7703573, -122.5093164}, {37.770387, -122.5092949}, {37.7704252, -122.5092869}},
     layout(rose::Flower::Tulip, 3, 1.6, 1.2, 40, 1.6, rose::GroundKind::Lawn, false, 0, 32)},
    {"roseraieBercy", 48.835697, 2.38134, {{48.835698, 2.381147}, {48.835537, 2.38138}, {48.835695, 2.381633}, {48.835856, 2.381393}, {48.835698, 2.381147}},
     layout(rose::Flower::Rose, 3.2, 1.6, 1.2, 4.8, 1.6, rose::GroundKind::Gravel, false, 0, 11)},
    {"roseraieBrassens", 48.831152, 2.301771, {{48.831066, 2.301629}, {48.830987, 2.301684}, {48.830985, 2.301768}, {48.831285, 2.30195}, {48.831297, 2.301902}, {48.831277, 2.301887}, {48.831226, 2.301832}, {48.831196, 2.301792}, {48.831189, 2.301807}, {48.831158, 2.301764}, {48.831138, 2.301729}, {48.8311, 2.301654}, {48.831066, 2.301629}},
     layout(rose::Flower::Rose, 1.6, 1.2, 0.8, 5, 1.2, rose::GroundKind::Gravel, false, 0, 12)},
    {"roseraieMontsouris", 48.821971, 2.335991, {{48.821901, 2.335865}, {48.821832, 2.336014}, {48.821872, 2.336051}, {48.821913, 2.336087}, {48.821952, 2.336102}, {48.822009, 2.336096}, {48.822046, 2.336075}, {48.822078, 2.336038}, {48.822099, 2.33599}, {48.822066, 2.335957}, {48.822015, 2.335906}, {48.821972, 2.335922}, {48.821938, 2.335907}, {48.821901, 2.335865}},
     layout(rose::Flower::Rose, 2.4, 1.4, 1, 4, 1.4, rose::GroundKind::Gravel, false, 0, 13)},
    {"roseraiePuteaux", 48.883007, 2.251014, {{48.883044, 2.250681}, {48.882814, 2.251132}, {48.882833, 2.251159}, {48.882816, 2.251192}, {48.883034, 2.251471}, {48.883304, 2.250966}, {48.883171, 2.250829}, {48.883044, 2.250681}},
     layout(rose::Flower::Rose, 2.6, 1.6, 2, 4.2, 1.6, rose::GroundKind::Gravel, false, 0, 14)},
    {"roseraieSuresnes", 48.88236, 2.230527, {{48.882384, 2.230336}, {48.882227, 2.230496}, {48.882331, 2.23072}, {48.882347, 2.230717}, {48.882487, 2.23056}, {48.882384, 2.230336}},
     layout(rose::Flower::Rose, 3.6, 1.8, 1.5, 5.4, 1.8, rose::GroundKind::Gravel, false, 0, 15)},
    {"irisVincennesNorth", 48.837219, 2.442987, {{48.837304, 2.442881}, {48.837305, 2.442925}, {48.837294, 2.442962}, {48.837266, 2.442976}, {48.837229, 2.442995}, {48.837227, 2.443014}, {48.837208, 2.443023}, {48.837175, 2.443021}, {48.837146, 2.443002}, {48.83713, 2.442976}, {48.83712, 2.442938}, {48.837125, 2.442983}, {48.837137, 2.443012}, {48.837163, 2.443047}, {48.837205, 2.443048}, {48.837353, 2.443016}, {48.837336, 2.442953}},
     layout(rose::Flower::Iris, 1.2, 0.9, 0.3, 8, 0.9, rose::GroundKind::Lawn, false, 0, 21)},
    {"irisVincennesSouth", 48.837487, 2.442877, {{48.837572, 2.442793}, {48.837562, 2.442807}, {48.837546, 2.442832}, {48.837518, 2.442859}, {48.837479, 2.442889}, {48.837451, 2.442896}, {48.837419, 2.442896}, {48.837391, 2.442877}, {48.837355, 2.442825}, {48.837327, 2.442826}, {48.837367, 2.442917}, {48.837398, 2.443011}, {48.837475, 2.442981}, {48.837528, 2.442957}, {48.837567, 2.44292}, {48.837593, 2.442871}, {48.837615, 2.442806}, {48.837604, 2.44282}},
     layout(rose::Flower::Iris, 1.2, 0.9, 0.3, 8, 0.9, rose::GroundKind::Lawn, false, 0, 22)},
  };
  return R;
}

inline bool has(const std::string& key) {
  for (const FgRow& r : rows()) if (r.key == key) return true;
  return false;
}

// Builds one garden by its row key; false when the key is not a flower-garden row.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& /*fit*/) {
  for (const FgRow& r : rows()) {
    if (r.key != key) continue;
    rose::gardenBuilder(r.lat, r.lon, r.ring, r.o)(out);  // flower-gardens.ts:189 gardenBuilder(lat, lon, ringLL, o)
    return true;
  }
  return false;
}

}  // namespace sf_flower_gardens_ts
}  // namespace geo
