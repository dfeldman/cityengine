// ferris test: runtime/geo/ferris.hpp (src/render/sf/ferris.ts: wheelMesh, gondolaMesh, cabinMesh, legsMesh, the wheel's pose maths) against golden/out/ferris.jsonl (golden/ferris.ts).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/ferris_test.cpp -o runtime/build/ferris_test ; runtime/build/ferris_test   (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "ferris.hpp"
#include "profile/profile.hpp"
#include "places/ferris_wheels.hpp"
static const auto SF = geo::profile::load(".", "san-francisco"), PA = geo::profile::load(".", "paris-centre");
static const geo::ferris::WheelSpec &SKYSTAR = SF->places<geo::places::FerrisWheels>().wheels.at(0), &ROUE = PA->places<geo::places::FerrisWheels>().wheels.at(0);

using namespace geo;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json sumsOf(const MeshBuilder& m) {
  Json s = Json::object();
  s.set("P", wsum(m.positions)); s.set("N", wsum(m.normals)); s.set("U", wsum(m.uvs)); s.set("C", wsum(m.colors)); s.set("I", wsumI(m.indices));
  return s;
}
static Json fullOf(const MeshBuilder& m) {
  Json s = Json::object();
  s.set("P", numArr(m.positions)); s.set("N", numArr(m.normals)); s.set("U", numArr(m.uvs)); s.set("C", numArr(m.colors)); s.set("I", idxArr(m.indices));
  return s;
}

int main() {
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/ferris.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line; long checks = 0, bad = 0, pieces = 0, tris = 0;
  auto fail = [&](const std::string& n, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", n.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string name = g["name"].s;
    if (name.rfind("pose:", 0) == 0) {
      const ferris::WheelSpec& spec = name == "pose:skystar" ? SKYSTAR : ROUE;
      ferris::Wheel w; w.W = spec; w.bx = 123.4; w.by = 5.6; w.bz = -789.1;
      for (const Json& row : g["rows"].a) {
        w.angle = row.a[0].n; checks++;
        std::vector<double> got; const V3 t = w.toWorld(1.5, -2.5, 3.5); got.insert(got.end(), t.begin(), t.end());
        for (int i = 0; i < spec.count; i++) { const V3 p = w.pivot(i); got.insert(got.end(), p.begin(), p.end()); }
        for (size_t i = 0; i < got.size(); i++) if (!numEq(row.a[i + 1].n, got[i], 1e-9)) { fail(name, "pose", "value " + std::to_string(i)); break; }
      }
      continue;
    }
    MeshBuilder m;
    if (name == "skystar-wheel") m = ferris::wheelMesh(SKYSTAR);
    else if (name == "skystar-gondola") m = ferris::gondolaMesh();
    else if (name == "roue-wheel") m = ferris::wheelMesh(ROUE);
    else if (name == "roue-cabin") m = ferris::cabinMesh();
    else if (name == "roue-legs") m = ferris::legsMesh(ROUE);
    else { fail(name, "name", "unknown piece"); continue; }
    pieces++; checks += 2;
    if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) fail(name, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sumsOf(m), 1e-9); !d.empty()) fail(name, "sums", d);
    if (g.has("mesh")) { checks++; if (std::string d = jsonDiff(g["mesh"], fullOf(m)); !d.empty()) fail(name, "mesh", d); }
    tris += (long)m.indices.size() / 3;
  }
  std::printf("ferris: %ld pieces, %ld checks, %ld failed (%ld triangles)\n", pieces, checks, bad, tris);
  return bad || checks == 0 ? 1 : 0;
}
