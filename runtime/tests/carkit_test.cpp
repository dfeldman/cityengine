// carkit_test — geo/carkit vs assetkit/carkit (golden/carkit.ts -> golden/out/carkit.json). Bit exact (eps 0).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Ibase -Igeo -Itests tests/carkit_test.cpp -o build/carkit_test && build/carkit_test [mutate]
// Per case (1628: every archetype x 40 seeds, x every livery, trade texts, the game's call sites, hand-mutated specs): the spec randomSpec/applyLivery/painted
// produce, shapeKey, sanitize, the layout (wheels, track, extent, steer), and the body geometry (counts + FNV-1a of every buffer, labels, first/last vertices).
// Also the shared wheel, slopePose / steerForCurvature / groundPose / wheelDrops / toWorld, V8's acos/atan/atan2 and mulberry32 streams.
// mutate: runs the C++ with seed+1 to prove the comparison bites.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

#include "carkit.hpp"
#include "json.hpp"
#include "old_words.hpp"

using namespace geo;
using namespace geo::carkit;

static long checks = 0, bad = 0;
static double maxerr = 0;
static std::string CURRENT;

static std::string readFile(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  if (!f) { std::printf("cannot open %s (run: npx vite-node runtime/golden/carkit.ts)\n", p.c_str()); std::exit(2); }
  std::stringstream ss; ss << f.rdbuf();
  return ss.str();
}
static void fail(const std::string& what, const std::string& a, const std::string& b) {
  bad++;
  if (bad <= 15) std::printf("  MISMATCH %s %s: cpp %s golden %s\n", CURRENT.c_str(), what.c_str(), a.c_str(), b.c_str());
}
static std::string num(double v) { return jsNumberToString(v); }
static void cmp(const std::string& what, double a, double b) {  // eps 0 (-0 == 0; the JSON cannot carry the sign of zero)
  checks++;
  if (a == b || (std::isnan(a) && std::isnan(b))) return;
  maxerr = std::max(maxerr, std::fabs(a - b));
  fail(what, num(a), num(b));
}
static void cmpf(const std::string& what, float a, double b) {  // a float32 buffer value against its JSON double
  checks++;
  if ((double)a == b) return;
  maxerr = std::max(maxerr, std::fabs((double)a - b));
  fail(what, num((double)a), num(b));
}
static void cmps(const std::string& what, const std::string& a, const std::string& b) { checks++; if (a != b) fail(what, a, b); }

static Rgb rgbOf(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }
static CarSpec specOf(const Json& j) {
  CarSpec s;
  s.archetype = j["archetype"].str(); s.length = j["length"].n; s.width = j["width"].n; s.height = j["height"].n; s.wheelbase = j["wheelbase"].n;
  s.frontOverhang = j["frontOverhang"].n; s.wheelRadius = j["wheelRadius"].n; s.wheelWidth = j["wheelWidth"].n; s.clearance = j["clearance"].n;
  s.noseHeight = j["noseHeight"].n; s.beltHeight = j["beltHeight"].n; s.hoodLength = j["hoodLength"].n; s.windscreenRake = j["windscreenRake"].n;
  s.cabinLength = j["cabinLength"].n; s.rearRake = j["rearRake"].n; s.tail = j["tail"].str(); s.deckHeight = j["deckHeight"].n;
  s.tumblehome = j["tumblehome"].n; s.sideWindows = j["sideWindows"].n; s.sideGlass = j["sideGlass"].str(); s.paint = rgbOf(j["paint"]);
  s.paint2 = rgbOf(j["paint2"]); s.livery = j["livery"].str(); if (j.has("text")) s.text = j["text"].str(); s.seed = j["seed"].n;
  return s;
}
static void cmpSpec(const std::string& tag, const CarSpec& a, const Json& j) {
  cmps(tag + ".archetype", a.archetype, j["archetype"].str());
  struct F { const char* k; double CarSpec::*m; };
  static const F fs[] = {{"length", &CarSpec::length}, {"width", &CarSpec::width}, {"height", &CarSpec::height}, {"wheelbase", &CarSpec::wheelbase},
    {"frontOverhang", &CarSpec::frontOverhang}, {"wheelRadius", &CarSpec::wheelRadius}, {"wheelWidth", &CarSpec::wheelWidth}, {"clearance", &CarSpec::clearance},
    {"noseHeight", &CarSpec::noseHeight}, {"beltHeight", &CarSpec::beltHeight}, {"hoodLength", &CarSpec::hoodLength}, {"windscreenRake", &CarSpec::windscreenRake},
    {"cabinLength", &CarSpec::cabinLength}, {"rearRake", &CarSpec::rearRake}, {"deckHeight", &CarSpec::deckHeight}, {"tumblehome", &CarSpec::tumblehome},
    {"sideWindows", &CarSpec::sideWindows}, {"seed", &CarSpec::seed}};
  for (auto& f : fs) cmp(tag + "." + f.k, a.*f.m, j[f.k].n);
  cmps(tag + ".tail", a.tail, j["tail"].str());
  cmps(tag + ".sideGlass", a.sideGlass, j["sideGlass"].str());
  cmps(tag + ".livery", a.livery, j["livery"].str());
  for (int i = 0; i < 3; i++) { cmp(tag + ".paint", a.paint[i], j["paint"][i].n); cmp(tag + ".paint2", a.paint2[i], j["paint2"][i].n); }
  checks++;
  if (a.text.has_value() != j.has("text") || (a.text && *a.text != j["text"].str())) fail(tag + ".text", a.text ? *a.text : "<none>", j.has("text") ? j["text"].str() : "<none>");
}

