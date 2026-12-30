// Compares the FLOWER_GARDENS wiring of GardenTiles::flatsIn (garden_tiles.hpp) and GardenPlant::plant (garden_plant.hpp) with the golden from
// runtime/golden/garden-roses.ts (garden.ts:445-515, 814-844): beds in a rosarium planted with their flower, lawns edged, extra lawns laid.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src runtime/tests/garden_roses_test.cpp -o runtime/build/garden_roses_test && runtime/build/garden_roses_test [golden.jsonl]
#include <cstdio>
#include <fstream>
#include <sstream>
#include "compare.hpp"
#include "golden.hpp"
#include "garden_tiles.hpp"
#include "garden_plant.hpp"
#include "profile/profile.hpp"

using namespace geo;
static constexpr double EPS = 1e-9;
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/garden-roses.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string text; f.next(text);
  const Json& j = f.rec(text);
  const Projection proj({j["origin"]["lat"].n, j["origin"]["lon"].n});
  const Json& g = j["garden"];
  const ProfilePtr paris = profile::load(".", "paris-centre"); const auto& flowers = paris->places<places::FlowerGardens>();
  GardenTiles gt(g, 200, &proj, &flowers);
  gd::GardenPlant gp(g, 200, &proj, &flowers);
  int cases = 0, failed = 0, roseTris = 0;
  for (const Json& t : j["tiles"].a) {
    const double tx = t["tx"].n, tz = t["tz"].n;
    std::string err;
    Json fl = Json::array();
    for (const GardenFlat& fr : gt.flatsIn(tx, tz)) {
      Json o = Json::object();
      Json r = Json::array(); for (const P2& p : fr.ring) { r.push(Json(p.x)); r.push(Json(p.z)); }
      o.set("ring", r); o.set("kind", Json(fr.kind)); fl.push(o);
    }
    // (the golden's flat ring is {x,z} objects: compare as flat numbers)
    Json want = Json::array();
    for (const Json& w : t["flats"].a) {
      Json o = Json::object(); Json r = Json::array();
      for (const Json& p : w["ring"].a) { r.push(Json(p["x"].n)); r.push(Json(p["z"].n)); }
      o.set("ring", r); o.set("kind", Json(w["kind"].s)); want.push(o);
    }
    err = jsonDiff(want, fl, EPS, "flats");
    MeshBuilder m;
    gp.plant(m, tx, tz);
    Json mesh = Json::object();
    mesh.set("P", numArr(m.positions)); mesh.set("N", numArr(m.normals)); mesh.set("U", numArr(m.uvs)); mesh.set("C", numArr(m.colors)); mesh.set("I", idxArr(m.indices));
    if (err.empty()) err = jsonDiff(t["mesh"], mesh, EPS, "mesh");
    roseTris += (int)m.indices.size() / 3;
    cases++;
    if (!err.empty()) { failed++; std::printf("FAIL tile %g,%g: %s\n", tx, tz, err.c_str()); }
  }
  std::printf("%d tiles, %d triangles\n%d cases, %d failed\n", cases, roseTris, cases, failed);
  return failed || roseTris == 0 ? 1 : 0;
}
