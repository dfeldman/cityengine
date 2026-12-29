// landmarks_test: every landmark builder of the old recording, built by name on three plain footprints (the way of `world_snap builders`), against
// port/tests/golden/landmarks.txt: one line "name hash". The hash is of everything lmk::build hands over, numbers to 1 mm.
//   REMAKE=1 ONLY='landmarks_test' bash port/tools/check.sh      after a wanted change; a new builder: add a line "name 0" first.
// (The old test compared 7 GB of the old game's meshes, too large for git. Its checks of the single primitives went with it: they show here
// through the builders that use them.)
#include <sys/resource.h>
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "../godot/src/landmarks_port.cpp"

namespace {
constexpr double STEP = 1e-3, OFF_TIE = 0.3183;
constexpr int SHOWN_MOST = 12;

struct Hash {
  uint32_t h = 2166136261u;
  void word(uint64_t v) { for (int b = 0; b < 8; b++) h = (h ^ (uint32_t)((v >> (b * 8)) & 255)) * 16777619u; }
  void num(double v) { word((uint64_t)(!std::isfinite(v) ? INT64_MIN : (int64_t)std::floor(v / STEP + OFF_TIE))); }
  void nums(const std::vector<double>& v) { word(v.size()); for (double x : v) num(x); }
  void ints(const std::vector<uint32_t>& v) { word(v.size()); for (uint32_t x : v) word(x); }
  void text(const std::string& s) { word(s.size()); for (unsigned char c : s) word(c); }
  void put(const lmk::Output& o) {
    nums(o.positions), nums(o.normals), nums(o.uvs), nums(o.colors), ints(o.indices), nums(o.under), nums(o.clocks), nums(o.fine);
    for (double v : {o.cx, o.cz, o.y, o.rotation, o.modelH}) num(v);
    word(o.signs.size()); for (const auto& s : o.signs) { text(s.type), text(s.text); for (double v : {s.h, s.x, s.y, s.z, s.heading, s.w}) num(v); }
    word(o.rotors.size()); for (const auto& r : o.rotors) { nums(r.positions), ints(r.indices); for (double v : r.pivot) num(v); num(r.rpm); }
    word(o.decks.size()); for (const auto& d : o.decks) { nums(d.ring), num(d.y); }
    word(o.water.size()); for (const auto& w : o.water) { word(w.kind), nums(w.ring); for (int i = 0; i < 3; i++) num(w.at[i]), num(w.v[i]), num(w.a[i]), num(w.b[i]); }
    word(o.plants.size()); for (const auto& p : o.plants) { text(p.species), num(p.x), num(p.z), num(p.h); }
    word(o.grounds.size()); for (const auto& g : o.grounds) nums(g);
    word(o.shopPanes.size());
  }
};
}  // namespace

int main() {
  // Something here takes whatever memory there is (12 GB, killed, on the builder) and gives the same hashes
  // with 1.2 GB: not found yet, so the run is held. (macOS ignores the limit.)
  const rlimit lim{3000000000ull, 3000000000ull};
  setrlimit(RLIMIT_AS, &lim);
  const char* path = "port/tests/golden/landmarks.txt";
  const std::vector<std::vector<double>> RINGS = {
      {-15, -10, 15, -10, 15, 10, -15, 10},                         // a plain block
      {-30, -20, 34, -26, 30, 6, 4, 9, 6, 28, -26, 24},             // an L, askew
      {-9, -7, -2, -10, 6, -9, 11, -3, 9, 6, 2, 10, -6, 8, -11, 1}  // eight-sided
  };
  const double HEIGHTS[] = {24, 95, 9};
  std::ifstream in(path);
  std::vector<std::pair<std::string, std::string>> want;
  for (std::string name, h; in >> name >> h;) want.push_back({name, h});
  int failed = 0;
  size_t tris = 0;
  for (auto& [name, held] : want) {
    Hash h;
    for (size_t k = 0; k < RINGS.size(); k++) {
      lmk::Input i;
      i.proc = name, i.hasRing = true, i.ring = RINGS[k], i.buildingHeight = HEIGHTS[k];
      lmk::Output o;
      const bool ok = lmk::build(i, [](double x, double z) { return 5 + .02 * x - .01 * z; }, o);
      h.word(ok), h.put(o);
      tris += o.indices.size() / 3;
    }
    char b[16];
    std::snprintf(b, sizeof b, "%08x", h.h);
    if (geo::remaking()) held = b;
    else if (held != b) { if (failed++ < SHOWN_MOST || std::getenv("ALL")) std::printf("  FAIL %s: want %s got %s\n", name.c_str(), held.c_str(), b); }
  }
  if (geo::remaking()) { std::ofstream out(path); for (const auto& [name, h] : want) out << name << ' ' << h << '\n'; }
  std::printf("landmarks: %zu builders, %d failed (%zu triangles)\n", want.size(), failed, tris);
  return failed || want.size() < 3000 ? 1 : 0;
}
