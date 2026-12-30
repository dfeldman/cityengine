// avatarkit/spec.hpp — avatarkit/src/spec.ts (AvatarSpec, normalizeSpec, cloneSpec, shapeKey), presets.ts (makeRng, randomSpec, PRESETS) and the crowd's
// cityClothes + wardrobes (cityengine src/render/crowd-baked.ts 1062-1133). Same names as the TS; `// file.ts:line` tags on every block.
// beachSpec/BEACH_WARDROBE, encodeSpec/decodeSpec (share codes) are not used by the game and not ported.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "json.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "jsmath.hpp"

namespace geo {
namespace avatarkit {

// mhmodifiers.ts:19  MACROS (order matters: randomSpec/normalizeSpec/shapeKey walk it)
constexpr int N_MACROS = 11;
inline const char* const MACROS[N_MACROS] = {"Gender", "Age", "African", "Asian", "Caucasian", "Muscle", "Weight", "Height", "BodyProportions", "BreastSize", "BreastFirmness"};
enum MacroIx { Gender, Age, African, Asian, Caucasian, Muscle, Weight, Height, BodyProportions, BreastSize, BreastFirmness };
using Macros = std::array<double, N_MACROS>;
// mhmodifiers.ts:23  MACRO_DEFAULTS
inline Macros MACRO_DEFAULTS() { return Macros{0.5, 0.5, 1.0 / 3, 1.0 / 3, 1.0 / 3, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5}; }

constexpr int SPEC_VERSION = 2;  // spec.ts:9

struct Worn {  // spec.ts:11
  std::string id;
  std::optional<std::string> color;
};
struct SkinSpec {  // spec.ts:19
  std::string color;
  double redness = 0.5, blotchiness = 0.5, beard = 0, pores = 0.5;
  std::optional<double> photo;
  double shine = 0.5;
  std::optional<std::string> texture;  // null = nullopt
};
struct HairSpec { std::optional<std::string> id; std::string color; };
struct AvatarSpec {  // spec.ts:43
  Macros macros = MACRO_DEFAULTS();
  std::vector<std::pair<std::string, double>> modifiers;  // insertion-ordered Record<string, number>
  SkinSpec skin;
  std::string eyes;
  HairSpec hair;
  std::optional<std::string> eyebrows, eyelashes;
  std::vector<Worn> clothes;
};

// spec.ts:57-71
inline const std::vector<std::string>& SKIN_TONES() {
  static const std::vector<std::string> v = {"#ffe3d3", "#fdd3bb", "#f3c3a2", "#e9b08b", "#dc9c70", "#c98657", "#b06f43", "#935933", "#784528", "#5e341e", "#472616", "#331b10"};
  return v;
}
inline const std::vector<std::string>& HAIR_COLORS() {
  static const std::vector<std::string> v = {"#16110e", "#2e1f17", "#4b3122", "#704628", "#94421f", "#c05a24", "#d8a346", "#ecd394",
                                              "#f3ead2", "#8e8b88", "#e9e7e4", "#e2508a", "#3f7fe3", "#2fb27e", "#8b55db", "#e23e3e"};
  return v;
}
inline const std::vector<std::string>& OUTFIT_COLORS() {
  static const std::vector<std::string> v = {"#1f6bff", "#22c7ee", "#14b8a6", "#12a874", "#7ac81a", "#ffd42a", "#f59e0b", "#e8690c", "#e03131", "#e5157f",
                                              "#f472b6", "#7c3aed", "#0d1233", "#263066", "#1f2937", "#6b7280", "#d0d4e0", "#ffffff", "#111111", "#8b5a2b"};
  return v;
}
inline const std::vector<std::string>& EYE_MATERIALS() {  // spec.ts:73
  static const std::vector<std::string> v = {"brown", "brownlight", "blue", "lightblue", "deepblue", "bluegreen", "green", "grey", "ice"};
  return v;
}

// spec.ts:75  DEFAULT_SPEC
inline const AvatarSpec& DEFAULT_SPEC() {
  static const AvatarSpec d = [] {
    AvatarSpec s;
    s.skin = SkinSpec{"#e9b08b", 0.5, 0.5, 0, 0.5, std::nullopt, 0.5, std::nullopt};
    s.eyes = "brown";
    s.hair = HairSpec{std::string("short02"), "#4b3122"};
    s.eyebrows = std::string("eyebrow001");
    s.eyelashes = std::string("eyelashes01");
    s.clothes = {Worn{"elvs_crude_t-shirt_male", std::string("#1f6bff")}, Worn{"mindfront_male_swimming_trunks_01", std::string("#263066")}, Worn{"punkduck_running_shoes_01", std::nullopt}};
    return s;
  }();
  return d;
}

// spec.ts:86  clamp01 / unit / obj / id
inline double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
// JS Number(string) for the strings a spec can carry (decimal, whitespace-trimmed, '' = 0; anything else NaN)
inline double jsNumberOfString(const std::string& str) {
  size_t a = 0, b = str.size();
  while (a < b && (str[a] == ' ' || str[a] == '\t' || str[a] == '\n' || str[a] == '\r')) a++;
  while (b > a && (str[b - 1] == ' ' || str[b - 1] == '\t' || str[b - 1] == '\n' || str[b - 1] == '\r')) b--;
  if (a == b) return 0;
  std::string t = str.substr(a, b - a);
  for (char c : t) if (!((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) return NAN;
  char* end = nullptr;
  double v = std::strtod(t.c_str(), &end);
  return (end && *end == 0) ? v : NAN;
}
// spec.ts:87  unit(v, dflt): number (or numeric string) finite -> clamp01, else dflt
inline double unit(const Json* v, double dflt) {
  if (!v) return dflt;
  double n;
  if (v->type == Json::Str) n = jsNumberOfString(v->s);
  else if (v->type == Json::Num) n = v->n;
  else return dflt;
  return std::isfinite(n) ? clamp01(n) : dflt;
}
// spec.ts:92  id(v, dflt): /^[\w.-]{1,80}$/; null stays null (returned as nullopt with `isNull` set)
inline bool validId(const std::string& s) {
  if (s.empty() || s.size() > 80) return false;
  for (char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '.' || c == '-')) return false;
  return true;
}
inline std::optional<std::string> idOf(const Json* v, const std::optional<std::string>& dflt) {
  if (v && v->type == Json::Null) return std::nullopt;
  if (v && v->type == Json::Str && validId(v->s)) return v->s;
  return dflt;
}

// spec.ts:96  normalizeColor
inline std::string normalizeColor(const Json* v, const std::string& dflt) {
  if (!v || v->type != Json::Str) return dflt;
  std::string s = v->s;
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' || s[a] == '\r')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\n' || s[b - 1] == '\r')) b--;
  s = s.substr(a, b - a);
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  if (!s.empty() && s[0] == '#') s = s.substr(1);
  auto hex = [](const std::string& x) { for (char c : x) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false; return true; };
  if (s.size() == 3 && hex(s)) s = std::string() + s[0] + s[0] + s[1] + s[1] + s[2] + s[2];
  return (s.size() == 6 && hex(s)) ? "#" + s : dflt;
}

// spec.ts:105  normalizeSpec(input?: unknown): any JSON to a valid spec
inline AvatarSpec normalizeSpec(const Json* input = nullptr) {
  static const Json empty = Json::object();
  auto obj = [&](const Json* v) -> const Json& { return (v && v->type == Json::Obj) ? *v : empty; };
  const Json& src = obj(input);
  const AvatarSpec& D = DEFAULT_SPEC();
  const Json& m = obj(src.find("macros"));
  const Json& mods = obj(src.find("modifiers"));
  const Json& hair = obj(src.find("hair"));
  const Json& skin = obj(src.find("skin"));
  AvatarSpec out;
  out.macros = D.macros;
  for (int k = 0; k < N_MACROS; k++) {
    const Json* jv = m.find(MACROS[k]);
    if (!jv) continue;
    double v;
    if (jv->type == Json::Str) v = jsNumberOfString(jv->s);
    else if (jv->type == Json::Num) v = jv->n;
    else continue;
    if (std::isfinite(v)) out.macros[k] = clamp01(v);
  }
  out.macros[Age] = jsMax(0.5, out.macros[Age]);  // spec.ts:112 adults only
  // spec.ts:113 modifiers
  for (auto& kv : mods.o) {
    const Json& v = kv.second;
    if (v.type != Json::Num || !std::isfinite(v.n) || !(std::fabs(v.n) > 1e-4)) continue;
    const std::string& k = kv.first;
    // /^[\w-]+\/[\w|-]+$/
    size_t slash = k.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= k.size() || k.find('/', slash + 1) != std::string::npos) continue;
    bool ok = true;
    for (size_t i = 0; i < k.size() && ok; i++) {
      char c = k[i];
      bool w = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
      if (i < slash) ok = w;
      else if (i == slash) ok = true;
      else ok = w || c == '|';
    }
    if (!ok) continue;
    double val = jsMax(-1, jsMin(1, v.n));
    bool found = false;
    for (auto& e : out.modifiers) if (e.first == k) { e.second = val; found = true; }
    if (!found) out.modifiers.emplace_back(k, val);
  }
  // spec.ts:117 clothes
  std::vector<Worn> clothes;
  const Json* srcClothes = src.find("clothes");
  bool clothesIsArray = srcClothes && srcClothes->type == Json::Arr;
  if (clothesIsArray) {
    size_t n = std::min<size_t>(srcClothes->a.size(), 12);
    for (size_t i = 0; i < n; i++) {
      const Json& c = srcClothes->a[i];
      std::optional<std::string> cid;
      const Json* colorJ = nullptr;
      Json tmp;
      if (c.type == Json::Str) { tmp = Json::object(); tmp.set("id", c.s); cid = idOf(tmp.find("id"), std::nullopt); }
      else { const Json& w = obj(&c); cid = idOf(w.find("id"), std::nullopt); colorJ = w.find("color"); }
      if (!cid) continue;
      bool dup = false;
      for (auto& x : clothes) if (x.id == *cid) dup = true;
      if (dup) continue;
      if (!colorJ) clothes.push_back(Worn{*cid, std::nullopt});
      else clothes.push_back(Worn{*cid, normalizeColor(colorJ, "#ffffff")});
    }
  }
  out.skin.color = normalizeColor(skin.find("color"), D.skin.color);
  out.skin.redness = unit(skin.find("redness"), D.skin.redness);
  out.skin.blotchiness = unit(skin.find("blotchiness"), D.skin.blotchiness);
  out.skin.beard = unit(skin.find("beard"), D.skin.beard);
  out.skin.pores = unit(skin.find("pores"), D.skin.pores);
  out.skin.shine = unit(skin.find("shine"), D.skin.shine);
  out.skin.texture = idOf(skin.find("texture"), std::nullopt);
  if (skin.find("photo")) out.skin.photo = unit(skin.find("photo"), 1);  // spec.ts:135 absent unless set
  const Json* eyes = src.find("eyes");
  out.eyes = D.eyes;
  if (eyes && eyes->type == Json::Str) for (auto& e : EYE_MATERIALS()) if (e == eyes->s) out.eyes = e;
  out.hair.id = hair.find("id") ? idOf(hair.find("id"), D.hair.id) : D.hair.id;
  out.hair.color = normalizeColor(hair.find("color"), D.hair.color);
  out.eyebrows = src.find("eyebrows") ? idOf(src.find("eyebrows"), D.eyebrows) : D.eyebrows;
  out.eyelashes = src.find("eyelashes") ? idOf(src.find("eyelashes"), D.eyelashes) : D.eyelashes;
  out.clothes = clothesIsArray ? clothes : D.clothes;
  return out;
}

