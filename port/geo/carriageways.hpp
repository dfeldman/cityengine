// Port of src/city/carriageways.ts: where the carriageways are, bucketed, for "is this point in the road?" and
// "which street's pavement is this on?".
#pragma once
#include "tune.hpp"
#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "jsnum.hpp"
#include "package.hpp"

namespace geo {

// carriageways.ts:10
struct CwSeg { double ax = 0, az = 0, bx = 0, bz = 0, half = 0, walk = 0, edge = 0; std::optional<std::string> name; bool oneway = false; };
// carriageways.ts:11
struct CwNear { const CwSeg* s; double d, t, side; };

// carriageways.ts:13
TUNE(double, CW_CELL, 24);
// carriageways.ts:22 How far across a median the other carriageway of the SAME street is looked for
TUNE(double, TWIN_REACH, 24);
// carriageways.ts:24 how far past the kerb line `toRoadside` stands a sign where the street has no pavement, metres
TUNE(double, VERGE_OUT, 0.8);

struct CwPoint { double x, z; };

// carriageways.ts:26
class Carriageways {
 public:
  // carriageways.ts:35 `includeFoot` takes the FOOTWAYS in as well
  explicit Carriageways(const std::vector<PackedEdge>& edges, bool includeFoot = false) {
    for (const PackedEdge& e : edges) {
      if ((e.foot && !includeFoot) || !onSurface(e)) continue;
      const std::vector<XZ> p = unpackPoints(e.points);
      for (size_t i = 1; i < p.size(); i++) {
        segs.emplace_back();
        CwSeg* s = &segs.back();
        s->ax = p[i - 1].x; s->az = p[i - 1].z; s->bx = p[i].x; s->bz = p[i].z; s->half = e.width / 2; s->walk = e.walk; s->edge = e.id; s->name = e.name; s->oneway = e.oneway;
        // (a named street out as far as its twin's median test looks for it)
        const bool nm = s->name && !s->name->empty();
        const double r = s->half + (nm && s->oneway && !e.foot ? jsMax(s->walk + 3, TWIN_REACH) : s->walk + 3);
        for (double gi = std::floor((jsMin(s->ax, s->bx) - r) / CW_CELL); gi <= std::floor((jsMax(s->ax, s->bx) + r) / CW_CELL); gi++) {
          for (double gj = std::floor((jsMin(s->az, s->bz) - r) / CW_CELL); gj <= std::floor((jsMax(s->az, s->bz) + r) / CW_CELL); gj++) {
            grid[key(gi, gj)].push_back(s);
          }
        }
      }
    }
  }

  // carriageways.ts:57 every segment whose corridor might reach the point, with the distance to it, where along, and which side
  std::vector<CwNear> near(double x, double z) const {
    std::vector<CwNear> out;
    auto it = grid.find(key(std::floor(x / CW_CELL), std::floor(z / CW_CELL)));
    if (it == grid.end()) return out;
    for (const CwSeg* s : it->second) {
      const double dx = s->bx - s->ax;
      const double dz = s->bz - s->az;
      const double L2 = dx * dx + dz * dz;
      if (L2 < 1e-4) continue;
      const double t = jsMax(0, jsMin(1, ((x - s->ax) * dx + (z - s->az) * dz) / L2));
      double side = jsSign(dx * (z - s->az) - dz * (x - s->ax));
      if (side == 0 || std::isnan(side)) side = 1;
      out.push_back({s, jsHypot({x - (s->ax + dx * t), z - (s->az + dz * t)}), t, side});
    }
    return out;
  }

  // carriageways.ts:78 Somewhere STREET FURNITURE must not stand: in any carriageway, or in a MEDIAN
  bool noFurniture(double x, double z, double reach = 4) const { return whyNoFurniture(x, z, reach) != nullptr; }

