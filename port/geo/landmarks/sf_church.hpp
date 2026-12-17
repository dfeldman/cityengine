// landmarks/sf/experiments/kit-demo.ts — the nine whole-church and church-tower demo rows that the TS builds from church() and
// churchTower() (church.ts). The shared builders are already ported in church.hpp (church, churchTower); this header holds the
// nine preset rows and their has()/build() dispatch. Line-by-line; `// kit-demo.ts:N` tags.
// The church rows ignore the fit they are handed: they build on the fixed CHURCH footprint, as the TS does.
#pragma once
#include <optional>
#include <string>
#include "church.hpp"

namespace geo {
namespace sf_church_ts {  // file-local TS names (kit-demo.ts), apart from church.hpp
constexpr Rgb STONE{0.86, 0.84, 0.78};  // kit-demo.ts:54
constexpr Rgb TRIM{0.94, 0.93, 0.88};   // kit-demo.ts:55
constexpr Rgb SLATE{0.34, 0.36, 0.4};   // kit-demo.ts:57

// kit-demo.ts:1160 const CHURCH: Fit = { hx: 10, hz: 17, height: 16 }
inline Fit churchFit() { Fit f; f.hx = 10; f.hz = 17; f.height = 16; return f; }

// kit-demo.ts:684 kit_church_churchTower and its two variants: churchTower(out, {0,0}, 0, r, stages, stageH, top, plan, look)
inline void churchTowerRow(MeshBuilder& out, double r, double stages, double stageH, const std::string& top, const church_ts::TowerLook& look) {
  church_ts::churchTower(out, P2{0, 0}, 0, r, stages, stageH, top, "square", look);
}

// Builds one church row by its key; false when the key is not one of the nine rows.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& /*fit*/) {
  const Fit CHURCH = churchFit();
  if (key == "kit_church_churchTower") {  // kit-demo.ts:684
    churchTowerRow(out, 2.6, 5, 4.2, "steeple", church_ts::TowerLook{STONE, "ashlar", SLATE, "tile", TRIM});
  } else if (key == "kit_church_churchTower_parapet") {  // kit-demo.ts:690
    churchTowerRow(out, 2.6, 5, 4.2, "parapet", church_ts::TowerLook{Rgb{0.52, 0.28, 0.23}, "brick", SLATE, "tile", Rgb{0.72, 0.68, 0.6}});
  } else if (key == "kit_church_churchTower_lantern") {  // kit-demo.ts:696
    churchTowerRow(out, 2.4, 4, 4.2, "lantern", church_ts::TowerLook{Rgb{0.92, 0.9, 0.86}, "stucco", Rgb{0.5, 0.3, 0.22}, "tile", Rgb{0.97, 0.96, 0.93}});
  } else if (key == "kit_church_gothic") {  // kit-demo.ts:726 CHURCH 1 — twin front towers with spires, aisles, flying buttresses
    ChurchSpec s;
    s.nave = Nave{5, 2, "gable", "steep"};
    s.aisles = Aisles{"lean-to"};
    s.transept = Transept{"projecting"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"twin", 5, "square", "spire"};
    s.front = Front{"gable", "triple", "rose", 4};
    s.walls = Walls{"limestone", "lancet", "flying", std::nullopt, false};
    church(out, CHURCH, s);
  } else if (key == "kit_church_brick") {  // kit-demo.ts:739 CHURCH 2 — the single square brick tower on the front, flat-topped
    ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-centre", 5, "square", "parapet"};
    s.front = Front{"gable", "single", "none", 5};
    s.walls = Walls{"brick", "lancet", "stepped", std::nullopt, false};
    church(out, CHURCH, s);
  } else if (key == "kit_church_baroque") {  // kit-demo.ts:752 CHURCH 3 — Spanish-colonial: curved gable, medallion, twin lantern towers
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "low"};
    s.aisles = Aisles{"flat"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"twin", 4, "square", "lantern"};
    s.front = Front{"baroque", "single", "medallion", 6};
    s.walls = Walls{"stucco", "round", "none", std::nullopt, false};
    church(out, CHURCH, s);
  } else if (key == "kit_church_mission") {  // kit-demo.ts:765 CHURCH 4 — mission: flat stuccoed parapet, no tower
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"mission", "single", "oculus", 3};
    s.walls = Walls{"stucco", "round", "plain", std::nullopt, false};
    church(out, CHURCH, s);
  } else if (key == "kit_church_basilica") {  // kit-demo.ts:778 CHURCH 5 — basilica: pediment, round windows, crossing dome
    ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "low"};
    s.aisles = Aisles{"lean-to"};
    s.transept = Transept{"flush"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"crossing", 3, "octagon", "dome"};
    s.front = Front{"pediment", "porch", "oculus", 5};
    s.walls = Walls{"sandstone", "round", "none", std::nullopt, false};
    church(out, CHURCH, s);
  } else if (key == "kit_church_hall") {  // kit-demo.ts:836 — the hall church: pyramid-topped front-corner tower
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "pyramid"};
    s.front = Front{"gable", "recessed", "lancets", 2};
    s.walls = Walls{"dark-brick", "lancet", "plain", std::nullopt, false};
    church(out, CHURCH, s);
  } else {
    return false;
  }
  return true;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {"kit_church_churchTower", "kit_church_churchTower_parapet", "kit_church_churchTower_lantern",
                                     "kit_church_gothic", "kit_church_brick", "kit_church_baroque", "kit_church_mission",
                                     "kit_church_basilica", "kit_church_hall"};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace sf_church_ts
}  // namespace geo
