// paris/audit/iron-halls.ts — ironHall and its three market halls (hallSecretan, hallSaintQuentin, hallSaintMartin), line by line.
// `// iron-halls.ts:N` tags on every block. Frame and tools: paris_museums_enframe.hpp (registerRingEN, ccwEN, tools; Tools::poly,
// mottled, wall, beam, cap). Math.atan2/sin/cos -> js_atrig.hpp / js_trig.hpp; Math.hypot/round/min/max -> jsnum.hpp.
// File-local names live in geo::iron_halls_ts; the exports in geo::audit_iron_halls.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace iron_halls_ts {  // iron-halls.ts's file-local names
using EN = enframe::EN;
using R = std::vector<EN>;

// iron-halls.ts:20 HallKit
struct HallPortal {
  EN at;
  double w;
  double h;
};
struct HallKit {
  R ring;
  double eave;
  double low;
  double cler;
  double ridge;
  double k1;
  double k2;
  double bay;
  double plinth;
  double overhang;
  std::string brick;
  std::string stone;
  std::string iron;
  std::string glass;
  std::string zinc;
  std::vector<std::array<double, 3>> gables;  // [e, n, rise m]
  std::optional<HallPortal> portal;
};

// iron-halls.ts:36 corners: the ring without its nearly collinear vertices
inline R corners(const R& ring, double deg = 5) {
  R r = enframe::ccwEN(ring), out;
  const size_t n = r.size();
  for (size_t i = 0; i < n; i++) {
    const EN a = r[(i + n - 1) % n], b = r[i], c = r[(i + 1) % n];
    const double t = jsAtan2(c[1] - b[1], c[0] - b[0]) - jsAtan2(b[1] - a[1], b[0] - a[0]);
    if (std::fabs(jsAtan2(jsSin(t), jsCos(t))) > deg * M_PI / 180) out.push_back(b);
  }
  return out;
}

// iron-halls.ts:45 about: scale the ring about its centroid by k
inline R about(const R& r, double k) {
  double sx = 0, sy = 0;
  for (const EN& p : r) sx += p[0];
  for (const EN& p : r) sy += p[1];
  const double cx = sx / r.size(), cy = sy / r.size();
  R out;
  for (const EN& p : r) out.push_back(EN{cx + (p[0] - cx) * k, cy + (p[1] - cy) * k});
  return out;
}

// iron-halls.ts:64 faceOn: a face standing on the edge a->b, pushed out by `off`; at(u, h) -> east/north/height
struct FaceOn {
  double L;
  double ax;
  double ay;
  double dx;
  double dy;
  double ox;
  double oy;
  V3 hint;
  V3 at(double u, double h) const { return V3{ax + dx * u + ox, ay + dy * u + oy, h}; }
};
inline FaceOn faceOn(const EN& a, const EN& b, double off) {
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
  const double dx = (b[0] - a[0]) / L, dy = (b[1] - a[1]) / L;
  const double ox = dy * off, oy = -dx * off;
  return FaceOn{L, a[0], a[1], dx, dy, ox, oy, V3{dy, -dx, 0}};
}

