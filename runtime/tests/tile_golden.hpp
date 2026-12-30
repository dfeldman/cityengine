// Shared by the tile tests (city_ground, city_roads, city_bridges, city_street, lampglow, and layers_test.hpp: quays, bridge_structures, stairs):
// the meshes of a tile against a small record in runtime/tests/golden, and what must be true of any mesh.
// The file: {"order":["tile cfg",...]} (what the test builds, in this sequence), then one record per tile, cfg and KIND of mesh
// {"at":"tile cfg kind","n":meshes,"nv":vertices,"ni":indices,"h":"P N U C I"}: a hash per stream of numbers rounded to STEP.
// Remake: REMAKE=1 ONLY='city_roads_test' bash runtime/tools/check.sh (it freezes what is there today: look at the tiles first).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "city_state.hpp"
#include "compare.hpp"
#include "tile_build.hpp"

namespace tg {
using namespace geo;

constexpr double STEP = 1e-4;     // m, and the same step for normals and colours
constexpr double OFF_TIE = 0.3183;  // map numbers end in round decimals: no value may lie halfway between two steps
constexpr double NORMAL_LEAST = 0.5, NORMAL_MOST = 1.5;  // a normal need not be of length 1: a court's net has 1.41, one stair in San Francisco 1.11
constexpr double LOOSE_MOST = 0.01, LOOSE_LEAST = 12;  // of the vertices or indices; and so many in any case
constexpr int SHOWN_MOST = 12;    // lines of failures (ALL=1: every one)

using GKey = std::pair<std::string, std::string>;  // tile, cfg
struct Stat { int tilesOk = 0, tiles = 0, meshes = 0; };

/** what is wrong with a mesh whatever it shows: "" when it can be drawn and lit */
inline std::string unsound(const MeshBuilder& m) {
  const size_t nv = m.positions.size() / 3;
  if (!nv && m.indices.empty()) return "";   // (nothing to draw does no harm: the walks of a tile that has none)
  if (m.positions.size() != nv * 3 || (!m.normals.empty() && m.normals.size() != nv * 3) || (!m.uvs.empty() && m.uvs.size() != nv * 2) || m.colors.size() != nv * 4 || m.indices.size() % 3) return "stream lengths";
  for (const auto* s : {&m.positions, &m.normals, &m.uvs, &m.colors}) for (double v : *s) if (!std::isfinite(v)) return "not a number";
  for (uint32_t i : m.indices) if (i >= nv) return "index past the end";
  for (size_t v = 0; v < m.normals.size() / 3; v++) { const double l = std::hypot(m.normals[v * 3], m.normals[v * 3 + 1], m.normals[v * 3 + 2]); if (l < NORMAL_LEAST || l > NORMAL_MOST) return "normal " + std::to_string(v) + " of length " + std::to_string(l); }
  return "";
}

/** the kind of a mesh: its name without tile and number ("ground:occluder:road:-1,2:7" -> "ground:occluder:road") */
inline std::string kindOf(const std::string& name) {
  size_t end = 0;
  for (size_t i = 0; i <= name.size(); i++) {
    if (i < name.size() && name[i] != ':') continue;
    const size_t from = end ? end + 1 : 0;
    if (from < name.size() && (std::isdigit((unsigned char)name[from]) || name[from] == '-')) break;
    end = i;
  }
  return name.substr(0, end);
}

/** all meshes of one kind in one tile, in the order they were made */
struct Sum {
  int n = 0; size_t nv = 0, ni = 0;
  uint32_t h[5] = {2166136261u, 2166136261u, 2166136261u, 2166136261u, 2166136261u};
  void word(int s, int64_t v) { for (int b = 0; b < 8; b++) h[s] = (h[s] ^ (uint32_t)((v >> (b * 8)) & 255)) * 16777619u; }
  void text(const std::string& t) { for (char c : t) word(4, c); }
  void add(const TileMesh& m) {
    n++; nv += m.b.positions.size() / 3; ni += m.b.indices.size();
    text(m.mat); word(4, m.group);
    const std::vector<double>* streams[4] = {&m.b.positions, &m.b.normals, &m.b.uvs, &m.b.colors};
    for (int s = 0; s < 4; s++) for (double v : *streams[s]) word(s, std::isfinite(v) ? (int64_t)std::floor(v / STEP + OFF_TIE) : INT64_MIN);
    for (uint32_t i : m.b.indices) word(4, i);
  }
  std::string hash() const { char b[64]; std::snprintf(b, sizeof b, "%08x %08x %08x %08x %08x", h[0], h[1], h[2], h[3], h[4]); return b; }
};

class Tiles {
 public:
  std::vector<GKey> order;
  bool loose = false;   // the records come from another kind of machine, and this test's cuts fall otherwise there: only counts, to LOOSE_MOST

