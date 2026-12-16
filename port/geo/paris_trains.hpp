// Paris's rolling-stock models, line-by-line ports of src/render/paris/trains.ts: the RATP's Citadis trams, the MP 73
// metro on the viaducts, the RER Z 2N, the MI09, the Transilien Francilien, the TER Regiolis, the TGV Duplex in inOui's
// and Ouigo's colours, and the Montmartre funicular's cabin. Each `// file.ts:N` tag gives the TS line the code follows.
// Helpers local to the TS file live in namespace geo::paris_trains_ts. Math as in sf_trains.hpp.
// Golden: port/golden/trains.ts (PARIS_STOCK, every variant) vs port/tests/trains_test.cpp.
#pragma once
#include <cmath>
#include <optional>
#include <vector>

#include "jsnum.hpp"
#include "trains_helpers.hpp"

namespace geo {
namespace paris_trains_ts {

// paris/trains.ts:15-17
const Rgb LAMP{1.0, 0.95, 0.8};
const Rgb RED{0.9, 0.08, 0.06};

// paris/trains.ts:24 citadisBody(out, doors)
inline void citadisBody(MeshBuilder& out, const std::vector<double>& doors) {
  const Rgb glass{0.16, 0.2, 0.23};
  const Rgb dark{0.13, 0.13, 0.14};
  const Rgb roof{0.62, 0.64, 0.66};
  const Rgb accent{0.35, 0.6, 0.45};
  box(out, 0, 0.95, 0, 1.32, 0.6, 4.08, {1, 1, 1});
  box(out, 0, 2.02, 0, 1.325, 0.52, 3.96, glass, FIXED);
  for (double k : {-1.33, 1.33}) box(out, k, 1.52, 0, 0.012, 0.03, 3.96, {0.85, 0.86, 0.87}, FIXED);
  box(out, 0, 2.78, 0, 1.32, 0.24, 4.08, {1, 1, 1});
  box(out, 0, 3.07, 0, 1.18, 0.07, 4.0, roof, FIXED);
  box(out, 0, 0.3, 0, 1.24, 0.14, 3.95, dark, FIXED);
  // the livery's stripe low down, and the doors: dark glazed leaves in both sides
  for (double k : {-1.33, 1.33}) box(out, k, 0.62, 0, 0.012, 0.06, 4.0, accent, FIXED);
  for (double z : doors) for (double k : {-1.335, 1.335}) box(out, k, 1.45, z, 0.012, 1.0, 0.62, glass, FIXED);
  // the gangway bellows at each end
  for (int e : {-1, 1}) box(out, 0, 1.6, e * 4.14, 1.18, 1.25, 0.08, dark, FIXED);
}

// paris/trains.ts:41 citadisMid(out)
inline void citadisMid(MeshBuilder& out) {
  citadisBody(out, {-1.9, 1.9});
  // the pantograph on its roof: a folded arm and the collector bar
  const Rgb dark{0.13, 0.13, 0.14};
  box(out, 0, 3.22, 0, 0.6, 0.08, 1.2, {0.5, 0.52, 0.54}, FIXED);
  box(out, 0, 3.55, -0.3, 0.04, 0.3, 0.04, dark, FIXED);
  box(out, 0, 3.55, 0.3, 0.04, 0.3, 0.04, dark, FIXED);
  box(out, 0, 3.87, 0, 0.8, 0.03, 0.08, dark, FIXED);
}

// paris/trains.ts:51 citadisCab(out, lamp = [1.0, 0.95, 0.8])
inline void citadisCab(MeshBuilder& out, const Rgb& lamp = LAMP) {
  citadisBody(out, {-1.2});
  const Rgb glass{0.16, 0.2, 0.23};
  // the raked nose: a lower face, the big windscreen leaning back, the roof carried over it
  box(out, 0, 0.95, 4.45, 1.28, 0.6, 0.4, {1, 1, 1});
  box(out, 0, 2.0, 4.35, 1.22, 0.5, 0.28, glass, FIXED);
  box(out, 0, 2.72, 4.2, 1.26, 0.2, 0.2, {1, 1, 1});
  box(out, 0, 0.5, 4.82, 1.1, 0.12, 0.05, {0.13, 0.13, 0.14}, FIXED);
  for (double x : {-0.85, 0.85}) box(out, x, 0.95, 4.86, 0.18, 0.07, 0.02, lamp, EMIT);
  // the destination board over the windscreen
  box(out, 0, 2.62, 4.42, 0.7, 0.09, 0.02, {1.0, 0.72, 0.2}, EMIT);
}

// paris/trains.ts:70 metroCar(out): a Line 6 MP 73 car on a viaduct, 15 m
inline void metroCar(MeshBuilder& out) {
  const Rgb glass{0.15, 0.19, 0.22};
  const Rgb dark{0.12, 0.12, 0.13};
  const Rgb band{0.12, 0.42, 0.5};
  box(out, 0, 1.25, 0, 1.2, 0.95, 7.4, {1, 1, 1});
  box(out, 0, 1.75, 0, 1.205, 0.38, 7.1, glass, FIXED);
  box(out, 0, 2.28, 0, 1.12, 0.1, 7.35, {0.8, 0.81, 0.83}, FIXED);
  box(out, 0, 2.42, 0, 0.9, 0.06, 7.2, {0.72, 0.73, 0.75}, FIXED);
  for (double k : {-1.205, 1.205}) {
    box(out, k, 0.62, 0, 0.012, 0.16, 7.4, band, FIXED);
    for (double z : {-5.6, -2.8, 0.0, 2.8, 5.6}) box(out, k, 1.25, z, 0.013, 0.85, 0.55, glass, FIXED);
  }
  // the bogies' rubber tyres and guide wheels, dark under the floor
  box(out, 0, 0.22, 0, 1.0, 0.2, 7.0, dark, FIXED);
  for (int e : {-1, 1}) box(out, 0, 1.3, e * 7.45, 1.0, 0.9, 0.06, dark, FIXED);
}

// paris/trains.ts:90 rerCar(out): a double-deck RER / Transilien car, 24 m
inline void rerCar(MeshBuilder& out) {
  const Rgb glass{0.15, 0.19, 0.22};
  const Rgb dark{0.12, 0.12, 0.13};
  box(out, 0, 2.05, 0, 1.45, 1.6, 11.9, {1, 1, 1});
  box(out, 0, 3.72, 0, 1.3, 0.12, 11.8, {0.7, 0.71, 0.73}, FIXED);
  for (double k : {-1.455, 1.455}) {
    box(out, k, 1.45, 0, 0.012, 0.35, 9.4, glass, FIXED);
    box(out, k, 2.85, 0, 0.012, 0.38, 9.4, glass, FIXED);
    box(out, k, 0.85, 0, 0.012, 0.09, 11.9, {0.13, 0.25, 0.55}, FIXED);
    box(out, k, 0.7, 0, 0.012, 0.05, 11.9, {0.75, 0.12, 0.15}, FIXED);
    for (double z : {-10.2, 10.2}) box(out, k, 1.65, z, 0.013, 1.05, 0.7, glass, FIXED);
  }
  box(out, 0, 0.35, 0, 1.1, 0.3, 11.2, dark, FIXED);
  for (int e : {-1, 1}) box(out, 0, 2.0, e * 11.95, 1.2, 1.4, 0.06, dark, FIXED);
}

// paris/trains.ts:110 lamps(out, half, y, x, colour): two lamps low on the end face
inline void lamps(MeshBuilder& out, double half, double y, double x, const Rgb& colour) {
  const double z = jsSign(half) * (std::fabs(half) + 0.09);
  for (int s : {-1, 1}) box(out, s * x, y, z, 0.14, 0.07, 0.02, colour, EMIT);
}

// paris/trains.ts:131 — the lofted bodies by cross-section
struct Slice { double z, w, y0, y1, c; };
struct PaintV { V3 c; double tag = 0; };
using Paint = std::function<PaintV(double x, double y, double z)>;

// paris/trains.ts:133 ring(q): the six corners of a slice, round from the bottom left
inline std::array<V3, 6> ring(const Slice& q) {
  return {{{-q.w, q.y0, q.z}, {q.w, q.y0, q.z}, {q.w, q.y1 - q.c, q.z}, {q.w - q.c, q.y1, q.z}, {-q.w + q.c, q.y1, q.z}, {-q.w, q.y1 - q.c, q.z}}};
}

// paris/trains.ts:140 capSlice(out, q, dir, colour, tag): a slice's face closed over, facing dir along z
inline void capSlice(MeshBuilder& out, const Slice& q, int dir, const Rgb& colour, double tag) {
  const std::array<V3, 6> r = ring(q);
  const V3 c = {0, (q.y0 + q.y1) / 2, q.z};
  for (size_t i = 0; i < 6; i++) out.quad({{c, r[i], r[(i + 1) % 6], r[(i + 1) % 6]}}, {0, 0, (double)dir}, UVQ, colour, tag);
}

// paris/trains.ts:148 loft(out, s, paint): panels between slices, painted at their middles
inline void loft(MeshBuilder& out, const std::vector<Slice>& s, const Paint& paint) {
  for (size_t i = 0; i + 1 < s.size(); i++) {
    const std::array<V3, 6> a = ring(s[i]);
    const std::array<V3, 6> b = ring(s[i + 1]);
    const double cy = (s[i].y0 + s[i].y1 + s[i + 1].y0 + s[i + 1].y1) / 4;
    for (size_t j = 0; j < 6; j++) {
      const size_t k = (j + 1) % 6;
      const std::array<V3, 4> P = {{a[j], a[k], b[k], b[j]}};
      const double d1[3] = {P[2][0] - P[0][0], P[2][1] - P[0][1], P[2][2] - P[0][2]};
      const double d2[3] = {P[3][0] - P[1][0], P[3][1] - P[1][1], P[3][2] - P[1][2]};
      V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
      const double l = jsHypot({n[0], n[1], n[2]});
      if (l < 1e-6) continue;
      n = {n[0] / l, n[1] / l, n[2] / l};
      const double mx = (P[0][0] + P[1][0] + P[2][0] + P[3][0]) / 4;
      const double my = (P[0][1] + P[1][1] + P[2][1] + P[3][1]) / 4;
      const double mz = (P[0][2] + P[1][2] + P[2][2] + P[3][2]) / 4;
      if (n[0] * mx + n[1] * (my - cy) < 0) n = {-n[0], -n[1], -n[2]};
      const PaintV pv = paint(mx, my, mz);
      out.quad(P, n, UVQ, pv.c, pv.tag);
    }
  }
}

const Rgb GLASS{0.13, 0.16, 0.19};
const Rgb DARK{0.12, 0.12, 0.13};
const Rgb ROOF{0.6, 0.61, 0.63};
const Rgb WHITE{1, 1, 1};

// paris/trains.ts:159 shell(out, z0, z1, w, y0, y1, c): a straight body, its ends closed
inline void shell(MeshBuilder& out, double z0, double z1, double w, double y0, double y1, double c) {
  const Slice a{z0, w, y0, y1, c};
  const Slice b{z1, w, y0, y1, c};
  loft(out, {a, b}, [](double, double, double) { return PaintV{WHITE, BODY}; });
  capSlice(out, a, -1, DARK, FIXED);
  capSlice(out, b, 1, DARK, FIXED);
}

// paris/trains.ts:172 bogies(out, zs, w = 1.05)
inline void bogies(MeshBuilder& out, const std::vector<double>& zs, double w = 1.05) {
  for (double z : zs) {
    box(out, 0, 0.42, z, w, 0.2, 1.35, DARK, FIXED);
    for (double k : {-w, w}) box(out, k, 0.38, z, 0.03, 0.26, 1.2, {0.2, 0.2, 0.21}, FIXED);
  }
}

// paris/trains.ts:180 pantograph(out, y, z): folded on the roof, its frame on insulators, the collector bar over
inline void pantograph(MeshBuilder& out, double y, double z) {
  box(out, 0, y + 0.06, z, 0.55, 0.06, 0.7, {0.45, 0.46, 0.48}, FIXED);
  strut(out, {0, y + 0.12, z - 0.5}, {0, y + 0.7, z + 0.6}, 0.05, 0.05, DARK);
  strut(out, {0, y + 0.7, z + 0.6}, {0, y + 1.2, z - 0.2}, 0.04, 0.04, DARK);
  box(out, 0, y + 1.22, z - 0.2, 0.85, 0.025, 0.06, DARK, FIXED);
}

// paris/trains.ts:187 panes(out, x, y, hy, z0, z1, n, colour = GLASS)
inline void panes(MeshBuilder& out, double x, double y, double hy, double z0, double z1, int n, const Rgb& colour = GLASS) {
  const double step = (z1 - z0) / n;
  for (int i = 0; i < n; i++) for (double k : {-x, x}) box(out, k, y, z0 + step * (i + 0.5), 0.012, hy, step * 0.42, colour, FIXED);
}

// paris/trains.ts:196 — a TGV's colours
struct TgvPaint { Rgb band, door, frame, lip; };
const TgvPaint INOUI{{0.46, 0.13, 0.3}, {0.46, 0.13, 0.3}, {0.32, 0.33, 0.36}, {0.4, 0.4, 0.43}};
const TgvPaint OUIGO{{0.92, 0.22, 0.55}, {0.92, 0.22, 0.55}, {0.08, 0.38, 0.62}, {0.92, 0.22, 0.55}};

// paris/trains.ts:207 duplexTrailer(out, zc, p): 18.7 m between the articulations, two decks of windows
inline void duplexTrailer(MeshBuilder& out, double zc, const TgvPaint& p) {
  const double H = 9.25;
  shell(out, zc - H, zc + H, 1.45, 0.62, 4.3, 0.45);
  box(out, 0, 4.31, zc, 0.95, 0.02, H - 0.2, ROOF, FIXED);
  for (double k : {-1.455, 1.455}) {
    // the window surround, a dark band the length of the saloons on each deck, and the panes on it
    box(out, k, 1.62, zc, 0.01, 0.36, 6.5, p.frame, FIXED);
    box(out, k, 3.12, zc, 0.01, 0.38, 7.6, p.frame, FIXED);
    box(out, k, 0.8, zc, 0.01, 0.13, H, p.band, FIXED);
  }
  panes(out, 1.468, 1.62, 0.26, zc - 6.3, zc + 6.3, 8);
  panes(out, 1.468, 3.12, 0.28, zc - 7.4, zc + 7.4, 9);
  // a door at one end, over the bogie, at the platform's height
  for (double k : {-1.46, 1.46}) {
    box(out, k, 1.7, zc + 8.0, 0.012, 1.0, 0.62, p.door, FIXED);
    box(out, k, 1.95, zc + 8.0, 0.016, 0.45, 0.2, GLASS, FIXED);
  }
  // the gangway at the articulation
  box(out, 0, 2.3, zc - H, 1.1, 1.55, 0.12, DARK, FIXED);
}

// paris/trains.ts:240 powerCar(out, z0, p, lamp): a TGV power car from z0 to its nose's tip at z0 + 20.2
inline void powerCar(MeshBuilder& out, double z0, const TgvPaint& p, const Rgb& lamp) {
  const std::vector<Slice> s = {
    {z0, 1.45, 0.62, 4.05, 0.4},
    {z0 + 13.6, 1.45, 0.62, 4.05, 0.4},
    {z0 + 15.0, 1.44, 0.62, 3.86, 0.5},
    {z0 + 16.4, 1.4, 0.63, 3.36, 0.6},
    {z0 + 17.7, 1.3, 0.64, 2.72, 0.62},
    {z0 + 18.8, 1.12, 0.66, 2.06, 0.58},
    {z0 + 19.6, 0.84, 0.7, 1.52, 0.42},
    {z0 + 20.2, 0.44, 0.78, 1.12, 0.16},
  };
  loft(out, s, [&](double x, double y, double z) {
    const double t = z - z0;
    // the windscreen: the top and its shoulders between the roof's end and the nose
    if (t > 14.4 && t < 17.9 && y > 2.55 && (std::fabs(x) < 1.3 || y > 3.0)) return PaintV{GLASS, FIXED};
    if (y < 1.0 || (t > 18.4 && y < 1.3)) return PaintV{p.lip, FIXED};
    return PaintV{WHITE, BODY};
  });
  capSlice(out, s.back(), 1, p.lip, FIXED);
  capSlice(out, s[0], -1, DARK, FIXED);
  for (double k : {-1.455, 1.455}) {
    box(out, k, 0.8, z0 + 7, 0.01, 0.13, 7, p.band, FIXED);
    // the louvres, and the cab's side window and door behind the windscreen
    for (int i = 0; i < 4; i++) for (double d : {-0.3, 0.0, 0.3}) box(out, k, 2.95, z0 + 2.6 + i * 2.3 + d, 0.012, 0.42, 0.08, p.frame, FIXED);
    box(out, k, 2.85, z0 + 13.0, 0.012, 0.32, 0.4, GLASS, FIXED);
    box(out, k, 2.05, z0 + 12.3, 0.012, 1.2, 0.03, DARK, FIXED);
  }
  for (double x : {-0.42, 0.42}) box(out, x, 1.0, z0 + 19.95, 0.14, 0.05, 0.2, lamp, EMIT);
  box(out, 0, 4.06, z0 + 6.5, 0.9, 0.02, 6.2, ROOF, FIXED);
  pantograph(out, 4.05, z0 + 3.0);
  bogies(out, {z0 + 3.2, z0 + 16.2});
}

// paris/trains.ts:270 tgv(p): the TGV's model cars: mid two trailers; head a trailer with the power car ahead
struct Cars { Build mid, head, tail; };
inline Cars tgv(const TgvPaint& p) {
  auto cab = [p](const Rgb& lamp) -> Build {
    return [p, lamp](MeshBuilder& o) {
      duplexTrailer(o, -9.35, p);
      powerCar(o, 0.15, p, lamp);
      bogies(o, {-18.7});
    };
  };
  Cars c;
  c.mid = [p](MeshBuilder& o) { duplexTrailer(o, -9.35, p); duplexTrailer(o, 9.35, p); bogies(o, {-18.7, 0}); };
  c.head = cab(LAMP);
  c.tail = turned(cab(RED));
  return c;
}

// paris/trains.ts:286 — a single-deck articulated unit's colours
struct UnitPaint { Rgb band, door, frame, face; double height, nose; };
// paris/trains.ts:291 Francilien (Z 50000), Régiolis (Coradia Polyvalent)
const UnitPaint FRANCILIEN{{0.1, 0.62, 0.62}, {0.1, 0.62, 0.62}, {0.08, 0.09, 0.1}, {0.08, 0.09, 0.1}, 3.85, 0.9};
const UnitPaint REGIOLIS{{0.1, 0.3, 0.62}, {0.1, 0.3, 0.62}, {0.16, 0.17, 0.19}, {0.1, 0.3, 0.62}, 3.95, 1.6};

// paris/trains.ts:298 unitBody(out, zc, p, cab = false): one 11.2 m body of a unit, centred on zc
inline void unitBody(MeshBuilder& out, double zc, const UnitPaint& p, bool cab = false) {
  const double H = 5.5;
  const double W = 1.56;
  const double y1 = p.height;
  const double front = cab ? 4.4 : H;
  shell(out, zc - H, zc + front, W, 0.55, y1, 0.35);
  // the roof's fairing over the equipment, and the bellows at the articulation
  box(out, 0, y1 + 0.12, zc, 1.0, 0.12, H - 0.6, ROOF, FIXED);
  box(out, 0, 2.2, zc - H, 1.25, 1.5, 0.12, DARK, FIXED);
  for (double k : {-W - 0.005, W + 0.005}) {
    box(out, k, 2.05, zc + (front - H) / 2, 0.01, 0.6, (front + H) / 2 - 0.3, p.frame, FIXED);
    box(out, k, 1.3, zc + (front - H) / 2, 0.01, 0.06, (front + H) / 2, p.band, FIXED);
    // the wide plug door at mid-body, its two leaves glazed
    box(out, k, 1.6, zc, 0.012, 1.05, 0.98, p.door, FIXED);
    for (double z : {-0.42, 0.42}) box(out, k, 1.95, zc + z, 0.016, 0.55, 0.32, GLASS, FIXED);
  }
  panes(out, W + 0.018, 2.05, 0.48, zc - H + 0.4, zc - 1.1, 2);
  panes(out, W + 0.018, 2.05, 0.48, zc + 1.1, zc + front - 0.4, 2);
}

// paris/trains.ts:322 unitCab(out, zc, p, lamp): the raked cab on a unit's front body
inline void unitCab(MeshBuilder& out, double zc, const UnitPaint& p, const Rgb& lamp) {
  const double z = zc + 4.4;
  const double y1 = p.height;
  const double n = p.nose;
  const std::vector<Slice> s = {
    {z, 1.56, 0.55, y1, 0.35},
    {z + 0.5, 1.55, 0.55, y1 - 0.12, 0.42},
    {z + 0.5 + n * 0.55, 1.5, 0.58, y1 - 0.75, 0.5},
    {z + 0.5 + n, 1.38, 0.62, 1.7, 0.35},
    {z + 0.62 + n, 1.2, 0.66, 1.15, 0.2},
  };
  loft(out, s, [&](double, double y, double zz) {
    if (zz > z + 0.2 && y > 1.55) return PaintV{GLASS, FIXED};
    if (zz > z + 0.2) return PaintV{p.face, FIXED};
    return PaintV{WHITE, BODY};
  });
  capSlice(out, s.back(), 1, p.face, FIXED);
  for (double x : {-0.8, 0.8}) box(out, x, 0.92, z + 0.64 + n, 0.2, 0.06, 0.03, lamp, EMIT);
  // the destination board over the windscreen
  box(out, 0, y1 - 0.3, z + 0.6, 0.6, 0.08, 0.08, {1.0, 0.72, 0.2}, EMIT);
}

// paris/trains.ts:343 unit(p): a unit's model cars: two bodies to a car, the head's front body the cab
inline Cars unit(const UnitPaint& p) {
  auto cab = [p](const Rgb& lamp) -> Build {
    return [p, lamp](MeshBuilder& o) {
      unitBody(o, -5.6, p);
      unitBody(o, 5.6, p, true);
      unitCab(o, 5.6, p, lamp);
      bogies(o, {-11.2, 0, 8.4}, 1.1);
      pantograph(o, p.height + 0.24, -5.6);
    };
  };
  Cars c;
  c.mid = [p](MeshBuilder& o) { unitBody(o, -5.6, p); unitBody(o, 5.6, p); bogies(o, {-11.2, 0}, 1.1); };
  c.head = cab(LAMP);
  c.tail = turned(cab(RED));
  return c;
}

// paris/trains.ts:370 mi09(cab): an MI09 (RER A), double-deck, 22.4 m; `cab` is its cab's face colour, if it has one
inline Build mi09(std::optional<Rgb> cab) {
  return [cab](MeshBuilder& out) {
    const double H = 11.1;
    const double front = cab ? 10.4 : H;
    const Rgb BLUE{0.13, 0.27, 0.6};
    const Rgb REDL{0.8, 0.12, 0.16};
    shell(out, -H, front, 1.45, 0.6, 4.3, 0.4);
    box(out, 0, 4.31, 0, 0.9, 0.02, H - 0.6, ROOF, FIXED);
    for (double k : {-1.455, 1.455}) {
      box(out, k, 0.82, 0, 0.01, 0.18, H, BLUE, FIXED);
      box(out, k, 1.06, 0, 0.01, 0.035, H, REDL, FIXED);
      for (double z : {-7.6, 0.0, 7.6}) {
        box(out, k, 1.62, z, 0.012, 1.0, 0.95, BLUE, FIXED);
        for (double d : {-0.4, 0.4}) box(out, k, 1.85, z + d, 0.016, 0.62, 0.3, GLASS, FIXED);
      }
    }
    // the lower deck between the doors, the upper over the whole saloon; at the ends the mid-level windows
    for (auto ab : {std::array<double, 2>{-6.4, -1.2}, std::array<double, 2>{1.2, 6.4}}) panes(out, 1.468, 1.62, 0.3, ab[0], ab[1], 3);
    panes(out, 1.468, 3.2, 0.32, -9.8, 9.8, 10);
    box(out, 0, 2.3, -H, 1.15, 1.6, 0.1, DARK, FIXED);
    bogies(out, {-8.8, 8.8});
    if (!cab) {
      box(out, 0, 2.3, H, 1.15, 1.6, 0.1, DARK, FIXED);
      return;
    }
    const std::vector<Slice> s = {
      {front, 1.45, 0.6, 4.3, 0.4},
      {front + 0.55, 1.45, 0.6, 4.15, 0.5},
      {front + 1.05, 1.38, 0.62, 3.0, 0.5},
      {front + 1.25, 1.3, 0.66, 1.4, 0.25},
    };
    loft(out, s, [&](double, double y, double z) {
      if (z > front + 0.2 && y > 1.5) return PaintV{GLASS, FIXED};
      if (z > front + 0.2) return PaintV{BLUE, FIXED};
      return PaintV{WHITE, BODY};
    });
    capSlice(out, s.back(), 1, BLUE, FIXED);
    for (double x : {-0.95, 0.95}) box(out, x, 1.32, front + 1.2, 0.2, 0.06, 0.08, *cab, EMIT);
    box(out, 0, 3.85, front + 0.62, 0.65, 0.09, 0.06, {1.0, 0.72, 0.2}, EMIT);
    pantograph(out, 4.3, -4);
  };
}

// paris/trains.ts:428 funicularCabin(out): the Montmartre funicular's Poma cabin, about 9 m, glass nearly all over
inline void funicularCabin(MeshBuilder& out) {
  const Rgb frame{0.84, 0.85, 0.86};
  const Rgb glass{0.42, 0.55, 0.6};
  // the glazed saloon, in four bays down its length
  box(out, 0, 1.65, 0, 1.2, 1.15, 4.4, glass, FIXED);
  box(out, 0, 0.42, 0, 1.28, 0.12, 4.55, frame, FIXED);
  box(out, 0, 2.9, 0, 1.28, 0.12, 4.55, frame, FIXED);
  for (double z : {-4.45, -2.2, 0.0, 2.2, 4.45}) for (double x : {-1.22, 1.22}) box(out, x, 1.65, z, 0.06, 1.15, 0.07, frame, FIXED);
  // the ends: a deeper frame round the end glass, and the lamps
  for (int e : {-1, 1}) {
    box(out, 0, 1.65, e * 4.5, 1.25, 1.2, 0.06, frame, FIXED);
    box(out, 0, 1.65, e * 4.53, 1.0, 0.95, 0.02, glass, FIXED);
    for (double x : {-0.8, 0.8}) box(out, x, 0.7, e * 4.56, 0.12, 0.06, 0.02, LAMP, EMIT);
  }
  // the carriage and its wheels on the rails, under the level floor
  box(out, 0, 0.12, 0, 0.95, 0.18, 4.0, {0.32, 0.33, 0.35}, FIXED);
}

}  // namespace paris_trains_ts
}  // namespace geo
