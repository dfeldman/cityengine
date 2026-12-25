// signs.hpp — port of src/render/signs.ts (the shop fascias, invented names, hanging blades, corner plaques / street blades, wayfinding
// panels and landmark plates), src/render/sign-slots.ts (where a board fits on the wall as drawn), src/city/shopnames.ts (invented names)
// and city/landmark-place.ts plateQuad. Line-by-line, `// signs.ts:<line>`; the TS names are kept.
//
// The geometry is the TS's exactly (tests/signs_test.cpp at 1e-9): every sign is a quad whose UVs point at its text's cell in a
// TextAtlas, whose allocation (pages, free lists, owners) is ported here too. The PIXELS of a cell are not: the TS draws them with the
// 2D canvas; the Godot side (godot/src/signs_port.cpp) lays glyph quads from a baked glyph atlas over each text quad instead
// (geo/sign_letters.hpp), finding the text of a quad by its cell (TextAtlas::textAt).
//
// Not ported (TS side effects with no geometry): registerShopFront / dropShopFronts (shop-interiors.ts), the debugging arrays
// (UNRECORDED, NO_ROOM, SIGN_SPOTS), `probe`, `stale()` rebuilds (the caller decides), lookFor (LOOKS_ON is false in the port).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>
#include "buildings.hpp"
#include "carriageways.hpp"
#include "facade.hpp"
#include "frontage.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"
#include "poi_bays.hpp"
#include "poi_fronts.hpp"
#include "pois.hpp"
#include "shop_names_sf.hpp"
#include "tile.hpp"
#include "wall_taken.hpp"

