// beach_people — who and what is on San Francisco's four beaches: Ocean Beach, Baker Beach, Crissy Field, Aquatic Park. Fails (exit 1) when a beach has gone empty, when people stand under or over the sand, or
// when nobody of cast.bin is there to be them. (They vanished once unnoticed, 23 December 2026.)       bin/beach_people [WHY=1: what each plot was refused for]
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "beach_life.hpp"
using namespace geo;
namespace bl = geo::beachlife; namespace gb = geo::people::beach;
int main() {
  const std::string name = "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : ENGINE_REPO;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const auto sh = beachsurf::indexShore(cd.index); const auto where = bl::beachesOf(sh, cd.profile->places<places::CalmBeaches>(), [&](double la, double lo) { return cd.proj->toLocal({la, lo}); }); if (!where) { std::printf("FAIL no beaches\n"); return 1; } const auto& shore = where->shore; const bool why = std::getenv("WHY"); int bad = 0;
  geo::cast::Cast C; const bool cast = C.load(cityReadFile(root + "/runtime/assets/people/cast.bin")); std::printf("cast ok %d own beach people %d; zones %zu cells %zu\n", (int)cast, C.kids - C.town, where->zones.size(), shore.grid.size()); if (cast && C.kids - C.town < 6) bad++;
  struct B { const char* n; double la, lo, r; int people, props; }; const B BS[] = {{"Ocean Beach", 37.7560, -122.5090, 2600, 300, 600}, {"Baker Beach", 37.7925, -122.4835, 600, 40, 60}, {"Crissy Field", 37.8055, -122.4560, 900, 15, 20}, {"Aquatic Park", 37.8070, -122.4230, 250, 5, 5}};
  for (const B& b : BS) { const double X = (b.lo - lon0) * KX, Z = (b.la - lat0) * KZ; const int R = (int)std::ceil(b.r / T); std::vector<std::pair<int, int>> ts; const double rx = b.r > 2000 ? 700 : b.r; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const std::pair<int, int> k{(int)std::floor(X / T) + i, (int)std::floor(Z / T) + j}; if (avail.count(k) && std::fabs(i * T) <= rx) ts.push_back(k); }
    std::vector<std::string> keys; for (auto& k : ts) keys.push_back(tileKeyStr(k.first, k.second)); for (auto& lt : cd.readSome(ts)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); }
    std::vector<bl::Tile> laid; int people = 0, what[9] = {}, props = 0, balls = 0, noone = 0, off = 0, sandT = 0; long why_[8] = {}; double worst = 0; int sandless = 0;
    for (size_t n = 0; n < ts.size(); n++) { const TileData* t = cd.tileAt(keys[n]); if (!t) continue; bool s = false; for (auto& a : t->areas) s = s || a.kind == "sand"; sandT += s; const double x0 = ts[n].first * T, z0 = ts[n].second * T; const auto H = [&](double x, double z) { return city.terrain->rawHeightAt(x, z); };
      auto o = bl::build(*t, x0, z0, x0 + T, z0 + T, *where, H); bl::seated(o, [&](double x, double z) { return city.terrain->heightAt(x, z); }); laid.push_back(o); people += (int)o.people.size(); props += (int)o.props.size(); balls += (int)o.balls.size();
      for (const auto& a : o.people) { what[a.what]++; if (cast && bl::personFor(C, a) < 0) noone++; const double d = a.y - city.terrain->heightAt(a.x, a.z); worst = std::max(worst, std::fabs(d)); off += std::fabs(d) > .15; }
      if (why && (s || shore.grid.size())) for (double z = z0; z < z0 + T; z += 5) for (double x = x0; x < x0 + T; x += 5) { bool on = false; for (auto& a : t->areas) if (a.kind == "sand" && beachsurf::inRingFlat(a.ring, x, z)) on = true; if (!on) continue; why_[0]++; gb::Shore f; if (!shore.at(x, z, f, bl::BEACH_FAR + 30)) { why_[1]++; continue; } if (-f.s < gb::NEAR_WATER) why_[2]++; else if (-f.s > bl::BEACH_FAR) why_[3]++; else if (!gb::inBeachZone(where->zones, x, z)) why_[4]++; else why_[5]++; } }
    const bool fail = people - noone < b.people || props < b.props || off; bad += fail; std::printf("%s %s: tiles %zu with sand %d; people %d (lie %d sit %d chair %d stand %d walk %d ball %d) things %d balls %d; nobody for %d; off the ground %d (worst %.2f)\n", fail ? "FAIL" : "ok  ", b.n, ts.size(), sandT, people, what[0] + what[1], what[2] + what[3], what[4] + what[5], what[6], what[7], what[8], props, balls, noone, off, worst);
    // the runtime side: what people_port.cpp hands to drawing for an eye there (the same functions), by day, by night and in rain
    if (cast) { struct E { const char* at; double la, lo; int beach; }; const E ES[] = {{"promenade, Lincoln Way", 37.7640, -122.5105, 0}, {"promenade, north end", 37.7735, -122.5118, 0}, {"on the sand", 37.7600, -122.5110, 0}, {"Baker Beach", 37.7925, -122.4835, 1}, {"Crissy Field", 37.8060, -122.4530, 2}, {"Aquatic Park", 37.8068, -122.4235, 3}};
      auto seen = [&](double x, double z, double R, double night, double pour, size_t& things) { bl::Handed h; for (const auto& t : laid) bl::hand(C, t, x, z, R, bl::stay(night, pour), h); things = h.props.size(); int n = 0; for (const auto& g : h.guests) n += std::hypot(g.a->x - x, g.a->z - z) < R; return n; };
      for (const E& e : ES) { if (e.beach != (int)(&b - BS)) continue; const double x = (e.lo - lon0) * KX, z = (e.la - lat0) * KZ; size_t th, tn, tf; const int far = seen(x, z, 400, 0, 0, th), near = seen(x, z, 120, 0, 0, tn), dark = seen(x, z, 400, 1, 0, tf), wet = seen(x, z, 400, 0, 1, tf); const int least = e.beach < 1 ? 60 : e.beach < 2 ? 30 : 5; const bool no = far < least || near < least / 6 || dark > far / 8 + 2 || wet > far / 8 + 2; bad += no;
        std::printf("%s   handed to drawing, %s: %d people %zu things in 400 m, %d and %zu in 120 m; night %d, downpour %d\n", no ? "FAIL" : "ok  ", e.at, far, th, near, tn, dark, wet); } }
    if (why) std::printf("     sand points %ld: no shore in reach %ld, too near the water %ld, too far %ld, out of zone %ld, good %ld\n", why_[0], why_[1], why_[2], why_[3], why_[4], why_[5]); }
  { bl::Choice c; c.stale(0, 0, false, 1, 15); const bool still = c.stale(1, 1, false, 1, 15), came = c.stale(1, 1, true, 1, 15), again = c.stale(1, 1, true, 1, 15), dusk = c.stale(1, 1, true, .5f, 15); const bool no = still || !came || again || !dusk; bad += no; std::printf("%s chosen again when the cast comes in while the rider stands still, and when night falls\n", no ? "FAIL" : "ok  "); }
  return bad ? 1 : 0;
}