// JSON.stringify(spec) as a Json value (spec.ts key order: v, macros, modifiers, skin, eyes, hair, eyebrows, eyelashes, clothes)
inline Json specToJson(const AvatarSpec& s) {
  Json j = Json::object();
  j.set("v", SPEC_VERSION);
  Json m = Json::object();
  for (int k = 0; k < N_MACROS; k++) m.set(MACROS[k], s.macros[k]);
  j.set("macros", m);
  Json mods = Json::object();
  for (auto& e : s.modifiers) mods.set(e.first, e.second);
  j.set("modifiers", mods);
  Json sk = Json::object();
  sk.set("color", s.skin.color); sk.set("redness", s.skin.redness); sk.set("blotchiness", s.skin.blotchiness); sk.set("beard", s.skin.beard);
  sk.set("pores", s.skin.pores);
  if (s.skin.photo) sk.set("photo", *s.skin.photo);
  sk.set("shine", s.skin.shine);
  sk.set("texture", s.skin.texture ? Json(*s.skin.texture) : Json());
  j.set("skin", sk);
  j.set("eyes", s.eyes);
  Json h = Json::object();
  h.set("id", s.hair.id ? Json(*s.hair.id) : Json());
  h.set("color", s.hair.color);
  j.set("hair", h);
  j.set("eyebrows", s.eyebrows ? Json(*s.eyebrows) : Json());
  j.set("eyelashes", s.eyelashes ? Json(*s.eyelashes) : Json());
  Json cl = Json::array();
  for (auto& w : s.clothes) {
    Json c = Json::object();
    c.set("id", w.id);
    if (w.color) c.set("color", *w.color);
    cl.push(c);
  }
  j.set("clothes", cl);
  return j;
}

