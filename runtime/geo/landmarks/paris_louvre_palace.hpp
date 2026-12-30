// landmarks/paris/louvre-palace.ts — THE PALAIS DU LOUVRE, line-by-line. `// louvre-palace.ts:N` tags on every block.
// File-local constants and helpers live in geo::louvre_palace_ts. The exported helpers the TS exports (into, along, fin, cornice,
// win, archBars, fig, balus) live in geo::louvre, so palais-chaillot (paris_palais_chaillot.hpp) can include this file.
// Side channels: sign() (the pavilion names, carried by `into`) and the clockFace hands are real (signage.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "../jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace louvre_palace_ts {

// louvre-palace.ts:9
// (FIXED: geo::FIXED from models.hpp)
// louvre-palace.ts:10
using P = std::array<double, 2>;

// louvre-palace.ts:39
inline const Rgb STONE = hex("#d9c49c");
// louvre-palace.ts:40
inline const Rgb TRIM = hex("#f0e2c2");  // cornices, string courses, surrounds, pediments: the bright lines
// louvre-palace.ts:41
inline const Rgb BAND = shade(STONE, 0.86);
// louvre-palace.ts:42
inline const Rgb DEEP = shade(STONE, 0.4);  // recesses, the dark of a balustrade, reveals
// louvre-palace.ts:43
inline const Rgb COURT = shade(STONE, 0.95);
// louvre-palace.ts:45
constexpr double RUST_COURSE = 0.62;  // course height, m
// louvre-palace.ts:46
constexpr double RUST_BAND_H = 0.26;  // the rough (vermiculated) band's height, m
// louvre-palace.ts:47
constexpr double RUST_D = 0.04;  // the band's stand-off from the wall, m
// louvre-palace.ts:48
constexpr double RUST_CHAN_H = 0.07;  // the channel's height, under the band, m
// louvre-palace.ts:49
inline const Rgb RUST = shade(STONE, 0.76);  // the rough band
// louvre-palace.ts:50
inline const Rgb JOINT = shade(STONE, 0.5);  // the channels, and the joints of the plainer rustication
// louvre-palace.ts:52
constexpr double WIN_REVEAL = 0.16;  // m beyond the glass
// louvre-palace.ts:53
constexpr double ARCH_REVEAL = 0.18;  // the same for the arched ground-floor windows, m (0: none)
// louvre-palace.ts:55
inline const Rgb PANEL_FIELD = shade(STONE, 0.86);  // (0.74 when it was flat: the carving now darkens it, LV_FIELD in the shader)
// louvre-palace.ts:56
inline const Rgb PANEL_BOSS = shade(STONE, 1.05);
// louvre-palace.ts:57
constexpr double PANEL_W = 1.3;  // m
// louvre-palace.ts:59
constexpr double ZF = 0.03;
// louvre-palace.ts:60
inline const Rgb GLASS = {0.16, 0.18, 0.2};
// louvre-palace.ts:61
inline const Rgb PANE = {0.27, 0.3, 0.33};
// louvre-palace.ts:63
inline const Rgb FRAME = {0.74, 0.73, 0.69};
// louvre-palace.ts:64
constexpr double WIN_FRAME_W = 0.1;  // the casement frame round the opening, m
// louvre-palace.ts:65
constexpr double WIN_BAR_W = 0.06;  // a glazing bar, m
// louvre-palace.ts:66
constexpr double WIN_PANE_H = 1.2;  // the height of a row of panes, m (0.95 was truer, but 25k of the palace's 115k triangles were window joinery)
// louvre-palace.ts:69
constexpr double DOME_H = 9.6;
// louvre-palace.ts:71
inline const std::vector<P> CC_CORNERS = {{1.3, 0.3}, {15.3, 24.4}, {28.3, 21}, {32.8, 33}};
// louvre-palace.ts:73
constexpr double FRONT_D = 0.8;
// louvre-palace.ts:74
constexpr double FRONT_PED_H = 3.6;
// louvre-palace.ts:76
constexpr int PAV_BANDS = 5;
// louvre-palace.ts:77
constexpr double PAV_BULGE = 0.8;
// louvre-palace.ts:78
constexpr double CHIM_GAP = 17;  // spacing along the wing, m
// louvre-palace.ts:79
constexpr double CHIM_W = 1.1;  // along the wing, m
// louvre-palace.ts:80
constexpr double CHIM_D = 2.6;  // across the wing, m
// louvre-palace.ts:81
constexpr double CHIM_H = 3.4;  // above the ridge, m
// louvre-palace.ts:82
inline const Rgb SLATE = hex("#2b323b");  // (the photographs' blue-grey slate: #50575e read near white on a sunlit slope)
// louvre-palace.ts:83
inline const Rgb LEAD = hex("#696e72");
// louvre-palace.ts:84
inline const Rgb ROSE = hex("#b08f84");
// louvre-palace.ts:85
inline const Rgb DARK = hex("#3a3d3c");
// louvre-palace.ts:86
inline const Rgb GILT = hex("#c09a48");  // the gilded lead of the pavilions' crowns
// louvre-palace.ts:87
inline const Rgb GLAZED = hex("#86aaa2");
// louvre-palace.ts:88
inline const double plain = surfaceTag("stucco");

// louvre-palace.ts:98
inline const std::array<double, 2> FRIEZE_H = {0.35, 1.3};
// louvre-palace.ts:99
// LV = { wall: 0, rust: 1, panel: 2, boss: 3, trim: 4 }
constexpr int LV_wall = 0, LV_rust = 1, LV_panel = 2, LV_boss = 3, LV_trim = 4;

// louvre-palace.ts:101
// the quad just drawn is this kind, whatever its tone
inline void mark(MeshBuilder& q, double kind) {
  for (size_t i = q.uvs.size() - 8; i < q.uvs.size(); i += 2) { q.uvs[i] = -100 - kind; q.uvs[i + 1] = 0; }
}

// louvre-palace.ts:105
// a colour's family: STONE, TRIM, or neither (its tone is a shade of one, so its ratios are the same)
inline int family(double r, double g, double b) {
  if (r <= 0.05) return -1;
  auto near = [&](const Rgb& c) {
    return std::fabs(g / r - c[1] / c[0]) < 0.012 && std::fabs(b / r - c[2] / c[0]) < 0.012;
  };
  return near(STONE) ? LV_wall : near(TRIM) ? LV_trim : -1;
}

// louvre-palace.ts:110
inline void stonework(MeshBuilder& out, size_t v0, size_t i0) {
  const size_t n = out.vertexCount() - v0;
  std::vector<int> up(n);
  for (size_t i = 0; i < n; i++) up[i] = (int)i;
  auto root = [&](int i) {
    while (up[i] != i) { up[i] = up[up[i]]; i = up[i]; }
    return i;
  };
  for (size_t t = i0; t < out.indices.size(); t += 3) {
    const int a = root((int)out.indices[t] - (int)v0);
    up[root((int)out.indices[t + 1] - (int)v0)] = a;
    up[root((int)out.indices[t + 2] - (int)v0)] = a;
  }
  std::map<int, std::vector<size_t>> faces;
  for (size_t i = 0; i < n; i++) faces[root((int)i)].push_back(i + v0);
  const double tag = surfaceTag("ashlar");
  for (auto& kv : faces) {
    const std::vector<size_t>& vs = kv.second;
    const size_t k0 = vs[0];
    if (out.colors[k0 * 4 + 3] != FIXED) continue;
    double kind = out.uvs[k0 * 2] <= -100 ? -100 - out.uvs[k0 * 2]
                                          : (double)family(out.colors[k0 * 4], out.colors[k0 * 4 + 1], out.colors[k0 * 4 + 2]);
    if (kind < 0) continue;
    const double nx = out.normals[k0 * 3], ny = out.normals[k0 * 3 + 1], nz = out.normals[k0 * 3 + 2];
    const bool flat = std::fabs(ny) > 0.7;
    if (flat && kind == LV_trim) kind = LV_wall;
    const double tl = jsOr1(jsHypot({nx, nz})), tx = -nz / tl, tz = nx / tl;
    double u0 = INFINITY, u1 = -INFINITY, y0 = INFINITY, y1 = -INFINITY;
    for (size_t v : vs) {
      const double u = out.positions[v * 3] * tx + out.positions[v * 3 + 2] * tz, y = out.positions[v * 3 + 1];
      u0 = jsMin(u0, u); u1 = jsMax(u1, u); y0 = jsMin(y0, y); y1 = jsMax(y1, y);
    }
    const double W = jsMin(99, jsRound((u1 - u0) * 10)), H = jsMin(599, jsRound((y1 - y0) * 10));
    // a long low band of plain stone (a frieze, an apron under the windows) is carved like the trim's
    if (kind == LV_wall && !flat && y1 - y0 >= FRIEZE_H[0] && y1 - y0 <= FRIEZE_H[1] && u1 - u0 > 4 * (y1 - y0)) kind = LV_trim;
    for (size_t v : vs) {
      const double u = flat ? 0 : out.positions[v * 3] * tx + out.positions[v * 3 + 2] * tz - u0;
      const double y = flat ? 0 : out.positions[v * 3 + 1] - y0;
      out.uvs[v * 2] = -(kind + 1) * 10000 + jsMin(u, 99.99) + 100 * (flat ? 0 : W);
      out.uvs[v * 2 + 1] = jsMin(y, 99.99) + 100 * (flat ? 0 : H);
      out.colors[v * 4 + 3] = tag;
    }
  }
}

// louvre-palace.ts:147
constexpr double LOW = -5;

// louvre-palace.ts:10 (const UV: the quad's corners, bl, br, tr, tl)
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// Math.PI (V8 double)
constexpr double JS_PI = 3.141592653589793;

// louvre-palace.ts:152
constexpr double RICHELIEU_PASSAGE_X = -2.4;
// louvre-palace.ts:153
constexpr double RICHELIEU_PASSAGE_S = 87.2;
// louvre-palace.ts:155
constexpr double COL_R = 0.5;  // column radius, m
// louvre-palace.ts:156
constexpr double COL_SPREAD = 0.8;  // each column of a pair, from the pier's centre, m
// louvre-palace.ts:157
constexpr double COL_OUT = 0.9;  // how far the columns stand proud of the wall, m
// louvre-palace.ts:158
constexpr double COL_TOP = 9.4;  // top of the shaft, under the entablature (cornice at 9.5), m
// louvre-palace.ts:160
constexpr double BAL_Y = 1.2;  // the balustrade's base, m (the paving is near +1 round the palace)
// louvre-palace.ts:162
constexpr double GATE_CLEAR = 0.4;
// louvre-palace.ts:164
constexpr double ATTIC_FIG_H = 2.6;
// louvre-palace.ts:166
constexpr double BOLL_Z = -3.2;  // how far out from the arcade front, m
// louvre-palace.ts:167
constexpr double BOLL_GAP = 5;  // spacing along the front, m
// louvre-palace.ts:168
constexpr double BOLL_R = 0.13;  // post radius, m
// louvre-palace.ts:169
constexpr double BOLL_H = 0.9;  // post height above the paving, m
// louvre-palace.ts:171
constexpr double LAMP_GAP = 10;  // spacing along the front, m (offset half a gap from the bollards' line)
// louvre-palace.ts:172
constexpr double LAMP_R = 0.09;  // pole radius at its foot, m
// louvre-palace.ts:173
constexpr double LAMP_TIP_R = 0.05;  // pole radius under the lantern, m (the pole tapers)
// louvre-palace.ts:174
constexpr double LAMP_H = 3.4;  // pole height above the paving, m
// louvre-palace.ts:175
constexpr double LAMP_TOP = 0.75;  // lantern height on the pole, m
// louvre-palace.ts:176
constexpr double LAMP_LANTERN_R = 0.19;  // lantern half-width at its middle, m
// louvre-palace.ts:177
constexpr double LAMP_PLINTH = 0.32;  // square plinth width and height, m
// louvre-palace.ts:178
constexpr double LAMP_COLLAR_H = 0.1;  // collar where the pole meets the lantern, m
// louvre-palace.ts:179
constexpr double LAMP_CAP_R = 0.27;  // flared cap half-width, m
// louvre-palace.ts:180
constexpr double LAMP_FINIAL_H = 0.22;  // finial above the cap, m
// louvre-palace.ts:181
constexpr int LAMP_SIDES = 6;  // the pole's and collar's sides
// louvre-palace.ts:182
inline const Rgb LAMP_GLASS = {0.85, 0.8, 0.62};  // lantern glass, warm

