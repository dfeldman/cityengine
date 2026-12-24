// geo/facade.hpp — line-by-line port of src/city/facade.ts (the facade planner). Header-only, C++17, no Godot.
// Every function keeps its TS name and order; `// facade.ts:<line>` marks where it starts in the TS. Doubles everywhere JS uses
// numbers; the JS semantics that matter (ToInt32, Math.round, Math.imul, ?? / || truthiness, stable sort) are reproduced.
// Compile with -ffp-contract=off.
#pragma once
#include "sf_houses.hpp"
#include "tune.hpp"
#include "datafs.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "json.hpp"
#include "jsnum.hpp"
#include "room_slots.hpp"
#include "shop_wish.hpp"

namespace geo {

// ---------------------------------------------------------------- JS helpers
/** a ^ b as JS does it on two numbers, returned as a number */
inline double jsXor(double a, double b) { return static_cast<double>(toInt32(a) ^ toInt32(b)); }
/** Math.min(...xs) / Math.max(...xs): +Infinity / -Infinity when empty */
inline double jsMinVec(const std::vector<double>& xs) { double m = INFINITY; for (double x : xs) m = jsMin(m, x); return m; }
inline double jsMaxVec(const std::vector<double>& xs) { double m = -INFINITY; for (double x : xs) m = jsMax(m, x); return m; }
inline bool jsTruthy(double d) { return d != 0 && !std::isnan(d); }
inline bool truthy(const std::optional<std::string>& s) { return s && !s->empty(); }
inline bool includes(const std::vector<double>& xs, double v) { for (double x : xs) if (x == v) return true; return false; }
/** parseInt(s, 16): leading hex digits (optional 0x), NaN when there are none */
inline double jsParseIntHex(const std::string& s) {
  size_t i = 0;
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n')) i++;
  bool neg = false;
  if (i < s.size() && (s[i] == '+' || s[i] == '-')) { neg = s[i] == '-'; i++; }
  if (i + 1 < s.size() && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) i += 2;
  double v = 0; bool any = false;
  for (; i < s.size(); i++) {
    char c = s[i]; int d;
    if (c >= '0' && c <= '9') d = c - '0'; else if (c >= 'a' && c <= 'f') d = c - 'a' + 10; else if (c >= 'A' && c <= 'F') d = c - 'A' + 10; else break;
    v = v * 16 + d; any = true;
  }
  if (!any) return NAN;
  return neg ? -v : v;
}
/** n.toString(16).padStart(2,'0') for a (usually 0..255) integer-valued number */
inline std::string hex2(double v) {
  if (std::isnan(v)) return "NaN";
  char buf[40];
  std::snprintf(buf, sizeof buf, "%llx", static_cast<unsigned long long>(v));
  std::string s = buf;
  while (s.size() < 2) s = "0" + s;
  return s;
}
using StyleId = std::string;

// ---------------------------------------------------------------- types
// facade.ts:65
struct Palette {
  std::string wall, trim, roof, accent;
  std::optional<std::string> ground;  // the ground floor's own paint
  std::optional<double> weight;       // how often drawn against the others (default 1)
  std::optional<std::string> glass;   // the window glass's tint
};

// facade.ts:84
struct Style {
  StyleId id;
  std::string name, note;
  std::array<double, 2> levels{}, levelHeight{}, groundHeight{}, bayWidth{}, pier{};
  struct Window { std::string kind; std::array<double, 2> widthFrac{}, heightFrac{}; double sill = 0; } window;
  std::string ground, top;
  struct Cornice { double depth = 0, height = 0; } cornice;
  bool stringCourse = false;
  struct Balcony { std::vector<double> levels; std::string kind; double depth = 0; bool continuous = false; };
  std::optional<Balcony> balcony;
  std::optional<bool> pilasters, slabBands, setbacks;
  std::optional<double> reveal;
  /** features: bayWindows is absent / false / true / 'stacks' */
  enum class BayWindows { Unset, False, True, Stacks };
  struct Features { std::optional<bool> fireEscape; BayWindows bayWindows = BayWindows::Unset; };
  std::optional<Features> features;
  std::vector<Palette> palettes;
  std::optional<StyleId> art, groundArt;
};

// facade.ts:159
struct Storey { double y0 = 0, y1 = 0; std::string kind; double index = 0; };

// facade.ts:170
struct Cell {
  double x0 = 0, x1 = 0, y0 = 0, y1 = 0;
  std::string element;
  double variant = 0;
  std::optional<std::string> tint;
};

// facade.ts:188
struct Feature {
  std::string kind;
  double y0 = 0, y1 = 0, depth = 0;
  std::optional<double> x0, x1;
  std::string colour;
  std::optional<std::string> shape, body;
  std::optional<bool> flat, glass;
};

// facade.ts:333
struct PostwarDress {
  double attic = 0, atticStep = 0;
  std::string balconies;  // continuous | alternate | pairs | rails | none
  bool frame = false, doorCanopy = false;
  std::string door;
  std::optional<bool> tower, coping, glassRail, inset;
};

// facade.ts:375
struct ParisDress {
  std::vector<double> balconies, centre;
  std::string railings;  // all | some | none
  std::vector<double> hoods;
  bool deep = false, consoles = false, surrounds = false, modillions = false;
  std::string door;
  double plants = 0, rustic = 0;
  bool oriel = false;
  std::vector<double> single;
  std::optional<std::string> pediments;  // triangle | segment | alternate
  std::optional<bool> keystones, bandeaux, quoins, alleges, stoneNoble;
};

// facade.ts:435
struct GroundMix {
  double garages = 0;
  std::string shops;     // none | one | several | all
  std::string entrance;  // at_grade | stoop | none
  std::optional<bool> arched;
};

// facade.ts:237
struct Dress {
  std::string cap = "plain";  // plain | corbel | bracket | panel | overhang
  double parapet = 0;
  bool piers = false, belts = false, base = false, canopy = false, fireEscape = false, fins = false, balconies = false;
  double panel = 0.5;
  std::string shops = "all";  // all | one | none
  bool bays = false, blocks = false;
  std::optional<GroundMix> ground;
  std::optional<double> bayStacks;
  std::optional<bool> gable;
  std::optional<std::string> bayShape, victorian, balconyKind;
  std::optional<bool> blank;
  std::optional<std::string> garageTint, glassTint, ornament, shopGlass;
  std::optional<bool> fascia, docks;
  std::optional<std::string> bayTint;
  std::optional<bool> mural, decks, solid;
  std::optional<ParisDress> paris;
  std::optional<PostwarDress> postwar;
};

// facade.ts:207
struct FacadePlan {
  StyleId style;
  Palette palette;
  double height = 0, levels = 0;
  std::vector<Storey> storeys;
  double bayWidth = 0;
  struct Window { std::string kind; double widthFrac = 0, heightFrac = 0, sill = 0; } window;
  std::string ground;
  std::optional<bool> institution; bool tiny = false;   // (port) tiny: tile.hpp tinyHouse, no shop glass by any way
  std::string top;
  std::function<bool(int)> hasBalconyAt;
  std::optional<std::string> glassTint;
  std::optional<Dress> dress;
  std::optional<bool> noFireEscape;
  std::shared_ptr<const shop_wish::Front> shops;  // (port) the real shops of this building (poi_fronts.hpp); null: the style's guess, as the TS
  uint8_t use = 0; bool sf = false;  // (port) what the building is for (building_use.hpp) and in which city: the rooms upstairs (room_slots.hpp); 0: none
};

// facade.ts:746
struct WallPlan { std::vector<Cell> cells; std::vector<Feature> features; double bays = 0;
  std::vector<shop_wish::Span> spans; std::optional<double> door; struct Porte { double x0, x1, y1; }; std::optional<Porte> porte; };  // (port, with real shops) each shop's stretch; where the house's own door goes; the carriage door's opening

// facade.ts:950
struct CornerShop { bool atStart = false, atEnd = false; std::string paint; double variant = 0; };

/** planWall's `street` (null = no street: pass nullptr) */
struct Street { std::optional<double> pavement; bool main = false; bool alley = false; std::optional<CornerShop> corner; };
/** planWall's `role` */
struct Role { bool front = true, face = true; const shop_wish::WallWish* wish = nullptr; int foot = 1, up = 0; };   // foot, up: sf_houses.hpp groundOf
/** planFacade's `osm`; `height` null in the golden JSON is read as 0 (null is falsy and null - base == 0 - base, so identical) */
struct Osm { std::optional<double> levels, height, minHeight; bool stretch = false, noShops = false, attic = false, tiny = false; };   // tiny (port): too small for a room behind shop glass
/** planFacade's `look`: `palette` / `dress` are the JSON partials (`Partial<Palette>`, `Partial<Dress>`) */
struct Look { std::optional<Json> palette, dress; };

// ---------------------------------------------------------------- styles.json
inline std::vector<Style> STYLES;
inline std::map<StyleId, size_t> BY_ID;

inline std::optional<std::string> optStr(const Json& j, const char* k) { const Json* p = j.find(k); if (p && p->type == Json::Str) return p->s; return std::nullopt; }
inline std::optional<double> optNum(const Json& j, const char* k) { const Json* p = j.find(k); if (p && p->type == Json::Num) return p->n; return std::nullopt; }
inline std::optional<bool> optBool(const Json& j, const char* k) { const Json* p = j.find(k); if (p && p->type == Json::Bool) return p->b; return std::nullopt; }
inline std::vector<double> numVec(const Json& j) { std::vector<double> v; for (auto& x : j.a) v.push_back(x.num()); return v; }
inline std::array<double, 2> pair2(const Json& j) { return {j[(size_t)0].num(), j[(size_t)1].num()}; }

inline Palette paletteFromJson(const Json& j) {
  Palette p;
  p.wall = j["wall"].s; p.trim = j["trim"].s; p.roof = j["roof"].s; p.accent = j["accent"].s;
  p.ground = optStr(j, "ground"); p.weight = optNum(j, "weight"); p.glass = optStr(j, "glass");
  return p;
}
inline std::vector<Palette> palettesFromJson(const Json& j) { std::vector<Palette> v; for (auto& x : j.a) v.push_back(paletteFromJson(x)); return v; }

/** load styles.json (the `styles` array) */
inline void loadStyles(const std::string& path) {
  std::string text;
  if (!datafs::read(path, text)) throw std::runtime_error("cannot open " + path);
  Json root = Json::parse(text);
  STYLES.clear(); BY_ID.clear();
  for (auto& j : root["styles"].a) {
    Style s;
    s.id = j["id"].s; s.name = j["name"].s; s.note = j["note"].s;
    s.levels = pair2(j["levels"]); s.levelHeight = pair2(j["levelHeight"]); s.groundHeight = pair2(j["groundHeight"]);
    s.bayWidth = pair2(j["bayWidth"]); s.pier = pair2(j["pier"]);
    const Json& w = j["window"];
    s.window.kind = w["kind"].s; s.window.widthFrac = pair2(w["widthFrac"]); s.window.heightFrac = pair2(w["heightFrac"]); s.window.sill = w["sill"].num();
    s.ground = j["ground"].s; s.top = j["top"].s;
    s.cornice.depth = j["cornice"]["depth"].num(); s.cornice.height = j["cornice"]["height"].num();
    s.stringCourse = j["stringCourse"].type == Json::Bool && j["stringCourse"].b;
    if (const Json* b = j.find("balcony")) {
      Style::Balcony bb; bb.levels = numVec((*b)["levels"]); bb.kind = (*b)["kind"].s; bb.depth = (*b)["depth"].num();
      bb.continuous = (*b)["continuous"].type == Json::Bool && (*b)["continuous"].b;
      s.balcony = bb;
    }
    s.pilasters = optBool(j, "pilasters"); s.slabBands = optBool(j, "slabBands"); s.setbacks = optBool(j, "setbacks"); s.reveal = optNum(j, "reveal");
    if (const Json* f2 = j.find("features")) {
      Style::Features ft; ft.fireEscape = optBool(*f2, "fireEscape");
      if (const Json* bw = f2->find("bayWindows")) {
        if (bw->type == Json::Bool) ft.bayWindows = bw->b ? Style::BayWindows::True : Style::BayWindows::False;
        else if (bw->type == Json::Str && bw->s == "stacks") ft.bayWindows = Style::BayWindows::Stacks;
      }
      s.features = ft;
    }
    s.palettes = palettesFromJson(j["palettes"]);
    s.art = optStr(j, "art"); s.groundArt = optStr(j, "groundArt");
    BY_ID[s.id] = STYLES.size();
    STYLES.push_back(std::move(s));
  }
}

// facade.ts:119
inline const Style& style(const StyleId& id) {
  auto it = BY_ID.find(id);
  if (it == BY_ID.end()) throw std::runtime_error("unknown style " + id);
  return STYLES[it->second];
}
// facade.ts:126  Whose paintings a style's windows and walls are: its own, unless it borrows.
inline StyleId artOf(const StyleId& id) { auto it = BY_ID.find(id); if (it != BY_ID.end() && STYLES[it->second].art) return *STYLES[it->second].art; return id; }
// facade.ts:128  …and its ground storey's.
inline StyleId groundArtOf(const StyleId& id) { auto it = BY_ID.find(id); if (it != BY_ID.end() && STYLES[it->second].groundArt) return *STYLES[it->second].groundArt; return artOf(id); }

// facade.ts:131  The wall page a material binds for a page name, following a borrowed style to its art.
inline std::string wallPageOf(const std::string& page) {
  bool far = page.size() >= 4 && page.compare(page.size() - 4, 4, "-far") == 0;
  std::string id = far ? page.substr(0, page.size() - 4) : page;
  return BY_ID.count(id) ? artOf(id) + (far ? "-far" : "") : page;
}

// what the plain wall of a page is made of (shaders/facade-stuff.gdshaderinc): 1 cut stone, 2 render, 3 brick, 4 boards, 5 shingles, 6 concrete, 7 smooth panels, 0 as the page has it
inline float wallStuffOf(const std::string& page) {
  static const std::map<std::string, float> m = {{"haussmann", 1.f}, {"classical", 1.f}, {"brownstone", 1.f}, {"opera", 1.f}, {"chicago", 1.f}, {"marais", 2.f}, {"stucco", 2.f}, {"presidioStucco", 2.f}, {"sfapartment", 2.f}, {"bauhaus", 2.f},
    {"brick", 3.f}, {"chinatown", 3.f}, {"presidioBrick", 3.f}, {"vosges", 3.f}, {"tenement", 3.f}, {"edwardian", 4.f}, {"presidio", 4.f}, {"victorian", 4.f}, {"wharf", 4.f}, {"capecod", 5.f}, {"brutalist", 6.f}, {"towerblock", 6.f}, {"skyscraper", 7.f}};
  auto it = m.find(page); return it == m.end() ? 0.f : it->second;
}

// ---------------------------------------------------------------- randomness
// facade.ts:143  mulberry32 seeded by the building id
struct Rng {
  uint32_t a;
  explicit Rng(double seed) : a(static_cast<uint32_t>(toInt32(seed) ^ static_cast<int32_t>(0x9e3779b9u))) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + (t ^ (t >> 7)) * (t | 61u);
    return static_cast<double>(t ^ (t >> 14)) / 4294967296.0;
  }
};
inline Rng rng(double seed) { return Rng(seed); }