  explicit Tiles(const std::string& path) : path_(path) {
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
      const Json j = Json::parse(line);
      if (j.has("order")) { for (const Json& k : j["order"].a) { const size_t at = k.s.find(' '); order.push_back({k.s.substr(0, at), k.s.substr(at + 1)}); } orderLine_ = line; }
      else want_[j["at"].s] = j;
    }
    if (want_.empty() && !remaking()) { std::printf("FAIL no golden in %s\n", path.c_str()); bad_++; }
  }
  ~Tiles() {
    if (!remaking()) return;
    std::ofstream o(path_);
    if (!orderLine_.empty()) o << orderLine_ << "\n";
    for (const std::string& l : made_) o << l << "\n";
  }

  /** the meshes of one tile whose name `owns` */
  bool compare(const std::string& tile, const std::string& cfg, const std::vector<TileMesh>& got, const std::function<bool(const std::string&)>& owns, Stat& st) {
    std::map<std::string, Sum> sums;
    bool ok = true;
    for (const TileMesh& m : got) {
      if (!owns(m.name)) continue;
      sums[kindOf(m.name)].add(m); st.meshes++;
      if (const std::string u = unsound(m.b); !u.empty()) { ok = false; say(tile + " " + cfg + " " + m.name + ": unsound: " + u); }
    }
    for (const auto& kv : sums) {
      Json r = Json::object();
      r.set("n", (double)kv.second.n); r.set("nv", (double)kv.second.nv); r.set("ni", (double)kv.second.ni); r.set("h", kv.second.hash());
      ok = record(tile + " " + cfg + " " + kv.first, r) && ok;
    }
    st.tiles++; st.tilesOk += ok;
    return ok;
  }
  /** anything else a tile gives, held as a digest */
  bool value(const std::string& tile, const std::string& what, const Json& v) { Json r = Json::object(); r.set("v", digest(v)); return record(tile + " " + what, r); }
  /** 0 when all was as recorded and every record was met */
  int close() {
    if (!remaking() && !std::getenv("TILE")) for (const auto& kv : want_) if (!met_.count(kv.first)) say(kv.first + ": in the golden, not built now");
    return bad_ ? 1 : 0;
  }

 private:
  bool record(const std::string& at, const Json& r) {
    if (remaking()) { Json l = Json::object(); l.set("at", at); for (const auto& kv : r.o) l.set(kv.first, kv.second); made_.push_back(l.dump()); return true; }
    met_.insert(at);
    const auto it = want_.find(at);
    std::string why = it == want_.end() ? "not in the golden" : "";
    if (why.empty()) for (const auto& kv : r.o) if (loose && near(it->second[kv.first], kv.second)) continue; else if (const std::string a = it->second[kv.first].dump(), b = kv.second.dump(); a != b) why += " " + kv.first + " want " + a + " got " + b;
    if (!why.empty()) say(at + ": " + why);
    return why.empty();
  }
  static bool near(const Json& a, const Json& b) { return a.type != Json::Num || std::fabs(a.n - b.n) <= std::max(LOOSE_LEAST, LOOSE_MOST * a.n); }
  void say(const std::string& line) { if (bad_++ < SHOWN_MOST || std::getenv("ALL")) std::printf("  MISMATCH %s\n", line.c_str()); }

  std::string path_, orderLine_;
  std::map<std::string, Json> want_;
  std::set<std::string> met_;
  std::vector<std::string> made_;
  int bad_ = 0;
};

inline const std::vector<std::string>& SECTIONS() { static const std::vector<std::string> s = {"roads", "walks", "areas", "water", "furniture", "buildings", "bridges", "courts"}; return s; }
inline std::set<std::string> offFor(const std::string& cfg) {
  std::set<std::string> off;
  if (cfg == "all") return off;
  for (const std::string& s : SECTIONS()) if (cfg != "only-" + s) off.insert(s);
  return off;
}

inline void report(const char* section, const Stat& st) { std::printf("%-12s tiles %d/%d  meshes %d\n", section, st.tilesOk, st.tiles, st.meshes); }

}  // namespace tg