  // carriageways.ts:81 `noFurniture`, and why: "road", "median", or null
  const char* whyNoFurniture(double x, double z, double reach = 4) const {
    const std::vector<CwNear> all = near(x, z);
    std::vector<CwNear> nr;
    for (const CwNear& n : all) if (n.d < n.s->half + reach) nr.push_back(n);
    for (const CwNear& n : nr) if (n.d < n.s->half + 0.15) return "road";
    // a carriageway on EACH side, running the same way, each within `reach` of its edge: a median — or the other one-way half of the SAME street, out to TWIN_REACH
    for (const CwNear& a : nr) {
      const double ax = a.s->bx - a.s->ax, az = a.s->bz - a.s->az;
      const double al = jsOr1(jsHypot({ax, az}));
      const double sideA = jsSign(ax * (z - a.s->az) - az * (x - a.s->ax));
      for (const CwNear& b : all) {
        if (b.s->edge == a.s->edge) continue;
        const bool twin = a.s->name && !a.s->name->empty() && b.s->name && *a.s->name == *b.s->name && a.s->oneway && b.s->oneway;
        if (b.d >= b.s->half + (twin ? TWIN_REACH : reach)) continue;
        const double bx = b.s->bx - b.s->ax, bz = b.s->bz - b.s->az;
        if (std::fabs((ax * bx + az * bz) / (al * jsOr1(jsHypot({bx, bz})))) < 0.85) continue;
        // which side of a's line b's nearest point is on
        const double t = b.t;
        const double qx = b.s->ax + bx * t, qz = b.s->az + bz * t;
        const double crossB = (ax * (qz - a.s->az) - az * (qx - a.s->ax)) / al;
        // …and genuinely BESIDE it — two carriageways apart, not the next piece of the same street round a slight bend
        if (std::fabs(crossB) < a.s->half + b.s->half + 0.5) continue;
        // the point is BETWEEN the two lines: b lies on the point's own side of a, further out than the point
        const double sideB = jsSign(crossB);
        const double crossP = (ax * (z - a.s->az) - az * (x - a.s->ax)) / al;
        if (sideA != 0 && sideA == sideB && std::fabs(crossP) < std::fabs(crossB)) return "median";
      }
    }
    return nullptr;
  }

  // carriageways.ts:123 The nearest point ON A PAVEMENT to (x, z); with none near, the point is returned as it is.
  CwPoint toPavement(double x, double z) const {
    if (onPavement(x, z)) return {x, z};
    // candidates: onto each nearby street's pavement band, and — at a corner — onto one then the other; the nearest that is truly on a pavement wins
    std::vector<CwNear> nr;
    for (const CwNear& n : near(x, z)) if (n.s->walk > 0.5) nr.push_back(n);
    std::optional<CwPoint> best;
    double bestD = INFINITY;
    auto take = [&](const CwPoint& q) {
      const double d = jsHypot({q.x - x, q.z - z});
      if (d < bestD && d < 16 && onPavement(q.x, q.z)) { bestD = d; best = q; }
    };
    for (const CwNear& a : nr) {
      const CwPoint qa = ontoBand(a, x, z);
      take(qa);
      for (const CwNear& n : near(qa.x, qa.z)) if (n.s->walk > 0.5 && n.s->edge != a.s->edge) take(ontoBand(n, qa.x, qa.z));
    }
    return best ? *best : CwPoint{x, z};
  }

  // carriageways.ts:147 `toPavement`, and where no street near has a pavement just off the asphalt onto the verge
  CwPoint toRoadside(double x, double z) const {
    const CwPoint p = toPavement(x, z);
    if (p.x != x || p.z != z || !inside(x, z, 0.15)) return p;
    std::optional<CwPoint> best;
    double bestD = INFINITY;
    auto take = [&](const CwPoint& q) {
      const double d = jsHypot({q.x - x, q.z - z});
      if (d < bestD && d < 16 && !inside(q.x, q.z, 0.3)) { bestD = d; best = q; }
    };
    for (const CwNear& n : near(x, z)) {
      if (n.d > n.s->half + 8) continue;
      for (int sgn : {1, -1}) {
        const CwPoint q = ontoVerge(n, x, z, sgn);
        take(q);
        // at a junction one street's verge is in the other's carriageway: on out of that one too, onto the corner
        for (const CwNear& m : near(q.x, q.z)) if (m.s->edge != n.s->edge && m.d < m.s->half + 0.3) take(ontoVerge(m, q.x, q.z, 1));
      }
    }
    return best ? *best : p;
  }

