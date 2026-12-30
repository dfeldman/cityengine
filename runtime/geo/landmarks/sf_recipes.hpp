// landmarks/sf/recipes.ts — a tower spec per building TYPE plus a few overrides from a photograph. WHOLE FILE, line by line;
// `// recipes.ts:N`. The rows that use it (key -> recipe + overrides) are generated: sf_recipe_rows.hpp (runtime/tools/gen-recipe-rows.ts).
#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include "tower.hpp"

namespace geo {
namespace sf_recipes {

// recipes.ts:19
struct RecipeOverrides {
  std::optional<double> height;
  std::optional<Rgb> wall;
  std::optional<Rgb> glass;
  std::optional<std::string> material;
  std::optional<double> pitch;
  std::optional<double> floor;
  std::optional<double> solid;
  std::optional<Crown> crown;
  std::optional<double> base;
  std::optional<Rgb> baseWall;
  std::optional<double> penthouse;
};

using Recipe = TowerSpec (*)(const RecipeOverrides& o);  // recipes.ts:44

constexpr Rgb CREAM{0.87, 0.84, 0.76};          // recipes.ts:46
constexpr Rgb BUFF{0.85, 0.79, 0.67};           // recipes.ts:47
constexpr Rgb PALE_CONCRETE{0.82, 0.81, 0.78};  // recipes.ts:48
constexpr Rgb DARK_GLASS{0.24, 0.28, 0.33};     // recipes.ts:49
constexpr Rgb BLUE_GLASS{0.36, 0.47, 0.57};     // recipes.ts:50
constexpr Rgb BRONZE{0.19, 0.16, 0.14};         // recipes.ts:51
constexpr Rgb GRANITE_RED{0.4, 0.24, 0.21};     // recipes.ts:52

namespace recipes_ts {  // object-literal helpers: a Face, a Tier, a Crown, as the TS literals spell them
inline TowerFace face(FaceKind kind, const Rgb& wall, std::optional<Rgb> glass, std::optional<double> pitch, std::optional<double> floor,
                      std::optional<double> solid = std::nullopt, std::optional<double> depth = std::nullopt, const std::string& material = "",
                      bool arched = false) {
  TowerFace f; f.kind = kind; f.wall = wall; f.glass = glass; f.pitch = pitch; f.floor = floor; f.solid = solid; f.depth = depth;
  f.material = material; f.arched = arched;
  return f;
}
inline Tier tier(double to, const TowerFace& f, std::optional<double> inset = std::nullopt, std::optional<TierCornice> cornice = std::nullopt) {
  Tier t; t.to = to; t.face = f; t.inset = inset; t.cornice = cornice;
  return t;
}
inline TierCornice cornice(double depth, double height) { TierCornice c; c.depth = depth; c.height = height; return c; }
inline BaseSpec base(double height, const TowerFace& f) { BaseSpec b; b.height = height; b.face = f; return b; }
inline Crown crown(const std::string& kind, double height = 0) { Crown c; c.kind = kind; c.height = height; return c; }
inline std::string mat(const RecipeOverrides& o, const char* dflt) { return o.material ? *o.material : std::string(dflt); }
}  // namespace recipes_ts

// recipes.ts:59 'edwardian-terracotta'
inline TowerSpec edwardianTerracotta(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(45);
  s.base = recipes_ts::base(o.base.value_or(8), face(FaceKind::curtain, o.baseWall.value_or(BRONZE), Rgb{0.2, 0.24, 0.27}, 3, 4));
  s.tiers = {
    tier(0.9, face(FaceKind::punched, o.wall.value_or(CREAM), o.glass.value_or(Rgb{0.26, 0.28, 0.3}), o.pitch.value_or(2.4), o.floor.value_or(3.8), o.solid.value_or(0.45), std::nullopt, mat(o, "terracotta"))),
    tier(1, face(FaceKind::punched, o.wall.value_or(CREAM), o.glass.value_or(Rgb{0.26, 0.28, 0.3}), o.pitch.value_or(2.4), 4, 0.5, std::nullopt, mat(o, "terracotta"), true), std::nullopt, recipes_ts::cornice(1.1, 1.2)),
  };
  s.roof = Rgb{0.5, 0.48, 0.45};
  { Crown c = recipes_ts::crown("parapet", 1); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse;
  return s;
}

// recipes.ts:74 'deco-setback'
inline TowerSpec decoSetback(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(90);
  s.base = recipes_ts::base(o.base.value_or(9), face(FaceKind::punched, o.baseWall.value_or(GRANITE_RED), std::nullopt, 3, 4.5, 0.5, std::nullopt, "granite"));
  s.tiers = {
    tier(0.72, face(FaceKind::fins, o.wall.value_or(BUFF), o.glass.value_or(Rgb{0.28, 0.29, 0.31}), o.pitch.value_or(2.2), o.floor.value_or(3.6), o.solid.value_or(0.5), 0.25, mat(o, "terracotta"))),
    tier(0.88, face(FaceKind::fins, o.wall.value_or(BUFF), o.glass.value_or(Rgb{0.28, 0.29, 0.31}), o.pitch.value_or(2.2), std::nullopt, 0.55, 0.25, mat(o, "terracotta")), 3),
    tier(1, face(FaceKind::fins, o.wall.value_or(BUFF), o.glass.value_or(Rgb{0.28, 0.29, 0.31}), o.pitch.value_or(2.2), std::nullopt, 0.6, 0.25, mat(o, "terracotta")), 3, recipes_ts::cornice(0.8, 0.9)),
  };
  s.roof = Rgb{0.48, 0.46, 0.43};
  { Crown c = recipes_ts::crown("stepped", 7); c.steps = 2; c.inset = 2.5; s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse;
  return s;
}

// recipes.ts:90 'chicago-block'
inline TowerSpec chicagoBlock(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(30);
  s.base = recipes_ts::base(o.base.value_or(7), face(FaceKind::curtain, o.baseWall.value_or(BRONZE), Rgb{0.22, 0.26, 0.29}, 3.4, 4.5));
  s.tiers = {
    tier(1, face(FaceKind::punched, o.wall.value_or(Rgb{0.72, 0.66, 0.58}), o.glass.value_or(Rgb{0.25, 0.28, 0.3}), o.pitch.value_or(3.4), o.floor.value_or(3.9), o.solid.value_or(0.35), std::nullopt, mat(o, "brick")), std::nullopt, recipes_ts::cornice(1, 1)),
  };
  s.roof = Rgb{0.45, 0.44, 0.42};
  { Crown c = recipes_ts::crown("parapet", 0.9); s.crown = o.crown ? *o.crown : c; }
  return s;
}

// recipes.ts:104 'midcentury-slab'
inline TowerSpec midcenturySlab(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(120);
  s.base = recipes_ts::base(o.base.value_or(7), face(FaceKind::curtain, o.baseWall.value_or(Rgb{0.3, 0.3, 0.32}), Rgb{0.26, 0.3, 0.34}, 4, 5));
  s.tiers = {
    tier(1, face(FaceKind::bands, o.wall.value_or(PALE_CONCRETE), o.glass.value_or(DARK_GLASS), o.pitch.value_or(3), o.floor.value_or(3.5), o.solid.value_or(0.42), std::nullopt, mat(o, "concrete"))),
  };
  s.roof = Rgb{0.42, 0.42, 0.44};
  { Crown c = recipes_ts::crown("parapet", 1.2); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse.value_or(1);
  return s;
}

// recipes.ts:119 'concrete-piers'
inline TowerSpec concretePiers(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(130);
  s.base = recipes_ts::base(o.base.value_or(9), face(FaceKind::blank, o.baseWall.value_or(Rgb{0.72, 0.71, 0.68}), std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt, "concrete"));
  s.tiers = {
    tier(1, face(FaceKind::fins, o.wall.value_or(Rgb{0.85, 0.84, 0.81}), o.glass.value_or(Rgb{0.28, 0.31, 0.35}), o.pitch.value_or(3.1), o.floor.value_or(3.4), o.solid.value_or(0.45), 0.35, mat(o, "concrete"))),
  };
  s.roof = Rgb{0.5, 0.5, 0.5};
  { Crown c = recipes_ts::crown("flat"); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse.value_or(1);
  return s;
}

// recipes.ts:134 'granite-eighties'
inline TowerSpec graniteEighties(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(140);
  s.base = recipes_ts::base(o.base.value_or(10), face(FaceKind::punched, o.baseWall.value_or(Rgb{0.5, 0.45, 0.43}), std::nullopt, 4, 5, 0.45, std::nullopt, "granite"));
  s.tiers = {
    tier(0.9, face(FaceKind::punched, o.wall.value_or(Rgb{0.62, 0.56, 0.53}), o.glass.value_or(Rgb{0.3, 0.34, 0.4}), o.pitch.value_or(3), o.floor.value_or(3.5), o.solid.value_or(0.4), std::nullopt, mat(o, "granite"))),
    tier(1, face(FaceKind::punched, o.wall.value_or(Rgb{0.62, 0.56, 0.53}), o.glass.value_or(Rgb{0.3, 0.34, 0.4}), o.pitch.value_or(3), std::nullopt, 0.45, std::nullopt, mat(o, "granite")), 2.5, recipes_ts::cornice(0.7, 0.8)),
  };
  s.roof = Rgb{0.45, 0.43, 0.42};
  { Crown c = recipes_ts::crown("parapet", 1.4); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse;
  return s;
}

// recipes.ts:149 'glass-tower'
inline TowerSpec glassTower(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(150);
  s.base = recipes_ts::base(o.base.value_or(8), face(FaceKind::curtain, o.baseWall.value_or(Rgb{0.4, 0.42, 0.44}), Rgb{0.34, 0.44, 0.5}, 3, 5.5));
  s.tiers = {
    tier(1, face(FaceKind::curtain, o.wall.value_or(Rgb{0.62, 0.66, 0.7}), o.glass.value_or(BLUE_GLASS), o.pitch.value_or(1.6), o.floor.value_or(3.3), o.solid.value_or(0.12), std::nullopt, mat(o, "metal"))),
  };
  s.roof = Rgb{0.4, 0.42, 0.44};
  { Crown c = recipes_ts::crown("parapet", 1.2); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse;
  return s;
}

// recipes.ts:163 'modern-slender'
inline TowerSpec modernSlender(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(190);
  s.base = recipes_ts::base(o.base.value_or(12), face(FaceKind::curtain, o.baseWall.value_or(Rgb{0.5, 0.52, 0.55}), Rgb{0.4, 0.5, 0.56}, 3, 6));
  s.tiers = {
    tier(0.86, face(FaceKind::curtain, o.wall.value_or(Rgb{0.66, 0.7, 0.74}), o.glass.value_or(Rgb{0.42, 0.53, 0.62}), o.pitch.value_or(1.5), o.floor.value_or(3.3), o.solid.value_or(0.1), std::nullopt, mat(o, "metal"))),
    tier(1, face(FaceKind::curtain, o.wall.value_or(Rgb{0.66, 0.7, 0.74}), o.glass.value_or(Rgb{0.42, 0.53, 0.62}), o.pitch.value_or(1.5), std::nullopt, 0.1, std::nullopt, mat(o, "metal")), 2.5),
  };
  s.roof = Rgb{0.42, 0.44, 0.46};
  { Crown c = recipes_ts::crown("mast", 10); c.width = 0.6; s.crown = o.crown ? *o.crown : c; }
  return s;
}

// recipes.ts:177 'brick-loft'
inline TowerSpec brickLoft(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(22);
  s.base = recipes_ts::base(o.base.value_or(5), face(FaceKind::punched, o.baseWall.value_or(Rgb{0.44, 0.31, 0.26}), Rgb{0.2, 0.22, 0.24}, 4, 5, 0.4, std::nullopt, "brick"));
  s.tiers = {
    tier(1, face(FaceKind::punched, o.wall.value_or(Rgb{0.52, 0.32, 0.26}), o.glass.value_or(Rgb{0.24, 0.26, 0.28}), o.pitch.value_or(3.6), o.floor.value_or(3.9), o.solid.value_or(0.38), std::nullopt, mat(o, "brick"), true), std::nullopt, recipes_ts::cornice(0.6, 0.7)),
  };
  s.roof = Rgb{0.4, 0.38, 0.36};
  { Crown c = recipes_ts::crown("parapet", 0.8); s.crown = o.crown ? *o.crown : c; }
  return s;
}

// recipes.ts:190 'hotel-punched'
inline TowerSpec hotelPunched(const RecipeOverrides& o) {
  using recipes_ts::face; using recipes_ts::tier; using recipes_ts::mat;
  TowerSpec s;
  s.height = o.height.value_or(60);
  s.base = recipes_ts::base(o.base.value_or(6), face(FaceKind::curtain, o.baseWall.value_or(Rgb{0.35, 0.34, 0.33}), Rgb{0.26, 0.3, 0.34}, 3.2, 4.5));
  s.tiers = {
    tier(1, face(FaceKind::punched, o.wall.value_or(Rgb{0.8, 0.78, 0.74}), o.glass.value_or(Rgb{0.26, 0.29, 0.33}), o.pitch.value_or(2.6), o.floor.value_or(3), o.solid.value_or(0.42), std::nullopt, mat(o, "stucco"))),
  };
  s.roof = Rgb{0.44, 0.44, 0.44};
  { Crown c = recipes_ts::crown("parapet", 1); s.crown = o.crown ? *o.crown : c; }
  s.penthouse = o.penthouse.value_or(1);
  return s;
}

// recipes.ts:54
inline const std::map<std::string, Recipe>& RECIPES() {
  static const std::map<std::string, Recipe> R = {
    {"edwardian-terracotta", edwardianTerracotta}, {"deco-setback", decoSetback}, {"chicago-block", chicagoBlock},
    {"midcentury-slab", midcenturySlab}, {"concrete-piers", concretePiers}, {"granite-eighties", graniteEighties},
    {"glass-tower", glassTower}, {"modern-slender", modernSlender}, {"brick-loft", brickLoft}, {"hotel-punched", hotelPunched},
  };
  return R;
}

// recipes.ts:202 A builder from a recipe and what the photograph says is different about this one.
inline std::function<void(MeshBuilder&, const Fit&)> fromRecipe(const std::string& name, const RecipeOverrides& o = {}) {
  const auto it = RECIPES().find(name);
  if (it == RECIPES().end()) throw std::runtime_error("fromRecipe: unknown recipe " + name);
  const TowerSpec spec = it->second(o);
  // recipes.ts:212 no height given: the building's own height, the base storey never more than half of it
  if (!o.height) {
    return [spec](MeshBuilder& out, const Fit& fit) {
      if (!(fit.height > 0)) { tower(out, fit, spec); return; }
      std::optional<BaseSpec> base = spec.base;
      if (base) base->height = std::min(spec.base->height, fit.height * 0.5);
      TowerSpec s = spec; s.height = fit.height; s.base = base;
      tower(out, fit, s);
    };
  }
  return [spec](MeshBuilder& out, const Fit& fit) { tower(out, fit, spec); };  // recipes.ts:218
}

}  // namespace sf_recipes
}  // namespace geo