// iron-halls.ts:47 ironHall
inline void ironHall(MeshBuilder& out, const Fit& fit, const HallKit& K, const R& ringRef) {
  const enframe::Frame F = enframe::registerRingEN(ringRef, fit);
  auto T = enframe::tools(out, F);
  const R ring = corners(ringRef);
  const Rgb brick = hex(K.brick), stone = hex(K.stone), iron = hex(K.iron), glass = hex(K.glass), zinc = hex(K.zinc);
  const size_t n = ring.size();
  // iron-halls.ts:52 edgeNear: the index of the ring edge whose midpoint is nearest `at`
  auto edgeNear = [&](const EN& at) -> size_t {
    size_t best = 0;
    double bd = 1e9;
    for (size_t i = 0; i < n; i++) {
      const EN a = ring[i], b = ring[(i + 1) % n];
      const double mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2;
      const double d = jsHypot({mx - at[0], my - at[1]});
      if (d < bd) {
        bd = d;
        best = i;
      }
    }
    return best;
  };
  // iron-halls.ts:61 gableEdges (a later entry overwrites an earlier one, as the Map does)
  std::map<size_t, double> gableEdges;
  for (const auto& g : K.gables) gableEdges[edgeNear(EN{g[0], g[1]})] = g[2];
  const size_t portalEdge = K.portal ? edgeNear(K.portal->at) : SIZE_MAX;
  // iron-halls.ts:69 the walls: glazed all the way up (the dark glass tone), then the plinth, the iron posts and the arch spandrels
  for (size_t i = 0; i < n; i++) {
    const EN a = ring[i], b = ring[(i + 1) % n];
    T.wall(a, b, 0, K.eave, glass, 3, 0.05);
    const FaceOn f = faceOn(a, b, 0.06), fp = faceOn(a, b, 0.2);
    const double nb = jsMax(1, jsRound(f.L / K.bay));
    const double w = f.L / nb;
    const bool isPortal = i == portalEdge;
    for (int k = 0; k < nb; k++) {
      const double u0 = k * w, u1 = u0 + w, m = 0.16;
      // plinth, mottled brick (the piers stand a little proud of it, the stone coping caps it)
      T.mottled({f.at(u0, 0), f.at(u1, 0), f.at(u1, K.plinth), f.at(u0, K.plinth)}, brick, f.hint, 1.4, 0.07);
      T.poly({fp.at(u0 - 0.05, K.plinth - 0.05), fp.at(u1 + 0.05, K.plinth - 0.05), fp.at(u1 + 0.05, K.plinth + 0.12),
              fp.at(u0 - 0.05, K.plinth + 0.12)},
             stone, f.hint);
      // the round arch of the glazed bay: iron spandrels in the corners
      const double bw = w - 2 * m, rise = jsMin(bw / 2, K.eave - K.plinth - 1.2), spring = K.eave - rise;
      auto crv = [&](double t) -> V3 {
        return f.at(u0 + m + bw * t, spring + rise * std::sqrt(jsMax(0, 1 - (2 * t - 1) * (2 * t - 1))));
      };
      std::vector<V3> left{f.at(u0 + m, K.eave), f.at(u0 + m, spring)};
      std::vector<V3> right{f.at(u1 - m, K.eave), f.at(u1 - m, spring)};
      for (int s = 1; s <= 4; s++) {
        left.push_back(crv(0.5 * s / 4));
        right.push_back(crv(1 - 0.5 * s / 4));
      }
      left.push_back(f.at(u0 + w / 2, K.eave));
      right.push_back(f.at(u0 + w / 2, K.eave));
      T.poly(left, iron, f.hint);
      T.poly(right, iron, f.hint);
      // a mullion up the middle of each bay and a transom a metre above the plinth
      T.beam(fp.at(u0 + w / 2, K.plinth), fp.at(u0 + w / 2, spring + rise * 0.9), 0.04, iron, 0.04);
      T.beam(fp.at(u0 + m, K.plinth + 1.3), fp.at(u1 - m, K.plinth + 1.3), 0.04, iron, 0.04);
      // the post between bays, up to the eaves
      T.beam(fp.at(u0, 0), fp.at(u0, K.eave + 0.2), 0.13, iron, 0.13);
    }
    T.beam(fp.at(0, K.eave), fp.at(f.L, K.eave), 0.15, iron, 0.2);
    // iron-halls.ts:112 the arched glazed gable standing in front of the hipped end
    const auto gi = gableEdges.find(i);
    if (gi != gableEdges.end()) {
      const double gh = gi->second;
      const FaceOn g = faceOn(a, b, 0.25), g2 = faceOn(a, b, 0.32);
      const double hw = f.L / 2 - 0.4;
      auto arch = [&](const FaceOn& g_, double half, double top) -> std::vector<V3> {
        std::vector<V3> pts{g_.at(f.L / 2 - half, K.eave)};
        for (int s = 0; s <= 12; s++) {
          const double t = s / 12.0;
          pts.push_back(g_.at(f.L / 2 - half + 2 * half * t, K.eave + top * std::sqrt(jsMax(0, 1 - (2 * t - 1) * (2 * t - 1)))));
        }
        pts.push_back(g_.at(f.L / 2 + half, K.eave));
        return pts;
      };
      T.poly(arch(g, hw + 0.35, gh + 0.35), iron, f.hint);
      T.poly(arch(g2, hw, gh), glass, f.hint);
      for (int s = -3; s <= 3; s++) {
        const double x = f.L / 2 + s * hw / 3.2;
        const double hh = gh * std::sqrt(jsMax(0, 1 - (s / 3.2) * (s / 3.2)));
        if (hh > 0.3) T.beam(g2.at(x, K.eave), g2.at(x, K.eave + hh), 0.05, iron, 0.05);
      }
      T.beam(g2.at(f.L / 2 - hw, K.eave + gh * 0.45), g2.at(f.L / 2 + hw, K.eave + gh * 0.45), 0.05, iron, 0.05);
    }
    // iron-halls.ts:131 a stone portal with a dark arched door
    if (isPortal && K.portal) {
      const double pw = K.portal->w, ph = K.portal->h;
      const FaceOn p0 = faceOn(a, b, 0.4), p1 = faceOn(a, b, 0.46);
      const double c = f.L / 2;
      T.poly({p0.at(c - pw / 2 - 1.1, 0), p0.at(c + pw / 2 + 1.1, 0), p0.at(c + pw / 2 + 1.1, ph + 1.2), p0.at(c - pw / 2 - 1.1, ph + 1.2)},
             stone, f.hint);
      std::vector<V3> door{p1.at(c - pw / 2, 0)};
      for (int s = 0; s <= 10; s++) {
        const double t = s / 10.0;
        door.push_back(p1.at(c - pw / 2 + pw * t, ph - pw / 2 + (pw / 2) * std::sqrt(jsMax(0, 1 - (2 * t - 1) * (2 * t - 1)))));
      }
      door.push_back(p1.at(c + pw / 2, 0));
      T.poly(door, hex("#2e2824"), f.hint);
    }
  }
  // iron-halls.ts:124 roofs: a fascia, the lower zinc slope to the clerestory foot, glazed clerestory walls, the upper slope, a flat ridge
  double msum = 0;
  for (const EN& p : ring) msum += jsHypot({p[0] - ring[0][0], p[1] - ring[0][1]});
  double mean = msum / n;
  if (mean == 0 || std::isnan(mean)) mean = 10;
  const R eaveRing = about(ring, 1 + K.overhang / jsMax(8, mean * 0.7));
  const R s1 = about(ring, K.k1), s2 = about(ring, K.k2);
  const V3 up{0, 0, 1};
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    T.wall(eaveRing[i], eaveRing[j], K.eave - 0.35, K.eave + 0.05, hex("#4a4f52"));
    T.poly({V3{eaveRing[i][0], eaveRing[i][1], K.eave + 0.05}, V3{eaveRing[j][0], eaveRing[j][1], K.eave + 0.05},
            V3{s1[j][0], s1[j][1], K.low}, V3{s1[i][0], s1[i][1], K.low}},
           zinc, up);
    T.wall(s1[i], s1[j], K.low, K.cler, glass, 3, 0.05);
    // iron posts of the clerestory
    const double L = jsHypot({s1[j][0] - s1[i][0], s1[j][1] - s1[i][1]});
    const double nb = jsMax(1, jsRound(L / (K.bay * 0.8)));
    for (int k = 0; k <= nb; k++) {
      const double t = k / nb;
      const double e = s1[i][0] + (s1[j][0] - s1[i][0]) * t, nn = s1[i][1] + (s1[j][1] - s1[i][1]) * t;
      T.beam(V3{e, nn, K.low}, V3{e, nn, K.cler}, 0.07, iron, 0.07);
    }
    T.poly({V3{s1[i][0], s1[i][1], K.cler}, V3{s1[j][0], s1[j][1], K.cler}, V3{s2[j][0], s2[j][1], K.ridge},
            V3{s2[i][0], s2[i][1], K.ridge}},
           zinc, up);
    // a ridge-to-eave rib at each corner of the roof
    T.beam(V3{ring[i][0], ring[i][1], K.eave}, V3{s1[i][0], s1[i][1], K.low}, 0.07, iron, 0.07);
    T.beam(V3{s1[i][0], s1[i][1], K.cler}, V3{s2[i][0], s2[i][1], K.ridge}, 0.07, iron, 0.07);
  }
  T.cap(s1, K.low, zinc);
  T.cap(s2, K.ridge, zinc);
}

