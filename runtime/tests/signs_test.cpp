// signs test: runtime/geo/signs.hpp (render/signs.ts Signs.build, sign-slots.ts, shopnames.ts) against golden/out/signs-<city>.jsonl (golden/signs.ts):
// the junctions from the ride graph (game.ts:1250), every building's drawn walls (buildings.ts recordWalls, built the golden's way), and per tile the
// layer's counters, the hung boards (spot and slot), and each page mesh's counts and weighted sums (full vertex streams for the first three tiles).
// Atlases are shared across tiles and each tile is released three tiles later, as the golden does. The terrain is the golden's analytic HEIGHT.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/signs_test.cpp -o runtime/build/signs_test
//   runtime/build/signs_test cite-mini        (from the repo root; paris-centre and sf-mini too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "arcades.hpp"
#include "layers.hpp"
#include "city_data.hpp"
#include "signs.hpp"
#include "ride/ridebin.hpp"
#include "ride/graph.hpp"

using namespace geo;
namespace sg = geo::signs;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

static Json wallJson(const DrawnWall& w) {
  Json o = Json::object();
  o.set("ax", w.ax); o.set("az", w.az); o.set("bx", w.bx); o.set("bz", w.bz); o.set("len", w.len); o.set("base", w.base);
  o.set("groundTop", w.groundTop ? Json(*w.groundTop) : Json());
  o.set("top", w.top);
  Json sh = Json::array(); for (const auto& s : w.shops) { Json p = Json::array(); p.push(Json(s[0])); p.push(Json(s[1])); sh.push(p); } o.set("shops", sh);
  Json ob = Json::array();
  for (const WallObstacle& x : w.obstacles) { Json q = Json::object(); q.set("t0", x.t0); q.set("t1", x.t1); q.set("y0", x.y0); q.set("y1", x.y1); q.set("d", x.d); q.set("kind", x.kind); ob.push(q); }
  o.set("obstacles", ob);
  return o;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  loadStyles("runtime/data/buildings/styles.json");
  loadHandLooks(*profile::load(".", "paris-centre"));
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  if (index["origin"].type == Json::Obj) setHandOrigin({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const AtlasManifest atlas = AtlasManifest::fromJson(Json::parse(readFile("public/facades/atlas.json")));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double T = index["tile"].n;

  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/signs-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::vector<const Json*> lines;   // the first: which tiles; the last: walls of some houses
  for (std::string l; gf.next(l);) lines.push_back(&gf.rec(l));
  const Json& head = (*lines.front())["head"];
  const Json& gwalls = (*lines.back())["walls"];

  TileMap tiles;
  for (const Json& k : head["tiles"].a) {
    const auto [tx, tz] = keyTile(k.s);
    tiles[k.s] = adaptTile(Json::parse(readFile(dir + jsNumberToString(tx) + "_" + jsNumberToString(tz) + ".json")), idx);
  }
  long checks = 0, bad = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };

  // ---- the junctions (game.ts:1250)
  tune::apply({{"graph.NO_MOTORWAY", 0}});   // (as the old game counts exits; the port's own keep off motorways)
  const ride::RideGraph rides = ride::loadRide(dir.substr(0, dir.size() - 1));
  std::vector<sg::SignedJunction> junctions;
  for (const ride::Node& now : rides.nodeList) {
    if (!rides.findNode(now.id)) continue;
    const ride::RideGraph& map = ride::asMapped(rides, now.id); const ride::Node& node = *map.findNode(now.id);   // (as signs_port.cpp: stairs closed to bikes keep their corner's signs)
    bool two = false;
    for (ride::Id arr : node.edges) if (ride::rideExits(map, node.id, arr).size() >= 2) { two = true; break; }
    if (!two) continue;
    sg::SignedJunction j; j.at = {node.at.x, node.at.z};
    for (ride::Id eid : node.edges) {
      const ride::RideEdge& e = map.edge(eid);
      if (e.name.empty()) continue;
      j.arms.push_back({e.name, ride::departureBearing(map, e.id, node.id), e.width, e.walk});
    }
    if (!j.arms.empty()) junctions.push_back(std::move(j));
  }
  checks++;
  if ((double)junctions.size() != head["junctions"].n) fail("head", "junctions", "count " + std::to_string(junctions.size()) + " want " + jsNumberToString(head["junctions"].n));
  {
    Json js = Json::array();
    for (size_t i = 0; i < junctions.size() && i < head["junctionsSample"].a.size(); i++) {
      Json o = Json::object(); Json at = Json::object(); at.set("x", junctions[i].at.x); at.set("z", junctions[i].at.z); o.set("at", at);
      Json arms = Json::array();
      for (const sg::Arm& a : junctions[i].arms) { Json q = Json::object(); q.set("name", a.name); q.set("bearing", a.bearing); q.set("width", a.width); q.set("walk", a.walk); arms.push(q); }
      o.set("arms", arms); js.push(o);
    }
    checks++;
    for (size_t i = 0; i < head["junctionsSample"].a.size(); i++)   // one by one: the length of the sample is the golden's
      if (std::string d = jsonDiff(head["junctionsSample"].a[i], i < js.a.size() ? js.a[i] : Json()); !d.empty()) fail("head", "junctionsSample", d);
  }
  std::vector<std::vector<XZ>> districts;
  for (const Json& r : head["districts"].a) { std::vector<XZ> ring; for (const Json& p : r.a) ring.push_back({p["x"].n, p["z"].n}); districts.push_back(ring); }
  auto inRing = [](const std::vector<XZ>& r, double x, double z) {
    bool c = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c;
    return c;
  };
  sg::Signs signs(head["city"].s, profile, junctions, {}, [](double, double) { return false; },
                  [&](double x, double z) { for (const auto& r : districts) if (inRing(r, x, z)) return true; return false; }, T);
  for (const Json& d : head["destinations"].a) signs.destinations.push_back({d["name"].s, d["x"].n, d["z"].n});

  // ---- DRAWN_WALLS, built on first use the golden's way
  std::unordered_map<double, const PackedBuilding*> byId;
  for (const std::string& k : [&] { std::vector<std::string> v; for (auto& kv : tiles) v.push_back(kv.first); std::sort(v.begin(), v.end()); return v; }())
    for (const PackedBuilding& b : tiles[k].buildings) if (!byId.count(b.id)) byId[b.id] = &b;
  std::vector<std::optional<StreetFacing>> STREETS(5);
  { StreetFacing s; s.rate = 0.3; s.main = true; s.rise = 0.1; s.pavement = 4.5; STREETS[1] = s; }
  { StreetFacing s; s.rate = 0.6; s.main = false; s.rise = -0.2; STREETS[3] = s; }
  { StreetFacing s; s.rate = 0.3; s.main = false; s.rise = 0; s.pavement = 3; STREETS[4] = s; }
  std::map<double, std::optional<std::vector<DrawnWall>>> asked;
  const sg::WallsOf wallsOf = [&](double id) -> const std::vector<DrawnWall>* {
    auto it = asked.find(id);
    if (it != asked.end()) return it->second ? &*it->second : nullptr;
    auto bi = byId.find(id);
    if (bi == byId.end() || std::fmod(std::fabs(id), 13.0) == 5) { asked[id] = std::nullopt; return nullptr; }
    const PackedBuilding& b = *bi->second;
    Ring ring; for (const XZ& p : unpackPoints(b.ring)) ring.push_back({p.x, p.z});
    Osm osm; osm.levels = b.levels; osm.height = b.height; osm.minHeight = b.minHeight; osm.noShops = b.noShops;
    auto pal = profile->buildings.palettes.find(b.style);
    const FacadePlan plan = planFacade(b.style, b.id, osm, pal == profile->buildings.palettes.end() ? nullptr : &pal->second);
    const int k = (int)std::fmod(std::fabs(b.id), 35.0);
    RoofIn rs; if (!b.roof.empty()) rs.shape = b.roof; rs.height = b.roofHeight; rs.direction = b.roofDirection; rs.colour = V3{b.roofColour[0], b.roofColour[1], b.roofColour[2]};
    std::vector<Ring> holes; for (const auto& h : b.holes) { Ring r; for (const XZ& p : unpackPoints(h)) r.push_back({p.x, p.z}); holes.push_back(r); }
    std::vector<DrawnWall> drawn;
    recordWalls(&drawn);
    setWallGround(nullptr);
    MeshBuilder out;
    buildBuilding(out, ring, plan, atlas, b.id, HEIGHT(ring[0].x, ring[0].z) + 0.16, rs, &profile->buildings.roofscape,
                  [&](int i) { return STREETS[(size_t)((k + i) % 5)]; }, holes,
                  [&](int i) -> std::vector<Arch> {
                    if ((k + i) % 7 != 3) return {};
                    const P2 p = ring[(size_t)i], q = ring[(size_t)(i + 1) % ring.size()];
                    const double len = std::hypot(q.x - p.x, q.z - p.z);
                    if (len > 8) return {Arch{len / 2, 1.8, 4.2}};
                    return {};
                  });
    recordWalls(nullptr);
    return &*(asked[id] = std::move(drawn));
  };

  sg::Atlases A(*profile);
  long tilesN = 0, tris = 0, nSigns = 0, nProj = 0, nPlaques = 0, nNamed = 0;
  std::vector<std::string> built;
  for (size_t li = 1; li + 1 < lines.size(); li++) {
    const Json& g = *lines[li];
    const std::string k = g["tile"].s;
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) { fail(k, "near", "nearOf failed"); continue; }
    tilesN++;
    sg::TileIn tin; tin.key = k; tin.buildings = near.buildings; tin.edges = near.edges; tin.pois = &near.tile->pois; tin.landmarks = &near.tile->landmarks;
    const auto [tx, tz] = keyTile(k);
    const sg::Result r = signs.build(A, tin, tx * T, tz * T, (tx + 1) * T, (tz + 1) * T, HEIGHT, wallsOf);
    Json c = Json::object();
    c.set("count", r.c.count); c.set("plaques", r.c.plaques); c.set("named", r.c.named); c.set("blank", r.c.blank); c.set("projecting", r.c.projecting);
    c.set("noRoom", r.c.noRoom); c.set("unrecorded", r.c.unrecorded);
    checks++;
    if (std::string d = jsonDiff(g["counts"], c); !d.empty()) fail(k, "counts", d);
    nSigns += r.c.count; nProj += r.c.projecting; nPlaques += r.c.plaques; nNamed += r.c.named;
    Json hj = Json::array();
    for (const sg::Hung& h : r.hung) {
      Json o = Json::object();
      o.set("x", h.spot.x); o.set("z", h.spot.z); o.set("nx", h.spot.nx); o.set("nz", h.spot.nz); o.set("w", h.spot.width); o.set("b", h.spot.building);
      o.set("t", h.slot.t); o.set("y", h.slot.y); o.set("sw", h.slot.width); o.set("name", h.name); o.set("ink", h.ink); o.set("real", Json(h.real));
      hj.push(o);
    }
    if (const char* dt = std::getenv("DUMP"); dt && k == dt) { std::printf("GOT %s\nWANT %s\n", hj.dump().c_str(), g["hung"].dump().c_str()); }
    checks++;
    if (std::string d = jsonDiff(g["hung"], hj); !d.empty()) fail(k, "hung", d);
    checks++;
    if (g["meshes"].a.size() != r.meshes.size()) { fail(k, "meshes", "count " + std::to_string(r.meshes.size()) + " want " + std::to_string(g["meshes"].a.size())); }
    else for (size_t i = 0; i < r.meshes.size(); i++) {
      const Json& gm = g["meshes"].a[i];
      const MeshBuilder& m = r.meshes[i].mesh;
      tris += (long)m.indices.size() / 3;
      checks++;
      if (gm["name"].s != r.meshes[i].name) { fail(k, "mesh name", r.meshes[i].name + " want " + gm["name"].s); continue; }
      if (gm["nv"].n != (double)m.vertexCount() || gm["ni"].n != (double)m.indices.size()) { fail(k, "mesh counts", gm["name"].s); continue; }
      Json sm = Json::object();
      sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
      checks++;
      if (std::string d = jsonDiff(gm["sums"], sm, 1e-9); !d.empty()) fail(k, ("sums " + gm["name"].s).c_str(), d);
      if (gm.has("mesh")) {
        Json mj = Json::object();
        mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
        checks++;
        if (std::string d = jsonDiff(gm["mesh"], mj); !d.empty()) fail(k, ("mesh " + gm["name"].s).c_str(), d);
      }
    }
    built.push_back(k);
    if (built.size() > 3) A.release(built[built.size() - 4]);
  }
  // ---- the walls every asked building was given (recordWall against the TS)
  long nWalls = 0;
  for (const auto& kv : gwalls.o) {
    const double id = std::stod(kv.first);
    const std::vector<DrawnWall>* w = wallsOf(id);
    Json got;
    if (w) { got = Json::array(); for (const DrawnWall& x : *w) got.push(wallJson(x)); nWalls += (long)w->size(); }
    checks++;
    if (std::string d = jsonDiff(kv.second, got); !d.empty()) fail("walls " + kv.first, "walls", d);
  }
  std::printf("signs %s: %ld tiles, %ld checks, %ld failed (%zu junctions, %ld walls, %ld boards, %ld blades, %ld corner signs, %ld plates, %ld triangles)\n", city.c_str(), tilesN, checks, bad,
              junctions.size(), nWalls, nSigns, nProj, nPlaques, nNamed, tris);
  return bad || checks == 0 ? 1 : 0;
}
