// landmarks/column.ts — classical columns (lathe, tierFor, classicalColumn). Complete line-by-line port; `// column.ts:N`.
#pragma once
#include <optional>
#include <utility>
#include "models.hpp"

namespace geo {

enum class ColumnOrder { tuscan, doric, ionic, corinthian };
enum class ColumnTier { near, mid, far };

// column.ts:42-57 ColumnOpts
struct ColumnOpts {
  std::optional<ColumnOrder> order;
  std::optional<ColumnTier> tier;
  std::optional<double> tag;
  std::optional<double> heading;
  bool flutes = false;
  std::optional<Rgb> trim;
};

using LatheProfile = std::vector<std::pair<double, double>>;  // (r, y) rings

// column.ts:60
inline ColumnTier tierFor(double height) { return height >= 12 ? ColumnTier::near : height >= 6 ? ColumnTier::mid : ColumnTier::far; }

// column.ts:71 — a surface of revolution from a profile; `flute` alternates the radius vertex by vertex.
namespace column_ts {
inline void lathe(MeshBuilder& out, double cx, double cz, const LatheProfile& prof, int sides, const Rgb& colour, double tag = FIXED, double flute = 0) {
  auto rAt = [&](double r, int i) { return flute > 0 && i % 2 == 1 ? r * (1 - flute) : r; };
  for (size_t k = 0; k + 1 < prof.size(); k++) {
    const double r0 = prof[k].first, y0 = prof[k].second;
    const double r1 = prof[k + 1].first, y1 = prof[k + 1].second;
    const double slope = (r0 - r1) / std::max(0.01, std::fabs(y1 - y0));
    for (int i = 0; i < sides; i++) {
      const double a0 = ((double)i / sides) * M_PI * 2;
      const double a1 = ((double)(i + 1) / sides) * M_PI * 2;
      const double am = (a0 + a1) / 2;
      const double p0 = rAt(r0, i), p1 = rAt(r0, i + 1), q0 = rAt(r1, i), q1 = rAt(r1, i + 1);
      out.quad({{{cx + std::sin(a0) * p0, y0, cz + std::cos(a0) * p0}, {cx + std::sin(a1) * p1, y0, cz + std::cos(a1) * p1},
                 {cx + std::sin(a1) * q1, y1, cz + std::cos(a1) * q1}, {cx + std::sin(a0) * q0, y1, cz + std::cos(a0) * q0}}},
               {std::sin(am), slope, std::cos(am)}, UVQ, colour, tag);
    }
  }
}
}  // namespace column_ts (geo::lathe is models.ts:204, a different function; both would be ambiguous in one TU)

// column.ts:99 — A box turned to a heading (parts.ts boxAlong's arithmetic, kept local there too).
inline void turnBox(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double heading, const Rgb& c, double tag) {
  const double s = std::sin(heading), co = std::cos(heading);
  auto P = [&](double dx, double dy, double dz) -> V3 { return {cx + dx * co + dz * s, cy + dy, cz - dx * s + dz * co}; };
  out.quad({{P(-hx, -hy, hz), P(hx, -hy, hz), P(hx, hy, hz), P(-hx, hy, hz)}}, {s, 0, co}, UVQ, c, tag);
  out.quad({{P(hx, -hy, -hz), P(-hx, -hy, -hz), P(-hx, hy, -hz), P(hx, hy, -hz)}}, {-s, 0, -co}, UVQ, c, tag);
  out.quad({{P(hx, -hy, hz), P(hx, -hy, -hz), P(hx, hy, -hz), P(hx, hy, hz)}}, {co, 0, -s}, UVQ, c, tag);
  out.quad({{P(-hx, -hy, -hz), P(-hx, -hy, hz), P(-hx, hy, hz), P(-hx, hy, -hz)}}, {-co, 0, s}, UVQ, c, tag);
  out.quad({{P(-hx, hy, hz), P(hx, hy, hz), P(hx, hy, -hz), P(-hx, hy, -hz)}}, {0, 1, 0}, UVQ, c, tag);
  out.quad({{P(-hx, -hy, -hz), P(hx, -hy, -hz), P(hx, -hy, hz), P(-hx, -hy, hz)}}, {0, -1, 0}, UVQ, c, tag);
}

// column.ts:121 — The entasis curve.
inline double entasis(double r, double t) { return r * (1 - 0.18 * std::pow(t, 1.8)); }

// column.ts:129 — ONE classical column at (x, z) from y0 to y1 with shaft radius r at the foot.
inline void classicalColumn(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& colour, const ColumnOpts& opts = {}) {
  const double H = std::max(0.2, y1 - y0);
  const bool asked = opts.order && *opts.order != ColumnOrder::tuscan;
  const ColumnTier tier = opts.tier ? *opts.tier : (asked && tierFor(H) == ColumnTier::far ? ColumnTier::mid : tierFor(H));
  const double tag = opts.tag ? *opts.tag : FIXED;
  const Rgb trim = opts.trim ? *opts.trim : colour;
  const ColumnOrder order = tier == ColumnTier::far ? ColumnOrder::tuscan : (opts.order ? *opts.order : ColumnOrder::doric);
  const double heading = opts.heading ? *opts.heading : 0;

  if (tier == ColumnTier::far) {  // column.ts:151
    const double capH = std::min(H * 0.1, r * 0.9);
    column_ts::lathe(out, x, z, {{r, y0}, {entasis(r, 1), y1 - capH}}, 8, colour, tag);
    turnBox(out, x, y1 - capH / 2, z, r * 1.25, capH / 2, r * 1.25, heading, trim, tag);
    return;
  }

  const bool near = tier == ColumnTier::near;
  const int sides = opts.flutes ? 20 : near ? 16 : 12;
  const double flute = opts.flutes ? 0.07 : 0;
  const double baseH = std::min(H * 0.07, r * 0.8);
  const double capH = order == ColumnOrder::corinthian ? std::min(H * 0.14, r * 2.2)
                      : order == ColumnOrder::ionic ? std::min(H * 0.09, r * 1.3) : std::min(H * 0.08, r * 1.0);
  const double sy = y0 + baseH;
  const double ty = y1 - capH;
  const double rTop = entasis(r, 1);

  // the base (column.ts:176)
  const double plinth = baseH * 0.38;
  turnBox(out, x, y0 + plinth / 2, z, r * 1.32, plinth / 2, r * 1.32, heading, trim, tag);
  const LatheProfile bp = near ? LatheProfile{{r * 1.26, y0 + plinth}, {r * 1.3, y0 + plinth + (baseH - plinth) * 0.45}, {r * 1.04, sy}}
                          : LatheProfile{{r * 1.28, y0 + plinth}, {r * 1.04, sy}};
  column_ts::lathe(out, x, z, bp, sides, trim, tag);

  // the shaft (column.ts:186)
  const int segs = near ? 3 : 1;
  LatheProfile shaft;
  for (int k = 0; k <= segs; k++) shaft.push_back({entasis(r, (double)k / segs), sy + ((ty - sy) * k) / segs});
  column_ts::lathe(out, x, z, shaft, sides, colour, tag, flute);

  if (order == ColumnOrder::corinthian) {  // column.ts:192
    LatheProfile bell;
    const double bh = capH * 0.82;
    const int segsB = near ? 3 : 2;
    for (int k = 0; k <= segsB; k++) {
      const double t = (double)k / segsB;
      bell.push_back({rTop * (1 + 0.85 * t * t), ty + bh * t});
    }
    column_ts::lathe(out, x, z, bell, sides, trim, tag);
    if (near) {
      struct L { int ring; double ry, rh, lr; };
      const L rings[2] = {{6, ty + bh * 0.08, bh * 0.42, rTop * 1.12}, {6, ty + bh * 0.42, bh * 0.5, rTop * 1.42}};
      for (const L& l : rings) {
        for (int i = 0; i < l.ring; i++) {
          const double a = ((i + 0.5) / l.ring) * M_PI * 2;
          const double lx = x + std::sin(a) * l.lr;
          const double lz = z + std::cos(a) * l.lr;
          column_ts::lathe(out, lx, lz, {{rTop * 0.2, l.ry}, {rTop * 0.07, l.ry + l.rh}}, 3, trim, tag);
        }
      }
    }
    turnBox(out, x, ty + bh + (capH - bh) / 2, z, rTop * 1.95, (capH - bh) / 2, rTop * 1.95, heading, trim, tag);
    return;
  }

  if (order == ColumnOrder::ionic) {  // column.ts:218
    column_ts::lathe(out, x, z, {{rTop, ty}, {rTop * 1.18, ty + capH * 0.45}}, sides, trim, tag);
    const double vy = ty + capH * 0.55;
    const double vr = rTop * 1.25;
    turnBox(out, x, vy, z, vr, capH * 0.22, rTop * 0.9, heading, trim, tag);
    const double s = std::sin(heading), co = std::cos(heading);
    for (double sgn : {-1.0, 1.0}) {
      const double vx = x + sgn * vr * co;
      const double vz = z - sgn * vr * s;
      const int turns = near ? 6 : 4;
      for (double cheek : {-1.0, 1.0}) {
        const double ox = cheek * rTop * 0.92 * s;
        const double oz = cheek * rTop * 0.92 * co;
        std::vector<V2> pts;
        for (int k = 0; k <= turns; k++) {
          const double a = ((double)k / turns) * M_PI * 1.9;
          const double rr = capH * 0.3 * (1 - ((double)k / turns) * 0.62);
          pts.push_back({std::cos(a) * rr * sgn, std::sin(a) * rr});
        }
        for (int k = 0; k < turns; k++) {
          const double ax = pts[k][0], ay = pts[k][1], bx = pts[k + 1][0], by = pts[k + 1][1];
          out.quad({{{vx + ax * co + ox, vy + ay, vz - ax * s + oz}, {vx + bx * co + ox, vy + by, vz - bx * s + oz},
                     {vx + bx * co + ox, vy + by - capH * 0.1, vz - bx * s + oz}, {vx + ax * co + ox, vy + ay - capH * 0.1, vz - ax * s + oz}}},
                   {cheek * s, 0, cheek * co}, UVQ, trim, tag);
        }
      }
    }
    turnBox(out, x, y1 - capH * 0.09, z, rTop * 1.55, capH * 0.09, rTop * 1.1, heading, trim, tag);
    return;
  }

  // Doric (and Tuscan at mid/near) (column.ts:255)
  const double eh = capH * 0.62;
  const LatheProfile ech = near ? LatheProfile{{rTop * 1.05, ty - capH * 0.1}, {rTop * 1.1, ty + eh * 0.4}, {rTop * 1.36, ty + eh}}
                           : LatheProfile{{rTop, ty}, {rTop * 1.34, ty + eh}};
  column_ts::lathe(out, x, z, ech, sides, trim, tag);
  turnBox(out, x, ty + eh + (capH - eh) / 2, z, rTop * 1.5, (capH - eh) / 2, rTop * 1.5, heading, trim, tag);
}

}  // namespace geo
