// Port of src/city/overrides.ts (RIDE_OVERRIDES: the hand-made corrections to the ride graph: roundabouts, straight corridors, closed areas, hand-laid
// walks, keep-out boxes) and of the part of src/city/ridefile.ts `rideFor` (34-62) + closedTest/keepOut/handWalks (72-193) that turns them into what
// ridegraph.ts `rideGraph` is given. rideGraph itself (the bake's 2.7k-line graph builder) is NOT ported: the native game loads the BAKED
// ride-bike.bin (ridebin.hpp), where every one of these overrides is already applied, exactly as the TS game does (game.ts:469 loadRide; the TS never
// runs rideFor at runtime when a bake exists). So at ride time the overrides need no code; this header is the bake-side input stage, compared to the
// TS at eps 0 (golden/overrides.ts, tests/overrides_test.cpp), ready for a rideGraph port. game.ts:1056 also reads the Paris roundabouts (`hand`)
// at runtime to keep place monuments off hand-made places: handRoundabouts().
#pragma once
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../projection.hpp"
#include "../terrain_tweaks.hpp"
#include "graph.hpp"

namespace geo {
namespace ride {

// overrides.ts:8 RoundaboutSpec (Roundabout minus x, z; plus lat, lon)
struct RoundaboutSpec { std::string name; double lat, lon, r, R; };
// overrides.ts:10 CorridorSpec
struct CorridorSpec { std::string street; LatLon from, to; std::optional<double> lane; };
// overrides.ts:17 ClosedSpec (`names`: only these named walks are closed; empty = none given)
struct ClosedSpec { std::string name; double lat, lon, rotateDeg, hx, hz; std::vector<std::string> names; };
// overrides.ts:26 WalkSpec: paths in the landmark's own frame
using WalkPath = std::vector<std::array<double, 2>>;
struct WalkSpec { std::string name; double lat, lon, rotateDeg; std::vector<WalkPath> paths; std::optional<double> snap; };
// overrides.ts:34 KeepOutSpec
struct KeepOutSpec { std::string name; double lat, lon, rotateDeg, hx, hz; };

struct RideOverrideSet {
  std::vector<RoundaboutSpec> roundabouts;
  std::vector<CorridorSpec> corridors;
  std::vector<ClosedSpec> closed;
  std::vector<WalkSpec> walks;
  std::vector<KeepOutSpec> keepOut;
};

// overrides.ts:38 RIDE_OVERRIDES, in the TS order (keys: city id, else region)
inline const std::vector<std::pair<std::string, RideOverrideSet>>& rideOverrideTable() {
  static const std::vector<std::pair<std::string, RideOverrideSet>> T = [] {
    std::vector<std::pair<std::string, RideOverrideSet>> t;
    {  // overrides.ts:39 'san-francisco'
      RideOverrideSet o;
      o.corridors = {
        {"Market Street", {37.7785, -122.4150}, {37.7626, -122.4352}, std::nullopt},
        {"Market Street", {37.7626, -122.4352}, {37.76189, -122.43733}, std::nullopt},
      };
      t.emplace_back("san-francisco", std::move(o));
    }
    {  // overrides.ts:51 'paris'
      RideOverrideSet o;
      o.roundabouts = {
        {"Place de la Bastille", 48.853166, 2.369139, 55, 118},
        {"Place Charles-de-Gaulle", 48.873760, 2.295004, 69, 115},
        {"Place du Trocad\xc3\xa9ro", 48.863010, 2.287150, 52, 90},
        {"Place de Varsovie", 48.860491, 2.290961, 24, 55},
        {"Place de l'Alma", 48.864463, 2.301802, 30, 62},
        {"Carrefour du Pont de Sully", 48.849354, 2.356970, 16, 48},
        {"Place Vend\xc3\xb4me", 48.867492, 2.329414, 9, 26},
        {"Place des Pyramides", 48.863879, 2.332187, 6, 18},
      };
      o.closed = {
        {"H\xc3\xb4tel des Invalides", 48.855967, 2.312616, 184, 136.8, 128.2, {}},
        {"Guichets du Carrousel", 48.860465, 2.333243, 19.6, 5.5, 2.2, {}},
        {"Salle Richelieu", 48.863537, 2.336113, 19.5, 21.7, 24.85, {}},
        {"Palais-Royal galleries", 48.864920, 2.337817, 19.5, 80, 165,
          {"Galerie de Montpensier", "Galerie de Valois", "Galerie de Beaujolais", "Galerie du Jardin", "Galerie des Proues", "Galerie de la Cour d'Honneur",
           "Galerie de Chartres", "P\xc3\xa9ristyle de Chartres", "Passage de Montpensier"}},
        {"Cour Napol\xc3\xa9on diagonals", 48.8608953, 2.3363421, 0, 2, 2, {}},
      };
      o.keepOut = {
        {"Pont du Carrousel: L'Abondance", 48.8599294, 2.3329848, 20.5, 2.2, 2.2},
      };
      o.walks = {
        {"Cour d'honneur", 48.855967, 2.312616, 184, {
          {{-3, -146}, {-3, -128}, {-3, -110}, {-3, -103}},
          {{-3, -103}, {23, -103}, {23, -14}, {-3, -14}},
          {{-3, -103}, {-28, -103}, {-28, -14}, {-3, -14}},
        }, std::nullopt},
        {"Palais-Royal passages", 48.864920, 2.337817, 0, {
          {{56, 134}, {55, 130}, {49, 113}, {47, 107}},
          {{4, 153}, {3, 149}, {-3, 132}, {-5, 126}},
        }, 2.0},
        {"Cour Napol\xc3\xa9on", 48.860976, 2.335851, 0, {
          {{-83, -18}, {-52, -8}, {-32, -1}, {-20, 33}, {-27, 47}, {-45, 78}},
        }, 1.5},
      };
      t.emplace_back("paris", std::move(o));
    }
    return t;
  }();
  return T;
}

// overrides.ts:38 `RIDE_OVERRIDES[city]`
inline const RideOverrideSet* rideOverridesFor(const std::string& key) {
  for (const auto& kv : rideOverrideTable()) if (kv.first == key) return &kv.second;
  return nullptr;
}

// game.ts:1056 `RIDE_OVERRIDES.paris?.roundabouts ?? []`
inline const std::vector<RoundaboutSpec>& handRoundabouts() {
  static const std::vector<RoundaboutSpec> none;
  const RideOverrideSet* p = rideOverridesFor("paris");
  return p ? p->roundabouts : none;
}

// ---- ridefile.ts rideFor's inputs to rideGraph -----------------------------------------------------------------------------------------------------------

// ridefile.ts:66 the OSM way kinds a closed area keeps out: walks, not streets
inline bool closedKind(const std::string& k) { return k == "footway" || k == "pedestrian" || k == "path" || k == "steps" || k == "corridor"; }

struct OverrideBox { double x, z, zx, zz, xx, xz, hx, hz; std::vector<std::string> names; bool hasNames = false; };
// ridefile.ts:76-79 / :110: the box of a spec, local +z along bearing rotateDeg, +x along bearing rotateDeg + 90 (x east, z north)
inline OverrideBox overrideBox(const Projection& proj, double lat, double lon, double rotateDeg, double hx, double hz) {
  const Point p = proj.toLocal({lat, lon});
  const double t = (rotateDeg * JS_PI) / 180;
  return {p.x, p.z, jsSin(t), jsCos(t), jsCos(t), -jsSin(t), hx, hz, {}, false};
}

using EdgeTest = std::function<bool(const RideEdge&)>;

// ridefile.ts:72 closedTest: is this map edge one of a closed area's interior walks? An empty function when there are no specs (the TS returns null).
inline EdgeTest closedTest(const Projection& proj, const std::vector<ClosedSpec>& specs) {
  if (specs.empty()) return nullptr;
  std::vector<OverrideBox> boxes;
  for (const ClosedSpec& c : specs) {
    OverrideBox b = overrideBox(proj, c.lat, c.lon, c.rotateDeg, c.hx, c.hz);
    if (!c.names.empty()) { b.hasNames = true; b.names = c.names; }  // `c.names ? new Set(c.names) : null` (an empty array would still be a set; none is ever empty)
    boxes.push_back(std::move(b));
  }
  auto inBox = [](const OverrideBox& b, Point q) {
    const double dx = q.x - b.x, dz = q.z - b.z;
    return std::fabs(dx * b.xx + dz * b.xz) < b.hx && std::fabs(dx * b.zx + dz * b.zz) < b.hz;
  };
  std::vector<OverrideBox> solid, named;
  for (const OverrideBox& b : boxes) (b.hasNames ? named : solid).push_back(b);
  return [boxes, solid, named, inBox](const RideEdge& e) {
    if (e.id < 0 || !closedKind(e.kind)) return false;
    // a box with `names` closes only the walks it names, wherever one touches it (no end rule: the walks it does not name stay)
    if (!e.name.empty()) {
      for (const OverrideBox& b : named) {
        if (std::find(b.names.begin(), b.names.end(), e.name) == b.names.end()) continue;
        for (const Point& q : e.points) if (inBox(b, q)) return true;
      }
    }
    if (solid.empty()) return false;
    auto inside = [&](Point q) { for (const OverrideBox& b : solid) if (inBox(b, q)) return true; return false; };
    size_t n = 0;
    for (const Point& q : e.points) if (inside(q)) n++;
    return (double)n > (double)e.points.size() / 2 || inside(e.points.front()) || inside(e.points.back());
  };
}

// ridefile.ts:96 how far outside a keep-out box a way bent round it passes, m. Tunable.
constexpr double KEEP_OUT_CLEAR = 0.7;
// ridefile.ts:98 …the step it is sampled at near the box, m
constexpr double KEEP_OUT_STEP = 0.5;

// ridefile.ts:105 keepOut: every way that passes through a keep-out box bent round it; heights follow the original line. Returns a new vector (unmoved edges copied).
inline std::vector<RideEdge> keepOut(const Projection& proj, const std::vector<KeepOutSpec>& specs, const std::vector<RideEdge>& edges) {
  if (specs.empty()) return edges;
  std::vector<OverrideBox> boxes;
  for (const KeepOutSpec& c : specs) boxes.push_back(overrideBox(proj, c.lat, c.lon, c.rotateDeg, c.hx + KEEP_OUT_CLEAR, c.hz + KEEP_OUT_CLEAR));
  auto local = [](const OverrideBox& b, Point q) {
    const double dx = q.x - b.x, dz = q.z - b.z;
    return Point{dx * b.xx + dz * b.xz, dx * b.zx + dz * b.zz};  // {u, v}
  };
  auto near = [&](const OverrideBox& b, Point q, double m) { const Point l = local(b, q); return std::fabs(l.x) < b.hx + m && std::fabs(l.z) < b.hz + m; };
  std::vector<RideEdge> out;
  out.reserve(edges.size());
  for (const RideEdge& e : edges) {
    std::vector<const OverrideBox*> hit;
    for (const OverrideBox& b : boxes) {
      bool any = false;
      for (size_t i = 0; i < e.points.size() && !any; i++) {
        const Point q = e.points[i];
        any = near(b, q, 4) || (i > 0 && near(b, {(q.x + e.points[i - 1].x) / 2, (q.z + e.points[i - 1].z) / 2}, 4 + jsHypot({q.x - e.points[i - 1].x, q.z - e.points[i - 1].z}) / 2));
      }
      if (any) hit.push_back(&b);
    }
    if (hit.empty()) { out.push_back(e); continue; }
    const bool hs = e.hasHeights && e.heights.size() == e.points.size();
    std::vector<Point> pts{e.points[0]};
    std::vector<double> hts;
    if (hs) hts.push_back(e.heights[0]);
    bool moved = false;
    for (size_t i = 1; i < e.points.size(); i++) {
      const Point a = e.points[i - 1], q = e.points[i];
      const double L = jsHypot({q.x - a.x, q.z - a.z});
      bool close = false;
      for (const OverrideBox* b : hit) if (near(*b, a, L + 1) || near(*b, q, L + 1)) { close = true; break; }
      const double n = close ? jsMax(1, std::ceil(L / KEEP_OUT_STEP)) : 1;
      for (double k = 1; k <= n; k++) {
        const double t = k / n;
        Point p{a.x + (q.x - a.x) * t, a.z + (q.z - a.z) * t};
        bool out_ = false;
        for (const OverrideBox* b : hit) {
          const Point l = local(*b, p);
          if (std::fabs(l.x) >= b->hx || std::fabs(l.z) >= b->hz) continue;
          // out to the nearest side
          const double du = b->hx - std::fabs(l.x), dv = b->hz - std::fabs(l.z);
          const double u = du < dv ? jsSign(jsOr1(l.x)) * b->hx : l.x, v = du < dv ? l.z : jsSign(jsOr1(l.z)) * b->hz;
          p = {b->x + u * b->xx + v * b->zx, b->z + u * b->xz + v * b->zz};
          moved = true;
          out_ = true;
        }
        // (only the moved samples and the way's own vertices are kept: classify's off-street test reads a path at its quarter points BY INDEX)
        if (!out_ && k < n) continue;
        pts.push_back(p);
        if (hs) hts.push_back(e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * t);
      }
    }
    if (!moved) { out.push_back(e); continue; }
    RideEdge m = e;
    m.points = pts; m.length = lengthOf(pts);
    if (hs) m.heights = hts;
    out.push_back(std::move(m));
  }
  return out;
}

// ridefile.ts:158 a hand-laid walk's loose end joins the nearest way's end this near (m)
constexpr double WALK_SNAP = 12;
// ridefile.ts:162 ids and nodes from here down, clear of the garden walks'
constexpr Id HAND_WALK_FIRST_ID = -800000000;

// ridefile.ts:160 handWalks: overrides.ts WalkSpecs as map edges. `warnings` counts the "joins nothing" console.warns.
inline std::vector<RideEdge> handWalks(const Projection& proj, const std::vector<WalkSpec>& specs, const std::vector<RideEdge>& edges,
                                       const std::function<double(double, double)>& heightAt, int* warnings = nullptr) {
  std::vector<RideEdge> out;
  if (specs.empty()) return out;
  struct End { Id n; Point p; };
  std::vector<End> ends;
  for (const RideEdge& e : edges) if (!e.tunnel && !e.crossing) { ends.push_back({e.a, e.points.front()}); ends.push_back({e.b, e.points.back()}); }
  Id next = HAND_WALK_FIRST_ID;
  for (const WalkSpec& w : specs) {
    const Point c = proj.toLocal({w.lat, w.lon});
    const double t = (w.rotateDeg * JS_PI) / 180;
    auto world = [&](const std::array<double, 2>& xz) { return Point{c.x + xz[0] * jsCos(t) + xz[1] * jsSin(t), c.z - xz[0] * jsSin(t) + xz[1] * jsCos(t)}; };
    std::vector<End> mine;
    auto node = [&](Point p) -> End {
      for (const End& m : mine) if (jsHypot({m.p.x - p.x, m.p.z - p.z}) < 0.5) return m;
      int shared = 0;
      for (const WalkPath& q : w.paths) for (const auto& end : {q.front(), q.back()}) { const Point wq = world(end); if (jsHypot({wq.x - p.x, wq.z - p.z}) < 0.5) shared++; }
      const bool sharedEnd = shared > 1;
      const End* best = nullptr;
      double bd = w.snap ? *w.snap : WALK_SNAP;
      if (!sharedEnd) for (const End& e : ends) { const double d = jsHypot({e.p.x - p.x, e.p.z - p.z}); if (d < bd) { bd = d; best = &e; } }
      if (!sharedEnd && !best && warnings) (*warnings)++;
      const End m = best ? *best : End{next--, p};
      mine.push_back({m.n, p});
      return m;
    };
    for (const WalkPath& path : w.paths) {
      std::vector<Point> pts;
      for (const auto& q : path) pts.push_back(world(q));
      const End a = node(pts.front()), b = node(pts.back());
      // a joined end runs on to the way's own end point
      if (jsHypot({a.p.x - pts.front().x, a.p.z - pts.front().z}) > 0.01) pts.insert(pts.begin(), a.p);
      if (jsHypot({b.p.x - pts.back().x, b.p.z - pts.back().z}) > 0.01) pts.push_back(b.p);
      RideEdge e;
      e.id = next--; e.a = a.n; e.b = b.n; e.points = pts; e.length = lengthOf(pts);
      e.surface = "gravel"; e.width = 3; e.walk = 0; e.name = w.name; e.foot = true; e.kind = "footway"; e.trail = true;
      e.hasHeights = true;
      for (const Point& q : pts) e.heights.push_back(jsRound(heightAt(q.x, q.z) * 100) / 100);
      out.push_back(std::move(e));
    }
  }
  return out;
}

// ridegraph.ts:1487 Roundabout (local frame), 2064 Corridor, 1498 keep
struct Roundabout { std::string name; double x, z, r, R; };
struct Corridor { std::string street; Point from, to; std::optional<double> lane; };
struct KeepCircle { double x, z, r; };
// the arguments rideFor hands rideGraph (ridefile.ts:50-61), the edges as `[...kept, ...walks]`
struct RideGraphInputs {
  std::vector<RideEdge> edges;
  std::vector<Corridor> corridors;
  std::vector<Roundabout> roundabouts;
  bool oneDeck = false;
  std::vector<KeepCircle> keep;
  int walkWarnings = 0;
};
// package.ts:434 CityPackage.roundabouts entry
struct FoundRoundabout { double lat = 0, lon = 0, r = 0, R = 0; std::optional<std::string> name; };

// ridefile.ts:34 rideFor up to the rideGraph call. `regions`: regions.json; `region`: the package's region id ('' = none); heightAt feeds the hand walks' heights.
inline RideGraphInputs rideGraphInputs(const std::string& city, const LatLon& origin, const std::vector<RideEdge>& edges, const std::string& region,
                                       const std::function<double(double, double)>& heightAt, const Json& regions, const std::vector<FoundRoundabout>& found = {}) {
  const Projection proj(origin);
  const RideOverrideSet* o = rideOverridesFor(city);
  if (!o && !region.empty()) o = rideOverridesFor(region);
  static const RideOverrideSet none;
  if (!o) o = &none;
  const std::vector<RoundaboutSpec>& hand = o->roundabouts;
  auto near = [&](double alat, double alon, double blat, double blon) {
    const Point p = proj.toLocal({alat, alon}), q = proj.toLocal({blat, blon});
    return jsHypot({p.x - q.x, p.z - q.z});
  };
  std::vector<RoundaboutSpec> extra;
  for (const FoundRoundabout& f : found) {
    bool covered = false;
    for (const RoundaboutSpec& h : hand) if (near(h.lat, h.lon, f.lat, f.lon) < h.R + f.r) { covered = true; break; }
    if (!covered) extra.push_back({f.name ? *f.name : "roundabout", f.lat, f.lon, f.r, f.R});
  }
  RideGraphInputs in;
  const EdgeTest closed = closedTest(proj, o->closed);
  std::vector<RideEdge> open;
  if (closed) { for (const RideEdge& e : edges) if (!closed(e)) open.push_back(e); } else open = edges;
  std::vector<RideEdge> kept = keepOut(proj, o->keepOut, open);
  const std::vector<RideEdge> walks = handWalks(proj, o->walks, kept, heightAt, &in.walkWarnings);
  in.edges = std::move(kept);
  in.edges.insert(in.edges.end(), walks.begin(), walks.end());
  for (const CorridorSpec& c : o->corridors) in.corridors.push_back({c.street, proj.toLocal(c.from), proj.toLocal(c.to), c.lane});
  for (const std::vector<RoundaboutSpec>* v : {&hand, (const std::vector<RoundaboutSpec>*)&extra})
    for (const RoundaboutSpec& r : *v) { const Point p = proj.toLocal({r.lat, r.lon}); in.roundabouts.push_back({r.name, p.x, p.z, r.r, r.R}); }
  in.oneDeck = region == "paris";
  const Json& isl = regionField(regions, region.empty() ? city : region, "ferryIslands");
  if (isl.type == Json::Arr) for (const Json& k : isl.a) { const Point p = proj.toLocal({k["lat"].n, k["lon"].n}); in.keep.push_back({p.x, p.z, k["radius"].n}); }
  return in;
}

}  // namespace ride
}  // namespace geo
