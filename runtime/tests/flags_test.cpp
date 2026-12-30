// flags test: runtime/geo/flags.hpp (render/flags.ts flagsLayer.build) against golden/out/flags-<city>.jsonl (golden/flags.ts): for every tile with a pole, the pole count,
// the posts' and the cloth's counts and weighted sums, and (the first two tiles, or all with full=1) the vertex streams. The terrain is the golden's analytic HEIGHT.
// The poles come from public/flags/<name>.json (args: city, then the pole file names, default <city>,<city>-placed); the projection is the city's.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/flags_test.cpp -o runtime/build/flags_test
//   runtime/build/flags_test paris-centre            runtime/build/flags_test fontenoy-mini paris-centre-placed   (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "flags.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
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

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  std::vector<std::string> names;
  for (int i = 2; i < argc; i++) names.push_back(argv[i]);
  if (names.empty()) { names.push_back(city); names.push_back(city + "-placed"); }
  const Json index = Json::parse(readFile("public/cities/" + city + "/v3/index.json"));
  std::vector<flags::FlagPole> poles;
  for (const std::string& n : names) {
    const std::string f = "public/flags/" + n + ".json";
    if (!std::ifstream(f)) continue;
    const std::string text = readFile(f);
    size_t k = text.find_first_not_of(" \t\r\n");
    if (k == std::string::npos || text[k] != '[') continue;
    for (auto& p : flags::parsePoles(Json::parse(text))) poles.push_back(std::move(p));
  }
  const Projection pr({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const std::vector<flags::Placed> placed = flags::place(poles, pr);
  const double T = index["tile"].n;
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/flags-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tiles = 0, bad = 0, nPoles = 0, tris = 0, nFlags = 0, nStreamers = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    const auto [txd, tzd] = keyTile(k);
    const flags::Rect4 rect{txd * T, tzd * T, (txd + 1) * T, (tzd + 1) * T};
    const flags::Result r = flags::buildFlags(placed, rect, HEIGHT);
    tiles++;
    checks += 5;
    if (g["poles"].n != (double)r.nPoles) fail(k, "poles", "pole count");
    if (g["nv"].n != (double)r.posts.vertexCount() || g["ni"].n != (double)r.posts.indices.size()) fail(k, "posts counts", "nv/ni");
    if (g["cv"].n != (double)r.cloth.vertexCount() || g["ci"].n != (double)r.cloth.indices.size()) fail(k, "cloth counts", "cv/ci");
    if (std::string d = jsonDiff(g["sums"], sumsOf(r.posts), 1e-9); !d.empty()) fail(k, "posts sums", d);
    if (std::string d = jsonDiff(g["csums"], sumsOf(r.cloth), 1e-9); !d.empty()) fail(k, "cloth sums", d);
    checks++;
    if (r.sway.size() != r.cloth.vertexCount()) fail(k, "sway", "one per cloth vertex");
    if (g.has("posts")) { checks += 2; if (std::string d = jsonDiff(g["posts"], fullOf(r.posts)); !d.empty()) fail(k, "posts mesh", d); if (std::string d = jsonDiff(g["cloth"], fullOf(r.cloth)); !d.empty()) fail(k, "cloth mesh", d); }
    nPoles += r.nPoles; nFlags += r.nFlags; nStreamers += r.nStreamers; tris += (long)(r.posts.indices.size() + r.cloth.indices.size()) / 3;
  }
  std::printf("flags %s: %ld tiles, %ld checks, %ld failed (%ld poles, %ld flags, %ld streamers, %ld triangles)\n", city.c_str(), tiles, checks, bad, nPoles, nFlags, nStreamers, tris);
  return bad || checks == 0 ? 1 : 0;
}