// facade.ts:154
inline double between(Rng& r, const std::array<double, 2>& lh) { return lh[0] + r() * (lh[1] - lh[0]); }
// facade.ts:155
template <class T> const T& pick(Rng& r, const std::vector<T>& xs) {
  double n = static_cast<double>(xs.size());
  double i = jsMin(n - 1, std::floor(r() * n));
  return xs[static_cast<size_t>(i)];
}

// facade.ts:159 (types above)

// (port) richer Paris fronts: the odds below that lean to the full Haussmann front, and front_styles.hpp. The game switches it on (tile_full.hpp; GP_FRONTS=0 keeps
// it off); off, every plan is the TS's, which the golden tests compare.
inline bool FRONTS = false;

// facade.ts:356
struct SchemeOdds {
  double classic, noble, late, rich;
  double operator[](const std::string& s) const { return s == "classic" ? classic : s == "noble" ? noble : s == "late" ? late : rich; }
};
inline const struct PostwarOdds {
  std::vector<std::pair<std::string, double>> attic{{"0", 25}, {"1", 45}, {"2", 30}};
  std::vector<std::pair<std::string, double>> balconies{{"rails", 25}, {"continuous", 28}, {"alternate", 12}, {"pairs", 27}, {"none", 8}};
  double tower = 0.3, coping = 0.8, glassRail = 0.5, inset = 0.35;
  double frame = 0.3, doorCanopy = 0.55, belts = 0.4, fins = 0.12, canopy = 0.35, plinth = 0.7;
  std::vector<std::pair<std::string, double>> shops{{"several", 45}, {"all", 15}, {"one", 20}, {"none", 20}};
  double garage = 0.25;
} POSTWAR_ODDS;
// facade.ts:366
inline const struct PostwarDim {
  double atticStep[2] = {1.4, 2.4};
  double slab = 1.3, rail = 0.14, frameW = 0.45, frameD = 0.3, canopyD = 1.4, coping = 0.4, towerW = 1.0, towerD = 0.7, towerRise = 3.0,
         glassSlab = 1.6;
  std::string glass = "#a9c2c8";
  double insetD = 2.2, pierW = 0.8, soffit = 0.6, soffitShade = 0.55;
} POSTWAR_DIM;
inline const std::vector<std::string> POSTWAR_DOORS{"#2a2c2e", "#3b3f42", "#5b4a3a", "#1f2a36", "#6b6e70"};

// facade.ts:421
inline const struct ParisOdds {
  SchemeOdds pediments{0.35, 0.45, 0.05, 0.8}, keystones{0.65, 0.6, 0.3, 0.85}, bandeaux{0.85, 0.8, 0.65, 0.95},
      quoins{0.12, 0.12, 0.05, 0.35}, alleges{0.25, 0.3, 0.05, 0.6}, stoneNoble{0.08, 0.15, 0, 0.25};
} PARIS_ODDS;
// facade.ts:430
inline const struct ParisDim {
  double pedRise = 0.42, pedOver = 0.2, pedSteps = 4, keyW = 0.22, keyH = 0.34, bandH = 0.16, bandD = 0.06, quoinW = 0.55, quoinH = 0.32,
         allegeH = 0.55, quoinD = 0.09, railD = 0.1, grooveD = 0.03;
} PARIS_DIM;

using GroundBay = std::string;  // shop | garage | door | stoop | arch | window

// facade.ts:449
/** The ground bays of a street front, left to right, from a label's mix. */
inline std::vector<GroundBay> groundBays(int bays, const GroundMix& g) {
  std::vector<GroundBay> out(bays > 0 ? bays : 0, "window");
  if (bays == 0) return out;
  double nShop = g.shops == "all" ? bays : g.shops == "several" ? jsMax(2, jsRound(bays * 0.6)) : g.shops == "one" ? (bays >= 5 ? 2 : 1) : 0;
  double s0 = std::floor((bays - jsMin(nShop, bays)) / 2.0);
  for (double b = s0; b < s0 + jsMin(nShop, bays); b++) out[(size_t)b] = "shop";
  // garages from the ends inwards, one end then the other
  double garages = g.garages >= 99 ? bays : g.garages >= 2 ? jsMax(2, jsRound((bays - nShop - (g.entrance == "none" ? 0 : 1)) * 0.75)) : g.garages;
  for (int k = 0; garages > 0 && k < bays; k++) {
    int b = k % 2 == 0 ? k / 2 : bays - 1 - (k - 1) / 2;
    if (out[b] == "window") { out[b] = "garage"; garages--; }
  }
  if (g.entrance != "none") {
    // the door: in the middle when the middle is free, else the free bay nearest it
    std::vector<int> free;
    for (int b = 0; b < bays; b++) if (out[b] == "window") free.push_back(b);
    std::stable_sort(free.begin(), free.end(), [&](int a, int b) { return std::fabs(a - (bays - 1) / 2.0) - std::fabs(b - (bays - 1) / 2.0) < 0; });
    int lastG = -1, nG = 0;
    for (int b = 0; b < bays; b++) if (out[b] == "garage") { lastG = b; nG++; }
    int at = !free.empty() ? free[0] : (lastG >= 0 && nG > 1 ? lastG : -1);
    if (at >= 0) out[at] = g.entrance == "stoop" ? "stoop" : (g.arched && *g.arched) ? "arch" : "door";
  }
  return out;
}

// facade.ts:472
inline const std::vector<StyleId> GLAZED{"bauhaus", "chicago", "opera", "operaGlass", "skyscraper"};
inline const std::vector<std::string> MURAL{"#d9573b", "#e8b33a", "#3f7fb5", "#5aa05a", "#b0498c"};
// facade.ts:475  how light a colour is, 0-1 (Rec. 601)
inline double luminance(const std::string& hex) {
  int32_t n = toInt32(jsParseIntHex(hex.substr(hex.empty() ? 0 : 1)));
  return (0.299 * ((n >> 16) & 255) + 0.587 * ((n >> 8) & 255) + 0.114 * (n & 255)) / 255;
}
// facade.ts:480  Which styles have each ground painting. A bay borrows one when its own style has none.
struct GroundArt { const char* element; std::vector<StyleId> styles; };
inline const GroundArt& groundArtOfKind(const std::string& kind) {
  static const GroundArt shop{"shopfront", {"tenement", "brick", "chinatown", "wharf", "marais", "haussmann"}};
  static const GroundArt garage{"garage", {"edwardian", "stucco"}};
  static const GroundArt stoop{"stoop", {"victorian", "presidioStucco", "presidio", "presidioBrick", "brownstone", "capecod"}};
  static const GroundArt door{"recessed", {"sfapartment", "towerblock", "brutalist"}};
  static const GroundArt arch{"arcade", {"classical", "vosges"}};
  if (kind == "shop") return shop; if (kind == "garage") return garage; if (kind == "stoop") return stoop; if (kind == "door") return door;
  return arch;
}
inline bool hasStyle(const std::vector<StyleId>& v, const StyleId& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// facade.ts:489  The painting for a ground bay: the building's own ground or wall art's when it has one, else the first that does.
inline std::string groundElement(const std::string& kind, const StyleId& art, const StyleId& groundArt, const std::optional<std::string>& glass) {
  if (kind == "shop" && glass && *glass == "full") return (hasStyle(GLAZED, art) ? art : std::string("bauhaus")) + "/glazed";
  if (kind == "shop" && glass && *glass == "little") return art + "/window";
  const GroundArt& g = groundArtOfKind(kind);
  if (kind == "garage") return std::string(art == "stucco" ? "stucco" : "edwardian") + "/garage";
  StyleId own = hasStyle(g.styles, groundArt) ? groundArt : hasStyle(g.styles, art) ? art : g.styles[0];
  return own + "/" + g.element;
}

// facade.ts:501
template <class T> T weighted(Rng& r, const std::vector<std::pair<T, double>>& xs) {
  double sum = 0;
  for (auto& p : xs) sum += p.second;
  double x = r() * sum;
  for (auto& p : xs) { x -= p.second; if (x <= 0) return p.first; }
  return xs.back().first;
}

// facade.ts:507
inline Dress makeNoDress() {
  Dress d; d.cap = "plain"; d.parapet = 0; d.panel = 0.5; d.shops = "all";
  return d;
}
inline const Dress NO_DRESS = makeNoDress();

struct Drawn { Dress dress; std::optional<std::string> groundPaint; };

// forward declarations (TS hoists these)
inline std::string shadeHex(const std::string& hex, double k);
inline Palette shadeCream(const Palette& p, Rng& r);
struct DressCtx;
inline void dressWall(const FacadePlan& plan, const Dress& d, std::vector<Feature>& features, double len, double margin, double bayW, int bays, const Street* street, const std::vector<char>* shopAt = nullptr);

// facade.ts:515  DRESSERS: the styles that dress, and how. Returns nullopt for a style with no dresser.
inline std::optional<Drawn> drawDress(const StyleId& id, Rng& r, double levels) {
  using S = std::string;
  using W = std::vector<std::pair<S, double>>;
  using Cap = std::vector<std::pair<S, double>>;
  if (id == "haussmann") {
    double noble = levels >= 6 ? 2 : 1;
    double under = levels - 2;
    S scheme = weighted<S>(r, FRONTS ? W{{"classic", 48}, {"noble", 10}, {"late", 10}, {"rich", 32}} : W{{"classic", 45}, {"noble", 20}, {"late", 20}, {"rich", 15}});
    std::vector<double> pair_ = under > noble ? std::vector<double>{noble, under} : std::vector<double>{noble};
    ParisDress paris;
    paris.balconies = scheme == "noble" ? std::vector<double>{noble} : scheme == "late" ? (under > noble ? std::vector<double>{under} : std::vector<double>{noble}) : pair_;
    paris.centre = scheme == "rich" && noble + 1 < under ? std::vector<double>{noble + 1} : std::vector<double>{};
    // (nearly every French window has its iron rail)
    paris.railings = weighted<S>(r, scheme == "late" ? W{{"all", 70}, {"some", 25}, {"none", 5}} : W{{"all", 88}, {"some", 10}, {"none", 2}});
    if (scheme == "late") paris.hoods = {};
    else if (scheme == "rich") paris.hoods = {noble, noble + 1};
    else if (r() < (FRONTS ? 0.92 : 0.7)) paris.hoods = {noble};
    else paris.hoods = {};
    paris.deep = scheme == "rich" || r() < 0.3;
    paris.consoles = scheme != "late" && r() < 0.65;
    paris.surrounds = scheme == "late" ? r() < 0.5 : r() < (FRONTS ? 0.97 : 0.85);
    paris.modillions = scheme == "rich" || (scheme != "late" && r() < 0.5);
    paris.door = weighted<S>(r, W{{"#1f2a44", 5}, {"#24382d", 3}, {"#4a1f22", 2}, {"#141516", 3}, {"#5a4632", 1.5}, {"#2e3f52", 1.5}});
    paris.plants = r() < 0.45 ? 0.08 + r() * 0.2 : 0;
    paris.rustic = weighted<double>(r, scheme == "late" ? std::vector<std::pair<double, double>>{{1, 55}, {0, 45}}
                                       : scheme == "rich" ? std::vector<std::pair<double, double>>{{2, 75}, {1, 25}}
                                                          : std::vector<std::pair<double, double>>{{2, 40}, {1, 45}, {0, 15}});
    paris.oriel = scheme == "rich" && r() < 0.55;
    if (scheme == "rich" && noble + 2 < under) paris.single = {noble + 2};
    else if (scheme == "classic" && noble + 1 < under && r() < 0.3) paris.single = {noble + 1};
    else paris.single = {};
    if (r() < PARIS_ODDS.pediments[scheme]) paris.pediments = weighted<S>(r, W{{"triangle", 25}, {"segment", 50}, {"alternate", 25}});
    paris.keystones = r() < PARIS_ODDS.keystones[scheme];
    paris.bandeaux = r() < PARIS_ODDS.bandeaux[scheme];
    paris.quoins = r() < PARIS_ODDS.quoins[scheme];
    paris.alleges = r() < PARIS_ODDS.alleges[scheme];
    paris.stoneNoble = r() < PARIS_ODDS.stoneNoble[scheme];
    Drawn out; out.dress = NO_DRESS; out.dress.paris = paris;
    return out;
  }
  if (id == "brick") {
    bool low = levels <= 2;
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, low ? Cap{{"plain", 30}, {"corbel", 20}, {"bracket", 10}, {"panel", 40}}
                                   : Cap{{"plain", 30}, {"corbel", 35}, {"bracket", 20}, {"panel", 15}});
    dress.parapet = r() < 0.5 ? 0 : 0.2 + r() * (low ? 1.1 : 0.7);
    dress.piers = levels >= 2 && r() < 0.35;
    dress.belts = levels >= 3 && r() < 0.25;
    dress.base = r() < 0.55;
    dress.fireEscape = levels >= 3 && r() < 0.35;
    dress.panel = 0.35 + r() * 0.3;
    dress.shops = weighted<S>(r, low ? W{{"all", 45}, {"one", 35}, {"none", 20}} : W{{"all", 30}, {"one", 35}, {"none", 35}});
    Drawn out; out.dress = dress;
    if (r() < 0.3) out.groundPaint = weighted<S>(r, W{{"#2b2b2d", 3}, {"#3b4a3f", 1.5}, {"#5a2a26", 1.5}, {"#d8d2c4", 1.5}, {"#6e6e6a", 2}});
    return out;
  }
  if (id == "shopflats") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"bracket", 50}, {"plain", 30}, {"panel", 20}});
    dress.parapet = r() < 0.4 ? 0.3 + r() * 0.8 : 0;
    dress.base = r() < 0.7;
    dress.bays = levels >= 2 && r() < 0.6;
    dress.panel = 0.5 + r() * 0.3;
    dress.shops = weighted<S>(r, W{{"all", 55}, {"one", 35}, {"none", 10}});
    Drawn out; out.dress = dress;
    if (r() < 0.3) out.groundPaint = weighted<S>(r, W{{"#2b2b2d", 2}, {"#3b4a3f", 1.5}, {"#5a2a26", 1.5}, {"#2b3f55", 1.5}});
    return out;
  }
  if (id == "storefront") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"panel", 50}, {"plain", 40}, {"corbel", 10}});
    dress.parapet = 0.3 + r() * (levels <= 1 ? 1.4 : 0.8);
    dress.base = r() < 0.3;
    dress.canopy = r() < 0.3;
    dress.panel = 0.5 + r() * 0.4;
    dress.shops = weighted<S>(r, W{{"all", 60}, {"one", 30}, {"none", 10}});
    Drawn out; out.dress = dress;
    if (r() < 0.3) out.groundPaint = weighted<S>(r, W{{"#3a3b3e", 2}, {"#9a2b25", 1}, {"#2f4f5f", 1}, {"#d8d2c4", 1}});
    return out;
  }
  /* The apartment blocks. Most have one entrance in the middle of the front, so `shops: 'one'` is their front door. */
  if (id == "sfapartment") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"bracket", 55}, {"plain", 25}, {"corbel", 20}});
    dress.parapet = r() < 0.3 ? 0.2 + r() * 0.5 : 0;
    dress.fireEscape = r() < 0.5;
    dress.base = r() < 0.5;
    dress.belts = r() < 0.2;
    dress.shops = weighted<S>(r, W{{"one", 80}, {"none", 20}});
    Drawn out; out.dress = dress;
    if (r() < 0.25) out.groundPaint = weighted<S>(r, W{{"#d8d2c4", 2}, {"#9a9a92", 1}, {"#3b4a3f", 1}, {"#2b3f55", 1}});
    return out;
  }
  if (id == "aptclassical") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"bracket", 70}, {"plain", 30}});
    dress.parapet = r() < 0.5 ? 0.3 + r() * 0.7 : 0;
    dress.base = r() < 0.9;
    dress.belts = r() < 0.4;
    dress.fireEscape = r() < 0.55;
    dress.balconies = r() < 0.25;
    dress.shops = weighted<S>(r, W{{"one", 85}, {"all", 15}});
    Drawn out; out.dress = dress; return out;
  }
  if (id == "aptbrick") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"bracket", 60}, {"corbel", 30}, {"plain", 10}});
    dress.parapet = r() < 0.3 ? 0.3 + r() * 0.6 : 0;
    dress.base = r() < 0.6;
    dress.belts = r() < 0.3;
    dress.fireEscape = r() < 0.8;
    dress.shops = weighted<S>(r, W{{"one", 70}, {"all", 30}});
    Drawn out; out.dress = dress; return out;
  }
  if (id == "aptmed") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"plain", 75}, {"panel", 25}});
    dress.parapet = r() < 0.6 ? 0.3 + r() * 0.6 : 0;
    dress.base = r() < 0.3;
    dress.balconies = r() < 0.4;
    dress.panel = 0.3 + r() * 0.3;
    dress.shops = weighted<S>(r, W{{"one", 50}, {"all", 50}});
    Drawn out; out.dress = dress; return out;
  }
  if (id == "aptmodern") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"plain", 60}, {"overhang", 40}});
    dress.belts = r() < 0.25;
    dress.balconies = r() < 0.45;
    dress.fins = r() < 0.1;
    dress.blocks = r() < 0.7;
    dress.shops = weighted<S>(r, W{{"all", 50}, {"one", 30}, {"none", 20}});
    Drawn out; out.dress = dress; return out;
  }
  if (id == "aptluxe") {
    Dress dress = NO_DRESS;
    dress.cap = weighted<S>(r, Cap{{"overhang", 55}, {"plain", 45}});
    dress.belts = r() < 0.3;
    dress.balconies = r() < 0.45;
    dress.bays = r() < 0.4;
    dress.fins = r() < 0.25;
    dress.canopy = r() < 0.4;
    dress.shops = weighted<S>(r, W{{"all", 60}, {"one", 40}});
    Drawn out; out.dress = dress; return out;
  }
  if (id == "parismodern") {
    PostwarDress postwar;
    postwar.attic = levels >= 5 ? jsMin(std::strtod(weighted<S>(r, POSTWAR_ODDS.attic).c_str(), nullptr), levels - 4) : 0;
    postwar.atticStep = POSTWAR_DIM.atticStep[0] + r() * (POSTWAR_DIM.atticStep[1] - POSTWAR_DIM.atticStep[0]);
    postwar.balconies = weighted<S>(r, POSTWAR_ODDS.balconies);
    postwar.frame = r() < POSTWAR_ODDS.frame;
    postwar.doorCanopy = r() < POSTWAR_ODDS.doorCanopy;
    postwar.door = pick(r, POSTWAR_DOORS);
    // (their own stream, so the draws above do not move)
    Rng r2 = rng(std::floor(r() * 1e9));
    postwar.tower = levels >= 4 && r2() < POSTWAR_ODDS.tower;
    postwar.coping = !postwar.frame && r2() < POSTWAR_ODDS.coping;
    postwar.glassRail = r2() < POSTWAR_ODDS.glassRail;
    postwar.inset = r2() < POSTWAR_ODDS.inset;
    S shops = weighted<S>(r, POSTWAR_ODDS.shops);
    Dress dress = NO_DRESS;
    dress.cap = "plain";
    dress.belts = r() < POSTWAR_ODDS.belts;
    dress.fins = postwar.balconies != "continuous" && r() < POSTWAR_ODDS.fins;
    dress.canopy = shops != "none" && r() < POSTWAR_ODDS.canopy;
    dress.shops = shops == "none" ? "none" : "all";
    GroundMix gm; gm.garages = r() < POSTWAR_ODDS.garage ? 1 : 0; gm.shops = shops; gm.entrance = "at_grade";
    dress.ground = gm;
    dress.garageTint = "#4a4c4e";
    dress.postwar = postwar;
    Drawn out; out.dress = dress;
    if (r() < POSTWAR_ODDS.plinth) out.groundPaint = "#b3ac9f";
    return out;
  }
  if (id == "bauhaus") {
    S cap = weighted<S>(r, Cap{{"plain", 50}, {"overhang", 25}, {"panel", levels <= 2 ? 25 : 8}});
    Dress dress = NO_DRESS;
    dress.cap = cap;
    dress.parapet = cap == "plain" && r() < 0.35 ? 0.4 + r() * 0.6 : 0;
    dress.belts = levels >= 2 && r() < 0.3;
    dress.canopy = r() < 0.5;
    dress.fins = levels >= 2 && r() < 0.2;
    dress.balconies = levels >= 3 && r() < 0.25;
    dress.panel = 0.4 + r() * 0.3;
    dress.shops = weighted<S>(r, W{{"all", 35}, {"one", 30}, {"none", 35}});
    // (no painted base: a modern block's ground storey is a glazed front)
    Drawn out; out.dress = dress; return out;
  }
  return std::nullopt;
}

