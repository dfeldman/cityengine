// land-bake.cpp — what lies on the ground the bake left as lawn. Rasters a city at 2 m: what the game draws (v3 tiles), what OpenStreetMap calls each place (l.jsonl), what is green from the air (IGN colour-infrared).
// `measure` prints hectares of lawn by use and the biggest places. `bake` is NOT written yet (plan: build/live/notes/land.md).
//   tools/land/extract.sh paris ; tools/land/run.sh measure paris-centre paris   (or: sf ; measure san-francisco sf)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include "city_data.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_THREAD_LOCALS
#include "../../engine/third_party/stb/stb_image.h"
using namespace geo;
static const double PX = 2;   // m a pixel
struct Box { double x0, x1, z0, z1; int w, h; } B;
template <class T> struct Grid { std::vector<T> v; void init(T a) { v.assign((size_t)B.w * B.h, a); } T& at(int i, int j) { return v[(size_t)j * B.w + i]; } T get(int i, int j, T o) const { return i < 0 || j < 0 || i >= B.w || j >= B.h ? o : v[(size_t)j * B.w + i]; } };
/** every pixel whose middle is inside the rings (even-odd) */
template <class F> void fill(const std::vector<Flat>& rings, const F& put) {
  double z0 = 1e18, z1 = -1e18; for (auto& r : rings) for (size_t i = 1; i < r.size(); i += 2) { z0 = std::min(z0, r[i]); z1 = std::max(z1, r[i]); }
  const int j0 = std::max(0, (int)std::floor((z0 - B.z0) / PX - 0.5)), j1 = std::min(B.h - 1, (int)std::ceil((z1 - B.z0) / PX)); std::vector<double> xs;
  for (int j = j0; j <= j1; j++) { const double z = B.z0 + (j + 0.5) * PX; xs.clear();
    for (auto& r : rings) { const size_t n = r.size() / 2; for (size_t i = 0, k = n - 1; i < n; k = i++) { const double az = r[k * 2 + 1], bz = r[i * 2 + 1]; if ((az > z) != (bz > z)) xs.push_back(r[k * 2] + (r[i * 2] - r[k * 2]) * (z - az) / (bz - az)); } }
    std::sort(xs.begin(), xs.end()); for (size_t q = 0; q + 1 < xs.size(); q += 2) { const int a = std::max(0, (int)std::ceil((xs[q] - B.x0) / PX - 0.5)), b = std::min(B.w - 1, (int)std::floor((xs[q + 1] - B.x0) / PX - 0.5)); for (int i = a; i <= b; i++) put(i, j); } }
}
template <class F> void stroke(const Flat& p, double half, const F& put) {
  for (size_t i = 0; i + 3 < p.size(); i += 2) { const double ax = p[i], az = p[i + 1], bx = p[i + 2], bz = p[i + 3], dx = bx - ax, dz = bz - az, L2 = std::max(1e-9, dx * dx + dz * dz);
    const int i0 = std::max(0, (int)((std::min(ax, bx) - half - B.x0) / PX)), i1 = std::min(B.w - 1, (int)((std::max(ax, bx) + half - B.x0) / PX)), j0 = std::max(0, (int)((std::min(az, bz) - half - B.z0) / PX)), j1 = std::min(B.h - 1, (int)((std::max(az, bz) + half - B.z0) / PX));
    for (int j = j0; j <= j1; j++) for (int q = i0; q <= i1; q++) { const double x = B.x0 + (q + 0.5) * PX, z = B.z0 + (j + 0.5) * PX, t = std::max(0.0, std::min(1.0, ((x - ax) * dx + (z - az) * dz) / L2)); if (std::hypot(ax + dx * t - x, az + dz * t - z) <= half) put(q, j); } }
}
enum Drawn : uint8_t { NONE, LAWN, GREEN, WATER, HARD, HOUSE, ROAD, WALK, COURT, LOT, RAIL };
enum Use : uint8_t { U_NONE, U_GREEN, U_PORT, U_INDUSTRY, U_RAIL, U_DEPOT, U_BUILDING, U_BROWN, U_SHOPS, U_OFFICES, U_PARKING, U_SCHOOL, U_HOSPITAL, U_SPORT, U_MILITARY, U_WORKS, U_CIVIC, U_FAITH, U_HOMES, U_HARD, U_LOOSE, U_PLAY, U_FARM, USES };
static const char* USE[] = {"untagged", "GREEN (park, garden, grass, wood, pitch, cemetery ...)", "port", "industrial", "railway land", "bus/train depot, bus station", "construction", "brownfield, landfill", "retail", "commercial", "parking", "school, university", "hospital", "sports centre", "military", "power, water works", "civic", "religious", "residential", "tagged hard surface, square", "tagged gravel, sand", "playground", "farm, nursery"};
static bool inFlat(const Flat& r, double x, double z) { bool c = false; const size_t n = r.size() / 2; for (size_t i = 0, k = n - 1; i < n; k = i++) if ((r[i * 2 + 1] > z) != (r[k * 2 + 1] > z) && x < (r[k * 2] - r[i * 2]) * (z - r[i * 2 + 1]) / (r[k * 2 + 1] - r[i * 2 + 1]) + r[i * 2]) c = !c; return c; }
static bool in(const std::string& s, const char* list) { if (s.empty()) return false; const std::string l = std::string(" ") + list + " "; return l.find(" " + s + " ") != std::string::npos; }
struct Tags { const Json* j; std::string operator()(const char* k) const { const Json& v = (*j)[k]; return v.type == Json::Str ? v.s : std::string(); } };
static Use useOf(const Tags& t) {
  const std::string lu = t("landuse"), am = t("amenity"), le = t("leisure"), na = t("natural"), ind = t("industrial"), sf = t("surface"), mm = t("man_made"), hw = t("highway"), rw = t("railway"), pw = t("power");
  if (!t("building").empty() && t("building") != "no") return U_NONE; if (in(t("location"), "underground indoor") || (!t("tunnel").empty() && t("tunnel") != "no") || t("covered") == "yes" || in(t("parking"), "underground multi-storey rooftop") || !t("indoor").empty() || (!t("layer").empty() && t("layer")[0] == '-')) return U_NONE;
  if (in(le, "park garden pitch golf_course nature_reserve dog_park common bandstand") || in(na, "wood scrub grassland heath shrubbery wetland tree_group") || in(lu, "grass meadow village_green recreation_ground cemetery allotments flowerbed forest orchard vineyard greenery") || am == "grave_yard" || in(t("landcover"), "grass trees") || in(sf, "grass") || t("barrier") == "hedge") return U_GREEN;
  if (lu == "port" || ind == "port" || in(t("harbour"), "yes") || lu == "harbour" || mm == "cargo_terminal" || t("industrial") == "container_yard") return U_PORT;
  if (in(lu, "construction") || hw == "construction" || rw == "construction") return U_BUILDING; if (in(lu, "brownfield landfill quarry greenfield")) return U_BROWN;
  if (lu == "depot" || am == "bus_station" || ind == "depot" || ind == "bus_depot" || rw == "depot" || am == "bus_garage") return U_DEPOT; if (lu == "railway") return U_RAIL;
  if (am == "parking" || am == "parking_space" || am == "bicycle_parking" || am == "motorcycle_parking") return U_PARKING; if (in(pw, "substation plant") || in(mm, "wastewater_plant water_works works reservoir_covered") || am == "recycling" || am == "waste_transfer_station") return U_WORKS;
  if (le == "playground") return U_PLAY; if (in(am, "school kindergarten college university")) return U_SCHOOL; if (in(am, "hospital clinic nursing_home")) return U_HOSPITAL; if (in(le, "sports_centre stadium track swimming_pool ice_rink")) return U_SPORT; if (lu == "military" || !t("military").empty()) return U_MILITARY;
  if (in(am, "place_of_worship monastery") || lu == "religious") return U_FAITH; if (in(sf, "gravel fine_gravel compacted dirt earth ground sand pebblestone unpaved")) return U_LOOSE;
  if (hw == "pedestrian" || hw == "service" || hw == "platform" || rw == "platform" || t("place") == "square" || in(sf, "asphalt concrete concrete:plates paving_stones paved sett cobblestone bricks brick wood metal")) return U_HARD;
  if (in(lu, "industrial garages storage")) return U_INDUSTRY; if (lu == "retail" || am == "marketplace" || am == "fuel" || am == "car_wash") return U_SHOPS; if (lu == "commercial") return U_OFFICES; if (in(lu, "residential")) return U_HOMES;
  if (in(am, "townhall police fire_station courthouse prison post_office community_centre theatre arts_centre library social_facility embassy") || in(t("tourism"), "museum attraction zoo hotel") || in(lu, "civic_admin institutional education")) return lu == "education" ? U_SCHOOL : U_CIVIC;
  if (in(lu, "farmland farmyard greenhouse_horticulture plant_nursery")) return U_FARM; return U_NONE;
}
struct Site { Use use; std::string name; std::vector<Flat> rings; double area = 0, cx = 0, cz = 0; bool raised = false; long lawn = 0, bare = 0; };
Grid<uint8_t> drawn, use, veg; Grid<uint32_t> who; std::vector<Site> sites; CityData cd; double KX, KZ, LA, LO; std::string CITY; std::set<std::pair<int, int>> tiles;
static double areaOf(const Flat& r) { double a = 0; const size_t n = r.size() / 2; for (size_t i = 0, k = n - 1; i < n; k = i++) a += r[k * 2] * r[i * 2 + 1] - r[i * 2] * r[k * 2 + 1]; return std::fabs(a) / 2; }
#include "land-out.inc"
int main(int argc, char** argv) {
  const std::string mode = argc > 1 ? argv[1] : "measure"; CITY = argc > 2 ? argv[2] : "paris-centre"; const std::string dir = argc > 3 ? argv[3] : "."; const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/scratch/ce";
  cd.setup(root, CITY); const Json& b = cd.index["box"]; B = {b["x0"].n, b["x1"].n, b["z0"].n, b["z1"].n, 0, 0}; if (const char* e = std::getenv("BOX")) std::sscanf(e, "%lf,%lf,%lf,%lf", &B.x0, &B.x1, &B.z0, &B.z1);
  B.x0 = std::floor(B.x0 / 200) * 200; B.z0 = std::floor(B.z0 / 200) * 200; B.x1 = std::ceil(B.x1 / 200) * 200; B.z1 = std::ceil(B.z1 / 200) * 200; B.w = (int)((B.x1 - B.x0) / PX); B.h = (int)((B.z1 - B.z0) / PX);
  LA = cd.index["origin"]["lat"].n; LO = cd.index["origin"]["lon"].n; KZ = M_PI / 180 * 6378137; KX = KZ * std::cos(LA * M_PI / 180); std::fprintf(stderr, "%s %d x %d\n", CITY.c_str(), B.w, B.h);
  drawn.init(NONE); use.init(0); veg.init(0); who.init(0);
  { // what the game draws
    std::vector<std::pair<int, int>> ks; for (const Json& t : cd.index["tiles"].a) { int x, y; if (std::sscanf(t["key"].s.c_str(), "%d,%d", &x, &y) == 2 && x * 200 >= B.x0 && y * 200 >= B.z0 && x * 200 < B.x1 && y * 200 < B.z1) { // only where the game is built in detail (index "detail"; without it: tiles with streets or houses)
        bool in = !cd.index.has("detail") && t["buildings"].num(0) + t["edges"].num(0) > 2; if (cd.index.has("detail")) for (const Json& d : cd.index["detail"].a) for (const Json& r : d["rings"].a) { Flat f; for (const Json& v : r.a) f.push_back(v.n); in |= inFlat(f, x * 200 + 100, y * 200 + 100); }
        if (in) ks.push_back({x, y}); } }
    for (size_t s = 0; s < ks.size(); s += 600) { std::vector<std::pair<int, int>> part(ks.begin() + s, ks.begin() + std::min(ks.size(), s + 600)); auto L = cd.readSome(part, 6);
      for (auto& l : L) if (l.present) { const int i0 = (int)((l.x * 200 - B.x0) / PX), j0 = (int)((l.z * 200 - B.z0) / PX), n = (int)(200 / PX); tiles.insert({l.x, l.z}); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) if (drawn.at(i0 + i, j0 + j) == NONE) drawn.at(i0 + i, j0 + j) = LAWN; }
      for (int pass = 0; pass < 2; pass++) for (auto& l : L) if (l.present) for (auto& a : l.t.areas) { const bool hard = a.kind == "paved" || a.kind == "lot" || a.kind == "sand" || a.kind == "dirt"; if (hard != (pass == 0)) continue; const uint8_t d = a.kind == "water" ? WATER : a.kind == "lot" ? (a.parking ? LOT : RAIL) : hard ? HARD : GREEN; std::vector<Flat> r{a.ring}; for (auto& h : a.holes) r.push_back(h); fill(r, [&](int i, int j) { uint8_t& q = drawn.at(i, j); if (q <= HARD || q >= LOT) q = d; }); }
      for (auto& l : L) if (l.present) { for (auto& c : l.t.courts) { const double co = std::cos(c.heading), si = std::sin(c.heading), a = c.len / 2, w = c.wid / 2; Flat r; for (auto& q : {std::pair<double, double>{-a, -w}, {a, -w}, {a, w}, {-a, w}}) { r.push_back(c.x + q.first * co - q.second * si); r.push_back(c.z + q.first * si + q.second * co); } fill({r}, [&](int i, int j) { drawn.at(i, j) = COURT; }); }
        for (auto& e : l.t.edges) if (!e.tunnel && !e.bore) { if (e.walk > 0) stroke(e.points, e.width / 2 + e.walk, [&](int i, int j) { uint8_t& q = drawn.at(i, j); if (q != ROAD) q = WALK; }); stroke(e.points, std::max(0.9, e.width / 2), [&](int i, int j) { uint8_t& q = drawn.at(i, j); if (!e.foot) q = ROAD; else if (q != ROAD) q = WALK; }); }
        for (auto* bs : {&l.t.buildings, &l.t.claimedBuildings}) for (auto& q : *bs) if (q.minHeight.value_or(0) < 3) { std::vector<Flat> r{q.ring}; for (auto& h : q.holes) r.push_back(h); fill(r, [&](int i, int j) { drawn.at(i, j) = HOUSE; }); } } }
    std::fprintf(stderr, "%zu tiles\n", tiles.size()); }
  { // what OpenStreetMap calls it: the smallest place last
    std::ifstream f(dir + "/l.jsonl"); std::string s; while (std::getline(f, s)) { const Json g = Json::parse(s); const Tags t{&g["properties"]}; const Use u = useOf(t); if (u == U_NONE) continue; const Json& gm = g["geometry"]; const bool multi = gm["type"].s == "MultiPolygon"; const size_t n = multi ? gm["coordinates"].a.size() : 1; int m2 = 0;
      for (size_t k = 0; k < n; k++) { const Json& p = multi ? gm["coordinates"].a[k] : gm["coordinates"]; Site o; o.use = u; o.name = t("name"); if (o.name.empty()) o.name = t("operator"); o.raised = !t("layer").empty() || t("bridge") == "yes"; for (const Json& r : p.a) { Flat q; for (const Json& c : r.a) { q.push_back((c.a[0].n - LO) * KX); q.push_back((c.a[1].n - LA) * KZ); } o.rings.push_back(std::move(q)); } if (o.rings.empty() || o.rings[0].size() < 8) continue; o.area = areaOf(o.rings[0]); sites.push_back(std::move(o)); m2++; } }
    std::stable_sort(sites.begin(), sites.end(), [](const Site& a, const Site& b) { return a.area > b.area; }); sites.insert(sites.begin(), Site{U_NONE, "", {}});
    for (uint32_t k = 1; k < sites.size(); k++) fill(sites[k].rings, [&](int i, int j) { use.at(i, j) = sites[k].use; who.at(i, j) = k; }); std::fprintf(stderr, "%zu places\n", sites.size()); }
  { // green from the air: veg = 128 + 127 x (near infrared - red) / (near infrared + red)
    int NX = 8, NZ = 4; double bx0 = b["x0"].n, bx1 = b["x1"].n, bz0 = b["z0"].n, bz1 = b["z1"].n; for (int a = 0; a < NX; a++) for (int c = 0; c < NZ; c++) { int w, h, n; uint8_t* p = stbi_load((dir + "/irc/" + std::to_string(a) + "_" + std::to_string(c) + ".jpg").c_str(), &w, &h, &n, 3); if (!p) continue;
      const double x0 = bx0 + (bx1 - bx0) * a / NX, x1 = bx0 + (bx1 - bx0) * (a + 1) / NX, z0 = bz0 + (bz1 - bz0) * c / NZ, z1 = bz0 + (bz1 - bz0) * (c + 1) / NZ;
      for (int j = std::max(0, (int)((z0 - B.z0) / PX)); j < std::min(B.h, (int)((z1 - B.z0) / PX)); j++) for (int i = std::max(0, (int)((x0 - B.x0) / PX)); i < std::min(B.w, (int)((x1 - B.x0) / PX)); i++) { const double x = B.x0 + (i + .5) * PX, z = B.z0 + (j + .5) * PX; const int u = std::min(w - 1, std::max(0, (int)((x - x0) / (x1 - x0) * w))), v = std::min(h - 1, std::max(0, (int)((z1 - z) / (z1 - z0) * h))); const uint8_t* q = p + (v * w + u) * 3; veg.at(i, j) = (uint8_t)std::lround(128 + 127.0 * (q[0] - q[1]) / std::max(1, q[0] + q[1])); } stbi_image_free(p); } }
  if (mode == "measure") { measure(); probes(); } else bake(argc > 4 ? argv[4] : "land.bin");
}
