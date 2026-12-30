// facade_test: replays runtime/tests/golden/facade.jsonl through geo::planFacade / planWall and deep-compares (see golden/facade.ts).
#include <cstdio>
#include <fstream>
#include <iostream>

#include "facade.hpp"
#include "golden.hpp"

using namespace geo;

static int shown = 0;
static bool report(const std::string& path, const std::string& what) {
  if (shown < 10) { std::printf("MISMATCH %s: %s\n", path.c_str(), what.c_str()); shown++; }
  return false;
}

static bool deepEq(const Json& a, const Json& b, const std::string& path) {  // a = golden, b = the C++
  const std::string d = jsonDiff(a, b);
  return d.empty() || report(path, d);
}

int main(int argc, char** argv) {
  const char* file = argc > 1 ? argv[1] : "runtime/tests/golden/facade.jsonl";
  loadStyles("runtime/data/buildings/styles.json");
  golden::Lines f(file);
  if (!f) { std::printf("cannot open %s\n", file); return 2; }
  std::string line;
  int N = 0, W = 0, F = 0;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    N++;
    bool ok = true;
    std::string tag = "b" + std::to_string(N - 1);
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
    Look look; const Look* lp = nullptr;
    if (!j["look"].isNull()) {
      if (j["look"].has("palette")) look.palette = j["look"]["palette"];
      if (j["look"].has("dress")) look.dress = j["look"]["dress"];
      lp = &look;
    }
    double seed = j["seed"].num();
    FacadePlan plan = planFacade(j["style"].s, seed, osm, palp, lp);
    if (!deepEq(j["plan"], toJson(plan), tag + ".plan")) ok = false;
    Json bal = Json::array();
    for (double l = 0; l <= plan.levels + 1; l++) bal.push(Json(plan.hasBalconyAt((int)l)));
    if (!deepEq(j["balcony"], bal, tag + ".balcony")) ok = false;
    int wi = 0;
    for (auto& w : j["walls"].a) {
      W++;
      Street street; const Street* sp = nullptr;
      const Json& js = w["street"];
      if (!js.isNull()) {
        sp = &street;
        street.pavement = optNum(js, "pavement");
        street.main = optBool(js, "main").value_or(false);
        street.alley = optBool(js, "alley").value_or(false);
        if (const Json* c = js.find("corner")) {
          CornerShop cs; cs.atStart = (*c)["atStart"].b; cs.atEnd = (*c)["atEnd"].b; cs.paint = (*c)["paint"].s; cs.variant = (*c)["variant"].num();
          street.corner = cs;
        }
      }
      Role role; role.front = w["role"]["front"].b; role.face = w["role"]["face"].b;
      WallPlan wp = planWall(plan, w["len"].num(), w["seed"].num(), sp, role);
      if (!deepEq(w["out"], toJson(wp), tag + ".walls[" + std::to_string(wi) + "].out")) ok = false;
      wi++;
    }
    if (!ok) F++;
  }
  std::printf("%d buildings, %d walls, %d failed\n", N, W, F);
  return F ? 1 : 0;
}