// louvre-palace.ts:186
// One lamp post at (x, z) standing on y0: plinth, tapering pole, collar, glazed lantern, flared cap and finial.
inline void lampPost(MeshBuilder& q, double x, double z, double y0) {
  const double ph = LAMP_PLINTH / 2;
  box(q, x, y0 + ph / 2, z, ph, ph / 2, ph, {0.62, 0.6, 0.56}, plain);
  const double pole0 = y0 + LAMP_PLINTH, pole1 = y0 + LAMP_H;
  prism(q, x, z, pole0, pole1, LAMP_R, LAMP_SIDES, DARK, plain, LAMP_TIP_R);
  prism(q, x, z, pole1, pole1 + LAMP_COLLAR_H, LAMP_TIP_R * 1.8, LAMP_SIDES, DARK, plain, LAMP_TIP_R * 1.8);
  const double lant0 = pole1 + LAMP_COLLAR_H, lant1 = lant0 + LAMP_TOP;
  prism(q, x, z, lant0, lant1, LAMP_LANTERN_R, 4, LAMP_GLASS, plain, LAMP_LANTERN_R * 0.8, true, JS_PI / 4);
  prism(q, x, z, lant1, lant1 + 0.08, LAMP_CAP_R, 4, DARK, plain, LAMP_CAP_R * 0.7, true, JS_PI / 4);
  prism(q, x, z, lant1 + 0.08, lant1 + 0.08 + LAMP_FINIAL_H, LAMP_CAP_R * 0.25, 4, DARK, plain, 0.02);
}

// louvre-palace.ts:190 Everything is drawn in a frame of its own (x along, −z out) and set into the plan by this, a turn about y.
// q.signs and q.clocks (the hands) are carried, turned the same way.
inline void into(MeshBuilder& out, const MeshBuilder& q, const P& a, double c, double s) {
  const size_t base = out.vertexCount();
  const size_t n = q.positions.size();
  for (size_t i = 0; i < n; i += 3) {
    const double x = q.positions[i], z = q.positions[i + 2];
    out.positions.insert(out.positions.end(), {a[0] + x * c - z * s, q.positions[i + 1], a[1] + x * s + z * c});
    const double nx = q.normals[i], nz = q.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * c - nz * s, q.normals[i + 1], nx * s + nz * c});
  }
  for (double v : q.uvs) out.uvs.push_back(v);
  for (double v : q.colors) out.colors.push_back(v);
  for (uint32_t i : q.indices) out.indices.push_back((uint32_t)base + i);
  { const double th = jsAtan2(s, c);  // :213 (signs and clock hands are not geometry: they go with it, turned the same way)
    for (const PlacedSign& g : q.signs) { PlacedSign o = g; o.x = a[0] + g.x * c - g.z * s; o.z = a[1] + g.x * s + g.z * c; o.heading = g.heading - th; out.signs.push_back(o); } }
  for (const ClockReq& k : q.clocks) {  // :214 clock hands are not geometry: they go with it, turned the same way
    ClockReq o = k; o.x = a[0] + k.x * c - k.z * s; o.z = a[1] + k.x * s + k.z * c; o.nx = k.nx * c - k.nz * s; o.nz = k.nx * s + k.nz * c;
    out.clocks.push_back(o);
  }
}

// louvre-palace.ts:200 A wall from A to B, its outside on the right as you walk it: `draw` makes it on z = 0, x from 0 to L.
inline void along(MeshBuilder& out, const P& A, const P& B, const std::function<void(MeshBuilder&, double)>& draw) {
  const double L = jsHypot({B[0] - A[0], B[1] - A[1]});
  MeshBuilder q;
  draw(q, L);
  into(out, q, A, (B[0] - A[0]) / L, (B[1] - A[1]) / L);
}

// louvre-palace.ts:208 A strip standing `d` proud of the wall: its face, its two sides, its top.
inline void fin(MeshBuilder& q, double x0, double x1, double y0, double y1, double d, const Rgb& c) {
  q.quad({{{x0, y0, -d}, {x1, y0, -d}, {x1, y1, -d}, {x0, y1, -d}}}, {0, 0, -1}, UV, c, FIXED);
  q.quad({{{x0, y0, 0}, {x0, y0, -d}, {x0, y1, -d}, {x0, y1, 0}}}, {-1, 0, 0}, UV, shade(c, 0.9), FIXED);
  q.quad({{{x1, y0, -d}, {x1, y0, 0}, {x1, y1, 0}, {x1, y1, -d}}}, {1, 0, 0}, UV, shade(c, 0.9), FIXED);
  q.quad({{{x0, y1, -d}, {x1, y1, -d}, {x1, y1, 0}, {x0, y1, 0}}}, {0, 1, 0}, UV, shade(c, 1.04), FIXED);
}

// louvre-palace.ts:215 A cornice: the fin that overhangs, its underside shaded.
inline void cornice(MeshBuilder& q, double x0, double x1, double y0, double y1, double d, const Rgb& c) {
  fin(q, x0, x1, y0, y1, d, c);
  q.quad({{{x0, y0, 0}, {x1, y0, 0}, {x1, y0, -d}, {x0, y0, -d}}}, {0, -1, 0}, UV, shade(c, 0.6), FIXED);
}

// louvre-palace.ts:220 A window: a surround, a pane, its glazing bars.
inline void win(MeshBuilder& q, double x, double y, double w, double h, bool bars = true) {
  palaces::rectOn(q, Face::mz, 0, x - w / 2 - 0.28, x + w / 2 + 0.28, y - 0.25, y + h + 0.25, TRIM, 0.04);
  if (WIN_REVEAL > 0) palaces::rectOn(q, Face::mz, 0, x - w / 2 - WIN_REVEAL, x + w / 2 + WIN_REVEAL, y - WIN_REVEAL * 0.5, y + h + WIN_REVEAL, DEEP, 0.055);
  palaces::rectOn(q, Face::mz, 0, x - w / 2, x + w / 2, y, y + h, GLASS, 0.07);
  if (bars) {
    // the painted casement: the frame round the opening, the meeting stiles, a glazing bar every WIN_PANE_H
    const double f = WIN_FRAME_W;
    // (no head or sill rail: against the surround they did not read, and they were 4 of a window's 22 triangles)
    palaces::rectOn(q, Face::mz, 0, x - w / 2, x - w / 2 + f, y, y + h, FRAME, 0.09);
    palaces::rectOn(q, Face::mz, 0, x + w / 2 - f, x + w / 2, y, y + h, FRAME, 0.09);
    palaces::rectOn(q, Face::mz, 0, x - f * 0.8, x + f * 0.8, y, y + h, FRAME, 0.09);
    const double n = jsMax(2, jsRound(h / WIN_PANE_H));
    for (double i = 1; i < n; i++) {
      const double yy = y + (h * i) / n;
      palaces::rectOn(q, Face::mz, 0, x - w / 2, x + w / 2, yy - WIN_BAR_W / 2, yy + WIN_BAR_W / 2, FRAME, 0.09);
    }
  }
}

// louvre-palace.ts:245 The joinery of an arched window drawn by archOn (same x, y, w, h).
inline void archBars(MeshBuilder& q, double x, double y, double w, double h) {
  const double spring = y + jsMax(0, h - w / 2);
  palaces::rectOn(q, Face::mz, 0, x - WIN_FRAME_W * 0.8, x + WIN_FRAME_W * 0.8, y, spring + w / 2 - 0.1, FRAME, 0.09);
  palaces::rectOn(q, Face::mz, 0, x - w / 2, x + w / 2, spring - WIN_BAR_W, spring + WIN_BAR_W, FRAME, 0.09);
  const double n = jsMax(1, jsRound((spring - y) / WIN_PANE_H));
  for (double i = 1; i < n; i++) {
    const double yy = y + ((spring - y) * i) / n;
    palaces::rectOn(q, Face::mz, 0, x - w / 2, x + w / 2, yy - WIN_BAR_W / 2, yy + WIN_BAR_W / 2, FRAME, 0.09);
  }
}

// louvre-palace.ts:257 A short figure on the string or the balustrade: a mass, shoulders, a head.
inline void fig(MeshBuilder& q, double x, double y, double z, double h, const Rgb& c) {
  prism(q, x, z, y, y + h * 0.74, h * 0.15, 5, shade(c, 0.94), plain, h * 0.11);
  prism(q, x, z, y + h * 0.74, y + h, h * 0.075, 5, c, plain, h * 0.05);
}

// louvre-palace.ts:263 The balustrade along x0..x1 on a wall's top.
inline void balus(MeshBuilder& q, double x0, double x1, double y, double pitch = 4.2) {
  fin(q, x0, x1, y, y + 0.25, 0.25, TRIM);
  palaces::rectOn(q, Face::mz, 0, x0, x1, y + 0.25, y + 0.95, DEEP, 0.08);
  const double n = jsMax(1, jsRound((x1 - x0) / 0.75));
  // (the balusters, on the wall's face, wider apart than the real ones and two triangles each)
  for (double i = 0; i < n; i++) palaces::rectOn(q, Face::mz, 0, x0 + ((i + 0.5) * (x1 - x0)) / n - 0.11, x0 + ((i + 0.5) * (x1 - x0)) / n + 0.11, y + 0.25, y + 0.95, TRIM, 0.13);
  fin(q, x0, x1, y + 0.95, y + 1.15, 0.28, TRIM);
  const double m = jsMax(1, jsRound((x1 - x0) / pitch));
  for (double i = 0; i <= m; i++) {
    const double x = x0 + ((x1 - x0) * i) / m;
    fin(q, x - 0.25, x + 0.25, y, y + 1.3, 0.3, TRIM);
  }
}

// louvre-palace.ts:276 Stone lucarne on a roof's slope.
inline void dormer(MeshBuilder& q, double x, double y, double z, double w = 1.5, double h = 2.6) {
  block(q, x - w / 2 - 0.3, x + w / 2 + 0.3, z, z + 1.6, y, y + h, TRIM);
  q.quad({{{x - w / 2, y + 0.3, z - 0.04}, {x + w / 2, y + 0.3, z - 0.04}, {x + w / 2, y + h - 0.4, z - 0.04}, {x - w / 2, y + h - 0.4, z - 0.04}}}, {0, 0, -1}, UV, GLASS, FIXED);
  q.quad({{{x - w / 2 - 0.5, y + h, z}, {x + w / 2 + 0.5, y + h, z}, {x, y + h + 1, z}, {x, y + h + 1, z}}}, {0, 0, -1}, UV, TRIM, FIXED);
  q.quad({{{x - w / 2 - 0.5, y + h, z}, {x, y + h + 1, z}, {x, y + h + 1, z + 1.6}, {x - w / 2 - 0.5, y + h, z + 1.6}}}, {-0.5, 0.8, 0}, UV, SLATE, FIXED);
  q.quad({{{x, y + h + 1, z}, {x + w / 2 + 0.5, y + h, z}, {x + w / 2 + 0.5, y + h, z + 1.6}, {x, y + h + 1, z + 1.6}}}, {0.5, 0.8, 0}, UV, SLATE, FIXED);
}

// louvre-palace.ts:292
struct Gate { double x, w, crown; };
// the TS Gate with the depth and open flag ground() adds
struct Opening { double x, w, crown, depth; bool open; };
// louvre-palace.ts:298 (the blind arches ground() takes)
struct Blind { double x, w, crown, depth; };
// louvre-palace.ts:340 the TS `type Face`: a storey's front (renamed, Face is the kit's enum)
using FaceFn = std::function<void(MeshBuilder&, double, const std::vector<Gate>&, double)>;

