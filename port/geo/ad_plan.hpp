#pragma once
// ad_plan.hpp — which street ad goes where (OWNER-LIST E8): no ad twice within APART metres, neighbours about different things, the quarter's own subjects first. Worked out once over the
// whole city, off line: tests/ad_plan_city.cpp builds every tile, lists its ad places (furniture, columns, bills on walls, flyers) and writes assets/ad-plan-<city>.bin (tools/ad-plan.sh), which the
// game reads: no matter which tiles are loaded, or in which order. A place the file does not know is chosen against it from its position; a city without a file is planned from the tiles
// loaded at the start (build), which holds only there. A row of one bill stays a row.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "tile.hpp"
namespace geo::ad_plan {
constexpr double APART = 300, BESIDE = 60, FIND = 30, HERE = 1.5;                                    // metres: the same ad again, a neighbour, a piece of furniture moved to its kerb, a place of the plan file
constexpr double W_AGAIN = 10, W_TOPIC = 60, W_KIND = 15, W_QUARTER = 25, /* an ad of another kind than asked for (a column wants events): as bad as the same one 70 m nearer */ W_JITTER = 30, W_OTHER = 700, W_TWICE = 5000;  // how much each counts against an ad (W_TWICE: hangs already within APART at all)
constexpr int TURNS = 80;   // how often what still hangs twice is chosen anew, off line
constexpr int COLUMN_BIG = 3, COLUMN_SPARE = 14;   // a column's bills: three great ones round the drum; a third of it takes four small ones instead (6, 9, 12 bills) while so many ads more are still unseen within APART
struct Ad { std::string family, kind, topic, id; };
/** an ad place as the city is built: its faces' ads in the order they are asked for, by the kind each wants; rank: who chooses first */
struct Place { double x, z; std::string family; bool column; int rank; std::vector<std::string> kinds; };
struct Quarter { const char* city; double lat, lon, r; const char* topics; };
inline const std::vector<Quarter>& quarters() { static const std::vector<Quarter> v{
  {"sf", 37.7915, -122.3990, 900, "work drink style"}, {"sf", 37.7790, -122.4000, 1000, "work bike food"}, {"sf", 37.8065, -122.4150, 900, "trip food show"}, {"sf", 37.7600, -122.4180, 1000, "food stage bike"},
  {"sf", 37.7785, -122.4200, 600, "stage show"}, {"sf", 37.7880, -122.4080, 450, "style stage"}, {"sf", 37.7700, -122.4470, 700, "stage show drink"}, {"sf", 37.7600, -122.4950, 2200, "home trip care"}, {"sf", 37.8000, -122.4370, 900, "care style trip"},
  {"paris", 48.8715, 2.3320, 700, "stage style show"}, {"paris", 48.8700, 2.3070, 900, "style show trip"}, {"paris", 48.8500, 2.3450, 800, "show stage drink"}, {"paris", 48.8590, 2.3600, 800, "show style food"}, {"paris", 48.8530, 2.3720, 800, "stage drink bike"},
  {"paris", 48.8860, 2.3400, 900, "stage drink show"}, {"paris", 48.8915, 2.2400, 1300, "work trip home"}, {"paris", 48.8420, 2.2950, 1500, "home care food"}, {"paris", 48.8650, 2.2750, 1200, "style home care"}};
  return v; }
inline uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; return h ^ (h >> 16); }
inline uint32_t placeHash(double x, double z, uint32_t salt) { return mix(mix((uint32_t)std::lround(x * 2) * 2654435761u ^ (uint32_t)std::lround(z * 2)) + salt * 0x9e3779b1u); }

