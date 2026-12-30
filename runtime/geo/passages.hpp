// passages.hpp — src/render/passages.ts, the geometry-free part: archSize and passageArches (the arches a passage cuts in a building's
// walls). The Babylon layer (passagesLayer, buildPassages) is not ported. `// passages.ts:<line>` marks where each piece starts.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "buildings.hpp"
#include "jsnum.hpp"
#include "package.hpp"

namespace geo {

// passages.ts:38
struct ArchSize { double half = 0, top = 0; };

// passages.ts:46 (an edge as archSize reads it: width, foot, name?)
struct PassageEdge { Flat points; double width = 0; bool foot = false; std::optional<std::string> name; };

// passages.ts:38 GRAND_GATES
inline const std::map<std::string, ArchSize>& GRAND_GATES() {
  static const std::map<std::string, ArchSize> m = {{"Place du Carrousel", {3.6, 9.2}}};
  return m;
}

// passages.ts:41 A passage's half-width and arch height, shared by the vault here and the hole the building cuts.
inline ArchSize archSize(const PassageEdge& e, double buildingTop) {
  // (the great gates of a palace: by name, no rule tells a palace's gate from a block's)
  if (e.name && !e.name->empty()) {
    auto it = GRAND_GATES().find(*e.name);
    if (it != GRAND_GATES().end() && !e.foot && buildingTop > it->second.top + 5) return it->second;
  }
  // (a whole STREET under a building keeps its own width and a lorry's headroom)
  if (!e.foot && e.width >= 6) return {e.width / 2 + 0.5, jsMin(5, jsMax(3, buildingTop - 1.5))};
  return {jsMax(1.4, jsMin(2.4, (e.foot ? e.width : e.width + 1) / 2)), jsMin(4.2, jsMax(3, buildingTop - 1.5))};
}

// passages.ts:63 Map<number, Arch[]> in insertion order: where passages cross the walls of a building ring, per wall index.
using PassageArches = std::vector<std::pair<int, std::vector<Arch>>>;

// passages.ts:63 Each passage is carried 3 m past its ends first (OSM splits a way at the building line, often inside it).
inline PassageArches passageArches(const Ring& ring, double height, const std::vector<PassageEdge>& passages) {
  PassageArches out;
  auto slot = [&](int i) -> std::vector<Arch>* { for (auto& kv : out) if (kv.first == i) return &kv.second; return nullptr; };
  for (const PassageEdge& e : passages) {
    const std::vector<XZ> raw = unpackPoints(e.points);
    if (raw.size() < 2) continue;
    auto ext = [](const XZ& p, const XZ& q) -> XZ {
      const double l = jsOr1(jsHypot({p.x - q.x, p.z - q.z}));
      return {p.x + ((p.x - q.x) / l) * 3, p.z + ((p.z - q.z) / l) * 3};
    };
    std::vector<XZ> pts;
    pts.push_back(ext(raw[0], raw[1]));
    for (const XZ& r : raw) pts.push_back(r);
    pts.push_back(ext(raw[raw.size() - 1], raw[raw.size() - 2]));
    const ArchSize as = archSize(e, height);
    const double half = as.half, top = as.top;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& a = ring[i];
      const P2& b = ring[(i + 1) % ring.size()];
      const double ex = b.x - a.x;
      const double ez = b.z - a.z;
      const double len = jsHypot({ex, ez});
      if (len < 0.5) continue;
      for (size_t k = 1; k < pts.size(); k++) {
        const XZ& p = pts[k - 1];
        const XZ& q = pts[k];
        const double dx = q.x - p.x;
        const double dz = q.z - p.z;
        const double den = ex * dz - ez * dx;
        if (std::fabs(den) < 1e-9) continue;
        const double u = ((p.x - a.x) * dz - (p.z - a.z) * dx) / den;  // along the wall, 0..1
        const double v = ((p.x - a.x) * ez - (p.z - a.z) * ex) / den;  // along the passage segment, 0..1
        if (u < 0 || u > 1 || v < 0 || v > 1) continue;
        std::vector<Arch>* list = slot((int)i);
        if (!list) { out.push_back({(int)i, {}}); list = &out.back().second; }
        list->push_back({u * len, half, top});
      }
    }
  }
  // (arches that overlap on one wall, or leave less than a pier's width between them, are one opening)
  for (auto& kv : out) {
    std::vector<Arch>& list = kv.second;
    std::stable_sort(list.begin(), list.end(), [](const Arch& a, const Arch& b) { return a.t - b.t < 0; });
    std::vector<Arch> merged;
    for (const Arch& a : list) {
      if (!merged.empty() && a.t - a.half < merged.back().t + merged.back().half + 1.2) {
        Arch& last = merged.back();
        const double lo = jsMin(last.t - last.half, a.t - a.half), hi = jsMax(last.t + last.half, a.t + a.half);
        last.t = (lo + hi) / 2;
        last.half = (hi - lo) / 2;
        last.top = jsMax(last.top, a.top);
      } else merged.push_back(a);
    }
    list = merged;
  }
  return out;
}

}  // namespace geo