// louvre-palace.ts:294 The spans of a course from y to y1 that run clear of the arches cut through the wall.
template <class G>
inline double halfAt(const G& h, double yy) {
  const double r = h.w / 2, spring = h.crown - r;
  return yy > h.crown ? 0 : yy <= spring ? r : std::sqrt(jsMax(0, r * r - (yy - spring) * (yy - spring)));
}
template <class G>
inline std::vector<std::pair<double, double>> clearRuns(double L, const std::vector<G>& holes, double y, double y1) {
  std::vector<std::pair<double, double>> cuts;
  for (const G& h : holes) {
    const double m = jsMax(halfAt(h, y), halfAt(h, y1));
    const std::pair<double, double> c{h.x - jsMax(halfAt(h, y), halfAt(h, y1)) - 0.12, h.x + m + 0.12};
    if (c.second - c.first > 0.3) cuts.push_back(c);
  }
  std::stable_sort(cuts.begin(), cuts.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  std::vector<std::pair<double, double>> out;
  double at = 0;
  for (const auto& c : cuts) {
    if (c.first > at + 0.05) out.push_back({at, c.first});
    at = jsMax(at, c.second);
  }
  if (at < L - 0.05) out.push_back({at, L});
  return out;
}

// louvre-palace.ts:309 Banded rustication from y0 to y1 on a face 0..L.
template <class G>
inline void rusticate(MeshBuilder& q, double L, double y0, double y1, const std::vector<G>& holes) {
  for (double y = y0 + RUST_COURSE - RUST_BAND_H; y + RUST_BAND_H < y1; y += RUST_COURSE) {
    for (const auto& ab : clearRuns(L, holes, y - RUST_CHAN_H, y + RUST_BAND_H)) {
      palaces::rectOn(q, Face::mz, 0, ab.first, ab.second, y, y + RUST_BAND_H, RUST, RUST_D);
      mark(q, LV_rust);
      palaces::rectOn(q, Face::mz, 0, ab.first, ab.second, y - RUST_CHAN_H, y, JOINT, RUST_D * 0.5);
    }
  }
}

// louvre-palace.ts:319 A carved panel on a pier: the moulded frame, the sunk field, the boss in the middle (a lozenge).
inline void panel(MeshBuilder& q, double x, double y0, double y1, double w = PANEL_W) {
  palaces::rectOn(q, Face::mz, 0, x - w / 2, x + w / 2, y0, y1, TRIM, 0.04);
  palaces::rectOn(q, Face::mz, 0, x - w / 2 + 0.14, x + w / 2 - 0.14, y0 + 0.14, y1 - 0.14, PANEL_FIELD, 0.06);
  mark(q, LV_panel);
  const double ym = (y0 + y1) / 2, r = jsMin(w * 0.3, (y1 - y0) * 0.22);
  q.quad({{{x, ym - r * 1.3, -0.08}, {x + r, ym, -0.08}, {x, ym + r * 1.3, -0.08}, {x - r, ym, -0.08}}}, {0, 0, -1}, UV, PANEL_BOSS, FIXED);
  mark(q, LV_boss);
}

// (helper) any gate whose span, widened by `extra`, covers x
inline bool nearGate(const std::vector<Gate>& g, double x, double extra) {
  for (const Gate& h : g) if (std::fabs(h.x - x) < h.w / 2 + extra) return true;
  return false;
}

// louvre-palace.ts:326 The ground storey up to `top`: a wall from LOW with every arch in it, the decorative ones `depth` deep
// to a dark back, the gates open through it.
inline void ground(MeshBuilder& q, double L, double top, const std::vector<Gate>& gates, double D,
                   const std::vector<Blind>& blind = {}, const Rgb& c = STONE,
                   const std::optional<std::array<double, 2>>& rust = std::nullopt) {
  std::vector<Opening> all;
  for (const Gate& g : gates) all.push_back({g.x, g.w, g.crown, D / 2, true});
  for (const Blind& b : blind) {
    bool hit = false;
    for (const Gate& g : gates) if (std::fabs(g.x - b.x) < g.w / 2 + b.w / 2 + 0.6) { hit = true; break; }
    if (!hit) all.push_back({b.x, b.w, b.crown, b.depth, false});
  }
  std::stable_sort(all.begin(), all.end(), [](const Opening& a, const Opening& b) { return a.x < b.x; });
  double x = 0;
  for (size_t i = 0; i < all.size(); i++) {
    const Opening& a = all[i];
    const bool hasNext = i + 1 < all.size();
    const double end = hasNext ? (a.x + a.w / 2 + all[i + 1].x - all[i + 1].w / 2) / 2 : L;
    palaces::arcade(q, 0, x, end, LOW, top, {a.x}, a.w, a.crown - LOW, a.depth, c, DEEP,
                    a.open ? std::nullopt : std::optional<Rgb>(GLASS), a.open ? 8 : 4);
    x = end;
  }
  if (x < L) q.quad({{{x, LOW, 0}, {L, LOW, 0}, {L, top, 0}, {x, top, 0}}}, {0, 0, -1}, UV, c, FIXED);
  if (rust) rusticate(q, L, (*rust)[0], (*rust)[1], all);
}

// louvre-palace.ts:362 Lefuel's front on the Cour Napoléon and the Carrousel: the arcade, statues on the string, tall
// pedimented windows, balustrade.
inline FaceFn napoleon(bool statues) {
  return [statues](MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
    const double n = jsMax(1, jsRound(L / 6.8));
    const double bay = L / n;
    const size_t nN = (size_t)n;
    std::vector<double> xs;
    for (size_t i = 0; i < nN; i++) xs.push_back(((double)i + 0.5) * bay);
    std::vector<Blind> blind;
    for (double x : xs) blind.push_back({x, 3.7, 8.8, 1.3});
    ground(q, L, 21, g, D, blind);
    for (double x : xs) {
      if (!nearGate(g, x, 1.5)) palaces::archRing(q, 0, x, 8.8 - 1.85, 1.85, 2.2, 0.12, TRIM, BAND, 4);
    }
    cornice(q, 0, L, 9.5, 10.4, 0.55, TRIM);
    // (the balustrade, the bollards and the lamps stop at a gate: run across it, the balustrade stood in the Passage
    //  Richelieu's arch and the rider went through it, owner 2026-12-08)
    if (statues) {
      double x0 = 0;
      std::vector<Gate> sorted = g;
      std::stable_sort(sorted.begin(), sorted.end(), [](const Gate& a, const Gate& b) { return a.x < b.x; });
      for (const Gate& h : sorted) {
        const double a = h.x - h.w / 2 - GATE_CLEAR;
        if (a > x0 + 0.5) balus(q, x0, a, BAL_Y, bay * 2);
        x0 = jsMax(x0, h.x + h.w / 2 + GATE_CLEAR);
      }
      if (L > x0 + 0.5) balus(q, x0, L, BAL_Y, bay * 2);
    }
    if (statues) for (double x = BOLL_GAP / 2; x < L; x += BOLL_GAP) if (!nearGate(g, x, GATE_CLEAR)) prism(q, x, BOLL_Z, BAL_Y - 0.2, BAL_Y - 0.2 + BOLL_H, BOLL_R, 8, DARK, plain, BOLL_R);
    // the lamp posts (owner photo): a stone plinth, a tapering black pole with a collar, and a glazed lantern under a flared cap and finial
    if (statues) for (double x = LAMP_GAP / 2; x < L; x += LAMP_GAP) if (!nearGate(g, x, GATE_CLEAR)) lampPost(q, x, BOLL_Z, BAL_Y - 0.2);
    for (size_t i = 0; i < xs.size(); i++) {
      const double x = xs[i];
      win(q, x, 11.5, 2.2, 5.6);
      if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - 1.7, x + 1.7, 17.4, 1, 0.3, TRIM);
      else palaces::segmentOn(q, Face::mz, 0, x, 17.4, 3.3, 0.9, TRIM, 0.3);
      // the piers between: rusticated every other, the great men in front of them
      if (i + 1 < nN) {
        const double xp = x + bay / 2;
        if (i % 3 == 2) fin(q, xp - 1, xp + 1, 10.4, 19.4, 0.3, BAND);
        else if (statues) {
          panel(q, xp, 14.8, 18.9);
          block(q, xp - 0.45, xp + 0.45, -0.95, 0, 10.4, 11, TRIM);
          fig(q, xp, 11, -0.55, 3.2, TRIM);
          ColumnOpts co;
          co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = plain; co.trim = TRIM;
          for (double s : {-COL_SPREAD, COL_SPREAD}) classicalColumn(q, xp + s, -COL_OUT, LOW, COL_TOP, COL_R, shade(STONE, 1.08), co);
        }
      }
    }
    cornice(q, 0, L, 19.4, 20.5, 0.8, TRIM);
    balus(q, 0, L, 20.5, bay * 2);
    // the attic's great men: one on each pier above the cornice (reference: ref4, statues over the windows)
    if (statues) for (size_t i = 0; i < xs.size(); i++) if (i + 1 < nN && i % 3 != 2) fig(q, xs[i] + bay / 2, 20.5, -0.55, ATTIC_FIG_H, TRIM);
  };
}

// louvre-palace.ts:401 The Rue de Rivoli, and whatever is not meant to be looked at.
inline void rivoli(MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
  const double n = jsMax(1, jsRound(L / 5.6));
  const double bay = L / n;
  const std::vector<Blind> blind;
  ground(q, L, 20, g, D, blind, STONE, std::optional<std::array<double, 2>>(std::array<double, 2>{0.3, 7.1}));
  for (size_t i = 0; i < (size_t)n; i++) {
    const double x = ((double)i + 0.5) * bay;
    if (nearGate(g, x, 1.6)) { win(q, x, 14.8, 1.9, 3.1); continue; }
    if (ARCH_REVEAL > 0) palaces::archOn(q, Face::mz, 0, x, 1.4 - ARCH_REVEAL * 0.5, 2.5 + 2 * ARCH_REVEAL, 5.2 + ARCH_REVEAL * 1.5, DEEP, 0.055);
    palaces::archOn(q, Face::mz, 0, x, 1.4, 2.5, 5.2, GLASS);
    // the carved panels on the pier to the right, both storeys (not behind a pilaster, nor beside a gate)
    const double xp = x + bay / 2;
    if (i + 1 < (size_t)n && (i + 1) % 3 != 0 && !nearGate(g, xp, 2.4)) { panel(q, xp, 8.6, 12.6); panel(q, xp, 14.9, 17.7); }
    win(q, x, 8.4, 2, 4.6, false);
    if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - 1.5, x + 1.5, 13.1, 0.8, 0.25, TRIM);
    win(q, x, 14.8, 1.9, 3.1, false);
    if (i % 3 == 0) fin(q, x - bay / 2 - 0.35, x - bay / 2 + 0.35, 7.3, 18.8, 0.22, BAND);
  }
  cornice(q, 0, L, 7.1, 7.5, 0.3, TRIM);
  cornice(q, 0, L, 18.8, 20, 0.8, TRIM);
}

// louvre-palace.ts:426 A court's walls: unseen but from above and across a roof.
inline void inner(MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
  const double n = jsMax(1, jsRound(L / 7));
  const std::vector<Blind> blind;
  ground(q, L, 20, g, D, blind, COURT);
  for (size_t i = 0; i < (size_t)n; i++) {
    const double x = ((double)i + 0.5) * (L / n);
    if (nearGate(g, x, 1.6)) continue;
    win(q, x, 3, 2.2, 5);
    win(q, x, 11, 2.2, 5.5);
  }
  cornice(q, 0, L, 18.8, 20, 0.6, TRIM);
}

