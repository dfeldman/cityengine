// bridge_structures.hpp — port of src/render/bridge-structures.ts (+ city/bridge-axis.ts, render/rail-overbridge.ts): the Seine's bridges as structures,
// one `bridges:<tile>` mesh per tile, each outline built whole by the tile its centre is in. Line-by-line, `// bridge-structures.ts:<line>`; same names as the TS.
// Not ported: render/bridge-rouelle.ts (Pont Rouelle; in no mini).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "bridge_masks.hpp"
#include "bridge_styles_json.hpp"
#include "city_state.hpp"
#include "js_trig.hpp"
#include "layers.hpp"
#include "mesh_builder.hpp"
#include "quays.hpp"

namespace geo {
namespace bridges {

using Rgb = std::array<double, 3>;
using quays::Water;
TUNE(double, FIXED, 0); TUNE(double, EMIT, 0.5);
inline const std::array<V2, 4> UV = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};

// bridge-structures.ts:46
TUNE(bool, PYLON_GROUPS, false);
TUNE(double, PYLON_END_LAMPS_OFF, 17);

struct StructureStyle {
  std::string kind;  // 'stone' | 'iron' | 'girder'
  std::optional<double> arches, span, rise;
  std::string shape, cutwater, parapet, lamps;  // '' = absent
  std::optional<Rgb> stone, iron;
  bool ironConcrete = false;  // `style.iron === CONCRETE` (identity)
  std::optional<double> ribs;
  bool bastions = false, mascarons = false, medallions = false, niches = false;
  std::optional<std::array<double, 2>> pylons;  // height, width
  bool gilt = false, timber = false;
  std::optional<std::array<double, 2>> metroDeck;  // height, width
  std::optional<double> metroArch;                 // shift
  std::optional<std::vector<double>> wetSpans, spans, pierAt;
  std::optional<double> width, depth, pier;
  bool figures = false, horsemen = false, nymphs = false, freewayDeck = false;
  // a stone arcade by the bridge's own measurements (each opening, the piers, centred `shift` m off the middle, springing over the river)
  struct Arcade { std::vector<double> spans; double pier, shift, spring, crown; };
  std::optional<Arcade> arcade;
  std::optional<double> cutwaterTop, capTop;   // cutwater faces / cap, as shares of the arch's rise over the springing
  bool pilasters = false, hydroScale = false;
};

inline StructureStyle styleFromJson(const Json& j) {
  StructureStyle s;
  auto num = [&](const char* k) -> std::optional<double> { const Json* v = j.find(k); if (v && v->type == Json::Num) return v->n; return std::nullopt; };
  auto str = [&](const char* k) -> std::string { const Json* v = j.find(k); return v && v->type == Json::Str ? v->s : ""; };
  auto flag = [&](const char* k) { const Json* v = j.find(k); return v && v->type == Json::Bool && v->b; };
  auto rgb = [&](const char* k) -> std::optional<Rgb> { const Json* v = j.find(k); if (v && v->type == Json::Arr) return Rgb{v->a[0].n, v->a[1].n, v->a[2].n}; return std::nullopt; };
  auto vec = [&](const char* k) -> std::optional<std::vector<double>> { const Json* v = j.find(k); if (!v || v->type != Json::Arr) return std::nullopt; std::vector<double> o; for (const Json& e : v->a) o.push_back(e.n); return o; };
  s.kind = str("kind"); s.arches = num("arches"); s.span = num("span"); s.rise = num("rise");
  s.shape = str("shape"); s.cutwater = str("cutwater"); s.parapet = str("parapet"); s.lamps = str("lamps");
  s.stone = rgb("stone"); s.iron = rgb("iron"); s.ironConcrete = flag("ironConcrete"); s.ribs = num("ribs");
  s.bastions = flag("bastions"); s.mascarons = flag("mascarons"); s.medallions = flag("medallions"); s.niches = flag("niches");
  if (const Json* p = j.find("pylons"); p && p->type == Json::Obj) s.pylons = std::array<double, 2>{(*p)["height"].n, (*p)["width"].n};
  s.gilt = flag("gilt"); s.timber = flag("timber");
  if (const Json* p = j.find("metroDeck"); p && p->type == Json::Obj) s.metroDeck = std::array<double, 2>{(*p)["height"].n, (*p)["width"].n};
  if (const Json* p = j.find("metroArch"); p && p->type == Json::Obj) s.metroArch = (*p)["shift"].n;
  s.wetSpans = vec("wetSpans"); s.spans = vec("spans"); s.pierAt = vec("pierAt");
  s.width = num("width"); s.depth = num("depth"); s.pier = num("pier");
  if (const Json* p = j.find("arcade"); p && p->type == Json::Obj) { StructureStyle::Arcade A{{}, (*p)["pier"].n, (*p)["shift"].n, (*p)["spring"].n, (*p)["crown"].n}; for (const Json& e : (*p)["spans"].a) A.spans.push_back(e.n); s.arcade = std::move(A); }
  s.cutwaterTop = num("cutwaterTop"); s.capTop = num("capTop"); s.pilasters = flag("pilasters"); s.hydroScale = flag("hydroScale");
  s.figures = flag("figures"); s.horsemen = flag("horsemen"); s.nymphs = flag("nymphs"); s.freewayDeck = flag("freewayDeck");
  return s;
}

inline const std::vector<std::pair<std::string, StructureStyle>>& parisBridges() {
  static const std::vector<std::pair<std::string, StructureStyle>> t = [] {
    std::vector<std::pair<std::string, StructureStyle>> v;
    const Json j = Json::parse(PARIS_BRIDGES_JSON);
    for (const auto& kv : j.o) v.push_back({kv.first, styleFromJson(kv.second)});
    for (auto& kv : v) {   // (port: what the generated table does not know. The statues are models, public/landmarks/paris-statues*.json, and the piers stand under them)
      if (kv.first == "Pont Mirabeau") { kv.second.figures = false; kv.second.wetSpans = std::vector<double>{5, 97.8, 17.2}; }   // two river piers, from the IGN 2018 aerial
      if (kv.first == "Pont de l'Alma") { kv.second.figures = false; kv.second.pierAt = std::vector<double>{0.216}; }            // the one pier is the Zouave's
    }
    return v;
  }();
  return t;
}
using Styles = std::vector<std::pair<std::string, StructureStyle>>;
inline const StructureStyle* findStyle(const Styles& st, const std::string& name) {
  for (const auto& kv : st) if (kv.first == name) return &kv.second;
  return nullptr;
}

constexpr Rgb LIMESTONE{0.82, 0.78, 0.69}, IRON_GREEN{0.2, 0.26, 0.23}, GOLD{0.86, 0.68, 0.28}, BRONZE{0.27, 0.3, 0.26}, CONCRETE{0.62, 0.61, 0.58}, STEEL{0.38, 0.41, 0.42};
constexpr double BANK_PIER = 2.5, DRY_CLEAR = 2.6, BANK_PIER_OUT = 5;
// bridge-structures.ts:~310 METRO_ARCH
TUNE(double, MA_length, 15); TUNE(double, MA_span, 9.2); TUNE(double, MA_spring, 3.4); /* a flattened arch (photographs: about 9 m clear, crown 6.5 m), so that the four stone reliefs have their spandrels */ TUNE(double, MA_rise, 3.1); TUNE(double, MA_half, 4.5); /* half its depth across the bridge: over the tracks' own deck (METRO::outer), which ran in front of its faces at the viaduct's 3.75 */ TUNE(double, MA_passW, 4.4); TUNE(double, MA_passH, 3.4); TUNE(double, MA_attic, 2.2); TUNE(double, MA_atticT, 0.5); TUNE(double, MA_cornice, 0.35); TUNE(double, MA_crest0, 3); TUNE(double, MA_crest1, 1.8); TUNE(double, MA_ring, 0.9); TUNE(double, MA_proud, 0.12);
TUNE(double, BR_WAY_CLEAR, 2.2); TUNE(double, BR_WAY_PAD, 0.5); TUNE(double, BR_WAY_HEAD, 2.4);
inline StructureStyle mkDefault(const char* kind, const char* parapet, const char* lamps, std::optional<Rgb> iron) { StructureStyle s; s.kind = kind; s.parapet = parapet; s.lamps = lamps; s.iron = iron; return s; }
inline StructureStyle DEFAULT_OVER_WATER() { StructureStyle s; s.kind = "stone"; s.span = 28; s.rise = 0.55; s.shape = "segment"; s.cutwater = "round"; s.parapet = "stone"; s.lamps = "lantern"; return s; }
inline StructureStyle DEFAULT_OVER_LAND() { return mkDefault("girder", "stone", "none", Rgb{0.66, 0.62, 0.55}); }
inline StructureStyle FOOT_OVER_LAND() { StructureStyle s = mkDefault("girder", "iron", "none", Rgb{0.24, 0.29, 0.27}); s.depth = 1.1; return s; }
inline StructureStyle STEEL_OVER_WATER() { return mkDefault("girder", "iron", "none", Rgb{0.55, 0.57, 0.58}); }
inline const std::set<std::string>& RAIL_ARCHES() { static const std::set<std::string> s = {"Viaduc d'Austerlitz", "Pont Rouelle"}; return s; }
TUNE(double, DECK_MEDIAN, 3); TUNE(double, DECK_MEAN, 0); TUNE(double, DECK_LOW_TOL, 1.2);
TUNE(bool, OUTLINE_CAP, false);
TUNE(double, LID_SLAB_T, 0.5); TUNE(double, LID_TOP_SINK, 0.06);
TUNE(bool, LID_TOP_GROUND, true);
TUNE(double, LID_PARAPET, 1.0); TUNE(double, LID_PARAPET_T, 0.3);
constexpr Rgb LID_CONCRETE{0.5, 0.49, 0.47}, LID_SOFFIT{0.36, 0.36, 0.35}, LID_TOP{0.312, 0.312, 0.29};
constexpr Rgb DECK_TOP{0.33, 0.33, 0.31};
constexpr double ALONG_WAYS_DEG = 25, ALONG_ROAD_WEIGHT = 2, ALONG_PAD = 3;

// ---- city/bridge-axis.ts: Axis, axisOf, straightOutline, inOutline, freewayKind come from city_state.hpp (J0) ----
// bridge-axis.ts:53
inline Axis axisAlong(const Axis& ax, const std::vector<std::pair<XZ, XZ>>& ways) {
  double along = 0, across = 0;
  for (const auto& w : ways) {
    const double dx = w.second.x - w.first.x, dz = w.second.z - w.first.z;
    along += std::fabs(dx * ax.ux + dz * ax.uz);
    across += std::fabs(dx * -ax.uz + dz * ax.ux);
  }
  if (across <= along) return ax;
  const double vx = -ax.uz, vz = ax.ux;
  return Axis{{ax.o.x + ax.ux * ax.L / 2 - vx * ax.half, ax.o.z + ax.uz * ax.L / 2 - vz * ax.half}, vx, vz, ax.half * 2, ax.L / 2};
}

// ---- small helpers shared with render/rail-overbridge.ts ----
inline bool insideP(const std::vector<XZ>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  return o;
}
inline const StructureStyle* styleFor(const PackedBridge& b, const Styles& styles) {
  if (!b.name) return nullptr;
  if (b.name->empty()) return nullptr;
  if (const StructureStyle* s = findStyle(styles, *b.name)) return s;
  std::string n = *b.name;
  const size_t p = n.find(" - ");
  if (p != std::string::npos) n = n.substr(0, p);
  return findStyle(styles, n);
}

// ---- quad / block / member / figure / disc / lamp (bridge-structures.ts:1255-1406) ----
inline void blockAt(MeshBuilder& out, const XZ& p, double y0, double y1, double a, double c, double ux, double uz, const Rgb& col, double tag = FIXED) {
  const double vx = -uz, vz = ux;
  auto k = [&](double sa, double sc, double y) -> V3 { return {p.x + ux * a * sa + vx * c * sc, y, p.z + uz * a * sa + vz * c * sc}; };
  struct F { std::array<V3, 4> q; V3 n; };
  const F faces[5] = {
    {{k(-1, 1, y0), k(1, 1, y0), k(1, 1, y1), k(-1, 1, y1)}, {vx, 0, vz}},
    {{k(1, -1, y0), k(-1, -1, y0), k(-1, -1, y1), k(1, -1, y1)}, {-vx, 0, -vz}},
    {{k(1, 1, y0), k(1, -1, y0), k(1, -1, y1), k(1, 1, y1)}, {ux, 0, uz}},
    {{k(-1, -1, y0), k(-1, 1, y0), k(-1, 1, y1), k(-1, -1, y1)}, {-ux, 0, -uz}},
    {{k(-1, -1, y1), k(-1, 1, y1), k(1, 1, y1), k(1, -1, y1)}, {0, 1, 0}},
  };
  for (const F& f : faces) out.quad(f.q, f.n, UV, col, tag);
}

inline void baluster(MeshBuilder& out, const XZ& p, double y0, double y1, double ux, double uz, const Rgb& col) {
  const double h = y1 - y0;
  blockAt(out, p, y0, y0 + h * 0.15, 0.08, 0.08, ux, uz, col);
  blockAt(out, p, y0 + h * 0.15, y0 + h * 0.8, 0.065, 0.065, ux, uz, col);
  blockAt(out, p, y0 + h * 0.8, y1, 0.08, 0.08, ux, uz, col);
}

inline void member(MeshBuilder& out, const V3& a, const V3& b, double r, const Rgb& c) {
  const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
  const double l = jsOr1(jsHypot({dx, dy, dz}));
  double sx = -dz, sz = dx;
  const double hl = jsHypot({sx, sz});
  if (hl < 1e-6) { sx = 1; sz = 0; } else { sx /= hl; sz /= hl; }
  const double ux = (sz * dy) / l, uy = (sx * dz - sz * dx) / l, uz = (-sx * dy) / l;
  auto v = [&](const V3& p, double s, double u) -> V3 { return {p[0] + (sx * s + ux * u) * r, p[1] + uy * u * r, p[2] + (sz * s + uz * u) * r}; };
  struct F { double s0, u0, s1, u1; V3 n; };
  const F faces[4] = {{-1, 1, 1, 1, {ux, uy, uz}}, {1, -1, -1, -1, {-ux, -uy, -uz}}, {-1, -1, -1, 1, {-sx, 0, -sz}}, {1, 1, 1, -1, {sx, 0, sz}}};
  for (const F& f : faces) out.quad({v(a, f.s0, f.u0), v(b, f.s0, f.u0), v(b, f.s1, f.u1), v(a, f.s1, f.u1)}, f.n, UV, c, FIXED);
}

inline void figure(MeshBuilder& out, const XZ& p, double y, double h, const Rgb& col, double ux, double uz) {
  auto at_ = [&](double a, double c, double yy) -> V3 { return {p.x + ux * a - uz * c, y + yy, p.z + uz * a + ux * c}; };
  member(out, at_(0, -0.14 * h / 3, 0), at_(0, -0.1 * h / 3, h * 0.46), 0.1 * h / 3, col);
  member(out, at_(0, 0.14 * h / 3, 0), at_(0, 0.1 * h / 3, h * 0.46), 0.1 * h / 3, col);
  member(out, at_(0, 0, h * 0.44), at_(0, 0, h * 0.8), 0.19 * h / 3, col);
  member(out, at_(0, 0, h * 0.8), at_(0, 0, h * 0.97), 0.12 * h / 3, col);
  member(out, at_(0, -0.2 * h / 3, h * 0.78), at_(0.12, -0.34 * h / 3, h * 0.46), 0.07 * h / 3, col);
  member(out, at_(0, 0.2 * h / 3, h * 0.78), at_(0.12, 0.34 * h / 3, h * 0.46), 0.07 * h / 3, col);
}

inline void disc(MeshBuilder& out, const XZ& c, double y, double r, double side, double vx, double vz, const Rgb& col) {
  const double ax = vz, az = -vx;
  const double seg = 12;
  for (double i = 0; i < seg; i += 2) {
    auto pt = [&](double k) -> V3 { const double t = (M_PI * 2 * k) / seg; return {c.x + ax * jsCos(t) * r, y + jsSin(t) * r, c.z + az * jsCos(t) * r}; };
    out.quad({pt(i), pt(i + 1), pt(i + 2), V3{c.x, y, c.z}}, {vx * side, 0, vz * side}, UV, col, FIXED);
  }
}

inline Rgb lighter(const Rgb& c, double k) { return {jsMin(1, c[0] * k), jsMin(1, c[1] * k), jsMin(1, c[2] * k)}; }
/** the Second Empire's crowned N (Pont au Change, Pont Saint-Michel): an oval of laurel tied with a ribbon, the letter raised inside it; shallow relief in the bridge's stone */
TUNE(double, WREATH_W, 1.42); TUNE(double, WREATH_H, 1.68); TUNE(double, WREATH_N, 0.92);   // the oval's half axes to the middle of the leaves, the letter's half height
inline void wreath(MeshBuilder& out, const XZ& c, double y, double side, double vx, double vz, const Rgb& stone) {
  const double ax = -vz * side, az = vx * side;   // the viewer's right
  auto P = [&](double a, double b, double d) -> V3 { return {c.x + ax * a + vx * side * d, y + b, c.z + az * a + vz * side * d}; };
  auto face = [&](const V3& p, const V3& q, const V3& r, const V3& s, const Rgb& col) {   // a facet with its own normal, turned out of the wall
    const V3 u{q[0] - p[0], q[1] - p[1], q[2] - p[2]}, w{r[0] - p[0], r[1] - p[1], r[2] - p[2]};
    V3 n{u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l < 1e-9) return;
    const double sg = (n[0] * vx + n[2] * vz) * side < 0 ? -1 / l : 1 / l; for (double& v : n) v *= sg;
    out.quad({p, q, r, s}, n, UV, col, FIXED);
  };
  auto leaf = [&](double a, double b, double turn, double len, double wide, double d, const Rgb& col) {   // a pointed leaf with a raised rib
    const double ca = std::cos(turn), sa = std::sin(turn);
    auto L = [&](double t, double o, double h) { return P(a + ca * t - sa * o, b + sa * t + ca * o, d + h); };
    const V3 foot = L(-len / 2, 0, 0.02), tip = L(len / 2, 0, 0.05), rib = L(0, 0, 0.11), l0 = L(-len * 0.05, wide / 2, -0.03), r0 = L(-len * 0.05, -wide / 2, -0.03);
    face(foot, l0, rib, foot, col); face(l0, tip, rib, l0, col); face(tip, r0, rib, tip, lighter(col, 0.9)); face(r0, foot, rib, r0, lighter(col, 0.9));
  };
  const int ring = 40, hoop = 24;
  for (int i = 0; i < hoop; i++) {   // the bound stems under the leaves
    const double t0 = 2 * M_PI * i / hoop, t1 = 2 * M_PI * (i + 1) / hoop;
    auto R = [&](double t, double k, double d) { return P(jsCos(t) * (WREATH_W + k), jsSin(t) * (WREATH_H + k), d); };
    face(R(t0, -0.24, 0.02), R(t1, -0.24, 0.02), R(t1, 0, 0.16), R(t0, 0, 0.16), lighter(stone, 0.78)); face(R(t0, 0, 0.16), R(t1, 0, 0.16), R(t1, 0.24, 0.02), R(t0, 0.24, 0.02), lighter(stone, 0.78));
  }
  for (int sgn : {-1, 1}) for (int i = 0; i < ring / 2; i++) {   // two branches, from the ribbon at the foot up to the crown
    const double t = -M_PI / 2 + sgn * (M_PI * (i + 0.5) / (ring / 2)), dir = std::atan2(WREATH_H * jsCos(t) * sgn, -WREATH_W * jsSin(t) * sgn);
    for (int k = -1; k <= 1; k++) {
      const double wob = 0.12 * std::sin(i * 2.4 + k * 1.7), e = k * 0.21;
      leaf(jsCos(t) * (WREATH_W + e), jsSin(t) * (WREATH_H + e), dir - sgn * k * 0.62 + wob, 0.46, 0.2, k ? 0.13 : 0.2, lighter(stone, 0.96 + 0.05 * std::sin(i * 5.1 + k)));
    }
  }
  for (int sgn : {-1, 1}) {   // the bow and its ends
    leaf(sgn * 0.26, -WREATH_H + 0.02, sgn > 0 ? 0.35 : M_PI - 0.35, 0.56, 0.34, 0.22, stone);
    leaf(sgn * 0.45, -WREATH_H - 0.33, sgn > 0 ? -0.75 : M_PI + 0.75, 0.95, 0.2, 0.1, stone);
  }
  // the letter: two posts and the slope, 9 cm proud of the wall
  auto bar = [&](double a0, double b0, double a1, double b1, double hw) {
    const double D = 0.09; const V3 p[4] = {P(a0 - hw, b0, D), P(a0 + hw, b0, D), P(a1 + hw, b1, D), P(a1 - hw, b1, D)}, q[4] = {P(a0 - hw, b0, -0.02), P(a0 + hw, b0, -0.02), P(a1 + hw, b1, -0.02), P(a1 - hw, b1, -0.02)};
    out.quad({p[0], p[1], p[2], p[3]}, {vx * side, 0, vz * side}, UV, lighter(stone, 1.04), FIXED);
    for (int i : {1, 3}) out.quad({p[i], p[(i + 1) % 4], q[(i + 1) % 4], q[i]}, {(i == 1 ? 1 : -1) * ax, 0, (i == 1 ? 1 : -1) * az}, UV, lighter(stone, 0.6), FIXED);
    for (int i : {0, 2}) out.quad({p[i], p[i + 1], q[i + 1], q[i]}, {0, i ? 1.0 : -1.0, 0}, UV, lighter(stone, 0.7), FIXED);
  };
  const double N = WREATH_N, w = 0.56;
  bar(-w, -N, -w, N, 0.1); bar(w, -N, w, N, 0.1); bar(w, -N, -w, N, 0.15);
  for (double sx : {-1.0, 1.0}) for (double sy : {-1.0, 1.0}) bar(sx * w, sy * N - 0.05, sx * w, sy * N + 0.05, 0.24);
}

inline void lampAt(MeshBuilder& out, const XZ& p, double y, const std::string& kind, const Rgb& iron) {
  const Rgb dark{iron[0] * 0.7, iron[1] * 0.7, iron[2] * 0.7};
  const Rgb glass{1.0, 0.92, 0.7};
  const Rgb mast{0.4, 0.42, 0.43};
  if (kind == "modern") {
    blockAt(out, p, y, y + 6.5, 0.07, 0.07, 1, 0, mast);
    blockAt(out, p, y + 6.5, y + 6.7, 0.35, 0.12, 1, 0, mast);
    blockAt(out, p, y + 6.42, y + 6.5, 0.3, 0.09, 1, 0, glass, EMIT);
    return;
  }
  blockAt(out, p, y, y + 0.5, 0.18, 0.18, 1, 0, dark);
  blockAt(out, p, y + 0.5, y + 3.4, 0.065, 0.065, 1, 0, dark);
  auto lantern = [&](const XZ& q, double yy) {
    blockAt(out, q, yy, yy + 0.08, 0.16, 0.16, 1, 0, dark);
    blockAt(out, q, yy + 0.08, yy + 0.55, 0.14, 0.14, 1, 0, glass, EMIT);
    blockAt(out, q, yy + 0.55, yy + 0.68, 0.19, 0.19, 1, 0, dark);
    blockAt(out, q, yy + 0.68, yy + 0.8, 0.08, 0.08, 1, 0, dark);
  };
  if (kind == "lantern") { lantern(p, y + 3.4); return; }
  blockAt(out, p, y + 3.2, y + 3.28, 0.55, 0.04, 1, 0, dark);
  for (double dx : {-0.5, 0.5}) lantern({p.x + dx, p.z}, y + 3.28);
  lantern(p, y + 3.5);
}

// bridge-structures.ts:~436 lidSlab
inline void lidSlab(MeshBuilder& out, const std::vector<XZ>& ring, const std::array<double, 3>& lid /* dx, dz, y */) {
  const double top = lid[2] - LID_TOP_SINK, bot = lid[2] - LID_SLAB_T;
  double cx = 0, cz = 0;
  for (const XZ& q : ring) { cx += q.x; cz += q.z; }
  cx /= (double)ring.size(); cz /= (double)ring.size();
  for (size_t i = 0; i < ring.size(); i++) {
    const XZ& a = ring[i]; const XZ& b = ring[(i + 1) % ring.size()];
    if (!LID_TOP_GROUND) out.quad({V3{cx, top, cz}, V3{a.x, top, a.z}, V3{b.x, top, b.z}, V3{cx, top, cz}}, {0, 1, 0}, UV, LID_TOP, FIXED);
    out.quad({V3{cx, bot, cz}, V3{a.x, bot, a.z}, V3{b.x, bot, b.z}, V3{cx, bot, cz}}, {0, -1, 0}, UV, LID_SOFFIT, FIXED);
    const double ex = b.x - a.x, ez = b.z - a.z, el = jsOr1(jsHypot({ex, ez}));
    double nx = ez / el, nz = -ex / el;
    if (((a.x + b.x) / 2 - cx) * nx + ((a.z + b.z) / 2 - cz) * nz < 0) { nx = -nx; nz = -nz; }
    out.quad({V3{a.x, bot, a.z}, V3{b.x, bot, b.z}, V3{b.x, top, b.z}, V3{a.x, top, a.z}}, {nx, 0, nz}, UV, LID_CONCRETE, FIXED);
    if (std::fabs((ex * lid[0] + ez * lid[1]) / el) > 0.5) continue;
    const double ix = -nx * LID_PARAPET_T, iz = -nz * LID_PARAPET_T, py = lid[2] + LID_PARAPET;
    out.quad({V3{a.x, bot, a.z}, V3{b.x, bot, b.z}, V3{b.x, py, b.z}, V3{a.x, py, a.z}}, {nx, 0, nz}, UV, LID_CONCRETE, FIXED);
    out.quad({V3{a.x + ix, top, a.z + iz}, V3{b.x + ix, top, b.z + iz}, V3{b.x + ix, py, b.z + iz}, V3{a.x + ix, py, a.z + iz}}, {-nx, 0, -nz}, UV, LID_CONCRETE, FIXED);
    out.quad({V3{a.x, py, a.z}, V3{b.x, py, b.z}, V3{b.x + ix, py, b.z + iz}, V3{a.x + ix, py, a.z + iz}}, {0, 1, 0}, UV, LID_CONCRETE, FIXED);
  }
}


// ---- render/rail-overbridge.ts (railOverbridge and what it needs) ----
namespace rob {
constexpr Rgb PLATE{0.27, 0.31, 0.3}, FLANGE{0.21, 0.24, 0.23}, RAILING{0.17, 0.2, 0.19}, DARK{0.05, 0.05, 0.055}, ABUTMENT{0.41, 0.39, 0.35}, PAVING{0.312, 0.312, 0.29}, SOFFIT{0.2, 0.2, 0.2};
TUNE(double, GIRDER, 1.25); TUNE(double, DROP, 2); TUNE(double, LOOK_OUT, 3); TUNE(double, LOOK_IN, 4.5); TUNE(double, FILL, 0.15); TUNE(double, TRACK_NEAR, 9); TUNE(double, POST_EVERY, 9); TUNE(double, POST_CLEAR, 1.7); TUNE(double, CLEAR, 3); TUNE(double, ON_IT, 1.2);

inline bool nearRing(const std::vector<XZ>& r, double x, double z, double pad) {
  if (insideP(r, x, z)) return true;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const XZ& a = r[j];
    const double dx = r[i].x - a.x, dz = r[i].z - a.z;
    const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
    if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < pad) return true;
  }
  return false;
}
struct DeckPost { double x, z, y; };

