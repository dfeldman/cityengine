// landmarks/sf/pier39-style.ts — pier39FlyerKiosk (:1218) here; the 17 style buildings and 3 gallery models in sf_pier39_style_parts.hpp (sfP21; was escalated, see
// landmarks-claims.tsv). sign() is a documented no-op (signage.hpp). Line-by-line; `// pier39-style.ts:N`. (agent sfP20)
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "signage.hpp"
#include "sf_pier39_style_parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_pier39_style_ts {

// pier39-style.ts:1218
inline void pier39FlyerKiosk(MeshBuilder& out, const Fit& fit) {
  const double WT = surfaceTag("clapboard"), GT = surfaceTag("glass"), MT = surfaceTag("metal");  // :43
  const Rgb WHITE{0.93, 0.92, 0.88}, GLASS{0.24, 0.27, 0.29};                                     // :51,:57
  const double hx = jsMin(fit.hx, 2.2), hz = jsMin(fit.hz, 1.6), H = 2.9;
  const double g = jsMax(0, fit.grade ? *fit.grade : 0);
  box(out, 0, g + H / 2, 0, hx, H / 2, hz, {0.15, 0.42, 0.85}, WT);
  for (double x = -hx + 0.35; x < hx; x += 0.45) box(out, x, g + H / 2, -hz - 0.02, 0.03, H / 2, 0.02, {0.12, 0.34, 0.7}, WT);
  for (int s : {-1, 1}) for (double z = -hz + 0.35; z < hz; z += 0.45) box(out, s * (hx + 0.02), g + H / 2, z, 0.02, H / 2, 0.03, {0.12, 0.34, 0.7}, WT);
  const int n = 8;
  for (int k = 0; k < n; k++) {
    const double a0 = (M_PI * k) / n, a1 = (M_PI * (k + 1)) / n;
    auto P = [&](double a, double z) -> V3 { return {jsCos(a) * (hx + 0.25), g + H + jsSin(a) * 0.8, z}; };
    out.quad({P(a0, -hz - 0.35), P(a1, -hz - 0.35), P(a1, hz + 0.35), P(a0, hz + 0.35)}, {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0}, UVQ, Rgb{0.12, 0.3, 0.66}, MT);
    for (double z : {-hz - 0.35, hz + 0.35}) out.quad({V3{0, g + H, z}, P(a0, z), P(a1, z), P(a1, z)}, {0, 0, jsSign(z)}, UVQ, WHITE, WT);
  }
  for (double x : {-hx / 2, hx / 2}) {
    box(out, x, g + 1.55, -hz - 0.03, 0.55, 0.45, 0.02, GLASS, GT);
    box(out, x, g + 1.05, -hz - 0.2, 0.65, 0.04, 0.2, WHITE, WT);
  }
  for (int s : {-1, 1}) box(out, s * (hx + 0.04), g + 1.6, 0, 0.02, 0.6, 0.6, {0.95, 0.85, 0.3}, WT);
  {  // pier39-style.ts:1238
    SignSpec s1; s1.type = "flat"; s1.text = "THE FLYER"; s1.h = 0.36; s1.w = hx * 1.8; s1.face = "grotesque"; s1.weight = "bold"; s1.colour = WHITE; s1.lit = "front";
    sign(out, s1, signPoint(0, g + H + 0.35, -hz - 0.37, SIGN_PI));
    SignSpec s2; s2.type = "flat"; s2.text = "TICKETS"; s2.h = 0.2; s2.w = hx * 1.4; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = WHITE; s2.panel = Rgb{0.1, 0.25, 0.6}; s2.lit = "front";  // :1239
    sign(out, s2, signPoint(0, g + 2.35, -hz - 0.06, SIGN_PI));
  }
}

inline bool has(const std::string& key) { return key == "pier39FlyerKiosk" || partsHas(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "pier39FlyerKiosk") pier39FlyerKiosk(out, fit);
  else if (!partsBuild(key, out, fit)) return false;
  return true;
}

}  // namespace sf_pier39_style_ts
}  // namespace geo