// louvre-palace.ts:425 The Grande Galerie to the Seine: rusticated mezzanine and ground floor, a giant order in pairs.
inline void seine(MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
  const double bay = 7.6;
  const double n = jsMax(1, jsRound(L / bay));
  const double b = L / n;
  ground(q, L, 20.5, g, D, {});
  // (the courses and the string stop at a gate's arch: run straight along the wall they drew lines across the Guichets du Carrousel's openings)
  // louvre-palace.ts:433 local runs(): no 0.05 slack, unlike clearRuns
  auto runs = [&](double y, double y1) {
    std::vector<std::pair<double, double>> cuts;
    for (const Gate& h : g) {
      const double m = jsMax(halfAt(h, y), halfAt(h, y1));
      cuts.push_back({h.x - jsMax(halfAt(h, y), halfAt(h, y1)) - 0.12, h.x + m + 0.12});
    }
    std::vector<std::pair<double, double>> kept;
    for (const auto& c : cuts) if (c.second - c.first > 0.3) kept.push_back(c);
    std::stable_sort(kept.begin(), kept.end(), [](const auto& a, const auto& b2) { return a.first < b2.first; });
    std::vector<std::pair<double, double>> out;
    double at = 0;
    for (const auto& c : kept) {
      if (c.first > at) out.push_back({at, c.first});
      at = jsMax(at, c.second);
    }
    if (at < L) out.push_back({at, L});
    return out;
  };
  for (double y = 2; y < 8.4; y += 1) for (const auto& ab : runs(y, y + 0.09)) palaces::rectOn(q, Face::mz, 0, ab.first, ab.second, y, y + 0.09, JOINT, 0.025);
  for (size_t i = 0; i < (size_t)n; i++) {
    const double x = ((double)i + 0.5) * b;
    const bool hit = nearGate(g, x, 2);
    if (!hit && ARCH_REVEAL > 0) palaces::archOn(q, Face::mz, 0, x, 1.5 - ARCH_REVEAL * 0.5, 2.6 + 2 * ARCH_REVEAL, 4.4 + ARCH_REVEAL * 1.5, DEEP, 0.055);
    if (!hit) palaces::archOn(q, Face::mz, 0, x, 1.5, 2.6, 4.4, GLASS);
    if (!hit) palaces::rectOn(q, Face::mz, 0, x - 0.9, x + 0.9, 6.2, 8, GLASS, 0.06);
    bool tall = false;
    for (const Gate& h : g) if (std::fabs(h.x - x) < h.w / 2 + 1.2 && h.crown > 10) { tall = true; break; }
    if (!tall) win(q, x, 10.2, 2.4, 6);
    if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - b * 0.45, x + b * 0.45, 19.9, 1.7, 0.5, TRIM);
    else palaces::segmentOn(q, Face::mz, 0, x, 19.9, b * 0.9, 1.5, TRIM, 0.5);
    for (double s : {-0.42, -0.26, 0.26, 0.42}) {
      const double px = x + s * b;
      double foot = 8.8;
      for (const Gate& h : g) if (std::fabs(h.x - px) < h.w / 2 + 0.3) foot = jsMax(foot, h.crown + 0.4);
      fin(q, px - 0.3, px + 0.3, foot, 18.8, 0.3, TRIM);
    }
  }
  for (const auto& ab : runs(8.6, 9.2)) cornice(q, ab.first, ab.second, 8.6, 9.2, 0.5, TRIM);
  cornice(q, 0, L, 18.7, 19.9, 0.8, TRIM);
}

// louvre-palace.ts:458 The Cour Carrée: three tiers of pilasters, windows with pediments, a frontispiece in the middle.
inline FaceFn courCarree(double y0) {
  return [y0](MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
    const double n = jsMax(1, jsRound(L / 6.3));
    const double b = L / n;
    ground(q, L, 24, g, D, {}, STONE);
    for (size_t i = 0; i < (size_t)n; i++) {
      const double x = ((double)i + 0.5) * b;
      const bool mid = std::fabs(x - L / 2) < 9.5;
      if (!nearGate(g, x, 1.6)) { palaces::archOn(q, Face::mz, 0, x, y0, 2.6, 5.2, GLASS); archBars(q, x, y0, 2.6, 5.2); }
      win(q, x, y0 + 7, 2.2, 4.9);
      if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - 1.6, x + 1.6, y0 + 12.05, 0.9, 0.25, TRIM);
      else palaces::segmentOn(q, Face::mz, 0, x, y0 + 12.05, 3.2, 0.8, TRIM, 0.25);
      win(q, x, y0 + 15.25, 1.8, 2.2);
      if (!mid) {
        const double xp = x - b / 2;
        fin(q, xp - 0.34, xp + 0.34, y0 - 0.4, y0 + 6, 0.24, TRIM);
        fin(q, xp - 0.3, xp + 0.3, y0 + 6.6, y0 + 13.8, 0.22, TRIM);
        fin(q, xp - 0.26, xp + 0.26, y0 + 14.4, y0 + 18.6, 0.2, TRIM);
      }
    }
    cornice(q, 0, L, y0 + 5.8, y0 + 6.5, 0.4, TRIM);
    cornice(q, 0, L, y0 + 13.5, y0 + 14.3, 0.4, TRIM);
    cornice(q, 0, L, y0 + 18.6, y0 + 19.8, 0.8, TRIM);
    balus(q, 0, L, y0 + 19.8, b * 2);
    // the frontispiece: four columns on each tier and the pediment over the attic
    const double m = L / 2;
    fin(q, m - 9.5, m + 9.5, y0 - 1, y0 + 18.6, FRONT_D, COURT);
    // its three bays on each tier: the arched door and windows below, tall windows with pediments over them, the attic's
    for (double dx : {-5.5, 0.0, 5.5}) {
      const double x = m + dx, d = FRONT_D + 0.06;
      palaces::archOn(q, Face::mz, 0, x, y0, dx == 0 ? 3.2 : 2.4, 5.2, GLASS, d);
      if (dx != 0) archBars(q, x, y0, 2.4, 5.2);
      palaces::rectOn(q, Face::mz, 0, x - 1.4, x + 1.4, y0 + 6.75, y0 + 12.15, TRIM, d);
      palaces::rectOn(q, Face::mz, 0, x - 1.1, x + 1.1, y0 + 7, y0 + 11.9, GLASS, d + 0.02);
      if (dx == 0) palaces::pedimentOn(q, Face::mz, 0, x - 1.9, x + 1.9, y0 + 12.15, 1.0, d + 0.3, TRIM);
      else palaces::segmentOn(q, Face::mz, 0, x, y0 + 12.15, 3.6, 0.9, TRIM, d + 0.3);
      palaces::rectOn(q, Face::mz, 0, x - 0.9, x + 0.9, y0 + 15.2, y0 + 17.6, GLASS, d);
    }
    // the cornices carried round it, and the pediment over the attic with its raking cornices
    fin(q, m - 9.9, m + 9.9, y0 + 5.8, y0 + 6.5, FRONT_D + 0.45, TRIM);
    fin(q, m - 9.9, m + 9.9, y0 + 13.5, y0 + 14.3, FRONT_D + 0.45, TRIM);
    fin(q, m - 10.2, m + 10.2, y0 + 18.6, y0 + 19.8, FRONT_D + 0.6, TRIM);
    fin(q, m - 9.5, m + 9.5, y0 + 19.8, y0 + 20.1, FRONT_D, COURT);
    palaces::pedimentOn(q, Face::mz, 0, m - 10.4, m + 10.4, y0 + 19.8, FRONT_PED_H, FRONT_D + 0.5, TRIM);
    // a figure group massed in the tympanum
    palaces::rectOn(q, Face::mz, 0, m - 3.5, m + 3.5, y0 + 20.3, y0 + 21.5, shade(TRIM, 0.85), FRONT_D + 0.25);
    palaces::rectOn(q, Face::mz, 0, m - 1.4, m + 1.4, y0 + 21.5, y0 + 22.6, shade(TRIM, 0.85), FRONT_D + 0.25);
    // the coupled columns of the two orders, on their pedestals, standing clear of it
    for (double s : {-8.2, -2.8, 2.8, 8.2}) {
      const double z = -FRONT_D - 0.55;
      block(q, m + s - 0.6, m + s + 0.6, z - 0.6, z + 0.6, y0 - 0.4, y0 + 0.5, TRIM);
      ColumnOpts co1;
      co1.order = ColumnOrder::corinthian; co1.tier = ColumnTier::mid; co1.heading = JS_PI;
      classicalColumn(q, m + s, z, y0 + 0.5, y0 + 5.8, 0.4, TRIM, co1);
      block(q, m + s - 0.55, m + s + 0.55, z - 0.55, z + 0.55, y0 + 6.5, y0 + 7.1, TRIM);
      ColumnOpts co2;
      co2.order = ColumnOrder::corinthian; co2.tier = ColumnTier::mid; co2.heading = JS_PI;
      classicalColumn(q, m + s, z, y0 + 7.1, y0 + 13.5, 0.36, TRIM, co2);
    }
  };
}

// louvre-palace.ts:530 A face drawn only between `c0` from its start and `c1` from its end (the court's corners).
inline FaceFn between(FaceFn face, double c0, double c1, double wallH = 24) {
  return [face, c0, c1, wallH](MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
    MeshBuilder part;
    std::vector<Gate> shifted;
    for (const Gate& k : g) shifted.push_back({k.x - c0, k.w, k.crown});
    face(part, jsMax(1, L - c0 - c1), shifted, D);
    into(q, part, {c0, 0}, 1, 0);
    // the plain wall still runs on past the corners: the building's skin, and without it you see inside
    if (c0 > 0) ground(q, c0, wallH, {}, D, {}, STONE);
    if (c1 > 0) {
      MeshBuilder end;
      ground(end, c1, wallH, {}, D, {}, STONE);
      into(q, end, {L - c1, 0}, 1, 0);
    }
  };
}

// louvre-palace.ts:538 A medallion on the wall: a round frame proud of it and its dark field.
inline void medallion(MeshBuilder& q, double x, double y, double r) {
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * JS_PI * 2, a1 = ((double)(i + 1) / n) * JS_PI * 2;
    auto PP = [&](double a, double rr, double d) -> V3 { return {x + jsCos(a) * rr, y + jsSin(a) * rr, -d}; };
    q.quad({{PP(a0, r * 0.72, 0.14), PP(a1, r * 0.72, 0.14), PP(a1, r, 0.14), PP(a0, r, 0.14)}}, {0, 0, -1}, UV, TRIM, FIXED);
    q.quad({{PP(a0, 0, 0.06), PP(a1, 0, 0.06), PP(a1, r * 0.72, 0.06), PP(a0, r * 0.72, 0.06)}}, {0, 0, -1}, UV, shade(STONE, 0.86), FIXED);
  }
}

inline void shift(MeshBuilder& q, MeshBuilder& F, double dz);