// facade.ts:724
/** A labelled Paris modern front's lobby, roofline and balconies. Returns the `Partial<Dress>` as a JSON object (see applyDressPatch). */
inline Json toJson(const PostwarDress& p);
inline Json toJson(const GroundMix& g);
inline Json labelPostwar(double seed, bool office, const std::optional<std::string>& balconies = std::nullopt) {
  Rng r = rng(jsXor(seed, 0x9e3779b));
  std::string kind;
  if (office) kind = "none";
  else if (balconies && (*balconies == "continuous" || *balconies == "alternate" || *balconies == "rails" || *balconies == "pairs" || *balconies == "none")) kind = *balconies;
  else kind = weighted<std::string>(r, POSTWAR_ODDS.balconies);
  PostwarDress postwar; postwar.attic = 0; postwar.atticStep = 0; postwar.balconies = kind; postwar.frame = false; postwar.doorCanopy = true;
  postwar.door = pick(r, POSTWAR_DOORS);
  postwar.tower = !office && r() < POSTWAR_ODDS.tower;
  postwar.coping = true;
  postwar.glassRail = r() < POSTWAR_ODDS.glassRail;
  postwar.inset = r() < POSTWAR_ODDS.inset;
  GroundMix gm; gm.garages = 0; gm.shops = office ? "one" : "several"; gm.entrance = "at_grade";
  Json out = Json::object();
  out.set("postwar", toJson(postwar)); out.set("canopy", Json(false)); out.set("shops", Json("all")); out.set("ground", toJson(gm));
  return out;
}

// facade.ts:736  A palette from a list, by weight where the list gives weights. One draw from `r` either way.
inline Palette pickPalette(Rng& r, const std::vector<Palette>& list) {
  bool any = false;
  for (auto& p : list) if (p.weight) any = true;
  if (!any) return pick(r, list);
  std::vector<std::pair<int, double>> xs;
  for (size_t i = 0; i < list.size(); i++) xs.push_back({(int)i, list[i].weight ? *list[i].weight : 1.0});
  return list[(size_t)weighted<int>(r, xs)];
}

// facade.ts:742  The palette `planFacade` gives building `seed` from this list.
inline Palette paletteFor(double seed, const std::vector<Palette>& list) { Rng r = rng(seed); return pickPalette(r, list); }

// facade.ts:753
TUNE(double, MIN_BAY, 1.3);

// facade.ts:764
struct CityStyle { StyleId id; double weight; };
struct StyleTags { std::optional<double> levels; std::optional<std::string> material, building; std::optional<double> height; };
/** Decide what a building is, from what OSM said about it plus the city's own character. */
inline StyleId chooseStyle(const StyleTags& tags, const std::vector<CityStyle>& cityStyles, double seed) {
  Rng r = rng(jsXor(seed, 0x5f356495));
  std::optional<double> levels = tags.levels;
  if (!levels && tags.height && jsTruthy(*tags.height)) levels = jsMax(1, jsRound(*tags.height / 3.5));

  const auto& home = tags.building;
  if (levels && *levels >= 9 && home &&
      (*home == "apartments" || *home == "residential" || *home == "dormitory" || *home == "hotel")) {
    for (auto& c : cityStyles) if (c.id == "towerblock") return "towerblock";
  }

  // Height decides before anything else
  if (levels && *levels >= 12) {
    const CityStyle *cs = nullptr, *sk = nullptr;
    for (auto& c : cityStyles) { if (!cs && c.id == "chicago") cs = &c; if (!sk && c.id == "skyscraper") sk = &c; }
    if (cs && *levels <= 20 && !(tags.material && *tags.material == "glass")) {
      return r() * (cs->weight + (sk ? sk->weight : 0)) < cs->weight ? "chicago" : "skyscraper";
    }
    return "skyscraper";
  }

  // A tagged material is a fact about the building, not a guess about the neighbourhood.
  const auto& m = tags.material;
  double lv = levels ? *levels : 0;
  if (m && *m == "brick") return "brick";
  if (m && *m == "glass" && lv >= 4) return "skyscraper";
  if (m && *m == "concrete" && lv >= 4) return "brutalist";

  // Otherwise: the city's own mix, with styles that cannot accommodate this height filtered out.
  std::vector<CityStyle> feasible;
  for (auto& c : cityStyles) {
    bool ok;
    if (!levels) ok = c.id != "skyscraper";
    else { const auto& lh = style(c.id).levels; ok = *levels >= lh[0] - 1 && *levels <= lh[1] + 2; }
    if (ok) feasible.push_back(c);
  }
  std::vector<CityStyle> pool = feasible;
  if (pool.empty()) for (auto& c : cityStyles) if (c.id != "skyscraper") pool.push_back(c);
  if (pool.empty()) return "brick";

  double total = 0;
  for (auto& c : pool) total += c.weight;
  double x = r() * total;
  for (auto& c : pool) { x -= c.weight; if (x <= 0) return c.id; }
  return pool.back().id;
}