// spec.ts:158  cloneSpec(s) = normalizeSpec(JSON.parse(JSON.stringify(s)))
inline AvatarSpec cloneSpec(const AvatarSpec& s) { Json j = specToJson(s); return normalizeSpec(&j); }

// spec.ts:163  shapeKey: everything that changes the meshes (not colours)
inline std::string toFixed3(double x) {  // JS (x).toFixed(3) for the values in a spec (|x| < 1e21): exact decimal expansion rounded half up on the exact value
  char buf[64];
  // JS toFixed picks the n such that n/10^3 - x is as close to zero as possible, larger n on a tie: use exact long-double-free arithmetic via %.30f
  std::snprintf(buf, sizeof buf, "%.40f", x);
  std::string s = buf;
  size_t dot = s.find('.');
  std::string intp = s.substr(0, dot), frac = s.substr(dot + 1);
  std::string keep = frac.substr(0, 3), rest = frac.substr(3);
  bool up = !rest.empty() && rest[0] >= '5';  // exact decimal expansion of the double: >= 5 at the 4th digit means half-up (ties round up, as JS does)
  std::string digits = intp + keep;
  if (up) {
    int i = (int)digits.size() - 1;
    while (i >= 0) {
      if (digits[i] == '-') { i--; continue; }
      if (digits[i] == '9') { digits[i] = '0'; i--; } else { digits[i]++; break; }
    }
    if (i < 0) digits = "1" + digits;
  }
  std::string out = digits.substr(0, digits.size() - 3) + "." + digits.substr(digits.size() - 3);
  if (out[0] == '-') { bool zero = true; for (char c : out) if (c >= '1' && c <= '9') zero = false; if (zero) out = out.substr(1); }
  return out;
}
inline std::string shapeKey(const AvatarSpec& s) {
  std::string k = "[[";
  for (int i = 0; i < N_MACROS; i++) { if (i) k += ","; k += "\"" + toFixed3(s.macros[i]) + "\""; }
  k += "],[";
  std::vector<std::string> keys;
  for (auto& e : s.modifiers) keys.push_back(e.first);
  std::sort(keys.begin(), keys.end());
  bool first = true;
  for (auto& key : keys) {
    double v = 0;
    for (auto& e : s.modifiers) if (e.first == key) v = e.second;
    if (!first) k += ",";
    first = false;
    k += "\"" + key + "=" + toFixed3(v) + "\"";
  }
  k += "],";
  k += s.hair.id ? "\"" + *s.hair.id + "\"" : "null";
  k += ",";
  k += s.eyebrows ? "\"" + *s.eyebrows + "\"" : "null";
  k += ",";
  k += s.eyelashes ? "\"" + *s.eyelashes + "\"" : "null";
  k += ",[";
  for (size_t i = 0; i < s.clothes.size(); i++) { if (i) k += ","; k += "\"" + s.clothes[i].id + "\""; }
  k += "]]";
  return k;
}

