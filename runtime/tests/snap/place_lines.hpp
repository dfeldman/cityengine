// snap/place_lines.hpp — where the game places a city's landmarks (tests/world_snap.cpp; tools/landmarks-left.py and runtime/golden/places.ts read it).
//   world_snap places CITY [BUILDINGS]   one line an entry of the manifest, tab-separated:
//     placed  builder name x z heading half-width half-depth       (heading: degrees, of the model's own +z)
//     waiting builder name                                        (no building or tile it waits for ever came: it is NEVER DRAWN)
//     BUILDINGS: a file to write the map's buildings the entries name to, a tile a line, for the TypeScript to place the same entries on
//   world_snap built CITY                the same, each placed one also built on its own ground: + triangles, waters, signs, boats
#pragma once
#include <fstream>
#include <set>
#include <string>
#include <vector>
#include "../../geo/harbour.hpp"

namespace snap {

inline std::string buildingJson(const geo::PackedBuilding& b) {
  char n[64];
  const auto num = [&](double v) { std::snprintf(n, sizeof n, "%.17g", v); return std::string(n); };
  const auto flat = [&](const geo::Flat& f) { std::string s = "["; for (size_t i = 0; i < f.size(); i++) s += (i ? "," : "") + num(f[i]); return s + "]"; };
  std::string s = "{\"id\":" + num(b.id) + ",\"ring\":" + flat(b.ring);
  if (b.height) s += ",\"height\":" + num(*b.height);
  if (b.minHeight) s += ",\"minHeight\":" + num(*b.minHeight);
  if (b.partOf) s += ",\"partOf\":" + num(*b.partOf);
  if (!b.holes.empty()) { s += ",\"holes\":["; for (size_t i = 0; i < b.holes.size(); i++) s += (i ? "," : "") + flat(b.holes[i]); s += "]"; }
  return s + "}";
}

inline size_t moorings() { std::lock_guard<std::mutex> l(geo::harbour::MU); size_t n = 0; for (const auto& f : geo::harbour::FRESH) n += f.second.size(); return n; }

/** `m`: the game's worker, idle, with no tile read yet; `tiles`: every tile of the city; `read`: one of them, if it is there */
template <class Worker, class Read>
void places(Worker& m, const std::vector<std::pair<int, int>>& tiles, const Read& read, bool build, const char* buildings) {
  auto& G = m.ground;
  G.midRing = 0;
  std::set<double> named;
  for (const auto& [id, ord] : G.ownedBy) named.insert(id);
  for (const auto& q : G.pendingLm) if (q.e.has("on")) { geo::Json o; o.type = geo::Json::Obj; o.o.push_back({"osm", q.e["on"]}); for (double id : geo::lm::packedIds(o)) named.insert(id); }
  std::ofstream out; if (buildings) out.open(buildings);
  const auto exists = [&](int x, int z) { return m.avail.count({x, z}) > 0; };
  for (const auto& k : tiles) read(k, [&](const auto& lt) {
    G.city->terrain->addTile(lt.tx, lt.ty, lt.t.terrain);
    std::vector<std::string> re;
    G.lmAddTile(lt.t, exists, re);
    if (!buildings) return;
    std::string s;
    for (const auto* l : {&lt.t.buildings, &lt.t.claimedBuildings}) for (const auto& b : *l) if (named.count(b.id) || (b.partOf && named.count(*b.partOf))) s += (s.empty() ? "" : ",") + buildingJson(b);
    out << "{\"key\":\"" << k.first << "," << k.second << "\",\"buildings\":[" << s << "]}\n";
  });
  G.settle();
  const auto hAt = [&](double x, double z) { return G.city->terrain->heightAt(x, z); };
  for (const auto& q : G.pendingLm) std::printf("waiting\t%s\t%s\n", q.e["procedural"].s.c_str(), q.e["name"].s.c_str());
  for (auto& L : G.lms) {
    double x, y, z, turn, hx = L.in.sx / 2, hz = L.in.sz / 2;
    lmk::host(L.in, hAt, x, y, z, turn);
    if (L.in.hasRing) {
      double lo[2] = {1e18, 1e18}, hi[2] = {-1e18, -1e18};
      for (size_t i = 0; i + 1 < L.in.ring.size(); i += 2) {
        const double p[2] = {L.in.ring[i] * std::cos(turn) - L.in.ring[i + 1] * std::sin(turn), L.in.ring[i] * std::sin(turn) + L.in.ring[i + 1] * std::cos(turn)};
        for (int a = 0; a < 2; a++) lo[a] = std::min(lo[a], p[a]), hi[a] = std::max(hi[a], p[a]);
      }
      hx = (hi[0] - lo[0]) / 2, hz = (hi[1] - lo[1]) / 2;
    }
    std::printf("placed\t%s\t%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f", L.in.proc.c_str(), L.name.c_str(), x, z, turn * 180 / M_PI, hx, hz);
    if (build) {
      lmk::Output o;
      const size_t moored = moorings();
      G.ownRoads();
      try { if (!G.statues.replaces(L.name)) lmk::build(L.in, hAt, o); else o.indices.assign(3, 0); } catch (const std::exception& e) { std::fprintf(stderr, "%s: %s\n", L.name.c_str(), e.what()); }
      std::printf("\t%zu\t%zu\t%zu\t%zu", o.indices.size() / 3 + (o.close ? o.close->indices.size() / 3 : 0), o.water.size(), o.signs.size(), moorings() - moored);
    }
    std::printf("\n");
  }
}

}  // namespace snap