inline void alongRail(const PackedRail& r, const std::function<void(double, double, std::optional<double>)>& visit) {
  const Flat& p = r.points;
  for (size_t i = 2; i < p.size(); i += 2) {
    const double n0 = std::ceil(jsHypot({p[i] - p[i - 2], p[i + 1] - p[i - 1]}) / 4);
    const double n = jsOr1(n0);
    for (double k = i == 2 ? 0 : 1; k <= n; k++) {
      std::optional<double> h0, h1;
      if (r.heights) { if (i / 2 - 1 < r.heights->size()) h0 = (*r.heights)[i / 2 - 1]; if (i / 2 < r.heights->size()) h1 = (*r.heights)[i / 2]; }
      visit(p[i - 2] + ((p[i] - p[i - 2]) * k) / n, p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n, !h0 || !h1 ? std::nullopt : std::optional<double>(*h0 + ((*h1 - *h0) * k) / n));
    }
  }
}

inline std::vector<DeckPost> deckPosts(const std::vector<XZ>& ring, const std::vector<const PackedEdge*>& edges) {
  std::vector<DeckPost> out;
  for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (e.foot || e.tunnel || !e.heights) continue;
    const std::vector<XZ> p = unpackPoints(e.points);
    for (size_t i = 1; i < p.size(); i++) {
      const double n = jsOr1(std::ceil(jsHypot({p[i].x - p[i - 1].x, p[i].z - p[i - 1].z}) / 4));
      for (double k = i == 1 ? 0 : 1; k <= n; k++) {
        const double x = p[i - 1].x + ((p[i].x - p[i - 1].x) * k) / n, z = p[i - 1].z + ((p[i].z - p[i - 1].z) * k) / n;
        if (nearRing(ring, x, z, 2)) out.push_back({x, z, (*e.heights)[i - 1] + (((*e.heights)[i] - (*e.heights)[i - 1]) * k) / n});
      }
    }
  }
  if (out.size() < 3) return out;
  std::vector<double> ys;
  for (const DeckPost& q : out) ys.push_back(q.y);
  std::sort(ys.begin(), ys.end());
  const double mid = ys[ys.size() >> 1];
  std::vector<DeckPost> f;
  for (const DeckPost& q : out) if (q.y > mid - 2.5) f.push_back(q);
  return f;
}

