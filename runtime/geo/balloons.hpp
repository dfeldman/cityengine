// balloons.hpp -- port of src/render/paris/balloons.ts, the DRAWN part: Paris's two tethered balloons (the Ballon de Paris over the Parc Andre-Citroen, the Vasque Paris 2024 over the
// Tuileries' Grand Bassin Rond) rising on their cables, and the float builders they draw (landmarks/paris/batch1/parks.ts citroenBallonFloat, bugs/artworks.ts vasqueFloat).
// Not ported: boarding (the Ride face, views(), cameraAboard: the ride is hands-off). Line-by-line, `// balloons.ts:N` / `// parks.ts:N` / `// artworks.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "landmarks/kit.hpp"
#include "landmarks/models.hpp"

namespace geo {
namespace balloons {

// balloons.ts:30 BalloonSpec (the boarding fields floor / offBanner are not kept)
struct Spec {
  std::string id, name; double lat, lon;
  double moored, top;                           // the rising part's local y = 0 over the ground, moored; how high it goes, metres
  double dwell, climb, hover, descend;          // seconds: moored (boardable), climbing, aloft, coming down
  double phase;                                 // where in the cycle it starts, seconds
  bool fireBowl = false;                        // the bowl of fire under its balloon; else a balloon in a net with a ring gondola
  std::string home;                             // the park it comes back to, for "Back in ..."
};
// (which there are, and how fast they rise: places/balloons.hpp; the real Ballon de Paris goes to 150 m in 6 min, here faster)

// parks.ts:215 what rises: the balloon, its net and the ring gondola, the gondola's floor at local y = 0
inline void citroenBallonFloat(MeshBuilder& out) {
  const double y = -0.3;
  const double R = 11, c = y + 15.5; const Rgb BAL = hex("#efece2"); const int N = 14;
  LatheProfile prof;
  for (int k = 0; k <= N; k++) { const double a = -M_PI / 2 + ((double)k / N) * M_PI; prof.push_back({std::max(0.02, std::cos(a) * R), c + std::sin(a) * R}); }
  column_ts::lathe(out, 0, 0, prof, 22, BAL, 0);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    for (int k = 2; k < N - 1; k += 2) {
      const double r0 = prof[k].first, y0 = prof[k].second, r1 = prof[k + 2 > N ? N : k + 2].first, y1 = prof[k + 2 > N ? N : k + 2].second;
      beam(out, {std::sin(a) * (r0 + 0.04), y0, std::cos(a) * (r0 + 0.04)}, {std::sin(a) * (r1 + 0.04), y1, std::cos(a) * (r1 + 0.04)}, 0.04, hex("#55595c"));
    }
  }
  prism(out, 0, 0, y + 0.3, y + 1.1, 3.1, 16, hex("#3a4a55"), surfaceTag("metal"));
  prism(out, 0, 0, y + 1.1, y + 2.1, 3.1, 16, hex("#6f7d86"), surfaceTag("glass"), 3.1, false);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    beam(out, {std::sin(a) * 3, y + 2.1, std::cos(a) * 3}, {std::sin(a) * 2.2, c - R + 0.4, std::cos(a) * 2.2}, 0.03, hex("#1d2124"));
  }
}

