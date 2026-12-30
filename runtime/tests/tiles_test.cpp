// Compares geo::adaptTile with map/adapt.ts on every tile of a bake (golden: runtime/golden/tiles.ts).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/tiles_test.cpp -o runtime/build/tiles_test
//   runtime/build/tiles_test cite-mini
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "tile.hpp"

using namespace geo;

static Json arr(const std::vector<double>& v) { Json j = Json::array(); for (double x : v) j.push(x); return j; }
static Json arr3(const std::array<double, 3>& v) { Json j = Json::array(); for (double x : v) j.push(x); return j; }
static void optNum(Json& j, const char* k, const std::optional<double>& v) { if (v) j.set(k, *v); }
static void flag(Json& j, const char* k, bool v) { if (v) j.set(k, true); }

// the TileData as JSON.stringify(adaptTile(…)) writes it: keys the TS leaves undefined are absent
static Json toJson(const TileData& t) {
  Json o = Json::object();
  o.set("key", t.key);
  Json edges = Json::array();
  for (auto& e : t.edges) {
    Json j = Json::object();
    j.set("id", e.id); j.set("a", e.a); j.set("b", e.b); j.set("points", arr(e.points)); j.set("surface", e.surface);
    j.set("width", e.width); j.set("walk", e.walk); j.set("foot", e.foot); j.set("kind", e.kind);
    if (e.name) j.set("name", *e.name);
    if (e.heights) j.set("heights", arr(*e.heights));
    if (e.service) j.set("service", *e.service); optNum(j, "stepPitch", e.stepPitch);
    flag(j, "sideRamp", e.sideRamp); flag(j, "stoneSteps", e.stoneSteps); flag(j, "oneway", e.oneway); optNum(j, "layer", e.layer);
    flag(j, "bridge", e.bridge); flag(j, "tunnel", e.tunnel); flag(j, "passage", e.passage); flag(j, "ramp", e.ramp); flag(j, "bore", e.bore);
    flag(j, "cut", e.cut); flag(j, "trench", e.trench); optNum(j, "trenchTo", e.trenchTo); flag(j, "authored", e.authored);
    flag(j, "crossing", e.crossing); flag(j, "park", e.park);
    if (e.busSide) j.set("busSide", e.busSide);
    if (e.paint) j.set("paint", e.paint);
    edges.push(j);
  }
  o.set("edges", edges);
  Json bs = Json::array();
  for (auto& b : t.buildings) {
    Json j = Json::object();
    j.set("id", b.id); j.set("ring", arr(b.ring)); j.set("style", b.style); j.set("roof", b.roof); j.set("roofHeight", b.roofHeight);
    j.set("roofColour", arr3(b.roofColour)); optNum(j, "roofDirection", b.roofDirection); optNum(j, "levels", b.levels);
    optNum(j, "height", b.height); optNum(j, "minHeight", b.minHeight); optNum(j, "partOf", b.partOf);
    if (b.stretch) j.set("stretch", *b.stretch);
    flag(j, "noShops", b.noShops);
    if (!b.palette.isNull()) j.set("palette", b.palette);
    if (!b.holes.empty()) { Json h = Json::array(); for (auto& r : b.holes) h.push(arr(r)); j.set("holes", h); }
    flag(j, "levelsInferred", b.levelsInferred);
    if (b.archetype) j.set("archetype", *b.archetype);
    if (!b.form.isNull()) j.set("form", b.form);
    optNum(j, "baseY", b.baseY);
    bs.push(j);
  }
  o.set("buildings", bs);
  Json fr = Json::array();
  for (auto& f : t.fringe) {
    Json j = Json::object();
    j.set("ring", arr(f.ring)); j.set("height", f.height); j.set("style", f.style); j.set("id", f.id); j.set("roof", f.roof);
    j.set("roofHeight", f.roofHeight); j.set("roofColour", arr3(f.roofColour));
    if (!f.palette.isNull()) j.set("palette", f.palette);
    optNum(j, "baseY", f.baseY);
    fr.push(j);
  }
  o.set("fringe", fr);
  Json as = Json::array();
  for (auto& a : t.areas) {
    Json j = Json::object();
    j.set("kind", a.kind); j.set("ring", arr(a.ring)); j.set("of", a.of);
    if (a.hasHoles) { Json h = Json::array(); for (auto& r : a.holes) h.push(arr(r)); j.set("holes", h); }
    flag(j, "top", a.top); flag(j, "sea", a.sea); flag(j, "brick", a.brick);
    if (a.surface) j.set("surface", *a.surface);
    flag(j, "beds", a.beds); flag(j, "moss", a.moss); flag(j, "parking", a.parking); optNum(j, "level", a.level);
    as.push(j);
  }
  o.set("areas", as);
  o.set("trees", arr(t.trees));
  Json pois = Json::array();
  for (auto& p : t.pois) { Json j = Json::object(); j.set("x", p.x); j.set("z", p.z); j.set("name", p.name); j.set("kind", p.kind); pois.push(j); }
  o.set("pois", pois);
  Json fu = Json::array();
  for (auto& f : t.furniture) {
    Json j = Json::object();
    j.set("x", f.x); j.set("z", f.z); j.set("kind", f.kind); flag(j, "wallace", f.wallace); flag(j, "shelter", f.shelter); optNum(j, "y", f.y);
    fu.push(j);
  }
  o.set("furniture", fu);
  Json ls = Json::array();
  for (auto& l : t.landmarks) {
    Json j = Json::object();
    j.set("id", l.id); j.set("name", l.name); j.set("kind", l.kind); j.set("tier", l.tier); j.set("x", l.x); j.set("z", l.z);
    Json f = Json::object(); f.set("x", l.frontage.x); f.set("z", l.frontage.z); f.set("nx", l.frontage.nx); f.set("nz", l.frontage.nz); f.set("len", l.frontage.len);
    j.set("frontage", f);
    if (l.totem) { Json tt = Json::object(); tt.set("x", (*l.totem)[0]); tt.set("z", (*l.totem)[1]); j.set("totem", tt); }
    ls.push(j);
  }
  o.set("landmarks", ls);
  Json rs = Json::array();
  for (auto& r : t.rails) {
    Json j = Json::object();
    j.set("id", r.id); j.set("points", arr(r.points)); j.set("kind", r.kind); flag(j, "bridge", r.bridge); optNum(j, "layer", r.layer);
    if (r.heights) j.set("heights", arr(*r.heights));
    flag(j, "cable", r.cable); flag(j, "light", r.light); flag(j, "funicular", r.funicular); flag(j, "disused", r.disused);
    rs.push(j);
  }
  o.set("rails", rs);
  o.set("plantings", arr(t.plantings));
  if (t.plantingY) o.set("plantingY", arr(*t.plantingY));
  Json bo = Json::array();
  for (auto& b : t.boats) { Json j = Json::object(); j.set("id", b.id); j.set("ring", arr(b.ring)); if (!b.name.isNull()) j.set("name", b.name); bo.push(j); }
  o.set("boats", bo);
  Json br = Json::array();
  for (auto& b : t.bridges) {
    Json j = Json::object();
    j.set("id", b.id); j.set("ring", arr(b.ring));
    if (b.name) j.set("name", *b.name);
    if (b.lid) { Json l = Json::object(); l.set("dx", (*b.lid)[0]); l.set("dz", (*b.lid)[1]); l.set("y", (*b.lid)[2]); j.set("lid", l); }
    br.push(j);
  }
  o.set("bridges", br);
  Json cs = Json::array();
  for (auto& c : t.courts) {
    Json j = Json::object();
    j.set("sport", c.sport); j.set("x", c.x); j.set("z", c.z); j.set("heading", c.heading); j.set("len", c.len); j.set("wid", c.wid);
    flag(j, "half", c.half); flag(j, "clay", c.clay);
    cs.push(j);
  }
  o.set("courts", cs);
  if (t.terrain) {
    Json j = Json::object();
    j.set("step", t.terrain->step); j.set("cols", t.terrain->cols); j.set("dm", arr(t.terrain->dm));
    if (!t.terrain->src.isNull()) j.set("src", t.terrain->src);
    optNum(j, "resM", t.terrain->resM);
    o.set("terrain", j);
  }
  return o;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  std::ifstream g("runtime/golden/out/tiles-" + city + ".jsonl");
  std::string line;
  int n = 0, fails = 0;
  while (std::getline(g, line)) {
    const Json row = Json::parse(line);
    const Json want = row["tile"];
    const Json got = toJson(adaptTile(Json::parse(readFile(dir + row["file"].s)), idx));
    n++;
    const std::string d = jsonDiff(want, got, 0);
    if (!d.empty() && fails++ < 10) std::printf("FAIL %s %s\n", row["file"].s.c_str(), d.c_str());
  }
  std::printf("%d tiles, %d failed\n", n, fails);
  return fails ? 1 : 0;
}