// louvre-palace.ts:553 The outside of the Cour Carrée to the Seine and to the Rivoli (Perrault and Le Vau, 1668).
inline void perrault(MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
  const double n = jsMax(1, jsRound(L / 7.4));
  const double b = L / n;
  const double m = L / 2;
  const double FW = 14;
  ground(q, L, 27, g, D, {});
  // the ground storey's rustication: shadowed joints every 0.7 m, and its cornice
  for (double y = 0.7; y < 9; y += 0.7) palaces::rectOn(q, Face::mz, 0, 0, L, y, y + 0.07, JOINT, 0.02);
  cornice(q, 0, L, 9, 10, 0.55, TRIM);
  fin(q, 0, L, 10, 10.6, 0.12, TRIM);
  for (size_t i = 0; i < (size_t)n; i++) {
    const double x = ((double)i + 0.5) * b;
    const bool inFront = std::fabs(x - m) < FW + 1;
    const bool gate = nearGate(g, x, 1.6);
    if (!gate) {
      win(q, x, 2.4, 1.9, 4.6);
      if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - 1.5, x + 1.5, 7.3, 0.7, 0.22, TRIM);
      else palaces::segmentOn(q, Face::mz, 0, x, 7.3, 3, 0.6, TRIM, 0.22);
    }
    if (inFront) continue;
    // the tall window and its pediment, then an oculus over the pedimented ones and a little attic window over the others
    win(q, x, 11.6, 2.4, 6.2);
    fin(q, x - 1.55, x + 1.55, 11.1, 11.35, 0.25, TRIM);
    if (i % 2) palaces::pedimentOn(q, Face::mz, 0, x - 1.8, x + 1.8, 18.2, 1, 0.3, TRIM);
    else palaces::segmentOn(q, Face::mz, 0, x, 18.2, 3.6, 0.85, TRIM, 0.3);
    if (i % 2) medallion(q, x, 21.4, 1.05);
    else win(q, x, 20.4, 1.5, 1.8, false);
  }
  // the coupled pilasters at every bay's end, with their capitals
  for (size_t i = 0; i <= (size_t)n; i++) {
    const double xp = (double)i * b;
    if (std::fabs(xp - m) < FW - 0.5) continue;
    std::vector<double> ss;
    if (xp <= 0.1) ss = {0.55};
    else if (xp >= L - 0.1) ss = {-0.55};
    else ss = {-0.55, 0.55};
    for (double s : ss) {
      fin(q, xp + s - 0.36, xp + s + 0.36, 10.6, 23.2, 0.32, TRIM);
      fin(q, xp + s - 0.48, xp + s + 0.48, 23.2, 24, 0.42, shade(TRIM, 1.03));
    }
  }
  // the entablature: architrave, frieze, the cornice, the balustrade
  fin(q, 0, L, 24, 24.6, 0.45, TRIM);
  cornice(q, 0, L, 25, 25.8, 1, TRIM);
  balus(q, 0, L, 25.8, b * 2);
  // ---- the frontispiece
  const double PR = 1.3;
  block(q, m - FW, m + FW, -PR, 0, 10.6, 25, COURT);
  // (its soffit a hair under the block's own bottom and the column plinths': in their plane it flickered through them, owner 2026-12-09)
  q.quad({{{m - FW, 10.6 - ZF, -PR}, {m + FW, 10.6 - ZF, -PR}, {m + FW, 10.6 - ZF, 0}, {m - FW, 10.6 - ZF, 0}}}, {0, -1, 0}, UV, BAND, FIXED);
  MeshBuilder F;
  // (drawn on the frontispiece's face, then pushed out to it)
  palaces::archOn(F, Face::mz, 0, m, 11.4, 4.2, 9.6, GLASS, 0.06);
  palaces::rectOn(F, Face::mz, 0, m - 0.05, m + 0.05, 11.4, 21, PANE, 0.09);
  for (double s : {-1.0, 1.0}) {
    win(F, m + s * 7.2, 11.8, 2.2, 6);
    medallion(F, m + s * 7.2, 21.2, 1);
  }
  shift(q, F, -PR);
  for (double s : {-12.6, -11.0, -3.8, -2.2, 2.2, 3.8, 11.0, 12.6}) {
    ColumnOpts co;
    co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = plain; co.trim = TRIM;
    classicalColumn(q, m + s, -PR - 0.5, 10.6, 24, 0.55, shade(STONE, 1.08), co);
  }
  block(q, m - FW - 0.6, m + FW + 0.6, -PR - 1.2, 0, 24, 25.8 + ZF, TRIM);
  // the pediment: the tympanum, its relief, the raking cornices
  const double Y = 25.8, H = 4.6, z = -PR - 1.2;
  q.quad({{{m - FW - 0.6, Y, z}, {m + FW + 0.6, Y, z}, {m, Y + H, z}, {m, Y + H, z}}}, {0, 0, -1}, UV, TRIM, FIXED);
  prism(q, m, z + 0.15, Y + 0.3, Y + 3, 1.1, 6, BAND, plain, 0.5);
  for (double s : {-1.0, 1.0}) {
    q.quad({{{m + s * 1.8, Y + 0.3, z - 0.05}, {m + s * 9.5, Y + 0.3, z - 0.05}, {m + s * 1.8, Y + 2.6, z - 0.05}, {m + s * 1.8, Y + 2.6, z - 0.05}}}, {0, 0, -1}, UV, BAND, FIXED);
    const V3 a{m + s * (FW + 1), Y - 0.1, z - 0.3}, c{m, Y + H + 0.2, z - 0.3};
    q.quad({{a, c, {c[0], c[1] + 0.6, c[2]}, {a[0], a[1] + 0.6, a[2]}}}, {0, 0, -1}, UV, shade(TRIM, 1.03), FIXED);
    q.quad({{{a[0], a[1] + 0.6, z - 0.3}, {c[0], c[1] + 0.6, z - 0.3}, {c[0], c[1] + 0.6, 0}, {a[0], a[1] + 0.6, 0}}}, {s * 0.4, 0.92, 0}, UV, TRIM, FIXED);
  }
}

// louvre-palace.ts:611 Copy `F` into `q` pushed `dz` along z (onto a face standing proud of the wall).
inline void shift(MeshBuilder& q, MeshBuilder& F, double dz) {
  for (size_t i = 2; i < F.positions.size(); i += 3) F.positions[i] += dz;
  into(q, F, {0, 0}, 1, 0);
}

// louvre-palace.ts:627 Perrault's Colonnade: a high base, the paired columns standing clear of a recessed wall, the end and middle pavilions.
inline void colonnade(MeshBuilder& q, double L, const std::vector<Gate>& g, double D) {
  const double END = 24;
  const double m = L / 2;
  ground(q, L, 10.4, g, D, {});
  // the base's windows, small and square in plain stone, and the moat wall's cornice
  for (double x = 5; x < L - 2; x += 7.2) {
    if (nearGate(g, x, 1.6)) continue;
    palaces::rectOn(q, Face::mz, 0, x - 1, x + 1, 3.2, 7, GLASS, 0.06);
  }
  cornice(q, 0, L, 9.3, 10.4, 0.8, TRIM);
  const double Y0 = 10.4;
  const double CAP = 25;
  const double REC = 4.2;
  ColumnOpts co;
  co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = plain; co.trim = TRIM;
  // the recessed wall and its tall niched windows, ceiling and floor of the peristyle
  block(q, END, m - 13, REC, REC + 1, Y0, CAP, shade(STONE, 0.66));
  block(q, m + 13, L - END, REC, REC + 1, Y0, CAP, shade(STONE, 0.66));
  const std::array<P, 2> spans = {{{END, m - 13}, {m + 13, L - END}}};
  for (const P& ab : spans) {
    const double a = ab[0], b = ab[1];
    const double n = jsRound((b - a) / 7.2);
    for (double i = 0; i < n; i++) {
      const double x = a + ((i + 0.5) * (b - a)) / n;
      const double pair = (b - a) / n;
      q.quad({{{x - 1.2, Y0 + 2.6, REC - 0.04}, {x + 1.2, Y0 + 2.6, REC - 0.04}, {x + 1.2, Y0 + 10.2, REC - 0.04}, {x - 1.2, Y0 + 10.2, REC - 0.04}}}, {0, 0, -1}, UV, GLASS, FIXED);
      q.quad({{{x - 1.5, Y0 + 10.3, REC - 0.04}, {x + 1.5, Y0 + 10.3, REC - 0.04}, {x + 1.5, Y0 + 11.5, REC - 0.04}, {x - 1.5, Y0 + 11.5, REC - 0.04}}}, {0, 0, -1}, UV, TRIM, FIXED);
      // the columns in pairs, at the bay's ends
      for (double e : {-pair / 2, pair / 2}) {
        for (double s : {-0.75, 0.75}) classicalColumn(q, x + e + s, 0.1, Y0, CAP, 0.56, shade(STONE, 1.08), co);
      }
    }
    q.quad({{{a, Y0 + 0.02, -0.6}, {b, Y0 + 0.02, -0.6}, {b, Y0 + 0.02, REC}, {a, Y0 + 0.02, REC}}}, {0, 1, 0}, UV, BAND, FIXED);
    q.quad({{{a, CAP - ZF, -0.6}, {b, CAP - ZF, -0.6}, {b, CAP - ZF, REC}, {a, CAP - ZF, REC}}}, {0, -1, 0}, UV, shade(STONE, 0.72), FIXED);
  }
  // the entablature and the balustrade, the length of it
  block(q, 0, L, -0.65, REC + 1, CAP, CAP + 3, TRIM);
  q.quad({{{0, CAP + 1, -0.67}, {L, CAP + 1, -0.67}, {L, CAP + 1.8, -0.67}, {0, CAP + 1.8, -0.67}}}, {0, 0, -1}, UV, STONE, FIXED);
  q.quad({{{0, CAP + 3, -0.9}, {L, CAP + 3, -0.9}, {L, CAP + 3, 0}, {0, CAP + 3, 0}}}, {0, 1, 0}, UV, TRIM, FIXED);
  q.quad({{{0, CAP + 2.7, -0.9}, {L, CAP + 2.7, -0.9}, {L, CAP + 3, -0.9}, {0, CAP + 3, -0.9}}}, {0, 0, -1}, UV, TRIM, FIXED);
  balus(q, 0, L, CAP + 3, 6);
  // the end pavilions: solid, an order of pilasters on a great arched niche
  for (double x0 : {0.0, L - END}) {
    block(q, x0, x0 + END, -0.2, REC + 1, Y0, CAP, STONE);
    const double c = x0 + END / 2;
    q.quad({{{c - 3.4, Y0 + 2.4, -0.25}, {c + 3.4, Y0 + 2.4, -0.25}, {c + 3.4, Y0 + 9, -0.25}, {c - 3.4, Y0 + 9, -0.25}}}, {0, 0, -1}, UV, DEEP, FIXED);
    palaces::archOn(q, Face::mz, -0.2, c, Y0 + 2.4, 5.4, 11, GLASS, 0.1);
    for (double s : {-10.6, -6.2, 6.2, 10.6}) fin(q, c + s - 0.5, c + s + 0.5, Y0, CAP, 0.42, TRIM);
  }
  // the middle pavilion: eight columns, a great arched door over the gate, the pediment
  block(q, m - 13, m + 13, -0.4, REC + 1, Y0, CAP, STONE);
  win(q, m, Y0 + 3, 3, 7);
  for (double s : {-11.2, -9.6, -3.6, -2.0, 2.0, 3.6, 9.6, 11.2}) classicalColumn(q, m + s, -1, Y0, CAP, 0.56, shade(STONE, 1.08), co);
  q.quad({{{m - 14.5, CAP + 3, -1}, {m + 14.5, CAP + 3, -1}, {m, CAP + 8.2, -1}, {m, CAP + 8.2, -1}}}, {0, 0, -1}, UV, TRIM, FIXED);
  for (double s : {-1.0, 1.0}) {
    const V3 a{m + s * 15, CAP + 2.8, -1.4}, b{m, CAP + 8.6, -1.4};
    q.quad({{a, b, {b[0], b[1] + 0.7, b[2]}, {a[0], a[1] + 0.7, a[2]}}}, {0, 0, -1}, UV, TRIM, FIXED);
    q.quad({{{a[0], a[1] + 0.7, -1.4}, {b[0], b[1] + 0.7, -1.4}, {b[0], b[1] + 0.7, 2}, {a[0], a[1] + 0.7, 2}}}, {s * 0.34, 0.94, 0}, UV, TRIM, FIXED);
    fig(q, m + s * 7.4, CAP + 3, -0.6, 0.01, TRIM);
  }
  // a low figure in the tympanum: the bust and the groups of the real one, massed
  prism(q, m, -1.06, CAP + 3.4, CAP + 6.4, 1, 6, BAND, plain, 0.4);
  for (double s : {-1.0, 1.0}) q.quad({{{m + s * 2, CAP + 3.3, -1.06}, {m + s * 8.4, CAP + 3.3, -1.06}, {m + s * 2, CAP + 5.4, -1.06}, {m + s * 2, CAP + 5.4, -1.06}}}, {0, 0, -1}, UV, BAND, FIXED);
}

// louvre-palace.ts:700 A wing's options (WingOpts). Defaults stand for the TS `??` fallbacks.
struct WingOpts {
  FaceFn right, left;
  double eaves = 0;
  double roof = 7;                  // o.roof ?? 7
  double set = 3.6;                 // o.set ?? 3.6
  bool flat = false;
  std::vector<Gate> gates;
  double dormers = 0;               // falsy when 0
  bool ends = false;
  std::optional<double> roofY;      // o.roofY ?? o.eaves
  double endIn = 0;                 // o.endIn ?? 0
};

// louvre-palace.ts:715 The LOWEST top along a face, in 2 m slices.
inline double topOf(const MeshBuilder& t) {
  std::map<long long, double> bins;
  for (size_t i = 0; i < t.positions.size(); i += 3) {
    const long long k = (long long)std::floor(t.positions[i] / 2);
    auto it = bins.find(k);
    const double old = it == bins.end() ? -INFINITY : it->second;
    bins[k] = jsMax(old, t.positions[i + 1]);
  }
  double m = INFINITY;
  for (const auto& kv : bins) m = jsMin(m, kv.second);
  return m;
}