// ---------------------------------------------------------------------------------------------------------------
// presets.ts

// presets.ts:10  makeRng: mulberry32
struct Rng {
  uint32_t a;
  double operator()() {  // presets.ts:11
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1u));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61u));
    return (double)(uint32_t)(t ^ (t >> 14)) / 4294967296.0;
  }
};
inline Rng makeRng(double seed) { return Rng{toUint32(seed)}; }

// presets.ts:128  pickOf(rng, arr)
template <class T> inline const T& pickOf(Rng& rng, const std::vector<T>& arr) {
  double r = rng();
  size_t i = (size_t)std::floor(r * (double)arr.size()) % arr.size();
  return arr[i];
}
// presets.ts:129-133  gauss
inline double gauss(Rng& rng) {
  double u = jsMax(1e-9, rng());
  double v = rng();
  return std::sqrt(-2 * jsLog(u)) * jsCos(2 * M_PI * v);
}
inline double around(Rng& rng, double mean, double sd) { return clamp01(mean + gauss(rng) * sd); }  // presets.ts:150

// presets.ts:136  SKIN_DETAILS
inline const std::vector<std::string>& SKIN_DETAILS_FEMALE() {
  static const std::vector<std::string> v = {"callharvey3d_midtoned_female", "nyloseth_zoeyskin", "onlytheghosts_young_eurasian_female", "skalldyrssuppe_creamy_female",
                                              "toigo_light_skin_female_bronze", "toigo_light_skin_female_freckles", "toigo_light_skin_female_ginger", "cutoff3d_indian_female_skin"};
  return v;
}
inline const std::vector<std::string>& SKIN_DETAILS_MALE() {
  static const std::vector<std::string> v = {"jartur69_middleage_slavic_male_with_genitals_and_beard", "mindfront_aksel_skin", "mindfront_skin_male_african_middleage",
                                              "toigo_light_skin_male_bronze", "toigo_light_skin_male_freckles", "toigo_light_skin_male_ginger"};
  return v;
}
constexpr const char* RUN = "punkduck_running_shoes_01";  // presets.ts:33
// presets.ts:142  WARDROBE (hairM's `null` is the empty optional)
struct Wardrobe {
  std::vector<std::string> topsF, topsM, bottomsF, bottomsM, shoes, hairF;
  std::vector<std::optional<std::string>> hairM;
};
inline const Wardrobe& WARDROBE() {
  static const Wardrobe w = {
      {"joepal_crude_t-shirt_female", "elvs_lara_tank1", "punkduck_sleeveless_crop_top", "punkduck_v_neck_top", "punkduck_high_neck_crop_top", "punkduck_spaghetti_strap_tank_top", "mindfront_tank_top_01"},
      {"elvs_crude_t-shirt_male", "elvs_male_logo_tshirt1", "mindfront_tank_top_01", "namuhekam_male_polo_shirt"},
      {"punkduck_female_short_jeans", "cortu_jeans_shorts"},
      {"elvs_male_swim_shorts1", "mindfront_male_swimming_trunks_01", "mindfront_male_swimming_trunks_03", "cortu_cargo_pants", "cortu_jeans_shorts"},
      {RUN, "punkduck_cycling_shoes", "punkduck_tennis_shoes", "culturalibre_sneakers", "shoes05", "shoes06"},
      {"ponytail01", "bob01", "bob02", "long01", "braid01", "short03", "afro01"},
      {std::string("short01"), std::string("short02"), std::string("short03"), std::string("short04"), std::string("afro01"), std::nullopt}};
  return w;
}