static uint32_t fnv(const void* p, size_t n) {
  const unsigned char* b = (const unsigned char*)p;
  uint32_t h = 0x811c9dc5u;
  for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 0x01000193u; }
  return h;
}
template <class T> static void cmpBuf(const std::string& name, const std::vector<T>& v, const Json& j) {
  cmp(name + ".n", (double)v.size(), j["n"].n);
  checks++;
  uint32_t h = fnv(v.data(), v.size() * sizeof(T));
  if ((double)h != j["fnv"].n) fail(name + ".fnv", std::to_string(h), num(j["fnv"].n));
}
static void cmpVert(const std::string& tag, const GeometryData& g, size_t i, const Json& v) {
  for (int k = 0; k < 3; k++) { cmpf(tag + ".p", g.positions[i * 3 + k], v["p"][k].n); cmpf(tag + ".n", g.normals[i * 3 + k], v["n"][k].n); }
  for (int k = 0; k < 4; k++) cmpf(tag + ".c", g.colors[i * 4 + k], v["c"][k].n);
  cmpf(tag + ".r", g.roles[i], v["r"].n);
  cmpf(tag + ".uv", g.uvs[i * 2], v["uv"][0].n); cmpf(tag + ".uv", g.uvs[i * 2 + 1], v["uv"][1].n);
  cmpf(tag + ".l", g.labelIds[i], v["l"].n);
}
static void cmpGeo(const GeometryData& g, const Json& j) {
  cmpBuf("positions", g.positions, j["positions"]); cmpBuf("normals", g.normals, j["normals"]); cmpBuf("colors", g.colors, j["colors"]);
  cmpBuf("roles", g.roles, j["roles"]); cmpBuf("uvs", g.uvs, j["uvs"]); cmpBuf("labelIds", g.labelIds, j["labelIds"]); cmpBuf("indices", g.indices, j["indices"]);
  cmp("labels.n", (double)g.labels.size(), (double)j["labels"].size());
  for (size_t i = 0; i < g.labels.size() && i < j["labels"].size(); i++) cmps("label", g.labels[i], j["labels"][i].str());
  size_t nv = g.positions.size() / 3;
  for (size_t i = 0; i < j["head"].size() && i < nv; i++) cmpVert("head" + std::to_string(i), g, i, j["head"][i]);
  size_t tn = j["tail"].size();
  for (size_t i = 0; i < tn && i < nv; i++) cmpVert("tail" + std::to_string(i), g, nv - tn + i, j["tail"][i]);
}
static void cmpLayout(const CarLayout& L, const Json& j) {
  cmp("layout.wheelbase", L.wheelbase, j["wheelbase"].n); cmp("layout.track", L.track, j["track"].n);
  cmp("layout.frontAxleZ", L.frontAxleZ, j["frontAxleZ"].n); cmp("layout.rearAxleZ", L.rearAxleZ, j["rearAxleZ"].n);
  cmp("layout.maxSteer", L.maxSteer, j["maxSteer"].n);
  for (int k = 0; k < 3; k++) { cmp("layout.min", L.min[k], j["min"][k].n); cmp("layout.max", L.max[k], j["max"][k].n); }
  cmp("layout.wheels.n", (double)L.wheels.size(), (double)j["wheels"].size());
  for (size_t i = 0; i < L.wheels.size() && i < j["wheels"].size(); i++) {
    const WheelSlot& w = L.wheels[i]; const Json& q = j["wheels"][i];
    cmp("wheel.x", w.x, q["x"].n); cmp("wheel.y", w.y, q["y"].n); cmp("wheel.z", w.z, q["z"].n); cmp("wheel.radius", w.radius, q["radius"].n);
    cmp("wheel.width", w.width, q["width"].n); cmp("wheel.steers", w.steers, q["steers"].b); cmp("wheel.side", w.side, q["side"].n);
  }
  cmpSpec("layout.spec", L.spec, j["spec"]);
}

