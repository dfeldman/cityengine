// Compares runtime/geo/cliffs.hpp (cliffs.ts), runtime/geo/fountain_pieces.hpp (fountains.ts buildPieces) and runtime/geo/water_features.hpp
// (water.ts Geo/addJet/addSheet/addPool/addSplash/landing/raise) with the golden from runtime/golden/extras.ts.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/extras_test.cpp -o runtime/build/extras_test && runtime/build/extras_test [golden.jsonl]
// Floats within EPS (1e-9), indices exact, nulls match non-finite numbers. Prints the first FAIL_SHOW mismatches, a per-kind
// tally and `N cases, F failed`; exit 1 on failure.
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "golden.hpp"
#include "cliffs.hpp"
#include "fountain_pieces.hpp"
#include "water_features.hpp"

using namespace geo;
static constexpr double EPS = 1e-9;
static constexpr int FAIL_SHOW = 10;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
// {P,N,U,C,I} for a MeshBuilder (the water meshes carry no normals: {P,U,C,I})
static Json meshJ(const MeshBuilder& m, bool normals = true) {
  Json o = Json::object();
  o.set("P", numArr(m.positions));
  if (normals) o.set("N", numArr(m.normals));
  o.set("U", numArr(m.uvs));
  o.set("C", numArr(m.colors));
  o.set("I", idxArr(m.indices));
  return o;
}
static Flat flatOf(const Json& a) { Flat f; f.reserve(a.a.size()); for (const Json& x : a.a) f.push_back(x.n); return f; }
static std::array<double, 3> v3(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }
static Json v3J(const std::array<double, 3>& v) { Json j = Json::array(); j.push(Json(v[0])); j.push(Json(v[1])); j.push(Json(v[2])); return j; }

// ---- data ----
static Json runData(const std::string& name, const Json& args) {
  if (name == "hash") return Json(cliffs::hash(args[0].n, args[1].n));
  if (name == "patch") return Json(cliffs::patch(args[0].n, args[1].n, args[2].n));
  if (name == "flight") return Json(water::flight(v3(args[0]), v3(args[1]), args[2].n));
  if (name == "along") return v3J(water::along(v3(args[0]), v3(args[1]), args[2].n));
  return Json();
}

// ---- cliffs ----
static Json runCliff(const Json& in, const Json& probes, Json& heightsOut) {
  std::vector<cliffs::Zone> zones;
  for (const Json& z : in["zones"].a) {
    cliffs::Zone zn; zn.ring = flatOf(z["ring"]);
    for (int k = 0; k < 4; k++) zn.bbox[k] = z["bbox"][(size_t)k].n;
    zones.push_back(std::move(zn));
  }
  PackedTerrain pt;
  const Json& t = in["terrain"];
  pt.x0 = t["x0"].n; pt.z0 = t["z0"].n; pt.step = t["step"].n; pt.cols = t["cols"].n; pt.rows = t["rows"].n;
  for (const Json& h : t["heights"].a) pt.heights.push_back((float)h.n);
  Terrain terrain(&pt, 200);
  std::optional<double> sea;
  if (in["sea"].type == Json::Num) sea = in["sea"].n;
  std::vector<cliffs::WaterPoly> water;
  for (const Json& w : in["water"].a) {
    cliffs::WaterPoly wp; wp.ring = flatOf(w["ring"]);
    for (const Json& h : w["holes"].a) wp.holes.push_back(flatOf(h));
    water.push_back(std::move(wp));
  }
  std::vector<cliffs::Way> ways;
  for (const Json& e : in["ways"].a) {
    cliffs::Way w; w.pts = flatOf(e["points"]); w.half = e["width"].n / 2 + e["walk"].n;
    ways.push_back(std::move(w));
  }
  const Json& r = in["rect"];
  Json hs = Json::array();
  for (const Json& p : probes.a) hs.push(Json(terrain.rawHeightAt(p["x"].n, p["z"].n)));
  heightsOut = hs;
  MeshBuilder m = cliffs::tile(zones, terrain, sea, r["x0"].n, r["z0"].n, r["x1"].n, r["z1"].n, water, ways, cliffs::BLOCK_SHARE, false);  // the old boxes: the TS they are checked against
  return meshJ(m);
}

