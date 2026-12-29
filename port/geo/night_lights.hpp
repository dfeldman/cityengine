// night_lights.hpp — PORT-ONLY (owner's list G5): fairy lights wound round trunks and hung in crowns, garlands across pedestrian streets, low lights along park paths, uplights under fine trees.
// Pure placement and geometry, no engine: tile() gives bulbs and one far glow a tree in the vertex layout of lampGlowMesh (material `lampGlow`: colour alpha = half size of the quad, m; uv +-1), the lamps for the
// lamp book (lamp_glow.hpp), the stands (bodies of the path lights) and the wires seen by day. Every choice is a hash of the place: the same trees are lit on each visit. State and next steps: build/live/notes/lights.md
#pragma once
#include "fences.hpp"
#include "lamp_glow.hpp"
#include "tile.hpp"
#include "tune.hpp"
#include "veg/trees.hpp"
namespace geo { namespace nightlights {
TUNE(bool, LIGHTS_ON, true);                                                         // the master switch
TUNE(double, SHOP_NEAR, 40); TUNE(int, SHOP_COUNT, 6); TUNE(double, STREET_SHARE, 0.35);   // a street with so many shops within so many m is a shopping street; the share of those that are lit
TUNE(double, STREET_TREES, 0.7); TUNE(double, SQUARE_SHARE, 0.4); TUNE(double, SQUARE_TREES, 0.4); TUNE(double, SQUARE_MOST, 30000);   // share of its trees; squares lit, of their trees, largest square m2
TUNE(double, CAFE_NEAR, 9); TUNE(double, CAFE_TREES, 0.35); TUNE(double, WHITE_SHARE, 0.12); TUNE(int, TREES_MOST, 24);   // a tree so near a cafe; cold white ones; the most in one tile
TUNE(double, FESTIVE, 1.0);                                                         // times every share: 2 for December
TUNE(double, TREE_LEAST, 5); TUNE(double, TRUNK_R, 0.022); TUNE(double, BULB_STEP, 0.16); TUNE(double, TURN_RISE, 0.22);   // m; trunk radius per m of height; between bulbs; rise of one turn
TUNE(int, STRANDS, 7); TUNE(double, CROWN_IN, 0.88); TUNE(double, CROWN_ON, 0.97); TUNE(double, STRAND_SWAY, 0.12); TUNE(double, BULB_HALF, 0.035); TUNE(double, BULB_GAIN, 1.6); TUNE(double, FAR_GAIN, 0.24); TUNE(double, TREE_PART, 0.22);   // strings down the crown; half size m; brightness; the far glow; its light, of a street lamp
TUNE(double, STREET_EVERY, 14); TUNE(double, STREET_HIGH, 5.6); TUNE(double, SAG, 0.6); TUNE(double, REACH_WALL, 11); TUNE(double, GARLAND_SHARE, 0.4);
TUNE(double, PATH_SHARE, 0.6); TUNE(double, PATH_NEAR, 8); TUNE(double, PATH_FAR, 12); TUNE(double, PATH_OFF, 0.55); TUNE(double, PATH_KEEP, 0.35); TUNE(double, PATH_PART, 0.42); TUNE(double, PATH_POOL, 7.5); TUNE(int, PATH_MOST, 60);
TUNE(double, FR_HIGH, 0.62); TUNE(double, US_HIGH, 0.50); TUNE(double, SPOT_SHARE, 0.08); TUNE(double, SPOT_TREE, 11); TUNE(double, SPOT_PART, 0.3);   // lens heights m; fine trees with an uplight, from this height
TUNE(double, PATH_LIGHT_UP, 1.6);                                                    // m: from where a path light shines on things: over its own lens, so that its pool is wide and soft
TUNE(double, MOON_CELL, 2); TUNE(double, MOON_SIDE, 5.5); TUNE(double, MOON_LIFT, 0.22);   // the paler ground along park paths at night (shaders/path-moon.gdshaderinc): grid m, how far beside the path it goes, over the terrain
TUNE(double, ROW_OVER, 0.12); TUNE(double, ROW_SAG, 0.10); TUNE(double, ROW_STEP, 0.3); TUNE(double, ROW_TRUNK, 0.24); TUNE(double, ROW_LAMPS, 0.5);   // clipped rows: the strings over the underside, sag, between bulbs, turns round a trunk, share of the trunks that shine on the ground
TUNE(double, ALWAYS_TREES, 0.8); TUNE(int, ALWAYS_MOST, 48);                          // the named places: share of the trees, the most in one tile
TUNE(double, TERRACE_SHARE, 0.35); TUNE(double, TERRACE_LEAST, 3.0); TUNE(double, TERRACE_WALL, 2.95); TUNE(double, TERRACE_POLE, 2.62); TUNE(double, TERRACE_STEP, 0.3); TUNE(double, TERRACE_PART, 0.25);   // garlands over cafe terraces: share, shortest m, heights at the wall and the poles, between bulbs, light
TUNE(double, MAST_NEAR, 23); TUNE(double, MAST_FAR, 29); TUNE(double, MAST_APART, 17); TUNE(int, MAST_MOST, 40); TUNE(double, MAST_HIGH, 3.55); TUNE(double, MAST_POOL, 8);   // the tall lanterns of park paths and quays: between two along a path, least between any two, the most in one tile, lantern's height, pool
enum { FR_BOLLARD, US_HOOD, SPOT, POLE, MAST_FR, MAST_US };
/** a way along the water: it gets lanterns though it is in no park */
inline bool waterside(const std::string& n) { for (const char* k : {"Port ", "Quai", "Berge", "Promenade", "Embarcadero", "Voie Georges", "Marina"}) if (n.find(k) != std::string::npos) return true; return false; }
/** places that are lit whatever the dice say: a circle, and streets by a part of their name */
struct Place { const char* name; double lat, lon, r; };
inline const std::vector<Place>& places(bool paris) {
  static const std::vector<Place> P{{"Place des Vosges", 48.85555, 2.36550, 80}, {"Place du Tertre", 48.88650, 2.34085, 45}, {"Place Dauphine", 48.85645, 2.34245, 50}, {"Place de la Contrescarpe", 48.84470, 2.34950, 30}, {"Marche Sainte-Catherine", 48.85465, 2.36230, 32}, {"Place Saint-Sulpice", 48.85100, 2.33300, 60}},
    S{{"Union Square", 37.78795, -122.40750, 70}, {"Washington Square", 37.80080, -122.41010, 85}, {"Ghirardelli Square", 37.80580, -122.42290, 70}, {"Ferry Building", 37.79550, -122.39370, 110}, {"Patricia's Green", 37.77620, -122.42440, 50}, {"Huntington Park", 37.79215, -122.41210, 50}, {"Yerba Buena Gardens", 37.78520, -122.40250, 70}, {"Pier 39", 37.80870, -122.40980, 90}};
  return paris ? P : S;
}
inline bool streetAlways(const std::string& n) { for (const char* k : {"Champs-Élysées", "Avenue Montaigne", "Rue Montorgueil", "Rue Mouffetard", "Rue Cler", "Embarcadero", "Belden", "Maiden Lane"}) if (n.find(k) != std::string::npos) return true; return false; }
struct Round { double x, z, r; };
struct Front { double x, z, ux, uz, nx, nz, along, depth; int rows; };   // a cafe terrace (terraces.hpp): the wall's middle, along it, out from it, m of tables, of pavement
struct Stand { double x, y, z, yaw; int kind; };
struct Out { MeshBuilder bulbs, far, moon; std::vector<LampLight> lamps; std::vector<Stand> stands; std::vector<std::array<double, 6>> wires; int trees = 0, garlands = 0, paths = 0, spots = 0, terraces = 0; long nBulbs = 0; };
struct Wall { fence::Pt a, b; };
struct Shape { double r = 0; bool palm = false; std::array<std::array<float, 10>, 8> band{};
  bool known() const { for (const auto& b : band) if (b[6] + b[7] > 0) return true; return false; }
  /** how far the leaves reach at the share f of the height, on the side a (rad, in the model): between the eight sides and the ten heights */
  double reach(double a, double f) const { const double u = std::fmod(a / (2 * M_PI) * 8 + 800, 8), v = std::clamp(f * 10 - 0.5, 0.0, 9.0); const int i = (int)u % 8, j = std::min(8, (int)v); const double p = u - (int)u, q = v - j; const auto at = [&](int k) { const auto& b = band[k % 8]; return b[j] + (b[j + 1] - b[j]) * q; }; return at(i) + (at(i + 1) - at(i)) * p; }
};   // of a tree as drawn: half its crown's width, m (0: not known); band: how far its leaves reach at each tenth of its height, m
struct Row { double ax, az, bx, bz, w, y0; bool post; };   // a piece of a clipped row of trees on trunks (garden_plant.hpp Piece): m wide, its underside y0 over the ground
struct In {
  std::vector<Row> rows;
  bool ringLens = true; double pathWarmth = 0.15; double x0 = 0, z0 = 0, T = 0; std::vector<PackedEdge> edges; std::vector<fence::Way> ridden; std::vector<veg::Planting> trees; std::vector<Shape> shapes; std::vector<PackedPoi> pois; std::vector<TileArea> areas; std::vector<Wall> walls; std::vector<Round> always; std::vector<Front> fronts;
  std::function<double(double, double)> ground; std::function<bool(double, double)> solid;
  std::function<double(double, double)> top;   // solid: in a house or in water; top: the highest drawn ground within a metre (paving, kerbs, turf), if it is known
};
using C3 = std::array<double, 3>;
inline constexpr C3 WARM{1.0, 0.76, 0.42}, COLD{0.86, 0.93, 1.0};
inline double hash(double x, double z, double k) { return fence::h01(std::floor(x * 4) * 0.731 + std::floor(z * 4) * 1.377 + k * 7.13); }
inline double nameHash(const std::string& s, double k) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return fence::h01((h % 100003) * 0.37 + k); }
inline void quad(MeshBuilder& m, double x, double y, double z, const C3& c, double gain, double half) {
  const uint32_t v = (uint32_t)(m.positions.size() / 3);
  for (auto [u, w] : {std::pair{-1., -1.}, {1., -1.}, {1., 1.}, {-1., 1.}}) { m.positions.insert(m.positions.end(), {x, y, z}); m.colors.insert(m.colors.end(), {c[0] * gain, c[1] * gain, c[2] * gain, half}); m.uvs.insert(m.uvs.end(), {u, w}); }
  m.indices.insert(m.indices.end(), {v, v + 1, v + 2, v, v + 2, v + 3});
}
struct P3 { double x, y, z; };
/** bulbs along a line at even steps, and its wire */
inline void strung(Out& o, const std::vector<P3>& p, const C3& c, double step) {
  double left = step / 2;
  for (size_t i = 1; i < p.size(); i++) {
    const P3 &a = p[i - 1], &b = p[i]; const double L = std::hypot(std::hypot(b.x - a.x, b.y - a.y), b.z - a.z); o.wires.push_back({a.x, a.y, a.z, b.x, b.y, b.z});
    for (; left < L; left += step) { const double t = left / L, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t; quad(o.bulbs, x, a.y + (b.y - a.y) * t, z, c, BULB_GAIN * (0.75 + 0.5 * hash(x * 9, z * 9, 5)), BULB_HALF); o.nBulbs++; }
    left -= L;
  }
}
/** one lit tree: a spiral up the trunk, then strings from the top down the outside of the crown; crown: half its width where the model is known */
inline void tree(Out& o, const veg::Planting& t, double y, const C3& c, bool trunkOnly, const Shape& sh = {}) { const double crown = sh.r;
  const double h = t.height, r0 = std::max(0.09, h * TRUNK_R) + 0.03, y1 = h * (trunkOnly ? 0.75 : 0.30); std::vector<P3> p; const int n = (int)(y1 / TURN_RISE * 10);
  for (int i = 0; i <= n; i++) { const double u = (double)i / n, a = i * 2 * M_PI / 10 + t.spin, r = r0 * (1 - 0.3 * u); p.push_back({t.x + r * std::sin(a), y + 0.25 + (y1 - 0.25) * u, t.z + r * std::cos(a)}); } strung(o, p, c, BULB_STEP);
  if (!trunkOnly) for (int s = 0; s < STRANDS; s++) {
    if (sh.known()) {   // along the crown's own outline on that side: where the crown has no leaves there is no string
      const double th = s * 2 * M_PI / STRANDS; double most = 0; for (const auto& b : sh.band) for (int k = 3; k < 10; k++) most = std::max(most, (double)b[k]);
      p.clear(); for (int i = 0; i <= 14; i++) { const double f = 0.97 - i / 14.0 * 0.61, a = th + STRAND_SWAY * std::sin(i * 0.36 + s), R = sh.reach(a, f) * CROWN_ON;
        if (R < 0.12 * most) { if (p.size() > 2) break; p.clear(); continue; } p.push_back({t.x + R * std::sin(a + t.spin), y + h * f, t.z + R * std::cos(a + t.spin)}); }
      if (p.size() > 2) strung(o, p, c, BULB_STEP * 2); continue;
    }
    p.clear(); const double a0 = t.spin + s * 2 * M_PI / STRANDS, R = (crown > 0 ? std::clamp(crown * CROWN_IN, h * 0.08, h * 0.42) : h * 0.24) * (0.85 + 0.3 * hash(t.x + s, t.z, 6));
    for (int i = 0; i <= 12; i++) { const double u = i / 12.0, q = 0.15 + u * 0.62 * M_PI, a = a0 + 0.35 * std::sin(u * 5 + s); p.push_back({t.x + R * std::sin(q) * std::sin(a), y + h * 0.62 + h * 0.31 * std::cos(q), t.z + R * std::sin(q) * std::cos(a)}); } strung(o, p, c, BULB_STEP * 2);
  }
  quad(o.far, t.x, y + h * (trunkOnly ? 0.4 : 0.58), t.z, c, FAR_GAIN, h * (trunkOnly ? 0.2 : 0.32)); LampLight L; L.x = t.x; L.z = t.z; L.h = trunkOnly ? 2 : std::max(2.2, h * 0.3); L.r = 3.0; L.warm = 0.2; L.part = TREE_PART; o.lamps.push_back(L); o.trees++;
}
inline double clearOf(const std::vector<fence::Way>& ws, fence::Pt p) { double d = 1e9; for (const auto& w : ws) for (size_t i = 1; i < w.p.size(); i++) d = std::fmin(d, fence::pd(p, w.p[i - 1], w.p[i]) - w.half - w.walk); return d; }
inline bool inRing(const Flat& r, double x, double z) { bool in = false; const size_t n = r.size() / 2; for (size_t i = 0, j = n - 1; i < n; j = i++) if ((r[2 * i + 1] > z) != (r[2 * j + 1] > z) && x < (r[2 * j] - r[2 * i]) * (z - r[2 * i + 1]) / (r[2 * j + 1] - r[2 * i + 1]) + r[2 * i]) in = !in; return in; }
inline bool plain(const PackedEdge& e) { return !(e.bridge || e.tunnel || e.bore || e.passage || e.cut || e.ramp || e.stepPitch || e.points.size() < 4); }
/** a cafe terrace: two slim poles at the kerb side, a string between them, and strings to and fro to the wall */
inline void terrace(Out& o, const In& in, const Front& f, const C3& c) {
  const double D = std::min(1.4 + (f.rows - 1) * 1.45, f.depth - 1.4), A = f.along / 2 + 0.25; const auto at = [&](double a, double d) { return P3{f.x + f.ux * a + f.nx * d, 0, f.z + f.uz * a + f.nz * d}; };
  P3 q[2] = {at(-A, D), at(A, D)}; for (P3& p : q) { if (clearOf(in.ridden, {p.x, p.z}) < 0.3 || in.solid(p.x, p.z)) return; for (const auto& e : in.edges) if (!e.foot) for (size_t i = 3; i < e.points.size(); i += 2) if (fence::pd({p.x, p.z}, {e.points[i - 3], e.points[i - 2]}, {e.points[i - 1], e.points[i]}) < e.width / 2 + 0.35) return; p.y = in.ground(p.x, p.z) + 0.15; }
  for (const P3& p : q) o.stands.push_back({p.x, p.y, p.z, std::atan2(f.nx, f.nz), POLE});
  const auto front = [&](double u) { P3 p = at(-A + 2 * A * u, D); p.y = q[0].y + (q[1].y - q[0].y) * u + TERRACE_POLE - 0.9 * u * (1 - u); return p; };
  const auto wall = [&](double u) { P3 p = at((-A + 2 * A * u) * 0.97, 0.06); p.y = in.ground(p.x, p.z) + 0.15 + TERRACE_WALL; return p; };
  const auto span = [&](const P3& a, const P3& b) { std::vector<P3> p; for (int j = 0; j <= 5; j++) { const double u = j / 5.0; p.push_back({a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u - 0.4 * u * (1 - u), a.z + (b.z - a.z) * u}); } strung(o, p, c, TERRACE_STEP); };
  std::vector<P3> p; for (int j = 0; j <= 10; j++) p.push_back(front(j / 10.0)); strung(o, p, c, TERRACE_STEP); const int n = std::max(2, (int)std::lround(f.along / 1.6));
  span(wall(0), front(0)); span(wall(1), front(1)); for (int i = 0; i < n; i++) { const P3 m = front((i + 0.5) / n); if (i) span(wall((double)i / n), m); if (i + 1 < n) span(m, wall((i + 1.0) / n)); }
  const P3 m = at(0, D * 0.55); quad(o.far, m.x, (q[0].y + q[1].y) / 2 + TERRACE_POLE, m.z, c, FAR_GAIN * 0.5, 1.6);
  LampLight L; L.x = m.x; L.z = m.z; L.h = 2.4; L.r = 3.2; L.warm = 0.2; L.part = TERRACE_PART; o.lamps.push_back(L); o.terraces++;
}
/** the ground along park paths, a grid over the tile: colour red = how much of the moon it gets (the nearest path counts, so crossings do not add up) */
inline void moon(Out& o, const In& in) {
  const int n = std::max(1, (int)std::lround(in.T / MOON_CELL)); const double s = in.T / n; std::vector<float> k((size_t)(n + 1) * (n + 1), 0.f); bool any = false;
  for (const auto& e : in.edges) { if (!e.foot || !e.park || !plain(e)) continue; const double h = e.width / 2, R = h + MOON_SIDE;
    for (size_t i = 3; i < e.points.size(); i += 2) { const double ax = e.points[i - 3] - in.x0, az = e.points[i - 2] - in.z0, bx = e.points[i - 1] - in.x0, bz = e.points[i] - in.z0;
      const int i0 = std::max(0, (int)std::ceil((std::min(ax, bx) - R) / s)), i1 = std::min(n, (int)std::floor((std::max(ax, bx) + R) / s)), j0 = std::max(0, (int)std::ceil((std::min(az, bz) - R) / s)), j1 = std::min(n, (int)std::floor((std::max(az, bz) + R) / s));
      for (int j = j0; j <= j1; j++) for (int q = i0; q <= i1; q++) { double t = std::clamp((fence::pd({q * s, j * s}, {ax, az}, {bx, bz}) - h) / MOON_SIDE, 0.0, 1.0); t = 1 - t * t * (3 - 2 * t); float& v = k[(size_t)j * (n + 1) + q]; if (t > v) { v = (float)t; any = true; } } } }
  if (!any) return; std::vector<int> id(k.size(), -1); MeshBuilder& m = o.moon;
  const auto v = [&](int q, int j) { int& d = id[(size_t)j * (n + 1) + q]; if (d < 0) { const double x = in.x0 + q * s, z = in.z0 + j * s; d = (int)(m.positions.size() / 3); m.positions.insert(m.positions.end(), {x, std::max(in.ground(x, z) + MOON_LIFT, in.top ? in.top(x, z) + 0.04 : -1e9), z}); m.colors.insert(m.colors.end(), {k[(size_t)j * (n + 1) + q], 0, 0, 1}); m.uvs.insert(m.uvs.end(), {0, 0}); } return (uint32_t)d; };
  for (int j = 0; j < n; j++) for (int q = 0; q < n; q++) { const size_t a = (size_t)j * (n + 1) + q; if (std::max({k[a], k[a + 1], k[a + n + 1], k[a + n + 2]}) < 0.02f) continue; const uint32_t A = v(q, j), B = v(q + 1, j), C = v(q + 1, j + 1), D = v(q, j + 1); m.indices.insert(m.indices.end(), {A, B, C, A, C, D}); }
}
inline Out tile(const In& in) {
  Out o; if (!LIGHTS_ON) return o; const auto mine = [&](double x, double z) { return x >= in.x0 && z >= in.z0 && x < in.x0 + in.T && z < in.z0 + in.T; };
  std::vector<fence::Way> ways = in.ridden; for (const auto& e : in.edges) { bool near = false; for (size_t i = 3; i < e.points.size() && !near; i += 2) near = std::max(e.points[i - 3], e.points[i - 1]) > in.x0 - 25 && std::min(e.points[i - 3], e.points[i - 1]) < in.x0 + in.T + 25 && std::max(e.points[i - 2], e.points[i]) > in.z0 - 25 && std::min(e.points[i - 2], e.points[i]) < in.z0 + in.T + 25; if (!near) continue; fence::Way w; w.half = e.width / 2; w.walk = e.foot ? 0 : std::max(0.0, e.walk); for (size_t i = 0; i + 1 < e.points.size(); i += 2) w.p.push_back({e.points[i], e.points[i + 1]}); ways.push_back(std::move(w)); }
  const auto shops = [&](double x, double z, double r, bool food) { int n = 0; for (const auto& p : in.pois) n += (!food || p.kind == "food") && std::hypot(p.x - x, p.z - z) < r; return n; };
  const auto named = [&](double x, double z) { for (const Round& r : in.always) if (std::hypot(x - r.x, z - r.z) < r.r) return true; return false; };
  // the clipped rows of the named places: a string along both lower edges, the trunks wound with light
  for (const Row& r : in.rows) { const double mx = (r.ax + r.bx) / 2, mz = (r.az + r.bz) / 2, L = std::hypot(r.bx - r.ax, r.bz - r.az); if (L < 0.2 || !mine(mx, mz) || !named(mx, mz)) continue;
    const double nx = -(r.bz - r.az) / L, nz = (r.bx - r.ax) / L, off = r.w / 2 + 0.06;
    for (double sd : {-1.0, 1.0}) { std::vector<P3> p; for (int i = 0; i <= 4; i++) { const double u = i / 4.0, x = r.ax + (r.bx - r.ax) * u + nx * off * sd, z = r.az + (r.bz - r.az) * u + nz * off * sd; p.push_back({x, in.ground(x, z) + r.y0 + ROW_OVER - ROW_SAG * 4 * u * (1 - u), z}); } strung(o, p, WARM, ROW_STEP); }
    if (!r.post) continue; const double g = in.ground(mx, mz), y1 = r.y0 - 0.1; std::vector<P3> p; const int n = std::max(4, (int)(y1 / TURN_RISE * 10)); for (int i = 0; i <= n; i++) { const double a = i * 2 * M_PI / 10; p.push_back({mx + ROW_TRUNK * std::sin(a), g + 0.25 + (y1 - 0.25) * i / n, mz + ROW_TRUNK * std::cos(a)}); } strung(o, p, WARM, BULB_STEP);
    if (hash(mx, mz, 13) < ROW_LAMPS) { LampLight l; l.x = mx; l.z = mz; l.h = std::max(1.5, r.y0 - 0.3); l.r = 4.5; l.warm = 0.2; l.part = TREE_PART; o.lamps.push_back(l); } }
  // trees, those of the named places first
  std::vector<size_t> order; for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < in.trees.size(); i++) if (named(in.trees[i].x, in.trees[i].z) == !pass) order.push_back(i);
  for (const size_t ti : order) { const auto& t = in.trees[ti]; const Shape sh = ti < in.shapes.size() ? in.shapes[ti] : Shape{};
    const bool sure = named(t.x, t.z); if (o.trees >= (sure ? ALWAYS_MOST : TREES_MOST)) continue; if (t.y || t.height < TREE_LEAST || !mine(t.x, t.z)) continue; const double q = hash(t.x, t.z, 1); double share = 0; std::string of;
    const PackedEdge* e = nullptr; double bd = 22; for (const auto& k : in.edges) if (!k.foot && k.name && !k.bridge && !k.tunnel) for (size_t i = 3; i < k.points.size(); i += 2) { const double d = fence::pd({t.x, t.z}, {k.points[i - 3], k.points[i - 2]}, {k.points[i - 1], k.points[i]}); if (d < bd) { bd = d; e = &k; } }
    const bool palms = sh.palm || (e && e->name->find("Embarcadero") != std::string::npos);
    if (e) { of = *e->name; const bool known = streetAlways(of); if (known || (nameHash(of, 2) < STREET_SHARE * FESTIVE && shops(t.x, t.z, SHOP_NEAR, false) >= SHOP_COUNT)) share = STREET_TREES; }
    if (shops(t.x, t.z, CAFE_NEAR, true)) share = std::max(share, CAFE_TREES * FESTIVE);
    if (sure) share = palms ? 1.0 : std::max(share, (double)ALWAYS_TREES);
    if (!share) for (const auto& a : in.areas) if ((a.kind == "park" || a.kind == "garden") && a.ring.size() >= 6 && inRing(a.ring, t.x, t.z)) { std::vector<fence::Pt> r; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) r.push_back({a.ring[i], a.ring[i + 1]}); if (std::fabs(fence::area2(r)) / 2 < SQUARE_MOST && hash(a.ring[0], a.ring[1], 3) < SQUARE_SHARE * FESTIVE && clearOf(ways, {t.x, t.z}) < 12) { share = SQUARE_TREES; of = std::to_string((long)a.ring[0]); } break; }
    if (q < share) tree(o, t, t.ground ? *t.ground : in.ground(t.x, t.z), !sure && nameHash(of, 4) < WHITE_SHARE ? COLD : WARM, palms, sh);
    else if (t.park && t.height > SPOT_TREE && hash(t.x, t.z, 7) < SPOT_SHARE) { const double a = t.spin, x = t.x + 1.3 * std::sin(a), z = t.z + 1.3 * std::cos(a); if (clearOf(ways, {x, z}) < PATH_KEEP || in.solid(x, z)) continue; o.stands.push_back({x, in.ground(x, z), z, a + M_PI, SPOT}); LampLight L; L.x = x; L.z = z; L.h = 0.35; L.r = 1.6; L.warm = 0.1; L.part = SPOT_PART; o.lamps.push_back(L); o.spots++; }
  }
  // the tall lanterns: every park path and quay
  std::vector<Stand> masts;
  for (double wide = 1; wide < 6; wide *= 1.25) {
    masts.clear();
    for (const auto& e : in.edges) {
      if (masts.size() > (size_t)MAST_MOST) break; if (!e.foot || e.crossing || !plain(e) || !(e.park || (e.name && waterside(*e.name)) || named(e.points[0], e.points[1]))) continue; double left = 6 * wide; int k = 0;
      for (size_t i = 3; i < e.points.size(); i += 2) {
        const double ax = e.points[i - 3], az = e.points[i - 2], dx = e.points[i - 1] - ax, dz = e.points[i] - az, L = std::hypot(dx, dz); if (L < 1e-6) continue; const double ux = dx / L, uz = dz / L;
        for (; left < L; left += wide * (MAST_NEAR + (MAST_FAR - MAST_NEAR) * hash(ax + ux * left, az + uz * left, 11))) {
          const int side = k++ % 2 ? 1 : -1; const double off = side * (e.width / 2 + PATH_OFF), px = ax + ux * left - uz * off, pz = az + uz * left + ux * off; if (!mine(px, pz)) continue;
          bool hit = false; for (const auto& s : masts) hit |= std::hypot(s.x - px, s.z - pz) < MAST_APART * wide; if (hit) continue; for (const auto& t : in.trees) hit |= std::hypot(t.x - px, t.z - pz) < 0.9;
          if (hit || clearOf(ways, {px, pz}) < PATH_KEEP || in.solid(px, pz)) continue; masts.push_back({px, in.ground(px, pz), pz, std::atan2(uz * side, -ux * side), in.ringLens ? MAST_FR : MAST_US});
        }
        left -= L;
      }
    }
    if (masts.size() <= (size_t)MAST_MOST) break;
  }
  for (const Stand& s : masts) { o.stands.push_back(s); quad(o.far, s.x, s.y + MAST_HIGH, s.z, WARM, 0.55, 0.34); LampLight l; l.x = s.x; l.z = s.z; l.h = MAST_HIGH; l.r = MAST_POOL; l.warm = in.ringLens ? 0.3 : 0.2; l.part = 1; o.lamps.push_back(l); o.paths++; }
  // the low lights of the paths: too many in a tile, and all of them stand further apart (a path is lit along its whole length or not at all)
  std::vector<Stand> stood;
  for (double wide = 1; wide < 6; wide *= 1.25) {
    stood.clear(); size_t most = (size_t)PATH_MOST;
    for (const auto& e : in.edges) {
      if (stood.size() > most) break; if (!e.foot || !e.park || e.crossing || !plain(e) || (fence::h01(e.id * 0.013 + 1) >= PATH_SHARE && !named(e.points[0], e.points[1]))) continue; double left = 4 * wide; int k = 0;
      for (size_t i = 3; i < e.points.size(); i += 2) {
        const double ax = e.points[i - 3], az = e.points[i - 2], dx = e.points[i - 1] - ax, dz = e.points[i] - az, L = std::hypot(dx, dz); if (L < 1e-6) continue; const double ux = dx / L, uz = dz / L;
        for (; left < L; left += wide * (PATH_NEAR + (PATH_FAR - PATH_NEAR) * hash(ax + ux * left, az + uz * left, 9))) {
          const int side = k++ % 2 ? 1 : -1; const double off = side * (e.width / 2 + PATH_OFF), px = ax + ux * left - uz * off, pz = az + uz * left + ux * off; if (!mine(px, pz)) continue;
          bool hit = false; for (const auto& s : stood) hit |= std::hypot(s.x - px, s.z - pz) < 5 * wide; if (hit) continue; for (const auto& s : masts) hit |= std::hypot(s.x - px, s.z - pz) < 6; for (const auto& t : in.trees) hit |= std::hypot(t.x - px, t.z - pz) < 0.8;
          if (hit || clearOf(ways, {px, pz}) < PATH_KEEP || in.solid(px, pz)) continue; stood.push_back({px, in.ground(px, pz), pz, std::atan2(uz * side, -ux * side), in.ringLens ? FR_BOLLARD : US_HOOD});
        }
        left -= L;
      }
    }
    if (stood.size() <= most) break;
  }
  for (const Stand& s : stood) { const double hi = in.ringLens ? FR_HIGH : US_HIGH; o.stands.push_back(s); quad(o.far, s.x, s.y + hi, s.z, WARM, 0.5, 0.16); LampLight l; l.x = s.x; l.z = s.z; l.h = PATH_LIGHT_UP; l.r = PATH_POOL; l.warm = in.pathWarmth; l.part = PATH_PART; o.lamps.push_back(l); o.paths++; }
  // garlands from house to house over pedestrian streets
  for (const auto& e : in.edges) {
    if (!plain(e)) continue; const bool street = e.kind == "pedestrian" && e.name && !e.park;
    if (!street || (nameHash(*e.name, 8) >= GARLAND_SHARE * FESTIVE && !streetAlways(*e.name) && !named(e.points[0], e.points[1]))) continue; const C3 col = nameHash(*e.name, 4) < WHITE_SHARE ? COLD : WARM; double left = 7;
    for (size_t i = 3; i < e.points.size(); i += 2) {
      const double ax = e.points[i - 3], az = e.points[i - 2], dx = e.points[i - 1] - ax, dz = e.points[i] - az, L = std::hypot(dx, dz); if (L < 1e-6) continue; const double ux = dx / L, uz = dz / L;
      for (; left < L; left += STREET_EVERY) {
        const double x = ax + ux * left, z = az + uz * left; if (!mine(x, z)) continue;
        double t[2] = {1e9, 1e9}; for (const Wall& w : in.walls) { const double wx = w.b.x - w.a.x, wz = w.b.z - w.a.z, nx = -uz, nz = ux, det = nx * wz - nz * wx; if (std::fabs(det) < 1e-9) continue; const double qx = w.a.x - x, qz = w.a.z - z, s = (qx * wz - qz * wx) / det, u = (qx * nz - qz * nx) / det; if (u < 0 || u > 1) continue; double& b = t[s > 0]; b = std::min(b, std::fabs(s)); }
        if (t[0] > REACH_WALL || t[1] > REACH_WALL || t[0] + t[1] < 3) continue; const double y = in.ground(x, z) + STREET_HIGH; std::vector<P3> p;
        for (int j = 0; j <= 12; j++) { const double u = j / 12.0, s = -t[0] + (t[0] + t[1]) * u; p.push_back({x - uz * s, y - SAG * 4 * u * (1 - u), z + ux * s}); } strung(o, p, col, BULB_STEP * 1.6); quad(o.far, x, y - SAG / 2, z, col, FAR_GAIN * 0.6, 1.4); o.garlands++;
      }
      left -= L;
    }
  }
  for (const Front& f : in.fronts) if (f.along >= TERRACE_LEAST && (named(f.x, f.z) || hash(f.x, f.z, 11) < TERRACE_SHARE * FESTIVE)) terrace(o, in, f, !named(f.x, f.z) && hash(f.x, f.z, 12) < WHITE_SHARE ? COLD : WARM);
  moon(o, in); return o;
}
} }  // namespace geo::nightlights
