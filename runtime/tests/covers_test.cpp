// city.ts landmark covers (covers.hpp: coverRaised, takeEdge, coversOutline, coversBuilding, outsideCovers, inCover, coverEdges + decksNear's deckWalk) against
// golden/out/covers-<city>.jsonl (golden/covers.mjs): covers derived from the bake's own data, fed in order; stale tiles, counts, taken ways, order-free queries.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/covers_test.cpp -o runtime/build/covers_test && runtime/build/covers_test neuilly-mini
#include "covers.hpp"
#include "golden.hpp"
#include "city_bridges.hpp"
#include "compare.hpp"
#include "layers_test.hpp"
#include "ts_ground.hpp"

using namespace geo;

int main(int argc, char** argv) { tsGround();
  const std::string city = argc > 1 ? argv[1] : "neuilly-mini";
  lt::Bake B(city);
  golden::Lines f("runtime/tests/golden/covers-" + city + ".jsonl");
  if (!f) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  std::vector<Json> rows; std::string line;
  while (f.next(line)) if (!line.empty()) rows.push_back(f.rec(line));
  City& c = *B.c;
  covers::Covers C(&c);
  std::vector<std::string> stale;
  C.rebuild = [&](const std::string& k) { stale.push_back(k); return true; };
  long checks = 0; int bad = 0;
  auto fail = [&](const std::string& w) { bad++; if (bad < 15) std::printf("  MISMATCH %s\n", w.c_str()); };
  auto idsEq = [&](const std::vector<double>& got, const Json& want, const std::string& w) {
    checks++;
    bool ok = got.size() == want.a.size();
    for (size_t i = 0; ok && i < got.size(); i++) ok = got[i] == want[i].n;
    if (!ok) fail(w + " (" + std::to_string(got.size()) + " vs " + std::to_string(want.a.size()) + ")");
  };
  std::vector<double> pts;
  std::vector<double> box;
  size_t nCovers = 0;
  std::vector<const Json*> covList;
  for (const Json& r : rows) {
    const std::string& s = r["sec"].s;
    if (s == "box") for (const Json& v : r["box"].a) box.push_back(v.n);
    else if (s == "pts") for (const Json& v : r["pts"].a) pts.push_back(v.n);
  }
  for (const Json& r : rows) {
    const std::string& s = r["sec"].s;
    if (s == "cover") { covList.push_back(&r);
    } else if (s == "after") {
      { const Json& cv = *covList[(size_t)r["i"].n]; std::vector<XZ> ring; for (size_t i = 0; i + 1 < cv["ring"].a.size(); i += 2) ring.push_back({cv["ring"][i].n, cv["ring"][i + 1].n}); stale.clear(); C.coverRaised(ring, cv["y0"].n, cv["y1"].n); nCovers++; }
      checks++;
      bool ok = stale.size() == r["stale"].a.size();
      for (size_t i = 0; ok && i < stale.size(); i++) ok = stale[i] == r["stale"][i].s;
      if (!ok) fail("stale after cover " + std::to_string((int)r["i"].n));
      checks++;
      if (c.coveredDecks.size() != (size_t)r["decks"].n || C.coveredOutlines.size() != (size_t)r["outlines"].n) fail("counts after cover " + std::to_string((int)r["i"].n));
    } else if (s == "decks") {
      idsEq(c.coveredDecks.items, r["ids"], "coveredDecks");
      idsEq(C.coveredOutlines.items, r["outlines"], "coveredOutlines");
    } else if (s == "q") {
      std::vector<double> bl; double bn = 0;
      for (auto& kv : c.buildingsIn) for (const PackedBuilding& b : kv.second) { if (C.coversBuilding(b)) bl.push_back(bn); bn++; }
      checks++; if (bn != r["nb"].n) fail("building count");
      idsEq(bl, r["builds"], "coversBuilding");
      std::vector<double> ic; for (size_t i = 0; i + 1 < pts.size(); i += 2) if (C.inCover(pts[i], pts[i + 1])) ic.push_back((double)(i / 2));
      idsEq(ic, r["inCover"], "inCover");
      const std::vector<double> before = C.coveredOutlines.items;
      C.coveredOutlines = OSet<double>();
      std::vector<double> co; for (auto& kv : c.outlines) if (C.coversOutline(kv.first)) co.push_back(kv.first);
      idsEq(co, r["outlines"], "coversOutline");
      idsEq(before, r["outlinesBefore"], "outlinesBefore");
    } else if (s == "oc") {
      for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) C.modelDeck = [&](double x, double z) { return x >= box[0] && x <= box[1] && z >= box[2] && z <= box[3]; };
        const Json& want = r[pass ? "oc1" : "oc0"];
        for (auto& kv : c.edgesIn) for (const PackedEdge& e : kv.second) {
          if (!c.coveredDecks.has(e.id)) continue;
          checks++;
          const Json& w = want[jsNumberToString(e.id)];
          const auto got = C.outsideCovers(e);
          bool ok = got.size() == w.a.size();
          for (size_t i = 0; ok && i < got.size(); i++) {
            ok = got[i].points.size() == w[i][0].a.size() && got[i].heights->size() == w[i][1].a.size();
            for (size_t j = 0; ok && j < got[i].points.size(); j++) ok = got[i].points[j] == w[i][0][j].n;
            for (size_t j = 0; ok && j < got[i].heights->size(); j++) ok = (*got[i].heights)[j] == w[i][1][j].n;
          }
          if (!ok) fail("outsideCovers edge " + jsNumberToString(e.id) + (pass ? " (modelDeck)" : ""));
        }
      }
      C.modelDeck = nullptr;
    } else if (s == "cedges") {
      c.coveredDecks = OSet<double>();
      for (const std::string& k : B.order) C.coverEdges(k);
      idsEq(c.coveredDecks.items, r["ids"], "coverEdges");
    } else if (s == "dn") {
      c.coveredDecks = OSet<double>();
      for (const std::string& k : B.order) { C.coverEdges(k); decksNear(c, k); }
      idsEq(c.coveredDecks.items, r["ids"], "coverEdges+decksNear decks");
      checks++;
      bool ok = c.deckWalk.size() == r["walk"].a.size();
      size_t i = 0;
      for (auto& kv : c.deckWalk) { if (!ok) break; ok = i < r["walk"].a.size() && kv.first == r["walk"][i][0].n && kv.second == r["walk"][i][1].n; i++; }
      if (!ok) fail("deckWalk");
    }
  }
  std::printf("%s covers_test: %zu covers, %ld checks, %d bad\n", bad || checks == 0 ? "FAIL" : "ok", nCovers, checks, bad);
  return bad || checks == 0 ? 1 : 0;
}
