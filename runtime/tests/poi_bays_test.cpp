// poi_bays_test: geo/poi_bays.hpp and its hook in geo/signs.hpp, on the real tiles. From the repo root, on ml1 (tools/ml1.sh):
//   bin/poi_bays_test                      the rules (fill, shutters) and a few tiles of each city: nothing made up, nothing overlapping, any order alike
//   bin/poi_bays_test count CITY N [k m]   N tiles spread over the city (part k of m): how many shop bays, and what each shows, with
//                                          the tile's own names / pois.bin (OSM + Overture) / assets/poi (the registers added)
#define main pois_test_main
#include "landmark_shops.hpp"
#include "pois_test.cpp"
#include "shop_interiors.hpp"
#include "sign_letters.hpp"
#undef main
#ifndef BASE
#include "shop_signs.hpp"
#include "shop_display.hpp"
#include "shop_goods.hpp"
#endif
namespace pb = geo::poi_bays;

static pois::Index placesIn(const std::string& p) { pois::Index i; i.parse(slurp(p));
#ifndef BASE
  const auto W = words::load(".", p.find("san-francisco") != std::string::npos ? "san-francisco" : "paris-centre"); if (std::getenv("BARE_NAMES")) shop_names::know(i); else shop_names::christen(*W, i);   // (as signs_port.cpp)
#endif
  return i; }

/** the junctions that carry street names (game.ts:1250, as signs_test.cpp) */
static const std::vector<sg::SignedJunction>& junctionsOf(const std::string& id) {
  static std::map<std::string, std::vector<sg::SignedJunction>> all; auto it = all.find(id); if (it != all.end()) return it->second;
  std::vector<sg::SignedJunction> out; const ride::RideGraph rides = ride::loadRide("public/cities/" + id + "/v3");
  for (const ride::Node& node : rides.nodeList) {
    if (!rides.findNode(node.id)) continue;
    bool two = false; for (ride::Id arr : node.edges) if (ride::rideExits(rides, node.id, arr).size() >= 2) { two = true; break; }
    if (!two) continue;
    sg::SignedJunction j; j.at = {node.at.x, node.at.z};
    for (ride::Id eid : node.edges) { const ride::RideEdge& e = rides.edge(eid); if (!e.name.empty()) j.arms.push_back({e.name, ride::departureBearing(rides, e.id, node.id), e.width, e.walk}); }
    if (!j.arms.empty()) out.push_back(std::move(j));
  }
  return all[id] = std::move(out);
}
/** a tile's signs against the openings, corners, plots, plates and one another: how many break the rule, by which. Openings of a painted bay: to 0.85 of the storey */
static long boards = 0, onGlass = 0, stuck = 0;   // chalk boards; quads and things on and behind the glass
static long platesAll = 0, platesOn = 0;   // street plates, and those that lie on a shop's glass or fascia
struct Faults { long signs = 0, glass = 0, over = 0, plot = 0, corner = 0, each = 0, plate = 0, thing = 0, any = 0, letters = 0, quads = 0, canopies = 0, talls = 0, walls = 0;
  void add(const Faults& o) { signs += o.signs; glass += o.glass; over += o.over; plot += o.plot; corner += o.corner; each += o.each; plate += o.plate; thing += o.thing; any += o.any; letters += o.letters; quads += o.quads; canopies += o.canopies; talls += o.talls; walls += o.walls; } };
