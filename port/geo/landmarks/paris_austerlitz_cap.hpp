// paris/bugs/austerlitz-cap.ts — THE COVER OVER AUSTERLITZ'S TRACKS, WHOLE FILE. Line-by-line; `// austerlitz-cap.ts:N` tags.
#pragma once
#include <array>
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {

namespace austerlitz_cap_ts {  // austerlitz-cap.ts's file-local constants
// austerlitz-cap.ts:16
inline const Rgb CONCRETE{0.56, 0.54, 0.5};
// austerlitz-cap.ts:17
inline const Rgb SLAB{0.5, 0.49, 0.46};
// austerlitz-cap.ts:18
inline const Rgb PAVING{0.44, 0.43, 0.41};
// austerlitz-cap.ts:19
inline const Rgb RAIL{0.3, 0.32, 0.34};
// austerlitz-cap.ts:20
inline const Rgb RUST{0.42, 0.24, 0.17};
// austerlitz-cap.ts:21
inline const Rgb DARK{0.09, 0.09, 0.1};
// austerlitz-cap.ts:24 — the street's height over the floor of the cut
inline const double STREET = 8.6;
// austerlitz-cap.ts:25
inline const double BEAM = 1.4;
// austerlitz-cap.ts:26
inline const double SW = -18, NE = 34;
// austerlitz-cap.ts:27
inline const double TOP_U = -116, END_U = 178;

// austerlitz-cap.ts:29 — the slabs, down the cut, and their finishes
struct Slab { double u0, u1; Rgb top; bool site; };
inline const std::array<Slab, 3> SLABS{{
    {TOP_U, -62, PAVING, false},
    {-44, 48, SLAB, false},
    {112, END_U, CONCRETE, true},
}};
}  // namespace austerlitz_cap_ts

// austerlitz-cap.ts:35 — export function austerlitzCap(out, fit)
inline void austerlitzCap(MeshBuilder& out, const Fit& fit) {
  using namespace austerlitz_cap_ts;
  const double stone = surfaceTag("concrete");  // austerlitz-cap.ts:36
  const double floor = fit.groundAt ? fit.groundAt(0, 0) : 0;  // austerlitz-cap.ts:37
  const double street = floor + STREET;  // austerlitz-cap.ts:38
  const double bottom = floor - 1;  // austerlitz-cap.ts:39
  // austerlitz-cap.ts:41 — a block by the cut's own axes
  auto put = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& c, double tag) -> void {
    box(out, 6 - (v0 + v1) / 2, (y0 + y1) / 2, (u0 + u1) / 2 - 26, (v1 - v0) / 2, (y1 - y0) / 2, (u1 - u0) / 2, c, tag);
  };  // austerlitz-cap.ts:42-43

  // austerlitz-cap.ts:45 — the walls down to the track bed, with the pavement that runs along the top of each
  put(TOP_U, END_U, SW - 8, SW, bottom, street, CONCRETE, stone);  // austerlitz-cap.ts:46
  put(TOP_U, END_U, NE, NE + 6, bottom, street, CONCRETE, stone);  // austerlitz-cap.ts:47

  for (const Slab& s : SLABS) {  // austerlitz-cap.ts:49
    put(s.u0, s.u1, SW, NE, street - BEAM, street, s.top, stone);  // austerlitz-cap.ts:50
    // austerlitz-cap.ts:51 — what's under it reads as dark from either open end, the piers carrying it standing in front of the dark
    for (int k = 0; k < 2; k++) {  // austerlitz-cap.ts:52
      const double face = k == 0 ? s.u0 : s.u1;
      const double inward = k == 0 ? 1 : -1;
      if (face == TOP_U && inward < 0) continue;  // austerlitz-cap.ts:53
      put(face + inward * 5.5, face + inward * 6, SW, NE, bottom, street - BEAM, DARK, 0);  // austerlitz-cap.ts:54
      for (double v = SW + 4; v < NE - 2; v += 8.5) put(face + inward * 0.6, face + inward * 1.6, v - 0.45, v + 0.45, bottom, street - BEAM, CONCRETE, stone);  // austerlitz-cap.ts:55
    }  // austerlitz-cap.ts:56
    if (s.site) {  // austerlitz-cap.ts:57
      // austerlitz-cap.ts:58 — the next building's steel, as far as it has got
      for (double u = s.u0 + 6; u < s.u1 - 2; u += 11)
        for (double v = SW + 6; v < NE - 2; v += 11) put(u - 0.3, u + 0.3, v - 0.3, v + 0.3, street, street + 4.5, RUST, stone);  // austerlitz-cap.ts:59
      for (double u = s.u0 + 6; u < s.u1 - 2; u += 22) put(u - 0.2, u + 0.2, SW + 6, NE - 7, street + 4.2, street + 4.6, RUST, stone);  // austerlitz-cap.ts:60
    }  // austerlitz-cap.ts:61
  }  // austerlitz-cap.ts:62

  // austerlitz-cap.ts:64 — railings round the open cuts
  auto rail = [&](double u0, double u1, double v0, double v1) -> void { put(u0, u1, v0, v1, street, street + 1.1, RAIL, stone); };  // austerlitz-cap.ts:65
  const std::array<std::array<double, 2>, 2> cuts{{{-62, -44}, {48, 112}}};  // austerlitz-cap.ts:66
  for (const auto& cut : cuts) {
    const double u0 = cut[0], u1 = cut[1];
    rail(u0, u1, SW - 0.1, SW);  // austerlitz-cap.ts:67
    rail(u0, u1, NE, NE + 0.1);  // austerlitz-cap.ts:68
    rail(u0 - 0.1, u0, SW, NE);  // austerlitz-cap.ts:69
    rail(u1, u1 + 0.1, SW, NE);  // austerlitz-cap.ts:70
  }  // austerlitz-cap.ts:71
  rail(TOP_U - 0.1, TOP_U, SW, NE);  // austerlitz-cap.ts:72
}

}  // namespace geo
