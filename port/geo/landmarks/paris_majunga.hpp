// paris/defense-famous/majunga.ts — TOUR MAJUNGA (La Defense), WHOLE FILE. Line-by-line; `// majunga.ts:N` tags.
// Uses enframe (registerRing, tools: prism/cap/beam), tower.hpp faceBand/TowerFace, kit.hpp hex, js_trig.hpp (jsCos, jsSin), jsnum.hpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "paris_museums_enframe.hpp"
#include "tower.hpp"

namespace geo {

namespace majunga_ts {  // majunga.ts's file-local constants and helpers
// majunga.ts:19 ---- tunables ----
inline const Rgb GLASS = hex("#c3d5df");        // pale silvery-blue, sky in it
inline const Rgb BAND = hex("#fbfcfc");         // white floor bands
inline const Rgb LOBBY_GLASS = hex("#8fa4af");
inline const Rgb SEAM = hex("#5d6d76");         // the recess between slices
inline const Rgb LOGGIA = hex("#3b4950");       // the shadowed open terraces
inline const Rgb SLAB = hex("#f2f4f4");
inline const Rgb ROOF = hex("#c9cecf");
inline const double FLOOR = 3.9;
inline const double LOBBY_H = 10;
inline const int SEGMENTS = 6;                  // stacked stages, each stepping the outer slices outward
inline const double LEAN = 1.6;                 // how far the outer slices have moved out by the top
inline const double SEAM_GAP = 0.6;             // half-width of the seam between slices
inline const double CREST = 9;                  // the sloping crown's depth below the slice's lowest top
inline const double FOLD = 1.2;                 // the long faces bulge out at their middle fold
inline const double LOGGIA_EVERY = 3;           // floors
inline const double LOGGIA_W = 9, LOGGIA_FLOORS = 2, LOGGIA_OUT = 2.0;

// majunga.ts:36 tower axes from the lidar roof (E/N metres)
inline const enframe::EN C = {-3.0, 10.5};
inline const double TH = (-29.9 * 3.141592653589793) / 180;
inline const double UX = jsCos(TH), UZ = jsSin(TH);
// majunga.ts:38
inline enframe::EN uw(double u, double w) { return {C[0] + u * UX - w * UZ, C[1] + u * UZ + w * UX}; }

// majunga.ts:40
inline const std::vector<enframe::EN> OUTLINE = {{27.4, -31.4}, {28.1, -29.8}, {41.8, -0.3}, {27.7, 9.5}, {25.9, 10.7}, {-13.5, 38.0}, {-16.5, 31.8}, {-18.8, 33.4}, {-27.2, 21.0}, {-28.0, 19.8}, {-27.4, 19.4}, {-31.2, 11.4}, {12.6, -20.6}};

// majunga.ts:43 a slice: its plan in (u, w), its side (+1 north, -1 south, 0 middle), crown heights at u0 and u1
struct Slice { double w0, w1, u0, u1, side, hA, hB; };
inline const std::vector<Slice> SLICES = {
    {12.5, 17.5, -16, 22, 1, 180, 176},
    {-7, 12.5, -30, 28, 0, 185, 192},
    {-17.5, -7, -26, 27, -1, 177, 186},
};
}  // namespace majunga_ts

// majunga.ts:51 — export function majunga(out, fit)
inline void majunga(MeshBuilder& out, const Fit& fit) {
  using namespace majunga_ts;
  // majunga.ts:52 the wall face of the bands (TS Face); written field by field (C++17)
  TowerFace FACE;
  FACE.kind = FaceKind::bands;
  FACE.wall = BAND;
  FACE.glass = GLASS;
  FACE.floor = FLOOR;
  FACE.solid = 0.3;
  FACE.material = "metal";

  const enframe::Frame F = enframe::registerRing(OUTLINE, fit);  // majunga.ts:52
  enframe::Tools T = enframe::tools(out, F);  // majunga.ts:53 tools(out, F)
  const double y0 = F.y0;  // majunga.ts:53
  // majunga.ts:54 the ring in local x/z, anticlockwise
  auto local = [&](const std::vector<enframe::EN>& r) -> Ring {
    Ring l;
    for (const auto& en : r) l.push_back(F.xz(en[0], en[1]));
    double A = 0;
    for (size_t i = 0; i < l.size(); i++) { const P2& p = l[i]; const P2& q = l[(i + 1) % l.size()]; A += p.x * q.z - q.x * p.z; }
    if (A > 0) return l;
    std::reverse(l.begin(), l.end());
    return l;
  };
  // majunga.ts:60 a slice's plan at stage k: outer slices pushed out, long faces folded out at u=0
  auto plan = [&](const Slice& s, int k, double inset = 0) -> std::vector<enframe::EN> {
    const double shift = s.side * LEAN * ((double)k / (SEGMENTS - 1));
    const double a = s.w0 + SEAM_GAP + shift + inset, b = s.w1 - SEAM_GAP + shift - inset;
    const double fa = s.side < 0 ? FOLD : 0, fb = s.side > 0 ? FOLD : 0;
    const double u0 = s.u0 + inset, u1 = s.u1 - inset;
    return {uw(u0, a), uw(0, a - fa), uw(u1, a), uw(u1, b), uw(0, b + fb), uw(u0, b)};
  };

  // majunga.ts:68 the dark seam core between slices, full height
  T.prism({uw(-26, -8), uw(27, -8), uw(27, 13.5), uw(-26, 13.5)}, LOBBY_H, 174, SEAM, ROOF);

  for (const Slice& s : SLICES) {  // majunga.ts:70
    const double lo = jsMin(s.hA, s.hB) - CREST;
    TowerFace lobbyFins;  // majunga.ts:71
    lobbyFins.kind = FaceKind::fins;
    lobbyFins.wall = BAND;
    lobbyFins.glass = LOBBY_GLASS;
    lobbyFins.floor = LOBBY_H / 2;
    lobbyFins.pitch = 2.4;
    lobbyFins.solid = 0.12;
    lobbyFins.depth = 0.25;
    lobbyFins.continuous = true;
    lobbyFins.material = "metal";
    faceBand(out, local(plan(s, 0, 1.2)), y0, y0 + LOBBY_H, lobbyFins);
    const double stage = (lo - LOBBY_H) / SEGMENTS;  // majunga.ts:72
    for (int k = 0; k < SEGMENTS; k++) {  // majunga.ts:73
      const double ya = LOBBY_H + k * stage, yb = ya + stage;  // majunga.ts:74
      faceBand(out, local(plan(s, k)), y0 + ya, y0 + yb, FACE);  // majunga.ts:75
      T.cap(plan(s, k), yb, ROOF);  // majunga.ts:76 the little ledges where a stage steps out
    }
    // majunga.ts:78 the sloping crown: glass rising (or falling) along the slice, a white rim
    const std::vector<enframe::EN> top = plan(s, SEGMENTS - 1);  // majunga.ts:79
    auto hi = [&](double e, double n) -> double {  // majunga.ts:80
      const double u = (e - C[0]) * UX + (n - C[1]) * UZ;
      return s.hA + ((u - s.u0) / (s.u1 - s.u0)) * (s.hB - s.hA);
    };
    T.prism(top, lo, hi, GLASS, ROOF);  // majunga.ts:84
    TowerFace blankF;  // majunga.ts:85
    blankF.kind = FaceKind::blank;
    blankF.wall = BAND;
    blankF.material = "metal";
    faceBand(out, local(top), y0 + lo - 1, y0 + lo, blankF);
  }

  // majunga.ts:89 the loggias: two-storey open boxes cantilevered out of each long outer face, zigzagging up the fold
  for (const Slice& s : SLICES) {
    if (s.side == 0) continue;  // majunga.ts:90 `if (!s.side)`
    int i = 0;  // majunga.ts:91
    for (double y = LOBBY_H + 2 * FLOOR; y + LOGGIA_FLOORS * FLOOR < jsMin(s.hA, s.hB) - CREST - 4; y += LOGGIA_EVERY * FLOOR, i++) {  // majunga.ts:92
      const int k = (int)jsMin(SEGMENTS - 1, std::floor((y - LOBBY_H) / ((jsMin(s.hA, s.hB) - CREST - LOBBY_H) / SEGMENTS)));  // majunga.ts:93
      const double wf = (s.side > 0 ? s.w1 - SEAM_GAP : s.w0 + SEAM_GAP) + s.side * (LEAN * ((double)k / (SEGMENTS - 1)) + FOLD * 0.7);  // majunga.ts:94
      const double uc = (i % 2 ? 1 : -1) * (LOGGIA_W * 0.55) + (i % 3 == 2 ? 3 : 0);  // majunga.ts:95
      // majunga.ts:96 the box between two offsets out from the face
      auto box = [&](double out_, double back) -> std::vector<enframe::EN> {
        std::vector<enframe::EN> r = {uw(uc - LOGGIA_W / 2, wf + s.side * back), uw(uc + LOGGIA_W / 2, wf + s.side * back), uw(uc + LOGGIA_W / 2, wf + s.side * out_), uw(uc - LOGGIA_W / 2, wf + s.side * out_)};
        if (s.side > 0) return r;
        std::reverse(r.begin(), r.end());
        return r;
      };
      const double h = LOGGIA_FLOORS * FLOOR;  // majunga.ts:99
      T.prism(box(LOGGIA_OUT + 0.3, -0.6), y, y + 0.6, SLAB, SLAB);  // majunga.ts:100 floor slab, cantilevered
      T.prism(box(LOGGIA_OUT * 0.15, -0.6), y + 0.6, y + h - 0.5, LOGGIA, LOGGIA);  // majunga.ts:101 the shadowed recess
      T.prism(box(LOGGIA_OUT, -0.6), y + h - 0.5, y + h, SLAB, SLAB);  // majunga.ts:102 its lid
    }
  }
  // majunga.ts:105 a mast on the middle slice's high end
  const enframe::EN m = uw(20, 3);
  T.beam(V3{m[0], m[1], 192}, V3{m[0], m[1], 200}, 0.3, BAND);  // majunga.ts:106
}

}  // namespace geo
