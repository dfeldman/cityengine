// rec_callsite_test: replays the recorder log's calls of the helpers render/city.ts uses around buildBuilding — city/frontage.ts,
// map/footing.ts (simplifyRing), render/sliver.ts, render/deck-cap.ts, render/passages.ts (archSize, passageArches), city/hand-looks.ts,
// render/paris-grade.ts — through their geo:: ports and compares each return value (jsonDiff, eps 0: bit-exact numbers) against the
// recorded `ret`. One pass over the log; prints `fn: N records, F failed` per function.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/rec_callsite_test.cpp -o runtime/build/rec_callsite_test
//   runtime/build/rec_callsite_test [runtime/golden/out/rec-cite-mini.jsonl]
#include <cstdio>
#include <map>
#include "callsite_conv.hpp"

using namespace geo;

static const double EPS = 0;  // bit-exact
struct Tally { int n = 0, f = 0; };
static std::map<std::string, Tally> tally;
static std::vector<std::string> order;

static void note(const std::string& fn, const Json& rec, const std::string& d) {
  if (!tally.count(fn)) order.push_back(fn);
  Tally& t = tally[fn];
  t.n++;
  if (!d.empty()) { t.f++; if (t.f <= 4) std::printf("%s n=%d: %s\n", fn.c_str(), (int)rec["n"].num(), d.c_str()); }
}
static std::string diffRet(const Json& rec, const Json& got) { return jsonDiff(rec["ret"], got, EPS); }