// ---------------------------------------------------------------- Dress partials (look.dress) and JSON
inline PostwarDress postwarFromJson(const Json& j) {
  PostwarDress p;
  p.attic = j["attic"].num(); p.atticStep = j["atticStep"].num(); p.balconies = j["balconies"].s;
  p.frame = j["frame"].type == Json::Bool && j["frame"].b; p.doorCanopy = j["doorCanopy"].type == Json::Bool && j["doorCanopy"].b; p.door = j["door"].s;
  p.tower = optBool(j, "tower"); p.coping = optBool(j, "coping"); p.glassRail = optBool(j, "glassRail"); p.inset = optBool(j, "inset");
  return p;
}
inline ParisDress parisFromJson(const Json& j) {
  ParisDress p;
  p.balconies = numVec(j["balconies"]); p.centre = numVec(j["centre"]); p.railings = j["railings"].s; p.hoods = numVec(j["hoods"]);
  auto b = [&](const char* k) { return j[k].type == Json::Bool && j[k].b; };
  p.deep = b("deep"); p.consoles = b("consoles"); p.surrounds = b("surrounds"); p.modillions = b("modillions"); p.door = j["door"].s;
  p.plants = j["plants"].num(); p.rustic = j["rustic"].num(); p.oriel = b("oriel"); p.single = numVec(j["single"]);
  p.pediments = optStr(j, "pediments"); p.keystones = optBool(j, "keystones"); p.bandeaux = optBool(j, "bandeaux"); p.quoins = optBool(j, "quoins");
  p.alleges = optBool(j, "alleges"); p.stoneNoble = optBool(j, "stoneNoble");
  return p;
}
inline GroundMix groundMixFromJson(const Json& j) {
  GroundMix g; g.garages = j["garages"].num(); g.shops = j["shops"].s; g.entrance = j["entrance"].s; g.arched = optBool(j, "arched");
  return g;
}
/** `{...dress, ...patch}`: a patch's defined keys override */
inline void applyDressPatch(Dress& d, const Json& p) {
  if (auto v = optStr(p, "cap")) d.cap = *v;
  if (auto v = optNum(p, "parapet")) d.parapet = *v;
  if (auto v = optBool(p, "piers")) d.piers = *v;
  if (auto v = optBool(p, "belts")) d.belts = *v;
  if (auto v = optBool(p, "base")) d.base = *v;
  if (auto v = optBool(p, "canopy")) d.canopy = *v;
  if (auto v = optBool(p, "fireEscape")) d.fireEscape = *v;
  if (auto v = optBool(p, "fins")) d.fins = *v;
  if (auto v = optBool(p, "balconies")) d.balconies = *v;
  if (auto v = optNum(p, "panel")) d.panel = *v;
  if (auto v = optStr(p, "shops")) d.shops = *v;
  if (auto v = optBool(p, "bays")) d.bays = *v;
  if (auto v = optBool(p, "blocks")) d.blocks = *v;
  if (const Json* g = p.find("ground")) if (g->type == Json::Obj) d.ground = groundMixFromJson(*g);
  if (auto v = optNum(p, "bayStacks")) d.bayStacks = v;
  if (auto v = optBool(p, "gable")) d.gable = v;
  if (auto v = optStr(p, "bayShape")) d.bayShape = v;
  if (auto v = optStr(p, "victorian")) d.victorian = v;
  if (auto v = optStr(p, "balconyKind")) d.balconyKind = v;
  if (auto v = optBool(p, "blank")) d.blank = v;
  if (auto v = optStr(p, "garageTint")) d.garageTint = v;
  if (auto v = optStr(p, "glassTint")) d.glassTint = v;
  if (auto v = optStr(p, "ornament")) d.ornament = v;
  if (auto v = optStr(p, "shopGlass")) d.shopGlass = v;
  if (auto v = optBool(p, "fascia")) d.fascia = v;
  if (auto v = optBool(p, "docks")) d.docks = v;
  if (auto v = optStr(p, "bayTint")) d.bayTint = v;
  if (auto v = optBool(p, "mural")) d.mural = v;
  if (auto v = optBool(p, "decks")) d.decks = v;
  if (auto v = optBool(p, "solid")) d.solid = v;
  if (const Json* g = p.find("paris")) if (g->type == Json::Obj) d.paris = parisFromJson(*g);
  if (const Json* g = p.find("postwar")) if (g->type == Json::Obj) d.postwar = postwarFromJson(*g);
}
/** `{...palette, ...patch}` */
inline void applyPalettePatch(Palette& p, const Json& j) {
  if (auto v = optStr(j, "wall")) p.wall = *v;
  if (auto v = optStr(j, "trim")) p.trim = *v;
  if (auto v = optStr(j, "roof")) p.roof = *v;
  if (auto v = optStr(j, "accent")) p.accent = *v;
  if (auto v = optStr(j, "ground")) p.ground = v;
  if (auto v = optNum(j, "weight")) p.weight = v;
  if (auto v = optStr(j, "glass")) p.glass = v;
}

// facade.ts:829
/**
 * The building-wide half of the plan: how tall each storey is and where the bands fall. `palettes` null = undefined; `look` null = none.
 */
inline FacadePlan planFacade(const StyleId& styleId, double seed, const Osm& osm, const std::vector<Palette>* palettes = nullptr, const Look* look = nullptr) {
  const Style& st = style(styleId);
  Rng r = rng(seed);
  Palette palette = pickPalette(r, palettes && !palettes->empty() ? *palettes : st.palettes);
  // (a Haussmann front's stone, a shade of its own; its own stream, so nothing else moves)
  if (styleId == "haussmann") { Rng rs = rng(jsXor(seed, 0xc4ea3)); palette = shadeCream(palette, rs); }
  if (look && look->palette) applyPalettePatch(palette, *look->palette);

  double levels;
  {
    double lv;
    if (osm.levels) lv = *osm.levels;
    else if (osm.height && jsTruthy(*osm.height)) lv = *osm.height / between(r, st.levelHeight);
    else lv = between(r, st.levels);
    levels = jsMax(1, jsRound(lv));
  }
  double groundH = between(r, st.groundHeight);
  double levelH = between(r, st.levelHeight);
  double base = osm.minHeight ? *osm.minHeight : 0;
  /* A part that starts well above the street has no street-level storey: it is the top of a tower. */
  bool aloft = base > 2.5;

  auto lay = [&](double n) {
    std::vector<Storey> out;
    double y = base;
    for (double i = 0; i < n; i++) {
      bool isTop = i == n - 1 && n > 2;
      bool ground = i == 0 && !aloft;
      double h = ground ? groundH : isTop && st.top != "crown" ? levelH * 0.88 : levelH;
      out.push_back({y, y + h, ground ? "ground" : isTop ? "top" : "mid", i});
      y += h;
    }
    return out;
  };
  std::vector<Storey> storeys = lay(levels);
  /* And exactly as tall as OSM says, when it says. */
  std::optional<double> target;
  if (osm.height) target = *osm.height - base;
  // (a raised part is fitted down to a slab)
  if (target && (*target > 1 || (aloft && *target > 0.3))) {
    double extent = storeys.back().y1 - base;
    double k = *target / extent;
    // (a monumental building — a church — keeps its few tall storeys however far they stretch)
    if ((k < 0.75 || k > 1.35) && !osm.stretch) {
      levels = jsMax(1, jsRound((*target - (aloft ? 0 : groundH - levelH)) / levelH));
      storeys = lay(levels);
      extent = storeys.back().y1 - base;
      k = *target / extent;
    }
    for (auto& s2 : storeys) { double y0 = base + (s2.y0 - base) * k, y1 = base + (s2.y1 - base) * k; s2.y0 = y0; s2.y1 = y1; }
  }
  double y = storeys.back().y1;

  // (its own stream, so the draws above stay as they were)
  /* THE GOVERNMENT'S HAUSSMANN: the same stone and rhythm, its base heavily rusticated, no balcony, shutter or shopfront. */
  std::optional<Drawn> drawn;
  if (osm.noShops) {
    if (styleId == "haussmann") {
      ParisDress p;
      p.balconies = {}; p.centre = {}; p.railings = "none"; p.hoods = {}; p.deep = false; p.consoles = false; p.surrounds = true;
      p.modillions = false; p.door = "#141516"; p.plants = 0; p.rustic = 2; p.oriel = false; p.single = {};
      Drawn dd; dd.dress = NO_DRESS; dd.dress.paris = p; drawn = dd;
    }
  } else {
    Rng rd = rng(jsXor(seed, 0x0d2e55));
    drawn = drawDress(styleId, rd, levels + (osm.attic ? 1 : 0));
  }
  // (a Haussmann front's balconies are its own: ParisDress)
  std::vector<double> balconyLevelsV;
  if (drawn && drawn->dress.paris) balconyLevelsV = drawn->dress.paris->balconies;
  else if (st.balcony) balconyLevelsV = st.balcony->levels;
  // (a label's answers win over the draws, and dress a style that has no dresser of its own)
  std::optional<Drawn> dressed;
  if (look && look->dress) {
    Drawn dd; dd.dress = drawn ? drawn->dress : NO_DRESS; applyDressPatch(dd.dress, *look->dress);
    if (drawn) dd.groundPaint = drawn->groundPaint;
    dressed = dd;
  } else dressed = drawn;
  bool lookGround = look && look->palette && truthy(optStr(*look->palette, "ground"));
  if (dressed && truthy(dressed->groundPaint) && !aloft && !lookGround) palette.ground = dressed->groundPaint;

  FacadePlan plan;
  plan.style = styleId;
  plan.palette = palette;
  plan.height = y;
  plan.levels = levels;
  plan.storeys = storeys;
  plan.bayWidth = between(r, st.bayWidth);
  plan.window.kind = st.window.kind;
  plan.window.widthFrac = between(r, st.window.widthFrac);
  plan.window.heightFrac = between(r, st.window.heightFrac);
  plan.window.sill = st.window.sill;
  plan.ground = (osm.noShops && st.ground == "shopfront") || (osm.tiny && (st.ground == "shopfront" || st.ground == "glazed" || st.ground == "recessed")) ? "plain" : st.ground;
  if (osm.noShops) plan.institution = true; plan.tiny = osm.tiny;
  // (the roof holds the mansard storey: the wall's top is its cornice, not a second row of dormers)
  plan.top = osm.attic && st.top == "mansard" ? "cornice" : st.top;
  plan.hasBalconyAt = [bl = balconyLevelsV](int level) { return includes(bl, (double)level); };
  if (truthy(palette.glass)) plan.glassTint = palette.glass;
  // (a raised part has no street front to dress — except a canopy, whose whole edge is its fascia: Dress.solid)
  if (dressed && (!aloft || (dressed->dress.solid && *dressed->dress.solid))) plan.dress = dressed->dress;
  return plan;
}

// facade.ts:950 (CornerShop above)
TUNE(double, CORNER_SHOP, 9);

// facade.ts:1415  a hex colour scaled toward black
inline std::string shadeHex(const std::string& hex, double k) {
  std::string out = "#";
  for (int i : {1, 3, 5}) out += hex2(jsRound(jsParseIntHex(hex.substr((size_t)i, 2)) * k));
  return out;
}

// facade.ts:1420  a Haussmann palette's wall and trim, a few per cent lighter or darker and warmer or whiter (planFacade)
inline Palette shadeCream(const Palette& p, Rng& r) {
  double k = 0.95 + r() * 0.08, warm = (r() - 0.5) * 0.06;
  auto shade = [&](const std::string& hex) {
    double c[3];
    int idx = 0;
    for (int i : {1, 3, 5}) c[idx++] = jsParseIntHex(hex.substr((size_t)i, 2)) / 255;
    double out[3] = {c[0] * k * (1 + warm), c[1] * k, c[2] * k * (1 - warm)};
    std::string s = "#";
    for (double v : out) s += hex2(jsRound(jsMax(0, jsMin(1, v)) * 255));
    return s;
  };
  Palette q = p;
  q.wall = shade(p.wall); q.trim = shade(p.trim);
  return q;
}

// ---------------------------------------------------------------- feature builders
inline Feature mkF(const char* kind, double y0, double y1, double depth, const std::string& colour) {
  Feature f; f.kind = kind; f.y0 = y0; f.y1 = y1; f.depth = depth; f.colour = colour; return f;
}
inline Feature mkFx(const char* kind, double y0, double y1, double depth, double x0, double x1, const std::string& colour) {
  Feature f = mkF(kind, y0, y1, depth, colour); f.x0 = x0; f.x1 = x1; return f;
}
/** plan.storeys[i] for a number i (undefined when not an index) */
inline const Storey* storeyAt(const FacadePlan& plan, double i) {
  if (!(i >= 0) || i != std::floor(i) || i >= (double)plan.storeys.size()) return nullptr;
  return &plan.storeys[(size_t)i];
}

// facade.ts:1585
inline void windowHoods(const FacadePlan& plan, std::vector<Feature>& features, double margin, double bayW, int bays, bool deep) {
  double winW = bayW * plan.window.widthFrac;
  for (auto& s : plan.storeys) {
    if (s.kind == "ground") continue;
    double y = s.y1 - (s.y1 - s.y0) * 0.14;
    for (int b = 0; b < bays; b++) {
      double x0 = margin + b * bayW + (bayW - winW) / 2;
      features.push_back(mkFx("cornice", y, y + 0.16, 0.16, x0 - 0.12, x0 + winW + 0.12, plan.palette.trim));
      if (deep) features.push_back(mkFx("cornice", y + 0.16, y + 0.26, 0.24, x0 - 0.2, x0 + winW + 0.2, plan.palette.trim));
    }
  }
}

// facade.ts:1604  A painted lady's ornament on its street front (Dress.victorian)
inline void dressVictorian(const FacadePlan& plan, const std::string& kind, std::vector<Feature>& features, double len, double margin,
                           double bayW, int bays) {
  const std::string& trim = plan.palette.trim;
  double h = plan.height;
  windowHoods(plan, features, margin, bayW, bays, kind == "italianate");
  if (kind != "queen_anne" && bays > 0) {
    // brackets in pairs under the top, deep on an Italianate
    bool big = kind == "italianate";
    features.push_back(mkF("cornice", h - (big ? 0.9 : 0.6), h - 0.25, big ? 0.7 : 0.45, trim));
    for (int b = 0; b <= bays; b++) {
      for (double dx : {-0.22, 0.22}) {
        double x = margin + b * bayW + dx;
        if (x < 0.1 || x > len - 0.1) continue;
        features.push_back(mkFx("bracket", h - (big ? 1.7 : 1.2), h - (big ? 0.9 : 0.6), big ? 0.6 : 0.4, x - 0.08, x + 0.08, trim));
      }
    }
  }
  if (kind == "stick") {
    for (double x : {0.12, len - 0.12}) features.push_back(mkFx("pilaster", 0, h, 0.08, x - 0.12, x + 0.12, trim));
  }
  if (kind == "queen_anne" && len >= 5 && plan.storeys.size() >= 2) {
    // the turret, on the corner away from the bay, from the first floor to above the roof
    double r = jsMin(1.6, len * 0.17);
    features.push_back(mkFx("turret", plan.storeys[1].y0, h + 0.8, r * 0.8, len - 2 * r - 0.1, len - 0.1, plan.palette.wall));
    features.push_back(mkF("cornice", h - 0.5, h - 0.2, 0.35, trim));
  }
}