// presets.ts:171  randomSpec(seed): a plausible, varied avatar. Every rng() draw is its own statement (C++ argument order is unspecified).
inline AvatarSpec randomSpec(double seed) {
  Rng rng = makeRng(seed);
  bool fem = rng() < 0.5;
  double eth[3];
  eth[0] = rng() + 0.2;
  eth[1] = rng() + 0.2;
  eth[2] = rng() + 0.2;
  double sum = eth[0] + eth[1] + eth[2];
  Macros macros = MACRO_DEFAULTS();
  macros[Gender] = fem ? around(rng, 0.08, 0.08) : around(rng, 0.92, 0.08);
  macros[Muscle] = around(rng, 0.5, 0.15);
  { double r = rng(); macros[Weight] = clamp01(0.3 + jsPow(r, 1.5) * 0.65); }
  macros[Height] = around(rng, 0.5, 0.14);
  macros[BodyProportions] = around(rng, 0.55, 0.15);
  macros[BreastSize] = fem ? around(rng, 0.5, 0.18) : 0.5;
  macros[African] = eth[0] / sum;
  macros[Asian] = eth[1] / sum;
  macros[Caucasian] = eth[2] / sum;
  const auto& colors = OUTFIT_COLORS();
  const Wardrobe& W = WARDROBE();
  std::vector<std::pair<std::string, std::optional<std::string>>> clothes;
  {
    std::string topId = pickOf(rng, fem ? W.topsF : W.topsM);
    std::string topC = pickOf(rng, colors);
    std::string botId = pickOf(rng, fem ? W.bottomsF : W.bottomsM);
    std::string botC;
    bool dark = rng() < 0.55;
    if (dark) botC = pickOf(rng, std::vector<std::string>{"#111111", "#1f2937", "#263066", "#6b7280"});
    else botC = pickOf(rng, colors);
    std::string shoe = pickOf(rng, W.shoes);
    clothes = {{topId, topC}, {botId, botC}, {shoe, std::nullopt}};
  }
  Json in = Json::object();
  Json mj = Json::object();
  for (int k = 0; k < N_MACROS; k++) mj.set(MACROS[k], macros[k]);
  in.set("macros", mj);
  Json sk = Json::object();
  sk.set("color", pickOf(rng, SKIN_TONES()));
  sk.set("redness", around(rng, 0.5, 0.18));
  sk.set("blotchiness", around(rng, 0.45, 0.2));
  { double beard; if (fem) beard = 0; else { bool b = rng() < 0.6; beard = b ? around(rng, 0.45, 0.2) : 0; } sk.set("beard", beard); }
  sk.set("pores", around(rng, 0.5, 0.15));
  sk.set("shine", around(rng, 0.45, 0.15));
  { bool tex = rng() < 0.35; sk.set("texture", tex ? Json(pickOf(rng, fem ? SKIN_DETAILS_FEMALE() : SKIN_DETAILS_MALE())) : Json()); }
  in.set("skin", sk);
  in.set("eyes", pickOf(rng, EYE_MATERIALS()));
  Json hj = Json::object();
  if (fem) hj.set("id", pickOf(rng, W.hairF)); else { const auto& h = pickOf(rng, W.hairM); hj.set("id", h ? Json(*h) : Json()); }
  { bool natural = rng() < 0.9;
    const auto& hc = HAIR_COLORS();
    if (natural) hj.set("color", pickOf(rng, std::vector<std::string>(hc.begin(), hc.begin() + 11)));
    else hj.set("color", pickOf(rng, std::vector<std::string>(hc.begin() + 11, hc.end()))); }
  in.set("hair", hj);
  { char buf[16]; double r = rng(); std::snprintf(buf, sizeof buf, "eyebrow%03d", 1 + (int)std::floor(r * 12)); in.set("eyebrows", std::string(buf)); }
  in.set("eyelashes", fem ? "eyelashes02" : "eyelashes01");
  Json cl = Json::array();
  for (auto& c : clothes) { Json w = Json::object(); w.set("id", c.first); if (c.second) w.set("color", *c.second); cl.push(w); }
  in.set("clothes", cl);
  return normalizeSpec(&in);
}

