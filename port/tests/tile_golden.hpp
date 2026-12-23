// Shared by the tile-section tests (city_ground_test, city_roads_test): the golden of golden/tiles-sections.mjs, the per-section comparison
// and the first differing stream index from a full dump (`node port/golden/tiles-sections.mjs city=<c> cfgs=all full=tx,tz out=<file>`).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "city_state.hpp"
#include "tile_build.hpp"

namespace tg {
using namespace geo;

struct GRec { std::string name, mat; int group = 0, i = 0; size_t nv = 0, ni = 0; uint32_t h[5] = {0, 0, 0, 0, 0}; Json full; };
using GKey = std::pair<std::string, std::string>;  // tile, cfg

inline uint32_t hex(const std::string& s) { return (uint32_t)std::strtoul(s.c_str(), nullptr, 16); }

inline std::map<GKey, std::vector<GRec>> loadGolden(const std::string& path, const std::set<std::string>& cfgs, const std::string& cityId, bool wantFull = false, std::vector<GKey>* order = nullptr) {
  std::map<GKey, std::vector<GRec>> g;
  std::ifstream f(path);
  std::string line;
  while (std::getline(f, line)) {
    if (line.compare(0, 16, "{\"sec\":\"mesh\",\"t") != 0 && !(wantFull && line.compare(0, 16, "{\"sec\":\"full\",\"t") == 0)) continue;
    if (!wantFull && line.find("\"full\"") != std::string::npos && line.find("\"full\":{") != std::string::npos) continue;
    const Json j = Json::parse(line);
    const std::string cfg = j["cfg"].s;
    if (!cfgs.empty() && !cfgs.count(cfg)) continue;
    GRec r;
    r.name = j["name"].s; r.mat = j["mat"].type == Json::Str ? j["mat"].s : ""; r.group = (int)j["group"].n; r.i = (int)j["i"].n;
    r.nv = (size_t)j["nv"].n; r.ni = (size_t)j["ni"].n;
    r.h[0] = hex(j["hP"].s); r.h[1] = hex(j["hN"].s); r.h[2] = hex(j["hU"].s); r.h[3] = hex(j["hC"].s); r.h[4] = hex(j["hI"].s);
    if (j.has("full")) r.full = j["full"];
    { auto& v = g[{j["tile"].s, cfg}]; if (v.empty() && order) order->push_back({j["tile"].s, cfg}); v.push_back(std::move(r)); }
  }
  return g;
}

// MESHES THE PORT DRAWS OTHERWISE ON PURPOSE: name prefix -> why. One that is not the old game's to the bit must then be there with its group and material and be SOUND (below);
// everything else of the tile is still held to the golden. TS=1 in the environment: the golden alone.
inline std::map<std::string, std::string>& changed() { static std::map<std::string, std::string> m; return m; }
inline int& byRule() { static int n = 0; return n; }
/** what is wrong with a mesh whatever it shows: "" when it can be drawn and lit */
inline std::string unsound(const MeshBuilder& m) {
  const size_t nv = m.positions.size() / 3;
  if (!nv || m.indices.empty()) return "empty";
  if (m.positions.size() != nv * 3 || m.normals.size() != nv * 3 || m.uvs.size() != nv * 2 || m.colors.size() != nv * 4 || m.indices.size() % 3) return "stream lengths";
  for (const auto* s : {&m.positions, &m.normals, &m.uvs, &m.colors}) for (double v : *s) if (!std::isfinite(v)) return "not a number";
  for (uint32_t i : m.indices) if (i >= nv) return "index past the end";
  for (size_t v = 0; v < nv; v++) { const double l = std::hypot(m.normals[v * 3], m.normals[v * 3 + 1], m.normals[v * 3 + 2]); if (l < 0.9 || l > 1.1) return "normal " + std::to_string(v) + " of length " + std::to_string(l); }
  return "";
}

struct Stat { int tilesOk = 0, tiles = 0, meshesOk = 0, meshes = 0, extra = 0; };

// first differing element of a stream against a full dump, as text
inline std::string firstDiff(const GRec& want, const MeshBuilder& got) {
  if (want.full.type != Json::Obj) return "";
  const char* names[5] = {"P", "N", "U", "C", "I"};
  const std::vector<double>* ds[4] = {&got.positions, &got.normals, &got.uvs, &got.colors};
  std::string out;
  for (int s = 0; s < 4; s++) {
    const Json& w = want.full[names[s]];
    const size_t n = std::min(w.a.size(), ds[s]->size());
    size_t at = n;
    for (size_t q = 0; q < n; q++) if ((float)(*ds[s])[q] != (float)w.a[q].n && !(std::isnan((float)(*ds[s])[q]) && std::isnan(w.a[q].n))) { at = q; break; }
    if (at < n) { char b[200]; std::snprintf(b, sizeof b, " %s[%zu] want %.9g got %.9g;", names[s], at, w.a[at].n, (double)(float)(*ds[s])[at]); out += b; }
    else if (w.a.size() != ds[s]->size()) { char b[100]; std::snprintf(b, sizeof b, " %s len want %zu got %zu;", names[s], w.a.size(), ds[s]->size()); out += b; }
  }
  const Json& wi = want.full["I"];
  size_t at = std::min(wi.a.size(), got.indices.size()), n = at;
  for (size_t q = 0; q < n; q++) if ((double)got.indices[q] != wi.a[q].n) { at = q; break; }
  if (at < n) { char b[100]; std::snprintf(b, sizeof b, " I[%zu] want %.0f got %u;", at, wi.a[at].n, got.indices[at]); out += b; }
  else if (wi.a.size() != got.indices.size()) { char b[100]; std::snprintf(b, sizeof b, " I len want %zu got %zu;", wi.a.size(), got.indices.size()); out += b; }
  return out;
}

// compare one tile's meshes whose name `owns` against the golden; returns true when every owned mesh matches (set equal)
inline bool compareTile(const std::string& tile, const std::vector<GRec>& want, const std::vector<TileMesh>& got, const std::function<bool(const std::string&)>& owns,
                        Stat& st, int& shown, const std::string& section, const std::map<std::string, GRec>* fulls = nullptr) {
  bool ok = true;
  // (names repeat within a tile: each is keyed by name and its occurrence number)
  std::map<std::string, const TileMesh*> byName;
  { std::map<std::string, int> seen; for (const TileMesh& m : got) if (owns(m.name)) byName[m.name + "#" + std::to_string(seen[m.name]++)] = &m; }
  std::set<std::string> wanted;
  std::map<std::string, int> wseen;
  for (const GRec& w : want) {
    if (!owns(w.name)) continue;
    const std::string wkey = w.name + "#" + std::to_string(wseen[w.name]++);
    wanted.insert(wkey);
    st.meshes++;
    auto it = byName.find(wkey);
    std::string why;
    if (it == byName.end()) why = "missing";
    else {
      const TileMesh& m = *it->second;
      const MeshHash h = hashMesh(m.b);
      const uint32_t gh[5] = {h.hP, h.hN, h.hU, h.hC, h.hI};
      const char* sn[5] = {"P", "N", "U", "C", "I"};
      if (m.group != w.group) why += " group";
      if (m.mat != w.mat) why += " mat(" + m.mat + " vs " + w.mat + ")";
      if (h.nv != w.nv) why += " nv(" + std::to_string(h.nv) + " vs " + std::to_string(w.nv) + ")";
      if (h.ni != w.ni) why += " ni(" + std::to_string(h.ni) + " vs " + std::to_string(w.ni) + ")";
      for (int s = 0; s < 5; s++) if (gh[s] != w.h[s]) { why += std::string(" h") + sn[s]; }
      if (!why.empty() && m.group == w.group && m.mat == w.mat && !std::getenv("TS")) for (const auto& c : changed()) if (w.name.rfind(c.first, 0) == 0) { const std::string u = unsound(m.b); if (u.empty()) { why = ""; byRule()++; } else why += " | unsound: " + u; break; }
      if (!why.empty() && fulls) { auto f = fulls->find(w.name); if (f != fulls->end()) why += " |" + firstDiff(f->second, m.b); }
    }
    if (why.empty()) st.meshesOk++;
    else { ok = false; if (shown++ < (std::getenv("ALL") ? 100000 : 12)) std::printf("  MISMATCH %s %s %s:%s\n", section.c_str(), tile.c_str(), w.name.c_str(), why.c_str()); }
  }
  for (auto& kv : byName) if (!wanted.count(kv.first)) { ok = false; st.extra++; if (shown++ < (std::getenv("ALL") ? 100000 : 12)) std::printf("  EXTRA %s %s %s\n", section.c_str(), tile.c_str(), kv.first.c_str()); }
  st.tiles++;
  if (ok) st.tilesOk++;
  return ok;
}

inline const std::vector<std::string>& SECTIONS() { static const std::vector<std::string> s = {"roads", "walks", "areas", "water", "furniture", "buildings", "bridges", "courts"}; return s; }
inline std::set<std::string> offFor(const std::string& cfg) {
  std::set<std::string> off;
  if (cfg == "all") return off;
  for (const std::string& s : SECTIONS()) if (cfg != "only-" + s) off.insert(s);
  return off;
}

inline void report(const char* section, const Stat& st) {
  std::printf("%-12s tiles %d/%d  meshes %d/%d  extra %d\n", section, st.tilesOk, st.tiles, st.meshesOk, st.meshes, st.extra);
  if (byRule()) std::printf("(%d so far not the golden's to the bit but changed on purpose, and sound)\n", byRule());
}

}  // namespace tg
