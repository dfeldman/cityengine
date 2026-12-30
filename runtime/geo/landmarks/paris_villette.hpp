// landmarks/paris/venues/villette.ts — the Parc de la Villette folies (FOLIE table, 25 entries) and the Grande Halle.
// Line-by-line; `// villette.ts:N`. Keys: folie<code> and grandeHalle (see has/build at the bottom).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "kit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"

namespace geo {
namespace villette_ts {

// villette.ts:29-34
inline const Rgb RED = {0.72, 0.08, 0.07};
inline const Rgb RED_DK = {0.52, 0.05, 0.05};
inline const Rgb GLASS = {0.16, 0.2, 0.23};
constexpr double CELL = 3.6;
constexpr double HALF = 5.4;

// bowl.ts:39 quadN — a quad with its normal flipped toward `want`
inline void quadN(MeshBuilder& out, const std::vector<V3>& p, const V3& want, const Rgb& c, double tag = FIXED) {
  const double d1[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  const double d2[3] = {p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]};
  V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
  const double l = jsHypot({n[0], n[1], n[2]});
  if (l < 1e-9) return;
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[0] * want[0] + n[1] * want[1] + n[2] * want[2] < 0) n = {-n[0], -n[1], -n[2]};
  out.quad({p[0], p[1], p[2], p[3]}, n, UVQ, c, tag);
}

// villette.ts:38-52 — the Extra union
struct Extra {
  std::string k;
  double x = 0, z = 0;
  std::optional<double> r, h, y;
  double x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::string side;
  double len = 0;
};
struct FolieSpec { std::array<std::string, 3> layers; std::vector<Extra> extras; };

inline Extra helix(double x, double z, std::optional<double> r = {}, std::optional<double> h = {}) { Extra e; e.k = "helix"; e.x = x; e.z = z; e.r = r; e.h = h; return e; }
inline Extra drum(double x, double z, double r, double h) { Extra e; e.k = "drum"; e.x = x; e.z = z; e.r = r; e.h = h; return e; }
inline Extra annex(double x0, double x1, double z0, double z1, double h) { Extra e; e.k = "annex"; e.x0 = x0; e.x1 = x1; e.z0 = z0; e.z1 = z1; e.h = h; return e; }
inline Extra canopy(const char* side, double len, std::optional<double> y = {}) { Extra e; e.k = "canopy"; e.side = side; e.len = len; e.y = y; return e; }
inline Extra roofE(double x0, double x1, double z0, double z1, double y) { Extra e; e.k = "roof"; e.x0 = x0; e.x1 = x1; e.z0 = z0; e.z1 = z1; e.y = y; return e; }
inline Extra stairE(const char* side) { Extra e; e.k = "stair"; e.side = side; return e; }
inline Extra wheel(const char* side) { Extra e; e.k = "wheel"; e.side = side; return e; }
inline Extra tower(double x, double z) { Extra e; e.k = "tower"; e.x = x; e.z = z; return e; }
inline Extra walk(const char* side, double len) { Extra e; e.k = "walk"; e.side = side; e.len = len; return e; }
inline Extra clockE(const char* side) { Extra e; e.k = "clock"; e.side = side; return e; }
inline Extra mast() { Extra e; e.k = "mast"; return e; }

// villette.ts:54-80 — FOLIE
inline const std::map<std::string, FolieSpec>& FOLIE() {
  static const std::map<std::string, FolieSpec> m = {
    {"J5", {{"R.RR.R...", ".........", "...  .   "}, {roofE(-5.4, 5.4, -5.4, 1.8, 7.2), walk("+x", 14)}}},
    {"L1", {{"RGRRGRRRR", "R.RGRG...", "..R ....R"}, {canopy("-z", 6)}}},
    {"L2", {{"RGRGGGRGR", "RRR.G.RRR", "..R.  R.."}, {drum(-11, 1, 5, 4.5), wheel("+x")}}},
    {"L3", {{"RRRGGRRRR", "R.R...R.R", ".. .  ..R"}, {stairE("+x")}}},
    {"L4", {{"R.R...R.R", ".........", "........."}, {canopy("-z", 8, 7.2), canopy("+z", 8, 7.2)}}},
    {"L5", {{"RGRGGGRGR", "R.RRGR...", "R.. . ..R"}, {helix(6.5, -3.4), annex(-5.4, 5.4, -11.8, -5.5, 3.6)}}},
    {"L6", {{"RRRGGGRRR", ".R.....R.", ". .   . ."}, {walk("-z", 10)}}},
    {"L7", {{"RRRRGRRRR", "RR.R...R.", "R .   ..."}, {tower(3.6, 3.6)}}},
    {"L8", {{"RGRGGGRRR", "R.RR.R...", "........."}, {wheel("-x")}}},
    {"L9", {{"RGRGGGRGR", "RRRGGGRRR", ".R.R.R.R."}, {annex(-20.2, -5.6, -6, 9, 4.5), canopy("+x", 5)}}},
    {"N1", {{"RRRRGRRRR", "RRRR.RRRR", ". . R . ."}, {clockE("-z"), mast()}}},
    {"N4", {{"RRRGGGRRR", ".R.R.R.R.", "........."}, {mast(), stairE("-x")}}},
    {"N5", {{"RGRGGGRGR", "R.R.R.R.R", "... . ..."}, {helix(5.7, 6.2, 2.2)}}},
    {"N6", {{"RGRGGGRGR", "RRR...RRR", "R.R . R.R"}, {helix(-4.4, -5.8, 3.2, 8.5)}}},
    {"N7", {{"RRRGGGRRR", "R...R...R", ".  ...  ."}, {wheel("+z"), roofE(-11.9, -5.4, 3.9, 5.9, 3.6)}}},
    {"N8", {{"RRRRRRRGR", "RRRRGRRRR", ".R.....R."}, {tower(-3.6, 3.6)}}},
    {"N9", {{"R.RR.RR.R", "RRR...RRR", "........."}, {canopy("+z", 7)}}},
    {"P4", {{"RGRRGRRRR", "R.R...R.R", ".. .  ..R"}, {stairE("-z")}}},
    {"P5", {{"RGRGGGRGR", "R.RRRR...", ". .  ...."}, {helix(6.5, -4.1, 2.5), walk("-x", 8)}}},
    {"P6", {{"RRRGGGRRR", ".R.....R.", "         "}, {stairE("+z"), mast()}}},
    {"P7", {{"GGGGGGRGR", "R.R...RRR", ". .  ..R."}, {annex(-5.9, 0.1, -16, -5.6, 3.6)}}},
    {"P8", {{"RGRGGGRGR", "R.RR.RR.R", "........."}, {roofE(5.9, 22, -7.6, 5.4, 6)}}},
    {"R4", {{"R.R...R.R", ".........", "........."}, {walk("+z", 16), walk("-z", 16), stairE("-x")}}},
    {"R5", {{"RRR...RRR", ".........", ".R.R.R.R."}, {walk("-x", 14), walk("+z", 12)}}},
    {"R6", {{"RGRGGGRGR", "RRR.R.RRR", ". .   . ."}, {helix(6.8, -2.7, 2.6)}}},
  };
  return m;
}

struct SideInfo { double n[2]; double t[2]; };
// villette.ts:83
inline SideInfo SIDE(const std::string& s) {
  if (s == "-x") return {{-1, 0}, {0, 1}};
  if (s == "+x") return {{1, 0}, {0, -1}};
  if (s == "-z") return {{0, -1}, {-1, 0}};
  return {{0, 1}, {1, 0}};
}

// the TS `[a, b].map(p => p.map(v => v.toFixed(1)).join(','))`
inline std::string fix1(double v) {
  char b[64];
  std::snprintf(b, sizeof b, "%.1f", v);
  std::string s = b;
  if (s == "-0.0") s = "0.0";
  return s;
}
inline std::string ptKey(const V3& p) { return fix1(p[0]) + "," + fix1(p[1]) + "," + fix1(p[2]); }

// villette.ts:86 folie
inline void folie(MeshBuilder& out, const Fit& fit, const FolieSpec& spec) {
  const double met = surfaceTag("metal");
  const double gl = surfaceTag("glass");
  const double g = fit.groundAt ? fit.groundAt(0, 0) : 0.5;  // villette.ts:89
  auto cell = [&](const std::string& s, int ix, int iz) -> char {  // villette.ts:90
    const size_t i = (size_t)((iz + 1) * 3 + (ix + 1));
    return i < s.size() ? s[i] : ' ';
  };
  box(out, 0, g - 0.25, 0, HALF + 0.4, 0.4, HALF + 0.4, {0.62, 0.6, 0.57}, surfaceTag("concrete"));  // villette.ts:92
  const double y0 = g + 0.15;  // villette.ts:93
  for (int ly = 0; ly < 3; ly++) {  // villette.ts:95
    for (int iz = -1; iz <= 1; iz++) for (int ix = -1; ix <= 1; ix++) {
      const char c = cell(spec.layers[ly], ix, iz);
      if (c != 'R' && c != 'G') continue;
      const double cx = ix * CELL;
      const double cz = iz * CELL;
      const double cy = y0 + ly * CELL + CELL / 2;
      box(out, cx, cy, cz, CELL / 2 - 0.12, CELL / 2 - 0.12, CELL / 2 - 0.12, c == 'R' ? RED : GLASS, c == 'R' ? met : gl);
    }
  }
  std::set<std::string> seen;  // villette.ts:108
  auto member = [&](const V3& a, const V3& b) {
    std::string ka = ptKey(a), kb = ptKey(b);
    if (kb < ka) std::swap(ka, kb);
    const std::string k = ka + "|" + kb;
    if (seen.count(k)) return;
    seen.insert(k);
    strut(out, a, b, 0.34, 0.34, RED, met, false);
  };
  for (int ly = 0; ly < 3; ly++) {  // villette.ts:115
    for (int iz = -1; iz <= 1; iz++) for (int ix = -1; ix <= 1; ix++) {
      if (cell(spec.layers[ly], ix, iz) == ' ') continue;
      const double xa = ix * CELL - CELL / 2, xb = xa + CELL;
      const double za = iz * CELL - CELL / 2, zb = za + CELL;
      const double ya = y0 + ly * CELL, yb = ya + CELL;
      const double xs[4][2] = {{xa, za}, {xb, za}, {xa, zb}, {xb, zb}};
      for (const auto& xz : xs) member({xz[0], ya, xz[1]}, {xz[0], yb, xz[1]});
      for (const double y : {ya, yb}) {
        member({xa, y, za}, {xb, y, za}); member({xa, y, zb}, {xb, y, zb});
        member({xa, y, za}, {xa, y, zb}); member({xb, y, za}, {xb, y, zb});
      }
    }
  }
  const double top = y0 + 3 * CELL;  // villette.ts:127
  for (const Extra& e : spec.extras) {  // villette.ts:128
    if (e.k == "helix") {
      const double r = e.r ? *e.r : 2.0;
      const double h = e.h ? *e.h : 10.8;
      const double gy = fit.groundAt ? fit.groundAt(e.x, e.z) : g;
      for (int i = 0; i < 8; i++) {  // villette.ts:134
        const double a = ((double)i / 8) * M_PI * 2;
        strut(out, {e.x + jsSin(a) * r, gy - 0.3, e.z + jsCos(a) * r}, {e.x + jsSin(a) * r, y0 + h, e.z + jsCos(a) * r}, 0.22, 0.22, RED, met, false);
      }
      for (const double y : {y0 + CELL, y0 + 2 * CELL, y0 + h}) prism(out, e.x, e.z, y - 0.2, y + 0.1, r + 0.08, 16, RED, met, r + 0.08, false);  // villette.ts:137
      const int steps = (int)jsRound(h / 0.2);
      for (int s = 0; s < steps; s += 2) {  // villette.ts:139
        const double a0 = ((double)s / 16) * M_PI * 2;
        const double a1 = ((double)(s + 2) / 16) * M_PI * 2;
        const double y = y0 + ((double)s / steps) * h;
        quadN(out, {{e.x + jsSin(a0) * 0.3, y, e.z + jsCos(a0) * 0.3}, {e.x + jsSin(a0) * (r - 0.2), y, e.z + jsCos(a0) * (r - 0.2)},
                    {e.x + jsSin(a1) * (r - 0.2), y + 0.4, e.z + jsCos(a1) * (r - 0.2)}, {e.x + jsSin(a1) * 0.3, y + 0.4, e.z + jsCos(a1) * 0.3}},
              {0, 1, 0}, {0.55, 0.55, 0.55}, met);
      }
      prism(out, e.x, e.z, gy - 0.3, y0 + h, 0.22, 8, RED_DK, met);  // villette.ts:149
    } else if (e.k == "drum") {
      const double gy = fit.groundAt ? fit.groundAt(e.x, e.z) : g;  // villette.ts:151
      const double R = *e.r;
      prism(out, e.x, e.z, gy - 0.3, y0 + e.h.value(), R, 24, GLASS, gl);
      prism(out, e.x, e.z, y0 + e.h.value(), y0 + e.h.value() + 0.5, R + 0.3, 24, RED, met);
      for (int i = 0; i < 12; i++) {  // villette.ts:154
        const double a = ((double)i / 12) * M_PI * 2;
        strut(out, {e.x + jsSin(a) * (R + 0.05), gy, e.z + jsCos(a) * (R + 0.05)}, {e.x + jsSin(a) * (R + 0.05), y0 + e.h.value(), e.z + jsCos(a) * (R + 0.05)}, 0.14, 0.14, RED_DK, met, false);
      }
    } else if (e.k == "annex") {
      const double eh = e.h.value();
      const double gy = fit.groundAt ? fit.groundAt((e.x0 + e.x1) / 2, (e.z0 + e.z1) / 2) : g;  // villette.ts:158
      box(out, (e.x0 + e.x1) / 2, (gy - 0.3 + y0 + eh) / 2, (e.z0 + e.z1) / 2, (e.x1 - e.x0) / 2, (y0 + eh - gy + 0.3) / 2, (e.z1 - e.z0) / 2, GLASS, gl);
      box(out, (e.x0 + e.x1) / 2, y0 + eh + 0.2, (e.z0 + e.z1) / 2, (e.x1 - e.x0) / 2 + 0.25, 0.25, (e.z1 - e.z0) / 2 + 0.25, {0.78, 0.78, 0.76}, met);
      for (double x = e.x0; x <= e.x1 + 0.01; x += (e.x1 - e.x0) / jsMax(1, jsRound((e.x1 - e.x0) / 3.6))) {  // villette.ts:161
        for (const double z : {e.z0 - 0.05, e.z1 + 0.05}) strut(out, {x, gy, z}, {x, y0 + eh, z}, 0.16, 0.16, RED_DK, met, false);
      }
    } else if (e.k == "canopy") {
      const SideInfo s = SIDE(e.side);  // villette.ts:165
      const double y = e.y ? *e.y : top;
      const double L = e.len;
      const double cx = s.n[0] * (HALF + L / 2);
      const double cz = s.n[1] * (HALF + L / 2);
      box(out, cx, y + 0.2, cz, s.n[0] != 0 ? L / 2 : HALF + 0.6, 0.2, s.n[1] != 0 ? L / 2 : HALF + 0.6, RED, met);
      for (const double t : {-HALF + 0.3, HALF - 0.3}) {  // villette.ts:172
        const V3 tip = {s.n[0] * (HALF + L * 0.8) + s.t[0] * t, y, s.n[1] * (HALF + L * 0.8) + s.t[1] * t};
        const V3 foot = {s.n[0] * HALF + s.t[0] * t, y - CELL, s.n[1] * HALF + s.t[1] * t};
        strut(out, foot, tip, 0.22, 0.22, RED, met, false);
      }
    } else if (e.k == "roof") {
      const double ey = *e.y;
      box(out, (e.x0 + e.x1) / 2, y0 + ey + 0.2, (e.z0 + e.z1) / 2, (e.x1 - e.x0) / 2, 0.22, (e.z1 - e.z0) / 2, RED, met);  // villette.ts:178
      const int nx = (int)jsMax(1, jsRound((e.x1 - e.x0) / 7));
      const int nz = (int)jsMax(1, jsRound((e.z1 - e.z0) / 7));
      for (int i = 0; i <= nx; i++) for (int j = 0; j <= nz; j++) {  // villette.ts:181
        if (i > 0 && i < nx && j > 0 && j < nz) continue;
        const double x = e.x0 + 0.3 + ((e.x1 - e.x0 - 0.6) * i) / nx;
        const double z = e.z0 + 0.3 + ((e.z1 - e.z0 - 0.6) * j) / nz;
        if (std::fabs(x) < HALF + 0.3 && std::fabs(z) < HALF + 0.3) continue;
        const double gy = fit.groundAt ? fit.groundAt(x, z) : g;
        strut(out, {x, gy - 0.2, z}, {x, y0 + ey, z}, 0.26, 0.26, RED, met, false);
      }
    } else if (e.k == "stair") {
      const SideInfo s = SIDE(e.side);  // villette.ts:190
      const double off = HALF + 0.9;
      const int steps = 24;
      for (int i = 0; i < steps; i++) {  // villette.ts:193
        const double f = (double)i / steps;
        const double t = -HALF + 0.6 + f * (2 * HALF - 1.2);
        const double x = s.n[0] * off + s.t[0] * t;
        const double z = s.n[1] * off + s.t[1] * t;
        const double y = y0 + f * 2 * CELL;
        box(out, x, y + 0.1, z, s.n[0] != 0 ? 0.75 : 0.24, 0.1, s.n[1] != 0 ? 0.75 : 0.24, RED_DK, met);
      }
      const V3 a = {s.n[0] * (off + 0.8) + s.t[0] * (-HALF + 0.6), y0 + 1, s.n[1] * (off + 0.8) + s.t[1] * (-HALF + 0.6)};  // villette.ts:202
      const V3 b = {s.n[0] * (off + 0.8) + s.t[0] * (HALF - 0.6), y0 + 2 * CELL + 1, s.n[1] * (off + 0.8) + s.t[1] * (HALF - 0.6)};
      strut(out, a, b, 0.1, 0.1, RED, met, false);
      strut(out, {a[0], y0, a[2]}, a, 0.1, 0.1, RED, met, false);
      strut(out, {b[0], b[1] - 1, b[2]}, b, 0.1, 0.1, RED, met, false);
      box(out, s.n[0] * off + s.t[0] * (HALF - 0.6), y0 + 2 * CELL, s.n[1] * off + s.t[1] * (HALF - 0.6), 0.9, 0.12, 0.9, RED, met);  // villette.ts:208
    } else if (e.k == "wheel") {
      const SideInfo s = SIDE(e.side);  // villette.ts:211
      const double R = 6.5;
      const V3 pivot = {s.n[0] * HALF, top, s.n[1] * HALF};
      std::vector<V3> rim;
      for (int i = 0; i <= 8; i++) {  // villette.ts:215
        const double a = ((double)i / 8) * (M_PI / 2);
        const double along = -jsCos(a) * R;
        rim.push_back({pivot[0] + s.n[0] * along, top + jsSin(a) * R, pivot[2] + s.n[1] * along});
      }
      for (int i = 0; i < 8; i++) strut(out, rim[i], rim[i + 1], 0.36, 0.36, RED, met, false);  // villette.ts:220
      for (int i = 0; i <= 8; i += 2) strut(out, pivot, rim[i], 0.2, 0.2, RED, met, false);
      for (const double t : {-HALF, HALF}) {  // villette.ts:222
        const V3 p0 = {pivot[0] + s.t[0] * t, top, pivot[2] + s.t[1] * t};
        strut(out, p0, {p0[0] - s.n[0] * 1.5, top + 3, p0[2] - s.n[1] * 1.5}, 0.2, 0.2, RED, met, false);
      }
    } else if (e.k == "tower") {
      prism(out, e.x, e.z, top - 0.2, top + CELL + 1.2, 1.5, 14, RED, met);  // villette.ts:227
      prism(out, e.x, e.z, top + CELL + 1.2, top + CELL + 1.5, 1.75, 14, RED_DK, met);
    } else if (e.k == "walk") {
      const SideInfo s = SIDE(e.side);  // villette.ts:230
      const double y = y0 + 2 * CELL;
      const double x0 = s.n[0] * HALF, z0 = s.n[1] * HALF;
      const double x1 = s.n[0] * (HALF + e.len), z1 = s.n[1] * (HALF + e.len);
      const double wx = s.n[0] != 0 ? 0 : 1.4, wz = s.n[1] != 0 ? 0 : 1.4;
      box(out, (x0 + x1) / 2, y + 0.12, (z0 + z1) / 2, std::fabs(x1 - x0) / 2 + wx, 0.18, std::fabs(z1 - z0) / 2 + wz, {0.66, 0.66, 0.64}, surfaceTag("concrete"));
      for (const double k : {-1.0, 1.0}) {  // villette.ts:237
        strut(out, {x0 + s.t[0] * 1.4 * k, y + 1.1, z0 + s.t[1] * 1.4 * k}, {x1 + s.t[0] * 1.4 * k, y + 1.1, z1 + s.t[1] * 1.4 * k}, 0.08, 0.08, {0.75, 0.75, 0.75}, met, false);
      }
      const double gy = fit.groundAt ? fit.groundAt((x0 + x1) / 2, (z0 + z1) / 2) : g;  // villette.ts:240
      strut(out, {x1, gy, z1}, {x1, y, z1}, 0.36, 0.36, RED, met, false);
    } else if (e.k == "clock") {
      const SideInfo s = SIDE(e.side);  // villette.ts:243
      const double cx = s.n[0] * (HALF + 0.2), cz = s.n[1] * (HALF + 0.2);
      const double y = y0 + 2.5 * CELL;
      for (int i = 0; i < 16; i++) {  // villette.ts:246
        const double a0 = ((double)i / 16) * M_PI * 2, a1 = ((double)(i + 1) / 16) * M_PI * 2;
        auto P = [&](double a, double r) -> V3 { return {cx + s.t[0] * jsSin(a) * r, y + jsCos(a) * r, cz + s.t[1] * jsSin(a) * r}; };
        quadN(out, {P(a0, 0), P(a0, 1.5), P(a1, 1.5), P(a1, 0)}, {s.n[0], 0, s.n[1]}, {0.94, 0.93, 0.9});
      }
      strut(out, {cx + s.n[0] * 0.05, y, cz + s.n[1] * 0.05}, {cx + s.n[0] * 0.05 + s.t[0] * 0.9, y + 0.4, cz + s.n[1] * 0.05 + s.t[1] * 0.9}, 0.1, 0.06, {0.1, 0.1, 0.1}, 0, false);  // villette.ts:251
      strut(out, {cx + s.n[0] * 0.05, y, cz + s.n[1] * 0.05}, {cx + s.n[0] * 0.05, y + 1.2, cz + s.n[1] * 0.05}, 0.08, 0.05, {0.1, 0.1, 0.1}, 0, false);
    } else if (e.k == "mast") {
      strut(out, {HALF - 0.2, top, HALF - 0.2}, {HALF - 0.2, top + 6, HALF - 0.2}, 0.2, 0.2, RED, met, false);  // villette.ts:255
      box(out, HALF - 0.2 + 0.7, top + 5.3, HALF - 0.2, 0.7, 0.45, 0.03, RED, met);
    }
  }
}

// villette.ts:264 grandeHalle
inline void grandeHalle(MeshBuilder& out, const Fit& fit) {
  const double met = surfaceTag("metal");
  const double gl = surfaceTag("glass");
  const Rgb IRON = {0.88, 0.88, 0.86};
  const Rgb ROOF = {0.4, 0.43, 0.45};
  const Rgb GL = {0.4, 0.48, 0.52};
  const Rgb DARK = {0.2, 0.23, 0.25};
  const double hx = jsMin(jsMax(fit.hx, 30), 45);  // villette.ts:271
  const double hz = jsMin(jsMax(fit.hz, 80), 124);
  const double g = fit.grade ? *fit.grade : 0.5;  // villette.ts:273
  const double base = g;
  const double porch = 4.5;
  const double wx = hx - porch;
  const double wz = hz - porch;
  const double aisleEaves = base + 9.5;
  const double naveX = 15;
  const double naveEaves = base + 14;
  const double ridge = base + 19;
  box(out, 0, base - 0.3, 0, hx, 0.5, hz, {0.62, 0.61, 0.58}, surfaceTag("granite"));  // villette.ts:284
  const double walls[4][5] = {{0, -wz, 0, -1, wx}, {0, wz, 0, 1, wx}, {-wx, 0, -1, 0, wz}, {wx, 0, 1, 0, wz}};
  for (const auto& w : walls) {  // villette.ts:286
    const double ax = w[0], az = w[1], nx = w[2], nz = w[3], L = w[4];
    const double tx = nz != 0 ? 1 : 0;
    const double tz = nx != 0 ? 1 : 0;
    quadN(out, {{ax - tx * L, base, az - tz * L}, {ax + tx * L, base, az + tz * L}, {ax + tx * L, aisleEaves, az + tz * L}, {ax - tx * L, aisleEaves, az - tz * L}}, {nx, 0, nz}, GL, gl);
    box(out, ax, base + 0.5, az, tx * L + std::fabs(nx) * 0.15, 0.5, tz * L + std::fabs(nz) * 0.15, {0.55, 0.53, 0.5}, surfaceTag("ashlar"));  // villette.ts:290
    const int n = (int)jsRound((2 * L) / 3);
    for (int i = 0; i <= n; i++) {  // villette.ts:292
      const double t = -L + (2 * L * i) / n;
      strut(out, {ax + tx * t + nx * 0.1, base, az + tz * t + nz * 0.1}, {ax + tx * t + nx * 0.1, aisleEaves, az + tz * t + nz * 0.1}, 0.12, 0.12, IRON, met, false);
    }
    strut(out, {ax - tx * L + nx * 0.12, base + 4.5, az - tz * L + nz * 0.12}, {ax + tx * L + nx * 0.12, base + 4.5, az + tz * L + nz * 0.12}, 0.14, 0.14, IRON, met, false);  // villette.ts:295
  }
  std::vector<std::array<double, 4>> colAt;  // villette.ts:298
  {
    const double step = (2 * hz - 2) / jsRound((2 * hz - 2) / 6);
    for (double z = -hz + 1; z <= hz - 1 + 0.01; z += (2 * hz - 2) / jsRound((2 * hz - 2) / 6)) { (void)step; colAt.push_back({-hx + 1, z, -1, 0}); colAt.push_back({hx - 1, z, 1, 0}); }
    for (double x = -hx + 1; x <= hx - 1 + 0.01; x += (2 * hx - 2) / jsRound((2 * hx - 2) / 6)) { colAt.push_back({x, -hz + 1, 0, -1}); colAt.push_back({x, hz - 1, 0, 1}); }
  }
  for (const auto& c : colAt) {  // villette.ts:301
    const double x = c[0], z = c[1], nx = c[2], nz = c[3];
    prism(out, x, z, base, aisleEaves - 1.4, 0.22, 8, IRON, met);
    prism(out, x, z, aisleEaves - 1.4, aisleEaves - 1.0, 0.22, 8, IRON, met, 0.45);
    for (const double k : {-1.0, 0.0, 1.0}) {  // villette.ts:305
      const double along[2] = {nx != 0 ? 0.0 : 1.0, nx != 0 ? 1.0 : 0.0};
      strut(out, {x, aisleEaves - 2.6, z}, {x + along[0] * k * 1.6 - nx * (k == 0 ? 1.5 : 0), aisleEaves - 0.3, z + along[1] * k * 1.6 - nz * (k == 0 ? 1.5 : 0)}, 0.1, 0.1, IRON, met, false);
    }
  }
  const double beams[4][4] = {{-hx + 1, -hz + 1, hx - 1, -hz + 1}, {-hx + 1, hz - 1, hx - 1, hz - 1}, {-hx + 1, -hz + 1, -hx + 1, hz - 1}, {hx - 1, -hz + 1, hx - 1, hz - 1}};
  for (const auto& b : beams) strut(out, {b[0], aisleEaves - 0.4, b[1]}, {b[2], aisleEaves - 0.4, b[3]}, 0.35, 0.6, IRON, met, false);  // villette.ts:311
  for (const double s : {-1.0, 1.0}) {  // villette.ts:315
    quadN(out, {{s * (hx + 0.8), aisleEaves, -hz - 0.8}, {s * (hx + 0.8), aisleEaves, hz + 0.8}, {s * naveX, base + 12, hz + 0.8}, {s * naveX, base + 12, -hz - 0.8}}, {s * 0.25, 1, 0}, ROOF, met);
    quadN(out, {{s * (hx + 0.8), aisleEaves - 0.25, -hz - 0.8}, {s * (hx + 0.8), aisleEaves - 0.25, hz + 0.8}, {s * naveX, base + 11.75, hz + 0.8}, {s * naveX, base + 11.75, -hz - 0.8}}, {0, -1, 0}, {0.75, 0.75, 0.73}, met);
    quadN(out, {{s * naveX, base + 11.8, -hz}, {s * naveX, base + 11.8, hz}, {s * naveX, naveEaves, hz}, {s * naveX, naveEaves, -hz}}, {s, 0, 0}, GL, gl);  // villette.ts:319
    for (double z = -hz; z <= hz + 0.01; z += (2 * hz) / jsRound(hz / 1.5)) strut(out, {s * (naveX + 0.08), base + 11.8, z}, {s * (naveX + 0.08), naveEaves, z}, 0.1, 0.1, IRON, met, false);
    quadN(out, {{s * (naveX + 1.2), naveEaves, -hz - 1.2}, {s * (naveX + 1.2), naveEaves, hz + 1.2}, {0, ridge, hz + 1.2}, {0, ridge, -hz - 1.2}}, {s * 0.35, 1, 0}, ROOF, met);  // villette.ts:322
    quadN(out, {{s * (naveX * 0.55), naveEaves + (ridge - naveEaves) * 0.45 + 0.05, -hz}, {s * (naveX * 0.55), naveEaves + (ridge - naveEaves) * 0.45 + 0.05, hz}, {s * (naveX * 0.15), ridge - (ridge - naveEaves) * 0.15 + 0.05, hz}, {s * (naveX * 0.15), ridge - (ridge - naveEaves) * 0.15 + 0.05, -hz}}, {s * 0.35, 1, 0}, GL, gl);
  }
  for (const double e : {-1.0, 1.0}) {  // villette.ts:327
    const double z = e * (hz + 0.8);
    for (const double s : {-1.0, 1.0}) {  // villette.ts:330
      quadN(out, {{s * wx, aisleEaves, e * wz}, {s * naveX, aisleEaves, e * wz}, {s * naveX, base + 12, e * wz}, {s * wx, aisleEaves, e * wz}}, {0, 0, e}, GL, gl);
      strut(out, {s * (hx + 0.8), aisleEaves + 0.1, z}, {s * naveX, base + 12.1, z}, 0.3, 0.45, IRON, met, false);
      strut(out, {s * (naveX + 1.2), naveEaves + 0.1, e * (hz + 1.2)}, {0, ridge + 0.1, e * (hz + 1.2)}, 0.3, 0.45, IRON, met, false);
    }
    quadN(out, {{-naveX, aisleEaves, e * wz}, {naveX, aisleEaves, e * wz}, {naveX, naveEaves, e * wz}, {-naveX, naveEaves, e * wz}}, {0, 0, e}, GL, gl);  // villette.ts:335
    quadN(out, {{-naveX, naveEaves, e * hz}, {naveX, naveEaves, e * hz}, {0, ridge - 0.2, e * hz}, {0, ridge - 0.2, e * hz}}, {0, 0, e}, GL, gl);
    for (double x = -naveX; x <= naveX + 0.01; x += 2.5) {  // villette.ts:337
      const double top = naveEaves + (ridge - 0.2 - naveEaves) * (1 - std::fabs(x) / naveX);
      strut(out, {x, aisleEaves, e * (hz + 0.05)}, {x, top, e * (hz + 0.05)}, 0.12, 0.12, IRON, met, false);
    }
    strut(out, {-naveX, naveEaves, e * (hz + 0.1)}, {naveX, naveEaves, e * (hz + 0.1)}, 0.22, 0.3, IRON, met, false);  // villette.ts:341
    if (e == -1) {
      for (int i = 0; i < 16; i++) {  // villette.ts:344
        const double a0 = ((double)i / 16) * M_PI * 2, a1 = ((double)(i + 1) / 16) * M_PI * 2;
        quadN(out, {{0, naveEaves + 1.6, z - 0.1}, {jsSin(a0) * 1.4, naveEaves + 1.6 + jsCos(a0) * 1.4, z - 0.1}, {jsSin(a1) * 1.4, naveEaves + 1.6 + jsCos(a1) * 1.4, z - 0.1}, {0, naveEaves + 1.6, z - 0.1}}, {0, 0, -1}, {0.95, 0.95, 0.92});
      }
      box(out, 0, naveEaves + 3.3, z - 0.1, 2.8, 0.35, 0.06, {0.8, 0.12, 0.1}, met);  // villette.ts:348
      box(out, 0, base + 3, -wz - 0.05, 9, 3, 0.05, DARK, 0);  // villette.ts:350
    }
  }
}

}  // namespace villette_ts

inline bool villette_has(const std::string& key) {
  if (key == "grandeHalle") return true;
  return key.rfind("folie", 0) == 0 && villette_ts::FOLIE().count(key.substr(5)) != 0;
}
inline bool villette_build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "grandeHalle") { villette_ts::grandeHalle(out, fit); return true; }  // villette.ts:264
  if (key.rfind("folie", 0) != 0) return false;
  const auto& m = villette_ts::FOLIE();
  const auto it = m.find(key.substr(5));
  if (it == m.end()) return false;
  villette_ts::folie(out, fit, it->second);  // villette.ts:260
  return true;
}

}  // namespace geo
