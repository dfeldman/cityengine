// camera_soak ROOT CITY LAT,LON MINUTES [VIEW 1|2] [WATTS] : a hands-off ride of the real free rider; is he, and is the road ahead of him, to be seen from the camera behind him, and how calmly does it move?
// What hides him is this test's own list of what is DRAWN (crowns as measured on the tree models, trunks, market cloth, houses, ground, retaining walls), not what the camera believes.
// VIEW 0: a hash of eye and target (first person must not change). JUMP=1: set down there as from the map, watched for MINUTES.
#define main fr_main
#include "free_rider_test.cpp"
#undef main
#include "city_buildings.hpp"
#include "ride/free_tents.hpp"
struct Leaf { double x, z, r, lo, hi, y; bool tent; };
struct DrawnThings {
  CityData cd; std::unique_ptr<City> city; std::set<std::pair<int, int>> avail, in; std::map<std::pair<int, int>, std::vector<Leaf>> at; std::map<std::pair<int, int>, TileData> raw;
  DrawnThings(const std::string& root, const std::string& n) { cd.setup(root, n); loadStyles(root + "/runtime/data/buildings/styles.json"); city.reset(new City(cd.index, cd.profile, root + "/public/cities/" + n + "/v3/")); for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n}); }
  static void shape(int form, double& r, double& lo) {   // tools: leaves of the models' finest level, 3 % lowest and 90 % widest, as shares of the height
    static const std::map<std::string, std::pair<double, double>> M = {{"plane", {.30, .36}}, {"laurel", {.27, .32}}, {"ficus", {.33, .55}}, {"myrtle", {.46, .36}}, {"olive", {.38, .36}}, {"bottlebrush", {.37, .30}}, {"plum", {.28, .37}}, {"blossom", {.27, .36}}, {"pear", {.26, .45}}, {"eucalyptus", {.31, .51}}, {"pine", {.20, .55}}, {"cypress", {.33, .29}}, {"ficusGiant", {.35, .59}}, {"columnar", {.08, .15}}, {"weeping", {.5, .30}}, {"canary", {.3, .75}}, {"fan", {.12, .85}}, {"queen", {.15, .8}}, {"spiky", {.15, .7}}, {"windmill", {.12, .75}}};
    const auto i = M.find(veg::formOf(form)); r = i == M.end() ? .32 : i->second.first; lo = i == M.end() ? .35 : i->second.second;
  }
  void tile(int x, int z, ride::FreeWorld* tents) {
    std::vector<std::pair<int, int>> v; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (avail.count({x + i, z + j}) && in.insert({x + i, z + j}).second) v.push_back({x + i, z + j});
    for (auto& lt : cd.readSome(v)) if (lt.present) { city->ingest(lt.t); auto& L = at[{lt.x, lt.z}]; for (const veg::Planting& p : veg::unpackPlantings(lt.t.plantings, lt.t.plantingY ? &*lt.t.plantingY : nullptr)) { double r, lo; shape(p.form, r, lo); L.push_back({p.x, p.z, r * p.height, lo * p.height, p.height, p.y ? *p.y : p.ground.value_or(NAN), false}); }
      raw[{lt.x, lt.z}] = std::move(lt.t); }
  }
  bool cloth(int x, int z, ride::CityFreeWorld& w) {   // the stalls, into the test's list and into the camera's world
    auto i = raw.find({x, z}); if (i == raw.end()) return false; const std::string key = i->second.key.empty() ? tileKeyStr(x, z) : i->second.key; auto f = ride::makeFreeTile(i->second); f->veils.clear(); ride::openTents(*f, *city, i->second, key);
    for (auto& q : f->veils) at[{x, z}].push_back({q.x, q.z, q.r, q.lo, q.hi, NAN, true}); if (!f->veils.empty()) { auto g = std::make_unique<ride::FreeTile>(); g->key = "tents:" + key; g->veils = f->veils; w.add(std::move(g)); } raw.erase(i); return true;
  }
};
enum { NONE, GROUND, HOUSE, WALL, CROWN, TRUNK, TENT, KINDS }; static const char* KN[] = {"-", "ground", "house", "wall", "crown", "trunk", "tent"};
int main(int argc, char** argv) {
  const std::string root = argv[1], name = argv[2]; double lat, lon; std::sscanf(argv[3], "%lf,%lf", &lat, &lon); const double minutes = std::atof(argv[4]); const int view = argc > 5 ? std::atoi(argv[5]) : 2; const double DT = 1 / 30.; const bool jump = std::getenv("JUMP") != nullptr;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; }); tune::apply({});
  DrawnThings D(root, name); Town c(name); c.watts = argc > 6 ? std::atof(argv[6]) : 150; const auto P0 = c.cd.proj->toLocal({lat, lon}); const auto on = std::getenv("LAND_OLD") ? ride::nearestOnGraph(c.rides, {P0.x, P0.z}) : ride::landOn(c.rides, {P0.x, P0.z}); const auto& E = c.rides.edge(on->edgeId);
  c.nav->placeAt({on->edgeId, on->s, false}); c.frame->clearRoute(); c.stream(c.nav->at()); c.rider->place(); c.rider->cam.chosen = view;
  { const auto a = c.nav->at(); std::printf("LANDED %s kind=%s '%s' foot=%d tunnel=%d bore=%d trail=%d noBike=%d len=%.0f off=%.1f m rider y=%.1f terrain=%.1f\n", argv[3], E.kind.c_str(), E.name.c_str(), E.foot, E.tunnel, E.bore, E.trail, E.noBike, E.length, std::hypot(a.x - P0.x, a.z - P0.z), c.rider->y, c.cd.heightAt(a.x, a.z)); }
  const auto where = [&](double x, double z) { const auto l = c.cd.proj->toLatLon({x, z}); char b[64]; std::snprintf(b, 64, "%.6f,%.6f", l.lat, l.lon); return std::string(b); };
  std::vector<const Leaf*> nearL; ride::CityFreeWorld& W = *c.world;
  const auto leaf = [&](const Leaf& q, double x, double y, double z) { const double y0 = std::isfinite(q.y) ? q.y : c.cd.heightAt(q.x, q.z), d2 = (x - q.x) * (x - q.x) + (z - q.z) * (z - q.z); if (!q.tent && d2 < .2 * .2 && y > y0 && y < y0 + q.lo + 1) return (int)TRUNK; if (d2 > q.r * q.r) return (int)NONE; const double k = (y - y0 - (q.lo + q.hi) / 2) / ((q.hi - q.lo) / 2); return (q.tent ? std::fabs(k) < 1 : d2 / (q.r * q.r) + k * k < 1) ? (int)(q.tent ? TENT : CROWN) : (int)NONE; };
  const auto between = [&](const ride::Vec3& a, const ride::Vec3& b, bool hill) {   // what is drawn between two points; leaves only when over half a metre of them
    const double L = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z)); const int n = std::max(2, (int)std::ceil(L / .12)); double in = 0;
    for (int i = 0; i < n; i++) { const double u = (i + .5) / n, x = a.x + (b.x - a.x) * u, y = a.y + (b.y - a.y) * u, z = a.z + (b.z - a.z) * u; for (auto* q : nearL) { const int k = leaf(*q, x, y, z); if (k == TENT || k == TRUNK) return k; if (k == CROWN && (in += L / n) > .5) return (int)CROWN; } }
    const int m = std::max(2, (int)std::ceil(L / .3)); for (int i = 0; i < m; i++) { const double u = (i + .5) / m, x = a.x + (b.x - a.x) * u, y = a.y + (b.y - a.y) * u, z = a.z + (b.z - a.z) * u; if (W.hard(x, y, z)) { if (y < c.cd.heightAt(x, z) + .1) { if (hill) return (int)GROUND; } else return (int)HOUSE; } }
    return W.barred(a.x, a.z, b.x, b.z, c.rider->y) && std::min(a.y, b.y) < c.rider->y + 1 ? (int)WALL : (int)NONE;
  };
  double S = 0, hid = 0, eyes = 0, road = 0, lens = 0; double byR[KINDS] = {}, byA[KINDS] = {}; long hops = 0, flips = 0; int was = -1; std::vector<float> vs, as, js, ws; ride::Vec3 e0{}, w1{}, w2{}, a0{}; double w0 = 0, wx0 = 0; int have = 0; std::map<std::string, std::pair<double, std::string>> worst; uint64_t hash = 1469598103934665603ull; std::pair<int, int> cur{1 << 30, 0}; std::set<std::pair<int, int>> laid; double back = 0, ms = 0;
  const long n = (long)(minutes * 60 / DT); long resc = 0;
  for (long i = 0; i < n; i++) {
    const auto [a, b] = c.cd.tileOf(c.rider->x, c.rider->z); if (std::pair<int, int>{a, b} != cur) { cur = {a, b}; for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) D.tile(a + x, b + z, nullptr); for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) if (laid.insert({a + x, b + z}).second) D.cloth(a + x, b + z, W); }
    const auto& o = c.step(DT); const double x = c.rider->x, y = c.rider->y, z = c.rider->z; const auto& q = c.rider->cam;
    for (double f : {o.eye.x, o.eye.y, o.eye.z, o.target.x, o.target.y, o.target.z}) { uint64_t u; std::memcpy(&u, &f, 8); hash = (hash ^ u) * 1099511628211ull; }
    if (jump && (i == 0 || i % 90 == 89)) std::printf("  %5.1f s at %s y=%.1f terrain=%.1f eye back %.1f up %.1f\n", i * DT, where(x, z).c_str(), y, c.cd.heightAt(x, z), std::hypot(o.eye.x - x, o.eye.z - z), o.eye.y - y);
    nearL.clear(); for (int tz = -1; tz <= 1; tz++) for (int tx = -1; tx <= 1; tx++) { auto it = D.at.find({a + tx, b + tz}); if (it != D.at.end()) for (auto& l : it->second) if (std::hypot(l.x - x, l.z - z) < 12 + l.r) nearL.push_back(&l); }
    const ride::Vec3 head{x, y + 1.5, z}, hip{x, y + .9, z}; const double fx = std::sin(c.rider->heading), fz = std::cos(c.rider->heading); S += DT; const double g8 = W.ground(x + fx * 8, z + fz * 8, y + 1).ok ? W.ground(x + fx * 8, z + fz * 8, y + 1).y : y; const ride::Vec3 r1{x + fx * 8, g8 + .5, z + fz * 8}, r2{x + fx * 8, g8 + 1.6, z + fz * 8};
    int kR = between(o.eye, head, true); if (kR) kR = between(o.eye, hip, true) ? kR : NONE; int kA = between(o.eye, r1, false); if (kA) kA = between(o.eye, r2, false) ? kA : NONE; bool in = W.hard(o.eye.x, o.eye.y, o.eye.z); for (auto* l : nearL) in = in || leaf(*l, o.eye.x, o.eye.y, o.eye.z);
    const bool own = q.seen() == 0; back += std::hypot(o.eye.x - x, o.eye.z - z) * DT; if (own) eyes += DT; else { byR[kR] += DT; if (kR) hid += DT; } byA[kA] += DT; if (kA) road += DT; if (in) lens += DT; if (was >= 0 && q.seen() != was) flips++; was = q.seen();
    if (own || kR || kA || in) { auto& w = worst[c.nav->edge().name + "|" + std::to_string((long)std::floor(x / 60)) + "," + std::to_string((long)std::floor(z / 60))]; w.first += DT; if (w.second.empty()) w.second = where(x, z) + " " + (own ? "own eyes" : kR ? KN[kR] : kA ? std::string("road:") + KN[kA] : "lens in"); }
    const ride::Vec3 e{o.eye.x - x, o.eye.y - y, o.eye.z - z}; if (c.rider->stats.rescues != resc) { resc = c.rider->stats.rescues; have = 0; }   // the eye against the rider
    const ride::Vec3 v{(e.x - e0.x) / DT, (e.y - e0.y) / DT, (e.z - e0.z) / DT}, ac{(o.eye.x - 2 * w1.x + w2.x) / DT / DT, (o.eye.y - 2 * w1.y + w2.y) / DT / DT, (o.eye.z - 2 * w1.z + w2.z) / DT / DT}, jk{(ac.x - a0.x) / DT, (ac.y - a0.y) / DT, (ac.z - a0.z) / DT}; const double wx = std::atan2(o.target.y - o.eye.y, std::hypot(o.target.x - o.eye.x, o.target.z - o.eye.z)) * 57.3; auto len = [](const ride::Vec3& p) { return (float)std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z); };
    if (std::getenv("SHOW") && (len(v) * DT > .4 || (kR == GROUND && i % 15 == 0))) std::printf("  SHOW %.1f s ll=%s v %.1f y %.1f terrain %.1f eye back %.1f up %.1f floor %.1f %s\n", i * DT, where(x, z).c_str(), c.rider->v, y, c.cd.heightAt(x, z), std::hypot(e.x, e.z), e.y, W.floorAt(o.eye.x, o.eye.y, o.eye.z), KN[kR]);
    if (have > 0) { vs.push_back(len(v)); ws.push_back((float)std::fabs((wx - wx0) / DT)); if (len(v) * DT > .25) hops++; } if (have > 1) as.push_back(len(ac)); if (have > 2) js.push_back(len(jk)); have++; e0 = e; w2 = w1; w1 = o.eye; a0 = ac; wx0 = wx; (void)w0;
  }
  auto pc = [&](std::vector<float>& v, double p) { if (v.empty()) return 0.f; std::sort(v.begin(), v.end()); return v[std::min(v.size() - 1, (size_t)(p * v.size()))]; };
  std::printf("CAM %s %s view %d %.0f min %.1f km | rider hidden %.2f%% (", name.c_str(), argv[3], view, minutes, c.dist / 1000, 100 * hid / S); for (int k = 1; k < KINDS; k++) if (byR[k] > 0) std::printf("%s %.2f ", KN[k], 100 * byR[k] / S); std::printf(") own eyes %.2f%% flips %ld | road hidden %.2f%% (", 100 * eyes / S, flips, 100 * road / S); for (int k = 1; k < KINDS; k++) if (byA[k] > 0) std::printf("%s %.2f ", KN[k], 100 * byA[k] / S);
  std::printf(") lens inside %.2f%% | mean back %.1f | speed 99.9%% %.1f max %.1f m/s, hops %ld, accel 99.9%% %.0f max %.0f, jerk 99.9%% %.0f max %.0f, pitch 99.9%% %.0f max %.0f deg/s | rider step %.3f ms | hash %016llx\n", 100 * lens / S, back / S, pc(vs, .999), pc(vs, 1), hops, pc(as, .999), pc(as, 1), pc(js, .999), pc(js, 1), pc(ws, .999), pc(ws, 1), c.riderMs / c.steps, (unsigned long long)hash);
  std::vector<std::pair<double, std::string>> w; for (auto& q : worst) w.push_back({q.second.first, q.first.substr(0, q.first.find('|')) + " " + q.second.second}); std::sort(w.rbegin(), w.rend()); for (size_t i = 0; i < w.size() && i < 6; i++) std::printf("  WORST %.1f s %s\n", w[i].first, w[i].second.c_str());
}
