// lmT10: parts.ts arcStair :1338, ramp :1486 (not in parts.hpp). A planted tread's deck goes to MeshBuilder::decks.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt10 {

struct ArcStairOpts {
  std::optional<double> riser, run, from, to, landing, segments;
  std::string tread, rail, railKind, anchor, climb, preset, material;
  std::optional<Rgb> colour, treadColour, grass;
};

// parts.ts:1338
inline StairResult arcStair(MeshBuilder& out, const P2& centre, double radius, double y0, double y1, const ArcStairOpts& opts = {}) {
  const std::string& pre = opts.preset;
  const double riser = jsMax(0.04, opts.riser ? *opts.riser : (pre == "esplanade" ? 0.2 : pre == "terrace" ? 0.45 : 0.15));
  const std::string treadKind = !opts.tread.empty() ? opts.tread : (pre == "esplanade" ? "alternate" : pre == "terrace" ? "planted" : "paving");
  const std::string anchor = !opts.anchor.empty() ? opts.anchor : "bottom";
  const double sgnR = (!opts.climb.empty() ? opts.climb : "out") == "out" ? 1 : -1;
  const double rise = jsMax(0.05, y1 - y0);
  const double count = jsMax(1, jsRound(rise / riser));
  const double rA = rise / count;
  const double deriveTread = pre == "terrace" ? jsMax(1.8, rA * 4)
    : pre == "esplanade" ? jsMax(1.2, rA * 2.5)
    : jsMax(jsMax(0.26, 0.63 - 2 * rA), rA * 2.5);
  const double td = opts.run ? jsMax(0.1, *opts.run / count) : deriveTread;
  const double runTotal = td * count;
  const double landing = jsMax(0, opts.landing ? *opts.landing : 0);
  const double dir = anchor == "bottom" ? 1 : -1;
  const double v00 = anchor == "bottom" ? 0 : runTotal + landing;
  const double vTop = v00 + dir * runTotal;
  const double vBack = vTop + dir * landing;
  const double t0 = (opts.from ? *opts.from : 0) * M_PI * 2;
  const double t1 = jsMax(t0 + 0.02, (opts.to ? *opts.to : 1) * M_PI * 2);
  const bool whole = t1 - t0 >= M_PI * 2 - 1e-6;
  const Rgb colour = opts.colour ? *opts.colour : Rgb{0.76, 0.75, 0.72};
  const double tag = surfaceTag(!opts.material.empty() ? opts.material : "concrete");
  const Rgb paving = opts.treadColour ? *opts.treadColour : colour;
  const Rgb grass = opts.grass ? *opts.grass : Rgb{0.42, 0.55, 0.3};
  const double rMax = jsMax(radius, radius + sgnR * (runTotal + landing));
  const double seg = jsMax(6, jsMin(72, jsRound(opts.segments ? *opts.segments : ((t1 - t0) * rMax) / 1.6)));
  auto P = [&](double i, double v, double h) -> V3 {
    const double th = t0 + ((t1 - t0) * i) / seg;
    const double r = radius + sgnR * v;
    return {centre.x + jsCos(th) * r, h, centre.z + jsSin(th) * r};
  };
  auto rad = [&](double i) -> std::array<double, 2> {
    const double th = t0 + ((t1 - t0) * i) / seg;
    return {jsCos(th), jsSin(th)};
  };
  for (int k = 0; k < count; k++) {
    const double vA = v00 + dir * (k * td);
    const double vB = vA + dir * td;
    const double yb = y0 + k * rA;
    const double yt = y0 + (k + 1) * rA;
    const bool isGrass = treadKind == "grass" || (treadKind == "alternate" && k % 2 == 0);
    const Rgb tc = isGrass ? grass : paving;
    const double ttag = isGrass ? 0 : (treadKind == "grass" ? 0 : tag);
    for (int i = 0; i < seg; i++) {
      const auto c0 = rad(i);
      const auto c1 = rad(i + 1);
      const double mx = (c0[0] + c1[0]) / 2;
      const double mz = (c0[1] + c1[1]) / 2;
      const double f = -dir * sgnR;
      out.quad({{P(i, vA, yb), P(i + 1, vA, yb), P(i + 1, vA, yt), P(i, vA, yt)}}, {mx * f, 0, mz * f}, UVQ, colour, tag);
      out.quad({{P(i, vA, yt), P(i + 1, vA, yt), P(i + 1, vB, yt), P(i, vB, yt)}}, {0, 1, 0}, UVQ, tc, ttag);
    }
    if (treadKind == "planted" && td > 1.2) {  // parts.ts:1403 the planted tread's deck (MeshBuilder::decks)
      DeckReq d;
      for (int i = 0; i <= seg; i++) { const V3 p = P(i, vA, yt); d.ring.push_back({p[0], p[2]}); }
      for (int i = seg; i >= 0; i--) { const V3 p = P(i, vB, yt); d.ring.push_back({p[0], p[2]}); }
      d.y = yt; out.decks.push_back(d);
    }
    if (!whole) {
      const double ends[2][2] = {{0, -1}, {seg, 1}};
      for (const auto& en : ends) {
        const double i = en[0], sg = en[1];
        const auto c = rad(i);
        out.quad({{P(i, vA, y0), P(i, vB, y0), P(i, vB, yt), P(i, vA, yt)}}, {c[1] * sg, 0, -c[0] * sg}, UVQ, colour, tag);
      }
    }
  }
  if (landing > 0) {
    for (int i = 0; i < seg; i++) {
      out.quad({{P(i, vTop, y1), P(i + 1, vTop, y1), P(i + 1, vBack, y1), P(i, vBack, y1)}}, {0, 1, 0}, UVQ, paving, tag);
    }
    if (!whole) {
      const double ends[2][2] = {{0, -1}, {seg, 1}};
      for (const auto& en : ends) {
        const double i = en[0], sg = en[1];
        const auto c = rad(i);
        out.quad({{P(i, vTop, y0), P(i, vBack, y0), P(i, vBack, y1), P(i, vTop, y1)}}, {c[1] * sg, 0, -c[0] * sg}, UVQ, colour, tag);
      }
    }
  }
  for (int i = 0; i < seg; i++) {
    out.quad({{P(i, v00, y0), P(i + 1, v00, y0), P(i + 1, vBack, y0), P(i, vBack, y0)}}, {0, -1, 0}, UVQ, colour, tag);
    const auto c0 = rad(i);
    const auto c1 = rad(i + 1);
    const double f = dir * sgnR;
    out.quad({{P(i, vBack, y0), P(i + 1, vBack, y0), P(i + 1, vBack, y1), P(i, vBack, y1)}}, {((c0[0] + c1[0]) / 2) * f, 0, ((c0[1] + c1[1]) / 2) * f}, UVQ, colour, tag);
  }
  auto poly = [&](double v, double y) -> Ring {
    Ring l;
    for (int i = 0; i <= seg; i++) { const V3 p = P(i, v, y); l.push_back({p[0], p[2]}); }
    return l;
  };
  const std::string rail = !opts.rail.empty() ? opts.rail : "none";
  if (rail != "none" && !whole) {
    const double ends[2][2] = {{0, -1}, {seg, 1}};
    for (const auto& en : ends) {
      const double i = en[0], sg = en[1];
      if (rail == "left" && sg > 0) continue;
      if (rail == "right" && sg < 0) continue;
      std::vector<V3> line;
      for (int k = 0; k <= count; k++) line.push_back(P(i, v00 + dir * (k * td), y0 + k * rA));
      const auto c = rad(i);
      slopedRail(out, line, !opts.railKind.empty() ? opts.railKind : "posts", c[1] * sg, -c[0] * sg);
    }
  }
  return {poly(v00, y0), poly(vBack, y1), runTotal + landing, count, rA, td};
}

