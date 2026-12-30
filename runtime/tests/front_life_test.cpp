// front_life_test: what stands at the foot of the street fronts, in the game's own tile build, either city: longest stretch of wall with no opening, by style and ground storey; and what a San Francisco front door has beside it.
// ENGINE_REPO=… front_life lat,lon,r   CITY=paris-centre   CAM=1 cameras   LONG=10 m
#include <cstdio>
#include <map>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "door_side.hpp"
#include "furniture_fine.hpp"
using namespace geo;
static int threw = 0;
int main(int argc, char** argv) {
  const std::string name = std::getenv("CITY") ? std::getenv("CITY") : "san-francisco", root = std::getenv("ENGINE_REPO"); const bool paris = name.find("san-") != 0; const double LONG = std::getenv("LONG") ? atof(std::getenv("LONG")) : 10; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  loadStyles(root + "/runtime/data/buildings/styles.json"); loadHandLooks(*profile::load(root, "paris-centre")); loadSpecials(cityReadFile(root + "/data/appearance/specials.json")); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
  std::set<std::pair<int, int>> avail, in, want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180); double la, lo, cr; std::sscanf(argv[1], "%lf,%lf,%lf", &la, &lo, &cr); const double cx = (lo - lon0) * KX, cz = (la - lat0) * KZ;
  for (auto& q : avail) if ((q.first + 1) * T > cx - cr && q.first * T < cx + cr && (q.second + 1) * T > cz - cr && q.second * T < cz + cr) want.insert(q);
  BuildingsEnv env; env.city = &cd; door_side::Side S; S.porte = paris; struct K { int walls = 0, empty = 0; double m = 0; std::string ex; }; std::map<std::string, K> kinds; int walls = 0, empty = 0, doors = 0, no = 0, lamp = 0, box = 0, gar[8] = {}, garages = 0, cams = 0; double emptyM = 0, allM = 0; size_t tris = 0, marks = 0; std::set<int> colours;
  door_side::SEEN = [&](const WallPlan& w, const FacadePlan& p, int foot, int street, double ax, double az, double nx, double nz, double ux, double uz, double len, double baseY, double seed, size_t m0) {
    if (p.storeys.empty() || p.storeys[0].y0 > .5 || street != 2 || std::hypot(ax - cx, az - cz) > cr) return; marks += S.marks.size() - m0;
    std::vector<std::pair<double, double>> op; bool sunk = false, shop = !w.spans.empty(); for (const auto& q : w.spans) op.push_back({q.t0, q.t1}); std::set<std::string> el;
    for (const Cell& c : w.cells) if (c.y0 < 1.5 && c.y1 > 1.2) { const std::string& e = c.element; const size_t at = e.rfind('/'); const std::string k = at == std::string::npos ? e : e.substr(at + 1); if (k == "buried") sunk = true; if (k != "wall" && k != "plinth" && k != "buried" && k != "blank" && k != "pier" && k != "quoin") op.push_back({c.x0, c.x1}); else el.insert(k); }
    int d = 0, n = 0, l = 0, b = 0; for (size_t i = m0; i < S.marks.size(); i++) { const auto& m = S.marks[i]; const int k = m.kind; const double t = (m.x - ax) * ux + (m.z - az) * uz; const bool g = k >= fine::GARAGE_DOOR && k < fine::GARAGE_DOOR + 8, dr = k == fine::FRONT_DOOR || k == fine::FRONT_DOOR_GLASS || k == fine::PORTE; d += dr; n += k == fine::NUMBER_BRASS || k == fine::NUMBER_ENAMEL; l += k == fine::DOOR_LAMP; b += k == fine::LETTER_BOX; if (g) { gar[k - fine::GARAGE_DOOR]++; garages++; colours.insert((int)(m.a[0] * 50) * 10000 + (int)(m.a[1] * 50) * 100 + (int)(m.a[2] * 50)); }
      if (g || dr) op.push_back({t - 1, t + 1}); else if ((k >= fine::DOOR_POT && k <= fine::DOOR_BUSH) || k == fine::CELLAR || k == fine::CELLAR_GLASS) op.push_back({t - .4, t + .4}); }
    if (d) { doors++; no += n > 0; lamp += l > 0; box += b > 0; }
    if (len < LONG) return; std::sort(op.begin(), op.end()); double e = 0, run = 0; for (auto& q : op) { run = std::max(run, q.first - e); e = std::max(e, q.second); } run = std::max(run, len - e); walls++; allM += len; K& k = kinds[p.style + ":" + p.ground + (shop ? "+shop" : "") + (sunk ? "+sunk" : "")]; k.walls++;
    if (run >= LONG) { empty++; emptyM += run; k.empty++; k.m += run; char q[200]; std::snprintf(q, 200, "run %.0f y1 %.1f foot %d ll=%.6f,%.6f bearing=%.0f", run, p.storeys[0].y1, foot, lat0 + (az + uz * len / 2) / KZ, lon0 + (ax + ux * len / 2) / KX, std::fmod(std::atan2(nx, nz) * 57.29578 + 360, 360)); if (k.ex.empty()) { k.ex = q; for (auto& s : el) k.ex += " " + s; } }
    if (std::getenv("CAM") && foot + paris && len > 6 && cams++ % atoi(std::getenv("CAM")) == 0) std::printf("CAM %s len %.1f run %.1f ll=%.6f,%.6f bearing=%.0f\n", (p.style + ":" + p.ground).c_str(), len, run, lat0 + (az + uz * len / 2) / KZ, lon0 + (ax + ux * len / 2) / KX, std::fmod(std::atan2(nx, nz) * 57.29578 + 360, 360)); };
  for (auto& k : want) { std::vector<std::pair<int, int>> need; for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) if (avail.count({k.first + x, k.second + z}) && in.insert({k.first + x, k.second + z}).second) need.push_back({k.first + x, k.second + z});
    for (auto& lt : cd.readSome(need)) if (lt.present) cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); std::map<std::string, MeshBuilder> by; S.marks.clear(); door_side::Collect q(&S); buildingsStep(env, tileKeyStr(k.first, k.second), by, [](const BuildingCall&) {}, [](const BuildingCall&, const std::exception& e) { std::printf("threw %s\n", e.what()); threw++; }); for (auto& [n, m] : by) tris += m.indices.size() / 3; }
  std::printf("street walls over %.0f m %d (%.0f m), with %.0f m or more of empty wall %d (%.0f m) | doors %d: number %d lamp %d letter box %d | garages %d of kinds", LONG, walls, allM, LONG, empty, emptyM, doors, no, lamp, box, garages); for (int g : gar) std::printf(" %d", g); std::printf(", colours %zu | marks %zu, wall triangles %zu\n", colours.size(), marks, tris);
  std::vector<std::pair<std::string, K>> v(kinds.begin(), kinds.end()); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second.empty > b.second.empty; }); for (size_t i = 0; i < v.size() && i < 9; i++) if (v[i].second.empty) std::printf("  %-34s %4d of %4d, %.0f m | %s\n", v[i].first.c_str(), v[i].second.empty, v[i].second.walls, v[i].second.m, v[i].second.ex.c_str());
  // the worst allowed: today's (29 Dec 2026) at the points of check.sh. Paris's empty walls are sunk ground storeys.
  const int emptyMost = paris ? 21 : 0, doorsLeast = paris ? 114 : 524;
  if (empty > emptyMost || doors < doorsLeast || threw) { std::printf("FAIL empty walls %d (at most %d), doors %d (at least %d), %d threw\n", empty, emptyMost, doors, doorsLeast, threw); return 1; }
  return 0;
}
