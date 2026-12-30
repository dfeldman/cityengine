// dogs test (stage A): runtime/geo/dogs.hpp (src/render/dog-walks.ts + assetkit/dogkit spec, rig, anim) against golden/out/dogs.jsonl (golden/dogs.ts): every breed's spec (the roster and the mutts) and
// rig joints, then the real DogWalks replayed frame by frame (positions, headings, hands, lead dist and sag, the lead's 13 path points).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/dogs_test.cpp -o runtime/build/dogs_test
//   runtime/build/dogs_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "dogs.hpp"
#include "profile/profile.hpp"

using namespace geo;
namespace dg = geo::dogs;

static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/tests/golden/dogs.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, breeds = 0, frames = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 14) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  auto cmp = [&](const std::string& where, const Json& want, const Json& got, double eps = 1e-9) { checks++; const std::string d = jsonDiff(want, got, eps); if (!d.empty()) fail(where, d); };
  const std::map<std::string, double> west = geo::profile::load(".", "san-francisco")->people.dogs;   // the goldens hold both cities' weights
  dg::DogWalks walks(geo::profile::load(".", "paris-centre")->people.dogs);
  for (size_t i = 0; i < walks.breeds().size(); i++) walks.setGeometryReady(i);
  std::vector<dg::WalkerIn> ws;
  dg::GroundFn terrain{[](double x, double) { return 1.5 + 0.4 * jsSin(x * 0.07); }, [](double, double z) { return 2 + 0.3 * jsCos(z * 0.05); }};
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string kind = g["kind"].s;
    if (kind == "breed") {
      const dg::Breed* b = nullptr;
      for (auto& x : walks.breeds()) if (x->name == g["name"].s) b = x.get();
      if (!b) { fail("breed " + g["name"].s, "missing"); continue; }
      std::vector<double> sp = {b->spec.seed};
      for (const dg::ParamInfo& q : dg::PARAMS()) sp.push_back(b->spec.*(q.m));
      cmp(g["name"].s + ".spec", g["spec"], numArr(sp));
      cmp(g["name"].s + ".w", g["w"], numArr({b->weight, west.count(b->name) ? west.at(b->name) : west.at("mutt")}));
      size_t k = 0;
      for (const dg::BoneInfo& bi : b->bones) {
        if (bi.name.compare(0, 3, "ear") == 0) continue;
        if (bi.name.compare(0, 6, "tongue") == 0) { k++; continue; }   // mouth.ts moves them (stage B)
        const Json& want = g["bones"].a[k++];
        Json got = Json::array(); got.push(Json(bi.name)); got.push(Json((double)bi.parent)); for (double v : bi.position) got.push(Json(v));
        cmp(g["name"].s + ".bone." + bi.name, want, got, 1e-12);
      }
      breeds++;
    } else if (kind == "in") {
      ws.clear();
      for (const Json& r : g["walkers"].a) {
        dg::WalkerIn w;
        w.id = (int)r.a[0].n; w.atx = r.a[1].n; w.atz = r.a[2].n; w.heading = r.a[3].n; w.height = r.a[4].n;
        if (!r.a[5].isNull()) w.y = r.a[5].n;
        w.park = r.a[6].n != 0;
        if (!r.a[7].isNull()) w.level = r.a[7].n;
        w.hasDog = r.a[8].n != 0; w.dogSeed = (int)r.a[9].n; w.dogSide = (int)r.a[10].n; w.hasDogAt = r.a[11].n != 0; w.dogAtX = r.a[12].n; w.dogAtZ = r.a[13].n;
        if (!r.a[14].isNull()) w.dogLead = r.a[14].n;
        ws.push_back(w);
      }
      std::set<int> drawn; if (!g["drawn"].isNull()) for (const Json& d : g["drawn"].a) drawn.insert((int)d.n);
      walks.update(g["dt"].n, ws, g["rider"].a[0].n, g["rider"].a[1].n, &terrain, g["drawn"].isNull() ? nullptr : &drawn);
    } else if (kind == "frame") {
      const std::string at = "f" + std::to_string((int)g["i"].n);
      cmp(at + ".n", g["n"], Json((double)walks.drawnCount));
      Json got = Json::array();
      for (const dg::WalkerIn& w : ws) {
        double x, z, h, hand[2];
        if (!walks.where(w.id, x, z, h, hand)) continue;
        const dg::Walking* k = walks.walkingOf(w.id);
        Json o = Json::object();
        o.set("id", Json((double)w.id)); o.set("x", Json(x)); o.set("z", Json(z)); o.set("heading", Json(h)); o.set("hand", numArr({hand[0], hand[1]})); o.set("lead", numArr({k->lead[0], k->lead[1]}));
        std::vector<double> p; for (const auto& v : k->path) { p.push_back(v.x); p.push_back(v.y); p.push_back(v.z); }
        o.set("path", numArr(p)); o.set("breed", Json(k->breed->name));
        got.push(o);
      }
      cmp(at + ".dogs", g["dogs"], got, 1e-6);
      frames++;
    }
  }
  std::printf("%s dogs: %ld breeds, %ld frames, %ld checks, %ld failed\n", bad ? "FAIL" : "ok", breeds, frames, checks, bad);
  return bad ? 1 : 0;
}
