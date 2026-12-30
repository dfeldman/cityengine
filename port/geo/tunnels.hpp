// tunnels.hpp — port of src/render/tunnels.ts (street tunnels: tube, mouths, portals built from bore edges; camera-driven visibility). Line by line, `// tunnels.ts:<line>`.
// GEOMETRY (Tunnels::rebuild: sectionFor, bore, darkEnd, portals, genericPortal) and VISIBILITY (update, contains, inFront, occluders flag, hides, headroom) are separate
// below; no Babylon objects: a Babylon mesh's isEnabled() is a bool here. The mesh kinds ('unlit' / 'face') and group are the TS ones; materials are the shell's job.
// Not ported: the SF styles' portal builders (render/landmarks/sf/tunnels.ts): `TunnelStyle::portal` is the hook; with it empty the generic portal is built.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"
#include "terrain.hpp"
#include "tile.hpp"

namespace geo {
namespace tunnels {

using Rgb = std::array<double, 3>;
using Pt = XZ;

// tunnels.ts:36
TUNE(double, TUN_GROUND_RING, 4); TUNE(double, TUN_ABOVE_GROUND, 0.3);
TUNE(int, OCCLUDED_GROUP, 3);
constexpr Rgb ROAD{0.24, 0.24, 0.25}, PAINT{0.95, 0.8, 0.2}, KERB{0.55, 0.54, 0.51}, RAIL{0.35, 0.33, 0.3}, LID{0.3, 0.29, 0.27}, LAMP{1, 0.96, 0.82},
  CONCRETE{0.66, 0.64, 0.6}, RING{0.74, 0.72, 0.67}, DARK{0.02, 0.02, 0.025};
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
TUNE(double, ENTRY, 16); TUNE(double, ENTRY_SEEN, 120); TUNE(double, PORTAL_SEEN, 250); TUNE(double, MOUTH_ROOF, 12); TUNE(double, BAND, 1.0); TUNE(double, TALLEST, 4); TUNE(double, WING, 7); TUNE(double, LID_RISE, 1.2); TUNE(double, LID_SLAB, 0.5);
constexpr double SPLAY = (35 * M_PI) / 180;

struct PortalContext {
  char facing = 'n';
  double half = 0;
  std::function<std::optional<double>(double)> opening;
  double crown = 0;
  std::function<double(double)> over;
  std::function<double(double, double)> ground;
  bool wing[2] = {true, true};   // (port) at x < 0, x > 0: none where another tube's mouth is beside this one, it would stand across that road
};
struct PortalParts { std::optional<MeshBuilder> face, mass; };

// tunnels.ts:76 (every field optional)
struct TunnelStyle {
  std::string vault;                    // '' | 'segmental' | 'round'
  std::optional<double> spring, crown, twin;
  std::optional<Rgb> wall, vaultColour;
  std::optional<double> wallTop;
  std::string lamps, walks;             // '' | 'crown'/'springs' ; '' | 'both'/'catwalk'
  std::function<std::optional<PortalParts>(const PortalContext&)> portal;
};

struct Floor { double a, b, y; Rgb col; bool paint; };
struct Kerb { double o, lo, hi; int facing; };
struct Surf { std::array<double, 2> a, b; Rgb col; };
struct Lamp { double o, y, w; std::array<double, 2> facing; };
struct Rail { double o, y; };
struct Vault { double a, b, c, r, spring, rise; double f(double o) const { const double q = (o - c) / r; return spring + rise * std::sqrt(jsMax(0, 1 - q * q)); } };

// tunnels.ts:126
struct Section {
  std::vector<Floor> floors; std::vector<Kerb> kerbs; std::vector<Surf> surface; std::vector<Lamp> lamps; std::vector<Rail> rails;
  std::vector<Vault> tops;
  double crown = 0, half = 0;
  // the opening's top at o (null where solid)
  std::optional<double> top(double o) const {
    for (const Vault& t : tops) if (o >= t.a - 1e-6 && o <= t.b + 1e-6) return t.f(jsMax(t.a + 1e-3, jsMin(t.b - 1e-3, o)));
    return std::nullopt;
  }
};

// tunnels.ts:593
/** the head room a way needs: a rider's own, or a street's with its buses */
TUNE(double, CLEAR_BIKE, 3.2); TUNE(double, CLEAR_CARS, 4.5); TUNE(double, CLEAR_SIDE, 2.6);   // (SIDE: at the wall)
TUNE(double, COVER, 0.8); TUNE(double, TOP_SLOPE, 0.12); TUNE(double, MOUTH_LEN, 6);   // m of slab and earth between the vault and the surface above; how fast the vault may sink along the way; from the mouth in, the vault keeps the portal's height
TUNE(double, SEEP, 0);   // 1: puddles that never dry on the floors, and wheels that splash in them (wet-seep.gdshaderinc, splash_port.h); 0: dry
inline double leastClear(const PackedEdge& e) { return e.kind == "cycleway" || e.kind == "path" || e.kind == "track" ? CLEAR_BIKE : CLEAR_CARS; }

inline Section sectionFor(const TunnelStyle& style, double road, double walk) {
  const std::string vault = style.vault.empty() ? "segmental" : style.vault;
  const double twin = style.twin ? *style.twin : 0;
  const double half = road + walk;
  const Rgb wallCol = style.wall ? *style.wall : Rgb{0.86, 0.8, 0.6};
  const Rgb vaultCol = style.vaultColour ? *style.vaultColour : Rgb{0.8, 0.77, 0.68};
  const double wallTop = style.wallTop ? *style.wallTop : 2.2;
  Section S;
  std::vector<std::array<double, 2>> bores;
  if (twin > 0) bores = {{-half, -twin / 2}, {twin / 2, half}}; else bores = {{-half, half}};
  double crown = 0;
  for (const auto& ab : bores) {
    const double a = ab[0], b = ab[1];
    const double c = (a + b) / 2;
    const double r = (b - a) / 2;
    const double spring = style.spring ? *style.spring : (vault == "round" ? 1.2 : 1.6);
    const double peak = style.crown ? *style.crown : (vault == "round" ? spring + r : 6.0);
    const double rise = peak - spring;
    const Vault V{a, b, c, r, spring, rise};
    S.tops.push_back(V);
    crown = jsMax(crown, peak);
    const double floorY = walk > 0 && style.walks != "catwalk" ? 0.3 : 0;
    const int segs = 16;
    std::vector<std::array<double, 2>> pts;
    pts.push_back({a, floorY});
    for (int k = 0; k <= segs; k++) {
      const double o = a + ((b - a) * k) / segs;
      pts.push_back({o, k == 0 || k == segs ? spring : V.f(o)});
    }
    pts.push_back({b, floorY});
    for (size_t k = 1; k < pts.size(); k++) {
      const double h0 = pts[k - 1][1], h1 = pts[k][1];
      const double mid = (h0 + h1) / 2;
      const double up = jsMax(0, jsMin(1, (mid - wallTop) / jsMax(0.5, peak - wallTop)));
      const double shade = 1 - 0.35 * up;
      const Rgb col = mid < wallTop ? wallCol : Rgb{vaultCol[0] * shade, vaultCol[1] * shade, vaultCol[2] * shade};
      S.surface.push_back({pts[k - 1], pts[k], col});
    }
    if (style.walks == "catwalk") {
      const double cw = 0.9;
      const double outer = a == -half ? a : b;
      const double inner = outer == a ? a + cw : b - cw;
      S.floors.push_back({jsMin(outer, inner), jsMax(outer, inner), 0.8, KERB, false});
      S.kerbs.push_back({inner, 0, 0.8, outer == a ? 1 : -1});
      S.rails.push_back({inner - (outer == a ? 0.05 : -0.05), 0.8});
      S.floors.push_back({outer == a ? inner : a, outer == a ? b : inner, 0, ROAD, false});
      S.lamps.push_back({c, peak - 0.04, 0.18, {0, -1}});
    } else {
      const double w = walk > 0 ? jsMin(walk, (b - a) / 4) : 0;
      if (w > 0) {
        S.floors.push_back({a, a + w, 0.3, KERB, false}); S.floors.push_back({b - w, b, 0.3, KERB, false});
        S.kerbs.push_back({a + w, 0, 0.3, 1}); S.kerbs.push_back({b - w, 0, 0.3, -1});
        S.rails.push_back({a + w - 0.1, 0.3}); S.rails.push_back({b - w + 0.1, 0.3});
      }
      S.floors.push_back({a + w, b - w, 0, ROAD, twin == 0});
      if (style.lamps == "crown") S.lamps.push_back({c, peak - 0.04, 0.2, {0, -1}});
      else for (int side : {-1, 1}) S.lamps.push_back({c + side * (r - 0.03), spring - 0.3, 0.16, {(double)-side, 0}});
    }
  }
  if (twin > 0) {
    S.surface.push_back({{-twin / 2, 0}, {-twin / 2, S.tops[0].f(-twin / 2)}, wallCol});
    S.surface.push_back({{twin / 2, S.tops[1].f(twin / 2)}, {twin / 2, 0}, wallCol});
  }
  S.crown = crown; S.half = half;
  return S;
}

// tunnels.ts:681 the generic portal
inline MeshBuilder genericPortal(const PortalContext& c) {
  MeshBuilder out;
  const V3 face{0, 0, 1};
  double over = -INFINITY;
  for (double x = -c.half; x <= c.half; x += 1) over = jsMax(over, c.over(x));
  const double top = jsMax(c.crown + BAND, jsMin(c.crown + TALLEST, over));
  const double edge = c.half + 0.8;
  const double step = 0.4;
  for (double x = -edge; x < edge - 1e-6; x += step) {
    const double x1 = x + step;
    const double lo0 = std::fabs(x) < c.half ? c.opening(x).value_or(0) : 0;
    const double lo1 = std::fabs(x1) < c.half ? c.opening(x1).value_or(0) : 0;
    const double b0 = std::fabs(x) < c.half && !c.opening(x) ? 0 : lo0;
    const double b1 = std::fabs(x1) < c.half && !c.opening(x1) ? 0 : lo1;
    out.quad({{{x, b0, 0}, {x1, b1, 0}, {x1, top, 0}, {x, top, 0}}}, face, UV, CONCRETE, 0);
  }
  for (double x = -c.half; x < c.half - 1e-6; x += step) {
    const double x1 = jsMin(c.half, x + step);
    const auto t0 = c.opening(x);
    const auto t1 = c.opening(x1);
    if (!t0 || !t1) continue;
    out.quad({{{x, *t0, 0.15}, {x1, *t1, 0.15}, {x1, *t1 + 0.45, 0.15}, {x, *t0 + 0.45, 0.15}}}, face, UV, RING, 0);
  }
  for (int side : {-1, 1}) {
    if (!c.wing[side > 0]) continue;
    const double ux = side * jsCos(SPLAY);
    const double uz = -jsSin(SPLAY);
    const V3 nrm{side * jsSin(SPLAY), 0, jsCos(SPLAY)};
    const int n = 7;
    for (int k = 0; k < n; k++) {
      const double t0 = (WING * k) / n;
      const double t1 = (WING * (k + 1)) / n;
      const Pt a{side * edge + ux * t0, uz * t0};
      const Pt b{side * edge + ux * t1, uz * t1};
      auto ht = [&](const Pt& q, double t) {
        const double g = c.ground(q.x, q.z);
        const double f = t / WING;
        return jsMax(0.6, jsMin(top, top * (1 - f) + g * f));
      };
      out.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, ht(b, t1), b.z}, {a.x, ht(a, t0), a.z}}}, nrm, UV, CONCRETE, 0);
    }
  }
  return out;
}