static const geo::letters::Glyphs& glyphs() { static const geo::letters::Glyphs G = geo::letters::Glyphs::fromJson(Json::parse(slurp("runtime/assets/signs/glyphs-shop.json"))); return G; }
static char kindOfName(const words::Words& W, const std::string& name) {
  static const auto kinds = shop_names::kindsOfNames(W.shopNames);
  const auto i = kinds.find(name);
  return i == kinds.end() ? 'f' : i->second;
}
static Faults faults(const sg::Result& r, bool paris) {
  const auto held = profile::load(".", paris ? "paris-centre" : "san-francisco"); const Profile& place = *held;
  struct R4 { const DrawnWall* w; double t0, t1, y0, y1, p0, p1; const void* own; }; std::vector<R4> all; Faults F;
  for (const sg::Hung& h : r.hung) {
#ifdef BASE
    const double hh = 0.42;
#else
    if (h.span >= 0) continue; const double hh = h.hh;
#endif
    all.push_back({h.wall, h.slot.t - h.slot.width / 2, h.slot.t + h.slot.width / 2, h.slot.y - h.wall->base - hh, h.slot.y - h.wall->base + hh, h.t1 > h.t0 ? h.t0 : -1e9, h.t1 > h.t0 ? h.t1 : 1e9, &h}); }
#ifndef BASE
  for (const auto& f : r.fascias) { const DrawnWall& w = *f.wall; const sg::Frame q = sg::wallFrame(w); geo::shop_signs::Rect at; MeshBuilder m; const geo::shop_signs::Place P{w.ax, w.az, q.ux, q.uz, q.nx, q.nz, w.base, w.shopY0};
    if (geo::shop_signs::build(m, glyphs(), P, f.span, f.name, place, at)) all.push_back({&w, at.t0, at.t1, at.y0, at.y1, f.span.t0, f.span.t1, &f}); else if (!f.name.empty()) F.letters++;
    F.quads += (long)m.vertexCount() / 4;
    if (geo::shop_signs::blade(m, glyphs(), P, f.span, f.name, place, w.shopY0, at)) all.push_back({&w, at.t0, at.t1, at.y0, at.y1, f.span.t0, f.span.t1, &f});
    const size_t b4 = m.vertexCount(); at = {0, 0, 0, 0}; if (geo::shop_signs::extras(m, glyphs(), P, f.span, f.name, place, at) && at.t1 > at.t0) { all.push_back({&w, at.t0, at.t1, at.y0, at.y1, f.span.t0, f.span.t1, nullptr}); (f.span.sign.marquee > 0 ? F.canopies : F.talls)++; } F.quads += (long)(m.vertexCount() - b4) / 4;
    std::vector<geo::shop_display::Zone> Z; const size_t b5 = m.vertexCount(); geo::shop_display::glass(m, glyphs(), P, f.span, f.name, place, &Z); double ct = 0; if (geo::shop_display::chalk(m, glyphs(), P, f.span, place, &ct)) boards++; onGlass += (long)(m.vertexCount() - b5) / 4; stuck += (long)Z.size();
    for (size_t a = 0; a < Z.size(); a++) { if (Z[a].y0 < f.span.sill - 1e-6 || Z[a].y1 > f.span.head + 0.02 || Z[a].t0 < f.span.g0 - 1e-6 || Z[a].t1 > f.span.g1 + 1e-6) F.glass++; for (size_t b = a + 1; b < Z.size(); b++) if (geo::shop_display::touch(Z[a], Z[b], 0)) F.each++; } }
  F.walls += (long)r.painted.size();
#endif
  std::vector<std::array<double, 4>> plates;   // x, z, y0, y1
  for (const auto& sm : r.meshes) if (sm.name.rfind("plaques:", 0) == 0) for (size_t v = 0; v + 3 < sm.mesh.vertexCount(); v += 4) plates.push_back({(sm.mesh.positions[v * 3] + sm.mesh.positions[v * 3 + 3]) / 2, (sm.mesh.positions[v * 3 + 2] + sm.mesh.positions[v * 3 + 5]) / 2, sm.mesh.positions[v * 3 + 1], sm.mesh.positions[v * 3 + 7]});
#ifndef BASE
  { std::set<const DrawnWall*> walls; for (const auto& f : r.fascias) walls.insert(f.wall); platesAll += (long)plates.size();   // a street's plate on a shop: on its glass or its fascia
    for (const auto& q : plates) { bool on = false; for (const DrawnWall* w : walls) { const sg::Frame f = sg::wallFrame(*w); const double d = std::fabs((q[0] - w->ax) * f.nx + (q[1] - w->az) * f.nz), t = (q[0] - w->ax) * f.ux + (q[1] - w->az) * f.uz; if (d < 0.35) for (const auto& p : w->spans) if (t + 0.5 > p.t0 + .005 && t - 0.5 < p.t1 - .005 && q[2] < w->base + std::max(p.band, p.head) - .005) on = true; } platesOn += on; } }
#endif
  for (size_t i = 0; i < all.size(); i++) {
    const R4& s = all[i]; const DrawnWall& w = *s.w; const sg::Frame f = sg::wallFrame(w); const double e = 0.005, gt = w.groundTop ? *w.groundTop - w.base : 0; bool g = false, t = false, o2 = false, p = false; F.signs++;
    const auto meets = [&](double t0, double t1, double y0, double y1) { return s.t0 < t1 - e && t0 < s.t1 - e && s.y0 < y1 - e && y0 < s.y1 - e; };
#ifndef BASE
    const bool blade = s.t1 - s.t0 < 0.1;
    for (const auto& q : w.spans) if (meets(q.t0 + (blade ? 0.26 : 0), q.t1 - (blade ? 0.26 : 0), 0, q.head)) g = true;
#endif
    for (const auto& q : w.shops) {
#ifndef BASE
      if (geo::spanAt(w.spans, (q[0] + q[1]) / 2) >= 0) continue;
#endif
      if (meets(q[0], q[1], 0, gt * 0.85)) g = true; }
    for (const auto& q : w.obstacles) if ((s.own || q.d > 0.18) && meets(q.t0, q.t1, q.y0 - w.base, q.y1 - w.base)) t = true;   // (a tall blade or a canopy, own null, stands clear of a flat band)
    for (size_t j = 0; j < all.size(); j++) if (j != i && all[j].w == s.w && meets(all[j].t0, all[j].t1, all[j].y0, all[j].y1)) o2 = true;
    for (const auto& q : plates) { const double d = std::fabs((q[0] - w.ax) * f.nx + (q[1] - w.az) * f.nz), qt = (q[0] - w.ax) * f.ux + (q[1] - w.az) * f.uz; if (d < 0.35 && meets(qt - 0.5, qt + 0.5, q[2] - w.base, q[3] - w.base)) p = true; }
    const bool over = s.own && s.y1 > gt + e, plot = s.t0 < s.p0 - e || s.t1 > s.p1 + e, corner = s.t0 < -e || s.t1 > w.len + e;
    if (std::getenv("SHOWBAD") && (g || t || o2 || p)) { std::string k; for (const auto& q : w.obstacles) if (meets(q.t0, q.t1, q.y0 - w.base, q.y1 - w.base)) k += q.kind + " "; std::printf("  %.2f..%.2f y %.2f..%.2f of len %.2f top %.2f: glass %d each %d plate %d %s\n", s.t0, s.t1, s.y0, s.y1, w.len, gt, g, o2, p, k.c_str()); }
    F.glass += g; F.over += over; F.plot += plot; F.corner += corner; F.each += o2; F.plate += p; F.thing += t; F.any += g || over || plot || corner || o2 || p || t;
  }
  return F;
}