// louvre-palace.ts:707 A wing: its two faces (walk A→B: `right`, then `left` coming back), its ends, its roof.
inline void wing(MeshBuilder& out, const P& A, const P& B, double D, const WingOpts& o) {
  const double L = jsHypot({B[0] - A[0], B[1] - A[1]});
  const double ex = (B[0] - A[0]) / L, ez = (B[1] - A[1]) / L;
  const double rx = ez, rz = -ex;
  const double h = D / 2;
  const std::vector<Gate>& g = o.gates;
  double topR = INFINITY, topL = INFINITY;
  along(out, {A[0] + rx * h, A[1] + rz * h}, {B[0] + rx * h, B[1] + rz * h},
        [&](MeshBuilder& qq, double) { o.right(qq, L, g, D); topR = topOf(qq); });
  std::vector<Gate> gl;
  for (const Gate& k : g) gl.push_back({L - k.x, k.w, k.crown});
  along(out, {B[0] - rx * h, B[1] - rz * h}, {A[0] - rx * h, A[1] - rz * h},
        [&](MeshBuilder& qq, double) { o.left(qq, L, gl, D); topL = topOf(qq); });
  MeshBuilder q;
  // the wall carried up plain to where the roof starts, on a side whose face stops short of it (the right is −z here, the left +z)
  const double rise = o.roofY ? *o.roofY : o.eaves;
  // (a hair behind the face's plane, so where the face does reach higher it wins, not a flicker)
  const double hi = h - 0.05;
  if (topR < rise - 0.02) q.quad({{{0, topR, -hi}, {L, topR, -hi}, {L, rise, -hi}, {0, rise, -hi}}}, {0, 0, -1}, UV, STONE, FIXED);
  if (topL < rise - 0.02) q.quad({{{L, topL, hi}, {0, topL, hi}, {0, rise, hi}, {L, rise, hi}}}, {0, 0, 1}, UV, STONE, FIXED);
  // the ends (x along the wing, z = 0 its axis)
  // (`endIn` sets them back, for a wing whose end lies in the plane of its neighbour's face)
  if (o.ends) {
    const double e0 = o.endIn, e1 = L - e0;
    q.quad({{{e0, LOW, -h}, {e0, LOW, h}, {e0, o.eaves, h}, {e0, o.eaves, -h}}}, {-1, 0, 0}, UV, STONE, FIXED);
    q.quad({{{e1, LOW, h}, {e1, LOW, -h}, {e1, o.eaves, -h}, {e1, o.eaves, h}}}, {1, 0, 0}, UV, STONE, FIXED);
  }
  const double ry = o.roofY ? *o.roofY : o.eaves;
  if (o.flat) {
    q.quad({{{0, ry - 0.1, -h}, {L, ry - 0.1, -h}, {L, ry - 0.1, h}, {0, ry - 0.1, h}}}, {0, 1, 0}, UV, LEAD, FIXED);
    // the low leads behind the balustrade
    roof(q, 1, L - 1, -h + 2.5, h - 2.5, ry, 1.2, 0.5, h - 2.6, LEAD);
  } else {
    const double R = o.roof;
    const double set = o.set;
    roof(q, 0, L, -h - 0.1, h + 0.1, ry, R, 0.01, set + 0.1, SLATE);
    q.quad({{{0, ry + R + ZF, -h + set}, {L, ry + R + ZF, -h + set}, {L, ry + R + ZF, h - set}, {0, ry + R + ZF, h - set}}}, {0, 1, 0}, UV, shade(LEAD, 0.9), FIXED);
    if (o.dormers != 0) {
      const double n = jsMax(1, jsRound(L / o.dormers));
      for (double i = 0; i < n; i++) {
        const double x = (i + 0.5) * (L / n);
        // (the −z slope's only: the other looks at a court or at a street too close under it to see it)
        dormer(q, x, ry + 0.2, -h + 1.1);
      }
    }
    // the chimney stacks on the ridge, court side (photographs: tall stone souches with a moulded cap, every few bays)
    const double m = jsRound(L / CHIM_GAP);
    for (double i = 1; i < m; i++) {
      const double x = (i * L) / m, z = -h + set + CHIM_D / 2 + 0.3;
      block(q, x - CHIM_W / 2, x + CHIM_W / 2, z - CHIM_D / 2, z + CHIM_D / 2, ry + R - 1, ry + R + CHIM_H, STONE);
      block(q, x - CHIM_W / 2 - 0.15, x + CHIM_W / 2 + 0.15, z - CHIM_D / 2 - 0.15, z + CHIM_D / 2 + 0.15, ry + R + CHIM_H, ry + R + CHIM_H + 0.35, TRIM);
      for (double s : {-1.0, 1.0}) block(q, x - 0.2, x + 0.2, z + s * CHIM_D / 4 - 0.2, z + s * CHIM_D / 4 + 0.2, ry + R + CHIM_H + 0.35, ry + R + CHIM_H + 0.75, BAND);
    }
  }
  into(out, q, A, ex, ez);
}

// louvre-palace.ts:766 The hip of a court's glazed roof: a quadrilateral pitched in to its middle, with ribs.
inline void glazed(MeshBuilder& out, const std::vector<P>& ring, double y, double h) {
  double sx = 0, sz = 0;
  for (const P& p : ring) { sx = sx + p[0]; sz = sz + p[1]; }
  const double cx = sx / ring.size(), cz = sz / ring.size();
  std::vector<P> top;
  for (const P& p : ring) top.push_back({cx + (p[0] - cx) * 0.3, cz + (p[1] - cz) * 0.3});
  for (size_t i = 0; i < ring.size(); i++) {
    const P a = ring[i], b = ring[(i + 1) % ring.size()], c = top[(i + 1) % ring.size()], d = top[i];
    const V3 n{(a[0] + b[0]) / 2 - cx, 18, (a[1] + b[1]) / 2 - cz};
    const double l = jsHypot({n[0], n[1], n[2]});
    out.quad({{{a[0], y, a[1]}, {b[0], y, b[1]}, {c[0], y + h, c[1]}, {d[0], y + h, d[1]}}}, {n[0] / l, n[1] / l, n[2] / l}, UV, GLAZED, FIXED);
    // the ribs, up the slope
    for (int k = 1; k < 5; k++) {
      const double t = (double)k / 5;
      const P p{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t};
      const P r{d[0] + (c[0] - d[0]) * t, d[1] + (c[1] - d[1]) * t};
      const double tx = b[0] - a[0], tz = b[1] - a[1];
      const double tl = jsHypot({tx, tz});
      const double wx = (tx / tl) * 0.1, wz = (tz / tl) * 0.1;
      out.quad({{{p[0] - wx, y + 0.05, p[1] - wz}, {p[0] + wx, y + 0.05, p[1] + wz}, {r[0] + wx, y + h + 0.05, r[1] + wz}, {r[0] - wx, y + h + 0.05, r[1] - wz}}},
               {n[0] / l, n[1] / l, n[2] / l}, UV, LEAD, FIXED);
    }
  }
  const size_t t3 = 3 % top.size();
  out.quad({{{top[0][0], y + h, top[0][1]}, {top[1][0], y + h, top[1][1]}, {top[2][0], y + h, top[2][1]}, {top[t3][0], y + h, top[t3][1]}}}, {0, 1, 0}, UV, GLAZED, FIXED);
}

// louvre-palace.ts:796 The shell of a pavilion, front and back open at a gate: its side walls.
inline void shell(MeshBuilder& q, double hw, double d, double top) {
  q.quad({{{-hw, LOW, d}, {-hw, LOW, 0}, {-hw, top, 0}, {-hw, top, d}}}, {-1, 0, 0}, UV, STONE, FIXED);
  q.quad({{{hw, LOW, 0}, {hw, LOW, d}, {hw, top, d}, {hw, top, 0}}}, {1, 0, 0}, UV, STONE, FIXED);
}

// louvre-palace.ts:867 A pavilion's front wall: `ground` is the wing's, in this frame with x from −hw.
inline void groundOf(MeshBuilder& q, double hw, double top, const std::vector<Gate>& gates, const std::vector<Blind>& blind) {
  MeshBuilder part;
  std::vector<Gate> gs;
  for (const Gate& g : gates) gs.push_back({g.x + hw, g.w, g.crown});
  std::vector<Blind> bs;
  for (const Blind& b : blind) bs.push_back({b.x + hw, b.w, b.crown, b.depth});
  ground(part, 2 * hw, top, gs, 16, bs);
  into(q, part, {-hw, 0}, 1, 0);
}