// tunnels.ts:738
inline double interp(const std::vector<double>& cum, const std::vector<double>& ys, double d) {
  size_t i = 1;
  while (i < cum.size() - 1 && cum[i] < d) i++;
  const double t = jsMax(0, jsMin(1, (d - cum[i - 1]) / jsOr1(cum[i] - cum[i - 1])));
  return ys[i - 1] + (ys[i] - ys[i - 1]) * t;
}
// tunnels.ts:745
inline Pt along(const std::vector<Pt>& line, const std::vector<double>& cum, double d) {
  size_t i = 1;
  while (i < line.size() - 1 && cum[i] < d) i++;
  const double t = jsMax(0, jsMin(1, (d - cum[i - 1]) / jsOr1(cum[i] - cum[i - 1])));
  return {line[i - 1].x + (line[i].x - line[i - 1].x) * t, line[i - 1].z + (line[i].z - line[i - 1].z) * t};
}
struct Nearest { double along, off; };
// tunnels.ts:752
inline Nearest nearest(const std::vector<Pt>& line, const std::vector<double>& cum, const Pt& q) {
  Nearest best{0, INFINITY};
  for (size_t i = 1; i < line.size(); i++) {
    const Pt& a = line[i - 1];
    const double dx = line[i].x - a.x, dz = line[i].z - a.z;
    const double l2 = (dx * dx + dz * dz) == 0 ? 1e-9 : dx * dx + dz * dz;
    const double t = jsMax(0, jsMin(1, ((q.x - a.x) * dx + (q.z - a.z) * dz) / l2));
    const double off = jsHypot({a.x + dx * t - q.x, a.z + dz * t - q.z});
    if (off < best.off) best = {cum[i - 1] + (cum[i] - cum[i - 1]) * t, off};
  }
  return best;
}