// facade.ts:1431  A Haussmann street front's own parts (ParisDress)
inline void dressParis(const FacadePlan& plan, const ParisDress& p, std::vector<Feature>& features, double margin, double bayW, int bays) {
  const Style& st = style(plan.style);
  double winW = bayW * plan.window.widthFrac;
  const std::string& iron = plan.palette.accent;
  double top = (double)plan.storeys.size() - 1;
  for (auto& s : plan.storeys) {
    if (s.kind == "ground" || (s.index == top && plan.top == "mansard")) continue;
    double h = s.y1 - s.y0;
    // the iron rail across each French window of a storey without its own balcony, flush with the wall
    if (!plan.hasBalconyAt((int)s.index) && !includes(p.centre, s.index) && p.railings != "none") {
      for (int b = 0; b < bays; b++) {
        if (p.railings == "some" && std::fmod(b + s.index, 2.0) == 1) continue;
        double x0 = margin + b * bayW + (bayW - winW) / 2;
        features.push_back(mkFx("balcony", s.y0 + 0.04, s.y0 + 1.0, PARIS_DIM.railD, x0 - 0.04, x0 + winW + 0.04, iron));
      }
    }
    // a balcony across the middle bays (a third of the front, at least one bay)
    if (includes(p.centre, s.index) && bays >= 3) {
      double n = jsMax(1, jsRound(bays / 3.0)), b0 = std::floor((bays - n) / 2);
      features.push_back(mkFx("balcony", s.y0, s.y0 + 1.0, 0.5, margin + b0 * bayW + 0.1, margin + (b0 + n) * bayW - 0.1, iron));
    }
    // the hoods over the windows: a moulded cornice, two-tiered on the richer fronts
    if (includes(p.hoods, s.index)) {
      // (just over the window's head; bold enough to read from the street)
      double y = s.y1 - h * 0.13;
      for (int b = 0; b < bays; b++) {
        double x0 = margin + b * bayW + (bayW - winW) / 2;
        features.push_back(mkFx("cornice", y, y + 0.2, 0.2, x0 - 0.14, x0 + winW + 0.14, plan.palette.trim));
        if (p.deep) features.push_back(mkFx("cornice", y + 0.2, y + 0.34, 0.3, x0 - 0.24, x0 + winW + 0.24, plan.palette.trim));
      }
    }
  }
  // the moulded stone frame round each upper window, and a box of plants on some of the sills
  Rng pr = rng(jsXor(jsRound(margin * 1000 + bayW * 7919), plan.levels));
  for (auto& s : plan.storeys) {
    if (s.kind == "ground" || (s.index == top && plan.top == "mansard")) continue;
    double h = s.y1 - s.y0;
    double wy0 = s.y0 + h * 0.06, wy1 = s.y1 - h * 0.13;
    for (int b = 0; b < bays; b++) {
      double x0 = margin + b * bayW + (bayW - winW) / 2;
      if (p.surrounds) {
        for (double x : {x0 - 0.13, x0 + winW}) features.push_back(mkFx("pilaster", wy0, wy1, 0.06, x, x + 0.13, plan.palette.trim));
        if (!includes(p.hoods, s.index)) features.push_back(mkFx("cornice", wy1, wy1 + 0.12, 0.07, x0 - 0.13, x0 + winW + 0.13, plan.palette.trim));
      }
      if (p.plants > 0 && pr() < p.plants) {
        // a low box on the sill and clumps of green over it, now and then in flower
        features.emplace_back(mkFx("cornice", s.y0 + 0.06, s.y0 + 0.24, 0.24, x0 + 0.06, x0 + winW - 0.06, "#5d4a3a")).flat = true;
        double n = 3 + std::floor(pr() * 2), w = (winW - 0.2) / n;
        for (double c = 0; c < n; c++) {
          double cx0 = x0 + 0.1 + c * w, ht = 0.18 + pr() * 0.22;
          std::string leaf;
          if (pr() < 0.22) leaf = pr() < 0.5 ? "#b2465a" : "#d9a13a";
          else leaf = pr() < 0.5 ? "#4f7a3a" : "#3d6a34";
          double depth = 0.2 + pr() * 0.08;
          features.emplace_back(mkFx("bracket", s.y0 + 0.24, s.y0 + 0.24 + ht, depth, cx0 + 0.02, cx0 + w - 0.02, leaf)).flat = true;
        }
      }
    }
  }
  // the rusticated lower storeys: a groove every 60 cm across the solid stone
  if (p.rustic > 0) {
    std::string groove = shadeHex(plan.palette.wall, 0.8);
    for (auto& s : plan.storeys) {
      if (s.index >= p.rustic) break;
      std::vector<std::pair<double, double>> spans;
      if (s.kind == "ground") { spans.push_back({0, margin}); spans.push_back({margin + bays * bayW, margin * 2 + bays * bayW}); }
      else {
        double x = 0;
        for (int b = 0; b < bays; b++) { double x0 = margin + b * bayW + (bayW - winW) / 2 - 0.14; spans.push_back({x, x0}); x = x0 + winW + 0.28; }
        spans.push_back({x, margin * 2 + bays * bayW});
      }
      for (double y = s.y0 + 0.6; y < s.y1 - 0.2; y += 0.6) {
        for (auto& sp : spans) if (sp.second - sp.first > 0.15) features.push_back(mkFx("cornice", y, y + 0.035, PARIS_DIM.grooveD, sp.first, sp.second, groove));
      }
    }
  }
  // a glazed bow window up the middle of the front, between the balcony floors
  double lo = jsMinVec(p.balconies), hi = jsMaxVec(p.balconies);
  if (p.oriel && bays >= 3 && hi - lo >= 2) {
    int bc = (int)std::floor(bays / 2.0);
    for (auto& s : plan.storeys) {
      if (s.index <= lo || s.index >= hi) continue;
      features.emplace_back(mkFx("bay", s.y0, s.y1, 0.65, margin + bc * bayW + 0.1, margin + (bc + 1) * bayW - 0.1, plan.palette.trim)).shape = "rounded";
    }
  }
  // a balcony of its own at each window, on a pair of consoles
  for (double si : p.single) {
    const Storey* s = storeyAt(plan, si);
    if (!s || plan.hasBalconyAt((int)si)) continue;
    for (int b = 0; b < bays; b++) {
      if (p.oriel && b == (int)std::floor(bays / 2.0)) continue;
      double x0 = margin + b * bayW + (bayW - winW) / 2;
      features.push_back(mkFx("balcony", s->y0, s->y0 + 1.0, 0.45, x0 - 0.2, x0 + winW + 0.2, plan.palette.accent));
      for (double x : {x0 - 0.1, x0 + winW + 0.1}) features.push_back(mkFx("bracket", s->y0 - 0.42, s->y0, 0.4, x - 0.09, x + 0.09, plan.palette.trim));
    }
  }
  const std::string& trim = plan.palette.trim;
  double noble = jsMinVec(p.balconies);
  double wallLen = margin * 2 + bays * bayW;
  for (auto& s : plan.storeys) {
    if (s.kind == "ground" || (s.index == top && plan.top == "mansard")) continue;
    double h = s.y1 - s.y0, head = s.y1 - h * 0.13;
    // the bandeau: a flat stone band across the wall at each floor line
    if (p.bandeaux && *p.bandeaux && s.index > 1) features.push_back(mkF("cornice", s.y0 - PARIS_DIM.bandH, s.y0, PARIS_DIM.bandD, trim));
    for (int b = 0; b < bays; b++) {
      double x0 = margin + b * bayW + (bayW - winW) / 2, cx = x0 + winW / 2;
      bool hooded = includes(p.hoods, s.index);
      // the pediment over the noble windows: stepped courses narrowing to a point (triangle) or a flat curve (segment)
      if (truthy(p.pediments) && s.index == noble) {
        bool tri = *p.pediments == "triangle" || (*p.pediments == "alternate" && b % 2 == 0);
        double base = head + (hooded ? (p.deep ? 0.34 : 0.2) : 0.12), n = PARIS_DIM.pedSteps, half = winW / 2 + PARIS_DIM.pedOver;
        for (double k = 0; k < n; k++) {
          double t = (k + 1) / n, w = tri ? half * (1 - t * 0.85) : half * std::sqrt(1 - t * t * 0.7);
          double dy = PARIS_DIM.pedRise / n;
          features.push_back(mkFx("cornice", base + k * dy, base + (k + 1) * dy, 0.12, cx - w, cx + w, trim));
        }
      } else if (p.keystones && *p.keystones && !hooded) {
        // the keystone (now and then a mascaron) at the window head
        features.push_back(mkFx("bracket", head - 0.08, head - 0.08 + PARIS_DIM.keyH, 0.1, cx - PARIS_DIM.keyW / 2, cx + PARIS_DIM.keyW / 2, trim));
      }
      // the allège: a carved panel in the stone under the noble window, below the balcony line
      if (p.alleges && *p.alleges && s.index == noble + 1 && !plan.hasBalconyAt((int)s.index) && !includes(p.single, s.index)) {
        features.push_back(mkFx("panel", s.y0 - PARIS_DIM.bandH - 0.02 - PARIS_DIM.allegeH, s.y0 - PARIS_DIM.bandH - 0.02, 0.04, x0 + 0.05, x0 + winW - 0.05, trim));
      }
    }
  }
  // the quoins: alternating long and short blocks up the wall's two ends, above the shops
  if (p.quoins && *p.quoins && plan.storeys.size() > 2) {
    double y0 = plan.storeys[1].y0, y1 = plan.storeys[(size_t)top].y0;
    int i = 0;
    for (double y = y0; y + PARIS_DIM.quoinH <= y1; y += PARIS_DIM.quoinH + 0.04, i++) {
      double w = i % 2 ? PARIS_DIM.quoinW * 0.6 : PARIS_DIM.quoinW;
      double ac[2][2] = {{0, w}, {wallLen - w, wallLen}};
      for (auto& pr2 : ac) features.push_back(mkFx("pilaster", y, y + PARIS_DIM.quoinH, PARIS_DIM.quoinD, pr2[0], pr2[1], trim));
    }
  }
  // the small consoles under the main cornice, every metre
  if (p.modillions) {
    double y = plan.height - style(plan.style).cornice.height;
    double n = std::floor((bays * bayW) / 1.0);
    for (double i = 0; i <= n; i++) {
      double x = margin + (i * bays * bayW) / jsMax(1, n);
      features.push_back(mkFx("bracket", y - 0.28, y, 0.32, x - 0.07, x + 0.07, plan.palette.trim));
    }
  }
  // the consoles under the first balcony: a carved bracket at every pier, carrying the slab
  double first = jsMinVec(p.balconies);
  const Storey* s = storeyAt(plan, first);
  if (p.consoles && s && st.balcony) {
    for (int b = 0; b <= bays; b++) {
      double x = margin + b * bayW;
      features.push_back(mkFx("bracket", s->y0 - 0.5, s->y0, st.balcony->depth * 0.85, x - 0.13, x + 0.13, plan.palette.trim));
    }
  }
}

// facade.ts:1633  A Paris post-war street front's parts (PostwarDress); the set-back storeys are buildings.ts's.
inline void dressPostwar(const FacadePlan& plan, const PostwarDress& p, const Dress& d, std::vector<Feature>& features, double len, double margin,
                         double bayW, int bays, const Street& street) {
  const std::string& trim = plan.palette.trim;
  const std::string& wall = plan.palette.wall;
  const std::string iron = "#2b2d2f";
  const Storey* g = plan.storeys.empty() ? nullptr : &plan.storeys[0];
  std::vector<const Storey*> upper;
  for (auto& s : plan.storeys) if (s.kind != "ground") upper.push_back(&s);
  double win = plan.window.widthFrac * bayW;
  bool gr = p.glassRail && *p.glassRail;
  const std::string rail = gr ? POSTWAR_DIM.glass : iron;
  double slabD = gr ? POSTWAR_DIM.glassSlab : POSTWAR_DIM.slab;
  if (p.inset && *p.inset && g && bays >= 2) {
    // the set-back ground storey: a soffit under the first floor and piers out to the old line, every other bay
    features.push_back(mkFx("canopy", g->y1 - POSTWAR_DIM.soffit, g->y1, POSTWAR_DIM.insetD, 0, len, wall));
    for (int b = 0; b <= bays; b += 2) {
      double x = b == 0 ? POSTWAR_DIM.pierW / 2 : b >= bays ? len - POSTWAR_DIM.pierW / 2 : margin + b * bayW;
      features.push_back(mkFx("pilaster", 0, g->y1, POSTWAR_DIM.insetD, x - POSTWAR_DIM.pierW / 2, x + POSTWAR_DIM.pierW / 2, wall));
    }
  }
  for (const Storey* sp : upper) {
    const Storey& s = *sp;
    double k = s.index;
    if (p.balconies == "continuous" || (p.balconies == "alternate" && std::fmod(k, 2.0) == 0)) {
      Feature& f = features.emplace_back(mkFx("balcony", s.y0, s.y0 + 1, slabD, margin * 0.5, len - margin * 0.5, rail));
      f.glass = p.glassRail;
    } else if (p.balconies == "pairs") {
      for (double b = std::fmod(k, 2.0); b + 2 <= bays; b += 3) {
        Feature& f = features.emplace_back(mkFx("balcony", s.y0, s.y0 + 1, slabD * 0.9, margin + b * bayW + 0.15, margin + (b + 2) * bayW - 0.15, rail));
        f.glass = p.glassRail;
      }
    } else if (p.balconies == "rails") {
      // the garde-corps across each French window, a hand's breadth proud
      for (int b = 0; b < bays; b++) {
        double c = margin + (b + 0.5) * bayW;
        Feature& f = features.emplace_back(mkFx("balcony", s.y0 + 0.05, s.y0 + 1, POSTWAR_DIM.rail, c - win / 2 - 0.05, c + win / 2 + 0.05, rail));
        f.glass = p.glassRail;
      }
    }
  }
  if (p.frame && bays >= 3) {
    for (double x : {margin, len - margin}) {
      features.push_back(mkFx("pilaster", g->kind == "ground" ? g->y1 - 0.3 : 0, plan.height, POSTWAR_DIM.frameD, x - POSTWAR_DIM.frameW / 2,
                              x + POSTWAR_DIM.frameW / 2, trim));
    }
    features.push_back(mkF("cornice", plan.height - 0.35, plan.height + 0.05, POSTWAR_DIM.frameD, trim));
  }
  // the roofline: a coping band in the trim, a little proud
  if (p.coping && *p.coping && !p.frame) {
    features.push_back(mkF("cornice", plan.height - POSTWAR_DIM.coping, plan.height + 0.05, 0.12, trim));
  }
  // the mock tower: piers in the trim either side of the middle bay, rising past the roof, its windows left showing
  if (p.tower && *p.tower && bays >= 3) {
    int mid = (int)std::floor(bays / 2.0);
    double x0 = margin + mid * bayW, x1 = x0 + bayW, w = POSTWAR_DIM.towerW, top = plan.height + POSTWAR_DIM.towerRise;
    double ab[2][2] = {{x0 - w, x0 + 0.1}, {x1 - 0.1, x1 + w}};
    for (auto& e : ab) features.push_back(mkFx("pilaster", 0, top, POSTWAR_DIM.towerD, e[0], e[1], trim));
    features.push_back(mkFx("pilaster", plan.height - 0.1, top, POSTWAR_DIM.towerD, x0 - w, x1 + w, trim));
  }
  // the lobby door: a canopy over it, and its surround in the trim
  if (g->kind == "ground" && d.ground && bays > 0) {
    auto gb = groundBays(bays, *d.ground);
    int at = -1;
    for (size_t i = 0; i < gb.size(); i++) if (gb[i] == "door") { at = (int)i; break; }
    if (at >= 0) {
      double x0 = margin + at * bayW, x1 = x0 + bayW;
      if (p.doorCanopy) {
        double reach = jsMax(0.6, jsMin(POSTWAR_DIM.canopyD, (street.pavement ? *street.pavement : 9) - 0.3));
        features.push_back(mkFx("canopy", g->y1 - 0.75, g->y1 - 0.6, reach, x0 - 0.2, x1 + 0.2, p.door));
      }
      features.push_back(mkFx("pilaster", 0, g->y1 - 0.62, 0.08, x0 - 0.12, x0 + 0.08, wall == trim ? p.door : trim));
      features.push_back(mkFx("pilaster", 0, g->y1 - 0.62, 0.08, x1 - 0.08, x1 + 0.12, wall == trim ? p.door : trim));
    }
  }
}

