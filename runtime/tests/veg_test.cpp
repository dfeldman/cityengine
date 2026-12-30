// veg_test: the vegetation layers (veg/trees.hpp, veg/plants.hpp) against golden/veg.ts (runtime/golden/out/veg-<city>.jsonl). Inputs come from the RAW bake tiles
// through geo::adaptTile, so the chain tile json -> plantings -> thicken -> model pools -> seat -> LOD buckets / plantTile -> models -> buckets is tested end to end.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/veg_test.cpp -o runtime/build/veg_test
//   runtime/build/veg_test cite-mini [assetkit=/Users/dfeldman/assetkit/public]     (and sf-mini)
// STUB ground (the golden's): heightAt(x,z) = 3 sin(0.013 x) + 2 cos(0.017 z). The game's terrain (with its grade hooks) is tested by terrain_test.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include "profile/profile.hpp"
#include "veg/plants.hpp"
#include "compare.hpp"
using namespace geo;
using namespace geo::veg;

static long checks = 0, bad = 0; static int shown = 0;
static void fail(const std::string& what) { bad++; if (shown++ < 12) std::printf("MISMATCH %s\n", what.c_str()); }
static void eq(double want, double got, const std::string& what, double eps = 1e-9) { checks++; if (!numEq(want, got, eps)) { char b[160]; std::snprintf(b, sizeof b, " want %.17g got %.17g", want, got); fail(what + b); } }
static void eqs(const std::string& want, const std::string& got, const std::string& what) { checks++; if (want != got) fail(what + " want '" + want + "' got '" + got + "'"); }
static void f32(const Json& want, const std::vector<float>& got, const std::string& what) {  // golden values ARE float32 (Float32Array / getVerticesData)
  checks++;
  if (want.a.size() != got.size()) { fail(what + ": length want " + std::to_string(want.a.size()) + " got " + std::to_string(got.size())); return; }
  for (size_t i = 0; i < got.size(); i++) { checks++; if ((float)want.a[i].n != got[i]) { char b[120]; std::snprintf(b, sizeof b, "[%zu] want %.9g got %.9g", i, want.a[i].n, (double)got[i]); fail(what + b); return; } }
}
static std::vector<float> fl(const std::vector<double>& v) { return std::vector<float>(v.begin(), v.end()); }
static void mesh(const Json& j, const MeshBuilder& mb, const std::string& what) {
  f32(j["P"], fl(mb.positions), what + ".P"); f32(j["N"], fl(mb.normals), what + ".N"); f32(j["U"], fl(mb.uvs), what + ".U"); f32(j["C"], fl(mb.colors), what + ".C");
  checks++; if (j["I"].a.size() != mb.indices.size()) fail(what + ".I length"); else for (size_t i = 0; i < mb.indices.size(); i++) if ((uint32_t)j["I"].a[i].n != mb.indices[i]) { fail(what + ".I"); break; }
}
static std::vector<double> nums(const Json& a) { std::vector<double> v; for (const Json& x : a.a) v.push_back(x.isNull() ? NAN : x.n); return v; }
static void buckets(const Json& want, const std::map<std::string, std::vector<float>>& got, const std::string& what, long& n) {
  std::set<std::string> seen;
  // a palm's three meshes (trunk, collar, leaves) are one model group in C++: they share the trunk's matrix list
  auto alias = [](std::string k) { if (k.rfind("palm:", 0) == 0) for (const char* s : {":collar", ":leaves"}) { const size_t n = std::strlen(s); if (k.size() > n && k.compare(k.size() - n, n, s) == 0) return k.substr(0, k.size() - n) + ":trunk"; } return k; };
  for (auto& kv : want.o) { seen.insert(alias(kv.first)); auto it = got.find(alias(kv.first)); if (it == got.end()) { fail(what + ": missing bucket " + kv.first); continue; } f32(kv.second, it->second, what + " " + kv.first); n += (long)it->second.size() / 16; }
  for (auto& kv : got) if (!seen.count(kv.first) && !kv.second.empty()) fail(what + ": extra bucket " + kv.first);
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini", kit = argc > 2 ? argv[2] : "/Users/dfeldman/assetkit/public";
  const auto STUB_H = [](double x, double z) { return 3 * std::sin(x * 0.013) + 2 * std::cos(z * 0.017); };
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const std::string region = index["region"].type == Json::Str ? index["region"].s : "paris";
  Flora flora = region == "paris" ? boulevardFlora() : mildCoastFlora(Projection({index["origin"]["lat"].n, index["origin"]["lon"].n}), Json::parse(readFile("runtime/data/cities/san-francisco/districts.json")), profile::load(".", "san-francisco")->places<places::KnownTrees>());
  Vegetation veg; veg.flora = flora; veg.heightAt = STUB_H; veg.farCrowns = region == "paris"; veg.thickness = 3;
  Plants plants; plants.heightAt = STUB_H; plants.rawHeightAt = STUB_H; plants.woodWalls = region == "paris";
  PlantZones zones;
  std::vector<std::string> keys; std::map<std::string, TileData> tiles;
  long nTrees = 0, nLodInst = 0, nPlants = 0, nPInst = 0, nVerts = 0;
  std::ifstream f("runtime/golden/out/veg-" + city + ".jsonl");
  std::string line;
  while (std::getline(f, line)) {
    const Json j = Json::parse(line);
    const std::string sec = j["sec"].s;
    if (sec == "meta") {
      for (const Json& k : j["tiles"].a) { keys.push_back(k.s); tiles[k.s] = adaptTile(Json::parse(readFile(dir + k.s + ".json")), idx); }
      std::vector<LibEntry> lib = readLibrary(Json::parse(readFile(kit + "/trees/index.json")), 0, true);
      if (!flora.library.empty()) { auto l2 = readLibrary(Json::parse(readFile("public/" + flora.library + "/index.json")), 1, true); lib.insert(lib.end(), l2.begin(), l2.end()); }
      veg.load(lib);
    } else if (sec == "models") {
      eq(j["list"].a.size(), veg.models.size(), "model count");
      for (size_t i = 0; i < std::min(j["list"].a.size(), veg.models.size()); i++) {
        const Json& w = j["list"][i]; const Model& m = veg.models[i]; const std::string t = "model " + std::to_string(i);
        eq(w["park"].b, m.park, t + " park"); eq(w["palm"].b, m.palm, t + " palm"); eq(w["top"].n, m.top, t + " top");
        checks++; if (w["farTop"].isNull() != !m.farTop || (m.farTop && !numEq(w["farTop"].n, *m.farTop, 1e-9))) fail(t + " farTop");
        for (int p = 0; p < 3; p++) eqs(w["parts"][p].s, m.part[p], t + " part" + std::to_string(p));
      }
      eq(j["formPools"].a.size(), veg.formPools.size(), "formPools count");
      for (size_t i = 0; i < std::min(j["formPools"].a.size(), veg.formPools.size()); i++) {
        eq(j["formPools"][i][0].n, veg.formPools[i].first, "pool code");
        std::vector<double> w = nums(j["formPools"][i][1]); std::vector<double> g(veg.formPools[i].second.begin(), veg.formPools[i].second.end());
        checks++; if (w != g) fail("pool " + std::to_string(i) + " members");
      }
      { std::vector<double> w = nums(j["districtPalms"]); std::vector<double> g(veg.districtPalms.begin(), veg.districtPalms.end()); checks++; if (w != g) fail("districtPalms"); }
      for (const std::string& k : keys) veg.build(k, tiles[k]);
    } else if (sec == "tile") {
      const std::string key = j["key"].s; const std::vector<Planting>* ps = nullptr;
      for (auto& kv : veg.byTile) if (kv.first == key) ps = &kv.second;
      if (!ps) { fail("tile " + key + " missing"); continue; }
      eq(j["ps"].a.size(), ps->size(), "tile " + key + " planting count");
      for (size_t i = 0; i < std::min(j["ps"].a.size(), ps->size()); i++) {
        const Json& w = j["ps"][i]; const Planting& p = (*ps)[i]; const std::string t = "tile " + key + " tree " + std::to_string(i);
        eq(w[0].n, p.x, t + " x"); eq(w[1].n, p.z, t + " z"); eq(w[2].n, p.height, t + " h"); eq(w[3].n, p.spin, t + " spin"); eq(w[4].n, p.park, t + " park");
        eq(w[5].isNull() ? 0 : w[5].n, p.form, t + " form");
        checks++; if (w[6].isNull() == p.y.has_value()) fail(t + " y");
        checks++; if (w[7].isNull() == p.ground.has_value()) fail(t + " ground");
      }
      const Seated s = veg.seat(*ps); nTrees += (long)ps->size();
      { std::vector<double> w = nums(j["model"]); std::vector<double> g(s.model.begin(), s.model.end()); checks++; if (w != g) fail("tile " + key + " model picks"); }
      f32(j["mats"], s.mats, "tile " + key + " matrices");
    } else if (sec == "lod") {
      const LodOut o = veg.plant(P2{j["focus"]["x"].n, j["focus"]["z"].n});
      buckets(j["buckets"], o.buckets, "lod focus(" + std::to_string((int)j["focus"]["x"].n) + ")", nLodInst);
    } else if (sec == "crown") {
      mesh(j, makeCrownMesh(3, 6), "crown"); nVerts += 28;
    } else if (sec == "cleared") {
      std::vector<P2> ring; for (const Json& q : j["ring"].a) ring.push_back({q["x"].n, q["z"].n});
      veg.clear(ring, j["reach"].n);
      long gone = 0;
      for (const Json& t : j["tiles"].a) {
        const std::vector<Planting>* ps = nullptr; for (auto& kv : veg.byTile) if (kv.first == t[0].s) ps = &kv.second;
        if (!ps || ps->size() != t[1].a.size()) { fail("cleared " + t[0].s + " count"); continue; }
        for (size_t i = 0; i < ps->size(); i++) { eq(t[1][i][0].n, (*ps)[i].x, "cleared x"); eq(t[1][i][2].n, (*ps)[i].height, "cleared h"); }
      }
      (void)gone;
    } else if (sec == "pmodels") {
      zones = PlantZones::fromJson(j["zones"]); plants.zones = zones.zones.empty() ? nullptr : &zones;
      plants.load(Json::parse(readFile(kit + "/plants/index.json")));
      eq(j["models"].a.size(), plants.models.size(), "plant model count");
      for (size_t i = 0; i < std::min(j["models"].a.size(), plants.models.size()); i++) {
        const Json& w = j["models"][i]; const PlantModel& m = plants.models[i]; const std::string t = "pmodel " + std::to_string(i);
        eqs(w["species"].s, m.species, t + " species"); eqs(w["kind"].s, m.flower ? "flower" : "shrub", t + " kind"); eq(w["top"].n, m.top, t + " top");
        checks++; if (w["own"].isNull() != !m.own || (m.own && !numEq(w["own"].n, *m.own, 1e-9))) fail(t + " own");
        eqs(w["part"].s, m.part, t + " part");
      }
      for (const std::string& k : keys) plants.build(k, tiles[k], Rect{0, 0, 0, 0});  // placeholder, rebuilt per tile below
      plants.byTile.clear();
      for (const std::string& k : keys) {
        const Json raw = Json::parse(readFile(dir + k + ".json"));
        plants.build(k, tiles[k], Rect{raw["tx"].n * 200, raw["ty"].n * 200, (raw["tx"].n + 1) * 200, (raw["ty"].n + 1) * 200});
      }
    } else if (sec == "ptile") {
      const std::vector<Planted>* ps = nullptr; for (auto& kv : plants.byTile) if (kv.first == j["key"].s) ps = &kv.second;
      if (!ps) { fail("ptile " + j["key"].s + " missing"); continue; }
      eq(j["ps"].a.size(), ps->size(), "ptile " + j["key"].s + " count");
      for (size_t i = 0; i < std::min(j["ps"].a.size(), ps->size()); i++) {
        const Json& w = j["ps"][i]; const Planted& p = (*ps)[i]; const std::string t = "ptile " + j["key"].s + " #" + std::to_string(i);
        eq(w[0].n, p.x, t + " x"); eq(w[1].n, p.z, t + " z"); eq(w[2].n, p.s, t + " s"); eq(w[3].n, p.spin, t + " spin"); eq(w[4].n, p.flower, t + " kind");
      }
      nPlants += (long)ps->size();
    } else if (sec == "pbuckets") {
      const Plants::Out o = plants.update(j["eye"].isNull() ? std::nullopt : std::optional<P2>(P2{j["eye"]["x"].n, j["eye"]["z"].n}));
      buckets(j["buckets"], o.buckets, "plants update", nPInst);
    } else if (sec == "core") {
      mesh(j, makeCoreMesh(plants.woodWalls), "core"); nVerts += 135;
    }
  }
  std::printf("%s: %ld trees seated, %ld LOD instances, %ld plants, %ld plant instances, %ld checks, %ld mismatches\n", city.c_str(), nTrees, nLodInst, nPlants, nPInst, checks, bad);
  return bad ? 1 : 0;
}