inline std::vector<double> cumOf(const std::vector<Pt>& line) {
  std::vector<double> c{0}; for (size_t i = 1; i < line.size(); i++) c.push_back(c.back() + jsHypot({line[i].x - line[i - 1].x, line[i].z - line[i - 1].z}));
  return c;
}
struct Mouth {
  Pt p{0, 0}; double fx = 0, fz = 0, y = 0;
  MeshBuilder entry, portal;
  bool portalEnabled = true, portalFirst = false, shown = false, entryEnabled = false;  // Mesh.isEnabled() of portal / entry; portal.metadata.first
};
struct Tunnel {
  std::string name; std::set<double> edges; std::vector<Pt> line; std::vector<double> ys, cum; Section section;
  std::vector<double> tops;   // every TOP_STEP metres: how high the vault stands over the floor, as a share of its section's crown; empty: 1
  MeshBuilder tube; std::optional<MeshBuilder> mass; std::vector<Mouth> mouths; bool inside = false, tubeEnabled = false;
};
struct Cam { double x, y, z; };

struct Tunnels {
  Terrain* terrain = nullptr;
  std::map<std::string, TunnelStyle> styles;
  // (Map insertion order: ids in the order first added)
  std::vector<PackedEdge> bores; std::set<double> boreIds;
  std::vector<Tunnel> tunnels;
  bool dirty = false, occludersOff = false;
  bool fit = false;   // the vault keeps under the surface above it (false: as the TS drew it, for the goldens)
  std::map<double, size_t> edgeTunnel;  // edge id → index into tunnels

