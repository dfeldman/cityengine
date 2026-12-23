// square_benches.hpp — src/render/paris/square-benches.ts (complete). Line-by-line port, tagged `// square-benches.ts:N`.
// The data (src/render/paris/square-benches.json, 98 kB) is NOT embedded: loadSquareBenches(jsonText) is called once with its text.
// squareBenches() lays the benches of one tile's paved areas and calls `place` with a stable Model (stone 0..3, davioud = parisBenchM,
// plank, steel, steelBack: names "stoneBench"/"parisBench"/"plankBench"/"steelBench"; steel and steelBack differ by object, not by name).
// Golden: golden/square-benches.ts, test tests/square_benches_test.cpp.
#pragma once
#include "tune.hpp"
#include <functional>
#include "json.hpp"
#include "paris_furniture.hpp"
#include "projection.hpp"

namespace geo {

struct SquareArea { std::vector<P2> ring; };  // `{ ring: Point[] }`

namespace sb {
// square-benches.ts:22-32 the tunables
TUNE(double, EDGE_IN, 2); TUNE(double, EDGE_STEP, 16); TUNE(double, EDGE_KEEP, 0.5); TUNE(double, ROW_STEP, 11); TUNE(double, ROW_ASPECT, 2.5); TUNE(double, RING_MIN_AREA, 2500); TUNE(double, RING_FRAC, 0.32); TUNE(double, RING_STEP, 9); TUNE(double, PAIR_GAP, 3.2); TUNE(double, MIN_FILL_AREA, 300);

struct LocalSquare { double x, z; std::string type, pattern; };
struct LocalBench { double x, z; std::string type; double heading; };
struct Data { std::vector<std::array<double, 2>> sqAt; std::vector<std::string> sqType, sqPattern; std::vector<std::array<double, 2>> bAt;
              std::vector<std::string> bType; std::vector<double> bF; bool loaded = false; };
inline Data& data() { static Data d; return d; }
struct Local { std::vector<LocalSquare> squares; std::vector<LocalBench> benches; };
inline std::optional<std::pair<LatLon, Local>>& memo() { static std::optional<std::pair<LatLon, Local>> m; return m; }

// :40 pick — the model for a type by a hash (unknown types are davioud)
inline const Model& pick(const std::string& t, double h) {
  if (t == "stone") return stoneBenchM(((int)std::floor(h * 4)) % 4);
  if (t == "plank") return plankBenchM;
  if (t == "steel") return steelBenchM(false);
  if (t == "steelBack") return steelBenchM(true);
  return parisBenchM;
}
// :42
inline double hash(double x, double z) {
  const uint32_t a = (uint32_t)(toInt32(jsRound(x * 3 + z * 7)) ^ toInt32(2654435769.0));  // Math.round(..) ^ 0x9e3779b9
  const uint32_t b = (uint32_t)imul((double)a, 2246822507.0);                              // Math.imul(., 0x85ebca6b) >>> 0
  return (double)(b % 1000) / 1000;
}
// :46 local — the data projected about the origin (memoised by origin)
inline const Local& local(const LatLon& origin) {
  auto& m = memo();
  if (m && m->first.lat == origin.lat && m->first.lon == origin.lon) return m->second;
  const Projection pr(origin);
  Local l;
  const Data& d = data();
  for (size_t i = 0; i < d.sqAt.size(); i++) { const Point p = pr.toLocal({d.sqAt[i][0], d.sqAt[i][1]}); l.squares.push_back({p.x, p.z, d.sqType[i], d.sqPattern[i]}); }
  for (size_t i = 0; i < d.bAt.size(); i++) { const Point p = pr.toLocal({d.bAt[i][0], d.bAt[i][1]}); l.benches.push_back({p.x, p.z, d.bType[i], (d.bF[i] * M_PI) / 180}); }
  m = std::make_pair(origin, std::move(l));
  return m->second;
}
struct Shape { double ux, uz, lng, wide, cx, cz, area; };
// :66 a pattern for a square by its shape: its long axis from the longest edge, then how long and how big
inline Shape shapeOf(const std::vector<P2>& ring) {
  double best = 0, ux = 1, uz = 0, a2 = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L > best) { best = L; ux = (q.x - p.x) / L; uz = (q.z - p.z) / L; }
    const double c = p.x * q.z - q.x * p.z;
    a2 += c; cx += (p.x + q.x) * c; cz += (p.z + q.z) * c;
  }
  cx /= jsOr1(3 * a2); cz /= jsOr1(3 * a2);
  double lo = INFINITY, hi = -INFINITY, wl = INFINITY, wh = -INFINITY;
  for (const P2& p : ring) {
    const double s = (p.x - cx) * ux + (p.z - cz) * uz, t = -(p.x - cx) * uz + (p.z - cz) * ux;
    lo = jsMin(lo, s); hi = jsMax(hi, s); wl = jsMin(wl, t); wh = jsMax(wh, t);
  }
  const double ms = (lo + hi) / 2, mt = (wl + wh) / 2;
  return {ux, uz, hi - lo, wh - wl, cx + ux * ms - uz * mt, cz + uz * ms + ux * mt, std::fabs(a2) / 2};
}
// :87 choose
inline std::string choose(const std::string& given, const Shape& sh) {
  if (given == "edge" || given == "rows" || given == "ring" || given == "pairs") return given;
  const double h = hash(sh.cx, sh.cz);
  if (sh.lng / jsMax(sh.wide, 1) >= ROW_ASPECT && sh.wide >= 7) return "rows";
  if (sh.area >= RING_MIN_AREA) return h < 0.55 ? "ring" : "edge";
  return h < 0.6 ? "pairs" : "edge";
}
}  // namespace sb

