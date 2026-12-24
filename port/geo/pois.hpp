// pois.hpp — the real shops of a city: public/cities/<city>/pois.bin, written by port/tools/poi-bake.py (OSM + Overture places).
// signs.hpp claims a street-front bay for each (tunables: POI_CLAIM). No file, or a bad one, is an empty index: the signs are as before.
// File (little endian): "POIS", u32 version 1, f64 origin lat, lon, tile metres; u32 n + n trade names (u8 len, bytes); u32 n + n tiles
// (i32 tx, tz, u32 byte offset into the records, u32 count); records: i32 x cm, i32 z cm, u8 trade, u8 source, u8 facing, u8 len, name.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "word.hpp"

namespace geo {
namespace pois {

/** source: 0 OSM, 1 AllThePlaces, 2 Overture (several sources), 3 Foursquare alone, 4 BrightQuery alone */
struct Poi {
  double x = 0, z = 0;  // local metres
  std::string name; Word trade, kind;  // kind: which shop of that trade, where the survey or the map says (a room kind of shop_rooms.hpp; the file's "trade/kind"); trade: a shop_interiors.hpp TRADES name of the city's region ("cafe"/"coffee": any of its rooms)
  int source = 0;
  Word sign, han;  // what its board says instead of a name that is only its trade, and the same in characters (shop_names_sf.hpp christen; empty: the name)
  const std::string& shown() const { return sign.empty() ? name : sign.str(); }
  int facing = 255;  // the direction to its address street, 0..254 of a turn from +x towards +z; 255 unknown
};

/** the kind signs.hpp letters and colours a board by (package.hpp PackedPoi::kind) */
inline std::string kindOf(const std::string& trade) {
  for (const char* t : {"boulangerie", "patisserie", "cafe", "bistrot", "restaurant", "asian", "epicerie", "cafe-zinc", "salon-the", "coffee-shop", "caviste",
                        "coffee", "diner", "taqueria", "chinese", "pizza", "bakery", "bar", "coffee-mod"})
    if (trade == t) return "food";
  for (const char* t : {"pharmacie", "opticien", "office", "pharmacy", "optician", "laundromat"}) if (trade == t) return "service";
  for (const char* t : {"librairie", "galerie", "books", "gallery", "hall-lobby"}) if (trade == t) return "culture";
  return "shop";
}

struct Index {
  double originLat = 0, originLon = 0, tile = 200;
  std::map<std::pair<int, int>, std::vector<Poi>> tiles;
  size_t count = 0;
  bool empty() const { return count == 0; }

  /** every place in the box, ordered by (tile, x, z, name) whatever order the file had them in */
  std::vector<const Poi*> within(double x0, double z0, double x1, double z1) const {
    std::vector<const Poi*> out;
    if (!(x1 >= x0 && z1 >= z0)) return out;
    for (int tz = (int)std::floor(z0 / tile); tz <= (int)std::floor(z1 / tile); tz++)
      for (int tx = (int)std::floor(x0 / tile); tx <= (int)std::floor(x1 / tile); tx++) {
        auto it = tiles.find({tx, tz});
        if (it == tiles.end()) continue;
        for (const Poi& p : it->second) if (p.x >= x0 && p.x <= x1 && p.z >= z0 && p.z <= z1) out.push_back(&p);
      }
    return out;
  }
  static bool less(const Poi& a, const Poi& b) { return a.x != b.x ? a.x < b.x : a.z != b.z ? a.z < b.z : a.name != b.name ? a.name < b.name : a.sign < b.sign; }
  void add(const Poi& p) {
    auto& v = tiles[{(int)std::floor(p.x / tile), (int)std::floor(p.z / tile)}];
    v.insert(std::upper_bound(v.begin(), v.end(), p, less), p);
    count++;
  }

  /** false (and left empty) on anything that is not a whole, sound file */
  bool parse(const std::string& d) {
    tiles.clear(); count = 0;
    size_t at = 0;
    bool ok = true;
    auto get = [&](auto& v) { if (at + sizeof v > d.size()) { ok = false; v = {}; return; } std::memcpy(&v, d.data() + at, sizeof v); at += sizeof v; };
    auto str = [&]() { uint8_t n = 0; get(n); if (at + n > d.size()) { ok = false; return std::string(); } std::string s = d.substr(at, n); at += n; return s; };
    if (d.size() < 4 || d.compare(0, 4, "POIS") != 0) return false;
    at = 4;
    uint32_t version = 0, nTrades = 0, nTiles = 0;
    get(version); get(originLat); get(originLon); get(tile); get(nTrades);
    if (!ok || version != 1 || !(tile > 0) || nTrades > 255) return false;
    std::vector<std::string> trades;
    for (uint32_t i = 0; i < nTrades; i++) trades.push_back(str());
    get(nTiles);
    if (!ok || (uint64_t)nTiles * 16 > d.size() - at) return false;
    struct Row { int32_t tx, tz; uint32_t off, n; };
    std::vector<Row> rows(nTiles);
    for (Row& r : rows) { get(r.tx); get(r.tz); get(r.off); get(r.n); }
    const size_t base = at;
    for (const Row& r : rows) {
      if (!ok || r.off > d.size() - base) break;
      at = base + r.off;
      for (uint32_t i = 0; i < r.n && ok; i++) {
        int32_t x = 0, z = 0; uint8_t trade = 0, source = 0, facing = 0;
        get(x); get(z); get(trade); get(source); get(facing);
        Poi p; p.name = str();
        if (!ok || trade >= trades.size()) { ok = false; break; }
        p.x = x / 100.0; p.z = z / 100.0; const std::string& tk = trades[trade]; const size_t q = tk.find('/'); p.trade = tk.substr(0, q); if (q != std::string::npos) p.kind = tk.substr(q + 1); p.source = source; p.facing = facing;
        add(p);
      }
    }
    if (!ok) { tiles.clear(); count = 0; }
    for (auto& t : tiles) t.second.shrink_to_fit();
    return ok;
  }
};

}  // namespace pois
}  // namespace geo
