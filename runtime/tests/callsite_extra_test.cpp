// callsite_extra_test: the same helpers as rec_callsite_test, on the cases runtime/tests/callsite_extra.ts makes from the real TS (every
// hand-look id, a grid of area points, and synthetic decks, passages, slivers, footings, colours, streets) — for what the recorder log
// never calls. Compares each result bit-exactly. Prints `fn: N cases, F failed`.
//   npx vite-node runtime/tests/callsite_extra.ts
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/callsite_extra_test.cpp -o runtime/build/callsite_extra_test
//   runtime/build/callsite_extra_test [runtime/tests/golden/callsite-extra.jsonl]
#include <cstdio>
#include <map>
#include "callsite_conv.hpp"
#include "golden.hpp"

using namespace geo;

struct Tally { int n = 0, f = 0; };
static std::map<std::string, Tally> tally;
static std::vector<std::string> order;
static void note(const std::string& fn, const std::string& d) {
  if (!tally.count(fn)) order.push_back(fn);
  Tally& t = tally[fn];
  t.n++;
  if (!d.empty()) { t.f++; if (t.f <= 4) std::printf("%s case %d: %s\n", fn.c_str(), t.n, d.c_str()); }
}

int main(int argc, char** argv) {
  const std::string file = argc > 1 ? argv[1] : "runtime/tests/golden/callsite-extra.jsonl";
  loadStyles("runtime/data/buildings/styles.json");
  loadHandLooks(*profile::load(".", "paris-centre"));
  setHandOrigin({48.855, 2.3468});
  golden::Lines f(file);
  if (!f) { std::printf("cannot open %s\n", file.c_str()); return 2; }
  const std::function<double(double, double)> heightAt = [](double x, double z) { return 2 + 0.03 * x - 0.02 * z + 0.0004 * x * z; };
  std::string line;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const std::string& fn = j["fn"].s;
    const Json& a = j["args"];
    const Json& want = j["ret"];
    std::string d;
    try {
      if (fn == "handLook") {
        d = jsonDiff(want, lookJson(handLook(a[(size_t)0].num(), lookOf(a[(size_t)1]))), 0);
      } else if (fn == "areaPalettes") {
        const std::vector<Palette>* p = areaPalettes(a[(size_t)0].num(), a[(size_t)1].num(), a[(size_t)2].s);
        d = jsonDiff(want, p ? palettesJson(*p) : recUndefined(), 0);
      } else if (fn == "archSize") {
        PassageEdge e; e.width = a[(size_t)0]["width"].num(); e.foot = optBool(a[(size_t)0], "foot").value_or(false); e.name = optStr(a[(size_t)0], "name");
        const ArchSize s = archSize(e, a[(size_t)1].num());
        Json o = Json::object(); o.set("half", Json(s.half)); o.set("top", Json(s.top));
        d = jsonDiff(want, o, 0);
      } else if (fn == "passageArches") {
        std::vector<PassageEdge> ps;
        for (const Json& je : a[(size_t)2].a) { PassageEdge e; e.points = recNums(je["points"]); e.width = je["width"].num(); e.foot = optBool(je, "foot").value_or(false); e.name = optStr(je, "name"); ps.push_back(e); }
        const PassageArches r = passageArches(ringOf(a[(size_t)0]), a[(size_t)1].num(), ps);
        Json es = Json::array();
        for (auto& kv : r) {
          Json list = Json::array();
          for (const Arch& ar : kv.second) { Json o = Json::object(); o.set("t", Json(ar.t)); o.set("half", Json(ar.half)); o.set("top", Json(ar.top)); list.push(o); }
          Json pair = Json::array(); pair.push(Json(kv.first)); pair.push(list); es.push(pair);
        }
        Json m = Json::object(); m.set("__map", es);
        d = jsonDiff(want, m, 0);
      } else if (fn == "capUnderDecks") {
        std::vector<PackedEdge> es; for (const Json& e : a[(size_t)4].a) es.push_back(edgeOf(e));
        d = jsonDiff(want, Json(capUnderDecks(recNums(a[(size_t)0]), a[(size_t)1].num(), a[(size_t)2].num(), a[(size_t)3].num(), es)), 0);
      } else if (fn == "sliverTamed") {
        const PackedBuilding r = sliverTamed(buildingOf(a[(size_t)0]), ringOf(a[(size_t)1]));
        Json out = a[(size_t)0];
        if (r.height) out.set("height", Json(*r.height));
        if (r.levels) out.set("levels", Json(*r.levels));
        out.set("roof", Json(r.roof)); out.set("roofHeight", Json(r.roofHeight));
        d = jsonDiff(want, out, 0);
      } else if (fn == "minRect") {
        const MinRect r = minRect(ringOf(a[(size_t)0]));
        Json o = Json::object(); o.set("w", Json(r.w)); o.set("l", Json(r.l));
        d = jsonDiff(want, o, 0);
      } else if (fn == "buildingFooting") {
        const Footing r = buildingFooting(ringOf(a[(size_t)0]), heightAt);
        Json o = Json::object(); o.set("foot", Json(r.foot)); o.set("pad", Json(r.pad));
        d = jsonDiff(want, o, 0);
      } else if (fn == "buildingFoot") {
        d = jsonDiff(want, Json(buildingFoot(ringOf(a[(size_t)0]), heightAt)), 0);
      } else if (fn == "simplifyRing") {
        const Ring r = simplifyRing(ringOf(a[(size_t)0]), a[(size_t)1].num());
        Json out = Json::array();
        for (const P2& p : r) { Json o = Json::object(); o.set("x", Json(p.x)); o.set("z", Json(p.z)); out.push(o); }
        d = jsonDiff(want, out, 0);
      } else if (fn == "gradeRoof" || fn == "gradeWall") {
        const GradeRgb c{a[(size_t)0][(size_t)0].num(), a[(size_t)0][(size_t)1].num(), a[(size_t)0][(size_t)2].num()};
        const GradeRgb r = fn == "gradeRoof" ? gradeRoof(c) : gradeWall(c);
        Json o = Json::array(); for (double v : r) o.push(Json(v));
        d = jsonDiff(want, o, 0);
      } else if (fn == "gradePalette") {
        d = jsonDiff(want, gradePalette(a[(size_t)0]), 0);
        // …and the struct form agrees where the palette is a whole one
        if (d.empty() && a[(size_t)0].has("trim") && a[(size_t)0].has("accent") && a[(size_t)0]["wall"].s[0] == '#') d = jsonDiff(want, toJson(gradePalette(paletteFromJson(a[(size_t)0]))), 0);
      } else if (fn == "streetIndex") {
        std::vector<PackedEdge> es; for (const Json& e : a[(size_t)0].a) es.push_back(edgeOf(e));
        d = jsonDiff(want, indexJson(streetIndex(es, a[(size_t)1].num())), 0);
      } else if (fn == "facesStreet" || fn == "centreDistance" || fn == "pavementDepth") {
        std::vector<PackedEdge> es; for (const Json& e : a[(size_t)1].a) es.push_back(edgeOf(e));
        const StreetIndex idx = streetIndex(es, a[(size_t)0].num());
        const double mx = a[(size_t)2].num(), mz = a[(size_t)3].num(), nx = a[(size_t)4].num(), nz = a[(size_t)5].num();
        if (fn == "facesStreet") d = jsonDiff(want, Json(facesStreet(idx, mx, mz, nx, nz)), 0);
        else d = jsonDiff(want, optJ(fn == "centreDistance" ? centreDistance(idx, mx, mz, nx, nz) : pavementDepth(idx, mx, mz, nx, nz)), 0);
      } else d = "unknown fn";
    } catch (const std::exception& e) { d = std::string("exception ") + e.what(); }
    note(fn, d);
  }
  int F = 0;
  for (const std::string& k : order) { const Tally& t = tally[k]; std::printf("%s: %d cases, %d failed\n", k.c_str(), t.n, t.f); F += t.f; }
  return F ? 1 : 0;
}
