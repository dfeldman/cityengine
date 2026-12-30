// boats test: runtime/geo/moored.hpp + runtime/geo/boats.hpp (render/moored.ts, paris/moored.ts, paris/named-boats.ts, sf/moored.ts, boats.ts) against golden/out/boats-*.jsonl (golden/boats.ts):
//   boats-builders.jsonl   every builder over sizes and seeds (deck height, counts, weighted sums, the first mesh in full), the name -> named-boat table
//   boats-<city>.jsonl     the layer, per tile (counts, sums, the first two meshes in full) over the golden's analytic terrain (water level + 0.3..5.6 m), with Paris's hand boats
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/boats_test.cpp -o runtime/build/boats_test
//   runtime/build/boats_test seine-centre-mini        (from the repo root; also cite-mini, san-francisco)
#include <cstdio>
#include <fstream>
#include <set>
#include "compare.hpp"
#include "golden.hpp"
#include "boats.hpp"
#include "projection.hpp"
#include "tile.hpp"

using namespace geo;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json sumsOf(const MeshBuilder& m) {
  Json sm = Json::object();
  sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
  return sm;
}
static Json meshOf(const MeshBuilder& m) {
  Json mj = Json::object();
  mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
  return mj;
}

static std::string GDIR = "runtime/tests/golden/";
static long checks = 0, bad = 0;
static void fail(const std::string& what, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); }

