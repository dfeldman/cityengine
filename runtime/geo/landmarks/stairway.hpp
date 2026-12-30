// stairway.hpp — port of src/render/landmarks/stairway.ts (a public stairway as flights, landings and stepped cheek walls; a driver over parts.hpp stair()).
// Line-by-line, `// stairway.ts:<line>`. The result (flights, landings) is what a decorator (sf_lyon_steps.hpp) works from.
#pragma once
#include <cmath>
#include <optional>
#include <vector>
#include "parts.hpp"

namespace geo {
namespace stairway_kit {

struct StairPoint { double x, z, y; };  // stairway.ts:41

struct StairwayFlight {  // stairway.ts:51
  P2 foot, head;
  double y0, y1, tx, tz, nx, nz, half, run, steps, riser, copingY;
};
struct StairwayLanding {  // stairway.ts:65
  P2 at;
  double y, tx, tz, nx, nz, half, halfLong;
  bool terrace;  // end === 'terrace' (else null)
};
struct StairwayResult { std::vector<StairwayFlight> flights; std::vector<StairwayLanding> landings; };

struct StairwayStyle {  // stairway.ts:86
  std::optional<double> riser, maxRisers, levelBelow, landing, cheek, cheekStep;
  std::optional<bool> centreRail, sideRails, newels;
  std::optional<Rgb> colour, treadColour, copingColour, newelColour;
  std::string material;  // '' = 'concrete'
};

// stairway.ts:122 DEFAULT
constexpr double D_RISER = 0.165, D_MAXRISERS = 16, D_LANDING = 1.6, D_CHEEK = 0.5, D_CHEEKSTEP = 3;

// stairway.ts:127 resample a centre line so no gap is longer than `step`
inline std::vector<StairPoint> resample(const std::vector<StairPoint>& path, double step) {
  std::vector<StairPoint> out;
  for (size_t i = 1; i < path.size(); i++) {
    const StairPoint& a = path[i - 1];
    const StairPoint& b = path[i];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = jsMax(1, std::ceil(L / step));
    for (double k = 0; k < n; k++) {
      const double f = k / n;
      out.push_back({a.x + (b.x - a.x) * f, a.z + (b.z - a.z) * f, a.y + (b.y - a.y) * f});
    }
  }
  out.push_back(path.back());
  return out;
}

// stairway.ts:145 the point `u` metres along a resampled line, with its profile height
inline StairPoint along(const std::vector<StairPoint>& pts, const std::vector<double>& cum, double u) {
  const double total = cum.back();
  const double d = jsMax(0, jsMin(total, u));
  size_t i = 1;
  while (i < cum.size() - 1 && cum[i] < d) i++;
  const double f = cum[i] == cum[i - 1] ? 0 : (d - cum[i - 1]) / (cum[i] - cum[i - 1]);
  const StairPoint& a = pts[i - 1];
  const StairPoint& b = pts[i];
  return {a.x + (b.x - a.x) * f, a.z + (b.z - a.z) * f, a.y + (b.y - a.y) * f};
}

// stairway.ts:222 a level slab from u0 to u1 along the run, at the profile's height in the middle of it
inline void landingSlab(MeshBuilder& out, const std::vector<StairPoint>& pts, const std::vector<double>& cum, double u0, double u1, double half,
                        const Rgb& colour, const Rgb& tread, double tag, StairwayResult& res, bool terrace) {
  const StairPoint a = along(pts, cum, u0);
  const StairPoint b = along(pts, cum, u1);
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.2) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double y = (a.y + b.y) / 2;
  const double cx = (a.x + b.x) / 2;
  const double cz = (a.z + b.z) / 2;
  const double heading = std::atan2(tz, -tx);
  boxAlong(out, cx, y - 0.22, cz, L / 2, 0.24, half, heading, colour, tag);
  boxAlong(out, cx, y + 0.015, cz, L / 2, 0.03, half, heading, tread, tag);
  res.landings.push_back({{cx, cz}, y, tx, tz, nx, nz, half, L / 2, terrace});
}

struct FlightOpts {  // stairway.ts:243
  double riser, cheekH, cheekStep;
  Rgb colour, tread, coping;
  double tag;
  std::string material;
  bool centreRail, sideRails, newels;
  Rgb newelColour;
};

// stairway.ts:251 one flight from a to b, plus the cheek walls whose coping steps in register with the treads
inline void buildFlight(MeshBuilder& out, const StairPoint& a, const StairPoint& b, double half, const FlightOpts& o, StairwayResult& res) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.5) return;
  const P2 up{(b.x - a.x) / L, (b.z - a.z) / L};
  const P2 base{-up.z, up.x};
  const bool down = a.y <= b.y;
  const StairPoint& foot = down ? a : b;
  const StairPoint& head = down ? b : a;
  const P2 fdir = down ? up : P2{-up.x, -up.z};
  const P2 bdir = down ? base : P2{-base.x, -base.z};
  const double y0 = jsMin(a.y, b.y);
  const double y1 = jsMax(a.y, b.y);
  const P2 p0{foot.x - bdir.x * half, foot.z - bdir.z * half};
  const P2 p1{foot.x + bdir.x * half, foot.z + bdir.z * half};

  StairOpts so;
  so.riser = o.riser; so.run = L; so.tread = "paving"; so.colour = o.colour; so.treadColour = o.tread; so.material = o.material;
  so.rail = o.sideRails ? "both" : "none"; so.railKind = "posts";
  const StairResult s = stair(out, p0, p1, y0, y1, so);

  const double rA = (y1 - y0) / s.steps;
  const double td = s.tread;
  const double WALL = 0.34;
  if (o.cheekH > 0) {
    for (double sgn : {-1.0, 1.0}) {
      const double ox = bdir.x * sgn * (WALL / 2 + half);
      const double oz = bdir.z * sgn * (WALL / 2 + half);
      for (double k = 0; k < s.steps; k += o.cheekStep) {
        const double kEnd = jsMin(s.steps, k + o.cheekStep);
        const double v0 = k * td;
        const double v1 = kEnd * td;
        const double top = y0 + kEnd * rA + o.cheekH;
        const double bot = y0 + k * rA - 1.1;
        const double cx = foot.x + fdir.x * ((v0 + v1) / 2) + ox;
        const double cz = foot.z + fdir.z * ((v0 + v1) / 2) + oz;
        const double heading = std::atan2(fdir.z, -fdir.x);
        boxAlong(out, cx, (bot + top - 0.12) / 2, cz, (v1 - v0) / 2, (top - 0.12 - bot) / 2, WALL / 2, heading, o.colour, o.tag);
        boxAlong(out, cx, top - 0.06, cz, (v1 - v0) / 2, 0.06, WALL / 2 + 0.05, heading, o.coping, o.tag);
      }
      if (o.newels) {
        const double nx2 = foot.x + bdir.x * sgn * (half + WALL + 0.24) - fdir.x * 0.1;
        const double nz2 = foot.z + bdir.z * sgn * (half + WALL + 0.24) - fdir.z * 0.1;
        const double h = 1.15;
        boxAlong(out, nx2, y0 + h / 2 - 0.4, nz2, 0.36, h / 2 + 0.4, 0.36, std::atan2(fdir.z, -fdir.x), o.colour, o.tag);
        boxAlong(out, nx2, y0 + h - 0.05, nz2, 0.44, 0.09, 0.44, std::atan2(fdir.z, -fdir.x), o.newelColour, o.tag);
      }
    }
  }
  if (o.centreRail) {
    std::vector<std::array<double, 3>> line;
    for (double k = 0; k <= s.steps; k++) line.push_back({foot.x + fdir.x * (k * td), y0 + k * rA + 0.95, foot.z + fdir.z * (k * td)});
    const double mtag = surfaceTag("metal");
    for (size_t i = 0; i + 1 < line.size(); i++) {
      const auto& p = line[i];
      const auto& q = line[i + 1];
      const double mx = (p[0] + q[0]) / 2, my = (p[1] + q[1]) / 2, mz = (p[2] + q[2]) / 2;
      const double len = jsHypot({q[0] - p[0], q[2] - p[2], q[1] - p[1]});
      boxAlong(out, mx, my, mz, len / 2, 0.028, 0.028, std::atan2(fdir.z, -fdir.x), {0.17, 0.18, 0.21}, mtag);
      if (i % 5 == 0) boxAlong(out, p[0], p[1] - 0.48, p[2], 0.03, 0.48, 0.03, 0, {0.17, 0.18, 0.21}, mtag);
    }
  }
  res.flights.push_back({{foot.x, foot.z}, {head.x, head.z}, y0, y1, fdir.x, fdir.z, bdir.x, bdir.z, half, L, s.steps, rA, y0 + o.cheekH});
}