// iron-halls.ts:150 the footprints, city metres (x east, z north)
// 49 x 37 m (min rectangle), ring from OSM way 63212738
inline const R SEC = {{3101.1, 2330.1}, {3093.8, 2335}, {3070.5, 2351}, {3042.8, 2310.1}, {3058.2, 2299.6}, {3073.6, 2289.2},
                      {3085.2, 2306.4}, {3091.3, 2315.5}, {3096.9, 2323.8}};
inline const R SQ = {{1667.8, 1840.2}, {1666.7, 1834.5}, {1664.6, 1824.3}, {1662.6, 1814.9}, {1660.1, 1802.6}, {1668.4, 1800.8},
                     {1670.7, 1800.4}, {1678.7, 1798.7}, {1686.5, 1797.1}, {1693.5, 1795.6}, {1701.1, 1794}, {1710.2, 1792.1},
                     {1716.7, 1790.8}, {1717.9, 1796.7}, {1718.2, 1798.1}, {1719.1, 1803}, {1717.9, 1805.1}, {1717, 1806.5},
                     {1712.9, 1813.5}, {1709.3, 1819.6}, {1706.3, 1824.6}, {1701.9, 1832}, {1697, 1840.3}, {1690.6, 1851.3},
                     {1687.5, 1856.6}, {1686, 1859.2}, {1681.5, 1860}, {1678.8, 1860.5}, {1677.6, 1860.7}, {1671.6, 1861.7},
                     {1670.4, 1855.1}, {1669.6, 1850.3}, {1668.2, 1842.7}};
