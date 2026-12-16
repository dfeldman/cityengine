// map_graph.hpp — the MAP graph the traffic, crowd and signals run on (game.ts:681 `graph`, filled by game.ts:866 `addEdges(graph, mapEdges(ready.edges ...))` as each
// full tile arrives), replacing the ride-graph stand-in the sim goldens used. mapEdges = city/ridefile.ts:17, addEdges = city/graph.ts:114.
// mapGraph(tiles) builds it at once from every tile (the goldens); the game streams it: addTileEdges as each full tile arrives, and MapGraphFiler's
// fileTileEdges / unfileTileEdges / prune (game.ts:705-750, MAP-MEMORY.md "the map graph forgets") take a street out once no kept tile files it and no car
// or walker is on it. The edge and node lists are deques (graph.hpp), so growing never moves an edge the sims point at; a pruned edge is a tombstone.
#pragma once
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include "../city_state.hpp"
#include "../ride/graph.hpp"
#include "../tile.hpp"

namespace geo {
namespace game {

// ridefile.ts:17 mapEdges for one packed edge (`terrain` is unused by isRaised, package.ts:521)
inline ride::RideEdge mapEdge(const PackedEdge& e) {
  ride::RideEdge r;
  r.id = e.id; r.a = e.a; r.b = e.b;
  for (size_t i = 0; i + 1 < e.points.size(); i += 2) r.points.push_back({e.points[i], e.points[i + 1]});
  double len = 0;  // graph.ts:206 lengthOf
  for (size_t i = 1; i < r.points.size(); i++) len += jsHypot({r.points[i].x - r.points[i - 1].x, r.points[i].z - r.points[i - 1].z});
  r.length = len;
  r.surface = e.surface; r.width = e.width; r.walk = e.walk;
  if (e.name) r.name = *e.name;
  r.foot = e.foot; r.crossing = e.crossing; r.kind = e.kind;
  if (e.service) r.service = *e.service;
  r.oneway = e.oneway; r.layer = e.layer; r.bridge = e.bridge; r.tunnel = e.tunnel; r.passage = e.passage; r.bore = e.bore;
  r.authored = e.authored; r.park = e.park; r.onModel = e.onModel;  // ridefile.ts:28 `...(e.onModel ? { onModel: true } : {})` (set by ride/model_walks.hpp liftPackedWalks as the tile loads)
  r.raised = isRaised(e) || e.bore;  // `(onSurface(e) && isRaised(e, terrain)) || e.bore`
  if (e.heights) { r.hasHeights = true; r.heights = *e.heights; }
  return r;
}

// game.ts:866 mapEdges(ready.edges.filter(!graph.edges.has)) + graph.ts:114 addEdges for one tile: an edge already in is skipped (an edge is filed whole in every
// tile it crosses). Returns how many edges were added.
inline size_t addTileEdges(ride::RideGraph& g, const TileData& t) {
  size_t added = 0;
  for (const PackedEdge& pe : t.edges) {
    if (g.edgeIdx.count((ride::Id)pe.id)) continue;
    ride::RideEdge e = mapEdge(pe);
    size_t slot = g.edgeList.size();
    if (!g.freeEdges.empty()) { slot = g.freeEdges.back(); g.freeEdges.pop_back(); g.edgeList[slot] = std::move(e); g.refilled.push_back(slot); }  // a pruned slot again
    else g.edgeList.push_back(std::move(e));
    g.edgeIdx[g.edgeList[slot].id] = slot;
    g.version++;
    added++;
    const ride::RideEdge& s = g.edgeList[slot];
    const geo::Point ends[2] = {s.points.front(), s.points.back()};
    const ride::Id ids[2] = {s.a, s.b};
    for (int k = 0; k < 2; k++) {
      auto it = g.nodeIdx.find(ids[k]);
      if (it == g.nodeIdx.end()) {
        ride::Node n; n.id = ids[k]; n.at = ends[k];
        size_t ns = g.nodeList.size();
        if (!g.freeNodes.empty()) { ns = g.freeNodes.back(); g.freeNodes.pop_back(); g.nodeList[ns] = n; } else g.nodeList.push_back(n);
        it = g.nodeIdx.emplace(ids[k], ns).first;
      }
      auto& list = g.nodeList[it->second].edges;
      if (std::find(list.begin(), list.end(), s.id) == list.end()) list.push_back(s.id);
    }
  }
  return added;
}
// graph.ts:114 addEdges over the tiles in order
inline ride::RideGraph mapGraph(const std::vector<TileData>& tiles) {
  ride::RideGraph g;
  for (const TileData& t : tiles) addTileEdges(g, t);
  return g;
}

// game.ts:705-750 THE MAP GRAPH FORGETS: each edge counts the kept full tiles that file it; when the last is dropped it is an orphan, and prune() takes orphans
// out, never one a car or a walker is on (that waits for the next drop)
struct MapGraphFiler {
  std::unordered_map<std::string, std::vector<ride::Id>> tileEdgeIds;
  std::unordered_map<ride::Id, int> edgeRefs;
  std::vector<ride::Id> orphanList;  // (a JS Set: insertion order, no repeats)
  std::unordered_set<ride::Id> orphans;
  long pruned = 0;
  void fileTileEdges(const std::string& k, const std::vector<PackedEdge>& edges) {  // game.ts:714
    if (tileEdgeIds.count(k)) return;
    std::vector<ride::Id>& ids = tileEdgeIds[k];
    for (const PackedEdge& e : edges) ids.push_back((ride::Id)e.id);
    for (ride::Id id : ids) { edgeRefs[id]++; if (orphans.erase(id)) orphanList.erase(std::find(orphanList.begin(), orphanList.end(), id)); }
  }
  void unfileTileEdges(const std::string& k) {  // game.ts:720
    auto it = tileEdgeIds.find(k);
    if (it == tileEdgeIds.end()) return;
    const std::vector<ride::Id> ids = std::move(it->second);
    tileEdgeIds.erase(it);
    for (ride::Id id : ids) {
      auto r = edgeRefs.find(id);
      const int n = (r == edgeRefs.end() ? 1 : r->second) - 1;
      if (n > 0) { r->second = n; continue; }
      if (r != edgeRefs.end()) edgeRefs.erase(r);
      if (orphans.insert(id).second) orphanList.push_back(id);
    }
  }
  /** game.ts:733 pruneMapGraph. `busy`: the edges a car or walker is on. `before(ids)` runs before the pruned edges are tombstoned (a sim drops its pointers to them).
   *  Returns the ids taken out. */
  std::vector<ride::Id> prune(ride::RideGraph& g, const std::unordered_set<ride::Id>& busy, const std::function<void(const std::unordered_set<ride::Id>&)>& before = nullptr) {
    std::vector<ride::Id> out;
    if (orphanList.empty()) return out;
    std::vector<ride::Id> keep;
    for (ride::Id id : orphanList) {
      if (busy.count(id)) { keep.push_back(id); continue; }
      orphans.erase(id);
      if (g.edgeIdx.count(id)) out.push_back(id);
    }
    orphanList = std::move(keep);
    if (out.empty()) return out;
    const std::unordered_set<ride::Id> gone(out.begin(), out.end());
    if (before) before(gone);
    for (ride::Id id : out) {
      auto it = g.edgeIdx.find(id);
      const size_t slot = it->second;
      ride::RideEdge& e = g.edgeList[slot];
      g.edgeIdx.erase(it);
      g.version++;
      pruned++;
      for (ride::Id nid : {e.a, e.b}) {
        auto ni = g.nodeIdx.find(nid);
        if (ni == g.nodeIdx.end()) continue;
        ride::Node& n = g.nodeList[ni->second];
        auto f = std::find(n.edges.begin(), n.edges.end(), id);
        if (f != n.edges.end()) n.edges.erase(f);
        if (n.edges.empty()) { g.freeNodes.push_back(ni->second); g.nodeIdx.erase(ni); n = ride::Node(); }  // (a tombstone slot, taken again by a later node)
      }
      e = ride::RideEdge();  // tombstone: id 0, no points (memory back); the slot is taken again by a later edge
      g.freeEdges.push_back(slot);
    }
    return out;
  }
};

}  // namespace game
}  // namespace geo
