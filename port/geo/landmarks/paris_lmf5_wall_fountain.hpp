// lmF5: landmarks/paris/wall-fountain.ts — Paris's wall fountains (fontaines murales), one parametric builder over `kit` {kind, p}.
// Line-by-line; `// wall-fountain.ts:N`. Names in geo::lmf5_wf.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmf5_wf {

inline const Rgb STONE = hex("#cbc1a8");
inline const Rgb PALE = hex("#d9d1bc");
inline const Rgb BAND = hex("#a69c86");
inline const Rgb DARK = hex("#4a4d4a");
inline const Rgb SLATE = hex("#2c2f33");
inline const Rgb BRONZE = hex("#3f4a3f");
inline const Rgb WATER = hex("#3d5d66");
inline const Rgb FIGURE = hex("#ddd8ca");

constexpr double PANEL = 0.3;
constexpr double PLINTH_H = 0.55;
constexpr double PLINTH_OUT = 0.12;
constexpr double SPOUT_Y = 1.25;
constexpr double TROUGH_H = 0.6;
constexpr double TROUGH_W = 0.5;
constexpr double CORNICE_H = 0.22;
constexpr double CORNICE_OUT = 0.14;
constexpr double PANEL_TOP = 0.82;

inline const std::array<V2, 4> WUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// :46
inline void pedimentWF(MeshBuilder& q, double x0, double x1, double y, double h, double zf, double zb, const Rgb& c) {
  const double m = (x0 + x1) / 2;
  q.quad({{V3{x1, y, zf}, V3{x0, y, zf}, V3{m, y + h, zf}, V3{m, y + h, zf}}}, V3{0, 0, -1}, WUV, shade(c, 1.05), 0);
  const double s = jsHypot({h, (x1 - x0) / 2});
  q.quad({{V3{x0, y, zf}, V3{x0, y, zb}, V3{m, y + h, zb}, V3{m, y + h, zf}}}, V3{-h / s, (x1 - x0) / 2 / s, 0}, WUV, shade(c, 0.88), 0);
  q.quad({{V3{m, y + h, zf}, V3{m, y + h, zb}, V3{x1, y, zb}, V3{x1, y, zf}}}, V3{h / s, (x1 - x0) / 2 / s, 0}, WUV, shade(c, 0.88), 0);
}

// :57
inline void urnWF(MeshBuilder& q, double x, double y, double z, double h) {
  block(q, x - h * 0.22, x + h * 0.22, z - h * 0.22, z + h * 0.22, y, y + h * 0.25, STONE);
  prism(q, x, z, y + h * 0.25, y + h * 0.4, h * 0.1, 8, STONE, 0, h * 0.22);
  plaza_common_ts::blob(q, x, y + h * 0.58, z, h * 0.24, h * 0.2, h * 0.24, PALE, 8, 4);
  prism(q, x, z, y + h * 0.76, y + h, h * 0.06, 6, STONE, 0, h * 0.02);
}

// :65
inline void spoutWF(MeshBuilder& q, double x, double y, double zf, double front, double w, double g) {
  plaza_common_ts::blob(q, x, y, zf - 0.06, 0.2, 0.22, 0.1, BRONZE, 8, 4);
  block(q, x - 0.03, x + 0.03, zf - 0.32, zf - 0.08, y - 0.12, y - 0.07, BRONZE);
  const double hw = jsMax(0.35, w / 2);
  block(q, x - hw, x + hw, front, zf, g, g + TROUGH_H, STONE);
  block(q, x - hw + 0.08, x + hw - 0.08, front + 0.08, zf - 0.02, g + TROUGH_H - 0.08, g + TROUGH_H + 0.005, WATER);
  block(q, x - 0.02, x + 0.02, zf - 0.32, zf - 0.28, g + TROUGH_H, y - 0.1, WATER);
}

