// building_test: replays runtime/golden/out/building.jsonl (or a path argument) through geo::planFacade + geo::buildBuilding and compares the
// mesh streams P, N, U, C, I, U2 in order (counts and indices exact, floats within 1e-9; JSON null matches a non-finite value).
// Mirrors runtime/golden/building.ts. Run from /Users/dfeldman/cityengine:
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/building_test.cpp -o runtime/build/building_test
//   runtime/build/building_test [runtime/golden/out/building-sf.jsonl]
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

#include "buildings.hpp"
#include "compare.hpp"

using namespace geo;

static const double EPS = 1e-9;
static const int FAIL_SHOW = 10;
static int shown = 0;
static bool bFailed = false;
static long curId = 0;
static std::vector<std::pair<size_t, std::string>> trace;

static std::string fmt(double v) { char b[64]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
static std::string fmtJ(const Json& j) { return j.isNull() ? "null" : j.type == Json::Bool ? (j.b ? "true" : "false") : fmt(j.n); }
static bool numEq2(const Json& e, double a) {
  if (e.isNull()) return !std::isfinite(a);
  return std::isfinite(a) && numEq(e.n, a, EPS);
}
// which wall/feature the vertex came from, by the trace marks (vertex index = flat index / stride)
static std::string whereIs(size_t vertex) {
  std::string w = "(before any wall)";
  for (auto& m : trace) { if (m.first <= vertex) w = m.second; else break; }
  return w;
}
static void mism(const std::string& stream, long idx, size_t stride, const std::string& e, const std::string& a, bool useWhere = true) {
  bFailed = true;
  if (shown++ < FAIL_SHOW)
    std::printf("building %ld: %s [%ld] expected %s got %s%s\n", curId, stream.c_str(), idx, e.c_str(), a.c_str(),
                useWhere && idx >= 0 ? (" in " + whereIs((size_t)idx / stride)).c_str() : "");
}
static void cmpStream(const std::string& what, const Json& e, const std::vector<double>& a, size_t stride) {
  if (e.size() != a.size()) { mism(what + " count", -1, stride, std::to_string(e.size()), std::to_string(a.size())); return; }
  for (size_t i = 0; i < a.size(); i++) if (!numEq2(e[i], a[i])) { mism(what, (long)i, stride, fmtJ(e[i]), fmt(a[i])); return; }
}
static void cmpIdx(const Json& e, const std::vector<uint32_t>& a) {
  if (e.size() != a.size()) { mism("I count", -1, 1, std::to_string(e.size()), std::to_string(a.size())); return; }
  for (size_t i = 0; i < a.size(); i++) if (e[i].num(-1) != (double)a[i]) { mism("I", (long)i, 1, fmtJ(e[i]), std::to_string(a[i]), false); return; }
}

static double nv(const Json& j) { return j.type == Json::Num ? j.n : std::numeric_limits<double>::quiet_NaN(); }  // null = NaN
static Ring toRing(const Json& j) {
  Ring r;
  for (size_t i = 0; i < j.size(); i++) r.push_back({nv(j[i]["x"]), nv(j[i]["z"])});
  return r;
}
static V3 toV3(const Json& j) { return {nv(j[(size_t)0]), nv(j[(size_t)1]), nv(j[(size_t)2])}; }
static std::optional<StreetFacing> toStreet(const Json& j) {
  if (j.isNull()) return std::nullopt;
  StreetFacing s;
  s.rate = j["rate"].num();
  s.main = j["main"].b;
  s.rise = optNum(j, "rise");
  s.pavement = optNum(j, "pavement");
  s.alley = j["alley"].type == Json::Bool && j["alley"].b;
  return s;
}

int main(int argc, char** argv) {
  const char* file = argc > 1 ? argv[1] : "runtime/golden/out/building.jsonl";
  loadStyles("runtime/data/buildings/styles.json");
  const AtlasManifest atlas = AtlasManifest::fromJson(Json::parse(readFile("public/facades/atlas.json")));
  std::ifstream f(file);
  if (!f) { std::printf("cannot open %s\n", file); return 2; }
  std::string line;
  int N = 0, F = 0;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json j = Json::parse(line);
    N++;
    bFailed = false;
    curId = (long)j["id"].num();
    // planFacade with the recorded osm / palettes; first the plan must deep-equal the recorded one
    Osm osm;
    const Json& jo = j["osm"];
    osm.levels = optNum(jo, "levels");
    if (jo.has("height") && !jo["height"].isNull()) osm.height = jo["height"].num(); else if (jo.has("height")) osm.height = 0.0;
    osm.minHeight = optNum(jo, "minHeight");
    osm.stretch = optBool(jo, "stretch").value_or(false);
    osm.noShops = optBool(jo, "noShops").value_or(false);
    osm.attic = optBool(jo, "attic").value_or(false);
    std::vector<Palette> pals; const std::vector<Palette>* palp = nullptr;
    if (!j["palettes"].isNull()) { pals = palettesFromJson(j["palettes"]); palp = &pals; }
    const double id = j["id"].num();
    FacadePlan plan = planFacade(j["style"].s, id, osm, palp);
    const std::string pd = jsonDiff(j["plan"], toJson(plan));
    if (!pd.empty()) {
      bFailed = true;
      if (shown++ < FAIL_SHOW) std::printf("building %ld: plan differs %s\n", curId, pd.c_str());
      F++;
      continue;
    }

    const Ring ring = toRing(j["ring"]);
    std::vector<Ring> holes;
    for (size_t i = 0; i < j["holes"].size(); i++) holes.push_back(toRing(j["holes"][i]));
    const double baseY = j["baseY"].num();
    RoofIn rs;
    const Json& js = j["roofSpec"];
    if (js["shape"].type == Json::Str) rs.shape = js["shape"].s;
    if (js["height"].type == Json::Num) rs.height = js["height"].n;
    if (js["direction"].type == Json::Num) rs.direction = js["direction"].n;
    if (js["colour"].type == Json::Arr) rs.colour = toV3(js["colour"]);
    if (js["walled"].type == Json::Bool) rs.walled = js["walled"].b;
    Roofscape roofscape;
    const Roofscape* rsp = nullptr;
    if (!j["roofscape"].isNull()) {
      const Json& jr = j["roofscape"];
      roofscape.chimneys = jr["chimneys"].type == Json::Bool && jr["chimneys"].b;
      roofscape.dormers = jr["dormers"].type == Json::Bool && jr["dormers"].b;
      roofscape.waterTanks = jr["waterTanks"].type == Json::Bool && jr["waterTanks"].b;
      if (jr.has("pots") && !jr["pots"].isNull()) roofscape.pots = jr["pots"].str();
      rsp = &roofscape;
    }
    std::vector<std::optional<StreetFacing>> streets;
    for (size_t i = 0; i < j["streets"].size(); i++) streets.push_back(toStreet(j["streets"][i]));
    std::vector<std::vector<Arch>> arches;
    for (size_t i = 0; i < j["arches"].size(); i++) {
      std::vector<Arch> as;
      for (size_t q = 0; q < j["arches"][i].size(); q++) { const Json& a = j["arches"][i][q]; as.push_back({a["t"].num(), a["half"].num(), a["top"].num()}); }
      arches.push_back(as);
    }

    trace.clear();
    traceSink = &trace;
    MeshBuilder out;
    buildBuilding(out, ring, plan, atlas, id, baseY, rs, rsp, [&](int i) { return streets[(size_t)i]; }, holes, [&](int i) { return arches[(size_t)i]; });
    traceSink = nullptr;

    const Json& m = j["mesh"];
    cmpStream("P", m["P"], out.positions, 3);
    cmpStream("N", m["N"], out.normals, 3);
    cmpStream("U", m["U"], out.uvs, 2);
    cmpStream("C", m["C"], out.colors, 4);
    cmpIdx(m["I"], out.indices);
    for (size_t k = 1; k < out.uvs2.size(); k += 2) { out.uvs2[k] = std::fmod(out.uvs2[k], 256); if (out.uvs2[k] >= 100) out.uvs2[k] -= 100; }   // (port) CORNER_CODE: the TS has no closed corner panes
    cmpStream("U2", m["U2"], out.uvs2, 2);
    if (bFailed) F++;
  }
  std::printf("%d buildings, %d failed\n", N, F);
  return F ? 1 : 0;
}