// stairway.ts:141 build one stairway along `path` (its centre line, with the ride profile's heights) `width` metres wide
inline StairwayResult stairway(MeshBuilder& out, const std::vector<StairPoint>& path, double width, const StairwayStyle& style = {}) {
  StairwayResult res;
  if (path.size() < 2) return res;
  const double riser = jsMax(0.1, style.riser ? *style.riser : D_RISER);
  const double maxRisers = jsMax(4, style.maxRisers ? *style.maxRisers : D_MAXRISERS);
  const double landLen = jsMax(0.6, style.landing ? *style.landing : D_LANDING);
  const double cheekH = jsMax(0, style.cheek ? *style.cheek : D_CHEEK);
  const double cheekStep = jsMax(1, jsRound(style.cheekStep ? *style.cheekStep : D_CHEEKSTEP));
  const Rgb colour = style.colour ? *style.colour : Rgb{0.76, 0.75, 0.72};
  const Rgb tread = style.treadColour ? *style.treadColour : Rgb{0.72, 0.71, 0.68};
  const Rgb coping = style.copingColour ? *style.copingColour : Rgb{0.82, 0.81, 0.78};
  const std::string material = !style.material.empty() ? style.material : "concrete";
  const double tag = surfaceTag(material);
  const double half = jsMax(0.7, width / 2);

  const std::vector<StairPoint> pts = resample(path, 1.5);
  std::vector<double> cum{0};
  for (size_t i = 1; i < pts.size(); i++) cum.push_back(cum[i - 1] + jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z}));
  const double total = cum.back();
  if (total < 1) return res;
  const double rise = std::fabs(pts.back().y - pts[0].y);

  const double risers = jsMax(1, jsRound(rise / riser));
  const double level = style.levelBelow ? *style.levelBelow : jsMax(0.3, 0.08 * total);
  if (risers < 2 || rise < level) {
    landingSlab(out, pts, cum, 0, total, half, colour, tread, tag, res, true);
    return res;
  }
  const double flightCount = jsMax(1, std::ceil(risers / maxRisers));
  const double landingTotal = jsMin(total * 0.3, (flightCount - 1) * landLen);
  const double eachLanding = flightCount > 1 ? landingTotal / (flightCount - 1) : 0;
  const double flightRun = (total - landingTotal) / flightCount;

  double u = 0;
  for (double f = 0; f < flightCount; f++) {
    const StairPoint a = along(pts, cum, u);
    const StairPoint b = along(pts, cum, u + flightRun);
    FlightOpts fo{riser, cheekH, cheekStep, colour, tread, coping, tag, material,
                  style.centreRail ? *style.centreRail : false, style.sideRails ? *style.sideRails : true,
                  style.newels ? *style.newels : false, style.newelColour ? *style.newelColour : coping};
    buildFlight(out, a, b, half, fo, res);
    u += flightRun;
    if (f < flightCount - 1 && eachLanding > 0.2) {
      landingSlab(out, pts, cum, u, u + eachLanding, half, colour, tread, tag, res, false);
      u += eachLanding;
    }
  }
  return res;
}

}  // namespace stairway_kit
}  // namespace geo