// ---- fountains ----
static Json runFountain(const Json& manifest) {
  const std::vector<fountains::Spec> specs = fountains::parseManifest(manifest.dump());
  std::vector<fountains::Piece> pieces;
  for (const auto& s : specs) pieces.insert(pieces.end(), s.pieces.begin(), s.pieces.end());
  MeshBuilder out;
  const auto TO = [](const fountains::P3& p) -> fountains::P3 { return {p[0] * 0.9 + 3, p[1] + 2, p[2] * 1.1 - 1}; };
  fountains::buildPieces(out, pieces, TO);
  return meshJ(out);
}

// ---- water ----
static water::Feature feature(const Json& j) {
  water::Feature f;
  const std::string& k = j["kind"].s;
  f.kind = k == "jet" ? water::Feature::Jet : k == "sheet" ? water::Feature::Sheet : k == "pool" ? water::Feature::Pool : water::Feature::Splash;
  if (j.has("at")) f.at = v3(j["at"]);
  if (j.has("v")) f.v = v3(j["v"]);
  if (j.has("width")) f.width = j["width"].n;
  if (j.has("spread")) f.spread = j["spread"].n;
  if (j.has("land")) { f.hasLand = true; f.land = j["land"].n; }
  if (j.has("a")) f.a = v3(j["a"]);
  if (j.has("b")) f.b = v3(j["b"]);
  if (j.has("out")) f.out = j["out"].n;
  if (j.has("drop")) f.drop = j["drop"].n;
  if (j.has("ring")) for (const Json& p : j["ring"].a) f.ring.push_back({p["x"].n, p["z"].n});
  if (j.has("y")) f.y = j["y"].n;
  if (j.has("colour")) f.colour = v3(j["colour"]);
  if (j.has("r")) f.r = j["r"].n;
  return f;
}
static Json runWater(const Json& in, Json& flowJ, Json& poolJ, Json& splashJ) {
  std::vector<water::Feature> feats;
  for (const Json& j : in.a) feats.push_back(feature(j));
  water::Meshes ms = water::raise(feats);
  flowJ = ms.flow.indices.empty() ? Json() : meshJ(ms.flow, false);
  poolJ = ms.pool.indices.empty() ? Json() : meshJ(ms.pool, false);
  splashJ = ms.splash.indices.empty() ? Json() : meshJ(ms.splash, false);
  return Json();
}

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/extras.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line;
  std::map<std::string, std::pair<int, int>> tally;  // kind -> (cases, failed)
  int cases = 0, failed = 0, shown = 0;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const std::string k = j["k"].s;
    const std::string label = j["name"].s;
    std::string err;
    if (k == "data") err = jsonDiff(j["result"], runData(j["name"].s, j["args"]), EPS, "result");
    else if (k == "cliff") {
      Json hs;
      const Json mesh = runCliff(j["in"], j["probes"], hs);
      err = jsonDiff(j["probeH"], hs, EPS, "probes");
      if (err.empty()) err = jsonDiff(j["mesh"], mesh, EPS, "mesh");
    }
    else if (k == "fountain") err = jsonDiff(j["mesh"], runFountain(j["in"]), EPS, "mesh");
    else if (k == "water") {
      Json flowJ, poolJ, splashJ;
      runWater(j["in"], flowJ, poolJ, splashJ);
      err = jsonDiff(j["flow"], flowJ, EPS, "flow");
      if (err.empty()) err = jsonDiff(j["pool"], poolJ, EPS, "pool");
      if (err.empty()) err = jsonDiff(j["splash"], splashJ, EPS, "splash");
    }
    cases++; tally[k].first++;
    if (!err.empty()) { failed++; tally[k].second++; if (shown++ < FAIL_SHOW) std::printf("FAIL %s %s: %s\n", k.c_str(), label.c_str(), err.c_str()); }
  }
  for (auto& t : tally) std::printf("  %-9s %5d cases, %d failed\n", t.first.c_str(), t.second.first, t.second.second);
  std::printf("%d cases, %d failed\n", cases, failed);
  return failed ? 1 : 0;
}