struct RampOpts {
  std::optional<double> run, gradient, from, to, kerb;
  std::string anchor, rail, railKind, material;
  std::optional<Rgb> colour;
};

// parts.ts:1486
inline StairResult ramp(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, const RampOpts& opts = {}) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double from = jsMax(0, jsMin(1, opts.from ? *opts.from : 0));
  const double to = jsMax(from + 0.02, jsMin(1, opts.to ? *opts.to : 1));
  const double u0 = from * L;
  const double u1 = to * L;
  const double rise = jsMax(0.05, y1 - y0);
  const double run = jsMax(0.5, opts.run ? *opts.run : rise / jsMax(0.005, opts.gradient ? *opts.gradient : 1.0 / 12));
  const std::string anchor = !opts.anchor.empty() ? opts.anchor : "bottom";
  const double dir = anchor == "bottom" ? 1 : -1;
  const double v0 = anchor == "bottom" ? 0 : run;
  const double v1 = v0 + dir * run;
  const Rgb colour = opts.colour ? *opts.colour : Rgb{0.74, 0.73, 0.7};
  const double tag = surfaceTag(!opts.material.empty() ? opts.material : "concrete");
  auto P = [&](double u, double v, double h) -> V3 { return {a.x + tx * u + nx * v, h, a.z + tz * u + nz * v}; };
  out.quad({{P(u0, v0, y0), P(u1, v0, y0), P(u1, v1, y1), P(u0, v1, y1)}}, {0, 1, 0}, UVQ, colour, tag);
  const double sides[2][2] = {{u0, -1}, {u1, 1}};
  for (const auto& sd : sides) {
    const double u = sd[0], sg = sd[1];
    out.quad({{P(u, v0, y0), P(u, v1, y0), P(u, v1, y1), P(u, v0, y0)}}, {sg * tx, 0, sg * tz}, UVQ, colour, tag);
  }
  out.quad({{P(u0, v0, y0), P(u1, v0, y0), P(u1, v1, y0), P(u0, v1, y0)}}, {0, -1, 0}, UVQ, colour, tag);
  out.quad({{P(u0, v1, y0), P(u1, v1, y0), P(u1, v1, y1), P(u0, v1, y1)}}, {dir * nx, 0, dir * nz}, UVQ, colour, tag);
  if (opts.kerb && *opts.kerb != 0) {
    const double k = *opts.kerb;
    for (const auto& sd : sides) {
      const double u = sd[0], sg = sd[1];
      const double w = 0.12 * sg;
      out.quad({{P(u, v0, y0), P(u, v1, y1), P(u + w, v1, y1 + k), P(u + w, v0, y0 + k)}}, {sg * tx, 0, sg * tz}, UVQ, colour, tag);
      out.quad({{P(u, v0, y0 + k), P(u, v1, y1 + k), P(u + w, v1, y1 + k), P(u + w, v0, y0 + k)}}, {0, 1, 0}, UVQ, colour, tag);
    }
  }
  const std::string rail = !opts.rail.empty() ? opts.rail : "none";
  if (rail != "none") {
    for (double sg : {-1.0, 1.0}) {
      if (rail == "left" && sg > 0) continue;
      if (rail == "right" && sg < 0) continue;
      const double u = sg < 0 ? u0 : u1;
      slopedRail(out, {P(u, v0, y0), P(u, v1, y1)}, !opts.railKind.empty() ? opts.railKind : "posts", tx * sg, tz * sg);
    }
  }
  auto at = [&](double v, double y) -> Ring { return {{P(u0, v, y)[0], P(u0, v, y)[2]}, {P(u1, v, y)[0], P(u1, v, y)[2]}}; };
  return {at(v0, y0), at(v1, y1), run, 0, 0, run};
}

}  // namespace lmt10
}  // namespace geo