static int count(const std::string& city, int N, int part, int parts) {
  CityData frame; frame.setup(".", city);
  std::vector<std::pair<int, int>> tiles;
  for (const Json& t : frame.index["tiles"].a) if (t["buildings"].n > 20) tiles.push_back({(int)t["tx"].n, (int)t["ty"].n});
  if (const char* c = std::getenv("MIDDLE")) {  // MIDDLE=lat,lon,km: only the tiles that near
    double la, lo, km; std::sscanf(c, "%lf,%lf,%lf", &la, &lo, &km); const Point m = frame.proj->toLocal({la, lo});
    tiles.erase(std::remove_if(tiles.begin(), tiles.end(), [&](const std::pair<int, int>& t) { return std::hypot((t.first + 0.5) * frame.TILE - m.x, (t.second + 0.5) * frame.TILE - m.z) > km * 1000; }), tiles.end());
  }
  std::sort(tiles.begin(), tiles.end());
  std::mt19937 rng(11); std::shuffle(tiles.begin(), tiles.end(), rng);
  const pois::Index before = placesIn("public/cities/" + city + "/pois.bin"), now = placesIn("runtime/assets/poi/" + city + ".bin");
  const pois::Index* use[4] = {nullptr, &before, &now, &now};  // 3: and the buildings built by them (poi_fronts.hpp)
  sg::Counts sum[4]; long named[4] = {}, wall[4] = {}, made[4] = {}; double ms[4] = {}, build[2] = {}; long verts[2] = {};
  Faults bad4; double signMs = 0; long signTris = 0;
  for (int i = part; i < N && i < (int)tiles.size(); i += parts) {
    const LatLon g = frame.proj->toLatLon({(tiles[(size_t)i].first + 0.5) * frame.TILE, (tiles[(size_t)i].second + 0.5) * frame.TILE});
    Area plain(city, g.lat, g.lon, 0), by(city, g.lat, g.lon, 0, &now);
    build[0] += plain.buildMs; build[1] += by.buildMs; verts[0] += plain.verts; verts[1] += by.verts;
    for (int m = 0; m < 4; m++) {
      Area& a = m == 3 ? by : plain;
      const sg::Signs S(city, a.profile, m == 3 ? junctionsOf(city) : std::vector<sg::SignedJunction>{}, {}, {}, {}, a.city.TILE);
      const auto t0 = std::chrono::steady_clock::now();
      const sg::Result r = a.signs(S, a.centreX, a.centreZ, use[m]);
      ms[m] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      if (m == 3) bad4.add(faults(r, a.profile->shops.fronts.joinery));
      sum[m].bays += r.c.bays; sum[m].bayShop += r.c.bayShop; sum[m].bayTrade += r.c.bayTrade; sum[m].bayJoined += r.c.bayJoined; sum[m].bayPlain += r.c.bayPlain; sum[m].bayShut += r.c.bayShut;
      sum[m].noRoom += r.c.noRoom; sum[m].bayUnsigned += r.c.bayUnsigned; sum[m].bayless += r.c.bayless; sum[m].fronted += r.c.fronted; sum[m].bayNobody += r.c.bayNobody; sum[m].onBay += r.c.onBay; sum[m].onWall += r.c.onWall; for (int q = 0; q < 9; q++) sum[m].bySource[(size_t)q] += r.c.bySource[(size_t)q];
      for (const sg::Hung& h : r.hung) {
        if (!h.real) { if (h.trade.empty()) made[m]++; continue; }
        bool on = false; for (const auto& b : h.wall->shops) if (h.slot.t >= b[0] - 0.3 && h.slot.t <= b[1] + 0.3) on = true;
        if (h.source != 8) (on ? named : wall)[m]++;
      }
    }
  }
  for (int m = 0; m < 4; m++) {
    const sg::Counts& c = sum[m];
    std::printf("ROW %d %d %ld %ld %ld %d %d %d %d %d %d %d %d %.0f", m, (m == 3 ? sum[3] : sum[2]).bays, named[m], wall[m], made[m], c.bayTrade, c.bayJoined, c.bayPlain, c.bayShut, c.noRoom, c.fronted, c.onBay, c.onWall, ms[m]);
    for (int q = 0; q < 9; q++) std::printf(" %d", c.bySource[(size_t)q]);
    std::printf(" %d %d %d %d\n", c.bayShop, c.bayNobody, c.bayUnsigned, c.bayless);
  }
  std::printf("GLASS %ld quads, %ld things on it, %ld chalk boards\n", onGlass, stuck, boards);
  std::printf("FAULTS %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld\n", bad4.signs, bad4.any, bad4.glass, bad4.over, bad4.plot, bad4.corner, bad4.each, bad4.plate, bad4.thing, bad4.letters, bad4.quads, bad4.canopies, bad4.talls, bad4.walls); (void)signMs; (void)signTris;
  std::printf("BUILD %.0f %.0f %ld %ld\n", build[0], build[1], verts[0], verts[1]);
  return 0;
}