  Tunnels(Terrain* t, std::map<std::string, TunnelStyle> s = {}) : terrain(t), styles(std::move(s)) {}

  // tunnels.ts:183
  void add(const std::vector<PackedEdge>& edges) {
    for (const PackedEdge& e : edges) if (e.bore && !boreIds.count(e.id)) { boreIds.insert(e.id); bores.push_back(e); dirty = true; }
  }
  /** a tile's ground is there now: the tubes under it are fitted again */
  void groundCame(double x0, double z0, double x1, double z1) {
    if (fit) for (const Tunnel& t : tunnels) for (const Pt& p : t.line) if (p.x > x0 - 20 && p.x < x1 + 20 && p.z > z0 - 20 && p.z < z1 + 20) { dirty = true; return; }
  }
  static constexpr double TOP_STEP = 2;
  static double topAt(const std::vector<double>& tops, double d) {
    if (tops.empty()) return 1;
    const double u = jsMax(0, jsMin((double)tops.size() - 1, d / TOP_STEP)); const size_t i = (size_t)u, j = std::min(i + 1, tops.size() - 1);
    return tops[i] + (tops[j] - tops[i]) * (u - i);
  }
  /** the free height under the surface above, at every step along the tube: the lowest across its width; 1e9 where the ground is no lid (a mouth, a cut) */
  std::vector<double> room(const std::vector<Pt>& line, const std::vector<double>& ys, const std::vector<double>& cum, double half, double least) const {
    std::vector<double> out; const double L = cum.back();
    for (size_t i = 0; i * TOP_STEP < L + TOP_STEP; i++) {
      const double d = jsMin(L, i * TOP_STEP); const Pt p = along(line, cum, d), a = along(line, cum, jsMax(0, d - 1)), b = along(line, cum, jsMin(L, d + 1));
      const double l = jsOr1(jsHypot({b.x - a.x, b.z - a.z})), nx = -(b.z - a.z) / l, nz = (b.x - a.x) / l, y = interp(cum, ys, d); double low = 1e9; bool lid = false;
      for (double o : {-1.0, -0.5, 0.0, 0.5, 1.0}) { const double h = terrain->heightAt(p.x + nx * o * half, p.z + nz * o * half) - y - COVER; low = jsMin(low, h); lid |= h >= least - COVER; }
      out.push_back(lid ? jsMax(low, least) : 1e9);
    }
    return out;
  }

  // tunnels.ts:188
  bool hides(double edgeId) const {
    auto it = edgeTunnel.find(edgeId);
    return it != edgeTunnel.end() && !tunnels[it->second].inside;
  }
  // tunnels.ts:198 (null → nullopt)
  std::optional<double> headroom(double x, double z, double behind) const {
    for (const Tunnel& t : tunnels) {
      const Nearest n = nearest(t.line, t.cum, {x, z});
      const double L = t.cum.back();
      if (n.off > t.section.half || n.along < -behind || n.along > L + behind) continue;
      double top;
      if (auto a = t.section.top(0)) top = *a; else if (auto b = t.section.top(t.section.half / 2)) top = *b; else top = t.section.crown;
      return jsMin(t.section.crown, top + 0.4);
    }
    return std::nullopt;
  }
  bool cameraInside() const { for (const Tunnel& t : tunnels) if (t.inside) return true; return false; }

  // tunnels.ts:220 every frame
  void update(const Cam& camera) {
    if (dirty) { dirty = false; rebuild(); }
    occludersOff = cameraInside();   // (tunnels.ts:253 `occluders`: the flag; the ground-occluder meshes it switches belong to the renderer)
    for (Tunnel& t : tunnels) {
      const bool inside = contains(t, camera);
      if (inside != t.inside) { t.inside = inside; t.tubeEnabled = inside; }
      for (Mouth& m : t.mouths) {
        const bool near = jsHypot({camera.x - m.p.x, camera.z - m.p.z}) < PORTAL_SEEN;
        if (near != m.portalEnabled) m.portalEnabled = near;
        m.portalFirst = (camera.x - m.p.x) * m.fx + (camera.z - m.p.z) * m.fz > 0;
        const bool show = !inside && inFront(m, t.section.half, camera);
        if (show != m.shown) { m.shown = show; m.entryEnabled = show; }
      }
    }
  }

  // tunnels.ts:277
  bool contains(const Tunnel& t, const Cam& c) {
    const Nearest n = nearest(t.line, t.cum, {c.x, c.z});
    if (n.along <= 1.5 || n.along >= t.cum.back() - 1.5 || n.off > t.section.half) return false;
    const double y = interp(t.cum, t.ys, n.along);
    if (!(c.y > y - 1 && c.y < y + t.section.crown - 0.3)) return false;
    if (TUN_GROUND_RING > 0) {
      double g = terrain->heightAt(c.x, c.z);
      for (int i = 0; i < 8; i++) { const double a = i * M_PI / 4; g = jsMax(g, terrain->heightAt(c.x + jsCos(a) * TUN_GROUND_RING, c.z + jsSin(a) * TUN_GROUND_RING)); }
      if (c.y > g + TUN_ABOVE_GROUND) return false;
    }
    return true;
  }