// facade.ts:1288  A dressed building's ornament on one wall. Only the overhanging roof slab goes round every wall.
inline void dressWall(const FacadePlan& plan, const Dress& d, std::vector<Feature>& features, double len, double margin, double bayW, int bays,
                      const Street* street, /** (port) which bays are shops, where the places say so */ const std::vector<char>* shopAt) {
  double h = plan.height;
  const Storey& g = plan.storeys[0];
  bool shop = g.kind == "ground" && plan.storeys.size() > 1;
  const std::string& trim = plan.palette.trim;
  const std::string& wall = plan.palette.wall;
  if (d.cap == "overhang") {
    features.push_back(mkF("cornice", h - 0.05, h + 0.22, 0.9, trim));
  }
  if (!street) return;
  if (d.paris) dressParis(plan, *d.paris, features, margin, bayW, bays);
  if (d.postwar) dressPostwar(plan, *d.postwar, d, features, len, margin, bayW, bays, *street);
  double top = h + style(plan.style).cornice.height * 0.35 + d.parapet;

  if (d.cap == "corbel") {
    // three courses, each a brick further out than the one below, under the coping
    features.push_back(mkF("cornice", h - 1.0, h - 0.78, 0.08, wall));
    features.push_back(mkF("cornice", h - 0.78, h - 0.56, 0.16, wall));
    features.push_back(mkF("cornice", h - 0.56, h - 0.34, 0.24, wall));
  } else if (d.cap == "bracket" && bays > 0) {
    features.push_back(mkF("cornice", h - 0.8, h - 0.32, 0.55, trim));
    for (int b = 0; b <= bays; b++) {
      double x = margin + b * bayW;
      features.push_back(mkFx("bracket", h - 1.25, h - 0.8, 0.42, x - 0.12, x + 0.12, trim));
    }
  } else if (d.cap == "panel" && len >= 6) {
    double w = len * d.panel;
    double x0 = (len - w) / 2;
    double y1 = top + 0.7 + d.panel * 1.2;
    features.push_back(mkFx("panel", h - 0.3, y1, 0.06, x0, x0 + w, wall));
    features.push_back(mkFx("cornice", y1 - 0.12, y1 + 0.06, 0.16, x0 - 0.1, x0 + w + 0.1, trim));
  }

  if (shop && d.base) features.push_back(mkF("stringCourse", g.y1 - 0.12, g.y1 + 0.22, 0.22, trim));
  std::string shops = d.shops == "none" && street->main ? "one" : d.shops;
  if (shopAt) {
    const double reach = jsMax(0.6, jsMin(1.3, (street->pavement ? *street->pavement : 9) - 0.3)), y0 = jsMax(3.4, g.y1 - 0.3);
    for (int b = 0; shop && d.canopy && b < bays; b++) if ((*shopAt)[(size_t)b]) {
      int e = b; while (e + 1 < bays && (*shopAt)[(size_t)e + 1]) e++;
      features.push_back(mkFx("canopy", y0, y0 + 0.16, reach, margin + b * bayW, margin + (e + 1) * bayW, plan.palette.accent));
      b = e;
    }
  } else if (shop && d.canopy && bays > 0 && d.ground) {
    // over each run of a label's shop bays
    double reach = jsMax(0.6, jsMin(1.3, (street->pavement ? *street->pavement : 9) - 0.3));
    double y0 = jsMax(3.4, g.y1 - 0.3);
    auto mix = groundBays(bays, *d.ground);
    auto mixAt = [&](int i) -> const std::string& { static const std::string none; return i >= 0 && i < (int)mix.size() ? mix[i] : none; };
    for (int b = 0; b < bays; b++) {
      if (mixAt(b) != "shop" || mixAt(b - 1) == "shop") continue;
      int e = b;
      while (mixAt(e + 1) == "shop") e++;
      features.push_back(mkFx("canopy", y0, y0 + 0.16, reach, margin + b * bayW, margin + (e + 1) * bayW, plan.palette.accent));
    }
  } else if (shop && d.canopy && bays > 0 && shops != "none") {
    double reach = jsMax(0.6, jsMin(1.3, (street->pavement ? *street->pavement : 9) - 0.3));
    double y0 = jsMax(3.4, g.y1 - 0.3);
    // over the one shop's bays (planWall's `one0`), or the whole front
    int n = bays >= 4 ? 2 : 1;
    int b0 = shops == "one" ? (int)std::floor((bays - n) / 2.0) : 0;
    double x0 = shops == "one" ? margin + b0 * bayW : margin;
    double x1 = shops == "one" ? margin + (b0 + n) * bayW : len - margin;
    features.push_back(mkFx("canopy", y0, y0 + 0.16, reach, x0, x1, plan.palette.accent));
  }
  if (d.belts) {
    for (auto& s : plan.storeys) {
      if (s.index < 2) continue;
      features.push_back(mkF("slabBand", s.y0 - 0.12, s.y0 + 0.1, 0.1, trim));
    }
  }
  if (bays >= 2 && (d.piers || d.fins)) {
    for (int b = d.fins ? 1 : 0; b <= (d.fins ? bays - 1 : bays); b++) {
      double x = margin + b * bayW;
      double half = d.fins ? 0.07 : 0.28;
      features.push_back(mkFx("pilaster", shop ? g.y1 : 0, h - (d.cap == "corbel" ? 1.0 : 0.3), d.fins ? 0.38 : 0.14, x - half, x + half, d.fins ? trim : wall));
    }
  }
  const Style& sty = style(plan.style);
  if (d.fireEscape && !(plan.noFireEscape && *plan.noFireEscape) && !(sty.features && sty.features->fireEscape && *sty.features->fireEscape) && bays >= 3 && plan.storeys.size() >= 3) {
    int b0 = (int)std::floor((bays - 2) / 2.0);
    for (auto& s : plan.storeys) {
      if (s.index < 1) continue;
      features.push_back(mkFx("fireEscape", s.y0, s.y1, 0.9, margin + b0 * bayW, margin + (b0 + 2) * bayW, "#1d1d1f"));
    }
  }
  if (d.bayStacks) {
    // a label's count: one stack at the end of the front, as on a 25-foot lot; two or more spread across it, a bay wide
    // on a narrow front and two on a wide one
    int w = bays >= 5 ? 2 : 1;
    double n = jsMin(*d.bayStacks <= 1 ? *d.bayStacks : jsMax(2, std::floor((bays + 1) / 3.0)), std::floor((bays + 1) / (double)(w + 1)));
    for (double k = 0; k < n && plan.storeys.size() >= 2; k++) {
      double b0 = n == 1 ? 0 : jsRound((k * (bays - w)) / (n - 1));
      for (auto& s : plan.storeys) {
        if (s.kind == "ground") continue;
        Feature& f = features.emplace_back(mkFx("bay", s.y0, s.y1, 0.8, margin + b0 * bayW, margin + (b0 + w) * bayW, trim));
        if (d.bayShape) f.shape = d.bayShape;
        else if (d.victorian && *d.victorian == "stick") f.shape = "square";
        if (truthy(d.bayTint)) f.body = d.bayTint;
      }
      // …outlined at its edges in the trim colour, so a bay reads from straight in front, where its cheeks vanish
      double top2 = plan.storeys.back().y1, base = 0;
      for (auto& st2 : plan.storeys) if (st2.kind != "ground") { base = st2.y0; break; }
      for (double x : {margin + b0 * bayW, margin + (b0 + w) * bayW}) {
        features.push_back(mkFx("pilaster", base, top2, 0.86, x - 0.07, x + 0.07, trim));
      }
    }
  } else if (d.bays && bays >= 3 && plan.storeys.size() >= 2) {
    // over the two bays nearest one end, as on a 25-foot lot; on a wide front, in stacks of two bays with one between
    std::vector<double> starts;
    if (bays >= 6) { double cnt = std::floor((bays + 1) / 3.0); for (double k = 0; k < cnt; k++) starts.push_back(k * 3); }
    else starts = {0};
    for (double b0 : starts) {
      for (auto& s : plan.storeys) {
        if (s.kind == "ground") continue;
        features.push_back(mkFx("bay", s.y0, s.y1, 0.8, margin + b0 * bayW, margin + (b0 + 2) * bayW, trim));
      }
    }
  }
  if (d.balconies && bays >= 2) {
    for (auto& s : plan.storeys) {
      if (s.kind == "ground") continue;
      for (int b = 0; b < bays; b += 2) {
        // (a Mediterranean block's are wrought-iron balconettes, a step deep; so are a label's, in iron)
        bool iron = (d.balconyKind && *d.balconyKind == "balconettes") || (!truthy(d.balconyKind) && plan.style == "aptmed");
        features.push_back(mkFx("balcony", s.y0, s.y0 + 1.0, iron ? 0.4 : 1.0, margin + b * bayW + 0.1, margin + (b + 1) * bayW - 0.1,
                                iron ? "#232325" : truthy(d.balconyKind) ? plan.palette.trim : plan.palette.accent));
      }
    }
  }
  if (d.victorian) dressVictorian(plan, *d.victorian, features, len, margin, bayW, bays);
  // a richly ornamented front that is not a painted lady — an Edwardian's, a Beaux-Arts block's — wears the hoods too
  else if (d.ornament && *d.ornament == "rich") windowHoods(plan, features, margin, bayW, bays, false);
}

// facade.ts:953
/**
 * The per-wall half: fit whole bays into this wall's length and cut the cells. `street` nullptr = null.
 */