int main(int argc, char** argv) {
  const std::string file = argc > 1 ? argv[1] : "runtime/golden/out/rec-cite-mini.jsonl";
  loadStyles("runtime/data/buildings/styles.json");
  loadHandLooks(*profile::load(".", "paris-centre"));
  for (const Json& r : recLoad(file, "city/hand-looks.ts:setHandOrigin")) setHandOrigin({recNum(r["args"][(size_t)0]["lat"]), recNum(r["args"][(size_t)0]["lon"])});
  recEach(file, {"city/frontage.ts:streetIndex", "city/frontage.ts:facesStreet", "city/frontage.ts:centreDistance", "city/frontage.ts:pavementDepth",
                 "map/footing.ts:simplifyRing", "render/sliver.ts:sliverTamed", "render/sliver.ts:snappedMinHeight", "render/deck-cap.ts:capUnderDecks",
                 "render/passages.ts:archSize", "render/passages.ts:passageArches", "city/hand-looks.ts:handLook", "city/hand-looks.ts:areaPalettes",
                 "render/paris-grade.ts:gradeRoof", "render/paris-grade.ts:gradePalette"},
    [&](const std::string& k, const Json& rec) {
    const Json& a = rec["args"];
    std::string d;
    try {
      if (k == "city/frontage.ts:streetIndex") {
        std::vector<PackedEdge> es; for (const Json& e : a[(size_t)0].a) es.push_back(edgeOf(e));
        const double slack = a.size() > 1 && a[(size_t)1].type == Json::Num ? a[(size_t)1].n : 3;
        d = diffRet(rec, indexJson(streetIndex(es, slack)));
      } else if (k == "city/frontage.ts:facesStreet") {
        const bool r = facesStreet(indexOf(a[(size_t)0]), recNum(a[(size_t)1]), recNum(a[(size_t)2]), recNum(a[(size_t)3]), recNum(a[(size_t)4]));
        d = diffRet(rec, Json(r));
      } else if (k == "city/frontage.ts:centreDistance") {
        d = diffRet(rec, optJ(centreDistance(indexOf(a[(size_t)0]), recNum(a[(size_t)1]), recNum(a[(size_t)2]), recNum(a[(size_t)3]), recNum(a[(size_t)4]))));
      } else if (k == "city/frontage.ts:pavementDepth") {
        d = diffRet(rec, optJ(pavementDepth(indexOf(a[(size_t)0]), recNum(a[(size_t)1]), recNum(a[(size_t)2]), recNum(a[(size_t)3]), recNum(a[(size_t)4]))));
      } else if (k == "map/footing.ts:simplifyRing") {
        const double tol = a.size() > 1 && a[(size_t)1].type == Json::Num ? a[(size_t)1].n : 0.35;
        const Ring r = simplifyRing(ringOf(a[(size_t)0]), tol);
        Json out = Json::array();
        for (const P2& p : r) { Json o = Json::object(); o.set("x", recEnc(p.x)); o.set("z", recEnc(p.z)); out.push(o); }
        d = diffRet(rec, out);
      } else if (k == "render/sliver.ts:sliverTamed") {
        const PackedBuilding r = sliverTamed(buildingOf(a[(size_t)0]), ringOf(a[(size_t)1]));
        Json out = recStrip(a[(size_t)0]);  // (the TS spreads b: every field but these four is b's own)
        if (r.height) out.set("height", recEnc(*r.height));
        if (r.levels) out.set("levels", recEnc(*r.levels));
        out.set("roof", Json(r.roof)); out.set("roofHeight", recEnc(r.roofHeight));
        d = jsonDiff(recStrip(rec["ret"]), out, EPS);
      } else if (k == "render/sliver.ts:snappedMinHeight") {
        std::map<std::string, std::vector<PackedBuilding>> tiles;
        for (const Json& kv : mapEntries(a[(size_t)2])) { auto& v = tiles[kv[(size_t)0].s]; for (const Json& b : kv[(size_t)1].a) v.push_back(buildingOf(b)); }
        const PackedBuilding b0 = buildingOf(a[(size_t)0]);
        // `o === b`: b is an element of its tile's list; find it there (same id, ring, heights) so identity holds
        const PackedBuilding* self = &b0;
        auto it = tiles.find(a[(size_t)1].s);
        if (it != tiles.end()) for (const PackedBuilding& o : it->second) if (o.id == b0.id && o.ring == b0.ring && o.height == b0.height && o.minHeight == b0.minHeight) { self = &o; break; }
        d = diffRet(rec, optJ(snappedMinHeight(*self, a[(size_t)1].s, tiles)));
        if (d.empty() && rec["ret"].type != Json::Num && !recUndef(rec["ret"]) && !rec["ret"].isNull()) d = "unexpected ret type";
      } else if (k == "render/deck-cap.ts:capUnderDecks") {
        std::vector<PackedEdge> es; for (const Json& e : a[(size_t)4].a) es.push_back(edgeOf(e));
        d = diffRet(rec, recEnc(capUnderDecks(recNums(a[(size_t)0]), recNum(a[(size_t)1]), recNum(a[(size_t)2]), recNum(a[(size_t)3]), es)));
      } else if (k == "render/passages.ts:archSize") {
        PassageEdge e; const Json& je = a[(size_t)0];
        e.width = je["width"].num(); e.foot = optBool(je, "foot").value_or(false); e.name = optStr(je, "name");
        const ArchSize s = archSize(e, recNum(a[(size_t)1]));
        Json o = Json::object(); o.set("half", recEnc(s.half)); o.set("top", recEnc(s.top));
        d = diffRet(rec, o);
      } else if (k == "render/passages.ts:passageArches") {
        std::vector<PassageEdge> ps;
        for (const Json& je : a[(size_t)2].a) {
          PassageEdge e; e.points = recNums(je["points"]); e.width = je["width"].num(); e.foot = optBool(je, "foot").value_or(false); e.name = optStr(je, "name");
          ps.push_back(e);
        }
        const PassageArches r = passageArches(ringOf(a[(size_t)0]), recNum(a[(size_t)1]), ps);
        Json es = Json::array();
        for (auto& kv : r) {
          Json list = Json::array();
          for (const Arch& ar : kv.second) { Json o = Json::object(); o.set("t", recEnc(ar.t)); o.set("half", recEnc(ar.half)); o.set("top", recEnc(ar.top)); list.push(o); }
          Json pair = Json::array(); pair.push(Json(kv.first)); pair.push(list);
          es.push(pair);
        }
        Json m = Json::object(); m.set("__map", es);
        d = diffRet(rec, m);
      } else if (k == "city/hand-looks.ts:handLook") {
        d = jsonDiff(recStrip(rec["ret"]), lookJson(handLook(recNum(a[(size_t)0]), lookOf(a[(size_t)1]))), EPS);
        if (d.empty() && recUndef(rec["ret"])) d = "ret undefined";
      } else if (k == "city/hand-looks.ts:areaPalettes") {
        const std::vector<Palette>* p = areaPalettes(recNum(a[(size_t)0]), recNum(a[(size_t)1]), a[(size_t)2].s);
        d = diffRet(rec, p ? palettesJson(*p) : recUndefined());
      } else if (k == "render/paris-grade.ts:gradeRoof") {
        const GradeRgb r = gradeRoof({recNum(a[(size_t)0][(size_t)0]), recNum(a[(size_t)0][(size_t)1]), recNum(a[(size_t)0][(size_t)2])});
        Json o = Json::array(); for (double v : r) o.push(recEnc(v));
        d = diffRet(rec, o);
      } else if (k == "render/paris-grade.ts:gradePalette") {
        d = jsonDiff(recStrip(rec["ret"]), gradePalette(recStrip(a[(size_t)0])), EPS);
      }
    } catch (const std::exception& e) { d = std::string("exception ") + e.what(); }
    note(k, rec, d);
  });
  int F = 0;
  for (const std::string& k : order) { const Tally& t = tally[k]; std::printf("%s: %d records, %d failed\n", k.c_str(), t.n, t.f); F += t.f; }
  return F ? 1 : 0;
}