// read square-benches.json's text (once); `at` pairs are [lat, lon]
inline void loadSquareBenches(const std::string& jsonText) {
  const Json j = Json::parse(jsonText);
  sb::Data d;
  for (const Json& s : j["squares"].a) {
    d.sqAt.push_back({s["at"].a[0].n, s["at"].a[1].n}); d.sqType.push_back(s["type"].s); d.sqPattern.push_back(s["pattern"].s);
  }
  for (const Json& b : j["benches"].a) { d.bAt.push_back({b.a[0].n, b.a[1].n}); d.bType.push_back(b.a[2].s); d.bF.push_back(b.a[3].n); }
  d.loaded = true;
  sb::data() = std::move(d);
  sb::memo().reset();
}

// :104 Lay the benches of the paved areas given (one tile's), calling `place` with each bench's model, position and heading
// (the sitter facing (sin h, cos h)). `ok` says whether a spot is free (no road, building, tree, hole).
inline void squareBenches(const std::vector<SquareArea>& areas, const LatLon& origin, const std::function<bool(double, double)>& ok,
                          const std::function<void(const Model&, double, double, double)>& place) {
  using namespace sb;
  const Local& lc = local(origin);
  for (const SquareArea& area : areas) {
    const std::vector<P2>& ring = area.ring;
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
    auto inBox = [&](double px, double pz) { return px >= x0 && px <= x1 && pz >= z0 && pz <= z1 && insideRing(ring, px, pz); };
    for (const LocalBench& b : lc.benches) if (inBox(b.x, b.z) && ok(b.x, b.z)) place(pick(b.type, hash(b.x, b.z)), b.x, b.z, b.heading);
    const LocalSquare* sq = nullptr;
    for (const LocalSquare& s : lc.squares) if (s.pattern != "osm" && inBox(s.x, s.z)) { sq = &s; break; }
    if (!sq) continue;
    const Shape sh = shapeOf(ring);
    if (sh.area < MIN_FILL_AREA) continue;
    auto at = [&](double x, double z, double heading) {
      if (insideRing(ring, x, z) && ok(x, z)) place(pick(sq->type, hash(x, z)), x, z, heading);
    };
    const double ux = sh.ux, uz = sh.uz, cx = sh.cx, cz = sh.cz;
    auto face = [](double dx, double dz) { return std::atan2(dx, dz); };
    const std::string pat = choose(sq->pattern, sh);
    if (pat == "rows") {
      const double n = std::floor((sh.lng - 8) / ROW_STEP);
      for (double i = 0; i <= n; i++) {
        const double s = (i - n / 2) * ROW_STEP, x = cx + ux * s, z = cz + uz * s;
        at(x - uz * 0.45, z + ux * 0.45, face(-uz, ux));
        at(x + uz * 0.45, z - ux * 0.45, face(uz, -ux));
      }
    } else if (pat == "ring") {
      const double r = (jsMin(sh.lng, sh.wide) / 2) * RING_FRAC, n = jsMax(4, jsRound((2 * M_PI * r) / RING_STEP));
      for (double i = 0; i < n; i++) {
        const double a = (i / n) * 2 * M_PI, dx = std::cos(a), dz = std::sin(a);
        at(cx + dx * r, cz + dz * r, face(-dx, -dz));
      }
    } else if (pat == "pairs") {
      const std::vector<double> ss = sh.lng > 14 ? std::vector<double>{-sh.lng / 5, sh.lng / 5} : std::vector<double>{0};
      for (double s : ss) {
        const double x = cx + ux * s, z = cz + uz * s;
        at(x - uz * PAIR_GAP / 2, z + ux * PAIR_GAP / 2, face(uz, -ux));
        at(x + uz * PAIR_GAP / 2, z - ux * PAIR_GAP / 2, face(-uz, ux));
      }
    } else {  // edge
      for (size_t i = 0; i < ring.size(); i++) {
        const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()];
        const double ex = q.x - p.x, ez = q.z - p.z, L = jsHypot({ex, ez});
        if (L < 9) continue;
        const double vx = ex / L, vz = ez / L;
        for (double s = 4.5; s < L - 4.5; s += EDGE_STEP) {
          const double bx = p.x + vx * s, bz = p.z + vz * s;
          if (hash(bx, bz) > EDGE_KEEP) continue;
          double nx = -vz, nz = vx;
          if (!insideRing(ring, bx + nx * EDGE_IN, bz + nz * EDGE_IN)) { nx = -nx; nz = -nz; }
          at(bx + nx * EDGE_IN, bz + nz * EDGE_IN, face(nx, nz));
        }
      }
    }
  }
}

}  // namespace geo