  // tunnels.ts:729
  static bool inFront(const Mouth& m, double half, const Cam& c) {
    const double dx = c.x - m.p.x, dz = c.z - m.p.z;
    const double ahead = dx * m.fx + dz * m.fz;
    if (ahead < 0.5 || ahead > ENTRY_SEEN) return false;
    const double side = std::fabs(dx * -m.fz + dz * m.fx);
    return side < half + ahead * 1.5 && c.y < m.y + 40;
  }

  // tunnels.ts:294 GEOMETRY
  void rebuild() {
    tunnels.clear(); edgeTunnel.clear();
    std::vector<const PackedEdge*> roads;
    for (const PackedEdge& e : bores) if (!e.foot) roads.push_back(&e);
    std::map<double, std::vector<const PackedEdge*>> byNode;
    for (const PackedEdge* e : roads) for (double n : {e->a, e->b}) byNode[n].push_back(e);
    std::set<double> seen;
    for (const PackedEdge* start : roads) {
      if (seen.count(start->id)) continue;
      std::vector<const PackedEdge*> chain;
      std::vector<const PackedEdge*> todo{start};
      seen.insert(start->id);
      while (!todo.empty()) {
        const PackedEdge* e = todo.back(); todo.pop_back();
        chain.push_back(e);
        for (double n : {e->a, e->b}) { auto it = byNode.find(n); if (it != byNode.end()) for (const PackedEdge* o : it->second) if (!seen.count(o->id)) { seen.insert(o->id); todo.push_back(o); } }
      }
      std::vector<double> nodeOrder; std::map<double, int> count;
      for (const PackedEdge* e : chain) for (double n : {e->a, e->b}) { if (!count.count(n)) nodeOrder.push_back(n); count[n]++; }
      std::vector<double> ends;
      for (double n : nodeOrder) if (count[n] == 1) ends.push_back(n);
      if (ends.size() != 2) continue;
      std::vector<Pt> line; std::vector<double> ys;
      double node = ends[0];
      std::set<double> used;
      for (size_t guard = 0; guard < chain.size(); guard++) {
        const PackedEdge* e = nullptr;
        for (const PackedEdge* c : chain) if (!used.count(c->id) && (c->a == node || c->b == node)) { e = c; break; }
        if (!e) break;
        used.insert(e->id);
        const bool rev = e->b == node;
        std::vector<Pt> p = unpackPoints(e->points);
        std::vector<double> h;
        if (e->heights) h = *e->heights; else for (const Pt& q : p) h.push_back(terrain->heightAt(q.x, q.z));
        if (rev) { std::reverse(p.begin(), p.end()); std::reverse(h.begin(), h.end()); }
        const size_t skip = line.empty() ? 0 : 1;
        for (size_t k = skip; k < p.size(); k++) line.push_back(p[k]);
        for (size_t k = skip; k < h.size(); k++) ys.push_back(h[k]);
        node = rev ? e->a : e->b;
      }
      if (used.size() != chain.size()) continue;
      std::vector<double> cum{0};
      for (size_t i = 1; i < line.size(); i++) cum.push_back(cum[i - 1] + jsHypot({line[i].x - line[i - 1].x, line[i].z - line[i - 1].z}));
      const double L = cum.back();
      std::string name;
      for (const PackedEdge* e : chain) if (e->name && !e->name->empty()) { name = *e->name; break; }
      // (a LID tunnel's low style: PackedEdge has no `lid` in a v3 tile (adapt.ts never sets it), so only the named / generic styles apply)
      const std::string layerKey = name + "#" + jsNumberToString(chain[0]->layer.value_or(0));
      TunnelStyle style;
      if (auto s = styles.find(layerKey); s != styles.end()) style = s->second;
      else if (auto s2 = styles.find(name); s2 != styles.end()) style = s2->second;
      double road = -INFINITY, walkM = -INFINITY;
      for (const PackedEdge* e : chain) { road = jsMax(road, e->width); walkM = jsMax(walkM, e->walk); }
      road /= 2;
      const double walk = jsMin(1.8, walkM);
      std::vector<double> tops;
      if (fit) {   // (port) a generic tunnel is as high as most of its lid allows; one with a style keeps its height and sinks only where the lid is low
        double least = 0; for (const PackedEdge* e : chain) least = jsMax(least, leastClear(*e));
        const std::vector<double> free = room(line, ys, cum, road + walk, least);
        if (!style.crown && style.vault != "round") {
          std::vector<double> s; for (double f : free) if (f < 1e8) s.push_back(f);
          std::sort(s.begin(), s.end()); style.crown = s.empty() ? least : jsMax(least, jsMin(6.0, s[s.size() / 4]));
        }
        if (!style.spring) style.spring = jsMin(*style.crown - 0.4, CLEAR_SIDE);
        const double crown = sectionFor(style, road, walk).crown;
        for (double f : free) tops.push_back(jsMin(1, f / crown));
        const double most = TOP_SLOPE * TOP_STEP / crown;
        for (size_t i = 1; i < tops.size(); i++) tops[i] = jsMin(tops[i], tops[i - 1] + most);
        for (size_t i = tops.size() - 1; i-- > 0;) tops[i] = jsMin(tops[i], tops[i + 1] + most);
        const size_t n = tops.size(), m = (size_t)(MOUTH_LEN / TOP_STEP);   // the portal's face is as high as the section: the vault comes down to its lid behind it
        for (size_t i = 0; i <= m && i < n; i++) { const double k = 1 - (double)i / (m + 1); tops[i] += (1 - tops[i]) * k; tops[n - 1 - i] += (1 - tops[n - 1 - i]) * k; }
      }
      const Section section = sectionFor(style, road, walk);
      Tunnel t;
      t.name = name; t.line = line; t.ys = ys; t.cum = cum; t.section = section; t.tops = tops; t.inside = false;
      for (const PackedEdge* e : chain) t.edges.insert(e->id);
      bore(t.tube, section, line, ys, cum, 0, L, [](double) { return 1.0; }, tops);
      std::vector<MeshBuilder> faces; MeshBuilder mass;
      portals(style, section, line, ys, faces, mass);
      if (!mass.indices.empty()) t.mass = std::move(mass);
      t.tubeEnabled = false;
      for (int end = 0; end < 2; end++) {
        const size_t i = end == 0 ? 0 : line.size() - 1;
        const size_t j = end == 0 ? 1 : line.size() - 2;
        const double l = jsOr1(jsHypot({line[i].x - line[j].x, line[i].z - line[j].z}));
        const double fx = (line[i].x - line[j].x) / l;
        const double fz = (line[i].z - line[j].z) / l;
        MeshBuilder entry;
        const double from = end == 0 ? 0 : jsMax(0, L - ENTRY);
        const double to = end == 0 ? jsMin(L, ENTRY) : L;
        auto depth = [&](double d) { return end == 0 ? d : L - d; };
        bore(entry, section, line, ys, cum, from, to, [&](double d) { return jsMax(0.1, 1 - 0.88 * (depth(d) / ENTRY)); }, tops);
        darkEnd(entry, section, line, ys, cum, end == 0 ? to : from, end == 0 ? 1 : -1);
        Mouth m;
        m.p = line[i]; m.fx = fx; m.fz = fz; m.y = ys[i];
        m.portal = std::move(faces[end]); m.entry = std::move(entry);
        t.mouths.push_back(std::move(m));
      }
      tunnels.push_back(std::move(t));
      Tunnel& tt = tunnels.back();
      const size_t ti = tunnels.size() - 1;
      for (double id : tt.edges) edgeTunnel[id] = ti;
      for (const PackedEdge& f : bores) {
        if (!f.foot) continue;
        const std::vector<Pt> p = unpackPoints(f.points);
        bool every = true;
        for (const Pt& q : p) if (!(nearest(line, cum, q).off < section.half + 4)) { every = false; break; }
        if (every) edgeTunnel[f.id] = ti;
      }
    }
  }