/** ads that hang already, in squares of APART */
struct Hung {
  struct At { double x, z; int ad; }; std::map<std::pair<int, int>, std::vector<At>> sq;
  static int c(double v) { return (int)std::floor(v / APART); }
  void add(double x, double z, int ad) { sq[{c(x), c(z)}].push_back({x, z, ad}); }
  void drop(double x, double z, int ad) { auto& v = sq[{c(x), c(z)}]; for (size_t i = 0; i < v.size(); i++) if (v[i].ad == ad && v[i].x == x && v[i].z == z) { v.erase(v.begin() + (long)i); return; } }
  template <class F> void around(double x, double z, F f) const { for (int i = c(x) - 1; i <= c(x) + 1; i++) for (int j = c(z) - 1; j <= c(z) + 1; j++) if (auto s = sq.find({i, j}); s != sq.end()) for (const At& a : s->second) if (const double d = std::hypot(a.x - x, a.z - z); d < APART) f(a.ad, d); }
};
struct Plan {
  std::vector<Ad> ads; std::string city; double lat0 = 0, lon0 = 0; Hung hung;
  struct Spot { double x, z; std::string family; std::vector<int> wear; bool column = false; }; std::vector<Spot> spots; bool whole = false; /* read from the city's file */ std::map<std::pair<int, int>, std::vector<int>> at;

