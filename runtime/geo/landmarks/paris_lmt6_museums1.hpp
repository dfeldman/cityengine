// lmT6: paris/museums/{guimet-rotunda,geode,cite-des-sciences,tour-zamansky}.ts. Line-by-line; `// file.ts:N` tags. Names in geo::lmt6.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "column.hpp"

namespace geo {
namespace lmt6 {

// guimet-rotunda.ts:5
inline void guimetRotunda(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#e3d9c4");  // guimet-rotunda.ts:6
  const Rgb deep = shade(stone, 0.86);
  const Rgb dark = {0.22, 0.24, 0.25};
  const Rgb zinc = {0.48, 0.53, 0.55};
  const double r = jsMin(jsMax(jsMin(fit.hx, fit.hz), 6.5), 10);  // guimet-rotunda.ts:10
  const double base = 7;
  const double top = 19;
  prism(out, 0, 0, 0, base, r + 0.3, 24, deep);  // guimet-rotunda.ts:13
  prism(out, 0, 0, base, base + 0.6, r + 0.6, 24, shade(stone, 0.94));
  prism(out, 0, 0, base + 0.6, top, r, 24, stone);
  prism(out, 0, 0, top, top + 1.3, r + 0.7, 24, deep);
  prism(out, 0, 0, top + 1.3, top + 2.6, r + 0.2, 24, stone);
  const Rgb zincRibs = shade(zinc, 0.8);
  dome(out, 0, 0, top + 2.6, r - 0.4, r * 0.55, zinc, 24, &zincRibs);  // guimet-rotunda.ts:18
  prism(out, 0, 0, top + 2.6 + r * 0.55 - 0.3, top + 2.6 + r * 0.55 + 1.6, 1.0, 8, stone);  // guimet-rotunda.ts:19
  const int bays = 8;  // guimet-rotunda.ts:21
  for (int i = 0; i < bays; i++) {
    const double a = -M_PI / 2 + ((i + 0.5) / bays) * M_PI;  // guimet-rotunda.ts:23
    MeshBuilder q;
    ColumnOpts co; co.order = ColumnOrder::ionic;
    column(q, 0, -r - 0.35, base + 0.6, top, 0.42, stone, co);  // guimet-rotunda.ts:25
    MeshBuilder w;
    archedPane(w, -r - 0.04, 0, base + 2, 1.7, 7.5, dark);  // guimet-rotunda.ts:27
    archedPane(w, -r - 0.34, 0, 0.6, 2.2, 5.2, dark);
    placed(out, q, a, 0, 0);  // guimet-rotunda.ts:29
    placed(out, w, a + M_PI / bays / 2, 0, 0);
  }
  block(out, -2.6, 2.6, -r - 1.6, -r + 0.5, 0, base, deep);  // guimet-rotunda.ts:33
  archedPane(out, -r - 1.64, 0, 0.3, 3, 5.6, dark);
}

// geode.ts:11
inline void geode(MeshBuilder& out, const Fit& fit) {
  const double metal = surfaceTag("metal");  // geode.ts:9
  const double R = jsMin(jsMax(jsMin(fit.hx, fit.hz), 15), 19);  // geode.ts:12
  const double cy = R + 0.6;
  const int bands = 18;
  const int sides = 36;
  const Rgb sky = {0.64, 0.7, 0.76};
  const Rgb ground = {0.3, 0.33, 0.34};
  for (int b = 0; b < bands; b++) {  // geode.ts:18
    for (int i = 0; i < sides; i++) {
      auto at = [&](double u, double v) -> V3 {  // geode.ts:20
        const double lat = -M_PI / 2 + (v * M_PI);
        const double lon = u * M_PI * 2;
        return {jsCos(lat) * jsSin(lon) * R, cy + jsSin(lat) * R, jsCos(lat) * jsCos(lon) * R};
      };
      const double u0 = double(i) / sides;
      const double u1 = double(i + 1) / sides;
      const double v0 = double(b) / bands;
      const double v1 = double(b + 1) / bands;
      const V3 p00 = at(u0, v0), p10 = at(u1, v0), p11 = at(u1, v1), p01 = at(u0, v1);
      const double t = (v0 + v1) / 2;  // geode.ts:34
      const double mix = t < 0.5 ? std::pow(t * 2, 1.6) * 0.55 : 0.6 + (1 - std::fabs(t - 0.62) * 1.4) * 0.4;
      const Rgb c = {ground[0] + (sky[0] - ground[0]) * mix, ground[1] + (sky[1] - ground[1]) * mix, ground[2] + (sky[2] - ground[2]) * mix};
      auto n = [&](const V3& p) -> V3 { return {p[0] / R, (p[1] - cy) / R, p[2] / R}; };  // geode.ts:36
      const V3 m = n({(p00[0] + p11[0]) / 2, (p00[1] + p11[1]) / 2, (p00[2] + p11[2]) / 2});
      out.quad({{p00, p10, p11, p11}}, m, {{{0, 0}, {1, 0}, {1, 1}, {1, 1}}}, c, metal);  // geode.ts:39
      out.quad({{p00, p11, p01, p01}}, m, {{{0, 0}, {1, 1}, {0, 1}, {0, 1}}}, shade(c, (i + b) % 2 ? 0.93 : 1.04), metal);  // geode.ts:40
    }
  }
  prism(out, 0, 0, 0, 1.2, R * 0.35, 16, {0.5, 0.52, 0.52}, 0);  // geode.ts:44
}

// cite-des-sciences.ts:9
inline void citeDesSciences(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMin(jsMax(fit.hx, 100), 150);  // cite-des-sciences.ts:10
  const double hz = jsMin(jsMax(fit.hz, 40), 62);
  const double sx = hx / 140.7;
  const double H = 30;
  const Rgb glass = {0.3, 0.37, 0.42}, steel = {0.68, 0.72, 0.76}, blue = {0.42, 0.52, 0.62};
  block(out, -hx, hx, -hz, hz, 0, H, glass);  // cite-des-sciences.ts:17
  block(out, -hx - 0.3, hx + 0.3, -hz - 0.3, hz + 0.3, H, H + 1.6, {0.5, 0.53, 0.55});
  for (double z : {-hz, hz}) block(out, -hx - 0.35, hx + 0.35, z - 0.35, z + 0.35, H + 0.4, H + 1.7, steel);  // cite-des-sciences.ts:20
  for (double x : {-hx, hx}) block(out, x - 0.35, x + 0.35, -hz - 0.35, hz + 0.35, H + 0.4, H + 1.7, steel);
  for (double x = -hx; x <= hx + 0.01; x += 8) {  // cite-des-sciences.ts:23
    for (double z : {-hz - 0.1, hz + 0.1}) block(out, x - 0.25, x + 0.25, z - 0.2, z + 0.2, 0, H, steel);
  }
  for (double z = -hz; z <= hz + 0.01; z += 8) {  // cite-des-sciences.ts:26
    for (double x : {-hx - 0.1, hx + 0.1}) block(out, x - 0.2, x + 0.2, z - 0.25, z + 0.25, 0, H, steel);
  }
  for (double y = 6; y < H; y += 6) {  // cite-des-sciences.ts:29
    block(out, -hx - 0.15, hx + 0.15, -hz - 0.15, -hz + 0.05, y - 0.2, y + 0.2, steel);
    block(out, -hx - 0.15, hx + 0.15, hz - 0.05, hz + 0.15, y - 0.2, y + 0.2, steel);
  }
  for (double z : {-hz * 0.62, -hz * 0.2, hz * 0.2, hz * 0.62}) {  // cite-des-sciences.ts:34
    beam(out, {-hx + 4, H + 5, z}, {hx - 4, H + 5, z}, 0.6, blue);
    for (double x = -hx + 8; x < hx - 4; x += 16) beam(out, {x, H + 1.6, z}, {x + 8, H + 5, z}, 0.3, blue);
  }
  for (double x = -hx + 12; x < hx - 8; x += 24) beam(out, {x, H + 5, -hz * 0.62}, {x, H + 5, hz * 0.62}, 0.4, blue);  // cite-des-sciences.ts:38
  for (double x : {-49.5, -18.5}) {  // cite-des-sciences.ts:40
    prism(out, x * sx, 0, H + 1.6, H + 3, 9, 20, steel, 0);
    dome(out, x * sx, 0, H + 3, 8.5, 6.5, {0.78, 0.82, 0.84}, 20);
  }
  for (double cc : {-67.0, -33.0, 1.0}) {  // cite-des-sciences.ts:45
    const double x = cc * sx;
    const double w = 16;
    const double z1 = -hz;
    const double z0 = -hz - 8;
    block(out, x - w, x + w, z0, z1, 0, 32, {0.56, 0.66, 0.7});
    for (double k = -w; k <= w + 0.01; k += 4) block(out, x + k - 0.1, x + k + 0.1, z0 - 0.15, z0 + 0.05, 0, 32, steel);
    for (double y = 0; y <= 32.01; y += 4) block(out, x - w - 0.1, x + w + 0.1, z0 - 0.15, z0 + 0.05, y - 0.1, y + 0.1, steel);
    for (double s : {-1.0, 1.0}) {
      for (double k = 0; k <= 8.01; k += 4) block(out, x + s * w - 0.1, x + s * w + 0.1, z0 + k - 0.1, z0 + k + 0.1, 0, 32, steel);
    }
  }
}

// tour-zamansky.ts:6
inline void tourZamansky(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx;
  const double hz = fit.hz;
  const double H = jsMin(jsMax((fit.height != 0 && !std::isnan(fit.height)) ? fit.height : 90, 60), 92);  // tour-zamansky.ts:9
  const double c = 1.1;
  const Rgb glass = {0.15, 0.2, 0.25};
  const Rgb grid = hex("#b9bec1");
  const Rgb dark = hex("#3a3f43");
  const double base = 7;
  const double top = H - 5;
  block(out, -hx + c, hx - c, -hz, hz, base, top, glass);  // tour-zamansky.ts:17
  block(out, -hx, hx, -hz + c, hz - c, base, top, glass);
  const double floor = (top - base) / 26;
  const double bays = 8;
  for (double s : {-1.0, 1.0}) {  // tour-zamansky.ts:21
    for (int i = 0; i <= (int)bays; i++) {
      const double t = -hx + c + (i / bays) * (2 * (hx - c));
      const double w = (i == 0 || i == (int)bays) ? 0.3 : 0.12;
      block(out, t - w, t + w, s * hz - 0.1, s * hz + 0.1, base, top, grid);
      const double u = -hz + c + (i / bays) * (2 * (hz - c));
      block(out, s * hx - 0.1, s * hx + 0.1, u - w, u + w, base, top, grid);
    }
    for (int f = 0; f <= 26; f++) {  // tour-zamansky.ts:29
      const double y = base + f * floor;
      block(out, -hx + c, hx - c, s * hz - 0.09, s * hz + 0.09, y - 0.09, y + 0.09, f % 2 == 0 ? grid : shade(grid, 0.82));
      block(out, s * hx - 0.09, s * hx + 0.09, -hz + c, hz - c, y - 0.09, y + 0.09, f % 2 == 0 ? grid : shade(grid, 0.82));
    }
  }
  for (double sx : {-1.0, 1.0}) {  // tour-zamansky.ts:36
    for (double sz : {-1.0, 1.0}) block(out, sx * (hx - c) - 0.5, sx * (hx - c) + 0.5, sz * (hz - c) - 0.5, sz * (hz - c) + 0.5, base, top, shade(grid, 0.9));
  }
  block(out, -hx + 0.3, hx - 0.3, -hz + 0.3, hz - 0.3, top, top + 1.1, grid);  // tour-zamansky.ts:40
  block(out, -hx + 3, hx - 3, -hz + 3, hz - 3, top + 1.1, H, shade(grid, 0.78));
  block(out, -hx + 6, hx - 6, -hz + 6, hz - 6, H, H + 1, dark);
  block(out, -hx * 0.55, hx * 0.55, -hz * 0.55, hz * 0.55, 0, base, dark);  // tour-zamansky.ts:44
  block(out, -hx, hx, -hz, hz, base - 0.5, base, grid);
  for (int i = 0; i <= 4; i++) {  // tour-zamansky.ts:46
    const double t = -hx + 1 + (i / 4.0) * (2 * hx - 2);
    for (double s : {-1.0, 1.0}) {
      block(out, t - 0.3, t + 0.3, s * (hz - 1) - 0.3, s * (hz - 1) + 0.3, 0, base - 0.5, grid);
      block(out, s * (hx - 1) - 0.3, s * (hx - 1) + 0.3, t - 0.3, t + 0.3, 0, base - 0.5, grid);
    }
  }
}

inline bool museums1Has(const std::string& k) { return k == "guimetRotunda" || k == "geode" || k == "citeDesSciences" || k == "tourZamansky"; }
inline bool museums1Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "guimetRotunda") guimetRotunda(out, fit); else if (k == "geode") geode(out, fit);
  else if (k == "citeDesSciences") citeDesSciences(out, fit); else if (k == "tourZamansky") tourZamansky(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