inline WallPlan planWall(const FacadePlan& plan, double wallLength, double seed, const Street* street = nullptr, Role role = Role{}) {
  const Style& st = style(plan.style);
  Rng r = rng(seed);
  WallPlan out;
  std::vector<Cell>& cells = out.cells;
  std::vector<Feature>& features = out.features;
  // the paintings this style draws with (`Style.art`)
  const StyleId art = artOf(plan.style);
  const StyleId groundArt = groundArtOf(plan.style);

  double minMargin = between(r, st.pier) * 0.9;
  double usable = wallLength - 2 * minMargin;
  int bays = (int)jsMax(0, jsRound(usable / plan.bayWidth));
  while (bays > 0 && usable / bays < MIN_BAY) bays--;
  if (FRONTS && role.foot && bays == 1 && usable > 3.55 && (plan.ground == "garage" || plan.ground == "stoop")) bays = 2;   // (port) a San Francisco house's door has a garage or a window beside it

  auto cell = [&](double x0, double x1, double y0, double y1, const std::string& element, double variant) {
    Cell c; c.x0 = x0; c.x1 = x1; c.y0 = y0; c.y1 = y1; c.element = element; c.variant = variant; return c;
  };

  if (bays == 0) {
    // Too narrow for a window: a blank return wall, which is a real thing on the side of a row house.
    for (auto& s : plan.storeys) cells.push_back(cell(0, wallLength, s.y0, s.y1, art + "/wall", 0));
    out.bays = 0;
    return out;
  }

  double bayW = usable / bays;
  double margin = (wallLength - bays * bayW) / 2;
  /* A porte cochère: the carriage door into the courtyard, on one wall in three of a Paris block. */
  const CornerShop* corner = street && street->corner ? &*street->corner : nullptr;
  // (port) the real shops of this wall: `mine` a bay one has (or an empty shop), `none` a bay that is not one
  std::vector<int> own;
  if (role.wish) { own = shop_wish::allot(*role.wish, bays, margin, bayW); }
  const bool grand = role.wish && street && !street->alley && room_slots::grand(plan.use, wallLength, plan.ground, plan.sf, (int)plan.storeys.size());   // (a mall, a department store, a theatre, an office's lobby: glass, no blank wall)
  const bool only = !grand && role.wish && (role.wish->only || (!role.wish->shops.empty() && plan.dress && plan.dress->shops != "all"));
  auto mine = [&](int b) -> bool { return b >= 0 && b < (int)own.size() && own[(size_t)b] != shop_wish::NOBODY; };
  auto none = [&](int b) -> bool { return only && !mine(b); };
  auto inCorner = [&](int b) -> bool {
    return corner && !none(b) && ((corner->atStart && margin + b * bayW < CORNER_SHOP) || (corner->atEnd && wallLength - (margin + (b + 1) * bayW) < CORNER_SHOP));
  };
  int carriage0 = -1;
  if ((plan.style == "haussmann" || plan.style == "marais") && bays >= 3) {
    Rng rc = rng(jsXor(seed, 0x0c0c4e));
    if (rc() < 1.0 / 3) carriage0 = (int)std::floor(bays / 2.0);
  }
  int carriageBay = carriage0 >= 0 && inCorner(carriage0) ? -1 : carriage0;
  if (carriageBay >= 0 && mine(carriageBay)) {  // (port: a shop is there, so the door is the free bay nearest)
    int at = -1; for (int b = 0; b < bays; b++) if (!mine(b) && !inCorner(b) && (at < 0 || std::abs(b - carriageBay) < std::abs(at - carriageBay))) at = b;
    carriageBay = at;
  }
  // a dressed building's shops (Dress.shops): on the street front only, and there all of it, or one shop of a bay or two in the middle, or none
  const Dress* d = plan.dress ? &*plan.dress : nullptr;
  int oneN = bays >= 4 ? 2 : 1;
  int one0 = (int)std::floor((bays - oneN) / 2.0);
  // (a shopping street's front always has its shop)
  std::string shops = d ? (d->shops == "none" && street && street->main ? "one" : d->shops) : "";
  // a cheap modern block's colour panels: a run of one or two bays in every three or four, on the street front
  Rng br = rng(jsXor(seed, 0xb10c));
  double period = 3 + std::floor(br() * 2), width = 1 + std::floor(br() * 2), off = std::floor(br() * period);
  auto blockBay = [&](int b) -> bool { return d && d->blocks && street != nullptr && std::fmod(b + off, period) < width; };
  // (never on an alley — a way a few metres between the walls is a passage, not a shopping street)
  auto shopBay = [&](int b) -> bool {
    if (mine(b) || grand) return true;
    return !none(b) && !(street && street->alley) &&
           (inCorner(b) || !d || (street != nullptr && (shops == "all" || (shops == "one" && b >= one0 && b < one0 + oneN))));
  };
  // a label's ground floor (Dress.ground): every bay of the street front named, from any style's painting
  bool labelled = d && (d->ground || d->bayStacks);
  Street emptyStreet;
  const Street* shown = street ? street : (labelled && role.face ? &emptyStreet : nullptr);
  bool hasMix = d && d->ground && shown != nullptr;
  std::vector<GroundBay> mix;
  if (hasMix) mix = groundBays(bays, *d->ground);
  if (hasMix && plan.tiny) for (auto& m : mix) if (m == "shop") m = "window";
  for (int b = 0; hasMix && role.wish && b < (int)mix.size(); b++) if (mine(b)) mix[(size_t)b] = "shop"; else if (none(b) && mix[(size_t)b] == "shop") mix[(size_t)b] = "window";
  // (port) the house's own door on its front, where the ground floor is windows and shops and has no carriage door: the free bay nearest a shop, or the middle one
  int doorBay = -1;
  if (!grand && role.wish && role.wish->only && role.front && !hasMix && carriageBay < 0 && plan.ground != "plain" && plan.storeys[0].kind == "ground") {
    const double aim = bays / 2.0 - 0.5;
    for (int b = 0; b < bays; b++) if (!mine(b) && (doorBay < 0 || std::fabs(b - aim) < std::fabs(doorBay - aim))) doorBay = b;
    if (doorBay >= 0) out.door = margin + (doorBay + 0.5) * bayW;
  }
  // (port) a San Francisco house's foot by rule: one garage and a door on the street front, windows elsewhere (sf_houses.hpp)
  std::vector<std::string> footOf;
  if (FRONTS && !grand && !hasMix && (plan.ground == "garage" || plan.ground == "stoop" || (plan.ground == "recessed" && plan.style == "sfapartment"))) {
    footOf = sf_houses::groundOf(role.up, bays, plan.style, plan.ground, seed, role.foot, street && !street->alley, bayW, !(street && street->pavement && *street->pavement < sf_houses::SFH_STOOP_PAVE) && plan.storeys[0].y1 >= sf_houses::SFH_STOOP_STOREY); doorBay = -1; out.door.reset();
    for (int b = 0; b < bays; b++) if (footOf[(size_t)b] == "door" && !mine(b)) out.door = margin + (b + 0.5) * bayW;
  }
  auto mixAt = [&](int i) -> const std::string& { static const std::string none; return i >= 0 && i < (int)mix.size() ? mix[i] : none; };

  for (auto& s : plan.storeys) {
    // The solid wall either side of the bays, at every storey, so the corners read as masonry.
    cells.push_back(cell(0, margin, s.y0, s.y1, art + "/wall", 0));
    cells.push_back(cell(wallLength - margin, wallLength, s.y0, s.y1, art + "/wall", 0));

    for (int b = 0; b < bays; b++) {
      double x0 = margin + b * bayW;
      double x1 = x0 + bayW;
      // The variant stream is seeded from the bay and storey, so the same bay is the same on every re-bake but its neighbour is not.
      Rng vr = rng(jsXor(jsXor(seed, b * 73856093.0), s.index * 19349663.0));
      /* …but not on a shop floor: there the paintings step through the set bay by bay from a seeded start. */
      bool shopGround = s.kind == "ground" && (hasMix ? mixAt(b) == "shop" : mine(b) || (plan.ground != "plain" && b != carriageBay && shopBay(b)));
      // (a label's garage is always the garage door)
      double variant;
      if (shopGround && inCorner(b)) variant = corner->variant;
      else if (shopGround) { Rng rs = rng(jsXor(seed, 0x5e11)); variant = std::fmod(rs() + b * 0.381966, 1.0); }
      else if (s.kind == "ground" && hasMix && mixAt(b) == "garage") variant = 0;
      else variant = vr();

      std::string element;
      if (s.kind == "ground" && mine(b))
        element = plan.ground == "shopfront" || plan.ground == "glazed" ? groundArt + "/" + plan.ground : groundElement("shop", art, groundArt, std::nullopt);
      else if (s.kind == "ground" && !footOf.empty()) { const std::string& k = footOf[(size_t)b]; element = k == "garage" ? groundElement(k, art, groundArt, std::nullopt) : k == "door" ? art + "/wall" : k == "window" ? art + "/window" : groundArt + "/" + k; }
      else if (s.kind == "ground" && b == doorBay) element = art + "/wall";
      else if (s.kind == "ground" && hasMix) element = mixAt(b) == "window" ? art + "/" + (d->blank && *d->blank ? "wall" : "window") : groundElement(mixAt(b), art, groundArt, d->shopGlass);
      else if ((s.kind != "ground" || (d && d->solid && *d->solid)) &&
               (((d && ((d->blank && *d->blank) || (d->decks && *d->decks))) && shown != nullptr) || (d && d->solid && *d->solid)))
        element = art + "/wall";
      else if (s.kind == "ground" && b == carriageBay) element = art + "/carriage";
      // ('plain': a ground floor of the style's own windows — a school's, where the style would have shops)
      else if (s.kind == "ground") element = plan.ground == "plain" || !shopBay(b) ? art + "/window" : groundArt + "/" + plan.ground;
      else if (s.kind == "top" && plan.top == "mansard") element = art + "/dormer";
      else element = art + "/window";

      std::optional<std::string> garageTint;
      if (s.kind == "ground" && hasMix && mixAt(b) == "garage") garageTint = d->garageTint;
      // (a mural: the ground floor's bays in bright bands)
      else if (s.kind == "ground" && d && d->mural && *d->mural && shown != nullptr && !mine(b)) garageTint = MURAL[b % MURAL.size()];
      // (an open deck: the dark of the car park behind)
      else if (s.kind != "ground" && d && d->decks && *d->decks && shown != nullptr) garageTint = "#2b2b2d";
      Cell c = cell(x0, x1, s.y0, s.y1, element, variant);
      if (blockBay(b) && s.kind != "ground") c.tint = plan.palette.accent;
      else if (truthy(garageTint)) c.tint = garageTint;
      cells.push_back(c);

      // A window sill is a small ledge, and a row of them is what catches the light on a street.
      if (s.kind != "ground" && st.window.sill > 0.1 && plan.style != "skyscraper" &&
          !(d && ((d->blank && *d->blank) || (d->decks && *d->decks)) && shown != nullptr) && !(d && d->solid && *d->solid)) {
        double winW = bayW * plan.window.widthFrac;
        double wx = x0 + (bayW - winW) / 2;
        features.push_back(mkFx("sill", s.y0 + (s.y1 - s.y0) * 0.02, s.y0 + (s.y1 - s.y0) * 0.06, 0.12, wx - 0.08, wx + winW + 0.08, plan.palette.trim));
      }
    }

    // Balconies: the continuous ones run the whole wall; the others sit on their own bay.
    // (a dressed Haussmann front's on its street walls only: the courtyard and the party walls are plain)
    if (plan.hasBalconyAt((int)s.index) && st.balcony && !(d && d->paris && shown == nullptr)) {
      if (st.balcony->continuous) {
        // (a stone balustrade on the étage noble of some Haussmann fronts)
        const std::string& col = (plan.dress && plan.dress->paris && plan.dress->paris->stoneNoble && *plan.dress->paris->stoneNoble && s.index == jsMinVec(plan.dress->paris->balconies))
                                     ? plan.palette.trim : plan.palette.accent;
        features.push_back(mkF("balcony", s.y0, s.y0 + 1.0, st.balcony->depth, col));
      } else {
        for (int b = 0; b < bays; b += 2) {
          features.push_back(mkFx("balcony", s.y0, s.y0 + 1.0, st.balcony->depth, margin + b * bayW, margin + (b + 1) * bayW, plan.palette.accent));
        }
      }
    }

    // Brutalism leaves the floor slab showing; it is the whole look.
    if (st.slabBands && *st.slabBands && s.kind != "ground") {
      features.push_back(mkF("slabBand", s.y0 - 0.25, s.y0 + 0.25, 0.35, plan.palette.trim));
    }
  }

  /* …and its SHOPS framed in paint: each run of shop bays on the street front a painted pier at each end and a band across the top. */
  if (d && d->paris && shown != nullptr && plan.storeys[0].kind == "ground" && !role.wish) {
    const Storey& g = plan.storeys[0];
    Rng sr = rng(jsXor(seed, 0x5409f));
    static const std::vector<std::string> SHOP{"#1f2a44", "#1f2a44", "#5a1f22", "#24382d", "#24382d", "#141516", "#2e3f52", "#6b2232"};
    std::vector<std::pair<double, double>> shopsAll;
    for (auto& c : cells) if (c.y0 <= g.y0 + 0.01 && c.element.size() >= 10 && c.element.compare(c.element.size() - 10, 10, "/shopfront") == 0) shopsAll.push_back({c.x0, c.x1});
    std::stable_sort(shopsAll.begin(), shopsAll.end(), [](const std::pair<double, double>& a, const std::pair<double, double>& b) { return a.first - b.first < 0; });
    // the corner shop's bays have the one fascia, painted right across them and on round the corner; a pier where it ends
    std::vector<std::pair<bool, bool>> cornerEnds;  // (isStart, on)
    if (corner) { cornerEnds.push_back({true, corner->atStart}); cornerEnds.push_back({false, corner->atEnd}); }
    auto isCorner = [&](const std::pair<double, double>& rr) -> bool {
      return corner && ((corner->atStart && rr.first < CORNER_SHOP) || (corner->atEnd && wallLength - rr.second < CORNER_SHOP));
    };
    for (auto& ce : cornerEnds) {
      bool start = ce.first;
      if (!ce.second) continue;
      std::vector<std::pair<double, double>> run;
      for (auto& rr : shopsAll) if (start ? rr.first < CORNER_SHOP : wallLength - rr.second < CORNER_SHOP) run.push_back(rr);
      if (run.empty()) continue;
      // (from the wall's very end, so the band meets its neighbour's at the corner)
      double x0 = start ? 0 : run[0].first;
      double x1 = start ? run.back().second : wallLength;
      double top = g.y1 - 0.1;
      features.emplace_back(mkFx("panel", top - 0.85, top - 0.02, 0.12, x0, x1, corner->paint)).flat = true;
      features.emplace_back(mkFx("panel", top - 0.1, top, 0.16, x0, x1, shadeHex(corner->paint, 1.35))).flat = true;
      double pier = start ? x1 - 0.22 : x0;
      features.emplace_back(mkFx("pilaster", 0.05, top - 0.04, 0.08, pier, pier + 0.22, corner->paint)).flat = true;
    }
    std::vector<std::pair<double, double>> shopsAt;
    for (auto& rr : shopsAll) if (!isCorner(rr)) shopsAt.push_back(rr);
    for (size_t i = 0; i < shopsAt.size();) {
      size_t j = i;
      while (j + 1 < shopsAt.size() && std::fabs(shopsAt[j + 1].first - shopsAt[j].second) < 0.05 && j - i < 2) j++;
      double x0 = shopsAt[i].first, x1 = shopsAt[j].second;
      i = j + 1;
      // (uncommon, not the rule: one run in four; the rest keep the stone)
      if (sr() >= 0.25) continue;
      const std::string paint = SHOP[(size_t)std::floor(sr() * SHOP.size())];
      double top = g.y1 - 0.15;
      for (double x : {x0, x1 - 0.22}) features.emplace_back(mkFx("pilaster", 0.05, top - 0.02, 0.07, x, x + 0.22, paint)).flat = true;
      if (sr() < 0.04) {
        double w = (x1 - x0) / 3;
        const char* cols[3] = {"#1d7a3a", "#f2f0ea", "#b8262c"};
        for (int k = 0; k < 3; k++) features.emplace_back(mkFx("panel", top - 0.3, top, 0.11, x0 + k * w, x0 + (k + 1) * w, cols[k])).flat = true;
      } else features.emplace_back(mkFx("panel", top - 0.3, top, 0.11, x0, x1, paint)).flat = true;
    }
  }
  // a Haussmann front's carriage door in its own paint (ParisDress.door): navy, green, oxblood, black — the street's colour
  if (d && d->paris && carriageBay >= 0 && shown != nullptr && plan.storeys[0].kind == "ground") {
    const Storey& g = plan.storeys[0];
    double x0 = margin + carriageBay * bayW;
    double dx0 = x0 + 0.35, dx1 = x0 + bayW - 0.35, dy1 = jsMin(g.y1 - 0.9, 3.9), mid = (dx0 + dx1) / 2;
    const std::string& door = d->paris->door;
    std::string line = shadeHex(door, 0.55);
    out.porte = WallPlan::Porte{dx0, dx1, dy1};
    // two leaves, a rail across them at a third, the meeting stile down the middle, in a stone frame
    features.emplace_back(mkFx("panel", 0.05, dy1, 0.04, dx0, dx1, door)).flat = true;
    features.emplace_back(mkFx("panel", 0.05, dy1 - 0.02, 0.075, mid - 0.03, mid + 0.03, line)).flat = true;
    features.emplace_back(mkFx("panel", dy1 * 0.36, dy1 * 0.36 + 0.06, 0.105, dx0 + 0.08, dx1 - 0.08, line)).flat = true;
    for (double x : {dx0 - 0.16, dx1}) features.push_back(mkFx("pilaster", 0, dy1 + 0.1, 0.08, x, x + 0.16, plan.palette.trim));
  }
  // a parking garage's spandrels: a solid band at every floor line, the open deck between
  if (d && d->decks && *d->decks && shown != nullptr) {
    for (auto& s : plan.storeys) {
      if (s.kind == "ground") continue;
      features.push_back(mkF("slabBand", s.y0 - 0.1, s.y0 + 1.05, 0.18, plan.palette.wall));
    }
  }
  // a label's fascia over each run of shops, and its loading docks along the garage bays
  if (hasMix && plan.storeys[0].kind == "ground") {
    double gy = plan.storeys[0].y1;
    // a light garage door is drawn as a door, not tinted
    bool light = d->garageTint && luminance(*d->garageTint) > 0.5;
    for (int b = 0; b < bays && light; b++) {
      if (mixAt(b) != "garage") continue;
      double x0 = margin + b * bayW + 0.22, x1 = margin + (b + 1) * bayW - 0.22, top = jsMin(2.5, gy * 0.78);
      features.push_back(mkFx("cornice", 0.02, top, 0.05, x0, x1, *d->garageTint));
      for (int k = 1; k < 4; k++) {
        double y = (top * k) / 4;
        features.push_back(mkFx("cornice", y - 0.03, y + 0.03, 0.09, x0, x1, "#8d8b86"));
      }
    }
    for (int b = 0; b < bays; b++) {
      if (d->fascia && *d->fascia && !role.wish && mixAt(b) == "shop" && mixAt(b - 1) != "shop") {
        int e = b;
        while (mixAt(e + 1) == "shop") e++;
        features.push_back(mkFx("panel", gy - 0.75, gy - 0.05, 0.12, margin + b * bayW, margin + (e + 1) * bayW, plan.palette.accent));
      }
      if (d->docks && *d->docks && mixAt(b) == "garage") {
        features.push_back(mkFx("cornice", 0, 1.15, 1.6, margin + b * bayW, margin + (b + 1) * bayW, "#8a8782"));
      }
    }
  }
  // a label's stoop: a flight of steps up to the door, out over the pavement
  if (hasMix && plan.storeys[0].kind == "ground") {
    for (int b = 0; b < (int)mix.size(); b++) {
      if (mix[b] != "stoop") continue;
      double top = jsMin(1.8, plan.storeys[0].y1 * 0.45);
      for (int i = 0; i < 5; i++) {
        features.push_back(mkFx("cornice", 0, top * (i + 1) / 5, 1.9 * (1 - i / 5.0), margin + b * bayW + 0.08, margin + (b + 1) * bayW - 0.08, plan.palette.trim));
      }
    }
  }

  /* A New York tenement's fire escape: an iron balcony on every storey from the second up, across the centre two bays. */
  // (not on a hospital, a school, a church)
  if (st.features && st.features->fireEscape && *st.features->fireEscape && (!(plan.dress) || d->fireEscape) && !(plan.noFireEscape && *plan.noFireEscape) &&
      role.face && !(plan.institution && *plan.institution) && bays >= 3 && plan.storeys.size() >= 3) {
    int b0 = (int)std::floor((bays - 2) / 2.0);
    double fx0 = margin + b0 * bayW;
    double fx1 = fx0 + 2 * bayW;
    for (auto& s : plan.storeys) {
      if (s.index < 1) continue;
      features.push_back(mkFx("fireEscape", s.y0, s.y1, 0.9, fx0, fx1, "#1d1d1f"));
    }
  }

  /* San Francisco's bay windows: a three-sided bay through every storey of the STREET wall; and the apartment block's, in stacks. */
  // (a label's count of stacks replaces the style's bays: Dress.bayStacks, drawn in dressWall)
  bool ownBays = !(plan.dress && plan.dress->bayStacks);
  bool instit = plan.institution && *plan.institution;
  bool nfe = plan.noFireEscape && *plan.noFireEscape;
  Style::BayWindows bw = st.features ? st.features->bayWindows : Style::BayWindows::Unset;
  if (ownBays && bw == Style::BayWindows::Stacks && role.face && !instit && bays >= 4 && plan.storeys.size() >= 3) {
    double esc = (st.features->fireEscape && *st.features->fireEscape) && !nfe && bays >= 3 ? std::floor((bays - 2) / 2.0) : -99;
    for (int b = 0; b + 2 <= bays; b += 3) {
      if (b <= esc + 1 && b + 2 > esc) continue;  // not across the fire escape
      for (auto& s : plan.storeys) {
        if (s.kind == "ground") continue;
        features.push_back(mkFx("bay", s.y0, s.y1, 0.8, margin + b * bayW, margin + (b + 2) * bayW, plan.palette.trim));
      }
    }
  }
  if (ownBays && bw == Style::BayWindows::True && role.front && wallLength <= 9.5 && bays >= 2) {
    int n = bays >= 3 ? 2 : 1;
    for (auto& s : plan.storeys) {
      features.push_back(mkFx("bay", s.y0 + (s.kind == "ground" ? 0.4 : 0), s.y1, 0.9, margin, margin + n * bayW, plan.palette.trim));
    }
  }

  // A string course is the horizontal band that separates the ground floor from the rest.
  if (st.stringCourse && plan.storeys.size() > 1) {
    double y = plan.storeys[0].y1;
    features.push_back(mkF("stringCourse", y - 0.22, y + 0.1, 0.2, plan.palette.trim));
  }

  if (st.pilasters && *st.pilasters) {
    for (int b = 0; b <= bays; b++) {
      double x = margin + b * bayW;
      features.push_back(mkFx("pilaster", plan.storeys[0].y1, plan.height, 0.22, x - 0.18, x + 0.18, plan.palette.trim));
    }
  }

  // Everything is closed off at the top, but by what depends on the style.
  // (a dressed building's parapet may stand higher, and then it is a wall with a back to it: `parapet` draws one)
  double rise = plan.dress ? plan.dress->parapet : 0;
  if (!(plan.dress && plan.dress->cap == "overhang")) {
    features.push_back(mkF(plan.top == "parapet" || rise > 0 ? "parapet" : "cornice", plan.height - st.cornice.height,
                           plan.height + st.cornice.height * 0.35 + rise, st.cornice.depth, rise > 0 ? plan.palette.wall : plan.palette.trim));
    // a raised parapet is more wall, in the wall's colour, with the coping along its top
    if (rise > 0) {
      double top = plan.height + st.cornice.height * 0.35 + rise;
      features.push_back(mkF("cornice", top - 0.14, top + 0.04, st.cornice.depth + 0.06, plan.palette.trim));
    }
  }
  std::vector<char> shopAt;
  if (role.wish) for (int b = 0; b < bays; b++) shopAt.push_back(hasMix ? mixAt(b) == "shop" : mine(b) || (plan.ground != "plain" && b != carriageBay && shopBay(b)));
  if (role.wish && plan.storeys[0].kind == "ground" && plan.storeys[0].y0 < 0.5) {
    std::vector<char> guess = shopAt; if (grand || (!hasMix && plan.ground != "shopfront")) guess.assign((size_t)bays, 0);   // (a lobby's glass is no shop)
    out.spans = shop_wish::spansOf(*role.wish, own, guess, margin, bayW);
    shopAt.assign((size_t)bays, 0);   // (their awnings and canopies are the shopfront's: shopfront.hpp)
  }
  if (plan.dress) dressWall(plan, *plan.dress, features, wallLength, margin, bayW, bays, shown, role.wish ? &shopAt : nullptr);
  // a Victorian's gable, or its false front, rising above the cornice on the street wall
  const std::optional<bool>& gable = plan.dress ? plan.dress->gable : std::optional<bool>();
  bool gableOn = gable ? *gable : plan.top == "gable";
  if (gableOn && role.front && wallLength <= (gable && *gable ? 12 : 9.5)) {
    features.push_back(mkF("gable", plan.height + st.cornice.height * 0.35, plan.height + 1.9, 0.05, plan.palette.wall));
  }

  out.bays = bays;
  return out;
}

