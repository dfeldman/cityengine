// hand_looks.hpp — src/city/hand-looks.ts: hand-picked looks for generic buildings (handLook), area palettes (areaPalettes, setHandOrigin).
// `// hand-looks.ts:<line>` marks where each piece starts in the TS. The TS imports paris-looks.json (Haiku's Panoramax labels) at module
// load; here loadHandLooks(path) reads it (src/city/paris-looks.json) and builds BY_ID the same way, in the same order (hand entries win).
// NOT ported: restyleInfo (the inspector), namedAreaPalettes (the showcase preview; needs Unicode NFD).
// Sub-ulp caveat: DEFENSE_RING uses std::sin/std::cos where V8 uses fdlibm; it only decides which side of a ring edge a point is on.
#pragma once
#include "tune.hpp"
#include <array>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "appearance.hpp"
#include "facade.hpp"
#include "projection.hpp"

namespace geo {

// hand-looks.ts:13 Partial<Palette> / Partial<Dress> as JSON objects, in the TS's key order
inline Json palJson(std::initializer_list<std::pair<const char*, const char*>> kv) {
  Json o = Json::object();
  for (auto& p : kv) o.set(p.first, Json(p.second));
  return o;
}
inline Json dressOf(std::initializer_list<std::pair<const char*, Json>> kv) {
  Json o = Json::object();
  for (auto& p : kv) o.set(p.first, p.second);
  return o;
}

// hand-looks.ts:13 HAND_PALETTES
inline const std::vector<std::pair<std::string, Json>>& HAND_PALETTES() {
  static const std::vector<std::pair<std::string, Json>> v = {
    {"steel", palJson({{"wall", "#eef1f4"}, {"trim", "#f8f9fa"}, {"roof", "#8a9096"}, {"ground", "#b4b8bc"}})},
    {"tan", palJson({{"wall", "#b9a88e"}, {"trim", "#6e6150"}, {"roof", "#8c7e6c"}, {"ground", "#8c7e6c"}, {"accent", "#2e7f76"}})},
    {"white", palJson({{"wall", "#fbfbf8"}, {"trim", "#ffffff"}, {"roof", "#9a9c9e"}, {"ground", "#e0dfda"}})},
    {"blueGlass", palJson({{"wall", "#557080"}, {"trim", "#c9d3d9"}, {"roof", "#7e868c"}, {"accent", "#3d5c70"}, {"ground", "#474d52"}})},
    {"tealGlass", palJson({{"wall", "#5a7176"}, {"trim", "#cfd6d6"}, {"roof", "#7e868c"}, {"accent", "#3f6a6e"}, {"ground", "#6b6a64"}})},
    {"gallieniGlass", palJson({{"wall", "#b7c3c9"}, {"trim", "#dfe5e8"}, {"roof", "#7e868c"}, {"accent", "#4f8aa0"}, {"ground", "#3c4a52"}})},
    {"bronze", palJson({{"wall", "#5a4d3f"}, {"trim", "#8a7a66"}, {"roof", "#5e5850"}, {"accent", "#3f6f8c"}, {"ground", "#3b3b3b"}})},
    {"paleRender", palJson({{"wall", "#ebe5d8"}, {"trim", "#f7f4ee"}, {"roof", "#8e8c88"}, {"ground", "#9a8c78"}})},
    {"paleGrey", palJson({{"wall", "#d9dadb"}, {"trim", "#eef0f1"}, {"roof", "#8a8e92"}, {"ground", "#8e9296"}})},
    {"cream", palJson({{"wall", "#e8d5c0"}, {"trim", "#f5ece0"}, {"roof", "#8e8a84"}, {"ground", "#5a4a42"}})},
    {"whiteNavy", palJson({{"wall", "#f4f2ee"}, {"trim", "#ffffff"}, {"roof", "#9a9c9e"}, {"ground", "#1d2b4a"}})},
    {"terracotta", palJson({{"wall", "#b8603f"}, {"trim", "#e8d9cc"}, {"roof", "#6e6660"}, {"ground", "#3a3530"}})},
  };
  return v;
}
inline const Json& handPalette(const std::string& name) {
  for (auto& kv : HAND_PALETTES()) if (kv.first == name) return kv.second;
  throw std::runtime_error("no hand palette " + name);
}

// hand-looks.ts:40 Entry
struct HandEntry { std::string name; std::string palette; std::optional<std::string> style; std::optional<Json> dress; std::vector<double> ids; };

// hand-looks.ts:42 ENTRIES
inline const std::vector<HandEntry>& ENTRIES() {
  static const std::vector<HandEntry> v = {
    {"Pont de Sèvres: City 1–3, Citylights and the résidences (owner pin 48.82849,2.23131: light stainless steel)", "steel", "parismodern", std::nullopt, {83203863, 83203849, 83203847, 83203856, 261416399, 261416400, 261416401, 261416402, 261416403, 261416404, 261416405, 261416407, 83203855, 83203841, 56211861, 56211858, 1264636114, 1264636115, 1264636116, 1264636117, 1264636118, 1264636119, 1264636120, 1264636121, 1264636122, 1264636123, 1264636124, 1264636125, 1264636126, 1264636127, 1264636128, 1264636129, 1264636130, 1264636131, 1264636132, 1264636133, 1264636134, 56211839, 56211841, 56211845, 56211848, 56211850, 56211851, 128395057, 1247542773, 261416406}},
    {"Les Pyrénées and Les Alpes, the curved bars of the Pont de Sèvres (owner 48.830475,2.236288; photos: beige concrete, ribbon balconies, teal arcade)", "tan", "parismodern", dressOf({{"balconies", true}, {"belts", true}}), {56211840, 56211852}},
    {"The ten-odd white slabs north of the Pont de Sèvres (owner pin 48.83159,2.23114: white, huge balconies every level)", "white", std::nullopt, dressOf({{"balconies", true}, {"belts", true}}), {74145607, 74145736, 74145695, 74145513, 74145562, 74145753, 74145876, 74145344, 73206122, 73206594, 73206463, 73206466}},
    {"Les Mercuriales, Levant and Ponant (Bagnolet)", "blueGlass", "skyscraper", dressOf({{"belts", true}, {"glassTint", "#3d5c70"}}), {483056039, 26129669}},
    {"Orange Eastview (Bagnolet)", "tealGlass", "skyscraper", dressOf({{"belts", true}, {"glassTint", "#3f6a6e"}}), {81617496}},
    {"Ivry 1953 Chevallier block: rails every floor", "terracotta", "parismodern", dressOf({{"balconies", true}, {"belts", true}, {"glassTint", "#3d4a55"}}), {79153407}},
    {"Bagnolet: Centre d'Affaires Gallieni 2, curved blue-green curtain glass (conf 3)", "gallieniGlass", "skyscraper", dressOf({{"glassTint", "#4f8aa0"}}), {81617176}},
    {"Bagnolet: Av. du Général de Gaulle 56 m, dark bronze louvres, rails", "bronze", "parismodern", dressOf({{"balconies", true}, {"belts", true}, {"fins", true}, {"glassTint", "#3f6f8c"}}), {1126763807}},
    {"Paris 20e / Bagnolet: white curved blocks, continuous balcony bands (Davout 14_1, 15_1; Gal. de Gaulle 17_2)", "white", "parismodern", dressOf({{"balconies", true}, {"belts", true}}), {70145675, 70150342, 70147230, 1126763795, 1126763818, 81615203}},
    {"Paris 20e: pale render blocks with rails (Davout 2017, Pyrénées 1961, Gambetta 2000, Pyrénées 2018)", "paleRender", "parismodern", dressOf({{"balconies", true}}), {685508507, 70004006, 741109491, 70148729, 479733392}},
    {"Bagnolet: 53 m tower, Av. de la République, pale grey panels (cropped-pano retry, conf 3)", "paleGrey", "towerblock", dressOf({{"belts", true}}), {81613737, 70153549}},
    {"Paris 20e: Rue des Pyrénées curved banded block, cream, rails", "cream", "parismodern", dressOf({{"balconies", true}, {"belts", true}}), {70147113, 70151994}},
    {"Paris 20e: périphérique silver curved cladding, ribbon windows", "steel", "bauhaus", dressOf({{"belts", true}, {"glassTint", "#7f9aa6"}}), {685508512}},
    {"Paris 20e: Avenue Circulaire white block on a navy garage base, rails", "whiteNavy", "parismodern", dressOf({{"balconies", true}}), {70149750}},
  };
  return v;
}

// hand-looks.ts:107 Haiku's labels of tall/modern Paris generics from Panoramax; the labels with fewer 'confidence' than this are not drawn
TUNE(double, MIN_CONFIDENCE, 2);

namespace hand_detail {
// /^#[0-9a-f]{6}$/i
inline bool hexOk(const std::string& s) {
  if (s.size() != 7 || s[0] != '#') return false;
  for (size_t i = 1; i < 7; i++) if (!std::isxdigit((unsigned char)s[i])) return false;
  return true;
}
// `l.k ?? d` for a string member (null and missing both nullish)
inline std::optional<std::string> str(const Json& l, const char* k) { return optStr(l, k); }
inline bool truthy(const Json* j) {
  if (!j) return false;
  switch (j->type) { case Json::Null: return false; case Json::Bool: return j->b; case Json::Num: return j->n != 0 && !std::isnan(j->n); case Json::Str: return !j->s.empty(); default: return true; }
}
}  // namespace hand_detail

// hand-looks.ts:111 One Haiku label (a paris-looks.json value) as a look, or none.
inline std::optional<AppearanceLook> fromLabel(const Json& l, double id) {
  using namespace hand_detail;
  const Json* cf = l.find("confidence");
  const bool sure = ((cf && cf->type == Json::Num ? cf->n : 0) >= MIN_CONFIDENCE) && hexOk(str(l, "wall").value_or(""));
  // Paris proper (APUR footprint): Haussmann is the common case; unsure, or not asked whether it fits the old street: Haussmann in the bake's colours.
  if (truthy(l.find("paris")) && (!sure || !l.has("fits_in"))) { AppearanceLook k; k.style = "haussmann"; k.dress = Json::object(); return k; }
  if (!sure) return std::nullopt;
  const std::string wall = *str(l, "wall");
  Json palette = Json::object();
  palette.set("wall", Json(wall)); palette.set("trim", Json(str(l, "trim").value_or(wall))); palette.set("ground", Json(str(l, "ground").value_or(wall)));
  // a postwar front built to fit the old street (neo-Haussmann) is drawn as Haussmann, whatever its date says
  if (truthy(l.find("fits_in"))) { AppearanceLook k; k.style = "haussmann"; k.dress = Json::object(); k.palette = palette; return k; }
  // stone or French windows is an older front the list let through: keep the bake's style, recolour only
  const auto material = str(l, "material"), windows = str(l, "windows");
  const bool old = (material && *material == "stone") || (windows && *windows == "french");
  std::optional<std::string> style;
  if (!old) style = (windows && *windows == "curtain") ? "skyscraper" : (windows && *windows == "ribbon") ? "bauhaus" : "parismodern";
  Json dress = Json::object();
  const auto balc = str(l, "balconies");
  if (balc && !balc->empty() && *balc != "none") dress.set("balconies", Json(true));
  if (truthy(l.find("bands")) || (balc && *balc == "continuous")) dress.set("belts", Json(true));
  if (truthy(l.find("fins"))) dress.set("fins", Json(true));
  if (truthy(l.find("colour_panels"))) dress.set("blocks", Json(true));
  if (auto g = str(l, "glass")) if (hexOk(*g)) dress.set("glassTint", Json(*g));
  // (a ribbon or curtain front gets a Paris lobby, roofline and balconies: the SF dressers left them doorless)
  if (style && (*style == "bauhaus" || *style == "skyscraper")) {
    const Json pw = labelPostwar(id, *style == "skyscraper", balc);
    for (auto& kv : pw.o) dress.set(kv.first, kv.second);
  }
  AppearanceLook k;
  k.style = style;
  k.dress = old ? Json::object() : dress;
  k.palette = palette;
  return k;
}

// hand-looks.ts:101 BY_ID (filled by loadHandLooks)
inline std::unordered_map<long long, AppearanceLook> HAND_BY_ID;
inline bool handLooksLoaded = false;

// hand-looks.ts:134 the module-load loops: the labels, then the hand entries over them. `parisLooksJson`: the text of src/city/paris-looks.json
inline void loadHandLooks(const std::string& parisLooksJson) {
  HAND_BY_ID.clear();
  const Json labelled = Json::parse(parisLooksJson);
  // (Object.entries of integer-like keys runs in ascending order; the map is keyed, so the order does not show)
  for (auto& kv : labelled.o) {
    const double id = std::strtod(kv.first.c_str(), nullptr);
    if (auto k = fromLabel(kv.second, id)) HAND_BY_ID[(long long)id] = *k;
  }
  for (const HandEntry& e : ENTRIES()) for (double id : e.ids) {
    Json pw = Json::object();
    if (e.style && (*e.style == "bauhaus" || *e.style == "skyscraper")) {
      const Json* bal = e.dress ? e.dress->find("balconies") : nullptr;
      pw = labelPostwar(id, *e.style == "skyscraper", hand_detail::truthy(bal) ? std::nullopt : std::optional<std::string>("none"));
    }
    Json dress = pw;
    if (e.dress) for (auto& kv : e.dress->o) dress.set(kv.first, kv.second);
    AppearanceLook k;
    k.palette = handPalette(e.palette);
    k.style = e.style;
    k.dress = dress;
    HAND_BY_ID[(long long)id] = k;
  }
  handLooksLoaded = true;
}

namespace hand_detail {
// `{...a, ...b}` of two optional JSON objects (always an object)
inline Json spread(const std::optional<Json>& a, const std::optional<Json>& b) {
  Json o = Json::object();
  if (a) for (auto& kv : a->o) o.set(kv.first, kv.second);
  if (b) for (auto& kv : b->o) o.set(kv.first, kv.second);
  return o;
}
}  // namespace hand_detail

// hand-looks.ts:155 a building's hand look, merged under whatever look it already has (a label or a special wins field by field)
// (a field of `other` is "set" when it has a value: the TS spread would also let an explicit `undefined` clear the hand look's field)
inline std::optional<AppearanceLook> handLook(double id, const std::optional<AppearanceLook>& other) {
  if (!handLooksLoaded) throw std::runtime_error("loadHandLooks has not been called");
  auto it = HAND_BY_ID.find((long long)id);
  if (it == HAND_BY_ID.end()) return other;
  const AppearanceLook& h = it->second;
  if (!other) return h;
  AppearanceLook r = h;
  if (other->style) r.style = other->style;
  if (other->levels) r.levels = other->levels;
  if (other->roof) r.roof = other->roof;
  if (other->sign) r.sign = other->sign;
  if (other->dormers) r.dormers = other->dormers;
  r.palette = hand_detail::spread(h.palette, other->palette);
  r.dress = hand_detail::spread(h.dress, other->dress);
  return r;
}

// hand-looks.ts:165 La Défense (btype.ts `defense`: 1300 m of 2.24, 48.8917) as a lat/lon ring
inline std::vector<std::array<double, 2>> defenseRing() {
  std::vector<std::array<double, 2>> r;
  for (int i = 0; i < 24; i++) {
    const double a = ((double)i / 24) * JS_PI * 2, R = 1300;
    r.push_back({48.8917 + std::sin(a) * R / 111320, 2.24 + std::cos(a) * R / 73270});
  }
  return r;
}

// hand-looks.ts:175 AREAS
struct HandArea { std::string name; std::vector<std::array<double, 2>> ring; std::vector<std::pair<StyleId, std::vector<Palette>>> styles; };
inline const std::vector<HandArea>& AREAS() {
  static const std::vector<HandArea> v = {
  {"La Défense (generic towers)", defenseRing(), {
    {"skyscraper", {
      Palette{"#d4dce2", "#eef1f3", "#8d939a", "#6f8798", std::nullopt, 2.2, "#c8d3da"},
      Palette{"#c9d0d4", "#e6e9eb", "#8d939a", "#5f7482", std::nullopt, 2, "#d3d8dc"},
      Palette{"#d2dcd6", "#ebf0ed", "#8c9490", "#62786c", std::nullopt, 1.4, "#cdd8d1"},
      Palette{"#f1eee6", "#fbfaf6", "#908d86", "#74777a", std::nullopt, 1.4, "#dadfe2"},
      Palette{"#e3dccb", "#f3eee2", "#8e8a80", "#7a7467", std::nullopt, 0.8, "#d8dcdc"},
      Palette{"#5d6b76", "#98a5ae", "#3c444b", "#2b3138", std::nullopt, 0.9, "#6c8ba2"},
    }},
  }},
  {"Boulogne-Billancourt and Issy north bank", {{48.846, 2.224}, {48.846, 2.2555}, {48.838, 2.2565}, {48.834, 2.2625}, {48.83, 2.27}, {48.822, 2.272}, {48.822, 2.224}}, {
    {"skyscraper", {
      Palette{"#9db0ba", "#e6eaec", "#8a9096", "#4a5a64", std::nullopt, 1.4, std::nullopt},
      Palette{"#8fa6b3", "#e2e6e8", "#8a9096", "#3e4e58", std::nullopt, 1, std::nullopt},
      Palette{"#e9e5da", "#f6f4ee", "#8e8c88", "#5b5d60", std::nullopt, 1.4, std::nullopt},
      Palette{"#d8d2c4", "#efebe2", "#8e8c88", "#5b5d60", std::nullopt, 1, std::nullopt},
      Palette{"#eef0f1", "#ffffff", "#8e9296", "#3a4046", std::nullopt, 0.8, std::nullopt},
    }},
  }},
  };
  return v;
}

// hand-looks.ts:212
inline std::optional<Projection> handProj;
// hand-looks.ts:214 the city's origin, so a building's local x,z can be tested against the lat/lon rings
inline void setHandOrigin(const LatLon& origin) { handProj = Projection(origin); }

// hand-looks.ts:216
inline bool handInside(double lat, double lon, const std::vector<std::array<double, 2>>& r) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const double ya = r[i][0], xa = r[i][1], yb = r[j][0], xb = r[j][1];
    if ((ya > lat) != (yb > lat) && lon < ((xb - xa) * (lat - ya)) / (yb - ya) + xa) c = !c;
  }
  return c;
}

// hand-looks.ts:232 the palettes an area gives this style at local x,z, or nullptr (undefined)
inline const std::vector<Palette>* areaPalettes(double x, double z, const StyleId& style) {
  if (!handProj) return nullptr;
  const LatLon ll = handProj->toLatLon({x, z});
  for (const HandArea& a : AREAS()) {
    const std::vector<Palette>* ps = nullptr;
    for (auto& kv : a.styles) if (kv.first == style) ps = &kv.second;
    if (ps && handInside(ll.lat, ll.lon, a.ring)) return ps;
  }
  return nullptr;
}

}  // namespace geo
