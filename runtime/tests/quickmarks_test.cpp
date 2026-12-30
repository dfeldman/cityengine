// Compares geo::quickmarks::build (runtime/geo/quickmarks.hpp) with the golden from runtime/golden/quickmarks.ts (quickMarksLayer.build on the real
// source): the sums of the MeshBuilder's positions, normals, uvs, colors and indices, and the triangle count, per case, at 1e-9.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests -Iruntime/godot/src runtime/tests/quickmarks_test.cpp -o runtime/build/quickmarks_test && runtime/build/quickmarks_test [golden.jsonl]
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "quickmarks.hpp"
#include "golden.hpp"

using namespace geo;

static double sum(const std::vector<double>& v) { double s = 0; for (double d : v) s += d; return s; }
static double sumIdx(const std::vector<uint32_t>& v) { double s = 0; for (uint32_t d : v) s += (double)d; return s; }
static bool near1e9(double a, double b) { return std::fabs(a - b) <= 1e-9 * std::max(1.0, std::fabs(b)); }

static Flat flatOf(const Json& a) { Flat f; for (const Json& v : a.a) f.push_back(v.n); return f; }

int main(int argc, char** argv) {
  golden::Lines f(argc > 1 ? argv[1] : "runtime/tests/golden/quickmarks.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  int cases = 0, failed = 0, tris = 0;
  std::string line;
  while (f.next(line)) {
    if (line.empty()) continue;
    const Json& j = f.rec(line);
    const Json& in = j["input"];
    TileData tile;
    for (const Json& b : in["buildings"].a) {
      PackedBuilding pb;
      pb.id = b["id"].n;
      pb.ring = flatOf(b["ring"]);
      if (b.has("height")) pb.height = b["height"].n;
      if (b.has("levels")) pb.levels = b["levels"].n;
      if (b.has("minHeight")) pb.minHeight = b["minHeight"].n;
      tile.buildings.push_back(pb);
    }
    for (const Json& p : in["pois"].a) tile.pois.push_back({p["x"].n, p["z"].n, p["name"].s, p["kind"].s});
    for (const Json& l : in["landmarks"].a) {
      PackedLandmark pl;
      pl.id = l["id"].n;
      pl.kind = l["kind"].s;
      const Json& fr = l["frontage"];
      pl.frontage = {fr["x"].n, fr["z"].n, fr["nx"].n, fr["nz"].n, fr["len"].n};
      tile.landmarks.push_back(pl);
    }
    Near near;
    near.key = "t";
    near.tile = &tile;
    const profile::Flags flags = j["paris"].b ? profile::Flags{"tricolour", true, false, true} : profile::Flags{};
    const MeshBuilder m = quickmarks::build(near, [](double x, double z) { return 0.01 * x - 0.02 * z + 1; }, flags);
    const Json& s = j["sums"];
    const double got[5] = {sum(m.positions), sum(m.normals), sum(m.uvs), sum(m.colors), sumIdx(m.indices)};
    const double want[5] = {s["P"].n, s["N"].n, s["U"].n, s["C"].n, s["I"].n};
    const char* names[5] = {"P", "N", "U", "C", "I"};
    const double nTris = (double)m.indices.size() / 3;
    bool ok = near1e9(nTris, s["n"].n);
    if (!ok) std::printf("  %s n: got %.0f want %.0f\n", j["name"].s.c_str(), nTris, s["n"].n);
    for (int k = 0; k < 5; k++)
      if (!near1e9(got[k], want[k])) { ok = false; std::printf("  %s %s: got %.12g want %.12g\n", j["name"].s.c_str(), names[k], got[k], want[k]); }
    cases++; tris += (int)nTris;
    if (!ok) failed++;
  }
  std::printf("quickmarks: %d cases, %d triangles, %d failed\n", cases, tris, failed);
  return failed ? 1 : 0;
}