  struct Frame { Pt p; double y, nx, nz, fx, fz, k = 1; };   // k: the vault's height here, as a share of the section's

  // tunnels.ts:386
  static void bore(MeshBuilder& out, const Section& s, const std::vector<Pt>& line, const std::vector<double>& ys, const std::vector<double>& cum, double from, double to,
                   const std::function<double(double)>& shade, const std::vector<double>& tops = {}) {
    const double L = cum.back();
    const int n = (int)jsMax(1, std::ceil((to - from) / 2));
    auto at = [&](double d) {
      const Pt p = along(line, cum, d);
      const Pt q = along(line, cum, jsMin(L, d + 0.5));
      const Pt r = along(line, cum, jsMax(0, d - 0.5));
      const double l = jsOr1(jsHypot({q.x - r.x, q.z - r.z}));
      const double fx = (q.x - r.x) / l;
      const double fz = (q.z - r.z) / l;
      return Frame{p, interp(cum, ys, d), -fz, fx, fx, fz, topAt(tops, d)};
    };
    auto w = [](const Frame& a, double o, double h) { return V3{a.p.x + a.nx * o, a.y + h, a.p.z + a.nz * o}; };
    auto tint = [](const Rgb& c, double k) { return V3{c[0] * k, c[1] * k, c[2] * k}; };
    for (int k = 0; k < n; k++) {
      const double d0 = from + ((to - from) * k) / n;
      const double d1 = from + ((to - from) * (k + 1)) / n;
      const Frame s0 = at(d0), s1 = at(d1);
      const double sh = shade((d0 + d1) / 2);
      for (const Floor& f : s.floors) {
        out.quad({{w(s0, f.a, f.y), w(s0, f.b, f.y), w(s1, f.b, f.y), w(s1, f.a, f.y)}}, {0, 1, 0}, UV, tint(f.col, sh), 0);
        if (f.paint) {
          const double c = (f.a + f.b) / 2;
          for (double o : {c - 0.12, c + 0.12})
            out.quad({{w(s0, o - 0.05, f.y + 0.02), w(s0, o + 0.05, f.y + 0.02), w(s1, o + 0.05, f.y + 0.02), w(s1, o - 0.05, f.y + 0.02)}}, {0, 1, 0}, UV, tint(PAINT, sh), 0);
        }
      }
      for (const Kerb& kb : s.kerbs)
        out.quad({{w(s0, kb.o, kb.lo), w(s1, kb.o, kb.lo), w(s1, kb.o, kb.hi), w(s0, kb.o, kb.hi)}}, {s0.nx * kb.facing, 0, s0.nz * kb.facing}, UV, tint(KERB, sh), 0);
      for (const Surf& sg : s.surface) {
        const double oa = sg.a[0], ha = sg.a[1], ob = sg.b[0], hb = sg.b[1];
        const double dx = ob - oa, dy = hb - ha;
        const double l = jsOr1(jsHypot({dx, dy}));
        const double no = dy / l;
        const double ny = -dx / l;
        out.quad({{w(s0, oa, ha * s0.k), w(s0, ob, hb * s0.k), w(s1, ob, hb * s1.k), w(s1, oa, ha * s1.k)}}, {s0.nx * no, ny, s0.nz * no}, UV, tint(sg.col, sh), 0);
      }
      {
        const double y0 = s.crown * s0.k + (tops.empty() ? 0.6 : COVER * 0.6), y1 = s.crown * s1.k + (tops.empty() ? 0.6 : COVER * 0.6);
        const double o = s.half + 0.5;
        out.quad({{w(s0, -o, y0), w(s1, -o, y1), w(s1, o, y1), w(s0, o, y0)}}, {0, -1, 0}, UV, tint(LID, sh), 0);
        double f = INFINITY;
        for (const Floor& q : s.floors) f = jsMin(f, q.y);
        f -= 0.3;
        out.quad({{w(s0, -o, f), w(s0, o, f), w(s1, o, f), w(s1, -o, f)}}, {0, 1, 0}, UV, tint(ROAD, sh), 0);
      }
      for (const Rail& r : s.rails) {
        out.quad({{w(s0, r.o, r.y + 0.95), w(s1, r.o, r.y + 0.95), w(s1, r.o, r.y + 1.02), w(s0, r.o, r.y + 1.02)}}, {s0.nx, 0, s0.nz}, UV, tint(RAIL, sh), 0);
        out.quad({{w(s0, r.o, r.y + 0.95), w(s1, r.o, r.y + 0.95), w(s1, r.o, r.y + 1.02), w(s0, r.o, r.y + 1.02)}}, {-s0.nx, 0, -s0.nz}, UV, tint(RAIL, sh), 0);
        auto post = [&](const Frame& a) {
          for (int side : {-1, 1}) {
            const V3 w0 = w(a, r.o - 0.03, r.y), w1 = w(a, r.o - 0.03, r.y + 0.95);
            out.quad({{w0, {w0[0] + a.fx * 0.06, r.y + a.y, w0[2] + a.fz * 0.06}, {w1[0] + a.fx * 0.06, r.y + a.y + 0.95, w1[2] + a.fz * 0.06}, w1}},
                     {a.nx * side, 0, a.nz * side}, UV, tint(RAIL, sh), 0);
          }
        };
        post(s0);
      }
      if (std::floor(d0 / 6) != std::floor(d1 / 6) || k == 0) {
        for (const Lamp& lp : s.lamps) {
          const double lo = lp.facing[0], ly = lp.facing[1];
          const double ax = lp.w * std::fabs(ly);
          const double ay = lp.w * std::fabs(lo);
          out.quad({{w(s0, lp.o - ax, lp.y * s0.k - ay), w(s0, lp.o + ax, lp.y * s0.k + ay), w(s1, lp.o + ax, lp.y * s1.k + ay), w(s1, lp.o - ax, lp.y * s1.k - ay)}},
                   {s0.nx * lo, ly, s0.nz * lo}, UV, sh < 0.5 ? tint(LAMP, 0.5 + sh) : V3{LAMP[0], LAMP[1], LAMP[2]}, 0);
        }
      }
    }
  }

