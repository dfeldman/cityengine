// paris/commercial1/creditMutuelBerthier.ts — Credit Mutuel offices, boulevard Berthier (Paris 17e), whole file. Line-by-line; `// creditMutuelBerthier.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace credit_mutuel_berthier_ts {  // creditMutuelBerthier.ts's file-local names
// creditMutuelBerthier.ts:14
inline const std::vector<enframe::EN> RING = {{-16.4, 44.6}, {7.5, 10.1}, {29.8, -23.9}, {23.8, -26.2}, {11.0, -39.0}, {-2.1, -22.4}, {4.6, -18.1}, {-30.6, 35.5}};

// creditMutuelBerthier.ts:16
struct CreditMutuelConst {
  double H, LOW_H;  // flat roof (the sloped fan needs a convex plan; this one has a notch)
  double PLINTH, PLINTH_IN;  // two recessed lobby floors
  double FLOOR, BAND, BAND_OUT, CANTI;  // floor bands; the body overhangs the OSM line by CANTI
  double FIN_STEP, FIN_OUT, FIN_W;  // vertical black fins on long faces
  double RED_H, RED_W;  // red entrance box at the south-east end
};
inline const CreditMutuelConst CREDIT_MUTUEL_BERTHIER = {34, 34, 7, 1.5, 3.3, 0.5, 0.5, 0.8, 3.2, 1.0, 0.25, 4.5, 6};

// creditMutuelBerthier.ts:27 — the 2-vector helpers, file-local
inline enframe::EN norm(const enframe::EN& v) {
  double l = jsHypot({v[0], v[1]});
  if (l == 0) l = 1;  // Math.hypot(...) || 1
  return enframe::EN{v[0] / l, v[1] / l};
}

// creditMutuelBerthier.ts:22 — a closed anticlockwise ring pushed out by d (in for d < 0), mitred
inline std::vector<enframe::EN> grow(const std::vector<enframe::EN>& r, double d) {
  std::vector<enframe::EN> o;
  for (size_t i = 0; i < r.size(); i++) {
    const enframe::EN p = r[i];
    const enframe::EN a = r[(i + r.size() - 1) % r.size()], b = r[(i + 1) % r.size()];
    const enframe::EN n1 = norm(enframe::EN{p[1] - a[1], a[0] - p[0]}), n2 = norm(enframe::EN{b[1] - p[1], p[0] - b[0]});
    const enframe::EN m = norm(enframe::EN{n1[0] + n2[0], n1[1] + n2[1]});
    const double c = std::max(0.5, m[0] * n1[0] + m[1] * n1[1]);
    o.push_back(enframe::EN{p[0] + m[0] * d / c, p[1] + m[1] * d / c});
  }
  return o;
}
}  // namespace credit_mutuel_berthier_ts

// creditMutuelBerthier.ts:36 — creditMutuelBerthier: a recessed dark plinth, a black glass body with floor bands and fins, a red entrance box
inline void creditMutuelBerthier(MeshBuilder& out, const Fit& fit) {
  namespace cm = credit_mutuel_berthier_ts;
  const cm::CreditMutuelConst& K = cm::CREDIT_MUTUEL_BERTHIER;  // creditMutuelBerthier.ts:37
  enframe::Tools T = enframe::tools(out, enframe::registerRing(cm::RING, fit));  // creditMutuelBerthier.ts:37
  const Rgb black = hex("#1b1d20"), glass = hex("#262e35"), lobby = hex("#3a4650"), roofC = hex("#4a4a4a"), red = hex("#b3191f");  // creditMutuelBerthier.ts:38
  const std::vector<enframe::EN> ring = enframe::ccwEN(cm::RING);  // creditMutuelBerthier.ts:39
  const std::vector<enframe::EN> body = cm::grow(ring, K.CANTI);  // creditMutuelBerthier.ts:40
  const std::vector<enframe::EN> plinth = cm::grow(ring, -K.PLINTH_IN);  // creditMutuelBerthier.ts:41
  // creditMutuelBerthier.ts:43 roof height along the long (NW->SE) axis
  const double n0 = -39, n1 = 44.6;
  auto roofH = [&](double /*e*/, double n) -> double { return K.LOW_H + (K.H - K.LOW_H) * (n - n0) / (n1 - n0); };
  T.prism(plinth, 0, K.PLINTH, lobby, std::nullopt);  // creditMutuelBerthier.ts:46
  T.prism(body, K.PLINTH, K.H, glass, roofC);  // creditMutuelBerthier.ts:47
  T.cap(body, K.PLINTH, enframe::tone(black, 0.8));  // creditMutuelBerthier.ts:48 soffit-ish underside line seen from the street
  for (size_t i = 0; i < body.size(); i++) {  // creditMutuelBerthier.ts:49
    const enframe::EN a = body[i], b = body[(i + 1) % body.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 1) continue;
    const double ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l, nx = uy, ny = -ux;
    auto o = [&](double d, double s) -> enframe::EN { return enframe::EN{a[0] + ux * s + nx * d, a[1] + uy * s + ny * d}; };
    const double top = std::min(roofH(a[0], a[1]), roofH(b[0], b[1]));  // creditMutuelBerthier.ts:53
    for (double y = K.PLINTH; y < top - 1; y += K.FLOOR) T.wall(o(K.BAND_OUT, 0), o(K.BAND_OUT, l), y, y + K.BAND, black);  // creditMutuelBerthier.ts:54
    if (l < 15) continue;  // creditMutuelBerthier.ts:55
    for (double s = K.FIN_STEP; s < l - 1; s += K.FIN_STEP) {  // creditMutuelBerthier.ts:56
      T.wall(o(K.FIN_OUT, s), o(0, s), K.PLINTH, top, black);  // creditMutuelBerthier.ts:57
      T.wall(o(0, s + K.FIN_W), o(K.FIN_OUT, s + K.FIN_W), K.PLINTH, top, black);  // creditMutuelBerthier.ts:58
    }
  }
  // creditMutuelBerthier.ts:62 red entrance box at the south-east tip (the lowest-north plinth point; ties keep the later one only if strictly lower)
  enframe::EN tip = plinth[0];
  for (size_t i = 1; i < plinth.size(); i++) if (plinth[i][1] < tip[1]) tip = plinth[i];
  const std::vector<enframe::EN> redBox = {{tip[0] - K.RED_W / 2, tip[1] + 1}, {tip[0] + K.RED_W / 2, tip[1] + 1}, {tip[0] + K.RED_W / 2, tip[1] + 1 + K.RED_W}, {tip[0] - K.RED_W / 2, tip[1] + 1 + K.RED_W}};
  T.prism(redBox, 0, K.RED_H, red, red);
}

}  // namespace geo