inline double deckLevel(const std::vector<DeckPost>& posts, double x, double z) {
  double w = 0, v = 0;
  for (const DeckPost& q : posts) {
    const double d = jsMax(0.5, jsHypot({q.x - x, q.z - z})), k = 1 / (d * d * d);
    w += k; v += k * q.y;
  }
  return v / jsOr1(w == 0 ? 0 : w);  // `w || 1`
}

inline bool overRailway(const std::vector<XZ>& ring, const std::vector<DeckPost>& posts, const std::vector<const PackedRail*>& rails, const std::function<double(double, double)>& ground) {
  if (posts.size() < 2) return false;
  int under = 0;
  for (const PackedRail* rp : rails) {
    const PackedRail& r = *rp;
    if (r.kind != "rail") continue;
    bool hit = false;
    alongRail(r, [&](double x, double z, std::optional<double> h) {
      if (hit || !nearRing(ring, x, z, 3)) return;
      const double y = h ? *h : ground(x, z);
      const double deck = deckLevel(posts, x, z);
      if (h && y > deck - ON_IT) hit = true;
      else if (deck - y >= CLEAR) under++;
    });
    if (hit) return false;
  }
  return under > 0;
}

struct Seg { double ax, az, bx, bz; };
inline bool trackNear(const std::vector<Seg>& segs, double x, double z, double r) {
  for (const Seg& s : segs) {
    const double dx = s.bx - s.ax, dz = s.bz - s.az, t = jsMax(0, jsMin(1, ((x - s.ax) * dx + (z - s.az) * dz) / jsOr1(dx * dx + dz * dz)));
    if (jsHypot({s.ax + dx * t - x, s.az + dz * t - z}) < r) return true;
  }
  return false;
}

inline void face(MeshBuilder& out, const V3& a, const V3& b, double y0a, double y0b, double y1a, double y1b, const V3& n, const Rgb& c) {
  out.quad({V3{a[0], y0a, a[2]}, V3{b[0], y0b, b[2]}, V3{b[0], y1b, b[2]}, V3{a[0], y1a, a[2]}}, n, UV, c, FIXED);
}
inline void post(MeshBuilder& out, double x, double z, double y0, double y1, double ux, double uz, double a, const Rgb& c) {
  const double vx = -uz, vz = ux;
  auto k = [&](double sa, double sc, double y) -> V3 { return {x + ux * a * sa + vx * a * sc, y, z + uz * a * sa + vz * a * sc}; };
  struct F { std::array<V3, 4> q; V3 n; };
  const F faces[4] = {
    {{k(-1, 1, y0), k(1, 1, y0), k(1, 1, y1), k(-1, 1, y1)}, {vx, 0, vz}},
    {{k(1, -1, y0), k(-1, -1, y0), k(-1, -1, y1), k(1, -1, y1)}, {-vx, 0, -vz}},
    {{k(1, 1, y0), k(1, -1, y0), k(1, -1, y1), k(1, 1, y1)}, {ux, 0, uz}},
    {{k(-1, -1, y0), k(-1, 1, y0), k(-1, 1, y1), k(-1, -1, y1)}, {-ux, 0, -uz}},
  };
  for (const F& f : faces) out.quad(f.q, f.n, UV, c, FIXED);
}

inline void deckSlab(MeshBuilder& out, const std::vector<XZ>& ring, const std::function<double(double, double)>& level, const std::function<double(double, double)>& ground, double step,
                     const std::function<bool(double, double)>& painted) {
  std::vector<double> zs;
  { std::set<double> u; for (const XZ& q : ring) u.insert(q.z); zs.assign(u.begin(), u.end()); }  // [...new Set(zs)].sort((a,b)=>a-b)
  std::vector<double> cuts;
  for (size_t i = 1; i < zs.size(); i++) {
    const double n = jsMax(1, std::ceil((zs[i] - zs[i - 1]) / step));
    for (double k = 0; k < n; k++) cuts.push_back(zs[i - 1] + ((zs[i] - zs[i - 1]) * k) / n);
  }
  cuts.push_back(zs.back());
  for (size_t b = 1; b < cuts.size(); b++) {
    const double z0 = cuts[b - 1], z1 = cuts[b], zm = (z0 + z1) / 2;
    if (z1 - z0 < 1e-3) continue;
    struct Cr { double x0, x1, xm; };
    std::vector<Cr> crossing;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      const XZ& p = ring[j]; const XZ& q = ring[i];
      if ((p.z > zm) == (q.z > zm)) continue;
      auto at = [&](double z) { return p.x + ((q.x - p.x) * (z - p.z)) / (q.z - p.z); };
      crossing.push_back({at(z0), at(z1), at(zm)});
    }
    std::stable_sort(crossing.begin(), crossing.end(), [](const Cr& u, const Cr& v) { return u.xm - v.xm < 0; });
    for (size_t c = 0; c + 1 < crossing.size(); c += 2) {
      const Cr l = crossing[c], r = crossing[c + 1];
      const double w = r.xm - l.xm;
      if (w <= 0) continue;
      const double n = jsMax(1, jsRound(w / step));
      double start = -1;
      auto run = [&](double u0, double u1) {
        auto x = [&](double u, int z) { const double a = z ? l.x1 : l.x0, e = z ? r.x1 : r.x0; return a + (e - a) * u; };
        auto yAt = [&](double px, double pz) { return level(px, pz) - 0.1; };
        const V3 c0{x(u0, 0), yAt(x(u0, 0), z0), z0}, c1{x(u1, 0), yAt(x(u1, 0), z0), z0};
        const V3 c2{x(u1, 1), yAt(x(u1, 1), z1), z1}, c3{x(u0, 1), yAt(x(u0, 1), z1), z1};
        out.quad({c0, c1, c2, c3}, {0, 1, 0}, UV, PAVING, FIXED);
        auto dn = [&](const V3& v) -> V3 { return {v[0], v[1] - GIRDER + 0.1, v[2]}; };
        out.quad({dn(c0), dn(c1), dn(c2), dn(c3)}, {0, -1, 0}, UV, SOFFIT, FIXED);
      };
      for (double k = 0; k <= n; k++) {
        const double u = (k + 0.5) / n;
        const double px = l.xm + w * u;
        const bool want = k < n && ground(px, zm) < level(px, zm) - FILL && !painted(px, zm);
        if (want && start < 0) start = k / n;
        if (!want && start >= 0) { run(start, k / n); start = -1; }
      }
    }
  }
}

inline void deckFaces(MeshBuilder& out, const std::vector<XZ>& ring, const std::function<double(double, double)>& level, const std::function<double(double, double)>& ground, const std::vector<const PackedRail*>& rails) {
  double area = 0;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) area += ring[j].x * ring[i].z - ring[i].x * ring[j].z;
  const double orient = area > 0 ? 1 : -1;
  std::vector<Seg> segs;
  for (const PackedRail* rp : rails) {
    if (rp->kind != "rail" && rp->kind != "tram") continue;
    const Flat& p = rp->points;
    for (size_t i = 2; i < p.size(); i += 2) segs.push_back({p[i - 2], p[i - 1], p[i], p[i + 1]});
  }
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const XZ& a = ring[j]; const XZ& b = ring[i];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.5) continue;
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    const double nx = (uz * orient), nz = (-ux * orient);
    const V3 n3{nx, 0, nz};
    const double count = jsMax(1, jsRound(L / 2));
    auto at = [&](double k) { return XZ{a.x + ((b.x - a.x) * k) / count, a.z + ((b.z - a.z) * k) / count}; };
    double lastPost = -INFINITY;
    for (double k = 0; k < count; k++) {
      const XZ p = at(k), q = at(k + 1), m = at(k + 0.5);
      const double yM = level(m.x, m.z);
      const double below = ground(m.x + nx * LOOK_OUT, m.z + nz * LOOK_OUT);
      if (yM - below < DROP) continue;
      const double yp = level(p.x, p.z), yq = level(q.x, q.z);
      const double off = 0.12;
      const V3 pa{p.x + nx * off, 0, p.z + nz * off}, qa{q.x + nx * off, 0, q.z + nz * off};
      face(out, pa, qa, yp - GIRDER, yq - GIRDER, yp - 0.05, yq - 0.05, n3, PLATE);
      const double fl = 0.28;
      const V3 pf{p.x + nx * fl, 0, p.z + nz * fl}, qf{q.x + nx * fl, 0, q.z + nz * fl};
      face(out, pf, qf, yp - 0.2, yq - 0.2, yp - 0.05, yq - 0.05, n3, FLANGE);
      face(out, pf, qf, yp - GIRDER, yq - GIRDER, yp - GIRDER + 0.15, yq - GIRDER + 0.15, n3, FLANGE);
      out.quad({V3{pa[0], yp - 0.05, pa[2]}, V3{qa[0], yq - 0.05, qa[2]}, V3{qf[0], yq - 0.05, qf[2]}, V3{pf[0], yp - 0.05, pf[2]}}, {0, 1, 0}, UV, FLANGE, FIXED);
      post(out, m.x + nx * 0.2, m.z + nz * 0.2, yM - GIRDER + 0.15, yM - 0.2, ux, uz, 0.05, FLANGE);
      const double ry = 1.15;
      post(out, p.x, p.z, yp - 0.05, yp + ry, ux, uz, 0.045, RAILING);
      face(out, V3{p.x + nx * 0.05, 0, p.z + nz * 0.05}, V3{q.x + nx * 0.05, 0, q.z + nz * 0.05}, yp + ry - 0.06, yq + ry - 0.06, yp + ry, yq + ry, n3, RAILING);
      face(out, V3{p.x - nx * 0.05, 0, p.z - nz * 0.05}, V3{q.x - nx * 0.05, 0, q.z - nz * 0.05}, yp + ry - 0.06, yq + ry - 0.06, yp + ry, yq + ry, V3{-nx, 0, -nz}, RAILING);
      out.quad({V3{p.x + nx * 0.05, yp + ry, p.z + nz * 0.05}, V3{q.x + nx * 0.05, yq + ry, q.z + nz * 0.05}, V3{q.x - nx * 0.05, yq + ry, q.z - nz * 0.05}, V3{p.x - nx * 0.05, yp + ry, p.z - nz * 0.05}}, {0, 1, 0}, UV, RAILING, FIXED);
      face(out, V3{p.x + nx * 0.03, 0, p.z + nz * 0.03}, V3{q.x + nx * 0.03, 0, q.z + nz * 0.03}, yp + 0.35, yq + 0.35, yp + 0.42, yq + 0.42, n3, RAILING);
      face(out, V3{p.x - nx * 0.03, 0, p.z - nz * 0.03}, V3{q.x - nx * 0.03, 0, q.z - nz * 0.03}, yp + 0.35, yq + 0.35, yp + 0.42, yq + 0.42, V3{-nx, 0, -nz}, RAILING);
      const double footP = jsMin(ground(p.x + nx * LOOK_OUT, p.z + nz * LOOK_OUT), yp - GIRDER) - 1.2;
      const double footQ = jsMin(ground(q.x + nx * LOOK_OUT, q.z + nz * LOOK_OUT), yq - GIRDER) - 1.2;
      const bool through = trackNear(segs, m.x - nx * LOOK_IN * 3, m.z - nz * LOOK_IN * 3, 3.5);
      const bool solid = !through && ground(m.x - nx * LOOK_IN * 2, m.z - nz * LOOK_IN * 2) > yM - DROP - 2;
      const double footX = m.x + nx * LOOK_OUT, footZ = m.z + nz * LOOK_OUT;
      const bool going = trackNear(segs, footX, footZ, TRACK_NEAR) || trackNear(segs, m.x, m.z, TRACK_NEAR);
      const double dist = ((k + 0.5) * L) / count;
      if (solid) {
        const double back = -0.15;
        face(out, V3{p.x + nx * back, 0, p.z + nz * back}, V3{q.x + nx * back, 0, q.z + nz * back}, footP, footQ, yp - GIRDER + 0.05, yq - GIRDER + 0.05, n3, going ? DARK : ABUTMENT);
        out.quad({V3{p.x + nx * back, yp - GIRDER, p.z + nz * back}, V3{q.x + nx * back, yq - GIRDER, q.z + nz * back}, V3{qf[0], yq - GIRDER, qf[2]}, V3{pf[0], yp - GIRDER, pf[2]}}, {0, -1, 0}, UV, SOFFIT, FIXED);
      }
      if ((solid ? going : true) && dist - lastPost >= POST_EVERY) {
        const double cx = m.x + nx * 0.5, cz = m.z + nz * 0.5;
        if (!trackNear(segs, cx, cz, POST_CLEAR)) {
          post(out, cx, cz, jsMin(ground(cx, cz), yM - GIRDER) - 0.5, yM - GIRDER, ux, uz, 0.22, FLANGE);
          lastPost = dist;
        }
      }
    }
  }
}