  // tunnels.ts:469
  static void darkEnd(MeshBuilder& out, const Section& s, const std::vector<Pt>& line, const std::vector<double>& ys, const std::vector<double>& cum, double d, int dir) {
    const Pt p = along(line, cum, d);
    const Pt q = along(line, cum, jsMax(0, jsMin(cum.back(), d + 0.5 * dir)));
    const double l = jsOr1(jsHypot({q.x - p.x, q.z - p.z}));
    const double bx = -(q.x - p.x) / l;
    const double bz = -(q.z - p.z) / l;
    const double nx = -bz * -dir;
    const double nz = bx * -dir;
    const double y = interp(cum, ys, d);
    const int segs = 32;
    for (int k = 0; k < segs; k++) {
      const double o0 = -s.half + (2 * s.half * k) / segs;
      const double o1 = -s.half + (2 * s.half * (k + 1)) / segs;
      const auto t0 = s.top(o0);
      const auto t1 = s.top(o1);
      if (!t0 || !t1) continue;
      auto w = [&](double o, double h) { return V3{p.x + nx * o, y + h, p.z + nz * o}; };
      out.quad({{w(o0, 0), w(o1, 0), w(o1, *t1), w(o0, *t0)}}, {bx, 0, bz}, UV, DARK, 0);
    }
  }

