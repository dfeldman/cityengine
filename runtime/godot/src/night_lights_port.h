// night_lights_port.h — PORT-ONLY (owner's list G5): geo/night_lights.hpp in the game: fairy lights in trees, garlands over pedestrian streets, path lights. Called on the tile worker after the plants (ride_port.cpp).
// Parts of a tile: `nl:far` (tree glows and lenses, night), `nl:bulbs` and `nl:wires` in cells (near only), `nl:stands` (lamp bodies), `nl:pools` (far light on the ground); near light: the lamp book under "nl:<tile>".
#pragma once
#include <chrono>
#include <set>
#include "ground_port.h"
#include "lamp_port.h"
#include "veg_port.h"
#include "green_feet.hpp"
#include "landmarks/models.hpp"
#include "night_lights.hpp"
#include "places/night_lights.hpp"
namespace nlp {
namespace nl = geo::nightlights;
TUNE(int, CELLS, 4); TUNE(double, BULBS_FAR, 90); TUNE(double, WIRES_FAR, 55); TUNE(double, STANDS_FAR, 130); TUNE(double, WIRE_R, 0.0025); TUNE(double, MOON_FAR, 95); TUNE(double, POOL_GAIN, 0.7);   // cells a side of a tile; drawn to so many m
/** a path light's body, foot at 0, lens towards +z of its yaw: French: a slim dark green post with a ring lens under a cap; American: a bronze stem with a wide hood; and a small spot */
inline geo::MeshBuilder body(int kind) {
  using geo::prism; geo::MeshBuilder m; const geo::Rgb green{0.045, 0.085, 0.06}, bronze{0.10, 0.075, 0.05}, black{0.03, 0.03, 0.032}, lens{1.0, 0.84, 0.58}; const double B = geo::FIXED, E = geo::EMIT;
  if (kind == nl::FR_BOLLARD) { prism(m, 0, 0, -0.1, 0.05, 0.075, 8, green, B); prism(m, 0, 0, 0.05, 0.56, 0.05, 8, green, B); prism(m, 0, 0, 0.56, 0.67, 0.046, 8, lens, E); prism(m, 0, 0, 0.67, 0.71, 0.066, 8, green, B, 0.03); }
  else if (kind == nl::US_HOOD) { prism(m, 0, 0, -0.1, 0.45, 0.018, 6, bronze, B); prism(m, 0, 0, 0.45, 0.50, 0.035, 6, lens, E); prism(m, 0, 0, 0.50, 0.57, 0.13, 10, bronze, B, 0.025); }
  else if (kind == nl::POLE) { prism(m, 0, 0, -0.1, 0.03, 0.13, 10, black, B); prism(m, 0, 0, 0.03, nl::TERRACE_POLE + 0.03, 0.02, 6, black, B); }
  else if (kind == nl::MAST_FR || kind == nl::MAST_US) {   // a fluted post on a stepped foot, a lantern with a cap (French, dark green) or an acorn globe (American, black)
    const bool fr = kind == nl::MAST_FR; const geo::Rgb c = fr ? green : black; const double H = nl::MAST_HIGH; prism(m, 0, 0, -0.15, 0.12, 0.17, 8, c, B); prism(m, 0, 0, 0.12, 0.75, 0.10, 8, c, B, 0.07); prism(m, 0, 0, 0.75, 0.82, 0.095, 8, c, B); prism(m, 0, 0, 0.82, H - 0.30, 0.05, 8, c, B, 0.036); prism(m, 0, 0, H - 0.30, H - 0.22, 0.11, 8, c, B, 0.13);
    if (fr) { prism(m, 0, 0, H - 0.22, H + 0.20, 0.12, 6, lens, E, 0.19); prism(m, 0, 0, H + 0.20, H + 0.38, 0.22, 6, c, B, 0.05); prism(m, 0, 0, H + 0.38, H + 0.50, 0.025, 6, c, B); }
    else { prism(m, 0, 0, H - 0.22, H + 0.02, 0.12, 10, lens, E, 0.19); prism(m, 0, 0, H + 0.02, H + 0.26, 0.19, 10, lens, E, 0.07); prism(m, 0, 0, H + 0.26, H + 0.36, 0.06, 8, c, B, 0.01); }
  }
  else { prism(m, 0, 0, -0.1, 0.06, 0.03, 6, black, B); prism(m, 0, 0, 0.06, 0.20, 0.05, 8, black, B, 0.07); prism(m, 0, 0, 0.20, 0.205, 0.06, 8, lens, E); }
  return m;
}
inline void append(geo::MeshBuilder& o, const geo::MeshBuilder& t, double x, double y, double z, double yaw) {
  const uint32_t at = (uint32_t)(o.positions.size() / 3); const double s = std::sin(yaw), c = std::cos(yaw);
  for (size_t i = 0; i + 2 < t.positions.size(); i += 3) { const double *p = &t.positions[i], *n = &t.normals[i]; o.positions.insert(o.positions.end(), {x + p[0] * c + p[2] * s, y + p[1], z - p[0] * s + p[2] * c}); o.normals.insert(o.normals.end(), {n[0] * c + n[2] * s, n[1], n[2] * c - n[0] * s}); }
  o.colors.insert(o.colors.end(), t.colors.begin(), t.colors.end()); o.uvs.insert(o.uvs.end(), t.uvs.begin(), t.uvs.end()); for (uint32_t i : t.indices) o.indices.push_back(at + i);
}
/** a straight piece of wire in the layout of geo/wires.hpp */
inline void wire(geo::MeshBuilder& o, const std::array<double, 6>& w) {
  const double dx = w[3] - w[0], dy = w[4] - w[1], dz = w[5] - w[2], l = std::sqrt(dx * dx + dy * dy + dz * dz); if (l < 1e-4) return; const uint32_t q = (uint32_t)(o.positions.size() / 3);
  for (int e = 0; e < 2; e++) for (double s : {-1.0, 1.0}) { o.positions.insert(o.positions.end(), {w[e * 3], w[e * 3 + 1], w[e * 3 + 2]}); o.normals.insert(o.normals.end(), {dx / l, dy / l, dz / l}); o.uvs.insert(o.uvs.end(), {s, (double)WIRE_R}); o.colors.insert(o.colors.end(), {0.03, 0.045, 0.03, 1}); }
  o.indices.insert(o.indices.end(), {q, q + 1, q + 2, q + 1, q + 3, q + 2});
}
inline void add(gp::TileGround& out, const std::string& name, const char* mat, const std::string& tag, const geo::MeshBuilder& b, bool colour, double r1) {
  if (b.indices.empty()) return; gp::Part p; p.name = name; p.mat = mat; p.tag = tag; p.pri = 0; p.r1 = (float)r1; p.d = gp::pack(b, colour); p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; p.mesh = gp::toMesh(p.d, false); p.d = gp::PackedMesh(); out.parts.push_back(std::move(p));
}
inline void tile(gp::TileGround& out, geo::City& city, const geo::CityData& cd, const vp::VegTile& veg, const geo::TileData& td, const std::string& key, int tx, int tz, double T) {
  static const bool off = std::getenv("GP_NOEXTRAS") != nullptr; if (off || !nl::LIGHTS_ON || !gq::cfg().nightLights) return; const auto t0 = std::chrono::steady_clock::now(); const bool dark = lamps::wanted() > 0;
  nl::In I; I.ringLens = city.profile->light.pathLight == "ring-lens"; I.pathWarmth = city.profile->light.pathWarmth; I.x0 = tx * T; I.z0 = tz * T; I.T = T; I.areas = td.areas; for (const auto& f : out.terraceFronts) I.fronts.push_back({f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], (int)f[8]});
  const auto& lit = city.profile->places<geo::places::NightLights>(); I.streets = lit.streets;
  if (cd.proj) for (const auto& p : lit.places) { const auto c = cd.proj->toLocal(p.at); if (std::fabs(c.x - I.x0 - T / 2) < T / 2 + p.radius + 10 && std::fabs(c.z - I.z0 - T / 2) < T / 2 + p.radius + 10) I.always.push_back({c.x, c.z, p.radius}); }
  if (!I.always.empty()) if (const auto* G = geo::gardenPlantOf(city)) if (const auto it = G->pieces.find(geo::City::key(tx, tz)); it != G->pieces.end()) for (const auto& p : it->second) if (p.y0 > 0) I.rows.push_back({p.a.x, p.a.z, p.b.x, p.b.z, p.w, p.y0, p.post});
  std::vector<const geo::Flat*> rings; std::set<double> once;
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const geo::TileData* q = cd.tileAt(geo::tileKeyStr(tx + i, tz + j))) {
    for (const auto& e : q->edges) if (once.insert(e.id).second) I.edges.push_back(e); I.pois.insert(I.pois.end(), q->pois.begin(), q->pois.end());
    for (const auto& b : q->buildings) { if (b.minHeight.value_or(0) >= 1.5 || b.ring.size() < 6) continue; double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (size_t k = 0; k + 1 < b.ring.size(); k += 2) { x0 = std::min(x0, b.ring[k]); x1 = std::max(x1, b.ring[k]); z0 = std::min(z0, b.ring[k + 1]); z1 = std::max(z1, b.ring[k + 1]); }
      if (x1 < I.x0 - 15 || x0 > I.x0 + T + 15 || z1 < I.z0 - 15 || z0 > I.z0 + T + 15) continue; rings.push_back(&b.ring); for (size_t n = b.ring.size() / 2, a = 0, c = n - 1; a < n; c = a++) I.walls.push_back({{b.ring[2 * c], b.ring[2 * c + 1]}, {b.ring[2 * a], b.ring[2 * a + 1]}}); }
  }
  if (const auto L = geo::feet::lanes()) { std::set<std::array<float, 4>> seen; for (int q = (int)std::floor((I.x0 - 5) / 25); q <= (int)std::floor((I.x0 + T + 5) / 25); q++) for (int r = (int)std::floor((I.z0 - 5) / 25); r <= (int)std::floor((I.z0 + T + 5) / 25); r++) L->in(q, r, [&](const geo::feet::Lanes::S& s) {
    if (seen.insert({s.ax, s.az, s.bx, s.bz}).second) I.ridden.push_back({{{s.ax, s.az}, {s.bx, s.bz}}, std::max(0.6, (double)s.half), 0}); }); }
  size_t plan0 = 0; std::map<std::pair<long, long>, size_t> spot;
  {   // the trees exactly as drawn: the middle level's copies (veg_port.h VegTile), each with its model's own height and width
    std::map<std::pair<long, long>, const geo::veg::Planting*> plan; const auto ps = geo::veg::unpackPlantings(td.plantings, nullptr); plan0 = ps.size(); for (const auto& p : ps) plan[{std::lround(p.x * 5), std::lround(p.z * 5)}] = &p;
    for (const vp::Group& g : veg.groups) { if (g.tier != 1 || g.kind > 1 || g.mesh.is_null()) continue; const godot::AABB b = g.mesh->get_aabb(); const float* a = g.buf.ptr();
      using Bands = std::array<std::array<float, 10>, 8>; Bands band{}; {   // the crown's outline in the model, on each of eight sides: 85 of 100 vertices of a height are within it
        static std::mutex mu; static std::map<const void*, Bands> known; std::lock_guard<std::mutex> lk(mu); const auto it = known.find(g.mesh.ptr());
        if (it != known.end()) band = it->second; else { vp::Outlines& o = vp::outlines(); std::lock_guard<std::mutex> l2(o.mu); std::vector<float> at[8][10]; const double top = b.position.y + b.size.y;
          if (const auto q = o.of.find(g.mesh.ptr()); q != o.of.end() && top > 0) for (const auto& v : q->second) at[((int)std::lround(v[2] / (2 * M_PI) * 8) + 8) % 8][std::clamp((int)(v[0] / top * 10), 0, 9)].push_back(v[1]);
          for (int s = 0; s < 8; s++) for (int k = 0; k < 10; k++) if (auto& w = at[s][k]; w.size() > 3) { auto e = w.begin() + (long)(w.size() * 0.85); std::nth_element(w.begin(), e, w.end()); band[s][k] = *e; } known[g.mesh.ptr()] = band; } }
      for (int i = 0; i < g.n; i++, a += 12) { const double k = std::sqrt((double)a[0] * a[0] + a[4] * a[4] + a[8] * a[8]), ky = std::sqrt((double)a[1] * a[1] + a[5] * a[5] + a[9] * a[9]); geo::veg::Planting p; p.x = a[3] + g.ox; p.z = a[11] + g.oz; p.ground = a[7]; p.height = (b.position.y + b.size.y) * ky; p.spin = std::atan2((double)a[2], (double)a[0]);
        const auto it = plan.find({std::lround(p.x * 5), std::lround(p.z * 5)}); p.park = it != plan.end() && it->second->park; nl::Shape s; s.r = (b.size.x + b.size.z) / 4 * k; s.palm = g.kind == 1; for (int d = 0; d < 8; d++) for (int q = 0; q < 10; q++) s.band[d][q] = (float)(band[d][q] * k);
        const auto [was, fresh] = spot.insert({{std::lround(p.x * 20), std::lround(p.z * 20)}, I.trees.size()}); if (fresh) { I.trees.push_back(p); I.shapes.push_back(s); continue; }   // (bark and leaves can be two groups: one tree)
        nl::Shape& w = I.shapes[was->second]; w.r = std::max(w.r, s.r); I.trees[was->second].height = std::max(I.trees[was->second].height, p.height); for (int d = 0; d < 8; d++) for (int q = 0; q < 10; q++) w.band[d][q] = std::max(w.band[d][q], s.band[d][q]); } }
  }
  I.ground = [&](double x, double z) { return city.terrain->heightAt(x, z); }; I.solid = [&](double x, double z) { if (city.waterLevelAt(x, z)) return true; for (const auto* r : rings) if (nl::inRing(*r, x, z)) return true; return false; };
  // the drawn ground, highest point of each half metre: paving and turf lie over the terrain, and the moonlit paths must not be cut by them
  constexpr double GC = 0.5; const int gn = (int)std::ceil(T / GC); std::vector<float> high; const auto raster = [&]() {
    high.assign((size_t)gn * gn, -1e9f); for (const gp::Part& p : out.parts) { bool is = false; for (const char* q : {"areas:", "road:", "flatroad:", "trail:", "walks:"}) is |= p.name.rfind(q, 0) == 0; if (!is || p.special || p.mm.is_valid()) continue;
      const godot::Vector3* v = p.d.P.ptr(); const int32_t* X = p.d.I.ptr(); const int64_t nv = p.d.P.size(); for (int64_t i = 0; i + 2 < p.d.I.size(); i += 3) { if (X[i] >= nv || X[i + 1] >= nv || X[i + 2] >= nv) continue; const godot::Vector3 &a = v[X[i]], &b = v[X[i + 1]], &c = v[X[i + 2]];
        const double det = (double)(b.x - a.x) * (c.z - a.z) - (double)(c.x - a.x) * (b.z - a.z); if (std::fabs(det) < 1e-6) continue; const int i0 = std::max(0, (int)std::floor((std::min({a.x, b.x, c.x}) - I.x0) / GC)), i1 = std::min(gn - 1, (int)std::floor((std::max({a.x, b.x, c.x}) - I.x0) / GC)), j0 = std::max(0, (int)std::floor((std::min({a.z, b.z, c.z}) - I.z0) / GC)), j1 = std::min(gn - 1, (int)std::floor((std::max({a.z, b.z, c.z}) - I.z0) / GC));
        for (int j = j0; j <= j1; j++) for (int q = i0; q <= i1; q++) { const double x = I.x0 + (q + 0.5) * GC - a.x, z = I.z0 + (j + 0.5) * GC - a.z, s = (x * (c.z - a.z) - (c.x - a.x) * z) / det, t = ((b.x - a.x) * z - x * (b.z - a.z)) / det; if (s < -0.02 || t < -0.02 || s + t > 1.02) continue; float& h = high[(size_t)j * gn + q]; h = std::max(h, (float)(a.y + s * (b.y - a.y) + t * (c.y - a.y))); } } } };
  I.top = [&](double x, double z) { if (high.empty()) raster(); const double g = I.ground(x, z); double m = -1e9; const int q = (int)std::floor((x - I.x0) / GC), j = (int)std::floor((z - I.z0) / GC); for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { const int X = std::clamp(q + a, 0, gn - 1), Z = std::clamp(j + b, 0, gn - 1); const double h = high[(size_t)Z * gn + X]; if (h < g + 1.2) m = std::max(m, h); } return m; };
  if (!dark) I.top = nullptr;
  const nl::Out o = nl::tile(I);
  if (std::getenv("GP_NLDEBUG") && !I.always.empty()) { int in_ = 0, tall = 0; double cr = 0; for (size_t i = 0; i < I.trees.size(); i++) for (const auto& r : I.always) if (std::hypot(I.trees[i].x - r.x, I.trees[i].z - r.z) < r.r) { in_++; tall += I.trees[i].height >= nl::TREE_LEAST; cr = std::max(cr, I.shapes[i].r); } std::fprintf(stderr, "NLNAMED %s trees %d tall %d widest %.1f, plantings %zu, lit %d\n", key.c_str(), in_, tall, cr, plan0, o.trees); }
  const int C = std::max(1, std::min(8, (int)CELLS)); std::vector<geo::MeshBuilder> bulbs((size_t)C * C), wires((size_t)C * C); geo::MeshBuilder stands; const auto cell = [&](double x, double z) { const auto f = [&](double v) { return std::clamp((int)std::floor(v / T * C), 0, C - 1); }; return (size_t)f(z - I.z0) * C + f(x - I.x0); };
  const double diag = T / C * 0.71;
  for (size_t v = 0; v + 3 < o.bulbs.positions.size() / 3; v += 4) { geo::MeshBuilder& b = bulbs[cell(o.bulbs.positions[v * 3], o.bulbs.positions[v * 3 + 2])]; const uint32_t at = (uint32_t)(b.positions.size() / 3); b.positions.insert(b.positions.end(), &o.bulbs.positions[v * 3], &o.bulbs.positions[v * 3] + 12); b.colors.insert(b.colors.end(), &o.bulbs.colors[v * 4], &o.bulbs.colors[v * 4] + 16); b.uvs.insert(b.uvs.end(), &o.bulbs.uvs[v * 2], &o.bulbs.uvs[v * 2] + 8); b.indices.insert(b.indices.end(), {at, at + 1, at + 2, at, at + 2, at + 3}); }
  for (const auto& w : o.wires) wire(wires[cell(w[0], w[2])], w);
  const geo::MeshBuilder kinds[6] = {body(0), body(1), body(2), body(3), body(4), body(5)}; for (const auto& s : o.stands) append(stands, kinds[s.kind], s.x, s.y, s.z, s.yaw);
  const std::string tag = dark ? "glow" : "day"; long tris = (long)stands.indices.size() / 3;
  for (size_t i = 0; i < bulbs.size(); i++) { const std::string at = key + ":" + std::to_string(i); add(out, "nl:bulbs:" + at, "nightBulb", tag, bulbs[i], false, (dark ? BULBS_FAR : WIRES_FAR) + diag); add(out, "nl:wires:" + at, "wires", "", wires[i], true, WIRES_FAR + diag); tris += (long)(bulbs[i].indices.size() + wires[i].indices.size()) / 3; }
  add(out, "nl:stands:" + key, "cartoonStatic", "solid", stands, true, STANDS_FAR + T * 0.71);
  if (dark) {
    add(out, "nl:far:" + key, "nightBulb", tag, o.far, false, 0); geo::MeshBuilder g = geo::lampGlowMesh(o.lamps, [&](double x, double z) { return std::max(I.ground(x, z), I.top(x, z) - 0.12); }); std::vector<uint32_t> pools; for (size_t i = 0; i + 2 < g.indices.size(); i += 3) if (g.colors[g.indices[i] * 4 + 3] <= 0) pools.insert(pools.end(), {g.indices[i], g.indices[i + 1], g.indices[i + 2]});   // (without the street lamps' big halo)
    g.indices = std::move(pools); for (size_t v = 0; v + 3 < g.colors.size(); v += 4) if (g.colors[v + 3] <= 0) { for (int c = 0; c < 3; c++) g.colors[v + c] *= POOL_GAIN; g.colors[v + 3] = -0.25; }   // (-0.25: they come nearer than a street lamp's, lamp-glow.gdshaderinc)
    if (!o.moon.indices.empty()) { add(out, "nl:moon:" + key, "pathMoon", "", o.moon, false, MOON_FAR + T * 0.71); if (!out.parts.empty()) out.parts.back().pri = -1; tris += (long)o.moon.indices.size() / 3; }
    add(out, "nl:pools:" + key, "lampGlow", "glow", g, false, 0); tris += (long)(o.far.indices.size() + g.indices.size()) / 3;
    std::vector<geo::LampAt> at; for (const auto& L : o.lamps) at.push_back({(float)L.x, (float)(city.terrain->heightAt(L.x, L.z) + L.h), (float)L.z, (float)L.warm.value_or(0), (float)L.part}); geo::LampBook& b = geo::lampBook(); std::lock_guard<std::mutex> lk(b.mu); b.tiles["nl:" + key] = std::move(at); b.version++;
  }
  if (std::getenv("GP_NLDEBUG") && cd.proj) {   // cameras: one of each kind, along its way (tools/ml1-live.py shot "ll=… bearing=…")
    const auto say = [&](const char* n, int count, double x, double z, double yaw) { const auto g = cd.proj->toLatLon({x, z}); std::fprintf(stderr, "NLAT %s %03d %.6f,%.6f %.0f\n", n, count, g.lat, g.lon, std::fmod(yaw * 180 / M_PI + 720, 360)); };
    if (o.trees) for (const auto& L : o.lamps) if (L.r.value_or(0) == 3.0) { say("tree", o.trees, L.x, L.z, 0.5); break; }
    if (o.garlands && o.wires.size() > 6) { const auto& w = o.wires[o.wires.size() - 6]; say("garland", o.garlands, w[0], w[2], std::atan2(w[3] - w[0], w[5] - w[2]) + M_PI / 2); }
    if (o.terraces) for (const auto& L : o.lamps) if (L.r.value_or(0) == 3.2) { const nl::Front* f = &I.fronts[0]; for (const auto& q : I.fronts) if (std::hypot(q.x - L.x, q.z - L.z) < std::hypot(f->x - L.x, f->z - L.z)) f = &q; say("terrace", o.terraces, L.x, L.z, std::atan2(f->ux, f->uz)); break; }
    if (o.paths) { const nl::Stand* s = nullptr; for (const auto& q : o.stands) if (q.kind < nl::SPOT && (!s || std::hypot(q.x - I.x0 - T / 2, q.z - I.z0 - T / 2) < std::hypot(s->x - I.x0 - T / 2, s->z - I.z0 - T / 2))) s = &q; if (s) say("path", o.paths, s->x + 1.5 * std::sin(s->yaw), s->z + 1.5 * std::cos(s->yaw), s->yaw + M_PI / 2); }
  }
  if (std::getenv("GP_NLDEBUG")) std::fprintf(stderr, "NLIGHTS %s: %d trees, %d garlands, %d terraces, %d path, %d spots, %ld bulbs, %ld tris, %.1f ms\n", key.c_str(), o.trees, o.garlands, o.terraces, o.paths, o.spots, o.nBulbs, tris, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
}
/** the switch while the game runs (quality.h nightLights): parts that stand are shown or hidden; tiles built while it is off have none */
inline void sw() {
  static bool was = true; const bool on = gq::cfg().nightLights; if (on == was) return; was = on; { geo::LampBook& b = geo::lampBook(); std::lock_guard<std::mutex> lk(b.mu); b.version++; }
  if (auto* st = godot::Object::cast_to<godot::SceneTree>(godot::Engine::get_singleton()->get_main_loop())) st->call_group("night_lights", "set_visible", on);
}
}  // namespace nlp
