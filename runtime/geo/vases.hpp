// vases.hpp — src/render/vases.ts: Versailles's ornamental vases (a smooth lathe on a square moulded pedestal, three profiles), placed from landmarks/versailles-vases.json,
// merged per 120 m cell and level of detail. Line-by-line, `// vases.ts:N` tags, TS names kept. The Babylon tail (new Mesh, cartoonMaterial, Vases.update's distance
// toggling) is the caller's; here `buildCells` hands back each cell's near and far MeshBuilder.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "projection.hpp"
#include "landmarks/models.hpp"

namespace geo {
namespace vases {

using Rgb3 = Rgb;
enum class Kind { campana, urn, handled };
enum class Material { marble, bronze, granite };

// vases.ts:44 tunables
struct Tunables {
  int SIDES = 24, SIDES_FAR = 10;
  double SINK = 0.15;
  double H_DEFAULT[3] = {1.6, 0.85, 1.5};  // marble, bronze, granite
  double PED_H = 1.3, PED_H_SMALL = 1.1, SMALL = 1.0;
  double PED_DIE = 0.82, PED_DIE_MIN = 0.3;
  double TURN_DEG = -21.7;
  int GADROONS = 16; double GADROON_DEPTH = 0.07;
  int HANDLE_SIDES = 6, HANDLE_SEGS = 8;
  double CELL = 120, NEAR = 90, FAR = 420;
};
inline const Tunables VASE;

inline Rgb3 hexc(const std::string& h) {
  std::string s; for (char ch : h) if (ch != '#') s += ch;
  auto byte = [&](size_t at) { return (double)std::stoi(s.substr(at, 2), nullptr, 16) / 255; };
  return {byte(0), byte(2), byte(4)};
}
inline Rgb3 shade(const Rgb3& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }

struct Colours { Rgb3 body, ped; double tag, pedTag; };
inline const Colours& coloursOf(Material m) {  // vases.ts:60
  static const Colours C[3] = {
    {hexc("#e6e1d5"), hexc("#d9d4c8"), surfaceTag("stucco"), surfaceTag("stucco")},
    {hexc("#4d4130"), hexc("#d9d4c8"), surfaceTag("copper"), surfaceTag("stucco")},
    {hexc("#9d978e"), hexc("#d9d4c8"), surfaceTag("granite"), surfaceTag("stucco")}};
  return C[(int)m];
}

struct PP { double r, y; bool crisp; };
struct Handle { double y0, y1, out, t; };
struct Profile { std::vector<PP> pts; bool hasGadroon = false; double g0 = 0, g1 = 0; bool hasHandle = false; Handle handle{0, 0, 0, 0}; };

inline const Profile& profileOf(Kind k) {  // vases.ts:80
  static const Profile P[3] = {
    {{{0.2, 0, true}, {0.2, 0.05, true}, {0.15, 0.075, false}, {0.105, 0.12, false}, {0.1, 0.165, true}, {0.145, 0.19, true}, {0.145, 0.225, true}, {0.2, 0.25, false},
      {0.29, 0.32, false}, {0.33, 0.4, true}, {0.345, 0.43, true}, {0.32, 0.46, true}, {0.335, 0.6, false}, {0.38, 0.77, false}, {0.43, 0.9, false}, {0.46, 0.95, true},
      {0.46, 1, true}, {0.4, 1, true}, {0.34, 0.9, false}, {0, 0.84, false}}, true, 0.25, 0.4, true, {0.33, 0.5, 0.1, 0.025}},
    {{{0.18, 0, true}, {0.18, 0.05, true}, {0.13, 0.07, false}, {0.085, 0.12, false}, {0.085, 0.15, true}, {0.125, 0.165, true}, {0.125, 0.19, true}, {0.11, 0.21, false},
      {0.19, 0.28, false}, {0.265, 0.4, false}, {0.285, 0.5, false}, {0.265, 0.6, false}, {0.2, 0.68, false}, {0.15, 0.72, true}, {0.15, 0.75, true}, {0.195, 0.76, true},
      {0.195, 0.79, true}, {0.165, 0.8, true}, {0.17, 0.835, false}, {0.12, 0.895, false}, {0.05, 0.925, true}, {0.065, 0.955, false}, {0.04, 0.99, false}, {0, 1, false}},
     true, 0.21, 0.38, true, {0.56, 0.73, 0.07, 0.02}},
    {{{0.2, 0, true}, {0.2, 0.05, true}, {0.14, 0.08, false}, {0.1, 0.14, false}, {0.1, 0.18, true}, {0.16, 0.205, true}, {0.16, 0.235, true}, {0.22, 0.29, false},
      {0.33, 0.44, false}, {0.36, 0.53, true}, {0.37, 0.56, true}, {0.35, 0.59, true}, {0.32, 0.72, false}, {0.27, 0.84, false}, {0.28, 0.92, false}, {0.33, 0.975, true},
      {0.33, 1, true}, {0.27, 1, true}, {0.22, 0.95, false}, {0, 0.88, false}}, true, 0.235, 0.53, true, {0.5, 0.95, 0.15, 0.035}}};
  return P[(int)k];
}

/** vases.ts:129 the vase kind a name (or, without one, the material) asks for. The TS regexes are matched as substrings of the lower-cased UTF-8 name. */
inline std::string lowerUtf8(const std::string& s) {
  // JS toLowerCase on the Latin-1 supplement: À-Þ (U+00C0-U+00DE, except ×) → +0x20, in UTF-8 C3 80..9E → C3 A0..BE
  std::string o = s;
  for (size_t i = 0; i < o.size(); i++) {
    const unsigned char c = (unsigned char)o[i];
    if (c < 0x80) o[i] = (char)std::tolower(c);
    else if (c == 0xC3 && i + 1 < o.size()) { const unsigned char d = (unsigned char)o[i + 1]; if (d >= 0x80 && d <= 0x9E && d != 0x97) o[i + 1] = (char)(d + 0x20); i++; }
  }
  return o;
}
inline Kind vaseKindFor(const std::string* name, Material material) {
  const std::string n = lowerUtf8(name ? *name : "");
  static const char* H[] = {"anses", "dauphin", "dragon", "protom", "satyre", "sir\xC3\xA8ne", "chim\xC3\xA8re", "boucs", "hures", "grima\xC3\xA7", "volutes", "m\xC3\xA9""dai"};
  static const char* U[] = {"douze", "canaux", "b\xC3\xA9lier", "termes", "raisins"};
  for (const char* h : H) if (n.find(h) != std::string::npos) return Kind::handled;
  for (const char* u : U) if (n.find(u) != std::string::npos) return Kind::urn;
  if (!n.empty()) return Kind::campana;
  return material == Material::bronze ? Kind::handled : material == Material::granite ? Kind::campana : Kind::urn;
}

// ---- mesh helpers
inline uint32_t vert(MeshBuilder& out, const V3& p, const V3& n, const Rgb3& c, double tag) {
  out.positions.insert(out.positions.end(), {p[0], p[1], p[2]}); out.normals.insert(out.normals.end(), {n[0], n[1], n[2]}); out.uvs.insert(out.uvs.end(), {0.0, 0.0});
  out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
  return (uint32_t)(out.positions.size() / 3 - 1);
}
/** a triangle wound to face its vertices' mean normal (as topiary.ts) */
inline void tri(MeshBuilder& out, uint32_t a, uint32_t b, uint32_t c) {
  const auto& P = out.positions; const auto& N = out.normals;
  const double ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2];
  const double bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2];
  const double cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx;
  if (cx * cx + cy * cy + cz * cz < 1e-14) return;
  const double mx = N[a * 3] + N[b * 3] + N[c * 3], my = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], mz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2];
  if (cx * mx + cy * my + cz * mz > 0) out.indices.insert(out.indices.end(), {a, c, b});
  else out.indices.insert(out.indices.end(), {a, b, c});
}
inline V3 norm(const V3& v) { double l = std::hypot(std::hypot(v[0], v[1]), v[2]); if (l == 0) l = 1; return {v[0] / l, v[1] / l, v[2] / l}; }