  // tunnels.ts:491
  void portals(const TunnelStyle& style, const Section& s, const std::vector<Pt>& line, const std::vector<double>& ys, std::vector<MeshBuilder>& faces, MeshBuilder& mass) {
    for (int end = 0; end < 2; end++) {
      faces.emplace_back();
      MeshBuilder& face = faces.back();
      const size_t i = end == 0 ? 0 : line.size() - 1;
      const size_t j = end == 0 ? 1 : line.size() - 2;
      const Pt p = line[i];
      const double y = ys[i];
      const double l = jsOr1(jsHypot({p.x - line[j].x, p.z - line[j].z}));
      const double fx = (p.x - line[j].x) / l;
      const double fz = (p.z - line[j].z) / l;
      const double rx = -fz, rz = fx;
      auto toWorld = [&](double a, double b, double c) { return V3{p.x + rx * a + fx * c, y + b, p.z + rz * a + fz * c}; };
      PortalContext ctx;
      ctx.facing = std::fabs(fx) > std::fabs(fz) ? (fx > 0 ? 'e' : 'w') : (fz > 0 ? 'n' : 's');
      ctx.half = s.half; ctx.crown = s.crown;
      ctx.opening = [&s](double x) { return s.top(x); };
      Terrain* terr = terrain;
      ctx.over = [=](double x) { return terr->heightAt(p.x + rx * x - fx * 4, p.z + rz * x - fz * 4) - y; };
      ctx.ground = [=](double x, double z) { return terr->heightAt(p.x + rx * x + fx * z, p.z + rz * x + fz * z) - y; };
      if (fit) for (const PackedEdge& e : bores) {
        const std::vector<Pt> q = unpackPoints(e.points); if (e.foot || q.size() < 2) continue;
        if (nearest(line, cumOf(line), q[q.size() / 2]).off < 0.5) continue;   // (a piece of this tube)
        for (const Pt& m : {q.front(), q.back()}) {
          const double side = (m.x - p.x) * rx + (m.z - p.z) * rz, ahead = (m.x - p.x) * fx + (m.z - p.z) * fz;
          if (std::fabs(ahead) < 2 * WING && std::fabs(side) > 0.5 && std::fabs(side) < s.half + WING + e.width / 2) ctx.wing[side > 0] = false;
        }
      }
      PortalParts own;
      if (style.portal) { auto o = style.portal(ctx); if (o) own = std::move(*o); else own.face = genericPortal(ctx); }
      else own.face = genericPortal(ctx);
      auto put = [&](const std::optional<MeshBuilder>& src, MeshBuilder& dst) {
        if (!src) return;
        const uint32_t base = (uint32_t)(dst.positions.size() / 3);
        for (size_t k = 0; k < src->positions.size(); k += 3) {
          const V3 wv = toWorld(src->positions[k], src->positions[k + 1], src->positions[k + 2]);
          dst.positions.insert(dst.positions.end(), {wv[0], wv[1], wv[2]});
          const double nx = src->normals[k], ny = src->normals[k + 1], nz = src->normals[k + 2];
          dst.normals.insert(dst.normals.end(), {rx * nx + fx * nz, ny, rz * nx + fz * nz});
        }
        dst.uvs.insert(dst.uvs.end(), src->uvs.begin(), src->uvs.end());
        dst.colors.insert(dst.colors.end(), src->colors.begin(), src->colors.end());
        for (size_t k = 0; k < src->indices.size(); k += 3) dst.indices.insert(dst.indices.end(), {base + src->indices[k], base + src->indices[k + 2], base + src->indices[k + 1]});
      };
      put(own.face, face);
      {
        MeshBuilder roof;
        const double hw = s.half + 0.7;
        const double yy = s.crown + 0.7;
        const double back = -MOUTH_ROOF;
        const Rgb col{0.5, 0.5, 0.48};
        roof.quad({{{-hw, yy, back}, {hw, yy, back}, {hw, yy, 0}, {-hw, yy, 0}}}, {0, 1, 0}, UV, col, 0);
        for (int sx : {-1, 1}) roof.quad({{{sx * hw, 0, back}, {sx * hw, 0, 0}, {sx * hw, yy, 0}, {sx * hw, yy, back}}}, {(double)sx, 0, 0}, UV, col, 0);
        put(roof, face);
      }
      put(own.mass, mass);
    }
  }
};

}  // namespace tunnels
}  // namespace geo