// :73
inline void draw(MeshBuilder& q, const Fit& fit, const std::string& kind, double p) {
  using monuments::archAlong;
  const double hx = fit.hx;
  const double back = fit.hz;
  const double front = -fit.hz;
  const double zf = back - PANEL;
  const double H = fit.height;
  const double g = fit.grade ? *fit.grade : 0;
  const double top = g + H * PANEL_TOP;
  const bool portico = kind == "portico";
  const double W = hx * 2;

  block(q, -hx, hx, zf, back, g, top, STONE);
  block(q, -hx - 0.04, hx + 0.04, zf - PLINTH_OUT, back, g, g + PLINTH_H, BAND);
  block(q, -hx - 0.1, hx + 0.1, zf - CORNICE_OUT, back, top, top + CORNICE_H, PALE);
  const double crown = top + CORNICE_H;
  const double rest = g + H - crown;

  if (kind == "niche") {
    const double nw = jsMin(W * 0.42, 2.6);
    archAlong(q, 0, zf - 0.01, 1, 0, 0, -1, g + SPOUT_Y + 0.45, nw, (top - g) - SPOUT_Y - 0.9, DARK);
    if (p >= 3) plaza_common_ts::blob(q, 0, g + SPOUT_Y + 0.45 + (top - g - SPOUT_Y) * 0.32, zf - 0.15, nw * 0.2, (top - g - SPOUT_Y) * 0.3, 0.14, FIGURE, 7, 4);
    spoutWF(q, 0, g + SPOUT_Y, zf, front, W * TROUGH_W, g);
    if (std::fmod(p, 2.0) == 1) pedimentWF(q, -hx - 0.1, hx + 0.1, crown, jsMin(rest, W * 0.22), zf - CORNICE_OUT, back, STONE);
    else urnWF(q, 0, crown, zf + PANEL / 2, jsMin(rest, 1.1));
  } else if (kind == "pilaster") {
    for (const double s : {-1.0, 1.0}) {
      const double x = s * (hx - 0.22);
      block(q, x - 0.2, x + 0.2, zf - 0.12, zf, g + PLINTH_H, top, PALE);
      block(q, x - 0.26, x + 0.26, zf - 0.18, zf, top - 0.25, top, STONE);
    }
    block(q, -hx * 0.5, hx * 0.5, zf - 0.03, zf, g + (top - g) * 0.55, g + (top - g) * 0.75, SLATE);
    spoutWF(q, 0, g + SPOUT_Y, zf, front, W * TROUGH_W, g);
    block(q, -hx - 0.1, hx + 0.1, zf - CORNICE_OUT, back, crown, crown + jsMin(rest, 0.5) * 0.6, STONE);
    urnWF(q, 0, crown + jsMin(rest, 0.5) * 0.6, zf + PANEL / 2, jsMin(rest * 0.7, 1.0));
    if (p >= 2) for (const double s : {-1.0, 1.0}) plaza_common_ts::blob(q, s * (hx - 0.22), crown + 0.35, zf + 0.1, 0.18, 0.25, 0.18, PALE, 6, 3);
  } else if (kind == "arch") {
    const double n = jsMax(1, p);
    const double bay = W / n;
    for (int i = 0; i < n; i++) {
      const double x = -hx + bay * (i + 0.5);
      archAlong(q, x, zf - 0.01, 1, 0, 0, -1, g + PLINTH_H, bay * 0.7, (top - g - PLINTH_H) * 0.82, shade(STONE, 0.72));
      spoutWF(q, x, g + SPOUT_Y, zf - 0.02, front, bay * TROUGH_W, g);
    }
    block(q, -hx - 0.05, hx + 0.05, zf - 0.06, back, g + (top - g) * 0.62, g + (top - g) * 0.62 + 0.12, BAND);
    if (rest > 0.4) block(q, -hx * 0.7, hx * 0.7, zf + 0.02, back, crown, crown + jsMin(rest, 0.6), STONE);
  } else if (kind == "mascaron") {
    const double r = jsMin(hx * 0.45, 0.55);
    const double cy = g + SPOUT_Y + 0.5 + r;
    plaza_common_ts::blob(q, 0, cy, zf - 0.02, r, r, 0.05, PALE, 12, 3);
    plaza_common_ts::blob(q, 0, cy, zf - 0.08, r * 0.5, r * 0.55, 0.12, BRONZE, 8, 4);
    spoutWF(q, 0, g + SPOUT_Y, zf, front, W * TROUGH_W, g);
    pedimentWF(q, -hx - 0.1, hx + 0.1, crown, jsMin(rest, W * 0.25), zf - CORNICE_OUT, back, STONE);
    if (p >= 3) for (const double s : {-1.0, 1.0}) block(q, s * hx - 0.12, s * hx + 0.12, zf - 0.08, zf, g + PLINTH_H, top, BAND);
  } else if (portico) {
    const double n = jsMax(4, jsRound(W / 1.9));
    const double cz = front + 0.35;
    for (int i = 0; i < n; i++) classicalColumn(q, -hx + 0.35 + (i * (W - 0.7)) / (n - 1), cz, g + PLINTH_H, top - 0.5, 0.26, PALE);
    block(q, -hx, hx, front, back, g, g + PLINTH_H, BAND);
    block(q, -hx - 0.05, hx + 0.05, front - 0.05, back, top - 0.5, top + CORNICE_H, STONE);
    archAlong(q, 0, zf - 0.01, 1, 0, 0, -1, g + SPOUT_Y + 0.4, jsMin(W * 0.2, 2), (top - g) * 0.5, DARK);
    spoutWF(q, 0, g + SPOUT_Y, zf, cz + 0.4, W * 0.25, g + PLINTH_H - 0.3);
    if (rest > 0.3) pedimentWF(q, -hx * 0.4, hx * 0.4, crown, jsMin(rest, 1.2), front, back, STONE);
  }
}

// :141 `a?.kind ?? 'niche'`, `a?.p ?? 1` — kind and p are what the entry's kit object says, else the defaults
inline void wallFountain(MeshBuilder& out, const Fit& fit, const std::string& kind, double p) { draw(out, fit, kind, p); }

}  // namespace lmf5_wf
}  // namespace geo