/** vases.ts:176 the profile's radius at height share y (linear between points; the outer surface only) */
inline double radiusAt(const std::vector<PP>& pts, double y) {
  for (size_t k = 0; k + 1 < pts.size(); k++) {
    const double r0 = pts[k].r, y0 = pts[k].y, r1 = pts[k + 1].r, y1 = pts[k + 1].y;
    if (y1 <= y0) break;
    if (y >= y0 && y <= y1) return r0 + ((r1 - r0) * (y - y0)) / (y1 - y0);
  }
  return pts[0].r;
}

/** vases.ts:228 the vase body: rings per profile point (two at a crisp one), smooth normals within each band, the bowl closed at its pole */
inline void revolve(MeshBuilder& out, double x, double y0, double z, double h, const Profile& prof, int sides, bool gad, double phase, const Rgb3& c, double tag) {
  const auto& pts = prof.pts;
  auto seg = [&](size_t k) -> std::array<double, 2> {
    const double dy = pts[k + 1].y - pts[k].y, dr = pts[k + 1].r - pts[k].r, l = std::hypot(dy, dr) == 0 ? 1 : std::hypot(dy, dr);
    return {dy / l, -dr / l};
  };
  const size_t nSeg = pts.size() - 1;
  auto tone = [&](double t) { return shade(c, 0.9 + 0.12 * t); };
  struct RingK { size_t k; std::array<double, 2> n; };
  std::vector<RingK> rings;
  for (size_t k = 0; k < pts.size(); k++) {
    const bool hasBelow = k > 0, hasAbove = k < nSeg;
    std::array<double, 2> below{0, 0}, above{0, 0};
    if (hasBelow) below = seg(k - 1);
    if (hasAbove) above = seg(k);
    if (pts[k].crisp || !hasBelow || !hasAbove) {
      if (hasBelow) rings.push_back({k, below});
      if (hasAbove) rings.push_back({k, above});
    } else {
      const double m0 = (below[0] + above[0]) / 2, m1 = (below[1] + above[1]) / 2, l = std::hypot(m0, m1) == 0 ? 1 : std::hypot(m0, m1);
      rings.push_back({k, {m0 / l, m1 / l}});
    }
  }
  std::vector<std::vector<uint32_t>> idx;
  for (const RingK& ring : rings) {
    const double r = pts[ring.k].r, yy = pts[ring.k].y;
    std::vector<uint32_t> row;
    const int count = r * h < 1e-4 ? 1 : sides;
    for (int j = 0; j < count; j++) {
      const double a = ((double)j / sides) * M_PI * 2 + phase, s = std::sin(a), co = std::cos(a);
      double rr = r * h, nt = 0;
      if (gad && count > 1 && yy > prof.g0 && yy < prof.g1) {
        const double w = std::sin((M_PI * (yy - prof.g0)) / (prof.g1 - prof.g0));
        const double g = VASE.GADROON_DEPTH * w, G = VASE.GADROONS;
        rr *= 1 - g + g * std::fabs(std::cos((G / 2) * a));
        nt = -g * (G / 2) * -std::sin((G / 2) * a) * jsSign(std::cos((G / 2) * a));
      }
      const V3 n = count == 1 ? V3{0, ring.n[1] >= 0 ? 1.0 : -1.0, 0} : norm({s * ring.n[0] + co * nt, ring.n[1], co * ring.n[0] - s * nt});
      row.push_back(vert(out, {x + s * rr, y0 + yy * h, z + co * rr}, n, tone(yy), tag));
    }
    idx.push_back(row);
  }
  for (size_t q = 0; q + 1 < idx.size(); q++) {
    if (rings[q].k == rings[q + 1].k) continue;  // the doubled ring of a crisp point: same positions, no band
    const auto& A = idx[q]; const auto& B = idx[q + 1];
    for (int j = 0; j < sides; j++) {
      const int j1 = (j + 1) % sides;
      if (A.size() == 1) tri(out, A[0], B[(size_t)j], B[(size_t)j1]);
      else if (B.size() == 1) tri(out, A[(size_t)j], A[(size_t)j1], B[0]);
      else { tri(out, A[(size_t)j], A[(size_t)j1], B[(size_t)j1]); tri(out, A[(size_t)j], B[(size_t)j1], B[(size_t)j]); }
    }
  }
  // the foot: a disc on the first ring's positions, facing down
  const auto& first = idx[0];
  if (first.size() > 1) {
    const uint32_t cen = vert(out, {x, y0, z}, {0, -1, 0}, tone(0), tag);
    std::vector<uint32_t> ring;
    for (uint32_t i : first) ring.push_back(vert(out, {out.positions[i * 3], out.positions[i * 3 + 1], out.positions[i * 3 + 2]}, {0, -1, 0}, tone(0), tag));
    for (int j = 0; j < sides; j++) tri(out, cen, ring[(size_t)((j + 1) % sides)], ring[(size_t)j]);
  }
}

