// foot_bridges.hpp — (port only) San Francisco's footbridges in kinds by place (owner's list G11, G12, D4): a timber park bridge, a rustic stone arch, a painted steel
// truss, a concrete overpass with a curved mesh cage. The place names a kind (footb::kindOf, city_bridges.hpp buildBridges) in PackedEdge::walkStyle; deck() calls surface() and build().
// The walking surface keeps its height and width: riding is unchanged. Included by city_bridges.hpp in the middle, after its helpers. Wood: shaders/under.gdshaderinc, uv.x under -50.
#pragma once
namespace geo {
namespace br {
namespace footb {
inline const Rgb WOOD{0.36, 0.27, 0.18}, WOOD_PALE{0.45, 0.38, 0.29}, PAINT{0.20, 0.30, 0.27}, CAST{0.60, 0.60, 0.57}, RUSTIC{0.60, 0.53, 0.42}, MESH{0.42, 0.45, 0.46};
TUNE(double, BOARD, 0.28); TUNE(double, POST_EVERY, 1.8); TUNE(double, PILE_EVERY, 5.0); TUNE(double, RAIL_H, 1.1); TUNE(double, STRING_END, 0.62); TUNE(double, STRING_MID, 0.34);
TUNE(double, BAY, 2.2); TUNE(double, PICKET, 0.24); TUNE(double, PICKETS_TO, 45); TUNE(double, SLAB, 0.55); TUNE(double, CAGE_BAY, 2.5); TUNE(double, PIER_EVERY, 22);
TUNE(double, BOARDWALK, 0.26); TUNE(double, MAIN_ROAD, 10); TUNE(double, STONE_TO, 22); TUNE(double, TREAD, 0.32); TUNE(double, RISER, 0.165); TUNE(double, STEP_FROM, 0.25); TUNE(double, STEP_TO, 2.5);

inline const Rgb TEA_WOOD{0.40, 0.135, 0.075}, TEA_DECK{0.40, 0.21, 0.135}; TUNE(double, TEA_RAIL, 0.72); TUNE(double, TEA_POST, 0.36);   // the Japanese garden's bridge: red-brown, low rails; its end posts stand so much over the rail
inline Rgb STEEL_POST() { return {0.36, 0.40, 0.42}; }
/** walkStyle: "sf-KIND", from the hand table (data/bridges-sf.txt) also "sf-KIND:RAIL" */
inline std::string kindIn(const std::string& s) { return s.substr(0, s.find(':')); }
inline std::string railIn(const std::string& s) { const size_t i = s.find(':'); return i == std::string::npos ? "" : s.substr(i + 1); }
inline bool wooden(const std::string& s) { const std::string k = kindIn(s); return k == "sf-timber" || k == "sf-boardwalk" || k == "sf-tea-arch"; }
inline bool mine(const PackedEdge& e) { return e.walkStyle.rfind("sf-", 0) == 0; }
/** Golden Gate Park, the Presidio, the parks and gardens the map has: metres from the map's origin (37.793, -122.412) */
inline bool parkPlace(const PackedEdge& e, double x, double z) {
  struct Box { double x0, z0, x1, z1; };
  static const Box B[] = {{-8900, -3160, -3700, -2050}, {-6600, -900, -3150, 1750}, {-1750, -3850, -1250, -3350}};   // Golden Gate Park, Presidio, Dolores
  if (e.park) return true;
  for (const Box& b : B) if (x > b.x0 && x < b.x1 && z > b.z0 && z < b.z1) return true;
  return false;
}
inline bool inFlat(const Flat& r, double x, double z) {
  bool o = false; const size_t n = r.size() / 2;
  for (size_t i = 0, j = n - 1; i < n; j = i++) if ((r[2 * i + 1] > z) != (r[2 * j + 1] > z) && x < (r[2 * j] - r[2 * i]) * (z - r[2 * i + 1]) / (r[2 * j + 1] - r[2 * i + 1]) + r[2 * i]) o = !o;
  return o;
}
/** bits 1, 2: another bridge goes on at the first, the last point: no abutment there (PackedEdge::paint, on the copy that is drawn) */
inline int goesOn(const PackedEdge& e, const std::vector<const PackedEdge*>& near) {
  int r = 0; const auto& p = e.points; const size_t n = p.size();
  for (const PackedEdge* o : near) if (o->id != e.id && o->bridge && o->points.size() >= 4) for (size_t k : {(size_t)0, o->points.size() - 2}) { const double x = o->points[k], z = o->points[k + 1]; if (jsHypot({x - p[0], z - p[1]}) < 0.3) r |= 1; if (jsHypot({x - p[n - 2], z - p[n - 1]}) < 0.3) r |= 2; }
  return r;
}
/** which kind stands here: by what runs under it and by the place; '' = as before (long walks over the bay: piers and their walkways) */
inline std::string kindOf(const PackedEdge& e, const std::vector<const PackedEdge*>& near, const std::function<bool(double, double)>& wet) {
  if (!e.foot || !e.bridge || !e.heights || !e.walkStyle.empty() || (e.name && bridgeStyle(*e.name))) return "";
  const std::vector<XZ> p = unpackPoints(e.points); double len = 0, road = 0; bool freeway = false, water = false;
  for (size_t i = 1; i < p.size(); i++) {
    const double l = jsHypot({p[i].x - p[i - 1].x, p[i].z - p[i - 1].z}); len += l; const int n = std::max(2, (int)std::ceil(l / 3));
    for (int k = 0; k <= n; k++) {
      const double t = (double)k / n, x = p[i - 1].x + (p[i].x - p[i - 1].x) * t, z = p[i - 1].z + (p[i].z - p[i - 1].z) * t, y = (*e.heights)[i - 1] + ((*e.heights)[i] - (*e.heights)[i - 1]) * t;
      water = water || wet(x, z);
      for (const PackedEdge* o : near) {
        if (o->id == e.id || o->tunnel || !o->heights) continue;
        for (size_t j = 1; j < o->points.size() / 2; j++) {
          const double ax = o->points[2 * j - 2], az = o->points[2 * j - 1], dx = o->points[2 * j] - ax, dz = o->points[2 * j + 1] - az, u = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / jsMax(1e-6, dx * dx + dz * dz)));
          if (jsHypot({ax + dx * u - x, az + dz * u - z}) > o->width / 2 || (*o->heights)[j - 1] + ((*o->heights)[j] - (*o->heights)[j - 1]) * u > y - 2) continue;
          road = jsMax(road, o->width); freeway = freeway || FREEWAY(o->kind) || o->kind == "trunk";
        }
      }
    }
  }
  const XZ m = p[p.size() / 2]; const bool park = parkPlace(e, m.x, m.z);
  if (water && !park && len > 40) return "";
  if (freeway || (road >= MAIN_ROAD && !park)) return "sf-overpass";
  if (e.surface == "wood") return "sf-timber";
  if (park && road > 0 && len <= STONE_TO) return "sf-stone";
  if (park && road < MAIN_ROAD) return "sf-timber";
  return "sf-steel";
}
struct Uv { MeshBuilder& o; size_t n; double u; Uv(MeshBuilder& b, double u_) : o(b), n(b.uvs.size()), u(u_) {} ~Uv() { for (size_t i = n; i + 1 < o.uvs.size(); i += 2) { o.uvs[i] = u; o.uvs[i + 1] = 0; } } };   // all that is built in its life is marked for the shader
constexpr double RAILS = -100, POSTS = -200;
inline V3 on(const Frame& f, double o, double dy) { return {f.x + f.nx * o, f.y + dy, f.z + f.nz * o}; }
inline void planks(MeshBuilder& out, const std::vector<Frame>& f, double o0, double o1, double dy, const Rgb& c, bool down) {
  for (size_t i = 1; i < f.size(); i++) {
    const Frame &p = f[i - 1], &q = f[i]; const double a = -1000 - p.s, b = -1000 - q.s;
    Quad k = {{on(p, o0, dy), on(p, o1, dy), on(q, o1, dy), on(q, o0, dy)}}; std::array<V2, 4> uv{V2{a, o0}, V2{a, o1}, V2{b, o1}, V2{b, o0}};
    if (down) { std::reverse(k.begin(), k.end()); std::reverse(uv.begin(), uv.end()); }
    out.quad(k, {0, down ? -1. : 1., 0}, uv, c, FIXED_);
  }
}
inline void bar(MeshBuilder& out, const std::vector<Frame>& f, double o, double y0, double y1, double t, const Rgb& c) {   // a rail: four sides
  wall(out, f, o + t, y0, y1, c, 1); wall(out, f, o - t, y0, y1, c, -1); strip(out, f, o - t, o + t, y1, c); strip(out, f, o - t, o + t, y0, c, true);
}
inline std::vector<Frame> fine(const std::vector<Frame>& f, double step) {
  std::vector<Frame> r; const double a = f[0].s, L = f.back().s - a; const int n = std::max(1, (int)std::ceil(L / step));
  std::vector<double> s; for (int i = 0; i <= n; i++) s.push_back(a + L * i / n); for (const Frame& q : f) s.push_back(q.s);
  std::sort(s.begin(), s.end()); for (double v : s) if (r.empty() || v - r.back().s > 0.05) r.push_back(frameAt(f, v)); return r;
}
inline void surface(MeshBuilder& out, const std::vector<Frame>& f, double outer, const std::string& kind, const Rgb& paving) {
  if (wooden(kind)) planks(out, f, -outer, outer, 0.05, kindIn(kind) == "sf-tea-arch" ? TEA_DECK : WOOD_PALE, false); else strip(out, f, -outer, outer, 0.05, kindIn(kind) == "sf-overpass" ? CAST : paving);
}
/** the deck's edge, its depth given along the way: a bowed string under a level deck */
inline void edgeBeam(MeshBuilder& out, const std::vector<Frame>& f, double o, double top, const std::function<double(double)>& low, const Rgb& c, int side) {
  for (size_t i = 1; i < f.size(); i++) {
    const Frame &p = f[i - 1], &q = f[i]; Quad k = {{on(p, o, low(p.s)), on(q, o, low(q.s)), on(q, o, top), on(p, o, top)}};
    if (side < 0) std::reverse(k.begin(), k.end()); out.quad(k, {p.nx * side, 0, p.nz * side}, UVQ, c, FIXED_);
  }
}
using Free = std::function<bool(double, double, double)>;
/** abutments, and steps down to the ground where no path takes over at the deck's height */
inline void ends(MeshBuilder& out, const std::vector<Frame>& f, double outer, double deep, const Ground& ground, const Pred3& beside, const Rgb& c, double mark, int goesOn) {
  for (int e = 0; e < 2; e++) {
    if (goesOn & (1 << e)) continue;
    const Frame a = e ? f.back() : f[0]; const double dx = (e ? 1 : -1) * -a.nz, dz = (e ? 1 : -1) * a.nx, h = std::atan2(a.nx, a.nz);   // out of the bridge
    const double g = ground(a.x + dx * 0.6, a.z + dz * 0.6);
    { Uv u(out, mark); pier(out, a.x - dx * 0.3, a.z - dz * 0.3, jsMin(g, ground(a.x, a.z)) - 0.8, a.y + 0.03, 0.3, outer + 0.02, h, c); }
    const double drop = a.y + 0.05 - g; if (drop > 0.05 && drop < STEP_FROM && !(beside && beside(a.x + dx * 0.6, a.z + dz * 0.6, a.y))) {   // a small step: a plate sloping to the path
      const double l = drop * 6; Quad k = {{V3{a.x - a.nx * outer, a.y + 0.05, a.z - a.nz * outer}, V3{a.x + a.nx * outer, a.y + 0.05, a.z + a.nz * outer}, V3{a.x + dx * l + a.nx * outer, a.y + 0.04 - drop, a.z + dz * l + a.nz * outer}, V3{a.x + dx * l - a.nx * outer, a.y + 0.04 - drop, a.z + dz * l - a.nz * outer}}};
      if (e == 0) std::reverse(k.begin(), k.end()); out.quad(k, {0, 1, 0}, UVQ, c, FIXED_); }
    if (drop < STEP_FROM || drop > STEP_TO || (beside && beside(a.x + dx * 0.6, a.z + dz * 0.6, a.y))) continue;
    const int n = (int)std::ceil(drop / RISER) - 1; Uv u(out, mark);
    for (int i = 1; i <= n; i++) { const double d = (i - 0.5) * TREAD; pier(out, a.x + dx * d, a.z + dz * d, g - 0.8, a.y + 0.05 - drop * i / (n + 1), TREAD / 2, outer, h, c); }
  }
}
inline void build(MeshBuilder& out, const PackedEdge& e, const std::vector<Frame>& f0, double outer, const Ground& ground, const Under& under, const Pred3& beside) {
  const std::string kind = kindIn(e.walkStyle), rail = railIn(e.walkStyle); const bool low_ = kind == "sf-boardwalk", plain = rail == "plain" || (low_ && rail.empty()), wood = wooden(kind), stone = kind == "sf-stone", steel = kind == "sf-steel", cast = kind == "sf-overpass", tea = kind == "sf-tea-arch";
  const Rgb WOOD = tea ? TEA_WOOD : footb::WOOD; const double RAIL_H = tea ? TEA_RAIL : footb::RAIL_H;
  const double L = f0.back().s, top = 0.05; const std::vector<Frame> f = fine(f0, stone ? 0.75 : tea ? 0.8 : 2.0); if (L < 0.5) return;
  const auto low = [&](double s) { if (low_) return -BOARDWALK; const double t = 2 * s / L - 1; return -(STRING_MID + (STRING_END - STRING_MID) * t * t); };
  const auto put = [&](double s, double hw, double t, double y0, const Rgb& c) { const Frame p = frameAt(f0, s); const double w = jsMax(0.25, outer * 0.62); (void)hw;   // what carries it: never in a road's way
    if (under && under(p.x, p.z, w + t, p.y - 0.6)) return; const double g = ground(p.x, p.z), y1 = p.y + y0; if (y1 - g < 0.4) return; const double h = std::atan2(p.nx, p.nz);
    if (cast) { pier(out, p.x, p.z, g - 1, y1, 0.35, jsMax(0.45, outer * 0.45), h, c); pier(out, p.x, p.z, y1 - 0.45, y1, 0.4, outer * 0.9, h, c); return; }
    for (int s2 : {-1, 1}) { const double x = p.x + p.nx * s2 * w, z = p.z + p.nz * s2 * w; pier(out, x, z, ground(x, z) - 1, y1, t, t, h, c); } pier(out, p.x, p.z, y1 - 0.24, y1, t * 1.1, outer, h, c); };
  if (wood) {
    planks(out, f, -outer - 0.06, outer + 0.06, -0.06, WOOD, true); Uv u(out, RAILS);
    for (int s : {-1, 1}) { edgeBeam(out, f, s * (outer + 0.06), top, low, WOOD, s); edgeBeam(out, f, s * (outer - 0.08), -0.06, low, WOOD, -s); 
      for (size_t i = 1; i < f.size(); i++) { Quad k = {{on(f[i], s * (outer - .08), low(f[i].s)), on(f[i], s * (outer + .06), low(f[i].s)), on(f[i - 1], s * (outer + .06), low(f[i - 1].s)), on(f[i - 1], s * (outer - .08), low(f[i - 1].s))}}; if (s < 0) std::reverse(k.begin(), k.end()); out.quad(k, {0, -1, 0}, UVQ, WOOD, FIXED_); } }
    if (outer > 0.9) { edgeBeam(out, f, 0.07, -0.06, [&](double) { return -BOARD; }, WOOD, 1); edgeBeam(out, f, -0.07, -0.06, [&](double) { return -BOARD; }, WOOD, -1); strip(out, f, -0.07, 0.07, -BOARD, WOOD, true); }
  } else if (stone) {
    double g = 1e9; for (const Frame& p : f) g = jsMin(g, ground(p.x, p.z));
    const double a = jsMin(1.2, L * 0.14); double deck = 1e9; for (const Frame& p : f) deck = jsMin(deck, p.y); const double crown = deck - 0.4, spring = jsMin(crown - 0.3, jsMax(g + 0.3, crown - (L / 2 - a) * 0.8));   // the arch's crown is under the lowest point of the deck
    const auto in = [&](double s) { const double t = (s - L / 2) / jsMax(0.5, L / 2 - a); return std::fabs(t) >= 1 ? g - 0.8 : spring + (crown - spring) * std::sqrt(1 - t * t); };
    std::vector<Frame> q = fine(f0, 0.4);
    for (size_t i = 1; i < q.size(); i++) { const Frame &p = q[i - 1], &r = q[i]; const double y0 = in(p.s), y1 = in(r.s), o = outer + 0.28;
      for (int s : {-1, 1}) { Quad k = {{V3{p.x + p.nx * s * o, y0, p.z + p.nz * s * o}, V3{r.x + r.nx * s * o, y1, r.z + r.nz * s * o}, on(r, s * o, top), on(p, s * o, top)}}; if (s < 0) std::reverse(k.begin(), k.end()); out.quad(k, {p.nx * s, 0, p.nz * s}, UVQ, RUSTIC, FIXED_); }
      const std::array<V2, 4> uv{V2{100 + r.s, 0}, V2{100 + r.s, 2 * o}, V2{100 + p.s, 2 * o}, V2{100 + p.s, 0}};
      out.quad({{V3{r.x - r.nx * o, y1, r.z - r.nz * o}, V3{r.x + r.nx * o, y1, r.z + r.nz * o}, V3{p.x + p.nx * o, y0, p.z + p.nz * o}, V3{p.x - p.nx * o, y0, p.z - p.nz * o}}}, {0, -1, 0}, uv, RUSTIC, FIXED_); }
  } else {
    const Rgb c = steel ? PAINT : CAST; const double o = outer + (steel ? 0.1 : 0.2), d = steel ? 0.42 : SLAB;
    wall(out, f, -o, -d, top, c, -1); wall(out, f, o, -d, top, c, 1); strip(out, f, -o, o, -d, c, true); if (steel) beams(out, f, -o, o, -d, c, 0.14, 1.4, BAY); else beams(out, f, -o + 0.3, o - 0.3, -d, c, 0.5, 2.0, 1e9);
  }
  if (!stone) for (double ev = wood ? PILE_EVERY : steel ? 14 : PIER_EVERY, n = std::floor(L / ev), i = 1; i <= n; i++) { Uv* u = wood ? new Uv(out, POSTS) : nullptr; put(L * i / (n + 1), 0, wood ? 0.11 : 0.13, wood ? -0.3 : steel ? -0.7 : -SLAB, wood ? WOOD : steel ? PAINT : CAST); delete u; }
  for (int s : {-1, 1}) for (const auto& run0 : openRuns(f, s * (outer + 0.8), beside)) {
    if (rail == "none") continue; if (run0.size() < 2) continue; const double r0 = run0[0].s, len = run0.back().s - r0; if (len < 0.4) continue; const std::vector<Frame>& run = run0;
    const auto posts = [&](double every, const std::function<void(const Frame&)>& at) { const int n = std::max(1, (int)std::lround(len / every)); for (int i = 0; i <= n; i++) at(frameAt(f, r0 + 0.08 + (len - 0.16) * i / n)); };
    if (rail == "curb") { Uv u(out, wood ? RAILS : 0); bar(out, run, s * (outer - 0.08), top, 0.2, 0.08, wood ? WOOD : CAST); }
    else if (wood) { const double o = s * (outer + 0.13);
      { Uv u(out, POSTS); posts(POST_EVERY, [&](const Frame& p) { const V3 v = on(p, o, 0); pier(out, v[0], v[2], p.y - 0.34, p.y + RAIL_H + 0.06, 0.06, 0.06, std::atan2(p.nx, p.nz), WOOD); }); }
      if (tea) { Uv u(out, POSTS); for (double d : {0.1, len - 0.1}) { const Frame p = frameAt(f, r0 + d); const V3 v = on(p, o, 0); const double h = std::atan2(p.nx, p.nz), t1 = p.y + RAIL_H + TEA_POST; pier(out, v[0], v[2], p.y - 0.6, t1, 0.09, 0.09, h, WOOD); pier(out, v[0], v[2], t1, t1 + 0.05, 0.12, 0.12, h, WOOD); pier(out, v[0], v[2], t1 + 0.05, t1 + 0.16, 0.06, 0.06, h, WOOD); } }
      Uv u(out, RAILS); bar(out, run, s * (outer + 0.05), RAIL_H - 0.09, RAIL_H, 0.05, WOOD); for (double y : plain ? std::vector<double>{0.5} : std::vector<double>{0.32, 0.68}) bar(out, run, s * (outer + 0.05), y, y + 0.1, 0.022, WOOD);
    } else if (stone) { const double i0 = s * outer, i1 = s * (outer + 0.28);
      wall(out, run, i0, top, 0.92, RUSTIC, -s); wall(out, run, i1, top, 0.92, RUSTIC, s); const double c0 = s * (outer - 0.04), c1 = s * (outer + 0.34); strip(out, run, jsMin(c0, c1), jsMax(c0, c1), 1.02, RUSTIC); wall(out, run, c0, 0.92, 1.02, RUSTIC, -s); wall(out, run, c1, 0.92, 1.02, RUSTIC, s);
      for (const Frame& p : {run[0], run.back()}) { const double d = &p == &run[0] ? 1 : 1; (void)d; const V3 v = on(p, s * (outer + 0.17), 0); pier(out, v[0], v[2], p.y - 0.5, p.y + 1.12, 0.24, 0.24, std::atan2(p.nx, p.nz), RUSTIC); }
    } else if (steel) { const double o = s * (outer + 0.05); bar(out, run, o, RAIL_H, RAIL_H + 0.06, 0.035, PAINT); bar(out, run, o, 0.14, 0.18, 0.02, PAINT);
      const int n = std::max(1, (int)std::lround(len / BAY)); for (int i = 0; i <= n; i++) { const Frame p = frameAt(f, r0 + len * i / n); const V3 v = on(p, o, 0); pier(out, v[0], v[2], p.y - 0.4, p.y + RAIL_H + 0.06, 0.04, 0.04, std::atan2(p.nx, p.nz), PAINT);
        if (i < n) { const Frame q = frameAt(f, r0 + len * (i + 1) / n); const bool up = i % 2; ribSeg(out, on(p, o + s * 0.05, up ? 0.0 : RAIL_H), on(q, o + s * 0.05, up ? RAIL_H : 0.0), 0.035, PAINT); } }
      if (L <= PICKETS_TO) for (double d = PICKET / 2; d < len; d += PICKET) { const Frame p = frameAt(f, r0 + d), a = frameAt(f, r0 + d - 0.008), b = frameAt(f, r0 + d + 0.008); (void)p; for (int k : {-1, 1}) wall(out, {a, b}, o, 0.16, RAIL_H, PAINT, k); }
    } else { const double prof[4][2] = {{0.06, 0.12}, {0.06, 1.75}, {-0.2, 2.3}, {-0.62, 2.62}};
      bar(out, run, s * (outer + 0.08), top, 0.2, 0.08, CAST); bar(out, run, s * (outer - 0.06), 0.96, 1.01, 0.022, STEEL_POST());
      const Rgb pc = STEEL_POST(); posts(CAGE_BAY, [&](const Frame& p) { for (int k = 1; k < 4; k++) ribSeg(out, on(p, s * (outer + prof[k - 1][0]), prof[k - 1][1]), on(p, s * (outer + prof[k][0]), prof[k][1]), 0.035, pc); });
      for (size_t i = 1; i < run.size(); i++) for (int k = 1; k < 4; k++) for (int w : {-1, 1}) { const Frame &p = run[i - 1], &q = run[i]; const double o0 = s * (outer + prof[k - 1][0]), o1 = s * (outer + prof[k][0]), y0 = prof[k - 1][1], y1 = prof[k][1];
        Quad g = {{on(p, o0, y0), on(q, o0, y0), on(q, o1, y1), on(p, o1, y1)}}; std::array<V2, 4> uv{V2{p.s, y0}, V2{q.s, y0}, V2{q.s, y1}, V2{p.s, y1}}; if (w < 0) { std::reverse(g.begin(), g.end()); std::reverse(uv.begin(), uv.end()); } out.quad(g, {p.nx * w, 0, p.nz * w}, uv, MESH, 23.0 / 64); }
    }
  }
  ends(out, f0, outer, 0, ground, beside, wood ? WOOD : stone ? RUSTIC : CAST, wood ? POSTS : 0, e.paint);
}
}  // namespace footb
}  // namespace br
}  // namespace geo
