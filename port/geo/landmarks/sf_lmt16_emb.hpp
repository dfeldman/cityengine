// lmT16: sf/embarcadero.ts (embarcaderoPodium, oneMaritimeGrassCourt). Line-by-line; `// embarcadero.ts:N` tags.
// EMBARCADERO_PODIUM_DECKS' first ring-bearing deck and EC_PODIUM_Y come from src/city/sf/bridges.ts:395-407 (copied). The four unit builders
// (deckCut) are not placed and not ported. railing() 'posts' kind is parts.ts:1267 (only that kind is needed here). Names in geo::lmt16::emb_ts.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace emb_ts {

inline const Rgb PIER{0.42, 0.41, 0.4};  // embarcadero.ts:19
inline const Rgb FENCE{0.86, 0.86, 0.84};
inline const Rgb LAWN{0.36, 0.5, 0.3};
inline constexpr double EC_PODIUM_Y = -73.3;  // bridges.ts:397

// parts.ts:1267 railing, kind 'posts' (height, spacing, colour supplied)
inline void railingPosts(MeshBuilder& out, const Ring& polyline, double y, double height, const Rgb& colour, double spacing) {
  if (polyline.size() < 2) return;
  const double h = jsMax(0.3, height);
  const Rgb DARKRAIL{0.17, 0.18, 0.21};
  const double mtag = surfaceTag("metal");
  const double cap = 0.05;
  for (size_t i = 0; i + 1 < polyline.size(); i++) {
    const P2 a = polyline[i];
    const P2 b = polyline[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double heading = jsAtan2(tz, -tx);
    const P2 mid{(a.x + b.x) / 2, (a.z + b.z) / 2};
    boxAlong(out, mid.x, y + h - cap / 2, mid.z, L / 2, cap / 2, 0.045, heading, colour, mtag);
    const double n = jsMax(1, jsRound(L / spacing));
    for (int k = 0; k <= n; k++) {
      const double u = (k / n) * L;
      boxAlong(out, a.x + tx * u, y + (h - cap) / 2, a.z + tz * u, 0.035, (h - cap) / 2, 0.035, heading, DARKRAIL, mtag);
    }
  }
}

// embarcadero.ts:259
inline void oneMaritimeGrassCourt(MeshBuilder& out, const Fit&) {
  const double w = 26;
  const double d = 34;
  const double y = 8;
  const Ring ring = {{-w / 2, -d / 2}, {w / 2, -d / 2}, {w / 2, d / 2}, {-w / 2, d / 2}};
  { DeckReq dk; dk.ring = ring; dk.y = y; out.decks.push_back(dk); }
  boxAlong(out, 0, y - 0.15, 0, w / 2, 0.15, d / 2, 0, LAWN);
  Ring loop = ring; loop.push_back(ring[0]);
  railingPosts(out, loop, y, 0.5, FENCE, 2);
}

// embarcadero.ts:271
inline void embarcaderoPodium(MeshBuilder& out, const Fit&) {
  static const double RAW[][2] = {{1206, 341}, {1217, 271}, {1177, 264}, {1147, 259}, {1106, 253}, {1077, 248}, {1037, 241}, {1031, 277}, {1026, 311}, {1067, 318}, {1072, 319}, {1094, 323}, {1096, 323}, {1136, 329}, {1175, 336}};
  Ring ring;
  for (const auto& p : RAW) ring.push_back({p[0] - 1200, p[1] - 250});
  const double y = EC_PODIUM_Y - 0.1;
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 q = ring[(i + 1) % ring.size()]; area += ring[i].x * q.z - q.x * ring[i].z; }
  Ring ccw = ring;
  if (!(area > 0)) std::reverse(ccw.begin(), ccw.end());
  capPolygon(out, ccw, y, {0.56, 0.37, 0.31}, surfaceTag("concrete"));
  for (size_t i = 0; i < ccw.size(); i++) {
    const P2 a = ccw[i], b = ccw[(i + 1) % ccw.size()];
    const double len = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const V3 n{(b.z - a.z) / len, 0, -(b.x - a.x) / len};
    out.quad({{{a.x, y - 1.4, a.z}, {b.x, y - 1.4, b.z}, {b.x, y, b.z}, {a.x, y, a.z}}}, n, UVQ, PIER, surfaceTag("concrete"));
  }
}

}  // namespace emb_ts

inline bool hasEmb(const std::string& k) { return k == "embarcaderoPodium" || k == "oneMaritimeGrassCourt"; }
inline bool buildEmb(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "embarcaderoPodium") emb_ts::embarcaderoPodium(out, fit);
  else if (k == "oneMaritimeGrassCourt") emb_ts::oneMaritimeGrassCourt(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