#ifndef BAYS_MAIN
#define BAYS_MAIN main   // (lane_doors_test.cpp includes this file)
#endif
int BAYS_MAIN(int argc, char** argv) {
  loadStyles("runtime/data/buildings/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(*profile::load(".", "paris-centre"));
  if (argc > 3 && std::string(argv[1]) == "count") return count(argv[2], std::atoi(argv[3]), argc > 4 ? std::atoi(argv[4]) : 0, argc > 5 ? std::atoi(argv[5]) : 1);

#ifndef BASE
  if (argc > 4 && std::string(argv[1]) == "plates") {  // plates CITY lat lon [reach]: how many street plates lie on a shop or on a sign
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0; Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now); const sg::Signs S(city, a.profile, junctionsOf(city), {}, {}, {}, a.city.TILE); Faults F;
    std::vector<sg::PlateAt> all; for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &now); F.add(faults(r, a.city.profile->shops.fronts.joinery)); all.insert(all.end(), r.plates.begin(), r.plates.end()); }
    long shop = 0, ledge = 0, each = 0, high = 0; double mean = 0;   // over tile borders: every plate against every wall
    for (size_t i = 0; i < all.size(); i++) { const auto& q = all[i]; bool s1 = false, l1 = false, e1 = false;
      for (const auto& kv : a.walls) for (const DrawnWall& w : kv.second) { const sg::Frame f = sg::wallFrame(w); if (f.nx * q.nx + f.nz * q.nz < .9 || std::fabs((q.x - w.ax) * f.nx + (q.z - w.az) * f.nz) > .4) continue; const double t = (q.x - w.ax) * f.ux + (q.z - w.az) * f.uz, y = q.y - w.base; if (t < 0 || t > w.len) continue;
        const auto meets = [&](double t0, double t1, double y0, double y1) { return t - .5 < t1 && t0 < t + .5 && y - .25 < y1 && y0 < y + .25; }; for (const auto& p : w.spans) if (meets(p.t0, p.t1, 0, std::max(p.band, p.head))) s1 = true; for (const auto& o : w.obstacles) if (o.d > .1 && meets(o.t0, o.t1, o.y0 - w.base, o.y1 - w.base)) l1 = true; if (kv.first == q.building) { mean += y; high += y > 3.6; } }
      for (size_t k = 0; k < i; k++) if (std::hypot(all[k].x - q.x, all[k].z - q.z) < .9 && std::fabs(all[k].y - q.y) < .5 && all[k].nx * q.nx + all[k].nz * q.nz > .9) e1 = true; shop += s1; ledge += l1; each += e1; }
    std::printf("over tile borders: %zu plates, %ld on a shop, %ld on a ledge, awning or bracket, %ld on each other; %ld hang over 3.6 m, mean %.1f m\n", all.size(), shop, ledge, each, high, mean / std::max<size_t>(1, all.size()));
    std::printf("%s: %ld street plates, %ld on a shop; %ld signs: %ld on a plate, %ld on a ledge or bracket, %ld on each other, %ld on glass\n", city.c_str(), platesAll, platesOn, F.signs, F.plate, F.thing, F.each, F.glass); return 0;
  }
  if (argc > 4 && std::string(argv[1]) == "doubled") {  // doubled CITY lat lon reach: name plates on, and shops hung next door to, buildings whose landmark model carries its own signs; before and after geo/landmark_shops.hpp
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0;
    for (const bool after : {false, true}) {
      Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now, after); const auto man = landmarkManifest("public/landmarks", city, a.city.profile->id); const auto all = landmark_shops::noSign(man), flagged = landmark_shops::noSign(man, false);
      const sg::Signs S(city, a.profile, {}, after ? all : std::set<double>{}, {}, {}, a.city.TILE); long plates = 0, own = 0, boards = 0, next = 0, inside = 0;
      for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { const TileData* t = a.city.tileAt(tileKeyStr(a.centreX + dx, a.centreZ + dz)); if (!t) continue; const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &now); plates += r.c.named; boards += (long)r.fascias.size(); std::set<std::string> in;
        for (const auto& l : t->landmarks) if (all.count(l.id)) own++;
        if (const auto* v = now.within((a.centreX + dx) * a.city.TILE - 60, (a.centreZ + dz) * a.city.TILE - 60, ((a.centreX + dx) + 1) * a.city.TILE + 60, ((a.centreZ + dz) + 1) * a.city.TILE + 60).empty() ? nullptr : &now) for (const auto* p : v->within((a.centreX + dx) * a.city.TILE - 60, (a.centreZ + dz) * a.city.TILE - 60, ((a.centreX + dx) + 1) * a.city.TILE + 60, ((a.centreZ + dz) + 1) * a.city.TILE + 60)) if (landmark_shops::inLandmark(a.city, p->x, p->z)) in.insert(p->name);
        inside += (long)in.size(); for (const auto& f : r.fascias) if (in.count(f.name)) next++; }
      std::printf("%s %s: %ld name plates (%ld named buildings with a model, %zu ids flagged sign:false, %zu with a model); %ld shop boards, %ld of them for a shop inside a landmark (%ld such shops)\n", city.c_str(), after ? "after " : "before", plates, own, flagged.size(), all.size(), boards, next, inside); }
    return 0;
  }
  if (argc > 4 && std::string(argv[1]) == "tiny") {  // tiny CITY lat lon [reach]: doors in shop glass, and houses under 30 m2 with shop glass; compare with TUNE_GLASS_DOORS, TUNE_TINY_HOUSE
    tune::load("runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p, std::ios::binary); if (!f) return false; o.assign(std::istreambuf_iterator<char>(f), {}); return true; });   // (as the game has them)
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0; Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now); long small = 0, glass = 0, real = 0;
    for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) if (const TileData* t = a.city.tileAt(tileKeyStr(a.centreX + dx, a.centreZ + dz))) for (const auto& b : t->buildings) { double s = 0; const size_t m = b.ring.size() / 2; for (size_t i = 0, j = m - 1; i < m; j = i++) s += b.ring[j * 2] * b.ring[i * 2 + 1] - b.ring[i * 2] * b.ring[j * 2 + 1]; const auto w = a.walls.find(b.id); if (b.partOf || std::fabs(s) / 2 >= 30 || w == a.walls.end()) continue;
      small++; bool g = false, q = false; for (const DrawnWall& d : w->second) { g |= !d.shops.empty(); q |= !d.spans.empty(); } glass += g; real += q; }
    std::printf("%s: %ld doors, %ld reach past the glass, %ld with a dark panel; %ld houses under 30 m2, %ld with shop glass, %ld with a mapped shop's front\n", city.c_str(), DOORS_MADE.all.load(), DOORS_MADE.offGlass.load(), DOORS_MADE.solid.load(), small, glass, real); return 0;
  }
  if (argc > 4 && std::string(argv[1]) == "goods") {  // goods CITY lat lon [reach] [why]: which shops put goods out, and what stops the others
    namespace gg = geo::goods; const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0; Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now); const bool why = argc > 6;
    const sg::Signs S(city, a.profile, {}, {}, {}, {}, a.city.TILE); std::map<std::string, std::array<int, 3>> sum; long door[5] = {0, 0, 0, 0, 0}; std::map<int, int> doorKinds, seenKind; std::set<const DrawnWall*> once;
    for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { a.signs(S, a.centreX + dx, a.centreZ + dz, &now); const std::string key = tileKeyStr(a.centreX + dx, a.centreZ + dz); const TileData* own = a.city.tileAt(key); if (!own) continue;
      std::vector<PackedEdge> edges; std::set<double> seen; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const TileData* t = a.city.tileAt(tileKeyStr(a.centreX + dx + i, a.centreZ + dz + j))) for (const PackedEdge& e : t->edges) if (seen.insert(e.id).second) edges.push_back(e);
      const gg::Streets st(edges); for (const auto& b : own->buildings) { const auto w = a.walls.find(b.id); if (w == a.walls.end()) continue; for (const auto& d : w->second) { if (d.spans.empty() || d.len < 1 || !once.insert(&d).second) continue; const sg::Frame q = sg::wallFrame(d); const gg::Site s{d.ax, d.az, q.ux, q.uz, q.nx, q.nz};
        for (const auto& sp : d.spans) { gg::Laid L; gg::before(sp, s, st, *a.city.profile, [](double, double) { return 0.; }, {}, L); for (const auto& m : L.marks) if (m.kind >= gg::BOARD && gg::is(m.kind)) {   // the boards and what stands by the door: never the other city's, in a door, or in the way
            const bool board = m.kind <= gg::BOARD_PAINTED; const double mx = m.x - d.ax, mz = m.z - d.az, t = mx * q.ux + mz * q.uz, o = mx * q.nx + mz * q.nz - std::max(0., sp.out) - gg::OFF_WALL, half = board ? .36 : gg::bulkOf(m.kind).half, deep = board ? (o > .3 ? .70 : .47) : gg::bulkOf(m.kind).deep; door[0]++; doorKinds[m.kind]++;
            const bool paris = a.city.profile->shops.fronts.joinery; door[1] += gg::townOf(m.kind) == (paris ? gg::Town::American : gg::Town::French); door[2] += sp.d1 > sp.d0 && t + half > sp.d0 - gg::DOOR_FREE + .01 && t - half < sp.d1 + gg::DOOR_FREE - .01; const double off = std::max(0., sp.out) + gg::OFF_WALL; bool tight = false; for (int e = -1; e <= 1; e++) { const double x = d.ax + q.ux * (t + e * half), z = d.az + q.uz * (t + e * half); tight = tight || st.room(x, z, q.nx, q.nz, deep + off) < deep + off - .01; } door[3] += tight;
            for (const auto& o2 : L.marks) if (&o2 != &m && gg::is(o2.kind) && (o2.kind <= gg::SHELF_WOOD || o2.kind >= gg::BOARD || o2.kind == gg::STEPS || o2.kind == gg::RAIL || o2.kind == gg::BOOKS)) { const double t2 = (o2.x - d.ax) * q.ux + (o2.z - d.az) * q.uz, h2 = o2.kind >= gg::BOARD ? (o2.kind <= gg::BOARD_PAINTED ? .36 : gg::bulkOf(o2.kind).half) : .52; if (std::fabs(t - t2) < half + h2 - .02) { door[4]++; break; } }
            if (seenKind[m.kind]++ < 3) { const LatLon g = a.city.proj->toLatLon({m.x, m.z}); std::printf("DOOR %d %.6f,%.6f n %.0f %s/%s\n", m.kind - gg::BOARD, g.lat, g.lon, std::atan2(q.nx, q.nz) * 57.2958, sp.trade.c_str(), sp.kind.c_str()); } }
          if (sp.room >= 0 && !sp.shut) for (const auto& [n, k, share] : {std::tuple<const char*, uint32_t, double>{"CAT", 120, .09}, {"PLANT", 129, .3}}) if (shop_wish::chance(sp.seed, k * 7919u + 13u) < share && seenKind[(int)k]++ < 8) { const double t = (sp.g0 + sp.g1) / 2; const LatLon g = a.city.proj->toLatLon({d.ax + q.ux * t, d.az + q.uz * t}); std::printf("%s %.6f,%.6f n %.0f %s/%s\n", n, g.lat, g.lon, std::atan2(q.nx, q.nz) * 57.2958, sp.trade.c_str(), sp.kind.c_str()); }
          if (!L.wanted) continue; auto& c = sum[(sp.kind.empty() ? sp.trade : sp.kind)]; c[0]++; const bool got = !L.marks.empty(); c[1] += got; c[2] += (int)L.marks.size(); const double t = (sp.t0 + sp.t1) / 2, x = d.ax + q.ux * t, z = d.az + q.uz * t; const LatLon g = a.city.proj->toLatLon({x, z});
          if (why || got) std::printf("%s %.6f,%.6f n %.0f %s/%s %s\n", got ? "GOODS" : "none ", g.lat, g.lon, std::atan2(q.nx, q.nz) * 57.2958, sp.trade.c_str(), sp.kind.c_str(), st.why(x, z, q.nx, q.nz).c_str()); } } } }
    std::printf("DOORSIDE %ld pieces: %ld of the other city, %ld in a door, %ld in the way, %ld over other goods |", door[0], door[1], door[2], door[3], door[4]); for (const auto& [k, c] : doorKinds) std::printf(" %d:%d", k - gg::BOARD, c); std::printf("\n");
    for (const auto& [k, c] : sum) std::printf("%-14s %d of %d, %d pieces\n", k.c_str(), c[1], c[0], c[2]);
    return door[1] + door[2] + door[3] + door[4] ? 1 : 0;
  }
  if (argc > 4 && std::string(argv[1]) == "scripts") {  // scripts CITY lat lon [reach]: signs with a second line in another script; as laid from the walls (before) and from the finished signs
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0; Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now); sign_scripts::where() = {".", city};
    const sg::Signs S(city, a.profile, {}, {}, {}, {}, a.city.TILE); long all = 0, made = 0, want = 0, before = 0, laid = 0;
    for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &now); for (const auto& f : r.fascias) { const sg::Frame q = sg::wallFrame(*f.wall); all++; made += !f.span.han.empty(); want += sign_scripts::wants(f.span);
      for (const auto& s : f.wall->spans) if (std::fabs(s.t0 - f.span.t0) < 1e-6) { before += sign_scripts::wants(s); break; }
      MeshBuilder m; if (sign_scripts::lay(m, f.span, f.wall->ax, f.wall->az, q.ux, q.uz, q.nx, q.nz, f.wall->base)) { laid++; const double t = f.span.sign.t; const LatLon g = a.city.proj->toLatLon({f.wall->ax + q.ux * t, f.wall->az + q.uz * t}); std::printf("%.6f,%.6f n %.0f hw %.1f %s | %s\n", g.lat, g.lon, std::atan2(q.nx, q.nz) * 180 / M_PI, f.span.sign.hw, f.name.c_str(), sign_scripts::of(f.span)->text.c_str()); } } }
    std::printf("%ld signs, %ld with a made-up name in characters, %ld leave room for a second line, %ld were drawn from the walls, %ld are drawn from the signs\n", all, made, want, before, laid); return 0;
  }
  if (argc > 4 && std::string(argv[1]) == "twice") {  // twice CITY lat lon [reach]: the same text twice within 1 m on one front, from the built quads
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); const int n = argc > 5 ? std::atoi(argv[5]) : 0; const bool paris = city.rfind("paris", 0) == 0;
    Area a(city, std::atof(argv[3]), std::atof(argv[4]), n, &now); const sg::Signs S(city, a.profile, {}, {}, {}, {}, a.city.TILE); long signs = 0, layers = 0, shadows = 0, pairs = 0;
    namespace ss = geo::shop_signs; const auto lum = [](double r, double g, double b) { return 0.3 * r + 0.59 * g + 0.11 * b; };
    for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &now);
      struct B { const DrawnWall* w; std::string name; double t0, t1, y0, y1; }; std::vector<B> built;
      for (const auto& f : r.fascias) { const DrawnWall& w = *f.wall; const sg::Frame q = sg::wallFrame(w); ss::Rect at; MeshBuilder m; const ss::Place P{w.ax, w.az, q.ux, q.uz, q.nx, q.nz, w.base, w.shopY0};
        if (!ss::build(m, glyphs(), P, f.span, f.name, *a.profile, at)) continue; signs++; if (const char* dn = getenv("DUMP")) if (f.name == dn) { std::printf("dump %s %d %d %g %g %g\n", f.name.c_str(), (int)f.span.sign.shape, (int)f.span.sign.glow, f.span.sign.back[0], f.span.sign.back[1], f.span.sign.back[2]);
          for (size_t v = 0; v + 3 < m.vertexCount(); v += 4) { const int mode = (int)((-m.colors[v * 4 + 3] - 1) / 262144); std::printf("q %d %g %g %g", mode, m.colors[v * 4], m.colors[v * 4 + 1], m.colors[v * 4 + 2]); for (int k = 0; k < 4; k++) std::printf(" %g %g %g %g %g", (m.positions[(v + k) * 3] - w.ax) * q.ux + (m.positions[(v + k) * 3 + 2] - w.az) * q.uz, (double)m.positions[(v + k) * 3 + 1], (m.positions[(v + k) * 3] - w.ax) * q.nx + (m.positions[(v + k) * 3 + 2] - w.az) * q.nz, (double)m.uvs[(v + k) * 2], (double)m.uvs[(v + k) * 2 + 1]); std::printf("\n"); } } built.push_back({&w, f.name, at.t0, at.t1, at.y0, at.y1});
        struct Q { double x, y, z, h, l; }; std::map<std::array<float, 4>, std::vector<Q>> by; long twins = 0, dim = 0, letters = 0;
        for (size_t v = 0; v + 3 < m.vertexCount(); v += 4) { const int mode = (int)((-m.colors[v * 4 + 3] - 1) / 262144); if (mode != ss::LETTER && mode != ss::LIT_LETTER && mode != ss::TUBE && mode != ss::WALL_PAINT) continue;
          const auto c = [&](const auto& arr, size_t k) { return (arr[k] + arr[k + 6]) / 2; };   // the quad's centre
          const Q me{(m.positions[v * 3] + m.positions[v * 3 + 6]) / 2, (m.positions[v * 3 + 1] + m.positions[v * 3 + 7]) / 2, (m.positions[v * 3 + 2] + m.positions[v * 3 + 8]) / 2, std::fabs(m.positions[v * 3 + 7] - m.positions[v * 3 + 1]), lum(m.colors[v * 4], m.colors[v * 4 + 1], m.colors[v * 4 + 2])}; (void)c;
          auto& same = by[{(float)m.uvs[v * 2], (float)m.uvs[v * 2 + 1], (float)m.uvs[v * 2 + 4], (float)m.uvs[v * 2 + 5]}]; bool twin = false;
          for (const Q& o : same) { const double d = std::hypot(std::hypot(me.x - o.x, me.z - o.z), me.y - o.y); if (d > std::min(0.05, 0.3 * me.h)) continue; twin = true;
            // a shadow: far darker than the letters over it, darker than the board, and close to them (the back copy was laid first)
            const double bl = lum(f.span.sign.back[0], f.span.sign.back[1], f.span.sign.back[2]); if (o.l < 0.6 * me.l && o.l <= bl && d < 0.15 * me.h) dim++; else { twins++; } }
          if (!twin) letters++; same.push_back(me); }
        if (twins * 2 > letters) { layers++; if (layers <= 6) { const LatLon g = a.city.proj->toLatLon({w.ax + q.ux * (at.t0 + at.t1) / 2, w.az + q.uz * (at.t0 + at.t1) / 2}); std::printf("  %s %.6f,%.6f facing %.0f shape %d glow %d\n", f.name.c_str(), g.lat, g.lon, std::fmod(std::atan2(-q.nx, q.nz) * 180 / 3.14159265 + 360, 360), (int)f.span.sign.shape, (int)f.span.sign.glow); } }
        else if (dim * 2 > letters) shadows++; }
      for (const sg::Hung& h : r.hung) if (h.span < 0) { signs++; const double y = h.slot.y - h.wall->base; built.push_back({h.wall, h.name, h.slot.t - h.slot.width / 2, h.slot.t + h.slot.width / 2, y - h.hh, y + h.hh}); }
      for (size_t i = 0; i < built.size(); i++) for (size_t j = i + 1; j < built.size(); j++) { const B &p = built[i], &q = built[j]; if (p.w != q.w || sg::toUpper(p.name) != sg::toUpper(q.name)) continue;
        if (std::max(p.t0, q.t0) - std::min(p.t1, q.t1) < 1 && std::max(p.y0, q.y0) - std::min(p.y1, q.y1) < 1) { pairs++; if (pairs <= 4) std::printf("  two boards: %s\n", p.name.c_str()); } } }
    std::printf("TWICE %s %s,%s: %ld shop signs; the text twice on one board %ld; two boards of one name within 1 m %ld; (close dark shadows %ld)\n", city.c_str(), argv[3], argv[4], signs, layers, pairs, shadows);
    return 0;
  }
  if (argc > 4 && std::string(argv[1]) == "list") {  // list CITY lat lon [reach]: the shops round there: where to stand to look at each
    const std::string city = argv[2]; const pois::Index now = placesIn("runtime/assets/poi/" + city + ".bin"); Area a(city, std::atof(argv[3]), std::atof(argv[4]), argc > 5 ? std::atoi(argv[5]) : 0, &now); const int n = argc > 5 ? std::atoi(argv[5]) : 0;
    const sg::Signs S(city, a.profile, {}, {}, {}, {}, a.city.TILE); static const char* SH[] = {"none", "painted", "board", "round", "arch", "notch", "oval", "raised", "enamel", "glass", "lit", "brass", "neon", "wall", "cloth"};
    for (int dz = -n; dz <= n; dz++) for (int dx = -n; dx <= n; dx++) { const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &now);
      for (const auto& f : r.fascias) { const sg::Frame q = sg::wallFrame(*f.wall); const double t = (f.span.t0 + f.span.t1) / 2; const LatLon g = a.city.proj->toLatLon({f.wall->ax + q.ux * t, f.wall->az + q.uz * t});
        const auto* who = static_cast<const pois::Poi*>(f.span.who); const bool made = !f.span.shut && (!who || who->source == 8 || !who->sign.empty());
        std::printf("%.6f,%.6f n %.0f w %.1f %s%s %s%s%s %s%s | %s\n", g.lat, g.lon, std::atan2(q.nx, q.nz) * 180 / M_PI, f.span.t1 - f.span.t0, f.span.trade.c_str(), (made ? std::string(" MADE:") + (f.span.han.empty() ? kindOfName(*a.profile->words, f.name) : 'c') : std::string()).c_str(), SH[f.span.sign.shape], f.span.sign.glow ? "*" : "", f.span.sign.blade ? "+blade" : "", f.span.shut ? "SHUT" : "", f.span.awning[1] > 0 ? f.span.sign.valance > 0 ? "awn+name" : "awn" : "", (std::string(f.span.sign.tall > 1 ? "TALL " : "") + (f.span.sign.marquee > 0 ? "MARQUEE " : "") + f.name).c_str()); }
      for (const auto& f : r.painted) { const sg::Frame q = sg::wallFrame(*f.wall); const LatLon g = a.city.proj->toLatLon({f.wall->ax + q.ux * f.wall->len / 2, f.wall->az + q.uz * f.wall->len / 2}); std::printf("%.6f,%.6f n %.0f w %.1f PAINTED %.1f high | %s\n", g.lat, g.lon, std::atan2(q.nx, q.nz) * 180 / M_PI, f.wall->len, f.wall->top - f.wall->base, f.name.c_str()); } }
    return 0;
  }