inline bool railOverbridge(MeshBuilder& out, const std::vector<XZ>& ring, const std::vector<const PackedEdge*>& edges, const std::vector<const PackedRail*>& rails, Terrain& terrain) {
  const std::function<double(double, double)> ground = [&](double x, double z) { return terrain.heightAt(x, z); };
  const auto posts = deckPosts(ring, edges);
  if (!overRailway(ring, posts, rails, ground)) return false;
  const std::function<double(double, double)> level = [&](double x, double z) { return deckLevel(posts, x, z); };
  struct Painted { XZ a, b; double half; };
  std::vector<Painted> painted;
  for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (e.foot || e.tunnel || e.bridge || e.ramp) continue;
    const std::vector<XZ> p = unpackPoints(e.points);
    const double half = e.width / 2 + jsMax(0.6, e.walk);
    for (size_t i = 1; i < p.size(); i++) if (nearRing(ring, p[i - 1].x, p[i - 1].z, half + 8) || nearRing(ring, p[i].x, p[i].z, half + 8)) painted.push_back({p[i - 1], p[i], half});
  }
  auto onStreet = [&](double x, double z) -> bool {
    for (const Painted& pd : painted) {
      const double dx = pd.b.x - pd.a.x, dz = pd.b.z - pd.a.z, t = jsMax(0, jsMin(1, ((x - pd.a.x) * dx + (z - pd.a.z) * dz) / jsOr1(dx * dx + dz * dz)));
      if (jsHypot({pd.a.x + dx * t - x, pd.a.z + dz * t - z}) < pd.half) return true;
    }
    return false;
  };
  deckSlab(out, ring, level, ground, 1, onStreet);
  deckFaces(out, ring, level, ground, rails);
  return true;
}
}  // namespace rob

// ---- bridge-structures.ts:alongWays ----
struct Way { XZ a, b; bool road; };
inline Axis alongWays(const Axis& ax, const std::vector<Way>& own) {
  double sx = 0, sz = 0;
  const double c = jsCos((ALONG_WAYS_DEG * M_PI) / 180);
  for (const Way& sg : own) {
    const double dx = sg.b.x - sg.a.x, dz = sg.b.z - sg.a.z, l = jsHypot({dx, dz});
    if (l < 0.5) continue;
    const double d = (dx * ax.ux + dz * ax.uz) / l;
    if (std::fabs(d) < c) continue;
    const double w = (sg.road ? ALONG_ROAD_WEIGHT : 1) * jsSign(d);
    sx += dx * w; sz += dz * w;
  }
  const double l = jsHypot({sx, sz});
  if (l < 1) return ax;
  const double ux = sx / l, uz = sz / l, cx = ax.o.x + ax.ux * ax.L / 2, cz = ax.o.z + ax.uz * ax.L / 2, L = ax.L + 2 * ALONG_PAD;
  return Axis{{cx - ux * L / 2, cz - uz * L / 2}, ux, uz, L, ax.half};
}

using WetAt = std::function<std::optional<double>(double, double)>;