// louvre-palace.ts:788 The front of a Pavillon of the Sully kind, off its photograph: the x and y are the picture's.
inline void grandFront(MeshBuilder& p, const std::string& name, double hw, const std::vector<double>& gates, bool clock) {
  // ---- the ground storey to y = 11.6: the middle arch between its rose columns, the side arches, the oculi
  std::vector<Gate> arches;
  for (double x : gates) arches.push_back({x, 4.4, 8.8});
  const std::vector<Blind> blind = {{-11.6, 4.4, 8.8, 1.8}, {11.6, 4.4, 8.8, 1.8}, {0, 4.8, 8.8, 1.6}};
  MeshBuilder& q = p;
  groundOf(q, hw, 24.4, arches, blind);
  // (the JS Set: insertion order, duplicates dropped)
  std::vector<double> xset;
  for (double v : {-11.6, 11.6, 0.0}) if (std::find(xset.begin(), xset.end(), v) == xset.end()) xset.push_back(v);
  for (double v : gates) if (std::find(xset.begin(), xset.end(), v) == xset.end()) xset.push_back(v);
  for (double x : xset) {
    bool near = false;
    for (double g : gates) if (g != x && std::fabs(g - x) < 3.6) { near = true; break; }
    if (!near) palaces::archRing(q, 0, x, 8.8 - 2.3, 2.3, 2.7, 0.15, TRIM, BAND, 6);
  }
  for (double s : {-1.0, 1.0}) {
    bool atColumns = false;
    for (double g : gates) if (std::fabs(g - s * 3.75) < 2.6) { atColumns = true; break; }
    if (!atColumns) {
      prism(q, s * 3.75, -0.9, 1.2, 10.3, 0.46, 8, ROSE, plain);
      box(q, s * 3.75, 10.6, -0.9, 0.62, 0.3, 0.62, TRIM, FIXED);
      box(q, s * 3.75, 0.9, -0.9, 0.62, 0.3, 0.62, TRIM, FIXED);
    }
    // the door beside it, the oculus over the door
    bool atDoor = false;
    for (double g : gates) if (std::fabs(g - s * 6.6) < 3.8) { atDoor = true; break; }
    if (!atDoor) palaces::rectOn(q, Face::mz, 0, s * 6.6 - 1.3, s * 6.6 + 1.3, 1.2, 6, GLASS, 0.06);
    prism(q, s * 6.6, -0.05, 7.8, 9.8, 1, 8, GLASS, FIXED);
    // the pairs of attached columns on the ground storey and the first
    for (double c : {8.6, 9.8, 14.6}) prism(q, s * c, -0.32, 1.2, 10.6, 0.42, 6, TRIM, plain);
    for (double c : {8.5, 9.8}) prism(q, s * c, -0.32, 12.6, 19.2, 0.42, 6, TRIM, plain);
    prism(q, s * 3, -0.32, 12.6, 19.2, 0.42, 6, TRIM, plain);
    // the windows of the first floor and their rusticated flank
    win(q, s * 5.6, 13.2, 2.1, 5);
    win(q, s * 12, 13.2, 2.1, 4.4);
    palaces::pedimentOn(q, Face::mz, 0, s * 12 - 1.8, s * 12 + 1.8, 18, 0.9, 0.3 + 2 * ZF, TRIM);  // (clear of the flank's fin at 0.3 and its grooves at 0.33)
    fin(q, s * hw - s * 1.2 - 1.2 + (s < 0 ? ZF : 0), s * hw - s * 1.2 + 1.2 - (s > 0 ? ZF : 0), 11.6, 23.4, 0.3, BAND);  // (its outer end off the cornice's)
    for (double y = 12.5; y < 23; y += 0.75) palaces::rectOn(q, Face::mz, 0, s * hw - s * 1.2 - 1.2, s * hw - s * 1.2 + 1.2, y, y + 0.1, DEEP, 0.33);
    // the second floor's small windows, with their carved panels
    for (double x : {5.6, 12.0}) {
      win(q, s * x, 20.5, 1.6, 2, false);
      palaces::rectOn(q, Face::mz, 0, s * x + 1.15, s * x + 2.2, 20.4, 22.6, TRIM, 0.08);
    }
    // the figure on the shoulder, and the seated one on the wing's corner
    block(q, s * 14.5 - 0.8, s * 14.5 + 0.8, -0.7, 2, 24.4, 25.2, TRIM);
    fig(q, s * 14.5, 25.2, 0.6, 2.8, TRIM);
    // the volute that leads the wall up to the top storey
    q.quad({{{s * 10, 24.5, -0.02}, {s * 13, 24.5, -0.02}, {s * 10, 28.4, -0.02}, {s * 10, 28.4, -0.02}}}, {0, 0, -1}, UV, TRIM, FIXED);
  }
  win(q, 0, 13, 3.1, 4.3);
  palaces::archOn(q, Face::mz, 0, 0, 17.3, 3.1, 1.8, GLASS);
  palaces::archRing(q, 0, 0, 17.4, 1.6, 2, 0.12, TRIM, BAND, 6);
  cornice(q, -hw, hw, 11, 12.2, 0.7, TRIM);
  cornice(q, -6.4, 6.4, 19.4, 20, 0.6, TRIM);
  {  // louvre-palace.ts:829
    SignSpec ss; ss.type = "flat"; ss.text = name; ss.h = 0.42; ss.w = 4.8; ss.face = "roman"; ss.colour = Rgb{0.82, 0.72, 0.5}; ss.tracking = 0.2; ss.lit = "none";
    sign(q, ss, signPoint(0, 19.45, -0.63, SIGN_PI));
  }
  // the clock or a medallion
  if (clock) {
    prism(q, 0, -0.02, 20.2, 23.2, 0.01, 3, TRIM, FIXED);
    ClockOpts co;
    co.dial = Rgb{0.1, 0.1, 0.11};
    co.rim = Rgb{0.78, 0.62, 0.28};
    co.marks = Rgb{0.85, 0.72, 0.4};
    co.hands = Rgb{0.85, 0.72, 0.4};
    clockFace(q, 0, 21.8, -0.14, 0, -1, 1.2, co);
    for (double s : {-1.0, 1.0}) fig(q, s * 2.1, 20.2, -0.12, 2.6, TRIM);
  } else {
    fin(q, -1.1, 1.1, 20.6, 22.8, 0.1, TRIM);
  }
  cornice(q, -hw - 0.2, hw + 0.2, 23.4, 24.4, 1, TRIM);
  // ---- the top storey: x ±10, the arched windows, the caryatids
  const double T = 1.2;
  auto F = [&](double x, double y) -> V3 { return {x, y, T}; };
  q.quad({{F(-10, 24.4), F(10, 24.4), F(10, 31), F(-10, 31)}}, {0, 0, -1}, UV, STONE, FIXED);
  block(q, -10.4, 10.4, T - 0.5, T, 24.4, 25.4, TRIM);
  for (double x : {-5.4, 0.0, 5.4}) {
    q.quad({{{x - 1.5, 25.6, T - 0.05}, {x + 1.5, 25.6, T - 0.05}, {x + 1.5, 29, T - 0.05}, {x - 1.5, 29, T - 0.05}}}, {0, 0, -1}, UV, GLASS, FIXED);
    for (int i = 0; i < 4; i++) {
      const double a0 = ((double)i / 4) * JS_PI, a1 = ((double)(i + 1) / 4) * JS_PI;
      q.quad({{{x, 29, T - 0.05}, {x + jsCos(a0) * 1.5, 29 + jsSin(a0) * 1.5, T - 0.05}, {x + jsCos(a1) * 1.5, 29 + jsSin(a1) * 1.5, T - 0.05}, {x, 29, T - 0.05}}}, {0, 0, -1}, UV, GLASS, FIXED);
    }
    q.quad({{{x - 0.03, 25.6, T - 0.08}, {x + 0.03, 25.6, T - 0.08}, {x + 0.03, 30.4, T - 0.08}, {x - 0.03, 30.4, T - 0.08}}}, {0, 0, -1}, UV, PANE, FIXED);
  }
  // the caryatids: in pairs at the corners and between the windows
  for (double x : {-9.4, -8.2, -2.7, 2.7, 8.2, 9.4}) fig(q, x, 25.4, T - 0.7, 5.2, TRIM);
  block(q, -11, 11, T - 1, T, 30.9, 31.8, TRIM);
  // the pediment, its figure massed
  q.quad({{{-10.6, 31.8, T - 0.7}, {10.6, 31.8, T - 0.7}, {0, 35.4, T - 0.7}, {0, 35.4, T - 0.7}}}, {0, 0, -1}, UV, TRIM, FIXED);
  for (double s : {-1.0, 1.0}) {
    const V3 a{s * 11.3, 31.6, T - 1.1}, b{0, 35.8, T - 1.1};
    q.quad({{a, b, {b[0], b[1] + 0.6, b[2]}, {a[0], a[1] + 0.6, a[2]}}}, {0, 0, -1}, UV, TRIM, FIXED);
    q.quad({{{a[0], a[1] + 0.6, a[2]}, {b[0], b[1] + 0.6, b[2]}, {b[0], b[1] + 0.6, T + 1}, {a[0], a[1] + 0.6, T + 1}}}, {s * 0.3, 0.95, 0}, UV, TRIM, FIXED);
    q.quad({{{s * 1.2, 32, T - 0.74}, {s * 7, 32, T - 0.74}, {s * 1.2, 34, T - 0.74}, {s * 1.2, 34, T - 0.74}}}, {0, 0, -1}, UV, BAND, FIXED);
  }
  prism(q, 0, T - 0.76, 32, 34.8, 0.9, 6, BAND, plain, 0.45);
}

// louvre-palace.ts:(PavOpts) interface PavOpts { hw, d, name, gates?, clock?, flag?, both? }
struct PavOpts {
  double hw = 0, d = 0;
  std::string name;
  std::vector<double> gates;
  bool clock = false, flag = false, both = false;
};
// louvre-palace.ts:(roofPav opts) { hw, d, eaves, rise, order? }
struct RoofOpts { double hw, d, eaves, rise; };
// louvre-palace.ts:(roofPav) the tiers of a side: { y, h, arched }
struct RoofTier { double y, h; bool arched; };

// louvre-palace.ts:(placePav) the pavilion's frame turned onto its facing f
inline void placePav(MeshBuilder& out, MeshBuilder& q, const P& P0, const P& f) {
  const double l = jsHypot({f[0], f[1]});
  const double fx = f[0] / l, fz = f[1] / l;
  // local x runs along e, with −z out: e = (−fz, fx)
  into(out, q, P0, -fz, fx);
}

// louvre-palace.ts:835 Sully, Richelieu, Denon: a body to the top of the third storey, a storey of caryatids narrower than it, the square dome.
inline void grand(MeshBuilder& out, const P& P0, const P& f, const PavOpts& o) {
  MeshBuilder q;
  const double hw = o.hw, d = o.d;
  const std::vector<double>& gates = o.gates;
  grandFront(q, o.name, hw, gates, o.clock);
  shell(q, hw, d, 24.4);
  // the back: the same front on the far side if it has one, a plain wall if not
  if (o.both) {
    MeshBuilder back;
    std::vector<double> neg;
    for (double x : gates) neg.push_back(-x);
    grandFront(back, o.name, hw, neg, o.clock);
    into(q, back, {0, d}, -1, 0);
  } else {
    MeshBuilder part;
    std::vector<Gate> gs;
    for (double x : gates) gs.push_back({hw - x, 4.4, 8.8});
    ground(part, 2 * hw, 24.4, gs, 16);
    into(q, part, {hw, d}, -1, 0);
  }
  // the top storey's flanks and lid, the square dome on it, in the photograph's lead with its pale ribs at the arrises
  const double T = 1.2;
  q.quad({{{-10, 24.4, d - T}, {-10, 24.4, T}, {-10, 31.8, T}, {-10, 31.8, d - T}}}, {-1, 0, 0}, UV, STONE, FIXED);
  q.quad({{{10, 24.4, T}, {10, 24.4, d - T}, {10, 31.8, d - T}, {10, 31.8, T}}}, {1, 0, 0}, UV, STONE, FIXED);
  block(q, -hw + ZF, hw - ZF, ZF, d - ZF, 24.2, 24.4, LEAD);
  const double cz = d / 2;
  palaces::squareDome(q, 0, cz, 31.8, 9.8, DOME_H, SLATE, 8, d / 2 - T - 0.3);
  // the crown
  const double top = 31.8 + DOME_H - 0.5;
  block(q, -2.8, 2.8, cz - 1.8, cz + 1.8, top, top + 0.7, GILT);
  for (double s : {-1.0, 1.0}) prism(q, s * 2.8, cz, top + 0.1, top + 1.7, 0.6, 5, GILT, FIXED, 0.2);
  prism(q, 0, cz, top + 0.7, top + 2.5, 0.8, 6, GILT, FIXED, 0.35);
  // the chimneys either side of the dome, as stone blocks
  for (double s : {-1.0, 1.0}) {
    const double ch = 31.8 + DOME_H * 0.75;
    block(q, s * 8.8 - 0.9, s * 8.8 + 0.9, cz - 1.4, cz + 1.4, 31.8, ch, STONE);
    block(q, s * 8.8 - 1.1, s * 8.8 + 1.1, cz - 1.6, cz + 1.6, ch, ch + 0.5, TRIM);
  }
  if (o.flag) {
    prism(q, 0, cz, 31.8 + DOME_H + 2, 31.8 + DOME_H + 8.6, 0.07, 4, DARK, FIXED);
    const std::array<Rgb, 3> flag = {hex("#1d3f8c"), hex("#eeeeee"), hex("#c8202f")};
    for (int i = 0; i < 3; i++) {
      const double fi = i;
      q.quad({{{0.05 + fi * 0.75, 45 + DOME_H - 6.4, cz}, {0.8 + fi * 0.75, 45.1 + DOME_H - 6.4, cz}, {0.8 + fi * 0.75, 46.9 + DOME_H - 6.4, cz}, {0.05 + fi * 0.75, 46.8 + DOME_H - 6.4, cz}}}, {0, 0, -1}, UV, flag[i], FIXED);
      q.quad({{{0.8 + fi * 0.75, 45.1 + DOME_H - 6.4, cz}, {0.05 + fi * 0.75, 45 + DOME_H - 6.4, cz}, {0.05 + fi * 0.75, 46.8 + DOME_H - 6.4, cz}, {0.8 + fi * 0.75, 46.9 + DOME_H - 6.4, cz}}}, {0, 0, 1}, UV, flag[i], FIXED);
    }
  }
  placePav(out, q, P0, f);
}

