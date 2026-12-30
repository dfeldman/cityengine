// balloons test: runtime/geo/balloons.hpp (render/paris/balloons.ts Balloon cycle + matrices, and the citroenBallonFloat / vasqueFloat builders) against golden/out/balloons.jsonl
// (golden/balloons.ts): the three meshes' counts, sums and vertex streams; then two balloons stepped through ~2 cycles, height and both matrices (Float32 as Babylon stores them).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/balloons_test.cpp -o runtime/build/balloons_test
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "balloons.hpp"
#include "profile/profile.hpp"
#include "places/balloons.hpp"
static const auto PA = geo::profile::load(".", "paris-centre");
static const auto& BALLOONS = PA->places<geo::places::Balloons>().balloons;

using namespace geo;
namespace bl = geo::balloons;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/golden/out/balloons.jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line; long checks = 0, bad = 0, models = 0, sims = 0, steps = 0;
  auto fail = [&](const std::string& w, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", w.c_str(), d.c_str()); };
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    if (g["kind"].s == "model") {
      const std::string nm = g["name"].s; MeshBuilder m;
      if (nm == "citroenBallonFloat") bl::citroenBallonFloat(m); else if (nm == "vasqueFloat") bl::vasqueFloat(m); else if (nm == "cable") bl::cableMesh(m); else { fail(nm, "unknown"); continue; }
      models++; checks += 3;
      if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) { fail(nm, "counts"); continue; }
      Json sm = Json::object(); sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
      if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(nm + " sums", d);
      Json mj = Json::object(); mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(nm + " mesh", d);
    } else {
      const std::string id = g["id"].s;
      bl::Balloon b(id == "ballon" ? BALLOONS[0] : BALLOONS[1], g["x"].n, g["z"].n, g["ground"].n);
      const double dts[7] = {0.016, 0.05, 0.5, 1, 3.3, 7, 0.016};
      size_t si = 0;
      const auto check = [&]() {
        const Json& w = g["steps"].a[si++]; steps++; checks += 3;
        if (std::fabs(w["t"].n - b.t) > 1e-9) fail(id + " t", std::to_string(si));
        if (std::fabs(w["h"].n - b.height()) > 1e-9) fail(id + " height", std::to_string(si));
        for (int k = 0; k < 16; k++) {
          if (std::fabs(w["fm"].a[k].n - (double)(float)b.fm[k]) > 1e-6 || std::fabs(w["cm"].a[k].n - (double)(float)b.cm[k]) > 1e-6) { fail(id + " matrix", "step " + std::to_string(si) + " [" + std::to_string(k) + "]"); break; }
        }
      };
      check();
      for (int i = 0; si < g["steps"].a.size(); i++) { b.update(dts[i % 7]); if (i % 3 == 0) check(); }
      sims++;
    }
  }
  std::printf("balloons: %ld models, %ld sims, %ld steps, %ld checks, %ld bad\n", models, sims, steps, checks, bad);
  if (models != 3 || sims != 2) { std::printf("FAIL compared nothing\n"); return 1; }
  std::printf(bad ? "FAIL\n" : "ok\n");
  return bad ? 1 : 0;
}