// artworks.ts:63 what rises: the flame ring, its frame and the balloon over it, the ground at local y = 0
inline void vasqueFloat(MeshBuilder& out) {
  const double metal = surfaceTag("metal"), skin = surfaceTag("stucco");
  const Rgb flame{1.0, 0.62, 0.22}, steel{0.72, 0.72, 0.7}, white{0.95, 0.95, 0.93};
  const double yr = 2.2;  // the ring: a metal band, the mist flame rising off it
  prism(out, 0, 0, yr - 0.5, yr, 3.5, 32, steel, metal, 3.5, false);
  prism(out, 0, 0, yr - 0.5, yr, 3.2, 32, steel, metal, 3.2, false);
  prism(out, 0, 0, yr, yr + 1.6, 3.4, 32, flame, skin, 2.6, true);
  for (int i = 0; i < 6; i++) {  // the frame from the ring up to the balloon's net
    const double a = ((double)i / 6) * M_PI * 2;
    box(out, std::sin(a) * 3.3, 0.4 + (yr - 0.4) / 2, std::cos(a) * 3.3, 0.08, (yr - 0.4) / 2, 0.08, steel, metal);
  }
  prism(out, 0, 0, yr, 8, 0.25, 8, steel, metal);
  const double r = 11, c = 8 + r; const int bands = 14;  // the balloon, 22 m across, in latitude bands
  for (int k = 0; k < bands; k++) {
    const double t0 = -M_PI / 2 + ((double)k / bands) * M_PI, t1 = -M_PI / 2 + ((double)(k + 1) / bands) * M_PI;
    prism(out, 0, 0, c + std::sin(t0) * r, c + std::sin(t1) * r, std::max(0.05, std::cos(t0) * r), 28, white, skin, std::max(0.05, std::cos(t1) * r), false);
  }
}

// balloons.ts:112 the cable: a thin post, scaled to its length each frame
inline void cableMesh(MeshBuilder& out) { box(out, 0, 0.5, 0, 0.04, 0.5, 0.04, {0.2, 0.2, 0.22}, surfaceTag("metal")); }

inline double smooth(double t) { return t * t * (3 - 2 * t); }  // balloons.ts:84

// balloons.ts:86 Balloon: the cycle (moored -> up -> aloft -> down) and the two per-frame matrices (Babylon's row-major layout: the rising part's sway + move; the cable's scale + move).
struct Balloon {
  Spec spec; double bx = 0, by = 0, bz = 0, t = 0; double fm[16], cm[16];
  Balloon(const Spec& s, double x, double z, double ground) : spec(s), bx(x), by(ground), bz(z), t(s.phase) { update(0); }
  double period() const { return spec.dwell + spec.climb + spec.hover + spec.descend; }
  /** balloons.ts:118 the rising part's height over its moored place, now */
  double height() const {
    const Spec& s = spec;
    double u = std::fmod(t, period());
    if (u < s.dwell) return 0;
    u -= s.dwell;
    if (u < s.climb) return s.top * smooth(u / s.climb);
    u -= s.climb;
    if (u < s.hover) return s.top;
    u -= s.hover;
    return s.top * (1 - smooth(u / s.descend));
  }
  /** the rising part's y now (ground + moored + height) */
  double y() const { return by + spec.moored + height(); }
  /** balloons.ts:133 update */
  void update(double dt) {
    t += dt;
    const double h = height(), yy = by + spec.moored + h;
    const double sw = std::min(1.0, h / 40) * 0.02;  // a little sway aloft, more the higher it is
    const double ax = sw * std::sin(t * 0.4), az = sw * std::cos(t * 0.31);
    const double cx = std::cos(ax), sx = std::sin(ax), cz = std::cos(az), sz = std::sin(az);
    const double RX[16] = {1, 0, 0, 0, 0, cx, sx, 0, 0, -sx, cx, 0, 0, 0, 0, 1}, RZ[16] = {cz, sz, 0, 0, -sz, cz, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    double M[16];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { double s = 0; for (int k = 0; k < 4; k++) s += RX[i * 4 + k] * RZ[k * 4 + j]; M[i * 4 + j] = s; }
    M[12] += bx; M[13] += yy; M[14] += bz;  // (* Translation: the last row of a rotation is 0 0 0 1)
    for (int i = 0; i < 16; i++) fm[i] = M[i];
    const double sy = std::max(0.01, spec.moored + h);
    const double C[16] = {1, 0, 0, 0, 0, sy, 0, 0, 0, 0, 1, 0, bx, by, bz, 1};
    for (int i = 0; i < 16; i++) cm[i] = C[i];
  }
};

}  // namespace balloons
}  // namespace geo