static bool mutateRun = false;

// the spec the C++ generators give for a case id (kinds plain/livery/text/game); false = hand-mutated, no generator
/** the TypeScript's own words for a livery, which it keeps in its code: ours come from the language (words/thing_words.hpp) */
static void speakAs(const std::string& livery) {
  geo::words::ThingWords t;
  t.of = {{"taxi.roof", {livery == "taxi-dark" ? "TAXI PARISIEN" : "TAXI"}}, {"van.police", {"POLICE"}}, {"van.ambulance", {"AMBULANCE"}},
          {"van.rescue", {"SAMU"}}, {"van.fire", {"FIRE DEPT"}}, {"van.mail", {livery == "mail-fr" ? "LA POSTE" : "US MAIL"}}};
  geo::words::speak(std::move(t));
}
static bool generate(const Json& c, CarSpec& out) {
  const std::string kind = c["kind"].str();
  speakAs(c["livery"].str());
  double sd = c["seed"].n + (mutateRun ? 1 : 0);
  if (kind == "plain" || kind == "livery") { out = randomSpec(c["a"].str(), sd, c["livery"].str()); return true; }
  if (kind == "text") { out = randomSpec(c["a"].str(), sd, c["livery"].str()); out.text = c["text"].str(); return true; }
  if (kind == "game") {
    std::string id = c["id"].str();
    int seed = (int)sd;
    if (id.rfind("paris-taxi/", 0) == 0) {
      CarSpec t = applyLivery(randomSpec("sedan", seed), "taxi-dark");
      Rgb col{0.2 + seed * 0.05, 0.3, 0.9 - seed * 0.04};
      t.paint = col; t.paint2 = col; out = t; return true;
    }
    if (id.rfind("ratp/", 0) == 0) { out = randomSpec("bus", seed, "ratp"); return true; }
    if (id.rfind("transit/", 0) == 0) { out = randomSpec("bus", seed, "transit"); return true; }
    if (id.rfind("painted/", 0) == 0) { out = painted(randomSpec("hatchback", seed), "yellow", std::string("black")); return true; }
  }
  return false;
}

static void cases(const Json& G) {
  size_t gen = 0, built = 0;
  for (const Json& c : G["cases"].a) {
    CURRENT = c["id"].str();
    CarSpec g;
    if (generate(c, g)) { cmpSpec("spec", g, c["spec"]); gen++; }
    CarSpec in = specOf(c["spec"]);
    speakAs(in.livery);
    cmps("shapeKey", shapeKey(in), c["shapeKey"].str());
    cmpSpec("sanitized", sanitize(in), c["sanitized"]);
    BuildResult r = buildBody(in);
    cmp("alpha", r.body.alpha, c["alpha"].n);
    cmpLayout(r.layout, c["layout"]);
    cmpGeo(r.body.build(), c["geo"]);
    built++;
  }
  std::printf("cases: %zu built, %zu with generated specs\n", built, gen);
}

static void wheel(const Json& G) {
  CURRENT = "wheel";
  Builder w = buildWheel();
  const Json& W = G["wheel"];
  cmp("alpha", w.alpha, W["alpha"].n);
  cmp("triangles", (double)w.triangles(), W["triangles"].n);
  cmpGeo(w.build(), W);
}