// bridge-structures.ts:buildStructure
TUNE(bool, ROUND_VAULTS, true); TUNE(bool, BRIDGE_BEAMS, true);   // (port) seen from below; false: as the TS
inline void buildStructure(MeshBuilder& out, const PackedBridge& b, const std::vector<XZ>& ring, const std::vector<const PackedEdge*>& edges, Terrain& terrain,
                           const WetAt& wetAt, const Styles& styles, const StructureStyle& waterDefault) {
  const auto longAx = axisOf(ring);
  if (!longAx || longAx->L < 8 || !(straightOutline(ring) || (b.name && *b.name == "Pont de l'Archev\xc3\xaa" "ch\xc3\xa9"))) return;
  const StructureStyle* bst = styleFor(b, styles);
  if (!bst) for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (!freewayKind(e) || !isRaised(e)) continue;
    const size_t k = (size_t)std::floor((double)e.points.size() / 4) * 2;
    if (inOutline(ring, e.points[k], e.points[k + 1], 1.5)) return;
  }
  const bool freewayDeck = bst && bst->freewayDeck;
  std::vector<Way> own;
  size_t roadCount = 0;
  for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (!e.bridge || (freewayKind(e) && !freewayDeck)) continue;
    const std::vector<XZ> pts = unpackPoints(e.points);
    for (size_t i = 1; i < pts.size(); i++) {
      if (inOutline(ring, (pts[i - 1].x + pts[i].x) / 2, (pts[i - 1].z + pts[i].z) / 2, 0.5)) { own.push_back({pts[i - 1], pts[i], !e.foot}); if (!e.foot) roadCount++; }
    }
  }
  std::vector<std::pair<XZ, XZ>> ownPairs;
  for (const Way& w : own) ownPairs.push_back({w.a, w.b});
  const Axis ax = alongWays(axisAlong(*longAx, ownPairs), own);
  const double ux = ax.ux, uz = ax.uz;
  XZ O = ax.o;
  double L = ax.L, hw = ax.half;
  const double vx = -uz, vz = ux;
  auto W = [&](double s, double o) { return XZ{O.x + ux * s + vx * o, O.z + uz * s + vz * o}; };
  auto at = [&](double s, double o, double y) -> V3 { const XZ p = W(s, o); return {p.x, y, p.z}; };

  const size_t nb0 = (size_t)(jsMax(2, std::ceil(L)) + 1);
  std::vector<std::optional<double>> binsO(nb0);
  std::vector<double> lowBins(nb0, INFINITY);
  std::vector<std::vector<double>> samples(nb0);
  std::vector<std::vector<const PackedEdge*>> seen(nb0);
  std::vector<double> olo(nb0, INFINITY), ohi(nb0, -INFINITY);
  bool any = false;
  auto onIt = [&](const PackedEdge& e) -> bool {
    for (const XZ& q : unpackPoints(e.points)) { const double x = q.x - O.x, z = q.z - O.z, s = x * ux + z * uz, o = x * vx + z * vz; if (s >= -1 && s <= L + 1 && std::fabs(o) <= hw + 1.5) return true; }
    return false;
  };
  bool road = false;
  for (const PackedEdge* ep : edges) if (ep->bridge && !ep->foot && ep->heights && onIt(*ep)) { road = true; break; }
  for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (!e.heights || !isRaised(e)) continue;
    if (freewayKind(e) && !freewayDeck) continue;
    const bool ownE = e.bridge == true;
    const std::vector<XZ> pts = unpackPoints(e.points);
    const std::vector<double>& H = *e.heights;
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ &a = pts[i - 1], &c = pts[i];
      const double seg = jsHypot({c.x - a.x, c.z - a.z});
      const double k = jsMax(1, std::ceil(seg));
      for (double j = 0; j <= k; j++) {
        const double t = j / k;
        const double x = a.x + (c.x - a.x) * t - O.x;
        const double z = a.z + (c.z - a.z) * t - O.z;
        const double s = x * ux + z * uz;
        const double o = x * vx + z * vz;
        if (s < -1 || s > L + 1 || std::fabs(o) > hw + 1.5) continue;
        const double h = H[i - 1] + (H[i] - H[i - 1]) * t;
        const size_t bi = (size_t)jsMax(0, jsMin((double)nb0 - 1, jsRound(s)));
        if (!road || !e.foot) {
          if (std::find(seen[bi].begin(), seen[bi].end(), ep) == seen[bi].end()) { seen[bi].push_back(ep); samples[bi].push_back(h); }
          lowBins[bi] = jsMin(lowBins[bi], h);
        }
        if (!ownE) continue;
        const double ext = e.foot ? e.width / 2 : e.width / 2 + jsMax(0.6, e.walk);
        olo[bi] = jsMin(olo[bi], o - ext);
        ohi[bi] = jsMax(ohi[bi], o + ext);
        any = true;
      }
    }
  }
  if (!any) return;
  for (size_t i = 0; i < nb0; i++) if (!samples[i].empty()) { auto& v = samples[i]; std::sort(v.begin(), v.end()); binsO[i] = v[(size_t)std::floor((double)v.size() / 2)]; }
  for (size_t i = 0; i < nb0; i++) if (!samples[i].empty()) { double m = INFINITY; for (double h : samples[i]) if (h >= *binsO[i] - DECK_LOW_TOL) m = jsMin(m, h); lowBins[i] = m; }
  std::vector<size_t> have;
  for (size_t i = 0; i < nb0; i++) if (std::isfinite(olo[i])) have.push_back(i);
  const size_t kf = have.front(), kl = have.back();
  if ((double)kl - (double)kf < 8) return;
  std::vector<double> halves, mids;
  for (size_t i : have) { halves.push_back((ohi[i] - olo[i]) / 2); mids.push_back((ohi[i] + olo[i]) / 2); }
  std::sort(halves.begin(), halves.end()); std::sort(mids.begin(), mids.end());
  const std::optional<double> fullW = bst ? bst->width : std::nullopt;
  const double half = fullW && *fullW != 0 ? *fullW / 2 - 0.35 : halves[(size_t)std::floor((double)halves.size() / 2)];
  const double mid = fullW && *fullW != 0 ? 0 : jsMax(-hw, jsMin(hw, mids[(size_t)std::floor((double)mids.size() / 2)]));
  O = XZ{O.x + ux * (double)kf + -uz * mid, O.z + uz * (double)kf + ux * mid};
  L = (double)kl - (double)kf;
  hw = jsMin(hw + 0.5, half + 0.35);
  std::vector<std::optional<double>> binsN(binsO.begin() + (long)kf, binsO.begin() + (long)kl + 1);
  lowBins = std::vector<double>(lowBins.begin() + (long)kf, lowBins.begin() + (long)kl + 1);
  const size_t n = binsN.size();
  std::vector<size_t> known;
  for (size_t i = 0; i < n; i++) if (binsN[i]) known.push_back(i);
  for (size_t i = 0; i < n; i++) {
    if (binsN[i]) continue;
    long lo = -1, hi = -1;
    for (size_t k : known) if (k < i) lo = (long)k;
    for (size_t k : known) if (k > i) { hi = (long)k; break; }
    if (lo < 0) binsN[i] = binsN[(size_t)hi];
    else if (hi < 0) binsN[i] = binsN[(size_t)lo];
    else binsN[i] = *binsN[(size_t)lo] + ((*binsN[(size_t)hi] - *binsN[(size_t)lo]) * ((double)i - (double)lo)) / ((double)hi - (double)lo);
  }
  std::vector<double> bins(n);
  {
    std::vector<double> med(n);
    for (size_t i = 0; i < n; i++) {
      const long a = (long)jsMax(0, (double)i - DECK_MEDIAN), z = (long)((double)i + DECK_MEDIAN + 1);
      std::vector<double> w;
      for (long q = a; q < std::min<long>(z, (long)n); q++) w.push_back(*binsN[(size_t)q]);
      std::sort(w.begin(), w.end());
      med[i] = w[(size_t)std::floor((double)w.size() / 2)];
    }
    for (size_t i = 0; i < n; i++) bins[i] = med[i];  // DECK_MEAN = 0
  }
  const double nD = (double)n;
  auto top = [&](double s) -> double {
    const double f = jsMax(0, jsMin(nD - 1, s));
    const double i = std::floor(f);
    const double j = jsMin(nD - 1, i + 1);
    return bins[(size_t)i] + (bins[(size_t)j] - bins[(size_t)i]) * (f - i) + 0.15;
  };
  auto groundAt = [&](double s, double o) -> double { const XZ p = W(s, o); const auto w = wetAt(p.x, p.z); return w ? *w : terrain.heightAt(p.x, p.z); };
  auto under = [&](double s) -> double { return jsMin(jsMin(groundAt(s, -hw), groundAt(s, 0)), groundAt(s, hw)); };
  auto wetUnder = [&](double s) -> bool { const XZ p = W(s, 0); return wetAt(p.x, p.z).has_value(); };
  std::vector<std::optional<double>> wayUnder((size_t)(std::ceil(L) + 1));
  for (const PackedEdge* ep : edges) {
    const PackedEdge& e = *ep;
    if (e.bridge || e.tunnel || !e.heights) continue;
    const std::vector<XZ> pts = unpackPoints(e.points);
    const double hf = e.width / 2 + BR_WAY_PAD;
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ &a = pts[i - 1], &c = pts[i];
      const double m = jsMax(1, std::ceil(jsHypot({c.x - a.x, c.z - a.z}) / 0.5));
      for (double k = 0; k <= m; k++) {
        const double t = k / m, x = a.x + (c.x - a.x) * t, z = a.z + (c.z - a.z) * t;
        const double s = (x - O.x) * ux + (z - O.z) * uz, o = (x - O.x) * vx + (z - O.z) * vz;
        if (std::fabs(o) > hw + hf || s < -hf || s > L + hf) continue;
        const double h = (*e.heights)[i - 1] + ((*e.heights)[i] - (*e.heights)[i - 1]) * t;
        if (top(s) - h < BR_WAY_CLEAR) continue;
        for (double q = jsMax(0, std::floor(s - hf)); q <= jsMin((double)wayUnder.size() - 1, std::ceil(s + hf)); q++) {
          auto& w = wayUnder[(size_t)q];
          w = jsMin(w ? *w : INFINITY, h);
        }
      }
    }
  }
  auto wayAt = [&](double s) -> std::optional<double> { return wayUnder[(size_t)jsMax(0, jsMin((double)wayUnder.size() - 1, jsRound(s)))]; };

  struct Open { double a, b; bool wet; };
  std::vector<Open> open;
  bool overWater = false;
  for (double s = 0; s <= L; s += 1) {
    const bool wet = wetUnder(s);
    if (wet) overWater = true;
    if (top(s) - under(s) < 3.4 && !wayAt(s)) continue;
    if (!open.empty() && s - open.back().b <= 6 && open.back().wet == wet) open.back().b = s;
    else if (!open.empty() && s - open.back().b <= 1) { open.back().b = s - BANK_PIER / 2; open.push_back({s + BANK_PIER / 2, s + BANK_PIER / 2, wet}); }
    else open.push_back({s, s, wet});
  }
  for (size_t k = 1; k < open.size(); k++) {
    Open& p = open[k - 1]; Open& q = open[k];
    if (p.wet == q.wet) continue;
    if (q.wet) { p.b = q.a + BANK_PIER_OUT; q.a = p.b + BANK_PIER; } else { q.a = p.b - BANK_PIER_OUT; p.b = q.a - BANK_PIER; }
  }
  const StructureStyle style = bst ? *bst : (overWater ? waterDefault : !own.empty() && roadCount == 0 ? FOOT_OVER_LAND() : DEFAULT_OVER_LAND());
  const Rgb stone = style.stone ? *style.stone : LIMESTONE;
  const Rgb iron = style.iron ? *style.iron : IRON_GREEN;
  std::vector<Open> spans;
  for (const Open& q : open) if (q.b - q.a >= 6) spans.push_back(q);

  struct Arch { double a, b, spring, rise; };
  std::vector<Arch> arches;
  struct Pier { double s, w, spring; std::optional<double> rise = {}; };
  std::vector<Pier> piers;
  if (style.arcade) {   // laid out by its own measurements: centred on the structure, sprung over the river's surface under it
    const auto& A = *style.arcade;
    double total = ((double)A.spans.size() - 1) * A.pier; for (double v : A.spans) total += v;
    double a = L / 2 + A.shift - total / 2, water = INFINITY, ground = INFINITY;
    for (double s = jsMax(0, a); s <= jsMin(L, a + total); s += 1) { ground = jsMin(ground, under(s)); if (wetUnder(s)) water = jsMin(water, under(s)); }
    const double spring = (water < INFINITY ? water : ground) + A.spring;
    for (size_t i = 0; i < A.spans.size(); i++) {
      const double w = A.spans[i], bb = a + w;
      double deckMin = INFINITY;
      for (int t = 0; t <= 12; t++) deckMin = jsMin(deckMin, top(a + ((bb - a) * t) / 12));
      const double rise = jsMax(0.8, jsMin((w / 2) * (style.rise ? *style.rise : 0.5), deckMin - A.crown - spring));
      arches.push_back({a, bb, spring, rise});
      if (i > 0) piers.push_back({a - A.pier / 2, A.pier, spring, jsMin(rise, arches[i - 1].rise)});
      a = bb + A.pier;
    }
  } else if (style.kind != "girder") {
    double total = 0;
    for (const Open& q : spans) total = total + (q.b - q.a);
    const double want = style.spans ? (double)style.spans->size() : style.arches ? *style.arches : jsMax(1, jsRound(total / (style.span ? *style.span : 28)));
    double given = 0;
    for (size_t k = 0; k < spans.size(); k++) {
      const Open& q = spans[k];
      const double len = q.b - q.a;
      const auto& ws = style.wetSpans;
      const double m = ws ? (q.wet ? (double)ws->size() : 1) : k == spans.size() - 1 ? jsMax(1, want - given) : jsMax(1, jsRound((want * len) / total));
      given += m;
      const double pierW = m > 1 ? jsMax(1.8, jsMin(6, (len / m) * (style.pier ? *style.pier : 0.14))) : 0;
      const double span = (len - (m - 1) * pierW) / m;
      if (span < 3) continue;
      double low = INFINITY, high = -INFINITY;
      for (double s = q.a; s <= q.b; s += 1) { low = jsMin(low, under(s)); high = jsMax(high, under(s)); }
      double deckLow = INFINITY;
      for (double s = q.a; s <= q.b; s += 1) deckLow = jsMin(deckLow, top(s));
      double spring = q.wet ? low + 0.4 : jsMax(low + 0.4, jsMin(high + DRY_CLEAR, deckLow - 2));
      double wayHigh = -INFINITY;
      for (double s = q.a; s <= q.b; s += 1) { const auto h = wayAt(s); if (h) wayHigh = jsMax(wayHigh, *h); }
      if (!q.wet && wayHigh > -INFINITY) spring = jsMax(spring, jsMin(deckLow - 0.75, wayHigh + BR_WAY_HEAD));
      const std::vector<double>* shares = ws && q.wet ? &*ws : (style.spans && (double)style.spans->size() == m ? &*style.spans : nullptr);
      double sum = m;
      if (shares) { sum = 0; for (double v : *shares) sum = sum + v; }
      double a = q.a;
      for (double i = 0; i < m; i++) {
        const double w = ((shares ? (*shares)[(size_t)i] : 1) / sum) * (len - (m - 1) * pierW);
        const double bb = a + w;
        double deckMin = INFINITY;
        for (double t = 0; t <= 12; t++) deckMin = jsMin(deckMin, top(a + ((bb - a) * t) / 12));
        const double rise = jsMax(0.8, jsMin((w / 2) * (style.rise ? *style.rise : 0.5), deckMin - (style.kind == "iron" ? 1.0 : 1.2) - spring));
        arches.push_back({a, bb, spring, rise});
        if (i > 0) piers.push_back({a - pierW / 2, pierW, spring});
        a = bb + pierW;
      }
    }
  }
  auto archAt = [&](double s) -> const Arch* { for (const Arch& q : arches) if (s > q.a && s < q.b) return &q; return nullptr; };
  auto intrados = [&](const Arch& q, double s) -> double {
    const double u = (s - (q.a + q.b) / 2) / ((q.b - q.a) / 2);
    const double f = style.shape == "segment" ? 1 - u * u : std::sqrt(jsMax(0, 1 - u * u));
    return jsMin(top(s) - 0.75, q.spring + q.rise * f);
  };
  // is the arch's soffit under the ground there, across the whole width (an arch run into a quay)?
  auto buried = [&](const Arch& q, double s) { return under(s) > intrados(q, s) + 0.2; };
  auto bottom = [&](double s) -> double { const Arch* q = archAt(s); return q ? jsMax(intrados(*q, s), under(s)) : under(s) - 0.5; };

  const double step = 0.5;
  auto n0 = [&](double side) -> V3 { return {vx * side, 0, vz * side}; };
  auto quad = [&](const std::array<V3, 4>& p, const V3& nrm, const Rgb& c, double tag = FIXED) { out.quad(p, nrm, UV, c, tag); };
  const double depthOr24 = style.depth ? *style.depth : 2.4;

  // ---- the faces
  for (double side : {-1.0, 1.0}) {
    const double o = side * hw;
    for (double s = 0; s < L - 1e-6; s += step) {
      const double s1 = jsMin(L, s + step);
      const double m = (s + s1) / 2;
      const Arch* q = archAt(m);
      const double y0a = style.kind == "stone" ? bottom(s) : q ? top(s) - 0.95 : bottom(s);
      const double y0b = style.kind == "stone" ? bottom(s1) : q ? top(s1) - 0.95 : bottom(s1);
      const Rgb c = style.kind == "stone" ? stone : q ? iron : style.kind == "girder" ? iron : stone;
      auto yb = [&](double ss) -> double { return style.kind == "girder" ? jsMax(under(ss) - 0.5, top(ss) - depthOr24) : 0; };
      if (style.kind == "girder") quad({at(s, o, yb(s)), at(s1, o, yb(s1)), at(s1, o, top(s1)), at(s, o, top(s))}, n0(side), c);
      else quad({at(s, o, y0a), at(s1, o, y0b), at(s1, o, top(s1)), at(s, o, top(s))}, n0(side), c);
      if (style.kind == "stone" && q && archAt(s) == q && archAt(s1) == q) {
        const double r0 = intrados(*q, s), r1 = intrados(*q, s1);
        const double d = side * 0.07;
        quad({at(s, o + d, r0), at(s1, o + d, r1), at(s1, o + d, jsMin(top(s1) - 0.5, r1 + 0.75)), at(s, o + d, jsMin(top(s) - 0.5, r0 + 0.75))}, n0(side), lighter(stone, 1.07));
      }
      if (style.gilt && q) quad({at(s, o + side * 0.05, top(s) - 0.7), at(s1, o + side * 0.05, top(s1) - 0.7), at(s1, o + side * 0.05, top(s1) - 0.35), at(s, o + side * 0.05, top(s) - 0.35)}, n0(side), GOLD);
    }
  }
  if (style.kind != "stone") {
    for (double s = 0; s < L - 1e-6; s += step * 2) {
      const double s1 = jsMin(L, s + step * 2);
      auto d = [&](double ss) -> double { return style.kind == "girder" ? jsMax(under(ss) - 0.5, top(ss) - depthOr24) : top(ss) - 0.95; };
      quad({at(s, -hw, d(s)), at(s1, -hw, d(s1)), at(s1, hw, d(s1)), at(s, hw, d(s))}, {0, -1, 0}, lighter(iron, 0.7));
    }
    if (BRIDGE_BEAMS) {   // (port) the beams that carry the roadway: across every few metres, and along it
      const auto d = [&](double ss) -> double { return style.kind == "girder" ? jsMax(under(ss) - 0.5, top(ss) - depthOr24) : top(ss) - 0.95; }; const double D = 0.42, W2 = 0.13; const Rgb c = lighter(iron, 0.8);
      for (double s = 1.5; s < L - 1; s += 3) { const double y = d(s); quad({at(s - W2, -hw + .1, y - D), at(s + W2, -hw + .1, y - D), at(s + W2, hw - .1, y - D), at(s - W2, hw - .1, y - D)}, {0, -1, 0}, c); for (int e : {-1, 1}) quad({at(s + e * W2 * .4, -hw + .1, y - D), at(s + e * W2 * .4, hw - .1, y - D), at(s + e * W2 * .4, hw - .1, y), at(s + e * W2 * .4, -hw + .1, y)}, {ux * e, 0, uz * e}, c); }
      const int n = std::max(2, (int)std::lround((2 * hw - 1) / 3.2) + 1); for (int k = 0; k < n; k++) { const double o = -hw + .5 + (2 * hw - 1) * k / (n - 1); for (double s = 0; s < L - 1e-6; s += step * 2) { const double s1 = jsMin(L, s + step * 2), y0 = d(s) - D * .8, y1 = d(s1) - D * .8; quad({at(s, o - W2, y0), at(s1, o - W2, y1), at(s1, o + W2, y1), at(s, o + W2, y0)}, {0, -1, 0}, c); for (int e : {-1, 1}) quad({at(s, o + e * W2 * .4, y0), at(s1, o + e * W2 * .4, y1), at(s1, o + e * W2 * .4, d(s1)), at(s, o + e * W2 * .4, d(s))}, n0(e), c); } }
    }
  }
  if (style.kind == "stone") {
    for (const Arch& q : arches) {
      double round_ = 0;
      for (double s = q.a; s < q.b - 1e-6; s += step / 2) {
        const double s1 = jsMin(q.b, s + step / 2);
        if (style.arcade && buried(q, (s + s1) / 2)) continue;   // no soffit inside a quay
        quad({at(s, -hw, intrados(q, s)), at(s1, -hw, intrados(q, s1)), at(s1, hw, intrados(q, s1)), at(s, hw, intrados(q, s))}, {0, -1, 0}, lighter(stone, ROUND_VAULTS ? 0.8 : 0.6));
        if (ROUND_VAULTS) { const size_t v0 = out.positions.size() / 3 - 4; const double y0 = intrados(q, s), y1 = intrados(q, s1), l = std::hypot(s1 - s, y1 - y0);   // (port) rounded, its stones laid along the curve: shaders/under.gdshaderinc
          const auto nr = [&](double t) { const double e = 0.05, d = (intrados(q, jsMin(q.b, t + e)) - intrados(q, jsMax(q.a, t - e))) / jsMax(1e-6, jsMin(q.b, t + e) - jsMax(q.a, t - e)), k = std::hypot(1.0, d); return V3{ux * d / k, -1 / k, uz * d / k}; };
          for (size_t i = 0; i < 4; i++) { const double X = out.positions[(v0 + i) * 3], Z = out.positions[(v0 + i) * 3 + 2]; const V3 A = at(s, 0, 0); const double t = (X - A[0]) * ux + (Z - A[2]) * uz, o = (X - A[0]) * vx + (Z - A[2]) * vz; const bool far_ = t > (s1 - s) / 2; const V3 N = nr(far_ ? s1 : s); out.uvs[(v0 + i) * 2] = 100 + round_ + (far_ ? l : 0); out.uvs[(v0 + i) * 2 + 1] = o + 40; for (int c = 0; c < 3; c++) out.normals[(v0 + i) * 3 + c] = N[c]; } round_ += l; }
      }
    }
  }
  if (style.arcade) for (const Arch& q : arches)   // ...and walled up at the quay's face, from under the river to the soffit
    for (double s = q.a + step; s < q.b - 1e-6; s += step) {
      const bool was = buried(q, s - step), is = buried(q, s);
      if (was == is) continue;
      const double dir = is ? -1 : 1, y0 = q.spring - 2, y1 = intrados(q, s);
      quad({at(s, -hw, y0), at(s, hw, y0), at(s, hw, y1), at(s, -hw, y1)}, {ux * dir, 0, uz * dir}, lighter(stone, 0.8));
    }
  if (style.kind == "iron") {
    const double nr = jsMax(2, style.ribs ? *style.ribs : 4);
    for (const Arch& q : arches) {
      for (double r = 0; r < nr; r++) {
        const double o = -hw + 0.5 + ((2 * hw - 1) * r) / (nr - 1);
        const bool outer = r == 0 || r == nr - 1;
        const double k = jsMax(8, jsRound((q.b - q.a) / 1.5));
        std::optional<V3> prev;
        for (double i = 0; i <= k; i++) {
          const double s = q.a + ((q.b - q.a) * i) / k;
          const V3 p = at(s, o, intrados(q, s));
          if (prev) member(out, *prev, p, outer ? 0.32 : 0.26, iron);
          if (outer && std::fmod(i, 2.0) == 0 && i > 0 && i < k) {
            const double d = top(s) - 0.95;
            if (d - p[1] > 0.3) member(out, p, at(s, o, d), 0.07, iron);
          }
          prev = p;
        }
      }
    }
  }
  // ---- piers
  for (const Pier& p : piers) {
    const double a = p.s - p.w / 2;
    const double bb = p.s + p.w / 2;
    const double g = under(p.s) - 0.5;
    const double yTop = style.kind == "iron" ? top(p.s) - 0.95 : p.spring;
    for (auto [s, dir] : {std::pair<double, double>{a, -1}, {bb, 1}}) quad({at(s, -hw, g), at(s, hw, g), at(s, hw, yTop), at(s, -hw, yTop)}, {ux * dir, 0, uz * dir}, lighter(stone, 0.85));
    if (style.kind == "iron") for (double side : {-1.0, 1.0}) quad({at(a, side * hw, g), at(bb, side * hw, g), at(bb, side * hw, yTop), at(a, side * hw, yTop)}, n0(side), stone);
    if (!style.cutwater.empty() && style.cutwater != "none") {
      for (double side : {-1.0, 1.0}) {
        const double y1 = style.cutwaterTop ? p.spring + *style.cutwaterTop * p.rise.value_or(4) : jsMin(yTop, p.spring + 1.2);
        const double capH = style.capTop ? *style.capTop * p.rise.value_or(4) : p.w * 0.55;
        if (style.cutwater == "pointed") {
          const XZ tip = W(p.s, side * (hw + p.w * 0.85)), l = W(a, side * hw), r = W(bb, side * hw);
          for (const auto& uv : {std::pair<XZ, XZ>{l, tip}, {tip, r}}) {
            const XZ u = uv.first, v = uv.second;
            const double nx = -(v.z - u.z) * side, nz = (v.x - u.x) * side, ln = jsOr1(jsHypot({nx, nz}));
            quad({V3{u.x, g, u.z}, V3{v.x, g, v.z}, V3{v.x, y1, v.z}, V3{u.x, y1, u.z}}, {nx / ln, 0, nz / ln}, stone);
          }
          const XZ apex = W(p.s, side * hw);
          // (the cap's two faces, each lit by its own normal; a coping course round its foot)
          for (const auto& uv : {std::pair<XZ, XZ>{l, tip}, {tip, r}}) {
            const XZ u = uv.first, v = uv.second;
            const double e1x = v.x - u.x, e1z = v.z - u.z, e2x = apex.x - u.x, e2z = apex.z - u.z;
            double cx = -e1z * capH, cy = e1z * e2x - e1x * e2z, cz = e1x * capH;
            if (cy < 0) { cx = -cx; cy = -cy; cz = -cz; }
            const double cl = jsOr1(std::hypot(cx, cy, cz));
            quad({V3{u.x, y1, u.z}, V3{v.x, y1, v.z}, V3{apex.x, y1 + capH, apex.z}, V3{apex.x, y1 + capH, apex.z}}, {cx / cl, cy / cl, cz / cl}, lighter(stone, 0.92));
            if (!style.capTop) continue;
            const double fx = -e1z * side, fz = e1x * side, fl = jsOr1(jsHypot({fx, fz})), px = fx / fl * 0.1, pz = fz / fl * 0.1;
            quad({V3{u.x + px, y1 - 0.3, u.z + pz}, V3{v.x + px, y1 - 0.3, v.z + pz}, V3{v.x + px, y1, v.z + pz}, V3{u.x + px, y1, u.z + pz}}, {fx / fl, 0, fz / fl}, lighter(stone, 1.06));
            quad({V3{u.x, y1, u.z}, V3{v.x, y1, v.z}, V3{v.x + px, y1, v.z + pz}, V3{u.x + px, y1, u.z + pz}}, {0, 1, 0}, lighter(stone, 1.06));
          }
          if (style.hydroScale && (&p == &piers.front() || &p == &piers.back())) {   // the flood gauge: a dark board, a pale tick every metre
            const XZ u = side < 0 ? l : tip, v = side < 0 ? tip : r;
            const XZ A0{u.x + (v.x - u.x) * 0.55, u.z + (v.z - u.z) * 0.55}, A1{u.x + (v.x - u.x) * 0.62, u.z + (v.z - u.z) * 0.62};
            const double nx = -(v.z - u.z) * side, nz = (v.x - u.x) * side, ln = jsOr1(jsHypot({nx, nz})), ox = nx / ln * 0.03, oz = nz / ln * 0.03, wl = g + 0.5;
            quad({V3{A0.x + ox, wl, A0.z + oz}, V3{A1.x + ox, wl, A1.z + oz}, V3{A1.x + ox, y1 - 0.4, A1.z + oz}, V3{A0.x + ox, y1 - 0.4, A0.z + oz}}, {nx / ln, 0, nz / ln}, Rgb{0.12, 0.13, 0.15});
            for (double y = wl + 1; y < y1 - 0.5; y += 1) quad({V3{A0.x + ox * 2, y, A0.z + oz * 2}, V3{A1.x + ox * 2, y, A1.z + oz * 2}, V3{A1.x + ox * 2, y + 0.07, A1.z + oz * 2}, V3{A0.x + ox * 2, y + 0.07, A0.z + oz * 2}}, {nx / ln, 0, nz / ln}, Rgb{0.85, 0.85, 0.8});
          }
        } else {
          const double R = p.w / 2;
          const double seg = 8;
          for (double i = 0; i < seg; i++) {
            const double t0 = (M_PI * i) / seg, t1 = (M_PI * (i + 1)) / seg;
            const XZ c0 = W(p.s - jsCos(t0) * R, side * (hw + jsSin(t0) * R)), c1 = W(p.s - jsCos(t1) * R, side * (hw + jsSin(t1) * R));
            const double tm = (t0 + t1) / 2;
            const V3 nrm{-jsCos(tm) * ux + jsSin(tm) * side * vx, 0, -jsCos(tm) * uz + jsSin(tm) * side * vz};
            quad({V3{c0.x, g, c0.z}, V3{c1.x, g, c1.z}, V3{c1.x, y1, c1.z}, V3{c0.x, y1, c0.z}}, nrm, stone);
            const XZ k0 = W(p.s - jsCos(t0) * R * 0.5, side * (hw + jsSin(t0) * R * 0.5)), k1 = W(p.s - jsCos(t1) * R * 0.5, side * (hw + jsSin(t1) * R * 0.5));
            quad({V3{c0.x, y1, c0.z}, V3{c1.x, y1, c1.z}, V3{k1.x, y1 + R * 0.45, k1.z}, V3{k0.x, y1 + R * 0.45, k0.z}}, {nrm[0] * 0.6, 0.8, nrm[2] * 0.6}, lighter(stone, 0.92));
          }
        }
        if (style.niches) {
          const double ny0 = y1 + p.w * 0.7;
          const double ny1 = jsMin(top(p.s) - 1.2, ny0 + 2.6);
          if (ny1 - ny0 > 1) {
            const double w = p.w * 0.22;
            quad({at(p.s - w, side * (hw + 0.04), ny0), at(p.s + w, side * (hw + 0.04), ny0), at(p.s + w, side * (hw + 0.04), ny1), at(p.s - w, side * (hw + 0.04), ny1)}, n0(side), Rgb{0.32, 0.3, 0.27});
          }
        }
        if (style.pilasters && style.kind == "stone") {
          const double y0 = y1 + capH * 0.85, yp = top(p.s) - 0.45;
          if (yp - y0 > 0.5) blockAt(out, W(p.s, side * hw), y0, yp, p.w * 0.8 / 2, 0.14, ux, uz, lighter(stone, 1.03));
        }
        if (style.medallions) {
          const double y = (top(p.s) + p.spring + (arches.empty() ? 2 : arches[0].rise) * 0.5) / 2;
          wreath(out, W(p.s, side * hw), y, side, vx, vz, stone);   // (port: carved, not a gold disc)
        }
        if (style.bastions) {
          const double R = jsMin(p.w * 0.45, 2.4);
          const double seg = 10;
          const double yb = jsMax(y1 + p.w * 0.5, top(p.s) - 3.2);
          const double yt = top(p.s);
          for (double i = 0; i < seg; i++) {
            const double t0 = (M_PI * i) / seg, t1 = (M_PI * (i + 1)) / seg;
            const XZ c0 = W(p.s - jsCos(t0) * R, side * (hw + jsSin(t0) * R)), c1 = W(p.s - jsCos(t1) * R, side * (hw + jsSin(t1) * R));
            const double tm = (t0 + t1) / 2;
            const V3 nrm{-jsCos(tm) * ux + jsSin(tm) * side * vx, 0, -jsCos(tm) * uz + jsSin(tm) * side * vz};
            quad({V3{c0.x, yb, c0.z}, V3{c1.x, yb, c1.z}, V3{c1.x, yt, c1.z}, V3{c0.x, yt, c0.z}}, nrm, stone);
            const XZ cc = W(p.s, side * hw);
            quad({V3{cc.x, yt, cc.z}, V3{c0.x, yt, c0.z}, V3{c1.x, yt, c1.z}, V3{cc.x, yt, cc.z}}, {0, 1, 0}, Rgb{0.62, 0.6, 0.56});
            const XZ k0 = W(p.s - jsCos(t0) * (R - 0.35), side * (hw + jsSin(t0) * (R - 0.35))), k1 = W(p.s - jsCos(t1) * (R - 0.35), side * (hw + jsSin(t1) * (R - 0.35)));
            quad({V3{c0.x, yt, c0.z}, V3{c1.x, yt, c1.z}, V3{c1.x, yt + 1.05, c1.z}, V3{c0.x, yt + 1.05, c0.z}}, nrm, stone);
            quad({V3{k0.x, yt, k0.z}, V3{k1.x, yt, k1.z}, V3{k1.x, yt + 1.05, k1.z}, V3{k0.x, yt + 1.05, k0.z}}, {-nrm[0], 0, -nrm[2]}, stone);
            quad({V3{c0.x, yt + 1.05, c0.z}, V3{c1.x, yt + 1.05, c1.z}, V3{k1.x, yt + 1.05, k1.z}, V3{k0.x, yt + 1.05, k0.z}}, {0, 1, 0}, lighter(stone, 1.05));
          }
        }
      }
    }
  }
  // ---- a girder's river piers
  if (style.kind == "girder" && (style.pierAt || (style.span && *style.span != 0))) {
    double total = 0;
    for (const Open& q : spans) total = total + (q.b - q.a);
    std::vector<double> pierS;
    if (style.pierAt) {
      for (double f : *style.pierAt) pierS.push_back(f * L);
    } else {
      for (const Open& q : spans) {
        const double m = jsRound(((q.b - q.a) / jsMax(total, 1)) * (total / *style.span));
        for (double i = 1; i < m; i++) pierS.push_back(q.a + ((q.b - q.a) * i) / m);
      }
    }
    for (double s : pierS) {
      const double y1 = top(s) - depthOr24 + 0.05;
      const double g = under(s) - 0.5;
      if (y1 - g < 1) continue;
      const Rgb pc = style.ironConcrete ? lighter(CONCRETE, 0.92) : lighter(LIMESTONE, 0.85);
      const XZ c = W(s, 0);
      blockAt(out, c, g, y1, 0.9, jsMax(1, hw * 0.72), ux, uz, pc);
      for (double side : {-1.0, 1.0}) {
        const double seg = 8;
        for (double i = 0; i < seg; i++) {
          const double t0 = (M_PI * i) / seg, t1 = (M_PI * (i + 1)) / seg;
          const double o = side * jsMax(1, hw * 0.72);
          const XZ p0 = W(s - jsCos(t0) * 0.9, o + side * jsSin(t0) * 0.9), p1 = W(s - jsCos(t1) * 0.9, o + side * jsSin(t1) * 0.9);
          const double tm = (t0 + t1) / 2;
          quad({V3{p0.x, g, p0.z}, V3{p1.x, g, p1.z}, V3{p1.x, y1, p1.z}, V3{p0.x, y1, p0.z}}, {-jsCos(tm) * ux + jsSin(tm) * side * vx, 0, -jsCos(tm) * uz + jsSin(tm) * side * vz}, pc);
        }
      }
      if (style.figures) figure(out, W(s, -jsMax(1, hw * 0.72) - 0.6), g + 2.6, 3.2, BRONZE, ux, uz);
    }
  }
  if (style.figures && style.kind != "girder") {
    for (const Pier& p : piers) {
      for (double side : {-1.0, 1.0}) {
        const double y0 = p.spring + 1.2 + p.w * 0.4;
        blockAt(out, W(p.s, side * (hw + p.w * 0.25)), y0 - 0.5, y0, p.w * 0.28, p.w * 0.28, ux, uz, stone);
        figure(out, W(p.s, side * (hw + p.w * 0.25)), y0, 3.4, BRONZE, ux, uz);
      }
    }
  }
  if (style.horsemen) {
    for (double s : {1.5, L - 1.5}) {
      for (double side : {-1.0, 1.0}) {
        const XZ c = W(s, side * (hw - 1.4));
        const double g = top(s);
        blockAt(out, c, g, g + 2.4, 2.1, 1.1, ux, uz, stone);
        blockAt(out, c, g + 2.4, g + 2.65, 2.25, 1.25, ux, uz, lighter(stone, 1.06));
        const double inward = s < L / 2 ? 1 : -1;
        auto P = [&](double a, double o, double y) -> V3 { return {c.x + ux * a * inward + vx * o, g + 2.65 + y, c.z + uz * a * inward + vz * o}; };
        member(out, P(-1, 0, 1.15), P(0.85, 0, 1.3), 0.38, BRONZE);
        member(out, P(0.85, 0, 1.3), P(1.35, 0, 2.05), 0.2, BRONZE);
        member(out, P(1.35, 0, 2.05), P(1.75, 0, 1.85), 0.13, BRONZE);
        for (double o : {-0.22, 0.22}) {
          member(out, P(-0.85, o, 1.05), P(-0.95, o, 0), 0.09, BRONZE);
          member(out, P(0.75, o, 1.05), P(0.85, o, 0), 0.09, BRONZE);
        }
        member(out, P(-0.05, 0, 1.55), P(0.05, 0, 2.4), 0.2, BRONZE);
        member(out, P(0.05, 0, 2.4), P(0.05, 0, 2.7), 0.13, BRONZE);
      }
    }
  }
  if (style.nymphs) {
    for (double side : {-1.0, 1.0}) {
      const double midS = L / 2;
      const double o = side * (hw + 0.12);
      disc(out, W(midS, o), top(midS) - 1.6, 1.3, side, vx, vz, GOLD);
      disc(out, W(midS, o + side * 0.04), top(midS) - 1.6, 0.85, side, vx, vz, lighter(iron, 1.2));
      for (double dir : {-1.0, 1.0}) {
        member(out, at(midS + dir * 1.6, o, top(midS) - 1.7), at(midS + dir * 4.2, o, top(midS) - 1.1), 0.22, GOLD);
        member(out, at(midS + dir * 4.2, o, top(midS) - 1.1), at(midS + dir * 5, o, top(midS) - 0.8), 0.14, GOLD);
        member(out, at(midS + dir * 1.8, o, top(midS) - 2.3), at(midS + dir * 7.5, o, top(midS) - 1.6), 0.09, GOLD);
      }
    }
  }
  if (std::getenv("GP_BRIDGE_PRINT") && b.name) {   // where the piers and the deck came out, for whoever places a statue
    std::fprintf(stderr, "[bridge] %s O %.2f,%.2f u %.4f,%.4f L %.1f hw %.2f top %.2f %.2f %.2f", b.name->c_str(), O.x, O.z, ux, uz, L, hw, top(0), top(L / 2), top(L));
    for (const Pier& p : piers) std::fprintf(stderr, " | s %.1f w %.1f spring %.2f top %.2f under %.2f", p.s, p.w, p.spring, top(p.s), under(p.s));
    std::fprintf(stderr, "\n");
  }
  // ---- the deck's own top
  auto low = [&](double s) -> double {
    const size_t i = (size_t)jsMax(0, jsMin(nD - 1, jsRound(s)));
    const double v = lowBins[i];
    return std::isfinite(v) ? v : top(s) - 0.15;
  };
  for (double s = 0; s < L - 1e-6; s += 1) {
    const double s1 = jsMin(L, s + 1);
    quad({at(s, -hw, low(s) - 0.08), at(s1, -hw, low(s1) - 0.08), at(s1, hw, low(s1) - 0.08), at(s, hw, low(s) - 0.08)}, {0, 1, 0}, style.timber ? Rgb{0.5, 0.47, 0.42} : DECK_TOP);
  }
  if (style.timber) {
    for (double s = 0.3; s < L - 0.05; s += 0.3) {
      quad({at(s, -hw, low(s) - 0.07), at(s + 0.035, -hw, low(s) - 0.07), at(s + 0.035, hw, low(s) - 0.07), at(s, hw, low(s) - 0.07)}, {0, 1, 0}, Rgb{0.3, 0.26, 0.21});
    }
  }
  // ---- the cornice, the parapets, the mascarons
  const std::string para = style.parapet.empty() ? "stone" : style.parapet;
  for (double side : {-1.0, 1.0}) {
    const double o = side * hw;
    const double pr = side * 0.28;
    if (style.kind != "girder") {
      for (double s = 0; s < L - 1e-6; s += 1) {
        const double s1 = jsMin(L, s + 1);
        const Rgb c = lighter(style.kind == "iron" && archAt(s + 0.5) ? iron : stone, 1.04);
        quad({at(s, o + pr, top(s) - 0.45), at(s1, o + pr, top(s1) - 0.45), at(s1, o + pr, top(s1) - 0.05), at(s, o + pr, top(s) - 0.05)}, n0(side), c);
        quad({at(s, o, top(s) - 0.05), at(s1, o, top(s1) - 0.05), at(s1, o + pr, top(s1) - 0.05), at(s, o + pr, top(s) - 0.05)}, {0, 1, 0}, c);
        quad({at(s, o, top(s) - 0.45), at(s1, o, top(s1) - 0.45), at(s1, o + pr, top(s1) - 0.45), at(s, o + pr, top(s) - 0.45)}, {0, -1, 0}, lighter(c, 0.7));
      }
    }
    if (style.mascarons) {
      std::vector<masks::Spot> heads;   // (port: the modelled heads, drawn near the rider by statues_port.cpp; the block stays inside each)
      for (double s = 0.6; s < L - 0.5; s += 1.1) {
        const XZ c = W(s, o + side * 0.18), face = W(s, o);
        const double y = top(s) - 0.72;
        heads.push_back({face.x, top(s) - 0.45, face.z, vx * side, vz * side, (int)(((long)jsRound((s - 0.6) / 1.1) * 7 + (side > 0 ? 3 : 0)) % 11)});
        blockAt(out, W(s, o + side * 0.08), y - 0.22, y + 0.24, 0.13, 0.1, ux, uz, lighter(stone, 0.8));   // (inside the head, and all there is far off)
      }
      masks::put((b.name ? *b.name : std::string("?")) + (side > 0 ? "+" : "-") + std::to_string((long)O.x) + "," + std::to_string((long)O.z), std::move(heads));
    }
    const double inner = o - side * 0.35;
    if (para == "locks") {
      const double tag = 21.0 / 64;
      for (double s = 0; s < L - 1e-6; s += 1) {
        const double s1 = jsMin(L, s + 1);
        for (double f : {1.0, -1.0}) {
          const double off = o - side * 0.05 + f * side * 0.03;
          quad({at(s, off, top(s) + 0.12), at(s1, off, top(s1) + 0.12), at(s1, off, top(s1) + 0.98), at(s, off, top(s) + 0.98)}, n0(f * side), Rgb{0.64, 0.54, 0.38}, tag);
        }
      }
      for (double s = 0; s < L - 1e-6; s += 1) {
        const double s1 = jsMin(L, s + 1);
        quad({at(s, o - side * 0.12, top(s) + 1.02), at(s1, o - side * 0.12, top(s1) + 1.02), at(s1, o + side * 0.02, top(s1) + 1.02), at(s, o + side * 0.02, top(s) + 1.02)}, {0, 1, 0}, iron);
        quad({at(s, o + side * 0.02, top(s) + 0.96), at(s1, o + side * 0.02, top(s1) + 0.96), at(s1, o + side * 0.02, top(s1) + 1.02), at(s, o + side * 0.02, top(s) + 1.02)}, n0(side), iron);
      }
      for (double s = 0; s <= L; s += 2.4) blockAt(out, W(s, o - side * 0.05), top(s), top(s) + 1.04, 0.05, 0.06, ux, uz, iron);
    } else if (para == "iron") {
      for (double s = 0; s < L - 1e-6; s += 1) {
        const double s1 = jsMin(L, s + 1);
        for (double y : {0.1, 1.0}) {
          quad({at(s, o - side * 0.05, top(s) + y), at(s1, o - side * 0.05, top(s1) + y), at(s1, o - side * 0.05, top(s1) + y + 0.06), at(s, o - side * 0.05, top(s) + y + 0.06)}, n0(side), iron);
        }
        for (double t = s; t < s1 - 1e-6; t += 0.14) {
          const XZ c = W(t, o - side * 0.05);
          quad({V3{c.x - ux * 0.012, top(t) + 0.1, c.z - uz * 0.012}, V3{c.x + ux * 0.012, top(t) + 0.1, c.z + uz * 0.012}, V3{c.x + ux * 0.012, top(t) + 1.0, c.z + uz * 0.012}, V3{c.x - ux * 0.012, top(t) + 1.0, c.z - uz * 0.012}}, n0(side), iron);
        }
      }
      for (double s = 0; s <= L; s += 2.4) blockAt(out, W(s, o - side * 0.05), top(s), top(s) + 1.08, 0.05, 0.05, ux, uz, iron);
    } else {
      for (double s = 0; s < L - 1e-6; s += 1) {
        const double s1 = jsMin(L, s + 1);
        const bool solid = para == "stone";
        const double h0 = solid ? 1.0 : 0.22;
        quad({at(s, o, top(s)), at(s1, o, top(s1)), at(s1, o, top(s1) + h0), at(s, o, top(s) + h0)}, n0(side), stone);
        quad({at(s, inner, top(s)), at(s1, inner, top(s1)), at(s1, inner, top(s1) + h0), at(s, inner, top(s) + h0)}, n0(-side), lighter(stone, 0.95));
        if (!solid) {
          for (double t = s + 0.16; t < s1; t += 0.33) {
            const XZ c = W(t, o - side * 0.17);
            baluster(out, c, top(t) + 0.22, top(t) + 0.86, ux, uz, stone);
          }
        }
        const double y = top(s) + (solid ? 1.0 : 0.86);
        const double y1 = top(s1) + (solid ? 1.0 : 0.86);
        quad({at(s, o + side * 0.04, y + 0.13), at(s1, o + side * 0.04, y1 + 0.13), at(s1, inner - side * 0.04, y1 + 0.13), at(s, inner - side * 0.04, y + 0.13)}, {0, 1, 0}, lighter(stone, 1.06));
        if (!solid) {
          quad({at(s, o + side * 0.04, y), at(s1, o + side * 0.04, y1), at(s1, o + side * 0.04, y1 + 0.13), at(s, o + side * 0.04, y + 0.13)}, n0(side), lighter(stone, 1.03));
          quad({at(s, inner - side * 0.04, y), at(s1, inner - side * 0.04, y1), at(s1, inner - side * 0.04, y1 + 0.13), at(s, inner - side * 0.04, y + 0.13)}, n0(-side), lighter(stone, 1.03));
          quad({at(s, o + side * 0.04, y), at(s1, o + side * 0.04, y1), at(s1, inner - side * 0.04, y1), at(s, inner - side * 0.04, y)}, {0, -1, 0}, lighter(stone, 0.8));
        }
      }
      if (para == "balustrade") {
        for (double s = 0; s <= L; s += 4) blockAt(out, W(s, o - side * 0.18), top(s), top(s) + 1.02, 0.3, 0.24, ux, uz, lighter(stone, 1.02));
      }
    }
  }
  // ---- lamps
  const std::string lamp = style.lamps.empty() ? "lantern" : style.lamps;
  if (lamp != "none") {
    std::vector<double> spots;  // a Set in insertion order
    auto addSpot = [&](double v) { if (std::find(spots.begin(), spots.end(), v) == spots.end()) spots.push_back(v); };
    addSpot(2); addSpot(L - 2);
    for (const Pier& p : piers) addSpot(p.s);
    std::vector<double> sorted = spots;
    std::sort(sorted.begin(), sorted.end());
    const double every = lamp == "candelabra" && style.pylons ? 12 : 22;
    for (size_t i = 1; i < sorted.size(); i++) {
      const double gap = sorted[i] - sorted[i - 1];
      const double k = std::floor(gap / every);
      for (double j = 1; j <= k; j++) addSpot(sorted[i - 1] + (gap * j) / (k + 1));
    }
    for (double s : spots) {
      if (style.pylons && (s < PYLON_END_LAMPS_OFF || s > L - PYLON_END_LAMPS_OFF)) continue;
      for (double side : {-1.0, 1.0}) {
        const double off = side * (hw - (para == "iron" ? 0.35 : 0.18));
        lampAt(out, W(s, off), top(s) + (para == "iron" ? 0 : 1.02), lamp, iron);
      }
    }
  }
  // ---- Bir-Hakeim's upper deck
  if (style.metroDeck) {
    const double height = (*style.metroDeck)[0], width = (*style.metroDeck)[1];
    const double hwm = width / 2;
    std::optional<double> archC;
    if (style.metroArch) {
      for (size_t k = 0; k < spans.size(); k++) {
        const Open& q = spans[k];
        if (!q.wet && k > 0 && spans[k - 1].wet && k + 1 < spans.size() && spans[k + 1].wet) { archC = (q.a + q.b) / 2 + *style.metroArch; break; }
      }
    }
    if (archC) {
      const double c = *archC, h2 = MA_length / 2, r = MA_span / 2;
      double yb = INFINITY;
      for (double s = c - h2; s <= c + h2; s += 0.5) yb = jsMin(yb, top(s));
      yb -= 0.1;
      const double yd = jsMax(jsMax(top(c - h2), top(c)), top(c + h2)) + height;
      const double yt = yd + MA_attic;
      const Rgb st = lighter(stone, 1.04);
      auto archY = [&](double s) -> double { return yb + MA_spring + MA_rise * std::sqrt(jsMax(0, 1 - (s - c) * (s - c) / (r * r))); };
      const double dsA = 0.25;
      for (double side : {-1.0, 1.0}) {
        const double o = side * MA_half;
        for (double s = c - h2; s < c + h2 - 1e-6; s += dsA) {
          const double s1 = jsMin(c + h2, s + dsA);
          const double m = (s + s1) / 2;
          const double y0 = std::fabs(m - c) < r ? archY(m) : yb;
          quad({at(s, o, y0), at(s1, o, y0), at(s1, o, yd), at(s, o, yd)}, n0(side), st);
          if (std::fabs(m - c) < r + MA_ring) {
            auto rr = [&](double ss) -> double { return jsMin(yd - MA_cornice, yb + MA_spring + (MA_rise + MA_ring) * std::sqrt(jsMax(0, 1 - (ss - c) * (ss - c) / ((r + MA_ring) * (r + MA_ring))))); };
            const double lo0 = std::fabs(s - c) < r ? archY(s) : yb + MA_spring, lo1 = std::fabs(s1 - c) < r ? archY(s1) : yb + MA_spring;
            quad({at(s, o + side * MA_proud, lo0), at(s1, o + side * MA_proud, lo1), at(s1, o + side * MA_proud, rr(s1)), at(s, o + side * MA_proud, rr(s))}, n0(side), lighter(stone, 1.1));
          }
        }
        blockAt(out, W(c, side * (MA_half - MA_atticT / 2 + MA_proud)), yd, yt, h2, MA_atticT / 2, ux, uz, st);
        blockAt(out, W(c, o), yd - MA_cornice, yd, h2 + 0.3, 0.3, ux, uz, lighter(stone, 0.95));
        blockAt(out, W(c, o), yt - MA_cornice, yt, h2 + 0.3, 0.3, ux, uz, lighter(stone, 0.95));
        blockAt(out, W(c, side * (MA_half - MA_atticT / 2 + MA_proud)), yt, yt + MA_crest1, MA_crest0 / 2, MA_atticT / 2, ux, uz, st);
      }
      for (double s = c - r; s < c + r - 1e-6; s += dsA) {
        const double s1 = jsMin(c + r, s + dsA);
        quad({at(s, -MA_half, archY(s)), at(s1, -MA_half, archY(s1)), at(s1, MA_half, archY(s1)), at(s, MA_half, archY(s))}, {0, -1, 0}, lighter(stone, 0.7));
      }
      for (double dir : {-1.0, 1.0}) {
        const double sIn = c + dir * r, sOut = c + dir * h2;
        const double sm = (sIn + sOut) / 2, ha = std::fabs(sOut - sIn) / 2;
        for (double side : {-1.0, 1.0}) {
          const double oc = side * (MA_passW / 2 + MA_half) / 2, hc = (MA_half - MA_passW / 2) / 2;
          blockAt(out, W(sm, oc), yb, yb + MA_spring, ha, hc, ux, uz, st);
        }
        quad({at(sIn, -MA_passW / 2, yb + MA_passH), at(sIn, MA_passW / 2, yb + MA_passH), at(sOut, MA_passW / 2, yb + MA_passH), at(sOut, -MA_passW / 2, yb + MA_passH)}, {0, -1, 0}, lighter(stone, 0.7));
        quad({at(sOut, -MA_half, yb + MA_spring), at(sOut, MA_half, yb + MA_spring), at(sOut, MA_half, yd), at(sOut, -MA_half, yd)}, {ux * dir, 0, uz * dir}, st);
        quad({at(sOut, -MA_passW / 2, yb + MA_passH), at(sOut, MA_passW / 2, yb + MA_passH), at(sOut, MA_passW / 2, yb + MA_spring), at(sOut, -MA_passW / 2, yb + MA_spring)}, {ux * dir, 0, uz * dir}, st);
      }
    }
    for (double s = 2; s <= L - 2 + 1e-6; s += 4) {
      if (archC && std::fabs(s - *archC) < MA_length / 2 + 0.5) continue;
      for (double side : {-1.0, 1.0}) {
        const XZ c = W(s, side * (hwm - 0.4));
        blockAt(out, c, top(s), top(s) + height, 0.18, 0.18, ux, uz, iron);
        if (s + 4 <= L - 2 + 1e-6) {
          const double nn = 6;
          std::optional<V3> prev;
          for (double k = 0; k <= nn; k++) {
            const double t = k / nn;
            const double ss = s + 4 * t;
            const V3 p = at(ss, side * (hwm - 0.4), top(ss) + height - 1.1 + jsSin(M_PI * t) * 0.8);
            if (prev) member(out, *prev, p, 0.07, iron);
            prev = p;
          }
        }
      }
    }
    for (double s = 0; s < L - 1e-6; s += 1) {
      const double s1 = jsMin(L, s + 1);
      quad({at(s, -hwm, top(s) + height), at(s1, -hwm, top(s1) + height), at(s1, hwm, top(s1) + height), at(s, hwm, top(s) + height)}, {0, -1, 0}, lighter(iron, 0.8));
      for (double side : {-1.0, 1.0}) quad({at(s, side * hwm, top(s) + height), at(s1, side * hwm, top(s1) + height), at(s1, side * hwm, top(s1) + height + 0.9), at(s, side * hwm, top(s) + height + 0.9)}, n0(side), iron);
      quad({at(s, -hwm, top(s) + height + 0.9), at(s1, -hwm, top(s1) + height + 0.9), at(s1, hwm, top(s1) + height + 0.9), at(s, hwm, top(s) + height + 0.9)}, {0, 1, 0}, lighter(iron, 1.2));
    }
  }
  // ---- the Pont Alexandre III's pylons
  if (style.pylons) {
    const double height = (*style.pylons)[0], width = (*style.pylons)[1];
    for (double s : {width / 2 + 0.5, L - width / 2 - 0.5}) {
      for (double side : {-1.0, 1.0}) {
        const XZ c = W(s, side * (hw + width / 2 - 0.6));
        const double g = top(s) - 1;
        blockAt(out, c, g, g + 1.6, width / 2 + 0.3, width / 2 + 0.3, ux, uz, lighter(stone, 0.95));
        blockAt(out, c, g + 1.6, g + height - 1.2, width / 2, width / 2, ux, uz, stone);
        blockAt(out, c, g + height - 1.2, g + height - 0.6, width / 2 + 0.25, width / 2 + 0.25, ux, uz, lighter(stone, 1.05));
        if (!PYLON_GROUPS) continue;
      }
    }
  }
}