namespace geo {
namespace signs {

// ---------------------------------------------------------------------------------------------------------------- text helpers (JS strings)
/** UTF-8 -> code points */
inline std::vector<uint32_t> codepoints(const std::string& s) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    uint32_t cp = c; int n = 0;
    if (c >= 0xf0) { cp = c & 0x07; n = 3; } else if (c >= 0xe0) { cp = c & 0x0f; n = 2; } else if (c >= 0xc0) { cp = c & 0x1f; n = 1; }
    i++;
    for (int k = 0; k < n && i < s.size(); k++, i++) cp = (cp << 6) | ((unsigned char)s[i] & 0x3f);
    out.push_back(cp);
  }
  return out;
}
inline void putUtf8(std::string& out, uint32_t cp) {
  if (cp < 0x80) out += (char)cp;
  else if (cp < 0x800) { out += (char)(0xc0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3f)); }
  else if (cp < 0x10000) { out += (char)(0xe0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3f)); out += (char)(0x80 | (cp & 0x3f)); }
  else { out += (char)(0xf0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3f)); out += (char)(0x80 | ((cp >> 6) & 0x3f)); out += (char)(0x80 | (cp & 0x3f)); }
}
/** the UTF-16 code units of a UTF-8 string (charCodeAt) */
inline std::vector<uint16_t> utf16(const std::string& s) {
  std::vector<uint16_t> out;
  for (uint32_t cp : codepoints(s)) {
    if (cp >= 0x10000) { cp -= 0x10000; out.push_back((uint16_t)(0xd800 + (cp >> 10))); out.push_back((uint16_t)(0xdc00 + (cp & 0x3ff))); }
    else out.push_back((uint16_t)cp);
  }
  return out;
}
/** `.length` */
inline size_t jsLength(const std::string& s) { return utf16(s).size(); }
/** String.prototype.toUpperCase for the scripts the names are in: Latin-1, Latin Extended-A, Greek and Cyrillic basics, ß -> SS */
inline std::string toUpper(const std::string& s) {
  std::string out;
  for (uint32_t c : codepoints(s)) {
    if (c >= 'a' && c <= 'z') c -= 32;
    else if (c == 0xdf) { out += "SS"; continue; }
    else if (c >= 0xe0 && c <= 0xfe && c != 0xf7) c -= 32;
    else if (c == 0xff) c = 0x178;
    else if (c == 0xb5) c = 0x39c;
    else if (c >= 0x100 && c <= 0x17f) {
      // Latin Extended-A: mostly even upper / odd lower pairs; 0x139-0x148 and 0x179-0x17e odd upper / even lower
      const bool oddUpper = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e);
      if (c == 0x131) c = 'I';
      else if (c == 0x17f) c = 'S';
      else if (c == 0x138 || c == 0x149) {}
      else if (oddUpper ? (c % 2 == 0) : (c % 2 == 1)) c -= 1;
    } else if (c >= 0x3b1 && c <= 0x3c9 && c != 0x3c2) c -= 32;
    else if (c == 0x3c2) c = 0x3a3;
    else if (c >= 0x430 && c <= 0x44f) c -= 32;
    else if (c >= 0x450 && c <= 0x45f) c -= 80;
    putUtf8(out, c);
  }
  return out;
}
inline bool isAsciiWord(uint32_t c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
inline uint32_t asciiLower(uint32_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
/** /\bword\b/i at `at` (JS \b is ASCII-word only) */
inline bool wordAt(const std::vector<uint32_t>& s, size_t at, const char* w) {
  const size_t n = std::char_traits<char>::length(w);
  if (at + n > s.size()) return false;
  for (size_t k = 0; k < n; k++) if (asciiLower(s[at + k]) != (uint32_t)w[k]) return false;
  const bool before = at == 0 || !isAsciiWord(s[at - 1]);
  const bool after = at + n == s.size() || !isAsciiWord(s[at + n]);
  return before && after;
}
/** /^pharmacie\b/i */
inline bool isPharmacie(const std::string& name) { return wordAt(codepoints(name), 0, "pharmacie"); }
/** /\btabac\b/i */
inline bool hasTabac(const std::string& name) {
  const std::vector<uint32_t> s = codepoints(name);
  for (size_t i = 0; i < s.size(); i++) if (wordAt(s, i, "tabac")) return true;
  return false;
}

// ---------------------------------------------------------------------------------------------------------------- shopnames.ts
struct Invented { std::string name, kind; };
struct Vocabulary { std::vector<std::pair<std::string, std::string>> trades; std::vector<std::string> names; };
// shopnames.ts:19
inline const Vocabulary& vocabulary(const std::string& lang) {
  static const Vocabulary FR{{
    {"Boulangerie %", "food"}, {"Pâtisserie %", "food"}, {"Café %", "food"}, {"Brasserie %", "food"},
    {"Bistrot %", "food"}, {"Crêperie %", "food"}, {"Fromagerie %", "food"}, {"Chocolatier %", "food"},
    {"Épicerie %", "food"}, {"Caviste %", "food"}, {"Boucherie %", "food"}, {"Traiteur %", "food"},
    {"Pharmacie %", "service"}, {"Opticien %", "service"}, {"Coiffure %", "service"}, {"Pressing %", "service"},
    {"Librairie %", "culture"}, {"Galerie %", "culture"}, {"Papeterie %", "shop"}, {"Fleuriste %", "shop"},
    {"Maroquinerie %", "shop"}, {"Bijouterie %", "shop"}, {"Chaussures %", "shop"}, {"Tabac %", "shop"},
    {"Quincaillerie %", "shop"}, {"Mercerie %", "shop"}, {"Antiquités %", "culture"}, {"Horlogerie %", "shop"},
    {"Salon de thé %", "food"}, {"Bar-Tabac %", "food"}, {"Cave %", "shop"}, {"% Coffee", "food"},
  }, {
    "Martin", "Bernard", "Dubois", "Moreau", "Laurent", "Lefèvre", "Roux", "Fournier", "Girard", "Bonnet",
    "Mercier", "Blanc", "Garnier", "Chevalier", "Rousseau", "Faure", "du Marais", "des Arts", "Saint-Paul",
    "de la Place", "des Archives", "du Temple", "des Vosges", "Turenne", "Beaubourg", "du Pont",
    "de la Bastille", "Sévigné", "Charlot", "des Rosiers",
  }};
  // shopnames.ts:39
  static const Vocabulary EN{{
    {"%’s Deli", "food"}, {"% Coffee", "food"}, {"% Bagels", "food"}, {"% Pizza", "food"},
    {"% Diner", "food"}, {"% Bakery", "food"}, {"% Noodle House", "food"}, {"% Tacos", "food"},
    {"% Pharmacy", "service"}, {"% Cleaners", "service"}, {"% Barbers", "service"}, {"% Optical", "service"},
    {"% Books", "culture"}, {"% Gallery", "culture"}, {"% Hardware", "shop"}, {"% Florist", "shop"},
    {"% Market", "shop"}, {"% Shoes", "shop"}, {"% Jewelers", "shop"}, {"% Wine & Spirits", "shop"},
    {"% Outfitters", "shop"}, {"% Records", "culture"}, {"% Bank", "service"}, {"% Nails", "service"},
    {"% Smoke Shop", "shop"}, {"% Coffee Roasters", "food"}, {"% Espresso Bar", "food"}, {"% Art Space", "culture"}, {"% Liquors", "shop"},
  }, {
    "Joe", "Sal", "Rosie", "Murphy", "Lucky", "Golden", "Liberty", "Main Street", "Lakeside", "Hudson",
    "Union", "Corner", "Empire", "Blue Line", "Riverside", "Harbor", "Franklin", "Madison", "Station",
    "Brooklyn", "Metro", "Park", "Sunrise", "Keystone", "Greenwood", "Atlas", "Pioneer", "Elm", "Monroe",
  }};
  // shopnames.ts:60
  static const Vocabulary ZH{{
    {"%酒家", "food"}, {"%茶樓", "food"}, {"%餅家", "food"}, {"%燒臘", "food"}, {"%海味", "shop"}, {"%藥材", "service"},
    {"%珠寶", "shop"}, {"%雜貨", "shop"}, {"%麵家", "food"}, {"%書局", "culture"}, {"%金行", "shop"}, {"%茶行", "shop"},
    {"% Bakery", "food"}, {"% Restaurant", "food"}, {"% Jewelry", "shop"}, {"% Herbs", "service"}, {"% Market", "shop"},
    {"% Gift Shop", "shop"}, {"% Tea Co.", "shop"}, {"% Noodle House", "food"}, {"% Trading Co.", "shop"}, {"% Seafood", "food"},
  }, {"金龍", "新華", "永利", "和記", "同興", "福來", "大中華", "萬利", "廣東", "鴻運", "美華", "泰和"}};
  // shopnames.ts:76
  static const Vocabulary WHARF{{
    {"% Seafood", "food"}, {"%’s Crab House", "food"}, {"% Chowder", "food"}, {"% Fish & Chips", "food"},
    {"% Oyster Bar", "food"}, {"% Sourdough", "food"}, {"% Grill", "food"}, {"%’s Crab Stand", "food"},
    {"% Fish Market", "food"}, {"% Clam Shack", "food"}, {"% Cafe", "food"}, {"% Ice Cream", "food"},
    {"% Fudge Co.", "food"}, {"% Chocolates", "food"}, {"% Candy", "shop"}, {"% Saltwater Taffy", "shop"},
    {"% Gifts", "shop"}, {"% Souvenirs", "shop"}, {"% T-Shirts", "shop"}, {"% Trading Post", "shop"},
    {"% Arcade", "culture"}, {"% Photo", "culture"}, {"% Bay Cruises", "service"}, {"% Bike Rentals", "service"},
  }, {
    "Bay Street", "Golden Gate", "Pier Side", "Harbor", "Anchor", "Lighthouse", "Seagull", "Sea Lion", "Captain Joe",
    "Old Wharf", "Dockside", "Fog City", "Tidewater", "Mariner", "Salty Pete", "Bayview", "Frisco", "Cable Car",
    "Crab Pot", "Netmender", "Lucky Catch", "Big Tony", "Nonna Rosa", "Lombardi", "Ferrante", "Bellini", "Marino",
    "Gianelli", "Paolo", "North Shore",
  }};
  return lang == "fr" ? FR : lang == "zh" ? ZH : lang == "wharf" ? WHARF : EN;
}
// shopnames.ts:68
inline const std::vector<std::string>& ZH_EN() {
  static const std::vector<std::string> v{"Golden Dragon", "Sun Wah", "Wing Lee", "Wo Kee", "Tung Hing", "Fook Loy", "Great China", "Man Lee", "Canton", "Hung Wan", "Mei Wah", "Tai Wo"};
  return v;
}
// shopnames.ts:95 `count` distinct invented names, the same ones every session for the same seed
inline std::vector<Invented> inventShopNames(const std::string& lang, int count, uint32_t seed) {
  const Vocabulary& v = vocabulary(lang);
  uint32_t a = seed;
  auto r = [&]() -> double {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + (t ^ (t >> 7)) * (t | 61u);
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  };
  std::set<std::string> seen;
  std::vector<Invented> out;
  for (int tries = 0; (int)out.size() < count && tries < count * 20; tries++) {
    const auto& tr = v.trades[(size_t)std::floor(r() * (double)v.trades.size())];
    const size_t wi = (size_t)std::floor(r() * (double)v.names.size());
    // (an English trade takes the romanised name: Sun Wah Bakery, not 新華 Bakery)
    bool latin = false;
    for (char ch : tr.first) if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) { latin = true; break; }
    const std::string& who = lang == "zh" && latin ? ZH_EN()[wi] : v.names[wi];
    std::string name = tr.first;
    const size_t pc = name.find('%');
    if (pc != std::string::npos) name.replace(pc, 1, who);
    if (seen.count(name)) continue;
    seen.insert(name);
    out.push_back({name, tr.second});
  }
  return out;
}

// ---------------------------------------------------------------------------------------------------------------- sign-slots.ts
// sign-slots.ts:12 SLOT (all the numbers to tune)
struct SlotBlade { double gap = 0.5, reach = 1.25, height = 1.8, lift = 0.18, flat = 0.3, halfT = 0.08, clearY = 0.08; };
struct SlotTune {
  double boardHalf = 0.42, standoff = 0.45, behind = 0.06, topGap = 0.12, ideal = 0.62, minBottom = 2.0, clearT = 0.1, clearY = 0.05;
  double maxSlide = 6, stepT = 0.25, stepY = 0.1, over = 0.9, minShrink = 0.6, endGap = 0.15, boardGap = 0.3;
  SlotBlade blade;
};
inline const SlotTune SLOT;
inline bool bladeAlways(const std::string& k) {
  for (const char* s : {"balcony", "awning", "canopy", "bay", "turret", "fireEscape", "arch", "gable"}) if (k == s) return true;
  return false;
}
struct Frame { double ux, uz, nx, nz; };
// sign-slots.ts:56
inline Frame wallFrame(const DrawnWall& w) {
  const double ux = (w.bx - w.ax) / w.len, uz = (w.bz - w.az) / w.len;
  return {ux, uz, uz, -ux};
}
struct NearWall { const DrawnWall* w = nullptr; double t = 0; };
// sign-slots.ts:63
inline std::optional<NearWall> nearestWall(const std::vector<const DrawnWall*>& walls, double px, double pz, double maxD = 14, double minLen = 2.4) {
  std::optional<NearWall> best;
  double bestD = maxD;
  for (const DrawnWall* w : walls) {
    if (!w->groundTop || w->len < minLen) continue;
    const Frame f = wallFrame(*w);
    const double t = std::max(0.0, std::min(w->len, (px - w->ax) * f.ux + (pz - w->az) * f.uz));
    const double d = jsHypot({px - (w->ax + f.ux * t), pz - (w->az + f.uz * t)});
    if (d < bestD) { bestD = d; best = NearWall{w, t}; }
  }
  return best;
}
inline bool overlaps(double a0, double a1, double b0, double b1) { return a0 < b1 && b0 < a1; }
struct BoardSlot { double t = 0, y = 0, width = 0; };
// sign-slots.ts:83
inline std::optional<BoardSlot> boardSlot(const DrawnWall& w, double t, double width, const std::vector<WallObstacle>& extra,
                                          const std::function<double(double)>& groundAt) {
  if (!w.groundTop) return std::nullopt;
  const SlotTune& S = SLOT;
  const double groundTop = *w.groundTop;
  const double hi = groundTop - S.topGap - S.boardHalf;
  auto heights = [&](double tc, double half) {
    const double g = std::max(w.base, std::max(groundAt(tc - half), groundAt(tc + half)));
    const double lo = g + S.minBottom + S.boardHalf;
    std::vector<double> ys;
    if (hi < lo) {
      for (double y = lo; y <= groundTop + S.over - S.boardHalf + 1e-6; y += S.stepY) ys.push_back(y);
      return ys;
    }
    const double ideal = std::max(lo, std::min(hi, groundTop - S.ideal));
    ys.push_back(ideal);
    for (int k = 1; ideal - k * S.stepY >= lo - 1e-6 || ideal + k * S.stepY <= hi + 1e-6; k++) {
      if (ideal - k * S.stepY >= lo - 1e-6) ys.push_back(ideal - k * S.stepY);
      if (ideal + k * S.stepY <= hi + 1e-6) ys.push_back(ideal + k * S.stepY);
    }
    return ys;
  };
  std::vector<const WallObstacle*> blocks;
  for (const WallObstacle& o : w.obstacles) if (o.kind == "board" || o.d > S.standoff - S.behind) blocks.push_back(&o);
  for (const WallObstacle& o : extra) if (o.kind == "board" || o.d > S.standoff - S.behind) blocks.push_back(&o);
  for (double shrink = 1; shrink >= S.minShrink - 1e-6; shrink -= 0.2) {
    const double wd = std::min(width * shrink, w.len - 2 * S.endGap);
    if (wd < width * S.minShrink) return std::nullopt;
    const double half = wd / 2;
    const double tMin = S.endGap + half;
    const double tMax = w.len - S.endGap - half;
    if (tMax < tMin) continue;
    const double t0 = std::max(tMin, std::min(tMax, t));
    for (int k = 0; k * S.stepT <= S.maxSlide; k++) {
      for (int dir : (k == 0 ? std::vector<int>{0} : std::vector<int>{1, -1})) {
        const double tc = t0 + dir * k * S.stepT;
        if (tc < tMin - 1e-6 || tc > tMax + 1e-6) continue;
        for (double y : heights(tc, half)) {
          bool hit = false;
          for (const WallObstacle* o : blocks)
            if (overlaps(tc - half - S.clearT, tc + half + S.clearT, o->t0, o->t1) && overlaps(y - S.boardHalf - S.clearY, y + S.boardHalf + S.clearY, o->y0, o->y1)) { hit = true; break; }
          if (!hit) return BoardSlot{tc, y, wd};
        }
      }
    }
  }
  return std::nullopt;
}
// sign-slots.ts:136
inline WallObstacle boardObstacle(const BoardSlot& s) {
  const double g = SLOT.boardGap;
  return {s.t - s.width / 2 - g, s.t + s.width / 2 + g, s.y - SLOT.boardHalf, s.y + SLOT.boardHalf, SLOT.standoff, "board"};
}
struct BladeAt { double t = 0, y0 = 0; int side = 1; };
// sign-slots.ts:145
inline std::optional<BladeAt> bladeSlot(const DrawnWall& w, const BoardSlot& s) {
  const SlotBlade& B = SLOT.blade;
  std::vector<const WallObstacle*> blocks;
  for (const WallObstacle& o : w.obstacles) if (o.d > B.flat || bladeAlways(o.kind)) blocks.push_back(&o);
  const double yTop = w.top;
  const double yBest = s.y + SLOT.boardHalf + B.lift;
  const double yLow = s.y + SLOT.boardHalf + 0.04;
  for (int side : {1, -1}) {
    const double t = s.t + side * (s.width / 2 + B.gap);
    if (t < SLOT.endGap || t > w.len - SLOT.endGap) continue;
    for (double y0 = yBest; y0 >= yLow - 1e-6; y0 -= SLOT.stepY) {
      if (y0 + B.height > yTop) continue;
      bool hit = false;
      for (const WallObstacle* o : blocks)
        if (overlaps(t - B.halfT, t + B.halfT, o->t0, o->t1) && overlaps(y0 - B.clearY, y0 + B.height + B.clearY, o->y0, o->y1)) { hit = true; break; }
      if (!hit) return BladeAt{t, y0, side};
    }
  }
  return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------------- buildingIndex / faceFor
// render/signs.ts Spot (signs.ts:1413)
struct Spot { double x = 0, z = 0, nx = 0, nz = 0, width = 0; double building = 0, back = 0, ahead = 0; };
using BuildingIndex = std::map<std::pair<double, double>, std::vector<const PackedBuilding*>>;

// signs.ts:1444 — buildings bucketed by 100 m cell (the cell of their first vertex), in input order
inline BuildingIndex buildingIndex(const std::vector<PackedBuilding>& buildings) {
  BuildingIndex grid;
  for (const PackedBuilding& b : buildings) grid[{std::floor(b.ring[0] / 100), std::floor(b.ring[1] / 100)}].push_back(&b);
  return grid;
}
inline BuildingIndex buildingIndex(const std::vector<const PackedBuilding*>& buildings) {
  BuildingIndex grid;
  for (const PackedBuilding* b : buildings) grid[{std::floor(b->ring[0] / 100), std::floor(b->ring[1] / 100)}].push_back(b);
  return grid;
}

// signs.ts:1462 — the wall of the building a shop is in, facing out of it (nearest wall segment; ties keep the first)
inline std::optional<Spot> faceFor(const PackedPoi& poi, const BuildingIndex& index) {
  const double gx = std::floor(poi.x / 100), gz = std::floor(poi.z / 100);
  std::optional<Spot> best;
  double bestD = 14;  // metres
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) {
      auto it = index.find({gx + dx, gz + dz});
      if (it == index.end()) continue;
      for (const PackedBuilding* b : it->second) {
        const std::vector<XZ> ring = unpackPoints(b->ring);
        for (size_t i = 0; i < ring.size(); i++) {
          const XZ a = ring[i];
          const XZ c = ring[(i + 1) % ring.size()];
          const double ex = c.x - a.x, ez = c.z - a.z;
          const double len = jsHypot({ex, ez});
          if (len < 2.4) continue;  // too short to carry a sign
          const double t = std::max(0.2, std::min(0.8, ((poi.x - a.x) * ex + (poi.z - a.z) * ez) / (len * len)));
          const double px = a.x + ex * t, pz = a.z + ez * t;
          const double d = jsHypot({poi.x - px, poi.z - pz});
          if (d >= bestD) continue;
          bestD = d;
          const double width = std::min(3.2, len * 0.8);
          best = Spot{px, pz, ez / len, -ex / len, width, b->id, std::max(0.0, t * len - width / 2), std::max(0.0, (1 - t) * len - width / 2)};
        }
      }
    }
  return best;
}

// ---------------------------------------------------------------------------------------------------------------- TextAtlas
using Tint = std::array<double, 3>;
struct Cell { int page = 0; double u0 = 0, v0 = 0, u1 = 0, v1 = 0; };
/** Which canvas draw a cell's text is lettered by (the Godot side's layout: sign_letters.hpp) */
enum class Draw { Shop, Plaque, Blade, Word, Plate, Wayfinding };
// signs.ts:131 the cell bookkeeping of TextAtlas (the pages' pixels are the caller's)
struct TextAtlas {
  Draw draw = Draw::Shop;
  double pageW = 0, pageH = 0, cellW = 0, cellH = 0; int maxPages = 0, cols = 0, perPage = 0;
  Tint ink{1, 1, 1}; bool cull = true;
  struct Page { std::vector<int> free; std::vector<std::string> text; };
  std::vector<Page> pages;
  struct Held { int page = 0, cell = 0; std::vector<std::string> owners; };
  std::unordered_map<std::string, Held> cells;
  std::unordered_map<std::string, std::vector<std::string>> byOwner;  // insertion-ordered sets
  TextAtlas() {}
  TextAtlas(Draw d, double pw, double ph, double cw, double ch, int maxP, Tint ink_, bool cull_)
      : draw(d), pageW(pw), pageH(ph), cellW(cw), cellH(ch), maxPages(maxP), ink(ink_), cull(cull_) {
    cols = (int)(pw / cw);
    perPage = cols * (int)(ph / ch);
  }
  // signs.ts:165
  int addPage() {
    const int i = (int)pages.size();
    Page p;
    for (int c = perPage - 1; c >= 1; c--) p.free.push_back(c);  // cell 0 stays empty: the plain faces' cell
    p.text.assign((size_t)perPage, std::string());
    pages.push_back(std::move(p));
    return i;
  }
  // signs.ts:203
  Cell rect(int page, int cell) const {
    const double u0 = ((double)(cell % cols) * cellW) / pageW;
    const double v0 = (std::floor((double)cell / cols) * cellH) / pageH;
    return {page, u0, v0, u0 + cellW / pageW, v0 + cellH / pageH};
  }
  // signs.ts:210 the cell for `text`, held for `owner`; nullopt when every page is full
  std::optional<Cell> acquire(const std::string& text, const std::string& owner) {
    auto it = cells.find(text);
    if (it == cells.end()) {
      int page = -1;
      for (size_t i = 0; i < pages.size(); i++) if (!pages[i].free.empty()) { page = (int)i; break; }
      if (page < 0) {
        if ((int)pages.size() >= maxPages) return std::nullopt;
        page = addPage();
      }
      Page& pg = pages[(size_t)page];
      const int cell = pg.free.back();
      pg.free.pop_back();
      pg.text[(size_t)cell] = text;
      it = cells.emplace(text, Held{page, cell, {}}).first;
    }
    Held& c = it->second;
    if (std::find(c.owners.begin(), c.owners.end(), owner) == c.owners.end()) c.owners.push_back(owner);
    std::vector<std::string>& mine = byOwner[owner];
    if (std::find(mine.begin(), mine.end(), text) == mine.end()) mine.push_back(text);
    return rect(c.page, c.cell);
  }
  // signs.ts:242 the empty cell of a page, for plain faces
  Cell blank(int page = 0) {
    if (pages.empty()) addPage();
    return rect(page, 0);
  }
  // signs.ts:248 everything `owner` held: a cell nobody else holds goes back to its page
  void release(const std::string& owner) {
    auto bo = byOwner.find(owner);
    if (bo == byOwner.end()) return;
    for (const std::string& text : bo->second) {
      auto it = cells.find(text);
      if (it == cells.end()) continue;
      Held& c = it->second;
      c.owners.erase(std::remove(c.owners.begin(), c.owners.end(), owner), c.owners.end());
      if (c.owners.empty()) {
        pages[(size_t)c.page].free.push_back(c.cell);
        pages[(size_t)c.page].text[(size_t)c.cell].clear();
        cells.erase(it);
      }
    }
    byOwner.erase(bo);
  }
  /** (port) the text whose cell the UV (u, v) falls in on `page`; "" for the blank cell or none */
  std::string textAt(int page, double u, double v) const {
    if (page < 0 || page >= (int)pages.size()) return "";
    const int cx = (int)std::floor(u * pageW / cellW), cy = (int)std::floor(v * pageH / cellH);
    const int cell = cy * cols + cx;
    if (cx < 0 || cx >= cols || cell <= 0 || cell >= perPage) return "";
    return pages[(size_t)page].text[(size_t)cell];
  }
};

/** One MeshBuilder per atlas page (signs.ts:274 PageOut), in the order the pages were first used (a Map) */
struct PageOut {
  std::vector<std::pair<int, MeshBuilder>> outs;
  MeshBuilder& on(int page) {
    for (auto& o : outs) if (o.first == page) return o.second;
    outs.push_back({page, MeshBuilder()});
    return outs.back().second;
  }
};
/** a page's mesh as signs.ts:281 PageOut.meshes makes it (`${name}:${page}`), and which atlas it samples */
struct SignMesh { std::string name; TextAtlas* atlas = nullptr; int page = 0; MeshBuilder mesh; };
inline void pageMeshes(PageOut& p, TextAtlas& atlas, const std::string& name, std::vector<SignMesh>& out) {
  for (auto& o : p.outs) {
    if (o.second.indices.empty()) continue;
    out.push_back({name + ":" + jsNumberToString(o.first), &atlas, o.first, std::move(o.second)});
  }
}
// signs.ts:298 a cell's four corners the way the boards are wound
inline std::array<V2, 4> quadUV(const Cell& c) { return {V2{c.u0, c.v1}, V2{c.u1, c.v1}, V2{c.u1, c.v0}, V2{c.u0, c.v0}}; }

// ---------------------------------------------------------------------------------------------------------------- constants
// signs.ts:86
TUNE(double, PAGE, 2048); TUNE(double, PAGE_H, 2048); TUNE(double, CELL_W, 256); TUNE(double, CELL_H, 64);
TUNE(int, INVENTED, 400);
TUNE(double, REPEAT, 450);
inline Tint BOARD(const std::string& kind) {  // signs.ts:107
  if (kind == "culture") return {0.16, 0.20, 0.34};
  if (kind == "food") return {0.42, 0.13, 0.12};
  if (kind == "service") return {0.16, 0.28, 0.26};
  return {0.14, 0.16, 0.18};
}
TUNE(int, PER_TILE, 48);  // signs.ts:389
// signs.ts:324 by trade, how often each lettering
inline const std::vector<int>& BY_KIND(const std::string& k) {
  static const std::vector<int> food{0, 0, 0, 1, 1, 2, 3, 5, 5, 6, 7}, shop{0, 1, 2, 2, 3, 4, 4, 5, 6, 7, 7}, culture{1, 1, 3, 3, 4, 5, 7}, service{2, 4, 4, 6, 7, 7, 7};
  return k == "food" ? food : k == "culture" ? culture : k == "service" ? service : shop;
}
// signs.ts:330
inline const std::vector<std::pair<Tint, double>>& COLOURS(const std::string& k) {
  static const std::vector<std::pair<Tint, double>> food{{{0.08, 0.2, 0.14}, 0.2}, {{0.3, 0.07, 0.09}, 0.7}, {{0.07, 0.12, 0.25}, 0.2}, {{0.05, 0.05, 0.06}, 0.2}, {{0.88, 0.83, 0.7}, 0.45}, {{0.5, 0.13, 0.1}, 0.7}, {{0.16, 0.3, 0.3}, 0.7}, {{0.62, 0.72, 0.68}, 0.45}};
  static const std::vector<std::pair<Tint, double>> shop{{{0.05, 0.05, 0.06}, 0.9}, {{0.13, 0.14, 0.16}, 0.7}, {{0.88, 0.85, 0.77}, 0.45}, {{0.23, 0.33, 0.44}, 0.9}, {{0.32, 0.12, 0.2}, 0.7}, {{0.72, 0.74, 0.72}, 0.45}, {{0.12, 0.24, 0.2}, 0.2}, {{0.65, 0.3, 0.2}, 0.9}};
  static const std::vector<std::pair<Tint, double>> culture{{{0.08, 0.1, 0.22}, 0.2}, {{0.3, 0.06, 0.08}, 0.2}, {{0.05, 0.05, 0.06}, 0.7}, {{0.86, 0.82, 0.72}, 0.45}};
  static const std::vector<std::pair<Tint, double>> service{{{0.1, 0.24, 0.3}, 0.9}, {{0.05, 0.05, 0.06}, 0.9}, {{0.86, 0.86, 0.84}, 0.45}, {{0.16, 0.28, 0.26}, 0.9}};
  return k == "food" ? food : k == "culture" ? culture : k == "service" ? service : shop;
}
// signs.ts:336
inline uint32_t nameHash(const std::string& s) {
  uint32_t h = 2166136261u;
  for (uint16_t c : utf16(s)) h = (h ^ c) * 16777619u;
  return h;
}
struct Look { std::string key; Tint tint; double ink = 0; };
// signs.ts:341
inline Look frenchSign(const std::string& name, const std::string& kind) {
  const uint32_t h = nameHash(name);
  const std::vector<int>& l = BY_KIND(kind);
  const auto& c = COLOURS(kind);
  const auto& tc = c[(h >> 8) % c.size()];
  return {std::to_string(l[h % l.size()]) + "|" + name, tc.first, tc.second};
}
TUNE(double, SIGN_STANDOFF, 0.45); TUNE(double, PLATE_STANDOFF, 0.12); TUNE(double, CONTRAST_LUM, 0.5);  // signs.ts:1500
// signs.ts:1504
inline double contrastInk(const Tint& tint, double own) {
  if (own != 0) return own;
  return 0.2126 * tint[0] + 0.7152 * tint[1] + 0.0722 * tint[2] > CONTRAST_LUM ? 0.45 : 0.9;
}
// signs.ts:1510 one sign board, standing proud of the wall it is on
inline void board(MeshBuilder& out, const Spot& s, const Tint& tint, double u0, double v0, double groundY, double fasciaY, double ink = 0, double h = 0.42, double off = SIGN_STANDOFF) {
  const double y = fasciaY + groundY;
  const double w = s.width / 2;
  const double ax = -s.nz, az = s.nx;
  const double px = s.x + s.nx * off, pz = s.z + s.nz * off;
  const double u1 = u0 + CELL_W / PAGE, v1 = v0 + CELL_H / PAGE_H;
  out.quad({V3{px - ax * w, y - h, pz - az * w}, V3{px + ax * w, y - h, pz + az * w}, V3{px + ax * w, y + h, pz + az * w}, V3{px - ax * w, y + h, pz - az * w}},
           V3{s.nx, 0, s.nz}, {V2{u0, v1}, V2{u1, v1}, V2{u1, v0}, V2{u0, v0}}, tint, contrastInk(tint, ink));
}
inline Tint hexColour(const std::string& h) {  // Color3.FromHexString
  auto byte = [&](size_t i) { return (double)std::stoi(h.substr(i, 2), nullptr, 16) / 255; };
  if (h.size() != 7 || h[0] != '#') return {0, 0, 0};
  return {byte(1), byte(3), byte(5)};
}

// ---------------------------------------------------------------------------------------------------------------- atlases
TUNE(double, PLAQUE_PAGE, 2048); TUNE(double, PLAQUE_W, 256); TUNE(double, PLAQUE_H, 128);  // signs.ts:666
inline const Tint PLAQUE_BLUE{0x1f / 255.0, 0x4c / 255.0, 0x9a / 255.0};
TUNE(double, WAY_W, 512); TUNE(double, WAY_H, 128);  // signs.ts:716
TUNE(double, WORD_PAGE_W, 4096); TUNE(double, WORD_PAGE_H, 2048); TUNE(double, WORD_W, 128); TUNE(double, WORD_H, 256); TUNE(double, BLADE_GAP, 12);  // signs.ts:884
TUNE(double, PLATE_PAGE, 3072); TUNE(double, PLATE_W, 384); TUNE(double, PLATE_H, 96);  // signs.ts:1048
TUNE(double, BLADE_PAGE, 2048); TUNE(double, BLADE_W, 512); TUNE(double, BLADE_H, 128);  // signs.ts:1172
inline TextAtlas shopAtlas() { return TextAtlas(Draw::Shop, PAGE, PAGE_H, CELL_W, CELL_H, 8, {0.96, 0.95, 0.92}, true); }  // signs.ts:461
inline TextAtlas wayfindingAtlas() { return TextAtlas(Draw::Wayfinding, 2048, 1024, WAY_W, WAY_H, 3, {0.12, 0.28, 0.62}, true); }  // signs.ts:747
inline TextAtlas plaqueAtlas() { return TextAtlas(Draw::Plaque, PLAQUE_PAGE, PLAQUE_PAGE, PLAQUE_W, PLAQUE_H, 4, {0.96, 0.95, 0.92}, true); }  // signs.ts:752
inline TextAtlas wordAtlas() { return TextAtlas(Draw::Word, WORD_PAGE_W, WORD_PAGE_H, WORD_W, WORD_H, 3, {0.96, 0.95, 0.92}, true); }  // signs.ts:934
inline TextAtlas plateAtlas(const std::string& textHex) { return TextAtlas(Draw::Plate, PLATE_PAGE, PLATE_PAGE, PLATE_W, PLATE_H, 2, hexColour(textHex), false); }  // signs.ts:1091
inline TextAtlas bladeAtlas() { return TextAtlas(Draw::Blade, BLADE_PAGE, BLADE_PAGE, BLADE_W, BLADE_H, 3, {0.96, 0.96, 0.94}, true); }  // signs.ts:1198

/** the region's sign settings (region.ts) */
struct RegionSigns {
  std::string shopNames = "en", streetSigns = "none", roadPaint;
  std::string plateFill = "#3b2f27", plateText = "#e6d9b8";
  std::map<std::string, std::vector<Palette>> palettes;
};
inline RegionSigns regionSigns(const Json& regions, const std::string& rid) {
  RegionSigns r;
  const Json* base = regions.find("default");
  const Json* own = rid.empty() ? nullptr : regions.find(rid);
  auto pick = [&](const char* f) -> const Json* { const Json* v = own ? own->find(f) : nullptr; if (v && !v->isNull()) return v; v = base ? base->find(f) : nullptr; return v && !v->isNull() ? v : nullptr; };
  if (const Json* v = pick("shopNames"); v && v->type == Json::Str) r.shopNames = v->s;
  if (const Json* v = pick("streetSigns"); v && v->type == Json::Str) r.streetSigns = v->s;
  if (const Json* v = pick("roadPaint"); v && v->type == Json::Str) r.roadPaint = v->s;
  for (const Json* src : {base, own}) {  // { ...base.landmarkPlate, ...own.landmarkPlate }
    const Json* lp = src ? src->find("landmarkPlate") : nullptr;
    if (!lp || lp->type != Json::Obj) continue;
    if (const Json* v = lp->find("fill"); v && v->type == Json::Str) r.plateFill = v->s;
    if (const Json* v = lp->find("text"); v && v->type == Json::Str) r.plateText = v->s;
  }
  for (const Json* src : {base, own}) {
    const Json* ps = src ? src->find("palettes") : nullptr;
    if (ps && ps->type == Json::Obj) for (auto& kv : ps->o) r.palettes[kv.first] = palettesFromJson(kv.second);
  }
  return r;
}

struct Arm { std::string name; double bearing = 0, width = 0, walk = 0; };
struct SignedJunction { XZ at{0, 0}; std::vector<Arm> arms; };  // signs.ts:301
struct Destination { std::string name; double x = 0, z = 0; };

/** the atlases a build draws into: shared across tiles in the TS (and the test); the Godot side gives each tile its own */
struct Atlases {
  TextAtlas shops = shopAtlas();
  std::optional<TextAtlas> corners;
  TextAtlas words = wordAtlas();
  TextAtlas plates;
  std::optional<TextAtlas> way;
  explicit Atlases(const RegionSigns& reg) : plates(plateAtlas(reg.plateText)) {
    if (reg.streetSigns == "plaque") corners = plaqueAtlas();
    else if (reg.streetSigns == "blade") corners = bladeAtlas();
  }
  void release(const std::string& k) { shops.release(k); if (corners) corners->release(k); words.release(k); plates.release(k); }
};

using HeightAt = std::function<double(double, double)>;

// ---------------------------------------------------------------------------------------------------------------- plateQuad
// landmark-place.ts:137
inline std::array<V3, 4> plateQuad(const PackedLandmark& l, double width, double height, double y, double proud = 0.06) {
  const auto& front = l.frontage;
  const double w = std::min(width, front.len * 0.85) / 2;
  const double h = height / 2;
  const double ax = -front.nz, az = front.nx;
  const double px = front.x + front.nx * proud, pz = front.z + front.nz * proud;
  return {V3{px - ax * w, y - h, pz - az * w}, V3{px + ax * w, y - h, pz + az * w}, V3{px + ax * w, y + h, pz + az * w}, V3{px - ax * w, y + h, pz - az * w}};
}

// ---------------------------------------------------------------------------------------------------------------- the corner signs
// signs.ts:1337 the wall a corner plaque goes on
inline std::optional<Spot> cornerWall(const BuildingIndex& index, XZ target, double dx, double dz, double rx, double rz, XZ junction, bool grounded = false) {   // grounded (port): not a storey that stands out over the pavement (rue de Rivoli): the plate hung in the air under it
  const double gx = std::floor(target.x / 100), gz = std::floor(target.z / 100);
  std::optional<Spot> best;
  double bestD = 7;
  for (int oz = -1; oz <= 1; oz++) {
    for (int ox = -1; ox <= 1; ox++) {
      auto it = index.find({gx + ox, gz + oz});
      if (it == index.end()) continue;
      for (const PackedBuilding* b : it->second) {
        if (grounded && b->minHeight.value_or(0) > 2) continue;
        const std::vector<XZ> ring = unpackPoints(b->ring);
        for (size_t i = 0; i < ring.size(); i++) {
          const XZ a = ring[i];
          const XZ c = ring[(i + 1) % ring.size()];
          const double ex = c.x - a.x, ez = c.z - a.z;
          const double len = jsHypot({ex, ez});
          if (len < 2) continue;
          const double nx = ez / len, nz = -ex / len;
          if (std::fabs((ex * dx + ez * dz) / len) < 0.8) continue;  // not along the street
          if (nx * rx + nz * rz > -0.6) continue;                     // not facing the carriageway
          const double t = std::max(0.0, std::min(1.0, ((target.x - a.x) * ex + (target.z - a.z) * ez) / (len * len)));
          const double d = jsHypot({target.x - (a.x + ex * t), target.z - (a.z + ez * t)});
          if (d >= bestD) continue;
          const double toA = jsHypot({a.x - junction.x, a.z - junction.z});
          const double toC = jsHypot({c.x - junction.x, c.z - junction.z});
          const double k = std::min(0.5, 0.6 / len);
          const double tt = toA < toC ? k : 1 - k;
          bestD = d;
          best = Spot{a.x + ex * tt, a.z + ez * tt, nx, nz, 0.6, b->id, 0, 0};
        }
      }
    }
  }
  return best;
}

// signs.ts:821 the plaques of the junctions in one tile, on the corner walls of the buildings round them
struct PlateAt { double building, x, z, nx, nz, y; };
/** `fit` (with real shops): where the plate goes on this building's wall: moves the spot, gives the plate's middle height; none: as the TS */
using PlateFit = std::function<std::optional<double>(Spot&)>;
inline int plaques(TextAtlas& atlas, const std::string& owner, const std::vector<const SignedJunction*>& junctions, const BuildingIndex& index,
                   const HeightAt& heightAt, std::vector<SignMesh>& meshes, const PlateFit& fit = {}, std::vector<PlateAt>* placedAt = nullptr) {
  PageOut out;
  int placed = 0;
  for (const SignedJunction* j : junctions) {
    for (const Arm& arm : j->arms) {
      std::optional<Cell> cell; if (!fit) { cell = atlas.acquire(arm.name, owner); if (!cell) continue; }
      const double dx = jsSin(arm.bearing), dz = jsCos(arm.bearing);
      const double rx = dz, rz = -dx;
      const double reach = arm.width / 2 + arm.walk;
      const XZ target{j->at.x + dx * (reach + 2.5) + rx * (reach + 0.5), j->at.z + dz * (reach + 2.5) + rz * (reach + 0.5)};
      std::optional<Spot> spot = cornerWall(index, target, dx, dz, rx, rz, j->at, (bool)fit);
      if (!spot) continue;
      const std::optional<double> own = fit ? fit(*spot) : std::nullopt;
      if (own && std::isnan(*own)) continue;   // (no free wall, or another tile's house)
      if (fit) { cell = atlas.acquire(arm.name, owner); if (!cell) continue; }
      const double y = own ? *own : heightAt(spot->x, spot->z) + 2.6;
      if (placedAt) placedAt->push_back({spot->building, spot->x, spot->z, spot->nx, spot->nz, y});
      const double w = 0.5, h = 0.25;
      const double ax = -spot->nz, az = spot->nx;
      const double px = spot->x + spot->nx * PLATE_STANDOFF, pz = spot->z + spot->nz * PLATE_STANDOFF;
      out.on(cell->page).quad({V3{px - ax * w, y - h, pz - az * w}, V3{px + ax * w, y - h, pz + az * w}, V3{px + ax * w, y + h, pz + az * w}, V3{px - ax * w, y + h, pz - az * w}},
                              V3{spot->nx, 0, spot->nz}, quadUV(*cell), PLAQUE_BLUE, 0);
      placed++;
    }
  }
  pageMeshes(out, atlas, "plaques:" + owner, meshes);
  return placed;
}

// signs.ts:762 the wayfinding posts of one tile
inline void wayfinding(TextAtlas& atlas, const std::string& owner, const std::vector<const SignedJunction*>& junctions, const std::vector<Destination>& dests,
                       const HeightAt& heightAt, std::vector<SignMesh>& meshes) {
  PageOut out;
  const Tint GREY{0.6, 0.62, 0.63}, WHITE{0.95, 0.95, 0.93};
  for (const SignedJunction* j : junctions) {
    bool narrow = false;
    for (const Arm& a : j->arms) if (a.width < 7) narrow = true;
    if (j->arms.size() < 4 || narrow) continue;
    if ((toInt32(jsRound(j->at.x * 7) * 73856093.0) ^ toInt32(jsRound(j->at.z * 7) * 19349663.0)) & 1) continue;
    struct Board { const Arm* arm; std::string name; };
    std::vector<Board> boards;
    for (const Arm& arm : j->arms) {
      const double dx = jsSin(arm.bearing), dz = jsCos(arm.bearing);
      std::optional<std::pair<std::string, double>> best;
      for (const Destination& d : dests) {
        const double vx = d.x - j->at.x, vz = d.z - j->at.z, dist = jsHypot({vx, vz});
        if (dist < 300 || dist > 3000) continue;
        const double off = jsAcos(std::max(-1.0, std::min(1.0, (vx * dx + vz * dz) / dist)));
        if (off > 3.141592653589793 / 6) continue;
        const double score = off + dist / 6000;
        if (!best || score < best->second) {
          std::string nm = d.name;  // d.name.replace(/ \(.*\)$/, '')
          if (!nm.empty() && nm.back() == ')') { const size_t p = nm.find(" ("); if (p != std::string::npos) nm = nm.substr(0, p); }
          best = std::make_pair(nm, score);
        }
      }
      bool dup = false;
      if (best) for (const Board& b : boards) if (b.name == best->first) dup = true;
      if (best && !dup) boards.push_back({&arm, best->first});
      if (boards.size() == 3) break;
    }
    if (boards.size() < 2) continue;
    const Arm& a0 = *boards[0].arm;
    const double d0x = jsSin(a0.bearing), d0z = jsCos(a0.bearing);
    const double reach = a0.width / 2 + a0.walk * 0.7;
    const double px = j->at.x + d0x * (reach + 1.5) + d0z * reach, pz = j->at.z + d0z * (reach + 1.5) - d0x * reach;
    const double g = heightAt(px, pz);
    const std::optional<Cell> post = atlas.acquire("|post", owner);
    if (!post) continue;
    for (const auto& nn : {std::array<double, 2>{1, 0}, std::array<double, 2>{0, 1}}) {
      const double nx = nn[0], nz = nn[1];
      const double ax = -nz * 0.05, az = nx * 0.05;
      for (double f : {1.0, -1.0}) {
        out.on(post->page).quad({V3{px - ax * f, g, pz - az * f}, V3{px + ax * f, g, pz + az * f}, V3{px + ax * f, g + 3.6, pz + az * f}, V3{px - ax * f, g + 3.6, pz - az * f}},
                                V3{nx * f, 0, nz * f}, quadUV(*post), GREY, 0);
      }
    }
    for (size_t i = 0; i < boards.size(); i++) {
      const Board& b = boards[i];
      const double dx = jsSin(b.arm->bearing), dz = jsCos(b.arm->bearing);
      const double w = 0.62, h = 0.155, y = g + 3.25 - (double)i * 0.4;
      const double cx = px + dx * (w + 0.06), cz = pz + dz * (w + 0.06);
      for (const auto& sd : {std::make_pair(1.0, "R"), std::make_pair(-1.0, "L")}) {
        const std::optional<Cell> cell = atlas.acquire(b.name + "|" + sd.second, owner);
        if (!cell) continue;
        const double side = sd.first;
        const double nx = dz * side, nz = -dx * side;
        const double ax = -nz, az = nx;
        const double ox = cx + nx * 0.02, oz = cz + nz * 0.02;
        out.on(cell->page).quad({V3{ox - ax * w, y - h, oz - az * w}, V3{ox + ax * w, y - h, oz + az * w}, V3{ox + ax * w, y + h, oz + az * w}, V3{ox - ax * w, y + h, oz - az * w}},
                                V3{nx, 0, nz}, quadUV(*cell), WHITE, 0);
      }
    }
  }
  pageMeshes(out, atlas, "wayfinding:" + owner, meshes);
}

using OnRoad = std::function<bool(double, double)>;
using ToPavement = std::function<XZ(double, double)>;
// signs.ts:1204 the street blades at the junctions of one tile
inline int blades(TextAtlas& atlas, const std::string& owner, const std::vector<const SignedJunction*>& junctions, const HeightAt& heightAt,
                  const OnRoad& onRoad, const ToPavement& toPavement, std::vector<SignMesh>& meshes) {
  const Tint green{0x0b / 255.0, 0x6b / 255.0, 0x3a / 255.0};
  const Tint pole{0.3, 0.32, 0.33};
  PageOut pages;
  int n = 0;
  for (const SignedJunction* j : junctions) {
    const Arm& a1 = j->arms[0];
    const Arm* a2p = nullptr;
    for (const Arm& a : j->arms) if (a.name != a1.name) { a2p = &a; break; }
    if (!a2p) continue;
    const Arm& a2 = *a2p;
    const std::optional<Cell> c1 = atlas.acquire(a1.name, owner);
    const std::optional<Cell> c2 = atlas.acquire(a2.name, owner);
    if (!c1 || !c2) continue;
    const std::array<V2, 4> blank = quadUV(atlas.blank(c1->page));
    MeshBuilder& out = pages.on(c1->page);
    const XZ d1{jsSin(a1.bearing), jsCos(a1.bearing)};
    const XZ d2{jsSin(a2.bearing), jsCos(a2.bearing)};
    double cx = d1.x + d2.x, cz = d1.z + d2.z;
    const double cl = jsHypot({cx, cz});
    if (cl < 0.2) continue;
    cx /= cl; cz /= cl;
    XZ n1{d2.x - (d2.x * d1.x + d2.z * d1.z) * d1.x, d2.z - (d2.x * d1.x + d2.z * d1.z) * d1.z};
    XZ n2{d1.x - (d1.x * d2.x + d1.z * d2.z) * d2.x, d1.z - (d1.x * d2.x + d1.z * d2.z) * d2.z};
    const double l1 = jsHypot({n1.x, n1.z}), l2 = jsHypot({n2.x, n2.z});
    double px = j->at.x + cx * (std::max(a1.width, a2.width) / 2 + 0.6) * 1.35;
    double pz = j->at.z + cz * (std::max(a1.width, a2.width) / 2 + 0.6) * 1.35;
    if (l1 > 0.3 && l2 > 0.3) {
      n1.x /= l1; n1.z /= l1; n2.x /= l2; n2.z /= l2;
      const double o1 = a1.width / 2 + (a1.walk > 0 ? 0.6 : 0.4), o2 = a2.width / 2 + (a2.walk > 0 ? 0.6 : 0.4);
      const double det = n1.x * n2.z - n1.z * n2.x;
      if (std::fabs(det) > 0.25) {
        const double sx = (o1 * n2.z - o2 * n1.z) / det, sz = (n1.x * o2 - n2.x * o1) / det;
        const double far = std::max(a1.width, a2.width) + 3;
        const double L = jsHypot({sx, sz});
        px = j->at.x + sx * std::min(1.0, far / L);
        pz = j->at.z + sz * std::min(1.0, far / L);
      }
    }
    bool clear = !onRoad(px, pz);
    for (int step = 0; step < 24 && !clear; step++) {
      px += cx * 0.5;
      pz += cz * 0.5;
      clear = !onRoad(px, pz);
    }
    if (!clear) continue;
    { const XZ q = toPavement(px, pz); px = q.x; pz = q.z; }
    if (onRoad(px, pz)) continue;
    {
      double reach = -INFINITY;
      for (const Arm& a : j->arms) reach = std::max(reach, a.width / 2);
      reach = reach * 1.35 + 0.4;
      std::vector<XZ> ring;
      for (const Arm& a : j->arms) {
        const double ux = jsSin(a.bearing), uz = jsCos(a.bearing), h = a.width / 2;
        const double cx2 = j->at.x + ux * reach, cz2 = j->at.z + uz * reach;
        ring.push_back({cx2 - uz * h, cz2 + ux * h});
        ring.push_back({cx2 + uz * h, cz2 - ux * h});
      }
      std::stable_sort(ring.begin(), ring.end(), [&](const XZ& p, const XZ& q) {
        return jsAtan2(p.x - j->at.x, p.z - j->at.z) - jsAtan2(q.x - j->at.x, q.z - j->at.z) < 0; });
      auto inHull = [&](double x, double z) {
        bool hit = false;
        for (size_t i = 0, k = ring.size() - 1; i < ring.size(); k = i++) {
          const XZ& a = ring[i]; const XZ& b = ring[k];
          if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
        }
        return hit;
      };
      for (int step = 0; step < 16 && inHull(px, pz); step++) { px += cx * 0.4; pz += cz * 0.4; }
      if (inHull(px, pz) || onRoad(px, pz)) continue;
    }
    const double g = heightAt(px, pz);
    const double top = 2.3 - 0.11;
    for (const auto& o : {std::array<double, 2>{1, 0}, std::array<double, 2>{0, 1}, std::array<double, 2>{-1, 0}, std::array<double, 2>{0, -1}}) {
      const double ox = o[0], oz = o[1];
      const double hx = oz * 0.04, hz = -ox * 0.04;
      const double fx = px + ox * 0.04, fz = pz + oz * 0.04;
      out.quad({V3{fx - hx, g, fz - hz}, V3{fx + hx, g, fz + hz}, V3{fx + hx, g + top, fz + hz}, V3{fx - hx, g + top, fz - hz}}, V3{ox, 0, oz}, blank, pole, 0);
    }
    const std::array<std::tuple<const Arm*, Cell, double>, 2> two{std::make_tuple(&a1, *c1, 2.3), std::make_tuple(&a2, *c2, 2.55)};
    for (const auto& t : two) {
      const Arm& arm = *std::get<0>(t);
      const Cell& cell = std::get<1>(t);
      const double y = std::get<2>(t);
      const double ax = jsSin(arm.bearing), az = jsCos(arm.bearing);
      const double w = 0.45, h = 0.11;
      MeshBuilder& on = pages.on(cell.page);
      on.quad({V3{px - ax * w, g + y - h, pz - az * w}, V3{px + ax * w, g + y - h, pz + az * w}, V3{px + ax * w, g + y + h, pz + az * w}, V3{px - ax * w, g + y + h, pz - az * w}},
              V3{az, 0, -ax}, quadUV(cell), green, 0);
      const double bx = -az * 0.01, bz = ax * 0.01;
      on.quad({V3{px + ax * w + bx, g + y - h, pz + az * w + bz}, V3{px - ax * w + bx, g + y - h, pz - az * w + bz}, V3{px - ax * w + bx, g + y + h, pz - az * w + bz},
               V3{px + ax * w + bx, g + y + h, pz + az * w + bz}}, V3{-az, 0, ax}, quadUV(cell), green, 0);
    }
    n++;
  }
  pageMeshes(pages, atlas, "blades:" + owner, meshes);
  return n;
}

// ---------------------------------------------------------------------------------------------------------------- landmark plates
// signs.ts:1051
inline Tint KIND_COLOUR(const std::string& k) {
  if (k == "church") return {0.45, 0.28, 0.55};
  if (k == "school") return {0.9, 0.55, 0.15};
  if (k == "museum") return {0.2, 0.4, 0.75};
  if (k == "civic") return {0.72, 0.18, 0.16};
  if (k == "shop") return {0.2, 0.55, 0.3};
  if (k == "historic") return {0.55, 0.4, 0.25};
  return {0.45, 0.47, 0.5};
}
// signs.ts:1097 the plates and totems of the named buildings in one tile
inline int landmarkPlates(TextAtlas& atlas, const std::string& owner, const RegionSigns& reg, const std::vector<const PackedLandmark*>& list,
                          const HeightAt& heightAt, std::vector<SignMesh>& meshes) {
  const Tint tint = hexColour(reg.plateFill);
  PageOut pages;
  int shown = 0;
  for (const PackedLandmark* l : list) {
    const std::optional<Cell> got = atlas.acquire(l->name, owner);
    if (!got) continue;
    shown++;
    MeshBuilder& out = pages.on(got->page);
    const std::array<V2, 4> plain = quadUV(atlas.blank(got->page));
    const auto& f = l->frontage;
    const Cell& c = *got;
    const double w = l->tier == 1 ? 2.4 : 1.8;
    const double h = l->tier == 1 ? 0.5 : 0.45;
    const double y = heightAt(f.x, f.z) + 3.5;
    const std::array<V3, 4> q = plateQuad(*l, w, h, y);
    out.quad(q, V3{f.nx, 0, f.nz}, {V2{c.u0, c.v1}, V2{c.u1, c.v1}, V2{c.u1, c.v0}, V2{c.u0, c.v0}}, tint, 0);
    const double ax = -f.nz, az = f.nx;
    const double s = h * 0.62;
    const double lx = q[0][0] - ax * (0.05 + s / 2) + f.nx * 0.012;
    const double lz = q[0][2] - az * (0.05 + s / 2) + f.nz * 0.012;
    out.quad({V3{lx - ax * s / 2, y - s / 2, lz - az * s / 2}, V3{lx + ax * s / 2, y - s / 2, lz + az * s / 2}, V3{lx + ax * s / 2, y + s / 2, lz + az * s / 2},
              V3{lx - ax * s / 2, y + s / 2, lz - az * s / 2}}, V3{f.nx, 0, f.nz}, plain, KIND_COLOUR(l->kind), 0);
    if (l->tier == 1 && l->totem) {
      const double tx = (*l->totem)[0], tz = (*l->totem)[1];
      const double g = heightAt(tx, tz);
      const double hw = 0.13, hd = 0.05;
      const Tint post{0.14, 0.15, 0.16};
      for (double sgn : {1.0, -1.0}) {
        const double fx = tx + ax * hd * sgn, fz = tz + az * hd * sgn;
        auto p = [&](double dn, double yy) { return V3{fx + f.nx * dn, g + yy, fz + f.nz * dn}; };
        out.quad({p(-hw * sgn, 0), p(hw * sgn, 0), p(hw * sgn, 2.2), p(-hw * sgn, 2.2)}, V3{ax * sgn, 0, az * sgn}, plain, post, 0);
        auto pn = [&](double dn, double yy) { return V3{fx + ax * 0.004 * sgn + f.nx * dn, g + yy, fz + az * 0.004 * sgn + f.nz * dn}; };
        out.quad({pn(-hw * 0.8 * sgn, 0.35), pn(hw * 0.8 * sgn, 0.35), pn(hw * 0.8 * sgn, 2.05), pn(-hw * 0.8 * sgn, 2.05)}, V3{ax * sgn, 0, az * sgn},
                 {V2{c.u0, c.v1}, V2{c.u0, c.v0}, V2{c.u1, c.v0}, V2{c.u1, c.v1}}, tint, 0);
      }
      for (double sgn : {1.0, -1.0}) {
        const double px = tx + f.nx * hw * sgn, pz = tz + f.nz * hw * sgn;
        out.quad({V3{px - ax * hd, g, pz - az * hd}, V3{px + ax * hd, g, pz + az * hd}, V3{px + ax * hd, g + 2.2, pz + az * hd}, V3{px - ax * hd, g + 2.2, pz - az * hd}},
                 V3{f.nx * sgn, 0, f.nz * sgn}, plain, post, 0);
      }
    }
  }
  pageMeshes(pages, atlas, "plates:" + owner, meshes);
  return shown;
}

// ---------------------------------------------------------------------------------------------------------------- hanging signs
struct Hung {  // signs.ts:865
  Spot spot; const DrawnWall* wall = nullptr; BoardSlot slot; std::string name; Tint tint{}; double ink = 0; double ground = 0, fascia = 0;
  std::string kind; bool real = false;
  std::string trade;  // a claimed real place's trade (pois.hpp); empty: not known
  int source = -1;  // pois::Poi::source of a claimed place
  double t0 = 0, t1 = 0;  // the stretch of the wall that is this shop's; both 0: not known
  bool oldWay = false;  // a name hung as before pois.bin (any wall by it)
  double hh = 0.42;     // half the board's height
  int span = -1;        // a decided wall's: which of its shops (its sign and blade are shop_signs.hpp's to draw)
};
// signs.ts:902
inline uint32_t hashSpot(const Spot& s) {
  int32_t x = imul((double)(toInt32(jsRound(s.x * 10)) ^ imul(jsRound(s.z * 10), (double)0x27d4eb2d)), (double)0x9e3779b1u);
  x ^= (int32_t)((uint32_t)x >> 15);
  return (uint32_t)x;
}
// signs.ts:893
inline double bladeRank(const Hung& h) {
  const uint32_t pick = hashSpot(h.spot) % 100;
  if (isPharmacie(h.name) || hasTabac(h.name) || h.trade == "pharmacie" || h.trade == "tabac") return 4;
  if (!h.real) return pick < 8 ? 1 : 0;
  if (h.kind == "culture") return 3;
  if (h.kind == "food") return 2.5;
  return pick < 50 ? 2 : 0;
}
// signs.ts:1042 the name's first word worth reading
inline std::string firstWord(const std::string& name) {
  const std::vector<uint32_t> s = codepoints(toUpper(name));
  std::vector<std::string> words;
  std::string cur;
  auto sep = [](uint32_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v' || c == 0xa0 || c == 0x2019 || c == '\'' || c == '-' ||
                                     c == 0x1680 || (c >= 0x2000 && c <= 0x200a) || c == 0x2028 || c == 0x2029 || c == 0x202f || c == 0x205f || c == 0x3000 || c == 0xfeff; };
  for (uint32_t c : s) {
    if (sep(c)) { if (!cur.empty()) words.push_back(cur); cur.clear(); }
    else putUtf8(cur, c);
  }
  if (!cur.empty()) words.push_back(cur);
  for (const std::string& w : words) {
    if (jsLength(w) < 3) continue;
    bool stop = false;
    for (const char* x : {"LES", "DES", "DU", "DE", "LA", "LE", "THE", "AND", "AUX"}) if (w == x) stop = true;
    if (!stop) return w;
  }
  return !words.empty() ? words[0] : name;
}
// signs.ts:939
inline int projectingSigns(TextAtlas& atlas, const std::string& owner, const std::vector<Hung>& hung, std::vector<SignMesh>& meshes, long* drops = nullptr) {
  struct Ranked { const Hung* h; double r; };
  std::vector<Ranked> ranked;
  for (const Hung& h : hung) { if (h.span >= 0) continue; const double r = bladeRank(h); if (r > 0) ranked.push_back({&h, r}); }
  std::stable_sort(ranked.begin(), ranked.end(), [](const Ranked& a, const Ranked& b) { return b.r - a.r < 0; });
  struct Chosen { const Hung* h; BladeAt at; };
  std::vector<Chosen> chosen;
  for (const Ranked& rk : ranked) {
    const Hung& h = *rk.h;
    bool close = false;
    for (const Chosen& c : chosen) if (jsHypot({c.h->spot.x - h.spot.x, c.h->spot.z - h.spot.z}) < BLADE_GAP) { close = true; break; }
    if (close) continue;
    const std::optional<BladeAt> at = bladeSlot(*h.wall, h.slot);
    if (at) chosen.push_back({&h, *at});
    else if (drops) (*drops)++;
  }
  auto special = [](const Hung& h) -> int { return isPharmacie(h.name) || h.trade == "pharmacie" ? 1 : hasTabac(h.name) || h.trade == "tabac" ? 2 : 0; };  // 1 cross, 2 carotte
  auto text = [](const std::string& name) { const std::string up = toUpper(name); return jsLength(up) <= 16 ? up : firstWord(name); };
  const Cell blankCell = atlas.blank(0);
  const Tint iron{0.1, 0.1, 0.11}, green{0.1, 0.72, 0.3}, red{0.78, 0.12, 0.08};
  PageOut pages;
  int n = 0;
  for (const Chosen& ch : chosen) {
    const Hung& h = *ch.h;
    const int kind = special(h);
    const std::optional<Cell> got = kind ? std::optional<Cell>(blankCell) : atlas.acquire(text(h.name), owner);
    if (!got) continue;
    const Cell i = *got;
    const Cell blank = atlas.blank(got->page);
    MeshBuilder& out = pages.on(got->page);
    const Spot& s = h.spot;
    const double ax = -s.nz, az = s.nx;
    const BladeAt& at = ch.at;
    const double along = at.t - h.slot.t;
    const double bx = s.x + ax * along, bz = s.z + az * along;
    const double y0 = at.y0;
    auto p = [&](double o, double yy, double a = 0) { return V3{bx + s.nx * o + ax * a, yy, bz + s.nz * o + az * a}; };
    auto panel = [&](double o0, double o1, double ya, double yb, const Cell& cell, const Tint& tint, double inkCode = 0) {
      const double k = contrastInk(tint, inkCode);
      out.quad({p(o0, ya, 0.01), p(o1, ya, 0.01), p(o1, yb, 0.01), p(o0, yb, 0.01)}, V3{ax, 0, az}, quadUV(cell), tint, k);
      out.quad({p(o1, ya, -0.01), p(o0, ya, -0.01), p(o0, yb, -0.01), p(o1, yb, -0.01)}, V3{-ax, 0, -az}, quadUV(cell), tint, k);
    };
    double top = 0, reach = 0;
    if (kind == 1) {
      const double yc = y0 + 0.5;
      panel(0.3, 1.2, yc - 0.15, yc + 0.15, blank, green);
      panel(0.6, 0.9, yc - 0.45, yc + 0.45, blank, green);
      top = yc + 0.45;
      reach = 1.05;
    } else if (kind == 2) {
      const double cx = 0.75, yb = y0, yt = y0 + 1.1, ym = (yb + yt) / 2, w = 0.32;
      for (const auto& dd : {std::array<double, 2>{1, 0}, std::array<double, 2>{0, 1}}) {
        const double dx = dd[0], dz = dd[1];
        auto atp = [&](double o, double a, double yy) { return V3{bx + s.nx * (cx + o * dx) + ax * a * dz, yy, bz + s.nz * (cx + o * dx) + az * a * dz}; };
        auto edge = [&](double k) { return dx != 0 ? atp(k * w, 0, ym) : atp(0, k * w, ym); };
        const V3 top3 = atp(0, 0, yt), bot3 = atp(0, 0, yb);
        const V3 nrm = dx != 0 ? V3{ax, 0, az} : V3{s.nx, 0, s.nz};
        const V3 neg{-nrm[0], 0, -nrm[2]};
        out.quad({edge(-1), edge(1), top3, top3}, nrm, quadUV(blank), red, 0);
        out.quad({edge(1), edge(-1), top3, top3}, neg, quadUV(blank), red, 0);
        out.quad({edge(1), edge(-1), bot3, bot3}, nrm, quadUV(blank), red, 0);
        out.quad({edge(-1), edge(1), bot3, bot3}, neg, quadUV(blank), red, 0);
      }
      top = yt;
      reach = 0.75;
    } else {
      panel(0.18, 0.98, y0, y0 + 1.6, Cell{i.page, i.u1, i.v0, i.u0, i.v1}, h.tint, h.ink);
      panel(0.14, 1.02, y0 - 0.04, y0, blank, iron);
      panel(0.14, 1.02, y0 + 1.6, y0 + 1.64, blank, iron);
      top = y0 + 1.64;
      reach = 1.02;
    }
    panel(0, reach + 0.05, top + 0.02, top + 0.09, blank, iron);
    const double gap = kind == 1 ? 0.28 : kind == 2 ? 0.4 : 0.16;
    out.quad({p(0, top - 0.55, 0.012), p(0.05, top - 0.57, 0.012), p(gap, top + 0.02, 0.012), p(gap - 0.06, top + 0.02, 0.012)}, V3{ax, 0, az}, quadUV(blank), iron, 0);
    n++;
  }
  pageMeshes(pages, atlas, "words:" + owner, meshes);
  return n;
}

// ---------------------------------------------------------------------------------------------------------------- which places, where
// signs.ts:1384 which places get a sign: round-robin over 70 m cells
inline std::vector<const PackedPoi*> pick(const std::vector<PackedPoi>& pois, int capacity) {
  auto rank = [](const std::string& k) { return k == "culture" ? 0 : k == "food" ? 1 : k == "service" ? 2 : 3; };
  const double CELL = 70;
  std::vector<std::pair<std::string, std::vector<const PackedPoi*>>> cells;  // a Map: insertion order
  std::unordered_map<std::string, size_t> at;
  for (const PackedPoi& p : pois) {
    const std::string k = jsNumberToString(std::floor(p.x / CELL)) + "," + jsNumberToString(std::floor(p.z / CELL));
    auto it = at.find(k);
    if (it == at.end()) { at[k] = cells.size(); cells.push_back({k, {&p}}); }
    else cells[it->second].second.push_back(&p);
  }
  for (auto& c : cells) std::stable_sort(c.second.begin(), c.second.end(), [&](const PackedPoi* a, const PackedPoi* b) { return rank(a->kind) - rank(b->kind) < 0; });
  std::vector<const PackedPoi*> out;
  for (size_t round = 0; (int)out.size() < capacity; round++) {
    int added = 0;
    for (auto& c : cells) {
      if (round >= c.second.size() || (int)out.size() >= capacity) continue;
      out.push_back(c.second[round]);
      added++;
    }
    if (added == 0) break;
  }
  return out;
}
// signs.ts:1419 a building's shopfront: its longest wall that faces a street across a pavement
inline std::optional<Spot> frontage(const PackedBuilding& b, const StreetIndex& streets) {
  const std::vector<XZ> ring = unpackPoints(b.ring);
  std::optional<Spot> best;
  double bestLen = 4;
  for (size_t i = 0; i < ring.size(); i++) {
    const XZ a = ring[i];
    const XZ c = ring[(i + 1) % ring.size()];
    const double ex = c.x - a.x, ez = c.z - a.z;
    const double len = jsHypot({ex, ez});
    if (len < bestLen) continue;
    const double mx = (a.x + c.x) / 2, mz = (a.z + c.z) / 2;
    const double nx = ez / len, nz = -ex / len;
    if (!facesStreet(streets, mx, mz, nx, nz)) continue;
    bestLen = len;
    best = Spot{mx, mz, nx, nz, std::min(3.2, len * 0.6), b.id, 0, 0};
  }
  return best;
}

// ---------------------------------------------------------------------------------------------------------------- the real places' bays
struct Bay { const DrawnWall* w; double t0, t1; bool drawn; int span = -1; const void* who = nullptr; };  // span: which of the wall's (DrawnWall::spans) it is of; who: the place whose
/** the bays of a building's street walls: its drawn shopfront bays, and the rest of each ground storey cut into stretches */
inline std::vector<Bay> streetBays(const std::vector<DrawnWall>& walls, const std::function<const OpenFront&()>& open) {
  std::vector<Bay> out;
  for (const DrawnWall& w : walls) {
    if (!w.groundTop || w.len < 2.4) continue;
    const Frame f = wallFrame(w);
    for (const auto& s : w.shops) if (const int i = spanAt(w.spans, (s[0] + s[1]) / 2); i >= 0) out.push_back({&w, s[0], s[1], true, i, w.spans[(size_t)i].who});  // (the places put it there)
    if (w.decided && w.shops.empty()) continue;
    if (!open()((w.ax + w.bx) / 2, (w.az + w.bz) / 2, f.nx, f.nz)) continue;
    for (const auto& s : w.shops) if (spanAt(w.spans, (s[0] + s[1]) / 2) < 0) out.push_back({&w, s[0], s[1], true});
    if (w.decided) continue;  // (a decided wall has its windows where its shops are: no board on plain wall)
    const int n = std::max(1, (int)std::floor(w.len / POI_CLAIM.virtualBay));
    for (int i = 0; i < n; i++) {
      const double t0 = w.len * i / n, t1 = w.len * (i + 1) / n;
      bool shop = false;
      for (const auto& s : w.shops) if (overlaps(t0, t1, s[0], s[1])) shop = true;
      if (!shop) out.push_back({&w, t0, t1, false});
    }
  }
  return out;
}

/** walls no place decided (labels, landmarks' neighbours) but with real shops: a low board in the head of the painted bay a..b, clear of everything; none where it does not fit */
TUNE(double, LOW_BOARD, 0.2); TUNE(double, LOW_OUT, 0.06);
inline std::optional<BoardSlot> fasciaSlot(const DrawnWall& w, double a, double b, const std::vector<WallObstacle>& extra, const std::vector<PlateAt>& plates) {
  if (!w.groundTop) return std::nullopt;
  const double y = *w.groundTop - 0.06 - LOW_BOARD; a = std::max(a, 0.0) + 0.1; b = std::min(b, w.len) - 0.1; const double half = std::min(b - a, 3.2) / 2, t = (a + b) / 2; if (half < 0.5) return std::nullopt;
  const Frame f = wallFrame(w);
  for (const auto* l : {&w.obstacles, &extra}) for (const WallObstacle& o : *l) if (overlaps(t - half, t + half, o.t0, o.t1) && overlaps(y - LOW_BOARD, y + LOW_BOARD, o.y0, o.y1)) return std::nullopt;
  for (const PlateAt& q : plates) { const double qt = (q.x - w.ax) * f.ux + (q.z - w.az) * f.uz; if (std::fabs((q.x - w.ax) * f.nx + (q.z - w.az) * f.nz) < 0.5 && overlaps(t - half, t + half, qt - 0.52, qt + 0.52) && overlaps(y - LOW_BOARD, y + LOW_BOARD, q.y - 0.27, q.y + 0.27)) return std::nullopt; }
  return BoardSlot{t, y, half * 2};
}

// ---------------------------------------------------------------------------------------------------------------- the layer
struct Counts { int count = 0, plaques = 0, named = 0, blank = 0, projecting = 0, noRoom = 0, unrecorded = 0;
  int fronted = 0, onBay = 0, onWall = 0, fallback = 0; std::array<int, 9> bySource{};
  int bays = 0, bayShop = 0, bayTrade = 0, bayJoined = 0, bayPlain = 0, bayShut = 0, bayNobody = 0, bayUnsigned = 0, bayless = 0; };  // real places: with a front, hung on a drawn bay / on plain wall, by source
struct Result {
  std::vector<SignMesh> meshes;
  Counts c;
  std::vector<Hung> hung;
  struct Room { double x, z, half, nx, nz; std::string name, trade; }; std::vector<Room> rooms;  // shop windows with no board whose trade is known all the same: the room behind the glass is theirs
  struct Fascia { const DrawnWall* wall; shop_wish::Span span; std::string name; bool named; }; struct Painted { const DrawnWall* wall; std::string name; uint32_t seed; }; std::vector<Painted> painted; std::vector<Fascia> fascias;  // the decided walls' shops, each with what its sign says (shop_signs.hpp draws it)
  std::vector<PlateAt> plates;  // street name plates
  std::set<double> waitFor;  // buildings with no drawn walls yet (signs.ts stale())
  long bladeDrops = 0;
};
/** what the layer reads of the tile: the 3x3's buildings and edges, the tile's own pois and landmarks */
struct TileIn {
  std::string key;
  std::vector<const PackedBuilding*> buildings;
  std::vector<const PackedEdge*> edges;
  const std::vector<PackedPoi>* pois = nullptr;
  const std::vector<PackedLandmark>* landmarks = nullptr;
  const poi_fronts::Tile* fronts = nullptr;  // what the buildings were built by (poi_fronts.hpp Decider), where they were; null: worked out here
  const pois::Index* places = nullptr;  // the real shops (pois.hpp); null or empty: the tile's own pois as the TS does
};
/** DRAWN_WALLS.get(id): nullptr where the building has no record */
using WallsOf = std::function<const std::vector<DrawnWall>*(double)>;

// signs.ts:396
struct Signs {
  RegionSigns reg;
  std::set<double> noSign;
  std::vector<Invented> invented, chinatown, wharf;
  std::function<bool(double, double)> inPark;
  std::function<bool(double, double)> inChinatown;  // districtOf(x, z) === 'zh'
  std::unordered_map<std::string, std::vector<SignedJunction>> junctionsIn;
  std::vector<Destination> destinations;  // signs.ts:429
  double TILE = 200;

  // signs.ts:440
  Signs(const std::string& cityId, const RegionSigns& r, const std::vector<SignedJunction>& junctions, std::set<double> noSign_ = {},
        std::function<bool(double, double)> inPark_ = {}, std::function<bool(double, double)> zh = {}, double tile = 200)
      : reg(r), noSign(std::move(noSign_)), inPark(std::move(inPark_)), inChinatown(std::move(zh)), TILE(tile) {
    uint32_t seed = 0x5eed;
    for (uint16_t ch : utf16(cityId)) seed = (seed ^ ch) * 0x01000193u;
    invented = inventShopNames(reg.shopNames, INVENTED, seed);
    chinatown = inventShopNames("zh", 120, seed ^ 0x2au);
    wharf = inventShopNames("wharf", 120, seed ^ 0x3bu);
    for (const SignedJunction& j : junctions) junctionsIn[jsNumberToString(std::floor(j.at.x / TILE)) + "," + jsNumberToString(std::floor(j.at.z / TILE))].push_back(j);
  }

  /** a name for the front nobody knows (shop_names_sf.hpp) */
  static shop_names_sf::Name inventedAt(shop_names_sf::Namer& names, const pois::Index& ix, double x, double z, const std::string& trade, const std::string& label, double wide = 9) {
    static const bool off = std::getenv("BARE_NAMES") != nullptr; if (off) return {label, ""};   // (as before, to compare)
    return names.at(ix.originLat + z / 110990, ix.originLon + x / (111320 * std::cos(ix.originLat * 0.017453292519943295)), x, z, trade, label, wide);
  }
  /** the shops of a decided building's walls: who hangs what (shop_signs.hpp draws them), and the count */
  static void hangSpans(const PackedBuilding& b, const std::vector<DrawnWall>& walls, bool french, Result& R, Counts& c, int& placed, shop_names_sf::Namer& names, const pois::Index* ix = nullptr) {
    std::string painted; int blanks = 0;
    for (const DrawnWall& w : walls) {
      const Frame f = wallFrame(w);
      for (size_t i = 0; i < w.spans.size(); i++) {
        shop_wish::Span s = w.spans[i]; const pois::Poi* p = static_cast<const pois::Poi*>(s.who); c.bays += s.bays;
        std::string name; bool named = false;
        if (s.shut) { c.bayShut += s.bays; if (shop_wish::chance(s.seed, 51) < poi_bays::LET) name = french ? "À louer" : "For Lease"; }
        else if (p) { name = p->shown(); s.han = p->han; named = p->source != 8; (named ? c.bayShop : c.bayTrade)++; c.bayJoined += s.bays - 1; c.onBay++; c.bySource[(size_t)std::min(8, p->source)]++; }
        else { c.bayPlain += s.bays; for (const auto& k : poi_bays::kinds(french)) if (k.trade == s.trade) name = k.labels[(size_t)(shop_wish::chance(s.seed, 52) * (double)k.labels.size()) % k.labels.size()];
          if (!french && ix && !name.empty()) { const double t = (s.t0 + s.t1) / 2; const auto n = inventedAt(names, *ix, w.ax + f.ux * t, w.az + f.uz * t, s.trade, name, s.t1 - s.t0); name = n.text; s.han = n.han; } }
        if (french && ix && !named && !s.shut && !name.empty()) { const double t = (s.t0 + s.t1) / 2; name = inventedAt(names, *ix, w.ax + f.ux * t, w.az + f.uz * t, s.trade, name, s.t1 - s.t0).text; }
        for (const PlateAt& q : R.plates) {  // a street name plate on this fascia: the sign gives way
          const double t = (q.x - w.ax) * f.ux + (q.z - w.az) * f.uz; if (q.building != b.id || q.nx * f.nx + q.nz * f.nz < 0.99 || t + 0.6 < s.t0 || t - 0.6 > s.t1) continue;
          double a = s.sign.t - s.sign.hw, e = s.sign.t + s.sign.hw; if (t < (s.t0 + s.t1) / 2) a = std::max(a, t + 0.6); else e = std::min(e, t - 0.6);
          if (t > s.t1 - 1.5) s.sign.blade = false;
          if (e - a < 0.8) s.sign.shape = shop_wish::Sign::None; else { s.sign.t = (a + e) / 2; s.sign.hw = (e - a) / 2; }
        }
        for (auto o = R.fascias.rbegin(); o != R.fascias.rend() && o->wall == &w; ++o)   // one name, one board: the next bay of the same name within 1 m stays blank
          if (o->span.sign.shape != shop_wish::Sign::None && o->name == name && std::fabs(o->span.sign.t - s.sign.t) - o->span.sign.hw - s.sign.hw < 1) s.sign.shape = shop_wish::Sign::None;
        R.fascias.push_back({&w, s, name, named});
        if (name.empty()) continue;
        if (s.sign.shape == shop_wish::Sign::None) c.bayUnsigned += s.bays; else placed++;
        if (s.shut) continue;
        Hung h; const double t = (s.t0 + s.t1) / 2; h.spot = Spot{w.ax + f.ux * t, w.az + f.uz * t, f.nx, f.nz, s.sign.hw * 2, b.id, 0, 0}; h.wall = &w; h.slot = {s.sign.t, w.base + s.sign.y, s.sign.hw * 2}; h.hh = s.sign.hh;
        h.name = name; h.ground = w.base; h.fascia = s.sign.y; h.kind = pois::kindOf(s.trade); h.real = named; h.trade = s.trade; h.source = p ? p->source : -1; h.t0 = s.t0; h.t1 = s.t1; h.span = (int)i;
        R.hung.push_back(h); if (named && !french && painted.empty() && signs::jsLength(name) <= 22) painted = name;
      }
    }
    if (!painted.empty()) for (const DrawnWall& w : walls) if (w.blank && blanks++ < 3) R.painted.push_back({&w, painted, (uint32_t)(int64_t)b.id * 2654435761u});
  }

  // signs.ts:468
  Result build(Atlases& A, const TileIn& near, double rx0, double rz0, double rx1, double rz1, const HeightAt& heightAt, const WallsOf& wallsOf) const {
    Result R;
    Counts& c = R.c;
    const std::string& k = near.key;
    const BuildingIndex index = buildingIndex(near.buildings);
    std::vector<const SignedJunction*> js;
    if (auto it = junctionsIn.find(k); it != junctionsIn.end())
      for (const SignedJunction& j : it->second) if (!(inPark && inPark(j.at.x, j.at.z))) js.push_back(&j);
    if (A.corners && (!js.empty() || (near.places && !near.places->empty()))) {
      if (reg.streetSigns == "plaque") {
        // With real shops: a tile hangs the plates of its OWN houses, whichever junction they belong to: only their walls are known for certain (a neighbour's may not be built yet, and the plate then lay on
        // his shop). At the corner on free stone 2.4 to 3.5 m up; where a shop fills it, over the fascia; else none (wall_taken.hpp: never on glass, a sign or a ledge).
        const bool real = near.places && !near.places->empty(); std::vector<const SignedJunction*> round = js;
        std::set<double> mine; if (real) for (const PackedBuilding* b : near.buildings) { double cx = 0, cz = 0; const size_t n = b->ring.size() / 2; for (size_t i = 0; i < n; i++) { cx += b->ring[i * 2]; cz += b->ring[i * 2 + 1]; } const XZ m{cx / n, cz / n}; if (m.x >= rx0 && m.x < rx1 && m.z >= rz0 && m.z < rz1) mine.insert(b->id); }
        if (real) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (dx || dz) if (auto it = junctionsIn.find(tileKeyStr(std::floor(rx0 / TILE + .5) + dx, std::floor(rz0 / TILE + .5) + dz)); it != junctionsIn.end())
          for (const SignedJunction& q : it->second) if (!(inPark && inPark(q.at.x, q.at.z))) round.push_back(&q);
        const PlateFit fit = [&](Spot& s) -> std::optional<double> {
          const double none = std::nan(""); if (!mine.count(s.building)) return none; const std::vector<DrawnWall>* ws = wallsOf(s.building); if (!ws) return none;
          for (const DrawnWall& w : *ws) {
            const Frame f = wallFrame(w); const double t = (s.x - w.ax) * f.ux + (s.z - w.az) * f.uz;
            if (f.nx * s.nx + f.nz * s.nz < 0.99 || t < 0 || t > w.len || std::fabs((s.x - w.ax) * f.nx + (s.z - w.az) * f.nz) > 0.3) continue;
            std::vector<wall_taken::Box> all = wall_taken::of(w); double over = 0; const double side = t < w.len / 2 ? 1 : -1, e = side > 0 ? 0 : w.len, wall = w.top - w.base;
            for (const PlateAt& q : R.plates) if (std::fabs((q.x - w.ax) * f.nx + (q.z - w.az) * f.nz) < 0.5) { const double a = (q.x - w.ax) * f.ux + (q.z - w.az) * f.uz, y = q.y - w.base; all.push_back({a - .52, a + .52, y - .27, y + .27}); }
            for (const auto& b : all) if (b.y0 < 1 && b.t0 < std::max(e, e + side * 1.4) && b.t1 > std::min(e, e + side * 1.4) && b.y1 < 6.5) over = std::max(over, b.y1);
            const double foot = heightAt(s.x, s.z) - w.base;
            for (const double y : {foot + 2.6, foot + 3.0, foot + 3.4, over + .30, over + .45, over + .65}) for (const double k : {.58, .75, .95}) {
              const double tt = e + side * k; if (y > wall - .3 || y < foot + 2.3 || tt < .52 || tt > w.len - .52 || !wall_taken::clear(all, {tt - .52, tt + .52, y - .27, y + .27})) continue;
              const double o = .05 - PLATE_STANDOFF; s.x = w.ax + f.ux * tt + f.nx * o; s.z = w.az + f.uz * tt + f.nz * o; return w.base + y;
            }
            return none;
          }
          return none;
        };
        c.plaques = plaques(*A.corners, k, real ? round : js, index, heightAt, R.meshes, real ? fit : PlateFit{}, &R.plates);
      } else {
        std::vector<PackedEdge> surf;
        for (const PackedEdge* e : near.edges) if (onSurface(*e)) surf.push_back(*e);
        const Carriageways roads(surf);
        c.plaques = blades(*A.corners, k, js, heightAt, [&roads](double x, double z) { return roads.inside(x, z, 0.5); },
                           [&roads](double x, double z) { const CwPoint q = roads.toPavement(x, z); return XZ{q.x, q.z}; }, R.meshes);
      }
    }
    if (!destinations.empty() && !js.empty()) {
      if (!A.way) A.way = wayfindingAtlas();
      wayfinding(*A.way, k, js, destinations, heightAt, R.meshes);
    }
    std::vector<const PackedLandmark*> lms;
    if (near.landmarks) for (const PackedLandmark& l : *near.landmarks) if (!noSign.count(l.id)) lms.push_back(&l);
    c.named = landmarkPlates(A.plates, k, reg, lms, heightAt, R.meshes);

    static const std::vector<PackedPoi> none;
    const bool real = near.places && !near.places->empty();  // pois.bin's places claim bays first; the tile's own only fill in after
    const std::vector<const PackedPoi*> chosen = pick(near.pois ? *near.pois : none, PER_TILE);
    PageOut pages;
    auto inTile = [&](double x, double z) { return x >= rx0 && x < rx1 && z >= rz0 && z < rz1; };
    auto centreOf = [](const PackedBuilding& b) {
      double x = 0, z = 0;
      for (size_t i = 0; i < b.ring.size(); i += 2) { x += b.ring[i]; z += b.ring[i + 1]; }
      return XZ{x / (double)(b.ring.size() / 2), z / (double)(b.ring.size() / 2)};
    };
    int placed = 0;
    std::unordered_map<double, const PackedBuilding*> byId;
    for (const PackedBuilding* b : near.buildings) byId[b->id] = b;
    std::unordered_map<double, std::optional<FacadePlan>> plans;
    auto planOf = [&](double id) -> const FacadePlan* {
      auto bi = byId.find(id);
      if (bi == byId.end()) return nullptr;
      auto pi = plans.find(id);
      if (pi == plans.end()) {
        const PackedBuilding& b = *bi->second;
        Osm osm; osm.levels = b.levels; osm.height = b.height; osm.minHeight = b.minHeight; osm.noShops = b.noShops; osm.tiny = tinyHouse(b);
        auto pal = reg.palettes.find(b.style);
        pi = plans.emplace(id, planFacade(b.style, b.id, osm, pal == reg.palettes.end() ? nullptr : &pal->second)).first;
      }
      return &*pi->second;
    };
    std::set<double>& waitFor = R.waitFor;
    std::set<double> signed_;
    std::vector<Hung>& hung = R.hung;
    const bool french = reg.roadPaint == "paris";
    std::map<const DrawnWall*, std::vector<WallObstacle>> onWall;
    struct Settled { Spot spot; BoardSlot slot; };
    auto settle = [&](const DrawnWall& w, double t, double width, double building) -> std::optional<Settled> {
      std::vector<WallObstacle>& extra = onWall[&w];
      const Frame f = wallFrame(w);
      const std::optional<BoardSlot> slot = boardSlot(w, t, width, extra, [&](double u) { return heightAt(w.ax + f.ux * u + f.nx, w.az + f.uz * u + f.nz); });
      if (!slot) { c.noRoom++; return std::nullopt; }
      extra.push_back(boardObstacle(*slot));
      return Settled{Spot{w.ax + f.ux * slot->t, w.az + f.uz * slot->t, f.nx, f.nz, slot->width, building, 0, 0}, *slot};
    };
    auto ptrs = [](const std::vector<DrawnWall>& v, bool shopsOnly) {
      std::vector<const DrawnWall*> o;
      for (const DrawnWall& w : v) if (!shopsOnly || !w.shops.empty()) o.push_back(&w);
      return o;
    };
    std::set<const pois::Poi*> spoken;  // real places hung here, or another tile's
    std::unordered_map<double, std::vector<const pois::Poi*>> shutAt;  // vacancy filings by the building they front (poi_bays.hpp)
    std::optional<StreetIndex> shopStreets; std::optional<OpenFront> shopOpen;
    const std::function<const OpenFront&()> open = [&]() -> const OpenFront& {  // (only where a wall needs it: the walls the places decided do not)
      if (!shopOpen) { shopStreets.emplace(poi_fronts::shopStreets(near.edges)); shopOpen.emplace(*shopStreets, near.buildings); }
      return *shopOpen;
    };
    poi_fronts::Tile workedOut;
    if (real) {
      const PoiClaim& K = POI_CLAIM;
      auto ownIt = [&](const PackedBuilding& b) { const XZ mid = centreOf(b); return inTile(mid.x, mid.z); };
      if (!near.fronts) workedOut = poi_fronts::decide(*near.places, near.buildings, open(), reg.palettes, ownIt);
      struct Front { const PackedBuilding* b; };
      std::vector<Front> fronts; std::vector<std::vector<const pois::Poi*>> wants;
      for (const poi_fronts::Front& f : near.fronts ? *near.fronts : workedOut) {
        const auto bi = byId.find(f.id); if (bi == byId.end() || noSign.count(f.id)) continue;
        if (!ownIt(*bi->second)) { for (const auto& w : f.wants) spoken.insert(w.p); continue; }  // a neighbouring tile's to hang
        for (const auto& w : f.shut) shutAt[f.id].push_back(w.p);
        if (f.wants.empty()) continue;
        fronts.push_back({bi->second}); wants.emplace_back(); for (const auto& w : f.wants) wants.back().push_back(w.p);
        c.fronted += (int)f.wants.size();
      }
      // ---- one place a bay: the drawn shop bays, then stretches of the other street walls; OSM before the rest, nearest first
      int claimed = 0;
      for (size_t fi = 0; fi < fronts.size() && claimed < K.perTile; fi++) {
        if (wants[fi].empty()) continue;
        const PackedBuilding& b = *fronts[fi].b;
        const std::vector<DrawnWall>* walls = wallsOf(b.id);
        if (!walls) { c.unrecorded++; waitFor.insert(b.id); continue; }
        if (!walls->empty() && (*walls)[0].decided) {
          std::set<const void*> has; for (const DrawnWall& w : *walls) for (const auto& p : w.spans) if (p.who) has.insert(p.who);
          for (const pois::Poi* p : wants[fi]) { spoken.insert(p); if (!has.count(p)) c.bayless++; }  // (no bay left for it, or not sure enough: shown nowhere)
          continue;
        }
        const std::vector<Bay> bays = streetBays(*walls, open);
        struct Pair { int rank; double cost; size_t poi, bay; };
        std::vector<Pair> pairs;
        for (size_t pi = 0; pi < wants[fi].size(); pi++) {
          const pois::Poi& p = *wants[fi][pi];
          for (size_t bi = 0; bi < bays.size(); bi++) {
            const Bay& y = bays[bi];
            const Frame f = wallFrame(*y.w);
            if (!poiFaces(p, f.nx, f.nz) || (!y.drawn && !french && p.source >= 6)) continue;  // (an American register's row is a front only where one is drawn)
            const double t = std::max(y.t0, std::min(y.t1, (p.x - y.w->ax) * f.ux + (p.z - y.w->az) * f.uz));
            const double d = jsHypot({p.x - (y.w->ax + f.ux * t), p.z - (y.w->az + f.uz * t)});
            if (d > K.max(p.source) + K.wallSlack && !y.who) continue;
            pairs.push_back({poi_bays::rankOf(p.source), d + (y.drawn ? 0 : K.virtualCost), pi, bi});
          }
        }
        std::sort(pairs.begin(), pairs.end(), [](const Pair& p, const Pair& q) {
          return std::tie(p.rank, p.cost, p.poi, p.bay) < std::tie(q.rank, q.cost, q.poi, q.bay);
        });
        std::vector<char> done(wants[fi].size(), 0), taken(bays.size(), 0);
        for (const Pair& pr : pairs) {
          if (claimed >= K.perTile) break;
          if (done[pr.poi] || taken[pr.bay]) continue;
          const Bay& y = bays[pr.bay];
          const pois::Poi& p = *wants[fi][pr.poi];
          const DrawnWall& w = *y.w;
          const Frame f = wallFrame(w);
          const double s0 = y.t0, s1 = y.t1, mid = (s0 + s1) / 2;
          std::vector<WallObstacle>& extra = onWall[&w];
          const std::optional<BoardSlot> slot = fasciaSlot(w, s0, s1, extra, R.plates);
          if (!slot || std::fabs(slot->t - mid) > K.maxSlide) continue;  // no room over this bay
          const std::string kind = pois::kindOf(p.trade);
          const Look look = french ? frenchSign(p.name, kind) : Look{p.name, BOARD(kind), 0};
          const std::optional<Cell> cell = A.shops.acquire(look.key, k);
          if (!cell) continue;
          extra.push_back({slot->t - slot->width / 2, slot->t + slot->width / 2, slot->y - LOW_BOARD, slot->y + LOW_BOARD, 0.1, "board"});
          const Spot spot{w.ax + f.ux * slot->t, w.az + f.uz * slot->t, f.nx, f.nz, slot->width, b.id, 0, 0};
          board(pages.on(cell->page), spot, look.tint, cell->u0, cell->v0, 0, slot->y, look.ink, LOW_BOARD, LOW_OUT);
          Hung h; h.spot = spot; h.wall = y.w; h.slot = *slot; h.name = p.name; h.tint = look.tint; h.ink = look.ink; h.ground = w.base;
          h.fascia = slot->y - w.base; h.kind = kind; h.real = true; h.trade = p.trade; h.source = p.source; h.t0 = s0; h.t1 = s1; h.hh = LOW_BOARD;
          hung.push_back(h);
          done[pr.poi] = taken[pr.bay] = 1;
          spoken.insert(wants[fi][pr.poi]);
          (y.drawn ? c.onBay : c.onWall)++;
          c.bySource[(size_t)std::min(8, p.source)]++;
          signed_.insert(b.id);
          placed++; claimed++;
        }
      }
    }
    for (const PackedPoi* poi : chosen) {
      // with pois.bin: only a name of today's that the file knows from OSM and the claiming left without a bay (it hangs as before)
      const pois::Poi* filed = nullptr;
      if (real) {
        for (const pois::Poi* p : near.places->within(poi->x - 3, poi->z - 3, poi->x + 3, poi->z + 3))
          if (p->source == 0 && p->name == poi->name && !spoken.count(p)) { filed = p; break; }
        if (!filed) continue;
      }
      const std::optional<Spot> own = faceFor(*poi, index);
      if (!own) continue;
      const std::vector<DrawnWall>* ownWalls = wallsOf(own->building);
      const std::optional<NearWall> got0 = ownWalls ? nearestWall(ptrs(*ownWalls, false), poi->x, poi->z) : std::nullopt;
      if (!got0) { if (!ownWalls) { c.unrecorded++; waitFor.insert(own->building); } continue; }
      if (noSign.count(own->building)) continue;
      if (real && got0->w->decided) { if (filed) spoken.insert(filed); continue; }  // (its shops are up already)
      std::optional<Settled> at;
      if (real) {   // (its own bay's head, or none)
        const DrawnWall& w = *got0->w; const Frame f = wallFrame(w); std::vector<WallObstacle>& extra = onWall[&w]; std::optional<BoardSlot> slot;
        for (const auto& s : w.shops) if (!slot && got0->t > s[0] - 1 && got0->t < s[1] + 1) slot = fasciaSlot(w, s[0], s[1], extra, R.plates);
        if (!slot && w.shops.empty()) slot = fasciaSlot(w, std::max(0.0, got0->t - 1.7), std::min(w.len, got0->t + 1.7), extra, R.plates);
        if (!slot) { c.noRoom++; continue; }
        extra.push_back({slot->t - slot->width / 2, slot->t + slot->width / 2, slot->y - LOW_BOARD, slot->y + LOW_BOARD, 0.1, "board"});
        at = Settled{Spot{w.ax + f.ux * slot->t, w.az + f.uz * slot->t, f.nx, f.nz, slot->width, own->building, 0, 0}, *slot};
      } else at = settle(*got0->w, got0->t, std::min(3.2, got0->w->len * 0.8), own->building);
      if (!at) continue;
      const std::string shown = filed ? filed->shown() : poi->name;
      const Look look = french ? frenchSign(shown, poi->kind) : Look{shown, BOARD(poi->kind), 0};
      const std::optional<Cell> cell = A.shops.acquire(look.key, k);
      if (!cell) continue;
      signed_.insert(at->spot.building);
      board(pages.on(cell->page), at->spot, look.tint, cell->u0, cell->v0, 0, at->slot.y, look.ink, real ? (double)LOW_BOARD : 0.42, real ? (double)LOW_OUT : (double)SIGN_STANDOFF);
      Hung h; if (real) h.hh = LOW_BOARD; h.spot = at->spot; h.wall = got0->w; h.slot = at->slot; h.name = shown; h.tint = look.tint; h.ink = look.ink; h.ground = got0->w->base;
      h.fascia = at->slot.y - got0->w->base; h.kind = poi->kind; h.real = true;
      if (filed) { h.trade = filed->trade; h.oldWay = true; spoken.insert(filed); c.fallback++; }
      hung.push_back(h);
      placed++;
    }
    shop_names_sf::Namer names(french, std::lround(std::floor(rx0 / TILE + .5)), std::lround(std::floor(rz0 / TILE + .5)));   // (one for the whole tile)
    if (real) {  // the bays no place claimed (poi_bays.hpp): no made-up brand among them
      std::map<const DrawnWall*, std::vector<size_t>> boards;
      std::set<double> hungFor;
      for (size_t i = 0; i < hung.size(); i++) boards[hung[i].wall].push_back(i);
      for (const PackedBuilding* bp : near.buildings) {
        const PackedBuilding& b = *bp;
        const XZ mid = centreOf(b);
        if (!inTile(mid.x, mid.z) || noSign.count(b.id) || b.noShops) continue;
        const std::vector<DrawnWall>* walls = wallsOf(b.id);
        bool any = false; if (walls) for (const DrawnWall& w : *walls) any = any || !w.spans.empty();
        const auto guessed = [&] { const FacadePlan* pl = planOf(b.id); return pl && pl->ground == "shopfront" && !(pl->dress && pl->dress->shops == "none"); };
        if (walls && !walls->empty() && (*walls)[0].decided) { if (any) signed_.insert(b.id); if (hungFor.insert(b.id).second) hangSpans(b, *walls, french, R, c, placed, names, near.places); continue; }  // (a building on a tile's edge can be in two tiles' lists)
        const bool guess = guessed();
        if (!guess && !any) continue;
        if (!walls) { if (waitFor.insert(b.id).second) c.unrecorded++; continue; }
        std::vector<poi_bays::Bay> bays;
        for (const Bay& y : streetBays(*walls, open)) if (y.drawn && (guess || y.span >= 0)) {
          const Frame f = wallFrame(*y.w); const double t = (y.t0 + y.t1) / 2;
          bays.push_back({(int)(y.w - walls->data()), y.t0, y.t1, y.w->ax + f.ux * t, y.w->az + f.uz * t, f.nx, f.nz, -1, y.w->decided, y.span, static_cast<const pois::Poi*>(y.who)});
        }
        if (bays.empty()) continue;
        for (size_t wi = 0; wi < walls->size(); wi++) if (auto it = boards.find(&(*walls)[wi]); it != boards.end()) for (const size_t h : it->second) {
          int at = -1; double best = 1e9;  // the bay a board hangs over
          for (size_t i = 0; i < bays.size(); i++) if (bays[i].wall == (int)wi && hung[h].slot.t >= bays[i].t0 - 0.3 && hung[h].slot.t <= bays[i].t1 + 0.3) {
            const double d = std::fabs((bays[i].t0 + bays[i].t1) / 2 - hung[h].slot.t); if (d < best) { best = d; at = (int)i; }
          }
          if (at >= 0 && bays[(size_t)at].shop < 0) { bays[(size_t)at].shop = (int)h; (hung[h].source == 8 ? c.bayTrade : c.bayShop)++; }
        }
        c.bays += (int)bays.size();
        if (!signed_.count(b.id)) c.bayNobody += (int)bays.size();  // a building with shop windows and no known shop
        static const std::vector<const pois::Poi*> noneShut;
        const auto sh = shutAt.find(b.id);
        for (poi_bays::Fill f : poi_bays::fill(bays, french, sh == shutAt.end() ? noneShut : sh->second, POI_CLAIM.maxLot + POI_CLAIM.wallSlack)) {
          const int n = (int)(f.bay1 - f.bay0 + 1);
          if (f.what == poi_bays::Fill::Joined) { c.bayJoined += n; continue; }
          const auto room = [&](const std::string& name, double t0, double t1) {
            const DrawnWall& rw = (*walls)[(size_t)bays[f.bay0].wall]; const Frame rf = wallFrame(rw); const double t = (t0 + t1) / 2;
            R.rooms.push_back({rw.ax + rf.ux * t, rw.az + rf.uz * t, (t1 - t0) / 2, rf.nx, rf.nz, name, f.trade});
          };
          if (f.what == poi_bays::Fill::Unsigned) {
            c.bayUnsigned += n; const poi_bays::Bay& y = bays[f.bay0]; const shop_wish::Span& s = (*walls)[(size_t)y.wall].spans[(size_t)y.span];
            if (f.bay0 == 0 || bays[f.bay0 - 1].wall != y.wall || bays[f.bay0 - 1].span != y.span) room(y.who->name, s.t0, s.t1);
            continue;
          }
          const poi_bays::Bay& y0 = bays[f.bay0]; const poi_bays::Bay& y1 = bays[f.bay1];
          const DrawnWall& w = (*walls)[(size_t)y0.wall];
          const Frame fr = wallFrame(w);
          const bool shut = f.what == poi_bays::Fill::Closed;
          (shut ? c.bayShut : c.bayPlain) += n;
          if (shut) {
            const Cell cell = A.shops.blank();
            const V2 uv{(cell.u0 + cell.u1) / 2, (cell.v0 + cell.v1) / 2};
            for (size_t i = f.bay0; i <= f.bay1; i++)
              poi_bays::shutter(pages.on(cell.page), w.ax + fr.ux * bays[i].t0, w.az + fr.uz * bays[i].t0, w.ax + fr.ux * bays[i].t1, w.az + fr.uz * bays[i].t1, fr.nx, fr.nz,
                                w.base + 0.03, *w.groundTop - poi_bays::SHUT_TOP, uv, poi_bays::chance(y0.x, y0.z, 7));
            placed++;
          }
          if (f.label.empty()) { if (!shut) room(f.trade, bays[f.bay0].t0, bays[f.bay1].t1); continue; }
          const double at = (y0.t0 + y1.t1) / 2, width = std::max(POI_CLAIM.boardMin, std::min(POI_CLAIM.boardMax, y1.t1 - y0.t0 - POI_CLAIM.boardInset));
          std::vector<WallObstacle>& extra = onWall[&w];
          const std::optional<BoardSlot> slot = fasciaSlot(w, at - width / 2 - 0.1, at + width / 2 + 0.1, extra, R.plates);
          if (!slot || std::fabs(slot->t - at) > POI_CLAIM.maxSlide) { c.noRoom++; continue; }
          const std::string kind = pois::kindOf(f.trade);
          if (!french && !shut && near.places) f.label = inventedAt(names, *near.places, (y0.x + y1.x) / 2, (y0.z + y1.z) / 2, f.trade, f.label).text;
          Look look = french ? frenchSign(f.label, kind) : Look{f.label, BOARD(kind), 0};
          // (the same word in other colours at the next place: by where it is)
          if (!shut) { const auto& cs = COLOURS(kind); const auto& tc = cs[(size_t)(poi_bays::chance(y0.x, y0.z, 8) * (double)cs.size()) % cs.size()]; look.tint = tc.first; look.ink = tc.second; }
          else { look.tint = {0.86, 0.85, 0.82}; look.ink = 0.45; }
          const std::optional<Cell> cell = A.shops.acquire(look.key, k);
          if (!cell) continue;
          extra.push_back({slot->t - slot->width / 2, slot->t + slot->width / 2, slot->y - LOW_BOARD, slot->y + LOW_BOARD, 0.1, "board"});
          const Spot spot{w.ax + fr.ux * slot->t, w.az + fr.uz * slot->t, fr.nx, fr.nz, slot->width, b.id, 0, 0};
          board(pages.on(cell->page), spot, look.tint, cell->u0, cell->v0, 0, slot->y, look.ink, LOW_BOARD, LOW_OUT);
          placed++;
          if (shut) continue;  // (no room to light behind a shutter)
          Hung h; h.spot = spot; h.wall = &w; h.slot = *slot; h.name = f.label; h.tint = look.tint; h.ink = look.ink; h.ground = w.base;
          h.fascia = slot->y - w.base; h.kind = kind; h.trade = f.trade; h.t0 = y0.t0; h.t1 = y1.t1; h.hh = LOW_BOARD;
          hung.push_back(h);
        }
      }
    } else if (!invented.empty()) {
      std::vector<PackedEdge> surf;
      for (const PackedEdge* e : near.edges) if (onSurface(*e)) surf.push_back(*e);
      const StreetIndex streets = streetIndex(surf);
      std::unordered_map<double, std::vector<XZ>> used;
      std::vector<const PackedBuilding*> sorted = near.buildings;
      std::stable_sort(sorted.begin(), sorted.end(), [](const PackedBuilding* p, const PackedBuilding* q) { return p->id - q->id < 0; });
      for (const PackedBuilding* bp : sorted) {
        const PackedBuilding& b = *bp;
        if (signed_.count(b.id)) continue;
        // (LOOKS_ON is false in the port: lookFor is never asked)
        const FacadePlan* pl = planOf(b.id);
        if (!pl || pl->ground != "shopfront") continue;
        if (pl->dress && pl->dress->shops == "none") continue;
        const std::optional<Spot> spot = frontage(b, streets);
        if (!spot) continue;
        const bool zh = inChinatown && inChinatown(spot->x, spot->z);
        const bool wh = !zh && b.style == "wharf";
        const std::vector<Invented>& list0 = zh ? chinatown : wh ? wharf : invented;
        const double base = zh ? (double)invented.size() : wh ? (double)(invented.size() + chinatown.size()) : 0;
        double j = std::fmod(std::fabs(b.id), (double)list0.size());
        bool ok = false;
        for (size_t tries = 0; tries < list0.size(); tries++, j = std::fmod(j + 1, (double)list0.size())) {
          bool nearOne = false;
          if (auto u = used.find(base + j); u != used.end())
            for (const XZ& q : u->second) if (jsHypot({q.x - spot->x, q.z - spot->z}) < REPEAT) { nearOne = true; break; }
          if (!nearOne) { ok = true; break; }
        }
        const Invented& pickd = list0[(size_t)j];
        j += base;
        const XZ q0 = centreOf(b);
        const bool mine = inTile(q0.x, q0.z);
        if (!ok) { if (mine) c.blank++; continue; }
        used[j].push_back({spot->x, spot->z});
        if (!mine) continue;
        const std::vector<DrawnWall>* walls = wallsOf(b.id);
        const std::optional<NearWall> got = walls ? nearestWall(ptrs(*walls, true), spot->x, spot->z, 3) : std::nullopt;
        if (!got) { if (!walls) { c.unrecorded++; waitFor.insert(b.id); } continue; }
        const auto at = settle(*got->w, got->t, std::min(3.2, got->w->len * 0.6), b.id);
        if (!at) continue;
        const Look look = french ? frenchSign(pickd.name, pickd.kind) : Look{pickd.name, BOARD(pickd.kind), 0};
        const std::optional<Cell> cell = A.shops.acquire(look.key, k);
        if (!cell) continue;
        board(pages.on(cell->page), at->spot, look.tint, cell->u0, cell->v0, 0, at->slot.y, look.ink);
        Hung h; h.spot = at->spot; h.wall = got->w; h.slot = at->slot; h.name = pickd.name; h.tint = look.tint; h.ink = look.ink; h.ground = got->w->base;
        h.fascia = at->slot.y - got->w->base; h.kind = pickd.kind; h.real = false;
        hung.push_back(h);
        placed++;
      }
    }
    c.count = placed;
    if (placed > 0) pageMeshes(pages, A.shops, "signs:" + k, R.meshes);
    c.projecting = projectingSigns(A.words, k, hung, R.meshes, &R.bladeDrops);
    return R;
  }
};

}  // namespace signs
}  // namespace geo
