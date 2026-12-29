// hand_looks.hpp — src/city/hand-looks.ts: hand-picked looks for generic buildings (handLook), area palettes (areaPalettes, setHandOrigin).
// `// hand-looks.ts:<line>` marks where each piece starts in the TS. The TS holds the entries and imports the labels at module
// load; here they are lists of the city (places/hand_looks.hpp) and loadHandLooks(profile) builds BY_ID the same way, in the same order (hand entries win).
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
#include "places/hand_looks.hpp"
#include "profile/profile.hpp"
#include "projection.hpp"

namespace geo {

/** the open city's looks: loadHandLooks copies them, so that they outlive the profile */
inline places::HandLooks HAND_LOOKS;
inline const Json& handPalette(const std::string& name) {
  for (auto& kv : HAND_LOOKS.palettes) if (kv.first == name) return kv.second;
  throw std::runtime_error("no hand palette " + name);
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
  // old_town (inside Paris proper, by APUR's footprints): Haussmann is the common case; unsure, or not asked whether it fits the old street: Haussmann in the bake's colours.
  if (truthy(l.find("old_town")) && (!sure || !l.has("fits_in"))) { AppearanceLook k; k.style = "haussmann"; k.dress = Json::object(); return k; }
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

// hand-looks.ts:134 the module-load loops: the labels, then the hand entries over them. (places/hand_looks.hpp)
inline void loadHandLooks(const Profile& city) {
  HAND_BY_ID.clear(); HAND_LOOKS = city.places<places::HandLooks>();
  const Json& labelled = city.places<places::BuildingLabels>().labels;
  // (Object.entries of integer-like keys runs in ascending order; the map is keyed, so the order does not show)
  for (auto& kv : labelled.o) {
    const double id = std::strtod(kv.first.c_str(), nullptr);
    if (auto k = fromLabel(kv.second, id)) HAND_BY_ID[(long long)id] = *k;
  }
  for (const auto& e : HAND_LOOKS.entries) for (double id : e.ids) {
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

// hand-looks.ts:212
inline std::optional<Projection> handProj;
// hand-looks.ts:214 the city's origin, so a building's local x,z can be tested against the lat/lon rings
inline void setHandOrigin(const LatLon& origin) { handProj = Projection(origin); }

// hand-looks.ts:216
inline bool handInside(double lat, double lon, const std::vector<LatLon>& r) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const double ya = r[i].lat, xa = r[i].lon, yb = r[j].lat, xb = r[j].lon;
    if ((ya > lat) != (yb > lat) && lon < ((xb - xa) * (lat - ya)) / (yb - ya) + xa) c = !c;
  }
  return c;
}

// hand-looks.ts:232 the palettes an area gives this style at local x,z, or nullptr (undefined)
inline const std::vector<Palette>* areaPalettes(double x, double z, const StyleId& style) {
  if (!handProj) return nullptr;
  const LatLon ll = handProj->toLatLon({x, z});
  for (const auto& a : HAND_LOOKS.areas) {
    const std::vector<Palette>* ps = nullptr;
    for (auto& kv : a.styles) if (kv.first == style) ps = &kv.second;
    if (ps && handInside(ll.lat, ll.lon, a.ring)) return ps;
  }
  return nullptr;
}

}  // namespace geo
