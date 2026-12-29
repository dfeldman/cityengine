// town.hpp — PORT-ONLY: San Francisco's streets as busy as they are: how built-up a place is (the city's town-heat.json, see loadHeat), and what follows from it: traffic, people, taxis, paving instead of lawn on unmapped ground, and, in all the
// city, cars parked at the kerb where a street has the room, lane lines, parking marks, stop lines, crosswalks at the lights. Paris: nothing here applies. GP_NOTOWN=1: all off, as before. Counts: GP_CENSUS=1, "who TOWN 60".
#pragma once
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdio>
#include <exception>
#include "datafs.hpp"
#include "json.hpp"
#include "post_files.hpp"
#include "tune.hpp"
#include "traffic/side.hpp"
namespace geo::town {
TUNE(double, HEAT_LO, 2.0); TUNE(double, HEAT_HI, 3.6);   // floor area over ground: from here on a place begins to be downtown (Nob Hill, the Tenderloin); fully so (Union Square, the Financial District)
TUNE(double, CARS_DOWN, 1.6);        // x the moving cars downtown (1: as in any street)
TUNE(double, TAXI_DOWN, 3.0);        // x the share of taxis downtown (8 % elsewhere)
TUNE(double, FOLK_CITY, 1.5);        // x the people on foot in all San Francisco's streets (Paris has 2)
TUNE(double, FOLK_DOWN, 5.0);        // x the people on foot downtown
TUNE(double, PAVE_FROM, 1.8);        // floor area over ground from which unmapped ground is paved, not lawn
TUNE(double, BAY_DEEP, 2.1); TUNE(double, BAY_LONG, 5.0);   // m a parked car takes from the carriageway; along it
TUNE(double, BAY_TWOWAY, 11.6);      // m of carriageway from which a two-way street has cars on both sides
TUNE(double, BAY_ONEWAY, 9.0); TUNE(double, BAY_ONEWAY2, 11.6);   // m from which a one-way street has cars on its left side; on both
TUNE(double, BAY_HYDRANT, 4.6); TUNE(double, BAY_STOP, 14);       // m kept free of parked cars by a hydrant, by a bus stop
TUNE(double, LANE_ON, 3.0); TUNE(double, LANE_EVERY, 9.0); TUNE(double, LINE_W, 0.12);   // m: a lane line's dash, dash and gap, its width
TUNE(double, LANE_LEAST, 2.5); TUNE(double, STOP_W, 0.45); TUNE(double, STOP_GAP, 1.2); TUNE(double, CROSS_WIDE, 3.4);   // m: a stop line's width, from the crosswalk to it; a crosswalk we lay ourselves
TUNE(double, CROSS_OUT, 0.6);        // m from the junction's mouth to such a crosswalk
TUNE(double, CROSS_SEEK, 11);        // m out from the mouth in which a mapped crossing counts as that arm's
TUNE(double, ARM_FAR, 40);           // m beyond the mouth an arm is followed through the map's cuts
TUNE(double, LIT_NEAR, 25);          // m from a junction with lights within which none has stop signs
TUNE(double, WORD_GAP, 1.2); TUNE(double, WORD_H, 3.6); TUNE(double, WORD_W, 2.2);   // m: from the stop line to the word STOP; its height along the street, its width
TUNE(double, CENTRE_SMALL, 11.6);    // m of carriageway from which a residential street or a lane has the double yellow (nearly all are 9 m: none)
TUNE(double, CENTRE_DOWN, 0.3);      // or this far downtown (heat)
inline bool on() { static const bool v = std::getenv("GP_NOTOWN") == nullptr; return v; }
/** a city's heat table: rows of letters, a letter less '0' = tenths. Read once, never changed or freed: other threads read it while a profile is loaded */
struct Heat {
  std::vector<std::string> rows; int x0 = 0, z0 = 0;
  double at(int x, int z) const { const int i = z - z0, k = x - x0; return i < 0 || i >= (int)rows.size() || k < 0 || k >= (int)rows[(size_t)i].size() ? 0 : (rows[(size_t)i][(size_t)k] - '0') / 10.0; }
};
inline std::atomic<const Heat*> heatNow{nullptr};   // of the city whose profile was loaded last; null: none (Paris)
/** post/town-heat.json, else post/places/town-heat.json (the copy the places step makes); a missing file = no table */
inline const Heat* readHeat(const std::string& root, const std::string& city) {
  std::string text;
  if (!datafs::read(postfiles::path(root, city, "town-heat.json"), text) && !datafs::read(postfiles::folder(root, city) + "/places/town-heat.json", text)) return nullptr;
  try {
    const Json j = Json::parse(text); const Json *rows = j.find("rows"), *x0 = j.find("x0"), *z0 = j.find("z0");
    if (!rows || rows->type != Json::Arr || !x0 || !z0) throw std::runtime_error("x0, z0 or rows missing");
    auto h = std::make_unique<Heat>(); for (const Json& r : rows->a) h->rows.push_back(r.s);
    h->x0 = (int)x0->n; h->z0 = (int)z0->n; return h.release();
  } catch (const std::exception& e) { std::fprintf(stderr, "[town] town-heat.json of %s: %s\n", city.c_str(), e.what()); return nullptr; }
}
inline void loadHeat(const std::string& root, const std::string& city) {
  static std::mutex m; static std::map<std::string, const Heat*> known; std::lock_guard<std::mutex> hold(m);
  const std::string key = postfiles::folder(root, city); auto it = known.find(key);
  if (it == known.end()) { const Heat* h = readHeat(root, city); if (!h) { heatNow = nullptr; return; } it = known.emplace(key, h).first; }   // (none: asked again next time, on the web a file may come late)
  heatNow = it->second;
}
inline double cell(int x, int z) { const Heat* h = heatNow.load(std::memory_order_acquire); return h ? h->at(x, z) : 0; }
/** floor area over ground here, smooth from tile to tile (the city's metres) */
inline double built(double x, double z) { const double u = x / 200 - .5, v = z / 200 - .5; const int i = (int)std::floor(u), j = (int)std::floor(v); const double a = u - i, b = v - j;
  return (cell(i, j) * (1 - a) + cell(i + 1, j) * a) * (1 - b) + (cell(i, j + 1) * (1 - a) + cell(i + 1, j + 1) * a) * b; }
/** 0 ordinary .. 1 downtown */
inline double heat(double x, double z) { if (!on()) return 0; const double t = std::fmin(1, std::fmax(0, (built(x, z) - HEAT_LO) / std::fmax(1e-6, HEAT_HI - HEAT_LO))); return t * t * (3 - 2 * t); }
inline double carsShare = 1, folkShare = 1;   // of what downtown adds: quality townCars, townFolk (weak machines), set before the ride
inline double cars(double x, double z) { return 1 + (CARS_DOWN - 1) * heat(x, z) * carsShare; }
inline double taxis(double x, double z) { return 1 + (TAXI_DOWN - 1) * heat(x, z); }
inline double folk(double x, double z) { return !on() ? 1 : 1 + (FOLK_CITY + (FOLK_DOWN - FOLK_CITY) * heat(x, z) - 1) * folkShare; }
/** has a two-way street the double yellow? The through streets have; of the small ones the wide, those with a bus or bicycle lane, and downtown */
inline bool centred(const std::string& kind, double width, int paint, double x, double z) { return (kind != "residential" && kind != "unclassified" && kind != "living_street") || width >= CENTRE_SMALL || (paint & 3) || heat(x, z) >= CENTRE_DOWN; }
inline bool paved(int tx, int tz) { return on() && cell(tx, tz) >= PAVE_FROM; }
/** the sides of a San Francisco street with cars parked at the kerb: 1 the right one (as its line runs), 2 the left. busSide, paint: the tile's own bits, 0 where they are not known (the traffic); sign: traffic/side.hpp (the traffic asks without it: in kerb coordinates) */
inline int bays(double width, double walk, bool oneway, const std::string& kind, const std::string& name, int busSide = 0, int paint = 0, double sign = 1) {
  if (!on() || walk < 0.5 || name == "Market Street" || name == "The Embarcadero") return 0;
  if (kind != "residential" && kind != "tertiary" && kind != "secondary" && kind != "primary" && kind != "unclassified" && kind != "living_street") return 0;
  int s = oneway ? (width >= BAY_ONEWAY ? 2 : 0) | (width >= BAY_ONEWAY2 ? 1 : 0) : width >= BAY_TWOWAY ? 3 : 0;
  if (paint & 3) s &= oneway ? 2 : 0;   // a bus or bicycle lane at the kerb
  return side::kerbBits(sign, s) & ~busSide;
}
// ---- counting (GP_CENSUS=1): every painted line's points, two metres apart; stop lines and crosswalks one each
enum Paint { CENTRE, EDGE, LANE, PARK, STOP, CROSS, PAINTS };
struct Spot { float x, z; int k; };
inline std::mutex PM; inline std::vector<Spot> SPOTS;
inline bool counting() { static const bool v = std::getenv("GP_CENSUS") != nullptr; return v; }
template <class P> inline void note(int k, const std::vector<P>& pts) {
  if (!counting() || pts.empty()) return; std::lock_guard<std::mutex> g(PM); if (k >= STOP) { SPOTS.push_back({(float)pts[pts.size() / 2].x, (float)pts[pts.size() / 2].z, k}); return; }
  double run = 0, next = 1; for (size_t i = 1; i < pts.size(); i++) { const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, L = std::sqrt(dx * dx + dz * dz); for (; next <= run + L; next += 2) { const double t = (next - run) / L; SPOTS.push_back({(float)(pts[i - 1].x + dx * t), (float)(pts[i - 1].z + dz * t), k}); } run += L; }
}
}  // namespace geo::town