/** vases.ts:284 one handle: a closed tube from the body at y0 out and up to the body at y1, in the vertical plane through (dx, dz) */
inline void handle(MeshBuilder& out, double x, double y0, double z, double h, const Profile& prof, double dx, double dz, const Rgb3& c, double tag) {
  const Handle& H = prof.handle; const int S = VASE.HANDLE_SEGS, n = VASE.HANDLE_SIDES; const double t = H.t * h;
  auto at = [&](double u) -> std::array<double, 2> {
    const double y = H.y0 + (H.y1 - H.y0) * u;
    const double body = radiusAt(prof.pts, y) * h;
    const double bulge = H.out * h * std::sin(M_PI * std::pow(u, 0.8));
    return {body + bulge - t * 1.2 * (1 - std::sin(M_PI * u)), y0 + y * h};
  };
  std::vector<std::vector<uint32_t>> rings;
  auto W = [&](double rad, double y, double side, double up) -> V3 { return {x + dx * rad + -dz * side, y + up, z + dz * rad + dx * side}; };
  for (int i = 0; i <= S; i++) {
    const double u = (double)i / S;
    const auto rv = at(u), r2v = at(std::min(1.0, u + 0.02)), r1v = at(std::max(0.0, u - 0.02));
    const double r = rv[0], y = rv[1];
    const double tr = r2v[0] - r1v[0], ty = r2v[1] - r1v[1], tl = std::hypot(tr, ty) == 0 ? 1 : std::hypot(tr, ty);
    const double nr = ty / tl, ny = -tr / tl;
    std::vector<uint32_t> row;
    for (int j = 0; j < n; j++) {
      const double a = ((double)j / n) * M_PI * 2, ca = std::cos(a), sa = std::sin(a);
      const double off0 = nr * ca * t, off1 = sa * t, off2 = ny * ca * t;
      const V3 p = W(r + off0, y, off1, off2);
      const V3 nn = norm({dx * off0 - dz * off1, off2, dz * off0 + dx * off1});
      row.push_back(vert(out, p, nn, c, tag));
    }
    rings.push_back(row);
  }
  for (int i = 0; i < S; i++) for (int j = 0; j < n; j++) {
    const auto& A = rings[(size_t)i]; const auto& B = rings[(size_t)i + 1]; const int j1 = (j + 1) % n;
    tri(out, A[(size_t)j], A[(size_t)j1], B[(size_t)j1]); tri(out, A[(size_t)j], B[(size_t)j1], B[(size_t)j]);
  }
  // end caps (inside the body, but closed all the same)
  const int caps[2][2] = {{0, -1}, {S, 1}};
  for (const auto& cp : caps) {
    const int i = cp[0]; const double sgn = cp[1];
    const auto rv = at((double)i / S), r2v = at(i == 0 ? 0.02 : 0.98);
    const double r = rv[0], y = rv[1];
    const V3 tn = norm({dx * (r - r2v[0]) * -sgn, (y - r2v[1]) * -sgn, dz * (r - r2v[0]) * -sgn});
    const uint32_t cen = vert(out, W(r, y, 0, 0), tn, c, tag);
    std::vector<uint32_t> ring;
    for (uint32_t v : rings[(size_t)i]) ring.push_back(vert(out, {out.positions[v * 3], out.positions[v * 3 + 1], out.positions[v * 3 + 2]}, tn, c, tag));
    for (int j = 0; j < n; j++) tri(out, cen, ring[(size_t)j], ring[(size_t)((j + 1) % n)]);
  }
}

