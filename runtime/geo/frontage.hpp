// frontage.hpp — src/city/frontage.ts: which walls face a street (streetIndex, facesStreet, centreDistance, pavementDepth).
// `// frontage.ts:<line>` marks where each piece starts in the TS. The StreetIndex is a JS Map: insertion order is kept.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "jsnum.hpp"
#include "package.hpp"

namespace geo {

// frontage.ts:10
struct StreetSeg { double ax = 0, az = 0, bx = 0, bz = 0, reach = 0, half = 0; };

// frontage.ts:12 Map<string, StreetSeg[]>
struct StreetIndex {
  std::vector<std::pair<std::string, std::vector<StreetSeg>>> entries;
  std::unordered_map<std::string, size_t> pos;
  const std::vector<StreetSeg>* get(const std::string& k) const { auto it = pos.find(k); return it == pos.end() ? nullptr : &entries[it->second].second; }
  void push(const std::string& k, const StreetSeg& s) {
    auto it = pos.find(k);
    if (it != pos.end()) { entries[it->second].second.push_back(s); return; }
    pos.emplace(k, entries.size());
    entries.push_back({k, {s}});
  }
};

// frontage.ts:14
TUNE(double, FRONTAGE_CELL, 50);  // (CELL in the TS)

// `${Math.floor(x)},${Math.floor(z)}`
inline std::string frontageKey(double gx, double gz) { return jsNumberToString(gx) + "," + jsNumberToString(gz); }

// frontage.ts:16 (`edges`: e.foot, e.points, e.width, e.walk)
template <class Edges>
inline StreetIndex streetIndex(const Edges& edges, double slack = 3) {
  const double CELL = FRONTAGE_CELL;
  StreetIndex grid;
  for (const auto& e : edges) {
    if (e.foot) continue;
    const std::vector<XZ> pts = unpackPoints(e.points);
    const double reach = e.width / 2 + e.walk + slack;
    for (size_t i = 1; i < pts.size(); i++) {
      const StreetSeg seg{pts[i - 1].x, pts[i - 1].z, pts[i].x, pts[i].z, reach, e.width / 2};
      std::vector<std::string> cells;  // (a Set<string> in insertion order)
      for (double t : {0.0, 0.5, 1.0}) {
        const std::string k = frontageKey(std::floor((seg.ax + (seg.bx - seg.ax) * t) / CELL), std::floor((seg.az + (seg.bz - seg.az) * t) / CELL));
        bool have = false;
        for (const auto& c : cells) if (c == k) have = true;
        if (!have) cells.push_back(k);
      }
      for (const auto& k : cells) grid.push(k, seg);
    }
  }
  return grid;
}

// frontage.ts:36 Does the wall whose midpoint is (mx, mz), with outward normal (nx, nz), face a street?
inline bool facesStreet(const StreetIndex& index, double mx, double mz, double nx, double nz) {
  const double CELL = FRONTAGE_CELL;
  const double gx = std::floor(mx / CELL);
  const double gz = std::floor(mz / CELL);
  for (int dz = -1; dz <= 1; dz++) {
    for (int dx = -1; dx <= 1; dx++) {
      const auto* list = index.get(frontageKey(gx + dx, gz + dz));
      if (!list) continue;
      for (const StreetSeg& sg : *list) {
        const double sx = sg.bx - sg.ax;
        const double sz = sg.bz - sg.az;
        const double l2 = jsOr1(sx * sx + sz * sz);
        const double t = jsMax(0, jsMin(1, ((mx - sg.ax) * sx + (mz - sg.az) * sz) / l2));
        const double qx = sg.ax + sx * t - mx;
        const double qz = sg.az + sz * t - mz;
        const double d = jsHypot({qx, qz});
        if (d > sg.reach || d < 0.5) continue;
        if ((qx * nx + qz * nz) / d > 0.7) return true;
      }
    }
  }
  return false;
}

// frontage.ts:62 How far in front of a wall the nearest carriageway's centre line runs, or null
inline std::optional<double> centreDistance(const StreetIndex& index, double mx, double mz, double nx, double nz) {
  const double CELL = FRONTAGE_CELL;
  const double gx = std::floor(mx / CELL);
  const double gz = std::floor(mz / CELL);
  std::optional<double> best;
  for (int dz = -1; dz <= 1; dz++) {
    for (int dx = -1; dx <= 1; dx++) {
      const auto* list = index.get(frontageKey(gx + dx, gz + dz));
      if (!list) continue;
      for (const StreetSeg& sg : *list) {
        const double sx = sg.bx - sg.ax;
        const double sz = sg.bz - sg.az;
        const double l2 = jsOr1(sx * sx + sz * sz);
        const double t = jsMax(0, jsMin(1, ((mx - sg.ax) * sx + (mz - sg.az) * sz) / l2));
        const double qx = sg.ax + sx * t - mx;
        const double qz = sg.az + sz * t - mz;
        const double d = jsHypot({qx, qz});
        if (d > sg.reach || d < 0.5 || (qx * nx + qz * nz) / d < 0.7) continue;
        if (!best || d < *best) best = d;
      }
    }
  }
  return best;
}

// frontage.ts:90 How much pavement is in front of a wall: out along its normal to the kerb of the nearest carriageway in front of it
inline std::optional<double> pavementDepth(const StreetIndex& index, double mx, double mz, double nx, double nz) {
  const double CELL = FRONTAGE_CELL;
  const double gx = std::floor(mx / CELL);
  const double gz = std::floor(mz / CELL);
  std::optional<double> best;
  for (int dz = -1; dz <= 1; dz++) {
    for (int dx = -1; dx <= 1; dx++) {
      const auto* list = index.get(frontageKey(gx + dx, gz + dz));
      if (!list) continue;
      for (const StreetSeg& sg : *list) {
        const double sx = sg.bx - sg.ax;
        const double sz = sg.bz - sg.az;
        const double l2 = jsOr1(sx * sx + sz * sz);
        const double t = jsMax(0, jsMin(1, ((mx - sg.ax) * sx + (mz - sg.az) * sz) / l2));
        const double qx = sg.ax + sx * t - mx;
        const double qz = sg.az + sz * t - mz;
        const double d = jsHypot({qx, qz});
        if (d > sg.reach || d < 0.5 || (qx * nx + qz * nz) / d < 0.7) continue;
        const double depth = d - sg.half;
        if (!best || depth < *best) best = depth;
      }
    }
  }
  return best;
}

}  // namespace geo