#endif
  // the rules: a wall of ten 3.5 m bays, a shop on the third, a vacancy filing by the ninth
  std::vector<pb::Bay> bays;
  for (int i = 0; i < 10; i++) bays.push_back({0, i * 4.0, i * 4.0 + 3.5, 1000 + i * 4.0 + 1.75, 50, 0, 1, i == 2 ? 7 : -1});
  pois::Poi shut; shut.x = 1034; shut.z = 45; shut.trade = "closed"; shut.source = 7;
  std::vector<char> seen(10, 0); bool vacant = false;
  for (const pb::Fill& f : pb::fill(bays, *profile::load(".", "paris-centre"), {&shut}, 20)) {
    for (size_t i = f.bay0; i <= f.bay1; i++) { check(!seen[i], "a bay has one front"); seen[i] = 1; if (i == 8 && f.what == pb::Fill::Closed) vacant = true; }
    if (f.what == pb::Fill::Joined) check(f.shop == 7 && f.bay0 >= 1 && f.bay1 <= 4, "a shop grows only over its neighbours");
    if (f.what == pb::Fill::Trade) check(!f.trade.empty(), "a nameless shop has a trade");
  }
  for (int i = 0; i < 10; i++) check(i == 2 ? !seen[2] : seen[(size_t)i], "every bay but the claimed one is filled, once");
  check(vacant, "the vacancy filing shuts the bay by it");
  for (double p = 0.05; p < 1; p += 0.2) {
    MeshBuilder m; pb::shutter(m, 0, 0, 3, 0, 0, 1, 0, 2.6, V2{0, 0}, p);
    const double k = m.colors[0] * 17.3 + m.colors[1] * 31.7 + m.colors[2] * 57.1;
    check(m.vertexCount() > 100 && k - std::floor(k) < 0.25 && k - std::floor(k) > 0, "a shutter does not glow after dark");
  }
  for (const bool paris : {true, false}) {
    const auto w = words::load(".", paris ? "paris-centre" : "san-francisco");
    for (const words::Unknown& k : w->shopLabels.unknown) check(geo::shop_interiors::tradeNamed(paris ? geo::shop_interiors::Region::French : geo::shop_interiors::Region::American, k.trade, "x") >= 0, std::string("a room for ") + k.trade);
  }

  // the building's side: the shops of a wall get their bays, the rest are not shops
  { shop_wish::WallWish w; w.only = true; w.shops = {{12, 8, &w}, {5, 5, &bays}, {21, 4, &shut}};
    const std::vector<int> own = shop_wish::allot(w, 8, 0.5, 3); int mineN = 0, free = 0; for (const int o : own) { if (o >= 0) mineN++; if (o == -1) free++; }
    for (int i = 0; i < 3; i++) check(std::find(own.begin(), own.end(), i) != own.end(), "every shop has a bay");
    check(mineN >= 4 && free >= 1, "a shop grows, a bay is left for the door");
    w.shops.clear(); w.only = false; for (const int o : shop_wish::allot(w, 8, 0.5, 3)) check(o == -1, "no shops, nothing said"); }

  for (const bool built : {false, true}) for (const Spot6& s : {SPOTS[1], SPOTS[4]}) {
    const pois::Index now = placesIn("runtime/assets/poi/" + std::string(s.city) + ".bin"); pois::Index none, mixed;
    Area a(s.city, s.lat, s.lon, 0, built ? &now : nullptr);
    check(!now.empty(), "runtime/assets/poi/" + a.id + ".bin");
    mixed.originLat = now.originLat; mixed.originLon = now.originLon;   // (the made-up names go by the place on the globe)
    for (auto kv : now.tiles) { std::mt19937 rng(3); std::shuffle(kv.second.begin(), kv.second.end(), rng); for (const pois::Poi& p : kv.second) mixed.add(p); }
    const sg::Signs S(s.city, a.profile, {}, {}, {}, {}, a.city.TILE);
    const sg::Result r = a.signs(S, a.centreX, a.centreZ, &now);
    check(dump(a.signs(S, a.centreX, a.centreZ, nullptr)) == dump(a.signs(S, a.centreX, a.centreZ, &none)), "no file: the same signs");
    if (built) { Area m(s.city, s.lat, s.lon, 0, &mixed); const sg::Signs S2(s.city, m.profile, {}, {}, {}, {}, m.city.TILE); check(dump(r) == dump(m.signs(S2, m.centreX, m.centreZ, &mixed)), "the same fronts and signs whatever order the places came in"); }
    else check(dump(r) == dump(a.signs(S, a.centreX, a.centreZ, &mixed)), "the same signs whatever order the places came in");
    if (built) { const Faults F = faults(r, a.profile->shops.fronts.joinery); check(F.any == 0, "signs over glass, corners, each other: " + std::to_string(F.any) + " of " + std::to_string(F.signs)); }
    check(r.c.bays == r.c.bayShop + r.c.bayTrade + r.c.bayJoined + r.c.bayPlain + r.c.bayShut + (built ? 0 : r.c.bayUnsigned), "every bay is accounted for");
    std::set<std::string> made; for (const sg::Invented& v : S.invented) made.insert(v.name);
    for (const sg::Hung& h : r.hung) {
      check(!h.trade.empty(), "every shop has a trade: " + h.name);
      if (!h.real) check(!made.count(h.name), "no made-up brand: " + h.name);
      for (const sg::Hung& o : r.hung) if (&o != &h && o.wall == h.wall && !h.oldWay && !o.oldWay)
        check(std::fabs(o.slot.t - h.slot.t) >= (o.slot.width + h.slot.width) / 2 - 1e-6 || std::fabs(o.slot.y - h.slot.y) > 0.5, "boards do not overlap: " + h.name);
    }
    std::printf("%s: %d bays, true shop %d, true trade %d, second window %d, nameless %d, shut %d\n", s.label, r.c.bays, r.c.bayShop, r.c.bayTrade, r.c.bayJoined, r.c.bayPlain, r.c.bayShut);
  }
  std::printf("poi_bays: %ld checks, %ld failed\n", checks, bad);
  return bad || !checks ? 1 : 0;
}
