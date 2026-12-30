// Compares runtime/geo/trains_models.hpp (the SF and Paris model builders of bart_trains.hpp, rer_trains.hpp, the stock tables
// and trains_helpers.hpp) with the golden from runtime/golden/trains.ts: every region's kind and variant model list, each of its
// mid/head/tail meshes (positions, normals, uvs, colours, indices) and its hasHead/hasTail flags.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/trains_test.cpp -o runtime/build/trains_test && runtime/build/trains_test [golden.jsonl]
// Floats within EPS (1e-9), indices exact. Prints the first FAIL_SHOW mismatches, then `N cases, F failed`; exit 1 on failure.
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "golden.hpp"
#include "trains_models.hpp"

using namespace geo;
static constexpr double EPS = 1e-9;
static constexpr int FAIL_SHOW = 10;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
// {P,N,U,C,I} of one model role; JSON null when the role has no builder
static Json roleJ(const Build& b) {
  if (!b) return Json();
  MeshBuilder m;
  b(m);
  Json o = Json::object();
  o.set("P", numArr(m.positions));
  o.set("N", numArr(m.normals));
  o.set("U", numArr(m.uvs));
  o.set("C", numArr(m.colors));
  o.set("I", idxArr(m.indices));
  return o;
}

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/trains.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  const TrainModels sf = bartTrainModels();
  const TrainModels paris = rerTrainModels();
  std::map<std::string, std::pair<int, int>> tally;  // region -> (cases, failed)
  int cases = 0, failed = 0, shown = 0;
  std::string line;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const std::string region = j["region"].s;
    const int kind = (int)j["kind"].n, variant = (int)j["variant"].n;
    const std::string label = region + " kind " + std::to_string(kind) + " variant " + std::to_string(variant);
    const TrainModels& T = region == "sf" ? sf : paris;
    cases++;
    tally[region].first++;
    std::string err;
    if (kind < 0 || kind >= (int)T.size() || variant < 0 || variant >= (int)T[(size_t)kind].size()) {
      err = "no such model";
    } else {
      const TrainModel& t = T[(size_t)kind][(size_t)variant];
      if (j["hasHead"].b != t.hasHead) err += "hasHead differs; ";
      if (j["hasTail"].b != t.hasTail) err += "hasTail differs; ";
      if (err.empty()) err = jsonDiff(j["mid"], roleJ(t.mid), EPS, "mid");
      if (err.empty()) err = jsonDiff(j["head"], roleJ(t.hasHead ? t.head : Build()), EPS, "head");
      if (err.empty()) err = jsonDiff(j["tail"], roleJ(t.hasTail ? t.tail : Build()), EPS, "tail");
    }
    if (!err.empty()) {
      failed++;
      tally[region].second++;
      if (shown++ < FAIL_SHOW) std::printf("FAIL %s: %s\n", label.c_str(), err.c_str());
    }
  }
  for (const auto& [region, t] : tally) std::printf("  %s: %d models, %d failed\n", region.c_str(), t.first, t.second);
  std::printf("%d cases, %d failed\n", cases, failed);
  return failed ? 1 : 0;
}
