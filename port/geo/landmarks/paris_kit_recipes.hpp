// landmarks/paris/kit/recipes.ts — what each kind of exception is, by APUR's period: KitArgs, byDate/grand, KINDS, eglise(), narrowed(),
// parisCivic() (the registered builder of 2526 manifest entries, public/landmarks/paris/civic.json), and kitArgsFromJson() — the loader's
// way to turn an entry's `kit` object into KitArgs (what the Godot port and the golden test both call). Line-by-line; `// recipes.ts:N`.
#pragma once
#include "church.hpp"
#include "paris_kit_civic.hpp"
#include "paris_kit_hotel.hpp"
#include "../json.hpp"

namespace geo {

// Partial<ChurchSpec> (recipes.ts:17 `spec`): a slot present overrides the dated spec's; the nullable slots take a null too
struct ChurchPatch {
  std::optional<Nave> nave;
  std::optional<std::optional<Aisles>> aisles;
  std::optional<std::optional<Transept>> transept;
  std::optional<std::optional<Chancel>> chancel;
  std::optional<std::optional<ChurchTowerSpec>> tower;
  std::optional<Front> front;
  std::optional<Walls> walls;
  std::optional<std::optional<CrossingDome>> crossingDome;
};

// recipes.ts:17
struct KitArgs {
  std::string kind;
  double p = 0;
  std::string word;          // '' = none
  std::optional<double> seed;
  bool noTower = false;
  std::optional<double> width;
  std::optional<ChurchPatch> spec;
  std::optional<civic_ts::StylePatch> style;
  bool present = true;       // false: `a` was undefined (parisCivic(out, fit))
};

namespace recipes_ts {

struct Look3 { std::string wall, windows, roof; };

// recipes.ts:20 — the building's materials and windows by its date: what the kinds share
inline Look3 byDate(double p) {
  if (p <= 2) return {"stone", "dressed", "slate"};
  if (p == 3 || p == 4) return {"brickStone", "segmental", "slate"};
  if (p == 5) return {"brick", "wide", "terrace"};
  if (p == 6 || p == 7 || p == 8) return {"concrete", "horizontal", "terrace"};
  if (p == 99) return {"render", "balanced", "terrace"};
  return {"render", "wide", "terrace"};
}

// recipes.ts:30
inline Look3 grand(double p) {
  return p <= 4 ? Look3{"stone", p <= 2 ? "dressed" : "segmental", p <= 2 ? "slate" : "mansard"} : byDate(p);
}

inline CivicSpec mk(const Look3& l, const char* centre, int flag, double storey) {
  CivicSpec s; s.wall = l.wall; s.windows = l.windows; s.roof = l.roof; s.centre = centre; s.flag = flag; s.storey = storey;
  return s;
}

// recipes.ts:33 — KINDS[kind](p); an unknown kind is `equipement`
inline CivicSpec kinds(const std::string& kind, double p) {
  if (kind == "ecole") return mk(byDate(p), "door", 1, 4);
  if (kind == "lycee") return mk(byDate(p), p <= 5 ? "frontispiece" : "door", 1, 4.4);
  if (kind == "fac") return mk(p == 3 ? grand(p) : byDate(p), p <= 5 ? "pediment" : "door", 0, 4.6);
  if (kind == "hopital") return mk(byDate(p), p <= 5 ? "pavilions" : "door", 0, 3.9);
  if (kind == "hospice") return mk(grand(p), "pediment", 0, 4.2);
  if (kind == "mairie") { CivicSpec s = mk(grand(p), p <= 5 ? "pavilions" : "door", 2, 5); s.wall = p <= 5 ? "stone" : byDate(p).wall; return s; }
  if (kind == "ministere") return mk(grand(p), p <= 4 ? "pediment" : "door", 2, 4.8);
  if (kind == "hotel") { CivicSpec s = mk(grand(p), "frontispiece", 0, 4.8); s.wall = "stone"; s.windows = "dressed"; s.roof = "mansard"; return s; }
  if (kind == "bibliotheque") { CivicSpec s = mk(grand(p), p <= 4 ? "frontispiece" : "door", 0, 5.2); s.windows = p <= 4 ? "arched" : byDate(p).windows; return s; }
  if (kind == "caserne") return mk(byDate(p), "frontispiece", 1, 4);
  if (kind == "poste") return mk(byDate(p), "door", 0, 4.6);
  if (kind == "police") return mk(byDate(p), "door", 1, 3.8);
  if (kind == "tribunal") return mk(grand(p), "portico", 1, 5.5);
  if (kind == "salle") { CivicSpec s = mk(grand(p), "frontispiece", 0, 5); s.windows = p <= 4 ? "arched" : "horizontal"; return s; }
  return mk(byDate(p), "door", 0, 4);  // equipement, and the fallback
}

// recipes.ts:57 — A place of worship, by its date and its faith.
inline ChurchSpec eglise(double p, double seed, bool big, const std::string& faith) {
  const Material stone = "limestone";
  ChurchSpec s;
  if (faith == "temple" || faith == "synagogue" || faith == "mosque" || faith == "chapelle") {
    s.nave = {big ? 6.0 : 4.0, 1, faith == "chapelle" ? "gable" : "hip", "low"};
    s.front = {faith == "chapelle" ? "gable" : "pediment", "single", faith == "synagogue" ? "medallion" : "oculus", 2};
    s.walls = {p >= 6 ? "precast" : stone, faith == "chapelle" ? "lancet" : "round", "none", std::nullopt, false};
    return s;
  }
  const double sm = std::fmod(seed, 1) == 0 ? seed : seed;  // (seed is an integer in every manifest entry)
  auto mod = [&](double m) { return std::fmod(sm, m); };
  if (p <= 2) {
    s.nave = {big ? 7.0 : 5.0, big ? 2.0 : 1.0, "gable", "moderate"};
    if (big) s.aisles = Aisles{"lean-to"};
    if (big) s.transept = Transept{"flush"};
    s.chancel = Chancel{"apse"};
    if (mod(3) == 0) s.tower = ChurchTowerSpec{"crossing", 1, "octagon", "dome"};
    s.front = {"pediment", big ? "triple" : "single", "oculus", 4};
    s.walls = {stone, "round", "none", std::nullopt, false};
    return s;
  }
  if (p <= 4) {
    const bool gothic = mod(2) == 0;
    s.nave = {big ? 8.0 : 6.0, big ? 2.0 : 1.0, "gable", gothic ? "steep" : "moderate"};
    if (big) s.aisles = Aisles{"lean-to"};
    if (big) s.transept = Transept{"projecting"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{big && mod(5) == 0 ? "twin" : "front-centre", 3, "square", gothic ? "spire" : "belfry"};
    s.front = {"gable", big ? "triple" : "single", gothic ? "rose" : "wheel", 3};
    s.walls = {stone, gothic ? "tracery" : "round", gothic ? "stepped" : "plain", std::nullopt, false};
    return s;
  }
  if (p == 5) {
    s.nave = {6, 1, "gable", "moderate"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "pyramid"};
    s.front = {"gable", "recessed", "lancets", 2};
    s.walls = {mod(2) != 0 ? "brick" : "dark-brick", "round", "plain", std::nullopt, false};
    return s;
  }
  s.nave = {5, 1, "flat", "low"};
  s.tower = ChurchTowerSpec{"front-corner", 3, "square", "flat"};
  s.front = {"plain", "recessed", "none", 1};
  s.walls = {"precast", "square", "none", std::nullopt, false};
  return s;
}

// recipes.ts:102 — the outline's box, its short side cut to `w` about its middle
inline Fit narrowed(const Fit& fit, double w) {
  const Ring r = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : r) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
  const double ex = x1 - x0, ez = z1 - z0;
  if (ex <= ez) { x0 = cx - jsMin(w, ex) / 2; x1 = cx + jsMin(w, ex) / 2; } else { z0 = cz - jsMin(w, ez) / 2; z1 = cz + jsMin(w, ez) / 2; }
  Fit f = fit;
  f.ring = Ring{{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  return f;
}

}  // namespace recipes_ts

// recipes.ts:113 — the registered builder: `{"procedural": "parisCivic", "kit": {"kind": "ecole", "p": 3}}`
inline void parisCivic(MeshBuilder& out, const Fit& fit, const KitArgs* a = nullptr) {
  using namespace recipes_ts;
  if (a && a->kind == "eglise") {
    ChurchSpec spec = eglise(a->p, a->seed ? *a->seed : 0, fit.hx * fit.hz * 4 > 1400, a->word);
    if (a->noTower) spec.tower = std::nullopt;
    if (a->spec) {  // { ...spec, ...a.spec }
      const ChurchPatch& c = *a->spec;
      if (c.nave) spec.nave = *c.nave;
      if (c.aisles) spec.aisles = *c.aisles;
      if (c.transept) spec.transept = *c.transept;
      if (c.chancel) spec.chancel = *c.chancel;
      if (c.tower) spec.tower = *c.tower;
      if (c.front) spec.front = *c.front;
      if (c.walls) spec.walls = *c.walls;
      if (c.crossingDome) spec.crossingDome = *c.crossingDome;
    }
    church(out, a->width ? narrowed(fit, *a->width) : fit, spec);
    return;
  }
  if (a && a->kind == "hotel") { HotelArgs h; h.p = a->p; h.seed = a->seed; hotel(out, fit, h); return; }
  CivicSpec s = kinds(a ? a->kind : "equipement", a ? a->p : 3);
  if (a) s.word = a->word;
  if (a) s.seed = a->seed;
  if (a) s.style = a->style;
  civic(out, fit, s);
}

// ---- manifest `kit` object -> KitArgs (the TS reads the JSON as is; the port parses the fields KitArgs names) ----
namespace recipes_ts {
inline double num(const Json& j, const char* k, double d) { return j.has(k) && j[k].type == Json::Num ? j[k].n : d; }
inline std::string str(const Json& j, const char* k) { return j.has(k) && j[k].type == Json::Str ? j[k].s : std::string(); }
inline Rgb rgb(const Json& j) { return {j[(size_t)0].n, j[(size_t)1].n, j[(size_t)2].n}; }
inline bool isNull(const Json& j, const char* k) { return j.has(k) && j[k].type == Json::Null; }
inline Nave parseNave(const Json& j) { return {num(j, "bays", 0), num(j, "storeys", 1), str(j, "roof"), str(j, "pitch")}; }
inline Front parseFront(const Json& j) { return {str(j, "kind"), str(j, "portal"), str(j, "window"), num(j, "steps", 0)}; }
inline Walls parseWalls(const Json& j) {
  Walls w; w.material = str(j, "material"); w.openings = str(j, "openings"); w.buttresses = str(j, "buttresses");
  if (j.has("colour") && j["colour"].type == Json::Arr) w.colour = rgb(j["colour"]);
  w.masonrySpires = j.has("masonrySpires") && j["masonrySpires"].type == Json::Bool && j["masonrySpires"].b;
  return w;
}
inline ChurchPatch parseSpec(const Json& j) {
  ChurchPatch c;
  if (j.has("nave") && j["nave"].type == Json::Obj) c.nave = parseNave(j["nave"]);
  if (isNull(j, "aisles")) c.aisles = std::optional<Aisles>(); else if (j.has("aisles")) c.aisles = std::optional<Aisles>(Aisles{str(j["aisles"], "roof")});
  if (isNull(j, "transept")) c.transept = std::optional<Transept>(); else if (j.has("transept")) c.transept = std::optional<Transept>(Transept{str(j["transept"], "ends")});
  if (isNull(j, "chancel")) c.chancel = std::optional<Chancel>(); else if (j.has("chancel")) c.chancel = std::optional<Chancel>(Chancel{str(j["chancel"], "kind")});
  if (isNull(j, "tower")) c.tower = std::optional<ChurchTowerSpec>();
  else if (j.has("tower")) { const Json& t = j["tower"]; c.tower = std::optional<ChurchTowerSpec>(ChurchTowerSpec{str(t, "at"), num(t, "stages", 1), str(t, "plan"), str(t, "top")}); }
  if (j.has("front") && j["front"].type == Json::Obj) c.front = parseFront(j["front"]);
  if (j.has("walls") && j["walls"].type == Json::Obj) c.walls = parseWalls(j["walls"]);
  if (isNull(j, "crossingDome")) c.crossingDome = std::optional<CrossingDome>();
  else if (j.has("crossingDome")) {
    const Json& d = j["crossingDome"]; CrossingDome cd; cd.drum = num(d, "drum", 0); cd.r = num(d, "r", 1);
    if (d.has("colour") && d["colour"].type == Json::Arr) cd.colour = rgb(d["colour"]);
    c.crossingDome = std::optional<CrossingDome>(cd);
  }
  return c;
}
inline civic_ts::StylePatch parseStyle(const Json& j) {
  civic_ts::StylePatch s;
  if (j.has("ground")) s.ground = str(j, "ground");
  if (j.has("cornice")) s.cornice = str(j, "cornice");
  if (j.has("edge")) s.edge = str(j, "edge");
  for (const char* k : {"quoins", "attic", "canopy", "clock"}) {
    if (!j.has(k) || j[k].type != Json::Bool) continue;
    const bool b = j[k].b; const std::string n = k;
    if (n == "quoins") s.quoins = b; else if (n == "attic") s.attic = b; else if (n == "canopy") s.canopy = b; else s.clock = b;
  }
  if (j.has("windows")) s.windows = j["windows"].type == Json::Str ? std::optional<Windows>(j["windows"].s) : std::optional<Windows>();
  if (j.has("sides")) s.sides = j["sides"].type == Json::Str ? std::optional<Windows>(j["sides"].s) : std::optional<Windows>();
  if (j.has("hue")) s.hue = (int)j["hue"].n;
  if (j.has("accent")) s.accent = (int)j["accent"].n;
  return s;
}
}  // namespace recipes_ts

// the entry's `kit` object -> KitArgs
inline KitArgs kitArgsFromJson(const Json& j) {
  using namespace recipes_ts;
  KitArgs a;
  a.kind = str(j, "kind");
  a.p = num(j, "p", 3);
  a.word = str(j, "word");
  if (j.has("seed") && j["seed"].type == Json::Num) a.seed = j["seed"].n;
  a.noTower = j.has("noTower") && j["noTower"].type == Json::Bool && j["noTower"].b;
  if (j.has("width") && j["width"].type == Json::Num) a.width = j["width"].n;
  if (j.has("spec") && j["spec"].type == Json::Obj) a.spec = parseSpec(j["spec"]);
  if (j.has("style") && j["style"].type == Json::Obj) a.style = parseStyle(j["style"]);
  return a;
}

}  // namespace geo