/** vases.ts:325 a square moulded pedestal: plinth, ogee, die, cornice, cap; flat faces; foot SINK below `ground`; top at ground + ph */
inline void pedestal(MeshBuilder& out, double x, double ground, double z, double d, double ph, double ux, double uz, const Rgb3& c, double tag) {
  const std::vector<std::array<double, 2>> prof = {
    {d + 0.12, -VASE.SINK}, {d + 0.12, 0.14}, {d + 0.07, 0.17}, {d + 0.03, 0.24}, {d, 0.27},
    {d, ph - 0.2}, {d + 0.04, ph - 0.17}, {d + 0.09, ph - 0.11}, {d + 0.12, ph - 0.09}, {d + 0.12, ph}};
  auto P = [&](double s, double t, double y) -> V3 { return {x + ux * s - uz * t, ground + y, z + uz * s + ux * t}; };
  const int faces[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
  for (size_t k = 0; k + 1 < prof.size(); k++) {
    const double w0 = prof[k][0], y0 = prof[k][1], w1 = prof[k + 1][0], y1 = prof[k + 1][1];
    const double dy = y1 - y0, dw = w1 - w0, l = std::hypot(dy, dw) == 0 ? 1 : std::hypot(dy, dw);
    const double shadeK = 0.92 + 0.08 * ((double)k / (double)prof.size());
    for (const auto& f : faces) {
      const double fx = f[0], fz = f[1];
      const V3 ln = {fx * (dy / l), -dw / l, fz * (dy / l)};
      const V3 n = norm({ux * ln[0] - uz * ln[2], ln[1], uz * ln[0] + ux * ln[2]});
      auto corner = [&](double w, double side) -> std::array<double, 2> { return {fx * w - fz * w * side, fz * w + fx * w * side}; };
      const std::array<double, 2> cs[4] = {corner(w0, -1), corner(w0, 1), corner(w1, 1), corner(w1, -1)};
      uint32_t q[4];
      for (int i = 0; i < 4; i++) q[i] = vert(out, P(cs[i][0], cs[i][1], i < 2 ? y0 : y1), n, shade(c, shadeK), tag);
      tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3]);
    }
  }
  const double caps[2][2] = {{prof.back()[0], ph}, {prof[0][0], -VASE.SINK}};
  const double ups[2] = {1, -1};
  for (int ci = 0; ci < 2; ci++) {
    const double w = caps[ci][0], y = caps[ci][1], up = ups[ci];
    const double cs[4][2] = {{-w, -w}, {w, -w}, {w, w}, {-w, w}};
    uint32_t q[4];
    for (int i = 0; i < 4; i++) q[i] = vert(out, P(cs[i][0], cs[i][1], y), {0, up, 0}, c, tag);
    tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3]);
  }
}