static bool builders() {
  golden::Lines gf(GDIR + "boats-builders.jsonl");
  if (!gf) { std::printf("FAIL no golden %sboats-builders.jsonl\n", GDIR.c_str()); return false; }
  std::string line; long n = 0;
  const auto& paris = boatkit::MOORED();
  const auto& sf = sfmoored::BAY_MOORED();
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    if (g.has("names")) {
      for (const Json& p : g["names"].a) {
        const std::string name = p.a[0].s;
        checks++;
        const int idx = boatkit::namedBoatIndex(&name);
        if ((double)idx != p.a[1].n) fail("name " + name, "want " + std::to_string((int)p.a[1].n) + " got " + std::to_string(idx));
      }
      continue;
    }
    const std::string lib = g["lib"].s, kind = g["kind"].s;
    boatkit::Builder b;
    if (lib == "paris") b = paris.at(kind);
    else if (lib == "sf") b = sf.at(kind);
    else b = boatkit::NAMED_BOATS()[(size_t)std::stoi(kind)].build;
    MeshBuilder m;
    const double deck = b(m, g["L"].n, g["B"].n, g["seed"].n);
    n++;
    const std::string tag = lib + ":" + kind + " L=" + jsNumberToString(g["L"].n) + " B=" + jsNumberToString(g["B"].n) + " seed=" + jsNumberToString(g["seed"].n);
    checks += 3;
    if (!numEq(g["deck"].n, deck, 1e-9)) fail(tag, "deck");
    if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) { fail(tag, "counts want nv " + jsNumberToString(g["nv"].n) + " ni " + jsNumberToString(g["ni"].n) + " got " + std::to_string(m.vertexCount()) + " " + std::to_string(m.indices.size())); continue; }
    if (std::string d = jsonDiff(g["sums"], sumsOf(m), 1e-9); !d.empty()) fail(tag, "sums " + d);
    if (g.has("mesh")) { checks++; if (std::string d = jsonDiff(g["mesh"], meshOf(m)); !d.empty()) fail(tag, "mesh " + d); }
  }
  std::printf("boats builders: %ld builds\n", n);
  return true;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "seine-centre-mini";
  if (!builders()) return 1;
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double T = index["tile"].n;
  const bool paris = index["region"].s == "paris";
  const std::string gpath = GDIR + "boats-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::vector<Json> gold; std::string line;
  while (gf.next(line)) if (!line.empty()) gold.push_back(gf.rec(line));
  // the tiles the golden names, and their 3x3 (the others are loaded only to know whether they hold boats)
  std::map<std::string, TileData> tiles;
  auto load = [&](int tx, int tz) {
    const std::string k = jsNumberToString(tx) + "," + jsNumberToString(tz);
    if (tiles.count(k)) return;
    const std::string f = dir + jsNumberToString(tx) + "_" + jsNumberToString(tz) + ".json";
    if (!std::ifstream(f)) return;
    tiles[k] = adaptTile(Json::parse(readFile(f)), idx);
  };
  std::set<std::string> want;
  for (const Json& g : gold) { const std::string k = g["tile"].s; want.insert(k); const size_t c = k.find(','); const int tx = std::stoi(k.substr(0, c)), tz = std::stoi(k.substr(c + 1)); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) load(tx + dx, tz + dz); }
  // hand boats (game.ts:1085): each projected from the city origin
  std::vector<boats::LocalHandBoat> hand;
  if (paris) {
    const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n});
    const Json tilesJ = Json::parse(readFile("src/render/paris/hand-boats.json"));
    for (size_t i = 0; i < tilesJ.a.size(); i++) for (size_t j = 0; j < tilesJ.a[i]["boats"].a.size(); j++) {
      const Json& h = tilesJ.a[i]["boats"].a[j];
      const Point a = proj.toLocal({h["a"].a[0].n, h["a"].a[1].n}), b = proj.toLocal({h["b"].a[0].n, h["b"].a[1].n});
      hand.push_back({a.x, a.z, b.x, b.z, h["w"].n, h["kind"].s, 7001 + (double)i * 131 + (double)j * 17});
    }
  }
  const boats::BoatLibrary lib = paris ? boats::riverBoats() : boats::bayBoats();
  const double level0 = std::getenv("LEVEL0") ? std::atof(std::getenv("LEVEL0")) : (paris ? -6 : 0);
  auto HEIGHT = [level0](double x, double z) -> std::optional<double> { return level0 + 0.3 + 2.65 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1) * 2; };
  const auto tileAt = [&](const std::string& k) -> const TileData* { auto it = tiles.find(k); return it == tiles.end() ? nullptr : &it->second; };
  long tilesN = 0, osm = 0, handN = 0, gang = 0, huts = 0, tris = 0, emptyChecked = 0;
  double minHut = 1e9, maxGang = -1e9;
  std::set<std::string> got;
  for (const Json& g : gold) {
    const std::string k = g["tile"].s;
    const size_t c = k.find(',');
    const int tx = std::stoi(k.substr(0, c)), tz = std::stoi(k.substr(c + 1));
    boats::LayerIn in = boats::assemble(tileAt, tx, tz, T);
    in.ground = HEIGHT;
    const boats::Result res = boats::build(&lib, hand, in);
    tilesN++; checks += 2;
    if (g["nv"].n != (double)res.mesh.vertexCount() || g["ni"].n != (double)res.mesh.indices.size()) { fail(k, "counts want nv " + jsNumberToString(g["nv"].n) + " ni " + jsNumberToString(g["ni"].n) + " got " + std::to_string(res.mesh.vertexCount()) + " " + std::to_string(res.mesh.indices.size())); continue; }
    if (std::string d = jsonDiff(g["sums"], sumsOf(res.mesh), 1e-9); !d.empty()) fail(k, "sums " + d);
    if (g.has("mesh")) { checks++; if (std::string d = jsonDiff(g["mesh"], meshOf(res.mesh)); !d.empty()) fail(k, "mesh " + d); }
    osm += res.osm; handN += res.hand; gang += res.gangways; huts += res.huts; tris += (long)res.mesh.indices.size() / 3;
    minHut = std::min(minHut, res.minHutRise); maxGang = std::max(maxGang, res.maxGangRise);
  }
  // every loaded tile the golden has no line for must draw nothing
  for (auto& kv : tiles) {
    if (want.count(kv.first)) continue;
    const size_t c = kv.first.find(',');
    const int tx = std::stoi(kv.first.substr(0, c)), tz = std::stoi(kv.first.substr(c + 1));
    boats::LayerIn in = boats::assemble(tileAt, tx, tz, T); in.ground = HEIGHT;
    const boats::Result res = boats::build(&lib, hand, in);
    emptyChecked++; checks++;
    if (!res.mesh.indices.empty()) fail(kv.first, "drew where the golden has nothing");
  }
  std::printf("boats %s: %ld tiles, %ld checks, %ld failed (%ld osm boats, %ld hand boats, %ld gangways, %ld huts, %ld triangles; %ld empty tiles agree)\n", city.c_str(), tilesN, checks, bad, osm, handN, gang, huts, tris, emptyChecked);
  if (paris && (huts == 0 || gang == 0)) { std::printf("FAIL no gangways or huts exercised\n"); return 1; }
  return bad || checks == 0 ? 1 : 0;
}
