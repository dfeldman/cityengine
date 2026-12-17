// landmarks/sf/churches-5.ts — rows said with the tower kit alone (one tower() call each). Line-by-line; `// churches-5.ts:N` tags.
#pragma once
#include <optional>
#include <string>
#include "church.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_churches_5_ts {

// Builds one row by its key; false when the key is not one of the rows here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "thirdBaptistChurch")
  // churches-5.ts:43 thirdBaptistChurch
  {
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "pyramid"};
    s.front = Front{"gable", "single", "oculus", 2};
    s.walls = Walls{"limestone", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "unity")
  // churches-5.ts:65 unity
  {
    ChurchSpec s;
    s.nave = Nave{3, 1, "gable", "steep"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-centre", 3, "square", "spire"};
    s.front = Front{"gable", "single", "oculus", 2};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "christEpiscopalChurch")
  // churches-5.ts:86 christEpiscopalChurch
  {
    ChurchSpec s;
    s.nave = Nave{2, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"gable", "single", "oculus", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "jonesMemorialUnitedMethodistChurch")
  // churches-5.ts:107 jonesMemorialUnitedMethodistChurch
  {
    ChurchSpec s;
    s.nave = Nave{3, 1, "flat", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "none", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "fullGospelSanFranciscoChurch")
  // churches-5.ts:128 fullGospelSanFranciscoChurch
  {
    ChurchSpec s;
    s.nave = Nave{3, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "flat"};
    s.front = Front{"plain", "single", "oculus", 1};
    s.walls = Walls{"brick", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "missionaryTemple")
  // churches-5.ts:147 missionaryTemple
  {
    ChurchSpec s;
    s.nave = Nave{2, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "oculus", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "sinaiMemorialChapel")
  // churches-5.ts:168 sinaiMemorialChapel
  {
    Fit f = fit; f.height = jsMax(fit.height, 10);  // :169
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.9, 0.88, 0.84}; tf0.glass = Rgb{0.26, 0.28, 0.3}; tf0.pitch = 5.4; tf0.floor = 5; tf0.solid = 0.55; tf0.head = "segmental"; tf0.material = "stucco"; t0.face = tf0;
    TierCornice tc0; tc0.depth = 0.6; tc0.height = 0.6; t0.cornice = tc0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.8; cr.colour = Rgb{0.88, 0.86, 0.82}; cr.material = "stucco";
    TowerSpec spec; spec.height = jsMax(fit.height, 10); spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :170
    return true;
  }
  if (key == "loveChapelChurchOfGodInChrist")
  // churches-5.ts:184 loveChapelChurchOfGodInChrist
  {
    ChurchSpec s;
    s.nave = Nave{1, 1, "flat", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "none", 1};
    s.walls = Walls{"brick", "blank", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "alTawheedMosque")
  // churches-5.ts:205 alTawheedMosque
  {
    Fit f = fit; f.height = jsMax(fit.height, 12);  // :206
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.32, 0.24, 0.2}; bf.glass = Rgb{0.2, 0.22, 0.24}; bf.pitch = 3.2; bf.floor = 3.6;
    BaseSpec base; base.height = 3.6; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.56, 0.32, 0.24}; tf0.glass = Rgb{0.24, 0.28, 0.32}; tf0.pitch = 3.2; tf0.floor = 3.2; tf0.solid = 0.45; tf0.material = "brick"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.8; cr.colour = Rgb{0.5, 0.3, 0.22}; cr.material = "brick";
    TowerSpec spec; spec.height = jsMax(fit.height, 12); spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :207
    return true;
  }
  if (key == "koreanMethodistChurch")
  // churches-5.ts:223 koreanMethodistChurch
  {
    Fit f = fit; f.height = jsMax(fit.height, 11);  // :224
    ChurchSpec s;
    s.nave = Nave{3, 1, "flat", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "none", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, f, s);
    return true;
  }
  if (key == "calvaryPresbyterianChurch")
  // churches-5.ts:245 calvaryPresbyterianChurch
  {
    Fit f = fit; f.height = jsMax(fit.height, 18);  // :246
    ChurchSpec s;
    s.nave = Nave{4, 1, "hip", "moderate"};
    s.aisles = Aisles{"lean-to"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"pediment", "porch", "none", 5};
    s.walls = Walls{"limestone", "round", "plain", std::nullopt, false};
    church(out, f, s);
    return true;
  }
  if (key == "seventhDayAdventistJapaneseChurch")
  // churches-5.ts:266 seventhDayAdventistJapaneseChurch
  {
    Fit f = fit; f.height = jsMax(fit.height, 10);  // :267
    ChurchSpec s;
    s.nave = Nave{2, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "oculus", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, f, s);
    return true;
  }
  if (key == "hamiltonMemorialChurchOfGodInChrist")
  // churches-5.ts:285 hamiltonMemorialChurchOfGodInChrist
  {
    Fit f = fit; f.height = jsMax(fit.height, 9);  // :286
    ChurchSpec s;
    s.nave = Nave{1, 1, "flat", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "none", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, f, s);
    return true;
  }
  if (key == "sotoZenMissionSokoji")
  // churches-5.ts:305 sotoZenMissionSokoji
  {
    Fit f = fit; f.height = jsMax(fit.height, 8);  // :306
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::fins; tf0.wall = Rgb{0.3, 0.22, 0.16}; tf0.glass = Rgb{0.82, 0.8, 0.74}; tf0.pitch = 2.2; tf0.solid = 0.35; tf0.depth = 0.25; tf0.floor = 4; tf0.material = "clapboard"; t0.face = tf0;
    Crown cr; cr.kind = "hip"; cr.height = 4; cr.inset = -1.2; cr.colour = Rgb{0.22, 0.22, 0.24}; cr.material = "tile";
    TowerSpec spec; spec.height = jsMax(fit.height, 8); spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :307
    return true;
  }
  return false;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {"thirdBaptistChurch", "unity", "christEpiscopalChurch", "jonesMemorialUnitedMethodistChurch", "fullGospelSanFranciscoChurch", "missionaryTemple", "sinaiMemorialChapel", "loveChapelChurchOfGodInChrist", "alTawheedMosque", "koreanMethodistChurch", "calvaryPresbyterianChurch", "seventhDayAdventistJapaneseChurch", "hamiltonMemorialChurchOfGodInChrist", "sotoZenMissionSokoji"};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace sf_churches_5_ts
}  // namespace geo
