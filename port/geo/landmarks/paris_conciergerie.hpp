// landmarks/paris/conciergerie.ts — the Conciergerie's front on the Quai de l'Horloge. Line-by-line; `// conciergerie.ts:N`.
// The great clock's hands (clockFace's `hands`) are MeshBuilder.clocks, a side channel not modelled.
#pragma once
#include "paris_palaces_common.hpp"

namespace geo {
namespace conciergerie_ts {
using palaces::archOn;
using palaces::rectOn;
using palaces::slabOn;
using palaces::F;

inline const Rgb STONE = hex("#cfc6af");                 // :26
inline const Rgb TRIM = shade(STONE, 1.07);
inline const Rgb BAND = shade(STONE, 0.9);
inline const Rgb DRUM = hex("#d4ccb9");
inline const Rgb SLATE = hex("#3f4650");
inline const Rgb CAP = hex("#353b45");
inline const Rgb LEAD = hex("#4a4f53");
inline const Rgb GLASS{0.13, 0.15, 0.18};
inline const Rgb DOOR{0.14, 0.13, 0.13};
inline const Rgb BLUE = hex("#1d3a78");
inline const Rgb GOLD{0.83, 0.65, 0.25};
inline const double plain = surfaceTag("stucco");        // :37

constexpr double D = 13.5;                               // :39
inline double X(double px) { return (px - 640) * 0.0963; }   // :40
inline double Y(double py) { return (505 - py) * 0.0963; }   // :41

// :44 A stone cross-window: its surround, the pane, the cross of its mullion and transom.
inline void cross(MeshBuilder& q, double x, double y0, double y1, double w, bool arched = false) {
  rectOn(q, F::mz, 0, x - w / 2 - 0.22, x + w / 2 + 0.22, y0 - 0.2, y1 + 0.2, TRIM, 0.04);
  if (arched) {
    rectOn(q, F::mz, 0, x - w / 2, x + w / 2, y0, y1 - w / 2, GLASS, 0.07);
    archOn(q, F::mz, 0, x, y1 - w, w, w, GLASS, 0.07);
  } else rectOn(q, F::mz, 0, x - w / 2, x + w / 2, y0, y1, GLASS, 0.07);
  rectOn(q, F::mz, 0, x - 0.05, x + 0.05, y0, y1, TRIM, 0.09);
  rectOn(q, F::mz, 0, x - w / 2, x + w / 2, y0 + (y1 - y0) * 0.62, y0 + (y1 - y0) * 0.62 + 0.1, TRIM, 0.09);
}

// :55 One of the range's Gothic lucarnes: stone cheeks, a window, a steep gable and its pinnacles.
inline void lucarne(MeshBuilder& q, double x, double y) {
  const double z = 1.3;
  block(q, x - 1.05, x + 1.05, z, z + 2, y, y + 2.6, TRIM);
  q.quad({{{x - 0.62, y + 0.4, z - 0.03}, {x + 0.62, y + 0.4, z - 0.03}, {x + 0.62, y + 2.3, z - 0.03}, {x - 0.62, y + 2.3, z - 0.03}}}, {0, 0, -1}, UVQ, GLASS, FIXED);
  q.quad({{{x - 1.2, y + 2.6, z}, {x + 1.2, y + 2.6, z}, {x, y + 4.6, z}, {x, y + 4.6, z}}}, {0, 0, -1}, UVQ, TRIM, FIXED);
  for (double s : {-1.0, 1.0}) {
    q.quad({{{x + s * 1.2, y + 2.6, z}, {x, y + 4.6, z}, {x, y + 4.6, z + 2}, {x + s * 1.2, y + 2.6, z + 2}}}, {s * 0.85, 0.5, 0}, UVQ, SLATE, FIXED);
    prism(q, x + s * 1.2, z + 0.05, y + 2.4, y + 3.9, 0.17, 4, TRIM, FIXED, 0.03);
  }
  prism(q, x, z + 0.05, y + 4.5, y + 5.3, 0.13, 4, TRIM, FIXED, 0.02);
}

struct Row { double y0, y1, w; bool arched; };

// :68 A range between x0 and x1: its stone wall, its tiers, the roof and its lucarnes, chimneys and crest.
inline void ranges(MeshBuilder& q, double x0, double x1, double eaves, double ridge, const std::vector<double>& bays, const std::vector<Row>& rows,
                   const std::vector<double>& chim, const std::vector<double>& luc) {
  block(q, x0, x1, 0, D, 0, eaves, STONE);
  for (double x : bays) for (const Row& r : rows) cross(q, x, r.y0, r.y1, r.w, r.arched);
  // string courses and the cornice
  for (double y : {rows[0].y1 + 0.6, rows[rows.size() - 1].y0 - 0.5}) slabOn(q, F::mz, 0, x0, x1, y, y + 0.28, 0.2, TRIM);
  slabOn(q, F::mz, 0, x0, x1, eaves - 0.6, eaves, 0.6, TRIM);
  // the plinth
  slabOn(q, F::mz, 0, x0, x1, 0, 1.05, 0.15, BAND);
  // the roof, its ridge along the range
  const double run = D / 2 + 0.15;
  roof(q, x0, x1, -0.15, D + 0.15, eaves, ridge - eaves, 0.01, run - 0.8, SLATE);
  block(q, x0 + 0.5, x1 - 0.5, D / 2 - 0.65, D / 2 + 0.65, ridge - 0.05, ridge + 0.05, LEAD);
  // the crest along the ridge
  const int n = (int)jsRound((x1 - x0) / 1.2);
  block(q, x0 + 0.5, x1 - 0.5, D / 2 - 0.03, D / 2 + 0.03, ridge + 0.72, ridge + 0.8, LEAD);
  for (int i = 0; i <= n; i++) { const double x = x0 + 0.5 + ((x1 - x0 - 1) * i) / n; block(q, x - 0.03, x + 0.03, D / 2 - 0.03, D / 2 + 0.03, ridge, ridge + 0.75, LEAD); }
  for (double x : luc) lucarne(q, x, eaves + 0.05);
  for (double x : chim) {
    block(q, x - 0.55, x + 0.55, 3.2, 4.4, eaves + 1, ridge + 2.2, TRIM);
    block(q, x - 0.66, x + 0.66, 3.1, 4.5, ridge + 2, ridge + 2.3, BAND);
  }
}

// :92 A drum with its cone: `top` the wall, `apex` the point; string courses, slit windows.
inline void drum(MeshBuilder& q, double x, double z, double r, double top, double apex, const std::vector<std::array<double, 3>>& windows, double chim, bool crenel = false) {
  prism(q, x, z, 0, top, r, 24, DRUM, plain);
  for (double y : {Y(465), Y(375)}) prism(q, x, z, y, y + 0.28, r + 0.14, 24, TRIM, plain);
  // the battered foot
  prism(q, x, z, 0, 1.6, r + 0.4, 24, BAND, plain, r);
  for (const auto& wnd : windows) {
    const double a = wnd[0], y = wnd[1], h = wnd[2];
    const double nx = jsSin(a), nz = -jsCos(a);
    const double tx = -nz, tz = nx;
    const double w = 0.46;
    const double c[2] = {x + nx * (r + 0.03), z + nz * (r + 0.03)};
    q.quad({{{c[0] - tx * w, y, c[1] - tz * w}, {c[0] + tx * w, y, c[1] + tz * w}, {c[0] + tx * w, y + h, c[1] + tz * w}, {c[0] - tx * w, y + h, c[1] - tz * w}}}, {nx, 0, nz}, UVQ, GLASS, FIXED);
  }
  double coneR = r + 0.12;
  double y0 = top;
  if (crenel) {
    // the machicolated head: a corbel ring, merlons, and the cone standing back in it
    prism(q, x, z, top - 2.1, top - 1.1, r, 24, TRIM, plain, r + 0.55);
    prism(q, x, z, top - 1.1, top, r + 0.55, 24, DRUM, plain);
    for (int i = 0; i < 16; i++) {
      const double a = ((double)i / 16) * M_PI * 2;
      box(q, x + jsSin(a) * (r + 0.45), top + 0.42, z + jsCos(a) * (r + 0.45), 0.5, 0.42, 0.5, DRUM, plain);
    }
    coneR = r - 1.4;
    y0 = top - 0.2;
  }
  prism(q, x, z, y0, apex, coneR, 20, CAP, FIXED, 0.1);
  prism(q, x, z, apex - 0.2, apex + 2.6, 0.08, 4, LEAD, FIXED, 0.03);
  box(q, x, apex + 1.4, z, 0.26, 0.04, 0.04, LEAD, FIXED);
  if (chim >= 0) {
    const double a = chim;
    const double nx = jsSin(a) * coneR * 0.5, nz = -jsCos(a) * coneR * 0.5;
    box(q, x + nx, top + 3.2, z + nz, 0.6, 3.2, 0.6, TRIM, FIXED);
    box(q, x + nx, top + 6.5, z + nz, 0.72, 0.15, 0.72, BAND, FIXED);
  }
}

}  // namespace conciergerie_ts

// conciergerie.ts:128
inline void conciergerie(MeshBuilder& out) {
  using namespace conciergerie_ts;
  MeshBuilder& q = out;
  const auto mapX = [](std::vector<double> v) { for (double& x : v) x = X(x); return v; };
  // ---- the east range: x from the Horloge to Cesar
  const std::vector<double> eastBays = mapX({182, 225, 268, 310, 352, 392, 433, 475, 518, 560, 602});
  ranges(q, X(155), X(626), Y(322), Y(245), eastBays, {{Y(445), Y(402), 1.5, false}, {Y(380), Y(340), 1.35, false}}, mapX({215, 345, 458, 545}),
         mapX({182, 225, 268, 310, 350, 392, 435, 477, 520, 562, 605}));
  // the ground floor's little square windows and arched gate
  for (double x : mapX({190, 230, 348, 382, 402, 470, 548, 572, 600})) rectOn(q, F::mz, 0, x - 0.55, x + 0.55, Y(495), Y(465), GLASS, 0.06);
  for (double x : mapX({222, 266})) {
    archOn(q, F::mz, 0, x, 0.9, 1.5, 3.1, GLASS, 0.07);
  }
  archOn(q, F::mz, 0, X(517), 0, 2.9, 4.2, DOOR, 0.07);
  // ---- the bay between the drums, its gable and its Gothic window, the little door
  block(q, X(712), X(772), 0, 2.5, 0, Y(298), STONE);
  q.quad({{{X(712), Y(298), 0}, {X(772), Y(298), 0}, {X(742), Y(250), 0}, {X(742), Y(250), 0}}}, {0, 0, -1}, UVQ, STONE, FIXED);
  roof(q, X(712), X(772), 0, 8, Y(298), Y(250) - Y(298), X(742) - X(712), 0.01, SLATE);
  archOn(q, F::mz, 0, X(740), Y(428), 3.4, 3.8, GLASS, 0.07);
  for (double s : {-1.0, 0.0, 1.0}) rectOn(q, F::mz, 0, X(740) + s * 0.65 - 0.06, X(740) + s * 0.65 + 0.06, Y(428), Y(392), TRIM, 0.09);
  archOn(q, F::mz, 0, X(740), 0.2, 2.1, 3.6, DOOR, 0.07);
  rectOn(q, F::mz, 0, X(725) - 0.3, X(725) + 0.3, Y(358), Y(345), GLASS, 0.06);
  rectOn(q, F::mz, 0, X(752) - 0.3, X(752) + 0.3, Y(358), Y(345), GLASS, 0.06);
  // ---- the drums: Cesar, Argent; Bonbec
  std::vector<std::array<double, 3>> front;
  for (double a : {-0.35, 0.35}) {
    front.push_back({a, Y(498), 2});
    front.push_back({a, Y(422), 2.2});
    front.push_back({a, Y(388), 1.6});
  }
  drum(q, X(668), -1.5, 5.1, Y(288), Y(170), front, 0.9);
  drum(q, X(815), -1.5, 5.1, Y(288), Y(165), front, -0.1);
  drum(q, X(1178), -1.5, 5.8, Y(265), Y(148), {{-0.5, Y(450), 2}, {0.5, Y(450), 2}, {-0.5, Y(395), 2}, {0.5, Y(395), 2}, {0, Y(330), 2}}, 0.7, true);
  // ---- the west range
  const std::vector<double> westBays = mapX({883, 925, 965, 1007, 1047, 1087, 1128});
  ranges(q, X(862), X(1130), Y(340), Y(272), westBays, {{Y(445), Y(405), 1.45, true}, {Y(388), Y(360), 1.2, false}}, mapX({975, 1053, 1118}), westBays);
  for (double x : westBays) rectOn(q, F::mz, 0, x - 0.5, x + 0.5, Y(495), Y(470), GLASS, 0.06);
  // and what carries it on to the Palais past the Bonbec
  block(q, X(1234), X(1234) + 7, 0, D, 0, Y(340), STONE);
  roof(q, X(1234), X(1234) + 7, -0.15, D, Y(340), 5.4, 0.01, D / 2, SLATE);
  // ---- the Tour de l'Horloge: 12 m square, 30 m to the cornice
  const double hx = X(105);
  const double H = Y(195);
  block(q, hx - 6, hx + 6, -2, 10, 0, H, STONE);
  for (double y : {Y(460), Y(388), Y(270)}) block(q, hx - 6.15, hx + 6.15, -2.15, 10.15, y, y + 0.22, TRIM);
  // its windows, front and flank, and the buttressing band at the corner
  for (const auto& w : {std::array<double, 3>{75, 435, 35}, {105, 430, 28}, {75, 380, 22}, {115, 358, 22}, {115, 270, 32}, {75, 505, 25}, {105, 500, 22}}) {
    const double px = w[0], py = w[1], ph = w[2];
    const double x = hx + (px - 105) * 0.0963;
    auto f = [&](double y0, double y1, const Rgb& c, double dd) {
      q.quad({{{x - 0.5, y0, -2 - dd}, {x + 0.5, y0, -2 - dd}, {x + 0.5, y1, -2 - dd}, {x - 0.5, y1, -2 - dd}}}, {0, 0, -1}, UVQ, c, FIXED);
    };
    f(Y(py), Y(py - ph), GLASS, 0.05);
  }
  // the east face and the great clock of 1370: Germain Pilon's blue and gold, in its carved frame
  const double fe = hx - 6;
  const double cy = 15.6;
  block(q, fe - 0.5, fe, 1.2, 8.8, 11.6, 20.6, TRIM);
  block(q, fe - 0.55, fe - 0.5, 2.2, 7.8, 12.4, 19.8, BLUE);
  ClockOpts co; co.dial = BLUE; co.rim = GOLD; co.marks = GOLD; co.hands = GOLD;
  clockFace(q, fe - 0.58, cy, 5, -1, 0, 2.2, co);
  for (double z : {2.5, 7.5}) box(q, fe - 0.7, 16, z, 0.1, 2.8, 0.45, shade(STONE, 1.05), FIXED);
  block(q, fe - 0.75, fe, 1, 9, 20.6, 21.2, GOLD);
  q.quad({{{fe - 0.76, 21.2, 1}, {fe - 0.76, 21.2, 9}, {fe - 0.76, 24, 5}, {fe - 0.76, 24, 5}}}, {-1, 0, 0}, UVQ, TRIM, FIXED);
  block(q, fe - 0.45, fe, 1, 9, 0.2, 7, BAND);
  rectOn(q, F::mx, fe - 0.45, 3.4, 6.6, 0.3, 4.6, DOOR, 0.05);
  // the roof, the chimney, the lantern with its chevrons
  block(q, hx - 6.5, hx + 6.5, -2.5, 10.5, H - 0.6, H, TRIM);
  roof(q, hx - 6.5, hx + 6.5, -2.5, 10.5, H, Y(155) - H, 3, 3, SLATE);
  const double lz = 4;
  prism(q, hx, lz, Y(155), Y(138), 2.6, 12, LEAD, FIXED, 2.3);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    beam(q, {hx + jsSin(a) * 1.95, Y(138), lz + jsCos(a) * 1.95}, {hx + jsSin(a) * 1.95, Y(112), lz + jsCos(a) * 1.95}, 0.14, LEAD);
  }
  prism(q, hx, lz, Y(138), Y(112), 1.45, 8, GLASS, FIXED);
  prism(q, hx, lz, Y(112), Y(108), 2.2, 12, GOLD, FIXED, 2);
  // the cap, slate and lead in chevrons: alternate bands
  const double yc0 = Y(108), yc1 = Y(68);
  for (int i = 0; i < 6; i++) {
    const double t0 = (double)i / 6, t1 = (double)(i + 1) / 6;
    prism(q, hx, lz, yc0 + (yc1 - yc0) * t0, yc0 + (yc1 - yc0) * t1, 1.95 * (1 - t0) + 0.05, 8, i % 2 ? GOLD : CAP, FIXED, 1.95 * (1 - t1) + 0.05);
  }
  prism(q, hx, lz, yc1, yc1 + 3, 0.07, 4, LEAD, FIXED, 0.03);
  box(q, hx + 3.6, Y(200) + 3.2, 1.8, 0.65, 4.8, 0.65, TRIM, FIXED);
  // the wall that joins the tower and the range, and the ends' returns
  block(q, X(170), X(190), 0, D, 0, Y(322), STONE);
}

}  // namespace geo