  /** the ad for a face here: what hangs in `a` (and `b`) already counts against it */
  int choose(double x, double z, const std::string& family, const std::string& kind, uint32_t salt, const Hung& a, const Hung* b = nullptr) const {
    std::vector<double> again(ads.size(), APART); std::map<std::string, double> topic, kinds;
    const auto see = [&](int i, double d) { again[(size_t)i] = std::min(again[(size_t)i], d); if (d < BESIDE) { const double w = 1 - d / BESIDE; topic[ads[(size_t)i].topic] = std::max(topic[ads[(size_t)i].topic], w); kinds[ads[(size_t)i].kind] = std::max(kinds[ads[(size_t)i].kind], w); } };
    a.around(x, z, see); if (b) b->around(x, z, see);
    const double lat = lat0 + z / 110990 /* (z runs north) */, lon = lon0 + x / (111320 * std::cos(lat0 * 0.017453292519943295)); std::string like;
    for (const Quarter& q : quarters()) if (city == q.city && std::hypot((lat - q.lat) * 110990, (lon - q.lon) * 111320 * std::cos(lat * 0.017453292519943295)) < q.r) { like = q.topics; break; }
    int best = -1; double low = 1e18; const uint32_t h = placeHash(x, z, salt);
    for (size_t i = 0; i < ads.size(); i++) { const Ad& d = ads[i]; if (d.family != family) continue;
      const auto w = [](const std::map<std::string, double>& m, const std::string& k) { const auto it = m.find(k); return it == m.end() ? 0.0 : it->second; };
      const double s = (APART - again[i]) * W_AGAIN + (again[i] < APART ? W_TWICE : 0) + w(topic, d.topic) * W_TOPIC + (kind.empty() ? w(kinds, d.kind) * W_KIND : d.kind != kind ? W_OTHER : 0) - (!like.empty() && !d.topic.empty() && like.find(d.topic) != std::string::npos ? W_QUARTER : 0) + (mix(h + (uint32_t)i * 0x9e3779b1u) % 1000) / 1000.0 * W_JITTER;
      if (s < low) { low = s; best = (int)i; } }
    return best;
  }
  struct Want { Spot s; std::vector<std::string> kinds; int first; };
  void start(const std::vector<Ad>& a, const std::string& c, double la, double lo) { ads = a; city = c; lat0 = la; lon0 = lo; hung = Hung(); spots.clear(); at.clear(); whole = false; }
  void build(const std::vector<Ad>& a, const std::string& c, double la, double lo, const std::vector<TileData>& tiles) {
    start(a, c, la, lo); std::vector<Want> v; const bool paris = c == "paris"; const auto two = [&](size_t n) { return std::vector<std::string>(n); };
    for (const TileData& t : tiles) for (const PackedFurniture& f : t.furniture) {
      if (f.kind == "column") v.push_back({{f.x, f.z, "portrait", {}, true}, std::vector<std::string>(COLUMN_BIG, "event"), 0});
      else if (f.kind == "billboard") v.push_back({{f.x, f.z, paris ? "landscape" : "wide", {}}, two(paris ? 2 : 1), 1});
      else if (f.kind == "busstop" && f.shelter) v.push_back({{f.x, f.z, "portrait", {}}, two(paris ? 2 : 1), 2});
    }
    solve(v);
  }
  void build(const std::vector<Ad>& a, const std::string& c, double la, double lo, const std::vector<Place>& places) {
    start(a, c, la, lo); std::vector<Want> v; for (const Place& p : places) v.push_back({{p.x, p.z, p.family, {}, p.column}, p.kinds, p.rank}); whole = true; solve(v);
  }
  void solve(std::vector<Want>& v) {
    std::sort(v.begin(), v.end(), [](const Want& p, const Want& q) { if (p.first != q.first) return p.first < q.first; const uint32_t i = placeHash(p.s.x, p.s.z, 1), j = placeHash(q.s.x, q.s.z, 1); return i != j ? i < j : p.s.x != q.s.x ? p.s.x < q.s.x : p.s.z < q.s.z; });
    for (size_t j = 0; j < v.size(); j++) { Want& w = v[j]; for (int k = 0; k < (int)w.kinds.size(); k++) if (const int i = choose(w.s.x, w.s.z, w.s.family, w.kinds[(size_t)k], 7 + (uint32_t)k, hung); i >= 0) { w.s.wear.push_back(i); hung.add(w.s.x, w.s.z, i); } }
    // what still hangs twice is taken down and chosen anew, a few times over: the others have moved meanwhile, or give way themselves
    for (int turn = 0; turn < (whole ? TURNS : 12); turn++) { long moved = 0;
      for (size_t j = 0; j < v.size(); j++) for (size_t k = 0; k < v[j].s.wear.size(); k++) { Spot& s = v[j].s; const int i = s.wear[k]; int same = 0; hung.around(s.x, s.z, [&](int b, double) { same += b == i; }); if (same < 2) continue;
        hung.drop(s.x, s.z, i); s.wear[k] = choose(s.x, s.z, s.family, v[j].kinds[k], 7 + (uint32_t)(k + 97 * (turn + 1)), hung); hung.add(s.x, s.z, s.wear[k]); moved++; }
      if (!moved) break; }
    for (int more = 0; more < 3; more++) for (Want& w : v) if (w.s.column) { std::vector<char> seen(ads.size()); long left = 0; hung.around(w.s.x, w.s.z, [&](int i, double) { seen[(size_t)i] = 1; }); for (size_t i = 0; i < ads.size(); i++) left += !seen[i] && ads[i].family == w.s.family;
      if (left >= COLUMN_SPARE + 3) for (int k = 0; k < 3; k++) { const int i = choose(w.s.x, w.s.z, w.s.family, w.kinds[0], 40 + (uint32_t)(more * 3 + k), hung); w.s.wear.push_back(i); hung.add(w.s.x, w.s.z, i); } }
    for (Want& w : v) { if (w.s.wear.empty()) continue; at[{Hung::c(w.s.x), Hung::c(w.s.z)}].push_back((int)spots.size()); spots.push_back(std::move(w.s)); }
  }
  // the file: "ADP1", the ads' own names (the list may grow or change its order afterwards), then the places: decimetres, family (+ 128: a column), its ads
  static constexpr const char* FAMILY[4] = {"portrait", "landscape", "wide", "flyer"};
  std::string bytes() const {
    std::string o = "ADP1"; const auto n32 = [&](int32_t v) { for (int i = 0; i < 4; i++) o += (char)((uint32_t)v >> (8 * i)); }; const auto str = [&](const std::string& s) { o += (char)s.size(); o += s; };
    str(city); n32((int32_t)ads.size()); for (const Ad& a : ads) str(a.id); n32((int32_t)spots.size());
    for (const Spot& s : spots) { n32((int32_t)std::lround(s.x * 10)); n32((int32_t)std::lround(s.z * 10)); int f = 0; while (f < 3 && s.family != FAMILY[f]) f++; o += (char)(f + (s.column ? 128 : 0)); o += (char)s.wear.size(); for (int i : s.wear) { o += (char)(i & 255); o += (char)(i >> 8); } }
    return o;
  }
  /** false: not a plan of this set of ads (then build). An ad that is gone from the list, or changed its shape, is chosen anew */
  bool read(const std::string& b, const std::vector<Ad>& a, const std::string& c, double la, double lo) {
    start(a, c, la, lo); size_t p = 4; bool ok = b.compare(0, 4, "ADP1") == 0; const auto u8 = [&]() -> int { if (p >= b.size()) { ok = false; return 0; } return (uint8_t)b[p++]; };
    const auto n32 = [&] { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= (uint32_t)u8() << (8 * i); return (int32_t)v; }; const auto str = [&] { std::string s; for (int n = u8(); n-- > 0 && ok;) s += (char)u8(); return s; };
    if (!ok || str() != c) return false;
    std::map<std::string, int> byId; for (size_t i = 0; i < ads.size(); i++) byId[ads[i].id] = (int)i;
    std::vector<int> now; for (int n = n32(); ok && n-- > 0;) { const auto it = byId.find(str()); now.push_back(it == byId.end() ? -1 : it->second); }
    for (int n = n32(); ok && n-- > 0;) { Spot s{}; s.x = n32() / 10.0; s.z = n32() / 10.0; const int f = u8(); s.family = FAMILY[f & 3]; s.column = f & 128; for (int k = u8(); ok && k-- > 0;) { const int i = u8(), j = i | u8() << 8; const int ad = j < (int)now.size() ? now[(size_t)j] : -1; s.wear.push_back(ad >= 0 && ads[(size_t)ad].family == s.family ? ad : -1); }
      if (!ok) break; for (int i : s.wear) if (i >= 0) hung.add(s.x, s.z, i); at[{Hung::c(s.x), Hung::c(s.z)}].push_back((int)spots.size()); spots.push_back(std::move(s)); }
    if (!ok) { start(a, c, la, lo); return false; }
    for (Spot& s : spots) for (size_t k = 0; k < s.wear.size(); k++) if (s.wear[k] < 0) { s.wear[k] = choose(s.x, s.z, s.family, s.column ? "event" : "", 7 + (uint32_t)k, hung); if (s.wear[k] >= 0) hung.add(s.x, s.z, s.wear[k]); }
    return whole = true;
  }
  const Spot* spotAt(double x, double z, const std::string& family, bool column = false) const { const Spot* b = nullptr; double lo = whole ? HERE : FIND; for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) if (auto s = at.find({Hung::c(x) + i, Hung::c(z) + j}); s != at.end()) for (int k : s->second) if (const Spot& p = spots[(size_t)k]; p.family == family && (!whole || p.column == column)) if (const double d = std::hypot(p.x - x, p.z - z); d < lo) { lo = d; b = &p; } return b; }

  /** a column's bills (3, 6, 9 or 12); one the whole city's plan does not know chooses its three from its position. Empty: no plan of the whole city, and not in it */
  std::vector<int> columnWear(double x, double z) const {
    if (const Spot* s = spotAt(x, z, "portrait", true)) return s->wear;
    std::vector<int> w; if (!whole) return w; Hung own; for (int k = 0; k < COLUMN_BIG; k++) if (const int i = choose(x, z, "portrait", "event", 7 + (uint32_t)k, hung, &own); i >= 0) { w.push_back(i); own.add(x, z, i); } return w;
  }

  /** one tile's faces, in the order they were built: which ad each wears (an index into ads) */
  struct Tile {
    const Plan& p; Hung own; std::map<std::string, int> given; std::map<const Spot*, size_t> used;
    explicit Tile(const Plan& q) : p(q) {}
    int wear(double x, double z, const std::string& family, const std::string& kind, double seed, bool lit) {
      char key[96]; std::snprintf(key, sizeof key, "%.1f %.1f %.0f ", x, z, seed); const auto [it, fresh] = given.emplace(key + family, -1); if (!fresh) return it->second;
      if (p.whole || lit || kind == "event") if (const Spot* s = p.spotAt(x, z, family)) if (size_t& n = used[s]; n < s->wear.size()) return it->second = s->wear[n++];
      const int i = p.choose(x, z, family, kind, 31 + (uint32_t)(int64_t)std::fabs(seed), p.hung, &own); if (i >= 0) own.add(x, z, i); return it->second = i;
    }
  };
};
}  // namespace geo::ad_plan