// louvre-palace.ts:(roofPav) Flore, Marsan, and the lesser ones: a storeyed body, a tall truncated roof with its great lucarne and crest.
inline void roofPav(MeshBuilder& out, const P& P0, const P& f, const RoofOpts& o) {
  MeshBuilder q;
  const double hw = o.hw, d = o.d, eaves = o.eaves, rise = o.rise;
  auto side = [&](MeshBuilder& p, double W) {
    ground(p, 2 * W, eaves, {}, 8, {}, STONE, std::optional<std::array<double, 2>>(std::array<double, 2>{0.6, 8.2}));
    const double n = jsMax(2, jsRound((2 * W) / 6.2));
    const double b = (2 * W) / n;
    const std::vector<RoofTier> tiers = eaves > 27 ? std::vector<RoofTier>{{2, 6, true}, {10.2, 6.4, false}, {18.4, 4.8, false}}
                                                   : std::vector<RoofTier>{{2, 5, true}, {10, 6, false}};
    for (double i = 0; i < n; i++) {
      const double x = (i + 0.5) * b;
      for (const RoofTier& t : tiers) {
        if (t.arched) palaces::archOn(p, Face::mz, 0, x, t.y, 2.5, t.h, GLASS);
        else win(p, x, t.y, 2.2, t.h);
      }
      palaces::pedimentOn(p, Face::mz, 0, x - 1.7, x + 1.7, 16.9, 0.9, 0.28, TRIM);
    }
    fin(p, ZF, 1.3, 1, eaves - 1.4, 0.3, BAND);
    fin(p, 2 * W - 1.3, 2 * W - ZF, 1, eaves - 1.4, 0.3, BAND);
    cornice(p, 0, 2 * W, 8.2, 8.9, 0.45, TRIM);
    cornice(p, 0, 2 * W, eaves - 1.4, eaves, 0.9, TRIM);
  };
  auto doSide = [&](const P& A, double c, double s, double W) {
    MeshBuilder part;
    side(part, W);
    into(q, part, A, c, s);
  };
  doSide({-hw, 0}, 1, 0, hw);
  doSide({hw, 0}, 0, 1, d / 2);
  doSide({hw, d}, -1, 0, hw);
  doSide({-hw, d}, 0, -1, d / 2);
  // the roof: tall, its top cut flat, a crest of lead round the flat
  const double top = jsMin(hw, d / 2) * 0.42;
  // the roof's profile convex (a quarter-ellipse in PAV_BANDS bands to the flat)
  const double W = hw + 0.2, Z = d / 2 + 0.2, cz = d / 2;
  for (int k = 0; k < PAV_BANDS; k++) {
    const double a0 = ((double)k / PAV_BANDS) * JS_PI / 2, a1 = ((double)(k + 1) / PAV_BANDS) * JS_PI / 2;
    const double f0 = std::pow(jsCos(a0), PAV_BULGE), f1 = std::pow(jsCos(a1), PAV_BULGE);
    const double wx0 = top + (W - top) * f0, wx1 = top + (W - top) * f1;
    const double wz0 = top + (Z - top) * f0, wz1 = top + (Z - top) * f1;
    const double y0 = eaves + rise * jsSin(a0), y1 = eaves + rise * jsSin(a1);
    roof(q, -wx0, wx0, cz - wz0, cz + wz0, y0, y1 - y0, wx0 - wx1, wz0 - wz1, SLATE);
  }
  const std::array<std::array<double, 4>, 4> crest = {{{-top, top, d / 2 - top - 0.05, d / 2 - top + 0.05},
                                                       {-top, top, d / 2 + top - 0.05, d / 2 + top + 0.05},
                                                       {-top - 0.05, -top + 0.05, d / 2 - top, d / 2 + top},
                                                       {top - 0.05, top + 0.05, d / 2 - top, d / 2 + top}}};
  for (const auto& r : crest) block(q, r[0], r[1], r[2], r[3], eaves + rise, eaves + rise + 0.8, DARK);
  // the great lucarne in its front, and one each side
  const double y = eaves + 0.2;
  block(q, -3, 3, 0.2, 3.4, y, y + 5, TRIM);
  win(q, 0, y + 0.6, 2.4, 3.6);
  q.quad({{{-3.5, y + 5, 0.2}, {3.5, y + 5, 0.2}, {0, y + 7, 0.2}, {0, y + 7, 0.2}}}, {0, 0, -1}, UV, TRIM, FIXED);
  for (double s : {-1.0, 1.0}) q.quad({{{s * 3.5, y + 5, 0.2}, {0, y + 7, 0.2}, {0, y + 7, 3.4}, {s * 3.5, y + 5, 3.4}}}, {s * 0.5, 0.86, 0}, UV, SLATE, FIXED);
  placePav(out, q, P0, f);
}

// louvre-palace.ts:(WingOpts literal) the options of one wing, by position (TS defaults: roof 7, set 3.6)
inline WingOpts mkWing(FaceFn right, FaceFn left, double eaves, double roof = 7, double set = 3.6, double dormers = 0,
                       std::vector<Gate> gates = {}, bool flat = false, std::optional<double> roofY = std::nullopt,
                       bool ends = false, double endIn = 0) {
  WingOpts o;
  o.right = right;
  o.left = left;
  o.eaves = eaves;
  o.roof = roof;
  o.set = set;
  o.dormers = dormers;
  o.gates = gates;
  o.flat = flat;
  o.roofY = roofY;
  o.ends = ends;
  o.endIn = endIn;
  return o;
}

// louvre-palace.ts:970 export function louvrePalace(out): the whole palace, as its parts.
inline void louvrePalace(MeshBuilder& out) {
  const size_t v0 = out.vertexCount(), i0 = out.indices.size();
  const FaceFn nap = napoleon(true);
  const FaceFn car = napoleon(false);
  const FaceFn cc = courCarree(3.4);
  // (each court face from corner to corner: CC_CORNERS)
  const FaceFn ccW = between(cc, CC_CORNERS[0][0], CC_CORNERS[0][1]);
  const FaceFn ccN = between(cc, CC_CORNERS[1][0], CC_CORNERS[1][1]);
  const FaceFn ccS = between(cc, CC_CORNERS[2][0], CC_CORNERS[2][1]);
  const FaceFn ccE = between(cc, CC_CORNERS[3][0], CC_CORNERS[3][1]);

  // ---- the Cour Carrée: W, N, S and E
  wing(out, {73.5, -103}, {108.5, 1.5}, 19, mkWing(ccW, nap, 24, 9, 4, 13, {Gate{56.5, 5, 8.6}}));
  wing(out, {107, 15}, {255, -36}, 25, mkWing(ccN, perrault, 27, 7, 3.6, 0, {Gate{76.2, 5, 8.6}}, true, 27, true));
  wing(out, {57.7, -113.5}, {213.7, -167.5}, 33, mkWing(perrault, ccS, 27, 7, 3.6, 0, {Gate{82.2, 5, 8.6}}, true, 27, true));
  wing(out, {194.8, -178.4}, {251.8, -13.4}, 28, mkWing(colonnade, ccE, 28, 7, 3.6, 0, {Gate{87, 5, 8}}, true, 28, true, 0.25));

  // ---- the Cour Napoléon: the Richelieu and Denon ranges, their flanks
  wing(out, {-95.7, 96.4}, {60.3, 34.4}, 18,
       mkWing(nap, inner, 20.5, 8, 3.6, 13.6, {Gate{79.9, 4.4, 8.8}, Gate{RICHELIEU_PASSAGE_S, 4.4, 8.8}, Gate{92.9, 4.4, 8.8}}));
  wing(out, {55.7, -115.4}, {-142.3, -40.4}, 18, mkWing(nap, inner, 20.5, 8, 3.6, 13.6));
  wing(out, {-87, 92}, {-70, 150}, 16, mkWing(inner, car, 20.5, 8, 3.4, 13.6));
  wing(out, {-160, -93}, {-140, -39}, 16, mkWing(inner, car, 20.5, 8, 3.4, 13.6));

  // ---- the Rue de Rivoli's range, the Rohan guichets, Marsan
  const std::vector<Gate> rohan = {Gate{102.9, 3.4, 6.5}, Gate{218, 3.4, 6.5}, Gate{226.4, 6.3, 9}, Gate{234.7, 6.3, 9},
                                   Gate{242.9, 6.3, 9}, Gate{251.5, 6.3, 9}, Gate{259.6, 3.4, 6.5}};
  wing(out, {-310, 272}, {-67.3, 153.5}, 24, mkWing(car, rivoli, 20, 7.5, 3.8, 11, rohan));
  // (the Passage Richelieu's way out to the Rivoli: the ride crosses this range's middle at s 82)
  wing(out, {-67.3, 153.5}, {108, 68}, 24, mkWing(inner, rivoli, 20, 7.5, 3.8, 11, {Gate{82, 5, 7.5}}));

  // ---- the Grande Galerie: east of the guichets and west of them
  wing(out, {-187.2, -88.5}, {15.8, -164.5}, 16, mkWing(seine, inner, 19.9, 8, 3.6, 15.2));
  // (the first great arch at 201.1, not 200.2: the Place du Carrousel's road enters it 0.4 m past the jamb)
  const std::vector<Gate> guichets = {Gate{76.3, 3.6, 6.5}, Gate{186.8, 3.6, 7}, Gate{201.1, 7.4, 11}, Gate{210.7, 7.4, 11},
                                      Gate{221.1, 7.4, 11}, Gate{234.5, 3.6, 7}};
  wing(out, {-413.8, -6.1}, {-186.8, -87.1}, 19, mkWing(seine, car, 19.9, 8, 3.6, 15.2, guichets));
  // the Pavillon des Sessions' range to the Carrousel
  wing(out, {-316, -30}, {-256, -52}, 22, mkWing(inner, car, 20.5, 7, 3.4, 0, {}, false, std::nullopt, true));

  // ---- what stands between the Denon courts, and the mass of the Salon Carré and the Galerie d'Apollon to the river
  wing(out, {-70, -70}, {-84, -122}, 24, mkWing(inner, inner, 19, 6, 3));
  wing(out, {18, -93}, {-2, -160}, 48, mkWing(inner, inner, 20, 10, 6, 0, {}, false, std::nullopt, true));
  // the cross range over the Passage Richelieu, carried on nothing but its glass walls from the first floor up
  MeshBuilder pass;
  // (a slab over the passage, and the glazed walls either side of the way)
  block(pass, 0, 64, -9, 9, 10.5, 12, shade(STONE, 0.8));
  for (double s : {-1.0, 1.0}) block(pass, 0, 64, s * 4.4 - 0.05, s * 4.4 + 0.05, 0, 10.5, Rgb{0.34, 0.42, 0.44});
  roof(pass, 0, 64, -9, 9, 12, 5, 0.01, 8.8, SLATE);
  {
    const double L = jsHypot({24, 63});
    into(out, pass, {-14, 66}, 24 / L, 63 / L);
  }
  wing(out, {62, 25}, {84, 88}, 10, mkWing(inner, inner, 20, 5, 3));
  // the range that shuts the Richelieu block on the east, to the Rue de l'Amiral-de-Coligny
  wing(out, {101, 83}, {83, 32}, 24, mkWing(inner, rivoli, 20, 7.5, 3.8, 0, {}, false, std::nullopt, true));

  // ---- the three glazed courts, off the outline's own courtyards
  glazed(out, {{-74, 100}, {-58, 139}, {-8, 114}, {-21, 80}}, 14, 9);
  glazed(out, {{1, 72}, {8, 93}, {14, 104}, {62, 81}, {52, 52}}, 14, 9);
  glazed(out, {{65, 47}, {76, 74}, {93, 66}, {84, 40}}, 14, 7);

  // ---- the pavilions
  const P toS{-0.369, -0.929};
  const P toN{0.369, 0.929};
  PavOpts sully;
  sully.hw = 18; sully.d = 27; sully.name = "PAVILLON SULLY"; sully.gates = {0}; sully.clock = true; sully.flag = true; sully.both = true;
  grand(out, {78.5, -47}, {-0.948, 0.318}, sully);
  PavOpts richelieu;
  richelieu.hw = 14.5; richelieu.d = 20; richelieu.name = "PAVILLON RICHELIEU"; richelieu.gates = {-9.6, RICHELIEU_PASSAGE_X, 3.9};
  grand(out, {-16, 54}, toS, richelieu);
  PavOpts denon;
  denon.hw = 14.5; denon.d = 20; denon.name = "PAVILLON DENON";
  grand(out, {-61, -63.5}, toN, denon);
  roofPav(out, {64, 22}, toS, {9.5, 18, 21, 9});
  roofPav(out, {31, -96}, toN, {9.5, 18, 21, 9});
  roofPav(out, {-92, 90}, toS, {9, 18, 21, 9});
  roofPav(out, {-134, -35}, toN, {9, 18, 21, 9});
  // the Pavillon de la Bibliothèque on the Rivoli, the Rohan over its guichets, Lesdiguières and La Trémoille over the Seine
  roofPav(out, {-3, 135}, {0.439, 0.899}, {9, 18, 22, 9});
  roofPav(out, {-52, 150}, {-0.439, -0.899}, {8, 18, 22, 8});
  roofPav(out, {-254, -66}, {-0.336, -0.942}, {10, 16, 22, 8});
  roofPav(out, {-330, -35}, {-0.336, -0.942}, {10, 16, 22, 8});
  // Flore and Marsan, the palace's two great ends
  roofPav(out, {-434, -16.5}, {-0.447, -0.894}, {12.5, 29, 28, 15});
  roofPav(out, {-311.5, 269.5}, {-0.9, 0.433}, {15, 28, 28, 15});
  stonework(out, v0, i0);
}

// PART 9: the palace's chimneys/clock are done; the file ends below

}  // namespace louvre_palace_ts

namespace louvre {
using namespace louvre_palace_ts;
}  // namespace louvre
}  // namespace geo