struct VaseOpts { bool far = false; std::optional<double> turnDeg; std::optional<double> pedH; };
/** vases.ts:151 A vase on its pedestal: centred (x, z), the pedestal's foot at `ground` (sunk SINK below it), the vase `h` metres tall. */
inline void vase(MeshBuilder& out, double x, double ground, double z, double h, Kind kind, Material material, const VaseOpts& o = {}) {
  const Profile& prof = profileOf(kind); const Colours& col = coloursOf(material);
  const double turn = ((o.turnDeg ? *o.turnDeg : VASE.TURN_DEG) * M_PI) / 180;
  const double ux = std::cos(turn), uz = std::sin(turn);
  double rMax = 0; for (const PP& p : prof.pts) rMax = std::max(rMax, p.r); rMax *= h;
  const double pedH = o.pedH ? *o.pedH : (h < VASE.SMALL ? VASE.PED_H_SMALL : VASE.PED_H);
  const double die = std::max(std::max(VASE.PED_DIE_MIN, rMax * VASE.PED_DIE), prof.pts[0].r * h * 1.15);
  pedestal(out, x, ground, z, die, pedH, ux, uz, col.ped, col.pedTag);
  const double y0 = ground + pedH - 0.01;
  revolve(out, x, y0, z, h, prof, o.far ? VASE.SIDES_FAR : VASE.SIDES, !o.far && prof.hasGadroon, turn, col.body, col.tag);
  if (!o.far && prof.hasHandle) for (double s : {1.0, -1.0}) handle(out, x, y0, z, h, prof, s * ux, s * uz, col.body, col.tag);
}

/** vases.ts:362 the showcase: the three kinds in marble, granite and bronze, side by side */
inline void vaseShowcase(MeshBuilder& out) {
  vase(out, -3.2, 0, 0, 1.8, Kind::campana, Material::marble, {false, 0.0, std::nullopt});
  vase(out, -1.1, 0, 0, 1.6, Kind::urn, Material::marble, {false, 0.0, std::nullopt});
  vase(out, 0.9, 0, 0, 0.85, Kind::handled, Material::bronze, {false, 0.0, std::nullopt});
  vase(out, 2.7, 0, 0, 1.4, Kind::campana, Material::granite, {false, 0.0, std::nullopt});
  vase(out, 4.6, 0, 0, 1.6, Kind::urn, Material::marble, {true, 0.0, std::nullopt});
}