// ---- the layer (bridge-structures.ts:362 bridgeStructuresLayer) ----
struct BridgeStructuresLayer {
  Terrain* terrain;
  Styles styles;
  StructureStyle overWater;
  std::vector<Water> water;
  std::function<bool(double)> covered;

  BridgeStructuresLayer(Terrain& t, const std::vector<WaterBody>& bodies, double drop, bool paris, std::function<bool(double)> covered_ = nullptr) : terrain(&t), covered(std::move(covered_)) {
    water = quays::prepareWater(bodies, t, drop);
    if (paris) { styles = parisBridges(); overWater = DEFAULT_OVER_WATER(); } else overWater = STEEL_OVER_WATER();
  }

  std::vector<TileMesh> build(const Near& near, const Rect& rect) {
    const WetAt wetAt = [&](double x, double z) -> std::optional<double> {
      std::optional<double> lv;
      for (const Water& w : water) {
        if (x < w.x0 || x > w.x1 || z < w.z0 || z > w.z1) continue;
        if (w.wet(x, z)) lv = !lv ? w.level : jsMin(*lv, w.level);
      }
      return lv;
    };
    MeshBuilder out;
    for (const PackedBridge& b : near.tile->bridges) {
      if (covered && covered(b.id)) continue;
      const std::vector<XZ> ring = unpackPoints(b.ring);
      if (b.lid) {
        double cx = 0, cz = 0;
        for (const XZ& q : ring) { cx += q.x; cz += q.z; }
        cx /= (double)ring.size(); cz /= (double)ring.size();
        if (cx >= rect.x0 && cx < rect.x1 && cz >= rect.z0 && cz < rect.z1) lidSlab(out, ring, *b.lid);
        continue;
      }
      if (b.name && RAIL_ARCHES().count(*b.name)) continue;  // railArch / rouelle: not ported
      double cx = 0, cz = 0;
      for (const XZ& q : ring) { cx += q.x; cz += q.z; }
      cx /= (double)ring.size(); cz /= (double)ring.size();
      if (cx < rect.x0 || cx >= rect.x1 || cz < rect.z0 || cz >= rect.z1) continue;
      if (!styles.empty() && !styleFor(b, styles) && rob::railOverbridge(out, ring, near.edges, near.rails, *terrain)) continue;
      buildStructure(out, b, ring, near.edges, *terrain, wetAt, styles, overWater);
    }
    std::vector<TileMesh> res;
    if (out.indices.empty()) return res;
    res.push_back({"bridges:" + near.key, 3, "cartoonBridge", std::move(out)});
    return res;
  }
};

}  // namespace bridges
}  // namespace geo