  // carriageways.ts:182 on a pavement: in no carriageway, and within some street's pavement band
  bool onPavement(double x, double z) const {
    const std::vector<CwNear> nr = near(x, z);
    for (const CwNear& n : nr) if (n.d < n.s->half + 0.3) return false;
    for (const CwNear& n : nr) if (n.s->walk > 0.5 && n.d >= n.s->half + 0.3 && n.d <= n.s->half + n.s->walk + 0.05) return true;
    return false;
  }

  // carriageways.ts:206 in some street's carriageway (within `margin` of its edge)
  bool inside(double x, double z, double margin = 0.3) const {
    for (const CwNear& n : near(x, z)) if (n.d < n.s->half + margin) return true;
    return false;
  }

  // carriageways.ts:216 On anything BUILT — the carriageway or the pavement beside it
  bool onPaving(double x, double z, double margin = 0.4) const {
    for (const CwNear& n : near(x, z)) if (n.d < n.s->half + n.s->walk + margin) return true;
    return false;
  }

 private:
  // carriageways.ts:27 (key `${gi},${gj}`)
  std::unordered_map<std::string, std::vector<const CwSeg*>> grid;
  std::deque<CwSeg> segs;  // owns the Segs the grid points at

  static std::string key(double gi, double gj) { return std::to_string((long long)gi) + "," + std::to_string((long long)gj); }

  // carriageways.ts:169 (x, z) moved along the perpendicular from `n`'s street to VERGE_OUT past its kerb line, on (x, z)'s side (sgn 1) or the other
  static CwPoint ontoVerge(const CwNear& n, double x, double z, int sgn) {
    const double dx = n.s->bx - n.s->ax, dz = n.s->bz - n.s->az;
    const double l2 = jsOr1Eps(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((x - n.s->ax) * dx + (z - n.s->az) * dz) / l2));
    const double qx = n.s->ax + dx * t, qz = n.s->az + dz * t;
    double ux = x - qx, uz = z - qz;
    const double ul = jsHypot({ux, uz});
    if (ul < 1e-3) { const double l = std::sqrt(l2); ux = (-dz / l) * n.side; uz = (dx / l) * n.side; } else { ux /= ul; uz /= ul; }
    const double o = sgn * (n.s->half + VERGE_OUT);
    return {qx + ux * o, qz + uz * o};
  }

  // carriageways.ts:189 (x, z) moved along the perpendicular from `n`'s street onto its pavement band (0.5 m in from the kerb at least)
  static CwPoint ontoBand(const CwNear& n, double x, double z) {
    const CwSeg& s = *n.s;
    const double dx = s.bx - s.ax;
    const double dz = s.bz - s.az;
    const double l2 = jsOr1Eps(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((x - s.ax) * dx + (z - s.az) * dz) / l2));
    const double qx = s.ax + dx * t;
    const double qz = s.az + dz * t;
    double ux = x - qx;
    double uz = z - qz;
    const double ul = jsHypot({ux, uz});
    if (ul < 1e-3) { const double l = std::sqrt(l2); ux = (-dz / l) * n.side; uz = (dx / l) * n.side; } else { ux /= ul; uz /= ul; }
    const double want = jsMin(s.half + s.walk - 0.2, jsMax(s.half + 0.5, ul));
    return {qx + ux * want, qz + uz * want};
  }
};

}  // namespace geo