// ---- in the city
struct Entry { std::string id, name; bool hasName = false; double lat = 0, lon = 0; Material material = Material::marble; std::optional<double> height; };
inline Material materialOf(const std::string& s) { return s == "bronze" ? Material::bronze : s == "granite" ? Material::granite : Material::marble; }
inline std::vector<Entry> parseEntries(const Json& arr) {
  std::vector<Entry> v;
  for (const Json& j : arr.a) {
    Entry e; e.id = j["id"].s; e.lat = j["lat"].n; e.lon = j["lon"].n; e.material = materialOf(j["material"].s);
    if (j.has("name") && j["name"].type == Json::Str) { e.hasName = true; e.name = j["name"].s; }
    if (j.has("height") && j["height"].type == Json::Num) e.height = j["height"].n;
    v.push_back(e);
  }
  return v;
}
struct Box { double x0, x1, z0, z1; };
struct Cell { std::string key; double cx = 0, cz = 0; MeshBuilder near, far; };
struct Placed { double x, z; std::string id; };
struct CellsOut { std::vector<Cell> cells; std::vector<Placed> positions; };

/** the points vases.ts:222 asks the terrain about (the pedestal's centre and corners), in order, for the entries inside `box`: a caller whose terrain is not thread-safe samples them first */
inline std::vector<std::pair<double, double>> samplePoints(const std::vector<Entry>& entries, const LatLon& origin, const std::optional<Box>& box) {
  const Projection proj(origin);
  std::vector<std::pair<double, double>> out;
  for (const Entry& e : entries) {
    const Point p = proj.toLocal({e.lat, e.lon});
    if (box && (p.x < box->x0 || p.x > box->x1 || p.z < box->z0 || p.z > box->z1)) continue;
    const double d = 0.75;
    out.insert(out.end(), {{p.x, p.z}, {p.x + d, p.z + d}, {p.x - d, p.z + d}, {p.x + d, p.z - d}, {p.x - d, p.z - d}});
  }
  return out;
}

/** vases.ts:214 the constructor: the entries inside `box`, each on its pedestal's lowest corner, merged per cell (in first-seen order) */
inline CellsOut buildCells(const std::vector<Entry>& entries, const LatLon& origin, const std::function<double(double, double)>& heightAt, const std::optional<Box>& box) {
  const Projection proj(origin);
  CellsOut res;
  std::map<std::string, size_t> at;
  for (const Entry& e : entries) {
    const Point p = proj.toLocal({e.lat, e.lon});
    if (box && (p.x < box->x0 || p.x > box->x1 || p.z < box->z0 || p.z > box->z1)) continue;
    const double h = e.height ? *e.height : VASE.H_DEFAULT[(int)e.material];
    const Kind kind = vaseKindFor(e.hasName ? &e.name : nullptr, e.material);
    const double d = 0.75;
    const double g = std::min(std::min(std::min(heightAt(p.x, p.z), heightAt(p.x + d, p.z + d)), std::min(heightAt(p.x - d, p.z + d), heightAt(p.x + d, p.z - d))), heightAt(p.x - d, p.z - d));
    const long ix = (long)std::floor(p.x / VASE.CELL), iz = (long)std::floor(p.z / VASE.CELL);
    const std::string key = std::to_string(ix) + "," + std::to_string(iz);
    auto it = at.find(key);
    if (it == at.end()) {
      Cell c; c.key = key; c.cx = ((double)ix + 0.5) * VASE.CELL; c.cz = ((double)iz + 0.5) * VASE.CELL;
      res.cells.push_back(std::move(c)); it = at.emplace(key, res.cells.size() - 1).first;
    }
    Cell& c = res.cells[it->second];
    vase(c.near, p.x, g, p.z, h, kind, e.material);
    vase(c.far, p.x, g, p.z, h, kind, e.material, {true, std::nullopt, std::nullopt});
    res.positions.push_back({p.x, p.z, e.id});
  }
  return res;
}

}  // namespace vases
}  // namespace geo