static double gh(double x, double z) { return 0.8 * jsSin(x * 0.11) + 0.5 * jsCos(z * 0.07 + x * 0.03) + 0.05 * x; }
static void poses(const Json& G) {
  CURRENT = "slopePose";
  for (const Json& s : G["pose"]["slope"].a) {
    const Json& i = s["in"];
    Pose p = slopePose(i[0].n, i[1].n, i[2].n, i[3].n, i[4].n, i[5].n);
    const Json& o = s["out"];
    cmp("x", p.x, o["x"].n); cmp("y", p.y, o["y"].n); cmp("z", p.z, o["z"].n); cmp("yaw", p.yaw, o["yaw"].n); cmp("pitch", p.pitch, o["pitch"].n); cmp("roll", p.roll, o["roll"].n);
  }
  std::map<std::string, CarLayout> layouts;
  for (const char* a : {"sedan", "bus", "boxtruck", "smart", "pickup", "firetruck"}) layouts[a] = buildBody(randomSpec(a, 3)).layout;
  CURRENT = "steerForCurvature";
  for (const Json& s : G["pose"]["steer"].a) cmp("steer", steerForCurvature(layouts[s["a"].str()], s["k"].n), s["out"].n);
  CURRENT = "groundPose";
  for (const Json& s : G["pose"]["ground"].a) {
    const CarLayout& L = layouts[s["a"].str()];
    const Json& i = s["in"];
    GroundPose gp = groundPose(L, i[0].n, i[1].n, i[2].n, gh);
    const Json& o = s["out"];
    cmp("x", gp.x, o["x"].n); cmp("y", gp.y, o["y"].n); cmp("z", gp.z, o["z"].n); cmp("yaw", gp.yaw, o["yaw"].n); cmp("pitch", gp.pitch, o["pitch"].n); cmp("roll", gp.roll, o["roll"].n);
    cmp("drops.n", (double)gp.drops.size(), (double)o["drops"].size());
    for (size_t k = 0; k < gp.drops.size() && k < o["drops"].size(); k++) cmp("drops", gp.drops[k], o["drops"][k].n);
    auto tw = toWorld(i[0].n, i[1].n, i[2].n, i[3].n, i[4].n);
    cmp("toWorld.x", tw.first, s["tw"][0].n); cmp("toWorld.z", tw.second, s["tw"][1].n);
    Pose q; q.x = i[0].n; q.y = gp.y + i[5].n; q.z = i[1].n; q.yaw = i[2].n; q.pitch = gp.pitch * 0.5; q.roll = gp.roll * 1.5;
    auto wd = wheelDrops(L, q, gh);
    for (size_t k = 0; k < wd.size() && k < s["wd"].size(); k++) cmp("wheelDrops", wd[k], s["wd"][k].n);
  }
}

static void atrig(const Json& G) {
  CURRENT = "acos";
  for (const Json& s : G["atrig"]["acos"].a) cmp("acos", jsAcos(s[0].n), s[1].n);
  CURRENT = "atan";
  for (const Json& s : G["atrig"]["atan"].a) cmp("atan", jsAtan(s[0].n), s[1].n);
  CURRENT = "atan2";
  for (const Json& s : G["atrig"]["atan2"].a) cmp("atan2", jsAtan2(s[0].n, s[1].n), s[2].n);
}

static void rngs(const Json& G) {
  CURRENT = "rng";
  for (const Json& s : G["rng"].a) {
    Rng r = rng(s["seed"].n);
    for (const Json& v : s["out"].a) cmp("mulberry32", r(), v.n);
  }
}

int main(int argc, char** argv) {
  mutateRun = argc > 1 && std::strcmp(argv[1], "mutate") == 0;
  std::string out = std::getenv("CARKIT_OUT") ? std::getenv("CARKIT_OUT") : "/Users/dfeldman/cityengine/runtime/golden/out/carkit.json";
  Json G = Json::parse(oldWords(readFile(out)));
  cases(G); wheel(G); poses(G); atrig(G); rngs(G);
  std::printf("carkit_test: %ld checks, %ld mismatches, max abs error %.17g%s\n", checks, bad, maxerr, mutateRun ? " (mutate)" : "");
  return bad == 0 ? 0 : 1;
}