// presets.ts:23  preset(p): normalizeSpec({...d, ...p, macros:{...d.macros,...p.macros}, hair:{...}, skin:{...}}); p given as JSON text
inline AvatarSpec presetFromJson(const char* text) {
  Json p = Json::parse(text);
  Json d = specToJson(DEFAULT_SPEC());
  Json out = d;
  for (auto& kv : p.o) {
    if (kv.first == "macros" || kv.first == "hair" || kv.first == "skin") continue;
    out.set(kv.first, kv.second);
  }
  for (const char* k : {"macros", "hair", "skin"}) {
    Json merged = *d.find(k);
    if (const Json* pj = p.find(k)) for (auto& kv : pj->o) merged.set(kv.first, kv.second);
    out.set(k, merged);
  }
  return normalizeSpec(&out);
}
// presets.ts:35  PRESETS (id, spec); `sam` first (rider.ts uses PRESETS[0])
struct Preset { std::string id, name; AvatarSpec spec; };
inline const std::vector<Preset>& PRESETS() {
  static const std::vector<Preset> v = {
      {"sam", "Sam", presetFromJson("{}")},
      {"runner", "Runner", presetFromJson(R"({"macros":{"Gender":0.1,"Muscle":0.62,"Weight":0.35,"Height":0.52,"BodyProportions":0.7,"BreastSize":0.4},"skin":{"color":"#c98657"},"eyes":"brown","hair":{"id":"ponytail01","color":"#16110e"},"eyelashes":"eyelashes02","clothes":[{"id":"elvs_lara_tank1","color":"#f59e0b"},{"id":"punkduck_female_short_jeans","color":"#14b8a6"},{"id":"punkduck_running_shoes_01"}]})")},
      {"powerhouse", "Powerhouse", presetFromJson(R"({"macros":{"Gender":1,"Muscle":1,"Weight":0.65,"Height":0.55,"BodyProportions":0.7},"skin":{"color":"#935933","beard":0.6},"hair":{"id":"short04","color":"#16110e"},"eyebrows":"eyebrow009","clothes":[{"id":"mindfront_tank_top_01","color":"#e03131"},{"id":"mindfront_male_swimming_trunks_01","color":"#222222"},{"id":"punkduck_running_shoes_01"}]})")},
      {"curvy", "Curvy", presetFromJson(R"({"macros":{"Gender":0,"Muscle":0.4,"Weight":0.7,"Height":0.45,"BreastSize":0.8},"modifiers":{"hip/hip-scale-horiz-decr|incr":0.4,"buttocks/buttocks-volume-decr|incr":0.4},"skin":{"color":"#f3c3a2","texture":"toigo_light_skin_female_freckles"},"eyes":"green","hair":{"id":"bob01","color":"#94421f"},"eyelashes":"eyelashes02","clothes":[{"id":"female_sportsuit01"},{"id":"punkduck_tennis_shoes"}]})")},
      {"lanky", "Tall & Lanky", presetFromJson(R"({"macros":{"Gender":0.85,"Muscle":0.4,"Weight":0.2,"Height":0.72,"BodyProportions":0.8},"skin":{"color":"#5e341e","beard":0.35},"hair":{"id":"afro01","color":"#16110e"},"clothes":[{"id":"elvs_crude_t-shirt_male","color":"#14b8a6"},{"id":"mindfront_male_swimming_trunks_03","color":"#263066"},{"id":"shoes06"}]})")},
      {"petite", "Petite", presetFromJson(R"({"macros":{"Gender":0.15,"Muscle":0.35,"Weight":0.45,"Height":0.28},"skin":{"color":"#fdd3bb"},"eyes":"blue","hair":{"id":"braid01","color":"#d8a346"},"eyelashes":"eyelashes02","clothes":[{"id":"punkduck_v_neck_top","color":"#ffd42a"},{"id":"cortu_jeans_shorts","color":"#1f6bff"},{"id":"punkduck_tennis_shoes"}]})")},
      {"comfy", "Big & Comfy", presetFromJson(R"({"macros":{"Gender":0.9,"Muscle":0.35,"Weight":0.95,"Height":0.52},"skin":{"color":"#dc9c70","beard":0.5},"hair":{"id":"short01","color":"#704628"},"clothes":[{"id":"elvs_male_logo_tshirt1","color":"#12a874"},{"id":"cortu_cargo_pants","color":"#6b7280"},{"id":"shoes05"}]})")},
      {"cyclist", "Cyclist", presetFromJson(R"({"macros":{"Gender":0.85,"Muscle":0.65,"Weight":0.25,"Height":0.52,"BodyProportions":0.75},"skin":{"color":"#ffe3d3","beard":0.3,"texture":"toigo_light_skin_male_ginger"},"eyes":"bluegreen","hair":{"id":"short03","color":"#c05a24"},"clothes":[{"id":"elvs_crude_t-shirt_male","color":"#ffd42a"},{"id":"mindfront_male_swimming_trunks_01","color":"#111111"},{"id":"punkduck_cycling_shoes"}]})")},
      {"silver", "Silver Fox", presetFromJson(R"({"macros":{"Gender":0.9,"Muscle":0.4,"Weight":0.55,"Height":0.5},"skin":{"color":"#f3c3a2","beard":0.55,"texture":"onlytheghosts_old_eurasian_male"},"eyes":"lightblue","hair":{"id":"short02","color":"#e9e7e4"},"eyebrows":"eyebrow006","clothes":[{"id":"namuhekam_male_polo_shirt","color":"#263066"},{"id":"cortu_cargo_pants","color":"#a39070"},{"id":"shoes01"}]})")},
      {"sunny", "Sunny", presetFromJson(R"({"macros":{"Gender":0.05,"Muscle":0.45,"Weight":0.5,"Height":0.42,"BreastSize":0.65},"skin":{"color":"#784528"},"eyes":"brownlight","hair":{"id":"long01","color":"#2e1f17"},"eyelashes":"eyelashes02","clothes":[{"id":"punkduck_sleeveless_crop_top","color":"#e5157f"},{"id":"punkduck_female_short_jeans","color":"#0d1233"},{"id":"punkduck_running_shoes_01"}]})")},
  };
  return v;
}

// ---------------------------------------------------------------------------------------------------------------
// cityengine src/render/crowd-baked.ts 1062-1133: the crowd's wardrobes and cityClothes

struct CityWardrobe { std::vector<std::string> topsF, topsM, bottomsF, bottomsM, athleticTops, athleticBottoms, dresses; };
inline const CityWardrobe& EVERYDAY_WARDROBE() {  // crowd-baked.ts:1063
  static const CityWardrobe w = {
      {"joepal_crude_t-shirt_female", "joepal_crude_t-shirt_female", "joepal_crude_t-shirt_female", "joepal_crude_t-shirt_female", "joepal_crude_t-shirt_female",
       "mindfront_knitted_sweater_01", "mindfront_knitted_sweater_02", "elvs_hooded_sweat_jacket1", "janexx_old_female_sweater", "punkduck_lace_up_blouse"},
      {"elvs_crude_t-shirt_male", "elvs_crude_t-shirt_male", "elvs_crude_t-shirt_male", "toigo_basic_tucked_t-shirt", "toigo_basic_tucked_t-shirt", "namuhekam_male_polo_shirt",
       "mindfront_knitted_sweater_01", "elvs_hooded_sweat_jacket1"},
      {"mindfront_female_trousers_1", "punkduck_female_tight_jeans", "elvs_gored_midi_skirt", "elvs_pencil_skirt", "punkduck_jeans_skirt", "elvs_asymmetrical_skirt"},
      {"mindfront_male_trousers_1", "mindfront_male_trousers_2", "punkduck_male_classic_jeans", "cortu_cargo_pants"},
      {"mindfront_tank_top_01", "elvs_male_logo_tshirt1", "elvs_lara_tank1"},
      {"elvs_male_swim_shorts1"},
      {"toigo_shift_dress", "mindfront_f_dress_11", "mindfront_f_dress_02", "elvs_halter_dress_knee_length", "toigo_camisole_dress_with_full_skirt", "aethelraed_flapper_dress", "toigo_halter_dress_knee_length"}};
  return w;
}
inline const CityWardrobe& LAYERS_WARDROBE() {  // crowd-baked.ts:1087  {...EVERYDAY_WARDROBE, topsF, topsM}
  static const CityWardrobe w = [] {
    CityWardrobe p = EVERYDAY_WARDROBE();
    p.topsF = {"mindfront_knitted_sweater_01", "mindfront_knitted_sweater_02", "mindfront_knitted_sweater_01", "mindfront_cardigan_long_open_front", "mindfront_cardigan_long_open_front",
               "punkduck_winter_coat", "punkduck_winter_coat", "punkduck_winter_coat", "punkduck_lace_up_blouse", "janexx_old_female_sweater", "ews_striped_shirt", "joepal_crude_t-shirt_female"};
    p.topsM = {"mindfront_knitted_sweater_01", "mindfront_knitted_sweater_02", "toigo_fisherman_sweater", "namuhekam_male_polo_shirt", "punkduck_winter_coat", "punkduck_winter_coat",
               "toigo_male_suit_tie_and_jacket", "toigo_male_suit_tie_and_jacket", "ews_striped_shirt", "elvs_crude_t-shirt_male"};
    return p;
  }();
  return w;
}
struct CityClothesState {  // crowd-baked.ts:1103,1107  `let wardrobe`, `let women`
  const CityWardrobe* wardrobe = &EVERYDAY_WARDROBE();
  int women = 0;
  double warm = -1;   // PORT-ONLY: the share in a coat, a jacket or knitwear; under 0: whatever the wardrobe gives (profile people.warmShare)
};
inline CityClothesState& cityClothesState() { static CityClothesState s; return s; }
inline void wardrobeFor(const std::string& key) { cityClothesState().wardrobe = key == "layers" ? &LAYERS_WARDROBE() : &EVERYDAY_WARDROBE(); }  // crowd-baked.ts:1104

/** PORT-ONLY: a top for cool weather, by its name; and those of a list that are (or are not) one */
inline bool warmTop(const std::string& id) { for (const char* w : {"coat", "sweater", "jacket"}) if (id.find(w) != std::string::npos) return true; return false; }
inline std::vector<std::string> topsBy(const std::vector<std::string>& list, bool warm) { std::vector<std::string> o; for (const auto& t : list) if (warmTop(t) == warm) o.push_back(t); return o; }

// crowd-baked.ts:1109  cityClothes(spec, seed, index)
inline AvatarSpec cityClothes(const AvatarSpec& spec, double seed, int index) {
  CityClothesState& st = cityClothesState();
  const CityWardrobe& wd = *st.wardrobe;
  uint32_t h = toUint32(seed);
  auto next = [&]() -> double {
    h = (uint32_t)((uint32_t)imul((double)(int32_t)(h ^ (h >> 15)), (double)0x2c1b3c6d) + 0x9e3779b9u);
    return (double)h / 4294967296.0;
  };
  auto pick = [&](const std::vector<std::string>& list) -> const std::string& { double r = next(); return list[(size_t)std::floor(r * (double)list.size())]; };
  bool fem = spec.macros[Gender] < 0.5;
  std::vector<Worn> clothes = spec.clothes;
  int kind = index % 10;  // JS % keeps the sign (index < 0 never reaches `kind`'s uses: handled first)
  auto keepColor = [&](size_t i, const std::string& id) { clothes[i].id = id; };  // `{ ...clothes[i], id }`
  if (index < 0) {
    keepColor(0, pick(fem ? wd.topsF : wd.topsM));
    std::vector<std::string> bottoms;
    if (fem) { for (auto& b : wd.bottomsF) if (b.find("skirt") == std::string::npos) bottoms.push_back(b); } else bottoms = wd.bottomsM;
    keepColor(1, pick(bottoms));
  } else if (kind < 2) {
    std::vector<std::string> tops;
    for (auto& t : wd.athleticTops) if (fem || t != "elvs_lara_tank1") tops.push_back(t);
    keepColor(0, pick(tops));
    keepColor(1, pick(wd.athleticBottoms));
  } else if (fem && (st.women++ % 3 == 0)) {
    keepColor(0, pick(wd.dresses));
    keepColor(1, "kwnet_at_pantyhose01");
  } else {
    keepColor(0, pick(fem ? wd.topsF : wd.topsM));
    keepColor(1, pick(fem ? wd.bottomsF : wd.bottomsM));
  }
  if (st.warm >= 0 && clothes[1].id != "kwnet_at_pantyhose01" && (index < 0 || kind >= 2)) {   // (dresses and people at sport stay as they are)
    const bool warm = next() < st.warm;
    if (warm != warmTop(clothes[0].id)) {
      const CityWardrobe& from = warm ? LAYERS_WARDROBE() : EVERYDAY_WARDROBE();
      if (const auto tops = topsBy(fem ? from.topsF : from.topsM, warm); !tops.empty()) keepColor(0, pick(tops));
    }
  }
  AvatarSpec out = spec;
  out.clothes = clothes;
  return out;
}

}  // namespace avatarkit
}  // namespace geo
