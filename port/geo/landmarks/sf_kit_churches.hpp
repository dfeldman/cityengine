// landmarks/sf/kit-churches.ts — the SF churches said in the church kit's slots (church.ts). The shared church() is ported in church.hpp; this
// header holds the rows' specs and their has()/build() dispatch. Line-by-line; `// kit-churches.ts:N` tags. presidioChapel is left to
// batch-1006.ts: sf/index.ts spreads KIT_CHURCHES before batch-1006's own presidioChapel, which wins.
#pragma once
#include <optional>
#include <string>
#include "church.hpp"

namespace geo {
namespace sf_kit_churches_ts {

// Builds one kit-churches row by its key; false when the key is not one of them.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "shrineOfSaintFrancis") {
  // kit-churches.ts:12 shrineOfSaintFrancis
  { ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "steep"};  // :14
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"twin", 3, "square", "parapet"};
    s.front = Front{"gable", "triple", "lancets", 3};
    s.walls = Walls{"stucco", "lancet", "plain", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "guadalupeChurch") {
  // kit-churches.ts:26 guadalupeChurch
  { ChurchSpec s;
    s.nave = Nave{4, 2, "gable", "low"};  // :28
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"twin", 3, "square", "dome"};
    s.front = Front{"baroque", "triple", "medallion", 6};
    s.walls = Walls{"stucco", "round", "none", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintDominics") {
  // kit-churches.ts:40 saintDominics
  { ChurchSpec s;
    s.nave = Nave{7, 2, "gable", "steep"};  // :42
    s.aisles = Aisles{"lean-to"};
    s.transept = Transept{"projecting"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "parapet"};
    s.front = Front{"gable", "triple", "rose", 3};
    s.walls = Walls{"granite", "tracery", "flying", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintBrigid") {
  // kit-churches.ts:53 saintBrigid
  { ChurchSpec s;
    s.nave = Nave{5, 2, "gable", "low"};  // :55
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "pyramid"};
    s.front = Front{"gable", "triple", "wheel", 4};
    s.walls = Walls{"granite", "round", "none", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "stVincentDePaulSanFrancisco") {
  // kit-churches.ts:67 stVincentDePaulSanFrancisco
  { ChurchSpec s;
    s.nave = Nave{5, 2, "gable", "moderate"};  // :69
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "belfry"};
    s.front = Front{"gable", "triple", "lancets", 5};
    s.walls = Walls{"brick", "round", "none", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintMarksLutheran") {
  // kit-churches.ts:81 saintMarksLutheran
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "steep"};  // :83
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "parapet"};
    s.front = Front{"gable", "triple", "rose", 8};
    s.walls = Walls{"brick", "round", "none", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "firstChurchOfChristScientist") {
  // kit-churches.ts:96 firstChurchOfChristScientist
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "low"};  // :98
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "belfry"};
    s.front = Front{"gable", "triple", "rose", 3};
    s.walls = Walls{"brick", "round", "none", Rgb{0.6, 0.48, 0.38}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintAgnes") {
  // kit-churches.ts:111 saintAgnes
  { ChurchSpec s;
    s.nave = Nave{5, 2, "gable", "low"};  // :113
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 5, "square", "dome"};
    s.front = Front{"pediment", "triple", "medallion", 4};
    s.walls = Walls{"limestone", "round", "none", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintFrancisLutheran") {
  // kit-churches.ts:126 saintFrancisLutheran
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "steep"};  // :128
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-centre", 3, "square", "spire"};
    s.front = Front{"gable", "single", "lancets", 3};
    s.walls = Walls{"brick", "lancet", "plain", std::nullopt, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "swedenborgianChurch") {
  // kit-churches.ts:158 swedenborgianChurch
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "moderate"};  // :160
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "pyramid"};
    s.front = Front{"gable", "porch", "none", 1};
    s.walls = Walls{"brick", "round", "none", Rgb{0.55, 0.3, 0.24}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "centralAdventist") {
  // kit-churches.ts:173 centralAdventist
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "steep"};  // :175
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "parapet"};
    s.front = Front{"gable", "porch", "lancets", 2};
    s.walls = Walls{"stucco", "round", "none", Rgb{0.84, 0.7, 0.66}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "fifthChurchOfChristScientist") {
  // kit-churches.ts:189 fifthChurchOfChristScientist
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "low"};  // :191
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = std::nullopt;
    s.front = Front{"pediment", "porch", "medallion", 3};
    s.walls = Walls{"limestone", "square", "none", Rgb{0.86, 0.83, 0.74}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "oldSacredHeart") {
  // kit-churches.ts:204 oldSacredHeart
  { ChurchSpec s;
    s.nave = Nave{6, 2, "gable", "moderate"};  // :206
    s.aisles = Aisles{"lean-to"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 5, "square", "belfry"};
    s.front = Front{"gable", "triple", "rose", 3};
    s.walls = Walls{"sandstone", "round", "plain", Rgb{0.8, 0.7, 0.54}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintJames") {
  // kit-churches.ts:220 saintJames
  { ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "low"};  // :222
    s.aisles = Aisles{"flat"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = std::nullopt;
    s.front = Front{"plain", "triple", "lancets", 5};
    s.walls = Walls{"stucco", "round", "none", Rgb{0.93, 0.91, 0.86}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "southVanNessBrickChurch") {
  // kit-churches.ts:230 southVanNessBrickChurch
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "moderate"};  // :232
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "pyramid"};
    s.front = Front{"gable", "single", "wheel", 3};
    s.walls = Walls{"brick", "round", "plain", Rgb{0.6, 0.26, 0.2}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "saintMonicas") {
  // kit-churches.ts:240 saintMonicas
  { ChurchSpec s;
    s.nave = Nave{6, 1, "gable", "low"};  // :242
    s.aisles = Aisles{"lean-to"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 4, "square", "dome"};
    s.front = Front{"baroque", "triple", "rose", 6};
    s.walls = Walls{"stucco", "round", "none", Rgb{0.92, 0.84, 0.78}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "stJohnsPresbyterian") {
  // kit-churches.ts:252 stJohnsPresbyterian
  { ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "steep"};  // :254
    s.aisles = std::nullopt;
    s.transept = Transept{"flush"};
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "spire"};
    s.front = Front{"gable", "single", "lancets", 4};
    s.walls = Walls{"brick", "tracery", "plain", Rgb{0.5, 0.33, 0.26}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "parkPresidioMethodist") {
  // kit-churches.ts:262 parkPresidioMethodist
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "steep"};  // :264
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "parapet"};
    s.front = Front{"gable", "single", "lancets", 2};
    s.walls = Walls{"stucco", "lancet", "plain", Rgb{0.93, 0.92, 0.89}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "shaarZahav") {
  // kit-churches.ts:272 shaarZahav
  { ChurchSpec s;
    s.nave = Nave{4, 2, "flat", "low"};  // :274
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = std::nullopt;
    s.front = Front{"plain", "single", "none", 3};
    s.walls = Walls{"stucco", "round", "none", Rgb{0.64, 0.74, 0.62}, false};
    church(out, fit, s); }
    return true;
  }
  if (key == "nineteenthAvenueBaptist") {
  // kit-churches.ts:281 nineteenthAvenueBaptist
  { ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "steep"};  // :283
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = std::nullopt;
    s.front = Front{"gable", "single", "none", 2};
    s.walls = Walls{"stucco", "square", "none", Rgb{0.93, 0.9, 0.78}, false};
    church(out, fit, s); }
    return true;
  }
  return false;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {"shrineOfSaintFrancis", "guadalupeChurch", "saintDominics", "saintBrigid", "stVincentDePaulSanFrancisco", "saintMarksLutheran", "firstChurchOfChristScientist", "saintAgnes", "saintFrancisLutheran", "swedenborgianChurch", "centralAdventist", "fifthChurchOfChristScientist", "oldSacredHeart", "saintJames", "southVanNessBrickChurch", "saintMonicas", "stJohnsPresbyterian", "parkPresidioMethodist", "shaarZahav", "nineteenthAvenueBaptist"};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace sf_kit_churches_ts
}  // namespace geo
