// J5 model-kit test: geo models.hpp against golden/models.ts (every exported builder of src/render/models.ts, varied args; FNV-1a of the Float32/Uint32 streams).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/models_test.cpp -o port/build/models_test && port/build/models_test
#include <cstdio>
#include <fstream>
#include <map>
#include "json.hpp"
#include "models.hpp"
#include "tile_build.hpp"

using namespace geo;
using Case = std::pair<std::string, std::function<void(MeshBuilder&)>>;

int main(int argc, char** argv) {
  std::vector<Case> cases;
  auto add = [&](const std::string& n, std::function<void(MeshBuilder&)> f) { cases.push_back({n, std::move(f)}); };
  const Rgb C1 = {0.8, 0.3, 0.2}, C2 = {0.15, 0.55, 0.7};
  add("box", [&](MeshBuilder& o) { box(o, 1, 2, 3, 0.5, 0.7, 0.9, C1); });
  add("box.fixed", [&](MeshBuilder& o) { box(o, -1.25, 0.5, 7, 2, 0.1, 0.3, C2, FIXED); });
  add("boxSubdivided", [&](MeshBuilder& o) { boxSubdivided(o, 0, 5, 0, 3, 0.4, 47, C1); });
  add("boxSubdivided.20", [&](MeshBuilder& o) { boxSubdivided(o, 10, 5, 20, 6, 0.4, 33, C2, BODY, 7); });
  add("slopedSlab", [&](MeshBuilder& o) { slopedSlab(o, 0, 5, -10, 90, [](double z) { return 8 + 0.03 * z; }, 0.6, C1); });
  add("slopedSlab.2", [&](MeshBuilder& o) { slopedSlab(o, 2, 3, 0, 45, [](double z) { return 3 + std::sin(z / 9); }, 0.4, C2, FIXED, 5, 12); });
  add("strut.diag", [&](MeshBuilder& o) { strut(o, {0, 0, 0}, {3, 2, 1}, 0.2, 0.3, C1); });
  add("strut.vert", [&](MeshBuilder& o) { strut(o, {1, 0, 1}, {1, 5, 1}, 0.1, 0.1, C2, BODY); });
  add("strut.nocaps", [&](MeshBuilder& o) { strut(o, {-2, 1, 0.5}, {4, 1.5, 6}, 0.05, 0.07, C1, FIXED, false); });
  add("strut.short", [&](MeshBuilder& o) { strut(o, {0, 0, 0}, {0, 0.00001, 0}, 0.05, 0.07, C1); });
  add("lathe.col", [&](MeshBuilder& o) { LatheOpts l; l.capBottom = true; lathe(o, 1, 2, {{0.3, 0}, {0.3, 0.2}, {0.18, 0.25}, {0.15, 1.5}, {0.2, 1.6}, {0, 1.7}}, 8, C1, FIXED, l); });
  add("lathe.hard", [&](MeshBuilder& o) { LatheOpts l; l.phase = M_PI / 4; l.hard = true; lathe(o, 0, 0, {{0.2, 0}, {0.25, 0.4}, {0.1, 0.9}, {0, 1}}, 4, C2, EMIT, l); });
  add("lathe.caps", [&](MeshBuilder& o) { LatheOpts l; l.capTop = true; l.capBottom = true; lathe(o, -3, 4, {{0.5, 0}, {0.5, 1}, {0.3, 1}, {0.3, 2}}, 12, C1, FIXED, l); });
  add("tube.1", [&](MeshBuilder& o) { tube(o, {{0, 0, 0}, {0, 1, 0}, {0.5, 1.5, 0.2}, {1, 1.5, 0.5}, {1.4, 1.2, 0.5}}, {0.05}, 6, C1); });
  add("tube.taper", [&](MeshBuilder& o) { tube(o, {{0, 0, 0}, {0, 0.5, 0}, {0, 1, 0.3}, {0.2, 1.4, 0.6}}, {0.1, 0.08, 0.05}, 5, C2, EMIT); });
  add("wedge", [&](MeshBuilder& o) { wedge(o, 1, 1, 1, 1, 0.4, 2, 0.3, C1); });
  add("wheel", [&](MeshBuilder& o) { wheel(o, 0.5, 0.4, 2, 0.4, 0.1, C2); });
  add("wheel.8", [&](MeshBuilder& o) { wheel(o, 0, 1, 0, 1, 0.2, C1, 8); });
  add("prism", [&](MeshBuilder& o) { prism(o, 1, 2, 0, 3, 0.5, 8, C1); });
  add("prism.taper", [&](MeshBuilder& o) { prism(o, 1, 2, 0, 3, 0.5, 6, C2, EMIT, 0.2); });
  add("prism.nocap", [&](MeshBuilder& o) { prism(o, 0, 0, 1, 2, 0.4, 7, C1, FIXED, 0.3, false, 0.4); });
  add("prism.point", [&](MeshBuilder& o) { prism(o, 0, 0, 1, 2, 0.4, 6, C1, FIXED, 0); });
  add("disc", [&](MeshBuilder& o) { disc(o, 1, 2, 3, 0.4, C1); });
  add("disc.12", [&](MeshBuilder& o) { disc(o, 0, 0, 0, 1, C2, EMIT, 12); });
  add("slab", [&](MeshBuilder& o) { slab(o, 1, 1, 1, 0.5, 0.1, 0.8, 0.4, C1); });
  add("slab.0", [&](MeshBuilder& o) { slab(o, 0, 0, 0, 0.5, 0.1, 0.8, 0, C2, BODY); });
  add("member", [&](MeshBuilder& o) { member(o, 0.3, {{0, 0}, {0.2, 0.4}, {0.6, 0.5}, {0.8, 0.1}}, 0.05, 0.04, C1); });
#define N(n) add(#n, [](MeshBuilder& o) { n(o); })
  N(car); N(bus); N(carriage); N(personBody); N(personHead); N(personHair); N(riderTorso); N(personLeg); N(personArm); N(birdWing); N(plane);
  N(wallLamp); N(lampPost); N(trafficLight); N(bench); N(guimardEntrance); N(boulevardEntrance); N(nycSubwayEntrance); N(ctaEntrance); N(genericEntrance); N(drinkingTap);
  N(morrisColumn); N(boulevardBarrier); N(metroTotem); N(boulevardNewsstand); N(boulevardKiosk); N(kiosk); N(trafficLightBoulevard);
#undef N
  add("hydrant", [](MeshBuilder& o) { hydrant(o); });
  add("hydrant.paint", [](MeshBuilder& o) { hydrant(o, {0.9, 0.8, 0.1}, {0.1, 0.3, 0.8}); });
  add("bollard.a", [](MeshBuilder& o) { bollard({0.2, 0.2, 0.22}, 0.9).build(o); });
  add("bollard.b", [](MeshBuilder& o) { bollard({0.5, 0.1, 0.1}, 0.6).build(o); });
  add("trafficLightMast.3", [](MeshBuilder& o) { trafficLightMast(3).build(o); });
  add("trafficLightMast.9", [](MeshBuilder& o) { trafficLightMast(9).build(o); });
  add("trafficLightMast.1", [](MeshBuilder& o) { trafficLightMast(1).build(o); });
  add("hoop", [&](MeshBuilder& o) { hoop(o, 0.15, 0.75, 1, 0.82, C1); });
  add("hoop.z", [&](MeshBuilder& o) { hoop(o, 0, 0.6, -2, 0.9, C2, true); });
  {
    std::vector<BikeLook> looks(4);
    looks[0].colour = C1;
    looks[1].colour = C2; looks[1].bars = 0.4; looks[1].step = true;
    looks[2].colour = C1; looks[2].basket = Rgb{0.1, 0.1, 0.1}; looks[2].bars = -0.3;
    looks[3].colour = C2; looks[3].tyre = Rgb{0.3, 0.3, 0.3}; looks[3].step = true; looks[3].basket = Rgb{0.5, 0.38, 0.22};
    for (int i = 0; i < 4; i++) add("parkedBike." + std::to_string(i), [looks, i](MeshBuilder& o) { parkedBike(o, 1.5, -2, 0.3 * i - 0.2, looks[i]); });
  }
  add("bikeDocks", [](MeshBuilder& o) { bikeDocks({0.3, 0.5, 0.2}).build(o); });
  add("bikeDocks.2", [](MeshBuilder& o) { bikeDocks({0.7, 0.1, 0.1}).build(o); });
  for (auto ns : std::vector<std::pair<int, double>>{{8, 1}, {12, 77}, {5, 123456789}, {3, 4294967299.0}})
    add("velib." + std::to_string(ns.first) + "." + jsNumberToString(ns.second), [ns](MeshBuilder& o) { velibStation(ns.first, ns.second).build(o); });
  for (auto ns : std::vector<std::pair<int, double>>{{6, 0}, {10, 1}, {10, 9}, {4, 2654435761.0}, {12, (double)toInt32(5.5e9) /* 5.5e9 | 0 */}, {7, 3}}) {
    const double s = ns.second;
    add("bikeParking." + std::to_string(ns.first) + "." + jsNumberToString(s), [ns, s](MeshBuilder& o) { bikeParking(ns.first, s).build(o); });
  }
  for (auto ns : std::vector<std::pair<int, double>>{{5, 1}, {9, 31337}, {4, 4294967295.0}})
    add("motoParking." + std::to_string(ns.first) + "." + jsNumberToString(ns.second), [ns](MeshBuilder& o) { motoParking(ns.first, ns.second).build(o); });

  std::map<std::string, Json> want;
  { std::ifstream f(argc > 1 ? argv[1] : "port/golden/out/models.jsonl"); std::string line; while (std::getline(f, line)) { Json j = Json::parse(line); want[j["case"].s] = j; } }
  int ok = 0, bad = 0;
  for (auto& c : cases) {
    MeshBuilder o;
    c.second(o);
    const MeshHash h = hashMesh(o);
    auto it = want.find(c.first);
    if (it == want.end()) { std::printf("NOGOLDEN %s\n", c.first.c_str()); bad++; continue; }
    const Json& w = it->second;
    auto hx = [](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return std::string(b); };
    std::string why;
    if (h.nv != (size_t)w["nv"].n) why += " nv(" + std::to_string(h.nv) + " vs " + std::to_string((size_t)w["nv"].n) + ")";
    if (h.ni != (size_t)w["ni"].n) why += " ni";
    if (hx(h.hP) != w["hP"].s) why += " hP"; if (hx(h.hN) != w["hN"].s) why += " hN"; if (hx(h.hU) != w["hU"].s) why += " hU";
    if (hx(h.hC) != w["hC"].s) why += " hC"; if (hx(h.hI) != w["hI"].s) why += " hI";
    if (why.empty()) ok++; else { bad++; std::printf("FAIL %s:%s\n", c.first.c_str(), why.c_str()); }
    want.erase(it);
  }
  for (auto& kv : want) { std::printf("NOCODE %s\n", kv.first.c_str()); bad++; }
  std::printf("models: %d/%zu cases exact\n", ok, cases.size());
  return bad ? 1 : 0;
}
