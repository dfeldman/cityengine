// street-lights / us-furniture / signal-models test: geo downtown_furniture.hpp + us_furniture.hpp against golden/us-furniture.ts
// (FNV-1a of the Float32/Uint32 streams, affiche faces, signalFor / signalLamps grid, LAMP_LIGHTS entries; all exact).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/us_furniture_test.cpp -o runtime/build/us_furniture_test && runtime/build/us_furniture_test
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <functional>
#include "json.hpp"
#include "golden.hpp"
#include "models.hpp"
#include "downtown_furniture.hpp"
#include "us_furniture.hpp"
#include "tile_build.hpp"

using namespace geo;

static std::string hx(uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return b; }
static std::string num(double d) { return jsNumberToString(d); }

int main(int argc, char** argv) {
  std::map<std::string, Json> want;
  { golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/us-furniture.jsonl"); std::string line; while (f.next(line)) { if (line.empty()) continue; const Json& j = f.rec(line); want[j["case"].s] = j; } }
  int ok = 0, bad = 0;
  auto fail = [&](const std::string& c, const std::string& why) { bad++; std::printf("FAIL %s: %s\n", c.c_str(), why.c_str()); };
  auto vecEq = [](const Json& j, const V3& v) { return j.size() == 3 && j[0].n == v[0] && j[1].n == v[1] && j[2].n == v[2]; };
  std::set<std::string> seen;

  // a mesh case: the same builder run once as `fn` (and once through its Model, when it has one) against the golden line
  auto check = [&](const std::string& name, const std::function<void(MeshBuilder&)>& f, const V3* ret = nullptr, const char* via = "") {
    auto it = want.find(name);
    if (it == want.end()) { std::printf("NOGOLDEN %s\n", name.c_str()); bad++; return; }
    seen.insert(name);
    const Json& w = it->second;
    MeshBuilder o;
    AFFICHES.erase(&o);  // (faces are kept by builder address: a reused stack slot must start clean)
    f(o);
    const MeshHash h = hashMesh(o);
    std::string why;
    if (h.nv != (size_t)w["nv"].n) why += " nv(" + std::to_string(h.nv) + " vs " + std::to_string((size_t)w["nv"].n) + ")";
    if (h.ni != (size_t)w["ni"].n) why += " ni";
    if (hx(h.hP) != w["hP"].s) why += " hP"; if (hx(h.hN) != w["hN"].s) why += " hN"; if (hx(h.hU) != w["hU"].s) why += " hU";
    if (hx(h.hC) != w["hC"].s) why += " hC"; if (hx(h.hI) != w["hI"].s) why += " hI";
    // the affiche faces: x y z nx nz hw hh family lit seed k tilt kind
    const std::vector<AfficheFace>& af = affichesOf(o);
    const Json& wa = w["aff"];
    if (wa.size() != af.size()) why += " aff.n(" + std::to_string(af.size()) + " vs " + std::to_string(wa.size()) + ")";
    else for (size_t i = 0; i < af.size(); i++) {
      const AfficheFace& a = af[i]; const Json& b = wa[i];
      const bool same = a.x == b[0].n && a.y == b[1].n && a.z == b[2].n && a.nx == b[3].n && a.nz == b[4].n && a.hw == b[5].n && a.hh == b[6].n && a.family == b[7].s &&
        a.lit == b[8].b && a.seed == b[9].n && a.k == b[10].n && (a.tilt ? (b[11].type == Json::Num && b[11].n == *a.tilt) : b[11].type == Json::Null) && !a.kind && b[12].type == Json::Null;
      if (!same) { why += " aff[" + std::to_string(i) + "]"; break; }
    }
    if (ret) { if (!w.has("ret") || !vecEq(w["ret"], *ret)) why += " ret"; }
    if (why.empty()) ok++; else fail(name + via, why);
  };
  auto fm = [&](const std::string& name, const std::function<void(MeshBuilder&)>& f, const Model& m) { check(name, f); check(name, m.build, nullptr, " (Model)"); };
  auto sd = [](double s) { return jsNumberToString(s); };

  // ---- street-lights ----
  for (auto a : std::vector<std::vector<double>>{{0, 0, 0, 1}, {1.5, 8, -0.3, 1.2}, {-2, 5, 1, 0.7}, {0.4, 9.1, 0.2}}) {
    std::string nm = "cobraHead.";
    for (size_t i = 0; i < a.size(); i++) nm += (i ? "," : "") + sd(a[i]);
    const double sc = a.size() > 3 ? a[3] : 1;
    V3 r{};
    check(nm, [&](MeshBuilder& o) { r = cobraHead(o, a[0], a[1], a[2], sc); }, nullptr);
    check(nm, [&](MeshBuilder& o) { r = cobraHead(o, a[0], a[1], a[2], sc); }, &r, " (ret)");
  }
  { V3 r{}; check("cobraHead.default", [&](MeshBuilder& o) { r = cobraHead(o, 3, 4, 5); }); check("cobraHead.default", [&](MeshBuilder& o) { r = cobraHead(o, 3, 4, 5); }, &r, " (ret)"); }
  fm("cobraHeadArm", [](MeshBuilder& o) { cobraHeadArm(o); }, cobraHeadArmM);
  fm("sfConcreteLight", [](MeshBuilder& o) { downtownConcreteLight(o); }, downtownConcreteLightM);
  fm("sfSteelLight", [](MeshBuilder& o) { downtownSteelLight(o); }, downtownSteelLightM);
  fm("dragonLamp", [](MeshBuilder& o) { dragonLamp(o); }, dragonLampM);

  // ---- constants and LAMP_LIGHTS ----
  {
    const std::string c = "consts.lights"; auto it = want.find(c);
    if (it == want.end()) { std::printf("NOGOLDEN %s\n", c.c_str()); bad++; }
    else {
      seen.insert(c);
      const Json& w = it->second; std::string why;
      if (!vecEq(w["COBRA"], COBRA_ON_POLE_LIGHT)) why += " COBRA";
      if (!vecEq(w["CONC"], DOWNTOWN_CONCRETE_LIGHT)) why += " CONC";
      if (!vecEq(w["STEEL"], DOWNTOWN_STEEL_LIGHT)) why += " STEEL";
      auto lights = [&](const char* key, const Model& m) {
        const Json& l = w["lamps"][key];
        if (!m.hasLights || l.size() != m.lights.size()) { why += std::string(" ") + key; return; }
        for (size_t i = 0; i < l.size(); i++) {
          const ModelLight& ml = m.lights[i];
          if (!vecEq(l[i]["at"], ml.at) || l[i].has("r") != ml.r.has_value() || (ml.r && l[i]["r"].n != *ml.r) || l[i].has("warm") != ml.warm.has_value()) why += std::string(" ") + key;
        }
      };
      lights("sfConcreteLight", downtownConcreteLightM); lights("sfSteelLight", downtownSteelLightM); lights("dragonLamp", dragonLampM); lights("pathOfGold", pathOfGoldM);
      if (stopSignM.hasLights || !w["lamps"]["stopSign"].isNull() || downtownPostM.hasLights || !w["lamps"]["sfPost"].isNull()) why += " nolights";
      if (why.empty()) ok++; else fail(c, why);
    }
  }

  // ---- us-furniture ----
  fm("stopSign", [](MeshBuilder& o) { stopSign(o); }, stopSignM);
  fm("muniStop", [](MeshBuilder& o) { muniStop(o); }, muniStopM);
  fm("plainStop", [](MeshBuilder& o) { plainStop(o); }, plainStopM);
  fm("uspsBox", [](MeshBuilder& o) { uspsBox(o); }, uspsBoxM);
  fm("sfFireAlarmBox", [](MeshBuilder& o) { downtownFireAlarmBox(o); }, downtownFireAlarmBoxM);
  fm("nycFireAlarmBox", [](MeshBuilder& o) { nycFireAlarmBox(o); }, nycFireAlarmBoxM);
  fm("parkingMeter", [](MeshBuilder& o) { parkingMeter(o); }, parkingMeterM);
  fm("pathOfGold", [](MeshBuilder& o) { pathOfGold(o); }, pathOfGoldM);
  fm("mapKiosk", [](MeshBuilder& o) { mapKiosk(o); }, mapKioskM);
  const std::vector<double> SEEDS = {0, 1, 2, 3, 7, 42, 99, 12345, -5, 4294967297.0, 1e9};
  for (double s : {0.0, 1.0, 77.0, 4242.0}) check("busShelter." + sd(s), [s](MeshBuilder& o) { busShelter(o, s); });
  check("busShelter.default", [](MeshBuilder& o) { busShelter(o); });
  for (double s : {0.0, 5.0, 123.0, 98765.0}) check("billboard." + sd(s), [s](MeshBuilder& o) { billboard(o, s); });
  for (double s : SEEDS) check("newsRacks." + sd(s), [s](MeshBuilder& o) { newsRacks(o, s); });
  check("newsRacks.default", [](MeshBuilder& o) { newsRacks(o); });
  for (double s : {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0, 15.0, 100.0, 12345.0, -4.0, -7.0, -9.0, 4294967296.0, 4294967301.0}) check("utilityPole." + sd(s), [s](MeshBuilder& o) { utilityPole(o, s); });
  check("utilityPole.default", [](MeshBuilder& o) { utilityPole(o); });
  for (double s : {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 77.0, 31337.0}) check("bikeRack." + sd(s), [s](MeshBuilder& o) { bikeRack(o, s); });
  for (double s : {0.0, 3.0, 99.0, 12345.0}) check("tripleBin." + sd(s), [s](MeshBuilder& o) { tripleBin(o, s); });
  for (double s : {0.0, 1.0, 9.0, 555.0}) check("posterBoard." + sd(s), [s](MeshBuilder& o) { posterBoard(o, s); });
  for (double s : {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 77.0, 31337.0}) check("cafeSet." + sd(s), [s](MeshBuilder& o) { cafeSet(o, s); });
  for (double s : {0.0, 1.0, 2.0, 3.0, 4.0, 77.0, 31337.0}) check("planterBox." + sd(s), [s](MeshBuilder& o) { planterBox(o, s); });

  // ---- signal-models ----
  fm("sfPost", [](MeshBuilder& o) { downtownPost(o); }, downtownPostM);
  fm("parisSignal", [](MeshBuilder& o) { boulevardSignal(o); }, boulevardSignalM);
  for (double r : {0.0, 1.0, 2.0, 3.0, 6.0, 9.0, 14.0, 20.5}) check("sfMast." + sd(r), [r](MeshBuilder& o) { downtownMast(r).build(o); });
  { const Model* a = &downtownMast(6); const Model* b = &downtownMast(6); if (a != b || a == &downtownMast(9)) { fail("sfMast.memo", "not stable"); } else ok++; }
  const std::vector<std::optional<std::string>> STYLES = {std::string("mastArm"), std::string("fr"), std::string("other"), std::string(""), std::nullopt};
  for (const auto& st : STYLES) for (double h : {2.0, 5.4, 5.5, 6.0, 9.0, 14.0}) for (double r : {3.0, 6.0, 9.0, 14.0, 1.0, 5.5}) {
    const std::string name = "sig|" + (st ? *st : std::string("undefined")) + "|" + sd(h) + "|" + sd(r);
    auto it = want.find(name);
    if (it == want.end()) { std::printf("NOGOLDEN %s\n", name.c_str()); bad++; continue; }
    seen.insert(name);
    const Json& w = it->second; std::string why;
    const auto own = signalFor(st, h, r);
    if ((own.has_value()) != (w["model"].type == Json::Str)) why += " null";
    else if (own) {
      const std::string mn = own->model == &downtownPostM ? "sfPost" : own->model == &boulevardSignalM ? "parisSignal" : "sfMast";
      if (mn != w["model"].s) why += " model(" + mn + ")";
      MeshBuilder m; own->model->build(m); const MeshHash mh = hashMesh(m); const Json& wh = w["mh"];
      if (mh.nv != (size_t)wh["nv"].n || hx(mh.hP) != wh["hP"].s || hx(mh.hN) != wh["hN"].s || hx(mh.hC) != wh["hC"].s || hx(mh.hI) != wh["hI"].s) why += " mesh";
      if (own->lamps.size() != w["lamps"].size()) why += " lamps.n";
      else for (size_t i = 0; i < own->lamps.size(); i++) {
        const Lamp& l = own->lamps[i]; const Json& j = w["lamps"][i];
        bool same = l.kind == j["kind"].s && l.look == (j.has("look") ? j["look"].s : "") && l.scale == j["scale"].n && l.facing == j["facing"].n && l.at.size() == j["at"].size();
        for (size_t k = 0; same && k < l.at.size(); k++) same = vecEq(j["at"][k], l.at[k]);
        if (!same) why += " lamp[" + std::to_string(i) + "]";
      }
    }
    const std::vector<SignalLamp> sl = signalLamps(st, h, r);
    if (sl.size() != w["sl"].size()) why += " sl.n";
    else for (size_t i = 0; i < sl.size(); i++) {
      const Json& j = w["sl"][i];
      bool same = sl[i].scale == j["scale"].n && sl[i].facing == j["facing"].n && sl[i].ped == (j.has("ped") ? j["ped"].s : "") && sl[i].at.size() == j["at"].size();
      for (size_t k = 0; same && k < sl[i].at.size(); k++) same = vecEq(j["at"][k], sl[i].at[k]);
      if (!same) why += " sl[" + std::to_string(i) + "]";
    }
    if (why.empty()) ok++; else fail(name, why);
  }
  for (auto& kv : want) if (!seen.count(kv.first)) { std::printf("NOCODE %s\n", kv.first.c_str()); bad++; }
  std::printf("us-furniture: %d checks exact, %d bad (%zu golden cases)\n", ok, bad, want.size());
  return bad ? 1 : 0;
}
