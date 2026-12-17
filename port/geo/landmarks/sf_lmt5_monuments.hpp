// landmarks/sf/monuments.ts — pioneerMonument, mckinleyMonument, goetheSchiller, figureOnPedestal, emptyPedestal. `// monuments.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "models.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_lmt5_monuments_ts {

constexpr Rgb GRANITE{0.62, 0.61, 0.58};  // :19
constexpr Rgb BRONZE{0.27, 0.3, 0.24};

// monuments.ts:22 a standing bronze figure of height h, its feet at y
inline void figure(MeshBuilder& out, double x, double y, double z, double h) {
  const double m = surfaceTag("metal");
  const double u = h / 1.8;
  for (double s : {-1.0, 1.0}) prism(out, x + s * 0.11 * u, z, y, y + 0.5 * u, 0.085 * u, 6, BRONZE, m, 0.075 * u);
  prism(out, x, z, y + 0.35 * u, y + 1.0 * u, 0.24 * u, 8, BRONZE, m, 0.2 * u);
  box(out, x, y + 1.22 * u, z, 0.22 * u, 0.24 * u, 0.13 * u, BRONZE, m);
  box(out, x, y + 1.42 * u, z, 0.26 * u, 0.05 * u, 0.12 * u, BRONZE, m);
  for (double s : {-1.0, 1.0}) box(out, x + s * 0.3 * u, y + 1.12 * u, z, 0.05 * u, 0.3 * u, 0.06 * u, BRONZE, m);
  prism(out, x, z, y + 1.46 * u, y + 1.52 * u, 0.05 * u, 6, BRONZE, m, 0.05 * u);
  prism(out, x, z, y + 1.52 * u, y + 1.78 * u, 0.1 * u, 8, BRONZE, m, 0.085 * u);
}

// monuments.ts:40
inline double steps(MeshBuilder& out, double w, double d, int n, double rise) {
  const double g = surfaceTag("granite");
  for (int k = 0; k < n; k++) box(out, 0, rise * k + rise / 2, 0, w / 2 - k * 0.5, rise / 2, d / 2 - k * 0.5, GRANITE, g);
  return rise * n;
}

// monuments.ts:46
inline void pioneerMonument(MeshBuilder& out, const Fit& fit) {
  const double g = surfaceTag("granite");
  const double W = jsMin(14, jsMax(8, jsMin(fit.hx, fit.hz) * 2));
  const double y0 = steps(out, W, W, 3, 0.45);
  box(out, 0, y0 + 2.5, 0, 2.6, 2.5, 2.6, GRANITE, g);
  box(out, 0, y0 + 9, 0, 1.8, 4, 1.8, GRANITE, g);
  box(out, 0, y0 + 13.3, 0, 2.1, 0.3, 2.1, GRANITE, g);
  figure(out, 0, y0 + 13.6, 0, 4.2);
  const double sg[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  for (const auto& d : sg) {
    const double x = d[0] * (W / 2 - 1.6), z = d[1] * (W / 2 - 1.6);
    box(out, x, y0 + 0.9, z, 1, 0.9, 1, GRANITE, g);
    figure(out, x, y0 + 1.8, z, 2.4);
  }
}

// monuments.ts:63
inline void mckinleyMonument(MeshBuilder& out, const Fit&) {
  const double g = surfaceTag("granite");
  const double y0 = steps(out, 7, 7, 3, 0.4);
  box(out, 0, y0 + 3, 0, 1.5, 3, 1.5, GRANITE, g);
  box(out, 0, y0 + 6.2, 0, 1.75, 0.2, 1.75, GRANITE, g);
  figure(out, 0, y0 + 6.4, 0, 3.4);
}

// monuments.ts:72
inline void goetheSchiller(MeshBuilder& out, const Fit&) {
  const double g = surfaceTag("granite");
  const double y0 = steps(out, 6, 4.5, 2, 0.35);
  box(out, 0, y0 + 1.3, 0, 1.8, 1.3, 1.1, GRANITE, g);
  figure(out, -0.6, y0 + 2.6, 0, 3.2);
  figure(out, 0.6, y0 + 2.6, 0, 3.3);
}

// monuments.ts:87
inline void figureOnPedestal(MeshBuilder& out, const Fit& fit) {
  const double g = surfaceTag("granite");
  const double H = jsMax(3, fit.height);
  const double w = jsMax(1, jsMin(fit.hx, fit.hz) * 2);
  const double y0 = steps(out, w, w, 2, jsMin(0.4, H * 0.04));
  const double fig = jsMax(2.6, H * 0.45);
  const double shaft = jsMax(0.8, H - fig - y0 - 0.24);
  box(out, 0, y0 + shaft / 2, 0, w * 0.24, shaft / 2, w * 0.24, GRANITE, g);
  box(out, 0, y0 + shaft + 0.12, 0, w * 0.28, 0.12, w * 0.28, GRANITE, g);
  figure(out, 0, y0 + shaft + 0.24, 0, fig);
}

// monuments.ts:101
inline void emptyPedestal(MeshBuilder& out, const Fit& fit) {
  const double g = surfaceTag("granite");
  const double H = jsMax(3, fit.height);
  const double w = jsMax(2, jsMin(fit.hx, fit.hz) * 2);
  const double y0 = steps(out, w, w, 3, 0.4);
  box(out, 0, y0 + (H - y0) / 2, 0, w * 0.22, (H - y0) / 2, w * 0.22, GRANITE, g);
  box(out, 0, H + 0.2, 0, w * 0.28, 0.2, w * 0.28, GRANITE, g);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "pioneerMonument") pioneerMonument(out, f);
  else if (k == "mckinleyMonument") mckinleyMonument(out, f);
  else if (k == "goetheSchiller") goetheSchiller(out, f);
  else if (k == "figureOnPedestal") figureOnPedestal(out, f);
  else if (k == "emptyPedestal") emptyPedestal(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "pioneerMonument" || k == "mckinleyMonument" || k == "goetheSchiller" || k == "figureOnPedestal" || k == "emptyPedestal"; }

}  // namespace sf_lmt5_monuments_ts
}  // namespace geo