// ---------------------------------------------------------------- JSON serialisation (for the golden test)
inline Json jn(double v) { return std::isfinite(v) ? Json(v) : Json(); }
inline Json jarr(const std::vector<double>& v) { Json a = Json::array(); for (double x : v) a.push(jn(x)); return a; }
inline void setOpt(Json& o, const char* k, const std::optional<std::string>& v) { if (v) o.set(k, Json(*v)); }
inline void setOpt(Json& o, const char* k, const std::optional<bool>& v) { if (v) o.set(k, Json(*v)); }
inline void setOpt(Json& o, const char* k, const std::optional<double>& v) { if (v) o.set(k, jn(*v)); }

inline Json toJson(const Palette& p) {
  Json o = Json::object();
  o.set("wall", Json(p.wall)); o.set("trim", Json(p.trim)); o.set("roof", Json(p.roof)); o.set("accent", Json(p.accent));
  setOpt(o, "ground", p.ground); setOpt(o, "weight", p.weight); setOpt(o, "glass", p.glass);
  return o;
}
inline Json toJson(const Storey& s) {
  Json o = Json::object();
  o.set("y0", jn(s.y0)); o.set("y1", jn(s.y1)); o.set("kind", Json(s.kind)); o.set("index", jn(s.index));
  return o;
}
inline Json toJson(const Cell& c) {
  Json o = Json::object();
  o.set("x0", jn(c.x0)); o.set("x1", jn(c.x1)); o.set("y0", jn(c.y0)); o.set("y1", jn(c.y1)); o.set("element", Json(c.element)); o.set("variant", jn(c.variant));
  setOpt(o, "tint", c.tint);
  return o;
}
inline Json toJson(const Feature& f) {
  Json o = Json::object();
  o.set("kind", Json(f.kind)); o.set("y0", jn(f.y0)); o.set("y1", jn(f.y1)); o.set("depth", jn(f.depth));
  setOpt(o, "x0", f.x0); setOpt(o, "x1", f.x1);
  o.set("colour", Json(f.colour));
  setOpt(o, "shape", f.shape); setOpt(o, "body", f.body); setOpt(o, "flat", f.flat); setOpt(o, "glass", f.glass);
  return o;
}
inline Json toJson(const PostwarDress& p) {
  Json o = Json::object();
  o.set("attic", jn(p.attic)); o.set("atticStep", jn(p.atticStep)); o.set("balconies", Json(p.balconies)); o.set("frame", Json(p.frame));
  o.set("doorCanopy", Json(p.doorCanopy)); o.set("door", Json(p.door));
  setOpt(o, "tower", p.tower); setOpt(o, "coping", p.coping); setOpt(o, "glassRail", p.glassRail); setOpt(o, "inset", p.inset);
  return o;
}
inline Json toJson(const ParisDress& p) {
  Json o = Json::object();
  o.set("balconies", jarr(p.balconies)); o.set("centre", jarr(p.centre)); o.set("railings", Json(p.railings)); o.set("hoods", jarr(p.hoods));
  o.set("deep", Json(p.deep)); o.set("consoles", Json(p.consoles)); o.set("surrounds", Json(p.surrounds)); o.set("modillions", Json(p.modillions));
  o.set("door", Json(p.door)); o.set("plants", jn(p.plants)); o.set("rustic", jn(p.rustic)); o.set("oriel", Json(p.oriel)); o.set("single", jarr(p.single));
  setOpt(o, "pediments", p.pediments); setOpt(o, "keystones", p.keystones); setOpt(o, "bandeaux", p.bandeaux); setOpt(o, "quoins", p.quoins);
  setOpt(o, "alleges", p.alleges); setOpt(o, "stoneNoble", p.stoneNoble);
  return o;
}
inline Json toJson(const GroundMix& g) {
  Json o = Json::object();
  o.set("garages", jn(g.garages)); o.set("shops", Json(g.shops)); o.set("entrance", Json(g.entrance)); setOpt(o, "arched", g.arched);
  return o;
}
inline Json toJson(const Dress& d) {
  Json o = Json::object();
  o.set("cap", Json(d.cap)); o.set("parapet", jn(d.parapet)); o.set("piers", Json(d.piers)); o.set("belts", Json(d.belts)); o.set("base", Json(d.base));
  o.set("canopy", Json(d.canopy)); o.set("fireEscape", Json(d.fireEscape)); o.set("fins", Json(d.fins)); o.set("balconies", Json(d.balconies));
  o.set("panel", jn(d.panel)); o.set("shops", Json(d.shops)); o.set("bays", Json(d.bays)); o.set("blocks", Json(d.blocks));
  if (d.ground) o.set("ground", toJson(*d.ground));
  setOpt(o, "bayStacks", d.bayStacks); setOpt(o, "gable", d.gable); setOpt(o, "bayShape", d.bayShape); setOpt(o, "victorian", d.victorian);
  setOpt(o, "balconyKind", d.balconyKind); setOpt(o, "blank", d.blank); setOpt(o, "garageTint", d.garageTint); setOpt(o, "glassTint", d.glassTint);
  setOpt(o, "ornament", d.ornament); setOpt(o, "shopGlass", d.shopGlass); setOpt(o, "fascia", d.fascia); setOpt(o, "docks", d.docks);
  setOpt(o, "bayTint", d.bayTint); setOpt(o, "mural", d.mural); setOpt(o, "decks", d.decks); setOpt(o, "solid", d.solid);
  if (d.paris) o.set("paris", toJson(*d.paris));
  if (d.postwar) o.set("postwar", toJson(*d.postwar));
  return o;
}
/** JSON.stringify(plan): the function member hasBalconyAt is dropped, undefined optionals are absent */
inline Json toJson(const FacadePlan& p) {
  Json o = Json::object();
  o.set("style", Json(p.style)); o.set("palette", toJson(p.palette)); o.set("height", jn(p.height)); o.set("levels", jn(p.levels));
  Json ss = Json::array(); for (auto& s : p.storeys) ss.push(toJson(s)); o.set("storeys", ss);
  o.set("bayWidth", jn(p.bayWidth));
  Json w = Json::object();
  w.set("kind", Json(p.window.kind)); w.set("widthFrac", jn(p.window.widthFrac)); w.set("heightFrac", jn(p.window.heightFrac)); w.set("sill", jn(p.window.sill));
  o.set("window", w);
  o.set("ground", Json(p.ground));
  setOpt(o, "institution", p.institution);
  o.set("top", Json(p.top));
  setOpt(o, "glassTint", p.glassTint);
  if (p.dress) o.set("dress", toJson(*p.dress));
  setOpt(o, "noFireEscape", p.noFireEscape);
  return o;
}
inline Json toJson(const WallPlan& w) {
  Json o = Json::object();
  Json cs = Json::array(); for (auto& c : w.cells) cs.push(toJson(c)); o.set("cells", cs);
  Json fs = Json::array(); for (auto& f : w.features) fs.push(toJson(f)); o.set("features", fs);
  o.set("bays", jn(w.bays));
  return o;
}

}  // namespace geo