inline const R SM = {{1896.8, 1119.1}, {1913.4, 1111.3}, {1924, 1106.3}, {1926.3, 1111.3}, {1929.8, 1118.9}, {1932.7, 1125.3},
                     {1935.7, 1131.7}, {1936.7, 1134}, {1937.4, 1135.5}, {1945.2, 1152.7}, {1948.1, 1159.1}, {1949.9, 1161.2},
                     {1946.7, 1163.8}, {1941.7, 1167.9}, {1939.3, 1169.8}, {1926.3, 1171.9}, {1925.7, 1170.9}, {1917.8, 1171.9},
                     {1913.4, 1170.1}, {1909.5, 1161.7}, {1903.6, 1148.8}, {1898.7, 1138}, {1896.7, 1133.9}, {1894.3, 1128.5},
                     {1891.2, 1121.8}};

// iron-halls.ts:154 HALLS
inline const HallKit HALL_SECRETAN{SEC, 9, 11.5, 14.5, 17.5, 0.62, 0.3, 4.6, 2.0, 0.6,
                                   "#b7826a", "#d3c8b4", "#2f3f38", "#566772", "#7f878d", {}, std::nullopt};
inline const HallKit HALL_SAINT_QUENTIN{SQ, 9.5, 10.8, 11.4, 12.3, 0.7, 0.5, 4.2, 2.6, 0.5,
                                        "#a65b43", "#a79f92", "#232d29", "#6f858c", "#6d767b",
                                        {{1689, 1798, 3.2}, {1678, 1861, 3.2}}, std::nullopt};
inline const HallKit HALL_SAINT_MARTIN{SM, 6.3, 7.4, 8.0, 8.8, 0.7, 0.45, 4.0, 2.2, 0.4,
                                       "#b0674a", "#c9bfa8", "#2c3a34", "#5d707a", "#757d83", {},
                                       HallPortal{EN{1933, 1171}, 3.2, 3.6}};

}  // namespace iron_halls_ts

namespace audit_iron_halls {

// iron-halls.ts:165 hallSecretan
inline void hallSecretan(MeshBuilder& out, const Fit& fit) {
  iron_halls_ts::ironHall(out, fit, iron_halls_ts::HALL_SECRETAN, iron_halls_ts::SEC);
}
// iron-halls.ts:166 hallSaintQuentin
inline void hallSaintQuentin(MeshBuilder& out, const Fit& fit) {
  iron_halls_ts::ironHall(out, fit, iron_halls_ts::HALL_SAINT_QUENTIN, iron_halls_ts::SQ);
}
// iron-halls.ts:167 hallSaintMartin
inline void hallSaintMartin(MeshBuilder& out, const Fit& fit) {
  iron_halls_ts::ironHall(out, fit, iron_halls_ts::HALL_SAINT_MARTIN, iron_halls_ts::SM);
}

}  // namespace audit_iron_halls

}  // namespace geo
