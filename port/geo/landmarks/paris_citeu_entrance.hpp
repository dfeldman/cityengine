// landmarks/paris/citeu/entrance.ts — the Cite U's entrance arcade (citeUEntrance) and the Pavillon Appell. `// entrance.ts:N` tags.
// parts.ts railing() is not in parts.hpp: ported here (all three kinds) as citeu_entrance_ts::railing. sign() is the signs side channel (no-op).
// block() is batch2_tag::block, qualified at every call. Names live in geo::citeu_entrance_ts.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "paris_batch2_fronts.hpp"
#include "paris_citeu_deutsch.hpp"

namespace geo {
namespace citeu_entrance_ts {

using citeu_deutsch_ts::BRICK; using citeu_deutsch_ts::SLATE; using citeu_deutsch_ts::STONE; using citeu_deutsch_ts::EAVES;
using citeu_deutsch_ts::range; using citeu_deutsch_ts::windowAt; using citeu_deutsch_ts::Box;

// parts.ts:1267 railing
struct RailOpts { std::string kind = "posts"; std::optional<double> height, spacing, thickness; std::optional<Rgb> colour, glass; std::string material = "concrete"; };
inline void railing(MeshBuilder& out, const std::vector<P2>& polyline, double y, const RailOpts& opts = {}) {
  if (polyline.size() < 2) return;
  const std::string& kind = opts.kind;
  const double h = jsMax(0.3, opts.height.value_or(1.05));
  const Rgb DARKRAIL = {0.17, 0.18, 0.21};
  const double mtag = surfaceTag("metal");
  const double cap = 0.05;
  for (size_t i = 0; i + 1 < polyline.size(); i++) {
    const P2 a = polyline[i], b = polyline[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double heading = jsAtan2(tz, -tx);
    const P2 mid = {(a.x + b.x) / 2, (a.z + b.z) / 2};
    if (kind == "solid") {
      const double t = opts.thickness.value_or(0.22);
      boxAlong(out, mid.x, y + h / 2, mid.z, L / 2, h / 2, t / 2, heading, opts.colour.value_or(Rgb{0.74, 0.73, 0.7}), surfaceTag(opts.material));
      continue;
    }
    boxAlong(out, mid.x, y + h - cap / 2, mid.z, L / 2, cap / 2, 0.045, heading, opts.colour.value_or(DARKRAIL), mtag);
    if (kind == "glass") {
      const double t = opts.thickness.value_or(0.03);
      boxAlong(out, mid.x, y + (h - cap) / 2 + 0.04, mid.z, L / 2 - 0.02, (h - cap) / 2 - 0.04, t / 2, heading, opts.glass.value_or(Rgb{0.56, 0.66, 0.7}), surfaceTag("glass"));
    }
    const double n = jsMax(1, jsRound(L / opts.spacing.value_or(1.5)));
    for (int k = 0; k <= n; k++) {
      const double u = (k / n) * L;
      boxAlong(out, a.x + tx * u, y + (h - cap) / 2, a.z + tz * u, 0.035, (h - cap) / 2, 0.035, heading, DARKRAIL, mtag);
    }
  }
}

// entrance.ts:11-28 the arcade
constexpr double A_X = 7.4, A_Z = 1.5;
constexpr int N_ARCH = 7;
constexpr double PIER = 0.9, PIER_D = 0.9;
constexpr double SPRING = 2.6, FRIEZE = 3.9, FRIEZE_H = 0.85, CORNICE = 0.3, PARAPET = 0.35;
constexpr int ARCH_SEG = 12;
constexpr double VOLT = 0.13, VOLT_D = 0.05, KEY_W = 0.22, KEY_H = 0.22;
constexpr int STEPS = 5;
constexpr double RISE = 0.14, TREAD = 0.42, STEP_OVER = 0.6;
constexpr double RAIL_H = 1.6, POST_W = 0.55, POST_H = 1.9, GATE_W = 3.2;
constexpr double POLE_H = 6.5, POLE_W = 0.09;
constexpr double POLES[3] = {-4.6, 0, 4.6};
constexpr double FLAG_W = 1.3, FLAG_H = 0.85;
inline const std::array<std::array<Rgb, 3>, 3> FLAGS = {{{hex("#20409a"), hex("#f2f2f2"), hex("#d8262f")}, {hex("#1f5fbf"), hex("#f2f2f2"), hex("#1f5fbf")}, {hex("#20409a"), hex("#f2f2f2"), hex("#d8262f")}}};
inline const std::string LETTERS = "CIT\xC3\x89 INTERNATIONALE UNIVERSITAIRE DE PARIS";
constexpr double LETTER_H = 0.36;
inline const Rgb IRON = hex("#24262a"), CEIL = hex("#bdb39e"), VOLT_C = hex("#efe8d6");

// entrance.ts:30
inline void citeUEntrance(MeshBuilder& out, const Fit& fit) {
  const double g = fit.grade.value_or(0), y = g + STEPS * RISE;  // arcade floor, on the top step
  const double top = y + FRIEZE + FRIEZE_H;
  batch2_tag::block(out, -A_X, A_X, -A_Z, A_Z, g, y, STONE);  // podium
  for (int i = 0; i < STEPS; i++) {  // the flight, wider than the arcade
    const double z0 = -A_Z - (STEPS - i) * TREAD;
    batch2_tag::block(out, -A_X - STEP_OVER, A_X + STEP_OVER, z0, -A_Z, g, g + (i + 1) * RISE, STONE);
  }
  const double bay = (2 * A_X - PIER) / N_ARCH, open = bay - PIER, r = open / 2, crown = y + SPRING + r;
  const double rows[2][2] = {{-A_Z, -A_Z + PIER_D}, {A_Z - PIER_D, A_Z}};  // front and back arcades
  for (const auto& row : rows) {
    const double z0 = row[0], z1 = row[1];
    for (int i = 0; i <= N_ARCH; i++) {  // square piers
      const double x = -A_X + i * bay;
      batch2_tag::block(out, x, x + PIER, z0, z1, y, crown, STONE);
    }
    for (int i = 0; i < N_ARCH; i++) {  // semicircular heads: thin slices down to the intrados
      const double x0 = -A_X + PIER + i * bay, cx = x0 + r;
      for (int k = 0; k < ARCH_SEG; k++) {
        const double xa = x0 + ((double)k / ARCH_SEG) * open, xb = x0 + ((double)(k + 1) / ARCH_SEG) * open;
        const double edge = jsMax(std::fabs(xa - cx), std::fabs(xb - cx));
        batch2_tag::block(out, xa, xb, z0, z1, y + SPRING + std::sqrt(jsMax(0, r * r - edge * edge)), crown, STONE);
      }
      const double zf = z0 < 0 ? z0 - VOLT_D : z1, zb = z0 < 0 ? z0 : z1 + VOLT_D;
      for (int k = 0; k <= ARCH_SEG; k++) {  // a thin archivolt round the head, and its keystone
        const double t = M_PI * ((double)k / ARCH_SEG), px = cx - jsCos(t) * (r + VOLT / 2), py = y + SPRING + jsSin(t) * (r + VOLT / 2);
        batch2_tag::block(out, px - VOLT / 2, px + VOLT / 2, zf, zb, py - VOLT / 2, py + VOLT / 2, VOLT_C);
      }
      batch2_tag::block(out, cx - KEY_W / 2, cx + KEY_W / 2, zf - 0.03, zb + 0.03, crown - 0.1, crown + KEY_H, VOLT_C);
    }
  }
  batch2_tag::block(out, -A_X, A_X, -A_Z, A_Z, crown, y + FRIEZE, STONE);
  batch2_tag::block(out, -A_X, A_X, -A_Z + 0.1, A_Z - 0.1, crown - 0.02, crown, CEIL);
  batch2_tag::block(out, -A_X - 0.05, A_X + 0.05, -A_Z - 0.05, A_Z + 0.05, y + FRIEZE, top, STONE);  // frieze
  batch2_tag::block(out, -A_X - 0.25, A_X + 0.25, -A_Z - 0.25, A_Z + 0.25, top, top + CORNICE, STONE);  // cornice
  batch2_tag::block(out, -A_X, A_X, -A_Z, A_Z, top + CORNICE, top + CORNICE + PARAPET, STONE);  // flat top
  { SignSpec sp; sp.type = "flat"; sp.text = LETTERS; sp.h = LETTER_H; sp.w = 2 * A_X - 0.6; sp.face = "engraved"; sp.colour = Rgb{0.2, 0.19, 0.18}; sp.lit = "none"; sp.standoff = 0.1;
    sign(out, sp, signPoint(0, y + FRIEZE + FRIEZE_H / 2, -A_Z - 0.05, SIGN_PI)); }  // entrance.ts:71 the lettering over the frieze
  const double yt = top + CORNICE + PARAPET;
  for (int i = 0; i < 3; i++) {  // three flagpoles, a flag on each
    const double px = POLES[i];
    batch2_tag::block(out, px - POLE_W, px + POLE_W, -POLE_W, POLE_W, yt, yt + POLE_H, hex("#d9d9d9"));
    const auto& c = FLAGS[i % FLAGS.size()]; const double fy = yt + POLE_H - 0.1 - FLAG_H;
    for (int s = 0; s < 3; s++) batch2_tag::block(out, px + POLE_W + s * FLAG_W / 3, px + POLE_W + (s + 1) * FLAG_W / 3, -0.02, 0.02, fy, fy + FLAG_H, c[s]);
  }
  // the railing at the foot of the steps: stone posts, iron between, a pair of gates in the middle
  const double zr = -A_Z - STEPS * TREAD - 0.4, xe = A_X + STEP_OVER;
  for (double px : {-xe, -GATE_W / 2 - POST_W, GATE_W / 2, xe - POST_W}) batch2_tag::block(out, px, px + POST_W, zr - POST_W / 2, zr + POST_W / 2, g, g + POST_H, STONE);
  RailOpts ro; ro.height = RAIL_H; ro.colour = IRON;
  railing(out, {{-xe + POST_W, zr}, {-GATE_W / 2 - POST_W, zr}}, g, ro);
  railing(out, {{GATE_W / 2 + POST_W, zr}, {xe - POST_W, zr}}, g, ro);
  RailOpts ro2; ro2.height = RAIL_H + 0.3; ro2.colour = IRON;
  railing(out, {{-GATE_W / 2, zr}, {GATE_W / 2, zr}}, g, ro2);
}

// entrance.ts:84-95 the Pavillon Appell
inline const Box AP_MAIN = {-8.1, 2.8, -16.6, 9.1};
inline const Box AP_WING = {2.8, 9.3, 1.0, 9.0};
inline const std::array<std::array<double, 2>, 4> AP_DORMERS = {{{-8.1, -13}, {-8.1, -2}, {2.8, -12}, {2.8, -5}}};
inline const std::array<std::array<double, 2>, 3> AP_CHIMNEYS = {{{-2.6, -12}, {-2.6, 6}, {7.5, 5}}};
constexpr double CHIMNEY_H = 8.6, DORMER_W = 1.7, DORMER_H = 1.8;
inline const Rgb AP_STONE = hex("#e6dcc6"), RED = hex("#7a3529");
constexpr double SURROUND = 0.16, QUOIN = 0.55, QUOIN_H = 0.45;
constexpr double MANSARD_H = 4.2, MANSARD_IN = 1.6, MANSARD_TOP = 2.2;

// entrance.ts:121 red-brick quoins up every corner, alternating long and short
inline void quoins(MeshBuilder& out, double y, const Box& bx) {
  const double x0 = bx[0], x1 = bx[1], z0 = bx[2], z1 = bx[3];
  const double cs[4][2] = {{x0, z0}, {x1, z0}, {x0, z1}, {x1, z1}};
  for (const auto& c : cs) {
    const double cx = c[0], cz = c[1];
    double yy = y + 0.8;
    for (int k = 0; yy + QUOIN_H < y + EAVES - 0.3; k++, yy += QUOIN_H * 2) {
      const double lx = k % 2 ? QUOIN : QUOIN * 0.6, lz = k % 2 ? QUOIN * 0.6 : QUOIN;
      const double sx = cx == x0 ? 1 : -1, sz = cz == z0 ? 1 : -1;
      batch2_tag::block(out, jsMin(cx - sx * 0.04, cx + sx * lx), jsMax(cx - sx * 0.04, cx + sx * lx),
                        jsMin(cz - sz * 0.04, cz + sz * lz), jsMax(cz - sz * 0.04, cz + sz * lz), yy, yy + QUOIN_H, RED);
    }
  }
}

// entrance.ts:134 a slate mansard: a steep truncated hip, then a low hipped top
inline void mansard(MeshBuilder& out, double y0, const Box& bx) {
  const double x0 = bx[0], x1 = bx[1], z0 = bx[2], z1 = bx[3];
  const double i = MANSARD_IN, o = 0.3;
  roof(out, x0 - o, x1 + o, z0 - o, z1 + o, y0, MANSARD_H, i, i, SLATE);  // steep lower slope, flat-topped
  const double yt = y0 + MANSARD_H, hx = (x1 - x0) / 2 - i, hz = (z1 - z0) / 2 - i;
  roof(out, x0 + i, x1 - i, z0 + i, z1 - i, yt, MANSARD_TOP, hx > hz ? hz : 0, hx > hz ? 0 : hx, SLATE);
}

// entrance.ts:98
inline void pavillonAppell(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  struct Row { const Box* b; bool rx; std::vector<Face> skip; };
  const std::vector<Row> rowsA = {{&AP_MAIN, false, {}}, {&AP_WING, true, {Face::mx}}};
  for (const Row& rw : rowsA) {
    range(out, y, *rw.b, rw.rx, rw.skip, EAVES, 0.01, AP_STONE, RED, SURROUND);
    mansard(out, y + EAVES, *rw.b);
    quoins(out, y, *rw.b);
  }
  for (const auto& d : AP_DORMERS) {
    const double x = d[0], z = d[1];
    const double s = x < 0 ? -1 : 1, n0 = x - s * 1.6, n1 = x - s * 0.5;
    const double lo = jsMin(n0, n1), hi = jsMax(n0, n1), yd = y + EAVES + 0.3, hw = DORMER_W / 2;
    batch2_tag::block(out, lo, hi, z - hw, z + hw, yd, yd + DORMER_H, SLATE);
    roof(out, lo - 0.1, hi + 0.1, z - hw - 0.15, z + hw + 0.15, yd + DORMER_H, 1.2, 0, hw + 0.15, SLATE);
    windowAt(out, s < 0 ? Face::mx : Face::px, n1, z, yd + 0.3, 1.0, 1.1);
  }
  for (const auto& c : AP_CHIMNEYS) batch2_tag::block(out, c[0] - 0.6, c[0] + 0.6, c[1] - 0.4, c[1] + 0.4, y + EAVES, y + EAVES + CHIMNEY_H, BRICK);
}

}  // namespace citeu_entrance_ts

inline void citeUEntrance(MeshBuilder& out, const Fit& fit) { citeu_entrance_ts::citeUEntrance(out, fit); }
inline void pavillonAppell(MeshBuilder& out, const Fit& fit) { citeu_entrance_ts::pavillonAppell(out, fit); }

}  // namespace geo
