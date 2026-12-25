// statues.hpp — src/render/statues.ts (the placement, the procedural pedestals, the LOD / file / scale rules; the GLB loading itself is the Godot side's, statues_port.cpp)
// and src/render/paris/roundabout-monuments.ts (the monuments in the middle of Paris's roundabouts). Line-by-line, `// statues.ts:N` tags, TS names kept.
// The TS Babylon tail (new Mesh, cartoonMaterial, SceneLoader / AssetContainer / the pool's bookkeeping) is the caller's: here the plinth is a MeshBuilder with the
// mesh's own position and yaw, and the model's facts (assets.ts modelInfo) are a ModelInfo read from port/assets/statue-models-<region>.json (tools/statue-index.py).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "json.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "projection.hpp"
#include "landmarks/models.hpp"
#include "letters3d.hpp"

namespace geo {
namespace statues {

using Rgb3 = Rgb;

// ---- the entries -------------------------------------------------------------------------------------------------------------------------------------------

/** statues.ts:117 One piece of a procedural pedestal */
struct PedestalStage {
  double h = 0; V2 base{0, 0}, top{0, 0}; V2 prow{0, 0}; int sides = 0; V2 tilt{0, 0}; std::string colour;
  bool hasOpening = false; double opening[3] = {0, 0, 0}; double chamfer = 0;
  V3 at{0, 0, 0};  // parts only: its foot [across, up, forward]
  double rim = 0, deep = 0;  // (port, generic fountains) a basin: the wall's thickness and the depth inside; 0 = solid
};
struct Posts { V2 across{0, 0}; std::array<double, 2> n{0, 0}; V2 size{0, 0}; std::string colour; double chain = 0; };
struct Attach { std::string to; V3 at{0, 0, 0}; double bearing = 0; bool draped = false; };

/** statues.ts:19 StatueEntry (the fields the placement and the pedestal read) */
struct Entry {
  std::string id, name, model, asset, front, shader, replaces, plinthColour;
  std::optional<double> height, lat, lon, bearing, y, deckAbove, raise, range, pedestalBearing;
  std::vector<double> lodRanges;
  bool float_ = false;
  std::optional<std::array<double, 3>> plinth;
  std::vector<PedestalStage> pylon, parts;
  std::optional<Posts> posts;
  std::optional<Attach> attach;
  std::vector<std::pair<double, double>> clear;
  std::vector<std::string> text; std::array<double, 4> textAt{0, 0, 0, 0};  // (port, generic library) the name cut on the front: lines; [height of the block's middle, front face z, widest line, letter height]
};

inline std::array<double, 3> arr3(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }
inline PedestalStage parseStage(const Json& j) {
  PedestalStage g;
  g.h = j["h"].n; g.base = {j["base"][0].n, j["base"][1].n}; g.top = {j["top"][0].n, j["top"][1].n};
  if (j.has("prow")) g.prow = {j["prow"][0].n, j["prow"][1].n};
  if (j.has("sides")) g.sides = (int)j["sides"].n;
  if (j.has("tilt")) g.tilt = {j["tilt"][0].n, j["tilt"][1].n};
  if (j.has("colour")) g.colour = j["colour"].s;
  if (j.has("opening")) { g.hasOpening = true; for (int i = 0; i < 3; i++) g.opening[i] = j["opening"][(size_t)i].n; }
  if (j.has("chamfer")) g.chamfer = j["chamfer"].n;
  if (j.has("at")) g.at = arr3(j["at"]);
  if (j.has("rim")) { g.rim = j["rim"].n; g.deep = j["deep"].n; }
  return g;
}
inline Entry parseEntry(const Json& j) {
  Entry e;
  auto str = [&](const char* k, std::string& o) { if (j.has(k) && j[k].type == Json::Str) o = j[k].s; };
  auto num = [&](const char* k, std::optional<double>& o) { if (j.has(k) && j[k].type == Json::Num) o = j[k].n; };
  str("id", e.id); str("name", e.name); str("model", e.model); str("asset", e.asset); str("front", e.front); str("shader", e.shader); str("replaces", e.replaces);
  str("plinthColour", e.plinthColour);
  num("height", e.height); num("lat", e.lat); num("lon", e.lon); num("bearing", e.bearing); num("y", e.y); num("deckAbove", e.deckAbove); num("raise", e.raise);
  num("range", e.range); num("pedestalBearing", e.pedestalBearing);
  if (j.has("portGround") && j["portGround"].b) e.y.reset();   // (port: "y" is a roof only the old game draws; here the statue stands on the ground)
  if (j.has("lodRanges")) for (const Json& v : j["lodRanges"].a) e.lodRanges.push_back(v.n);
  e.float_ = j.has("float") && j["float"].b;
  if (j.has("plinth")) e.plinth = arr3(j["plinth"]);
  if (j.has("pylon")) for (const Json& v : j["pylon"].a) e.pylon.push_back(parseStage(v));
  if (j.has("parts")) for (const Json& v : j["parts"].a) e.parts.push_back(parseStage(v));
  if (j.has("posts")) {
    const Json& p = j["posts"]; Posts q;
    q.across = {p["across"][0].n, p["across"][1].n}; q.n = {p["n"][0].n, p["n"][1].n}; q.size = {p["size"][0].n, p["size"][1].n};
    if (p.has("colour")) q.colour = p["colour"].s;
    if (p.has("chain")) q.chain = p["chain"].n;
    e.posts = q;
  }
  if (j.has("attach")) {
    const Json& a = j["attach"]; Attach t;
    t.to = a["to"].s; t.at = arr3(a["at"]); t.bearing = a["bearing"].n; t.draped = a.has("draped") && a["draped"].b;
    e.attach = t;
  }
  if (j.has("text")) { for (const Json& v : j["text"].a) e.text.push_back(v.s); for (size_t i = 0; i < 4; i++) e.textAt[i] = j["textAt"][i].n; }
  if (j.has("clear")) for (const Json& v : j["clear"].a) e.clear.push_back({v[0].n, v[1].n});
  return e;
}

/** assets.ts:41 ModelInfo, from port/assets/statue-models-<region>.json */
struct Plinth { std::string state; bool hasSize = false; std::array<double, 3> size{0, 0, 0}; std::string colour; };
struct ModelInfo {
  std::string front = "+z"; char axis = 'y'; double metres = 3; std::optional<double> draft; std::string material = "textured";
  int lods = 1; std::string region, path;  // path: relative to the asset kit's public/, with {lod}
  std::optional<Plinth> plinth;            // the object form only (an array plinth is modelpack's, which statues.ts does not read)
};
using ModelIndex = std::map<std::string, ModelInfo>;
inline void readModelIndex(const Json& root, ModelIndex& out) {
  const std::string region = root["region"].s;
  for (const auto& kv : root["models"].o) {
    const Json& m = kv.second; ModelInfo i;
    i.front = m["front"].s; i.axis = m["axis"].s.empty() ? 'y' : m["axis"].s[0]; i.metres = m["metres"].n; i.material = m["material"].s; i.lods = (int)m["lods"].n; i.region = region;
    if (m["path"].type == Json::Str) i.path = m["path"].s;
    if (m.has("draft")) i.draft = m["draft"].n;
    if (m.has("plinth")) {
      Plinth p; const Json& q = m["plinth"]; p.state = q["state"].s;
      if (q.has("size")) { p.hasSize = true; p.size = arr3(q["size"]); }
      if (q.has("colour")) p.colour = q["colour"].s;
      i.plinth = p;
    }
    out[kv.first] = i;
  }
}

// ---- the pedestal ------------------------------------------------------------------------------------------------------------------------------------------

TUNE(int, ARCH_SEGMENTS, 10);  // statues.ts:155

inline Rgb3 hexc(const std::string& h) {  // kit.ts:22 hex
  std::string s; for (char ch : h) if (ch != '#') s += ch;
  auto byte = [&](size_t at) { return (double)std::stoi(s.substr(at, 2), nullptr, 16) / 255; };
  return {byte(0), byte(2), byte(4)};
}
inline Rgb3 shadec(const Rgb3& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }  // kit.ts:27
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb3& colour) {  // kit.ts:30
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, FIXED);
}

/** statues.ts:221 A box stage with a round-headed arch through it along z, in vertical strips. */
inline void archStage(MeshBuilder& pb, const PedestalStage& g, double y0, const std::function<Rgb3(double, double, double)>& P, const Rgb3& col) {
  const double w = g.base[0], d = g.base[1], a0 = g.opening[0], a1 = g.opening[1], spring = g.opening[2];
  const V2 tilt = g.tilt;
  const double x0 = std::max(-w / 2, std::min(a0, a1)), x1 = std::min(w / 2, std::max(a0, a1)), r = (x1 - x0) / 2, c = (x0 + x1) / 2;
  auto top = [&](double x) { return y0 + g.h - tilt[0] * (x / w + 0.5) - tilt[1] / 2; };
  auto arc = [&](double x) { return y0 + spring + std::sqrt(std::max(0.0, r * r - (x - c) * (x - c))); };
  struct Strip { double xa, xb; bool isArc; };
  std::vector<Strip> strips;
  if (x0 > -w / 2) strips.push_back({-w / 2, x0, false});
  for (int i = 0; i < ARCH_SEGMENTS; i++) strips.push_back({x0 + (2 * r * i) / ARCH_SEGMENTS, x0 + (2 * r * (i + 1)) / ARCH_SEGMENTS, true});
  if (x1 < w / 2) strips.push_back({x1, w / 2, false});
  const double zf = d / 2, zb = -d / 2;
  for (const Strip& s : strips) {
    auto bot = [&](double x) { return s.isArc ? arc(x) : y0; };
    const double ba = bot(s.xa), bb = bot(s.xb), ta = top(s.xa), tb = top(s.xb);
    pb.quad({{P(s.xa, ba, zf), P(s.xb, bb, zf), P(s.xb, tb, zf), P(s.xa, ta, zf)}}, {0, 0, 1}, UVQ, col, 0);
    pb.quad({{P(s.xa, ba, zb), P(s.xb, bb, zb), P(s.xb, tb, zb), P(s.xa, ta, zb)}}, {0, 0, -1}, UVQ, col, 0);
    pb.quad({{P(s.xa, ta, zb), P(s.xb, tb, zb), P(s.xb, tb, zf), P(s.xa, ta, zf)}}, {0, 1, 0}, UVQ, shadec(col, 0.95), 0);
    const double sl0 = (bb - ba) / (s.xb - s.xa == 0 ? 1 : s.xb - s.xa), sl = std::hypot(sl0, 1.0);
    if (!s.isArc) continue;
    pb.quad({{P(s.xa, ba, zb), P(s.xb, bb, zb), P(s.xb, bb, zf), P(s.xa, ba, zf)}}, {sl0 / sl, -1 / sl, 0}, UVQ, shadec(col, 0.85), 0);
  }
  // the ends, and the jambs of the opening up to its springing
  pb.quad({{P(-w / 2, y0, zb), P(-w / 2, y0, zf), P(-w / 2, top(-w / 2), zf), P(-w / 2, top(-w / 2), zb)}}, {-1, 0, 0}, UVQ, col, 0);
  pb.quad({{P(w / 2, y0, zb), P(w / 2, y0, zf), P(w / 2, top(w / 2), zf), P(w / 2, top(w / 2), zb)}}, {1, 0, 0}, UVQ, col, 0);
  if (spring > 0) {
    if (x0 > -w / 2) pb.quad({{P(x0, y0, zb), P(x0, y0, zf), P(x0, y0 + spring, zf), P(x0, y0 + spring, zb)}}, {1, 0, 0}, UVQ, col, 0);
    if (x1 < w / 2) pb.quad({{P(x1, y0, zb), P(x1, y0, zf), P(x1, y0 + spring, zf), P(x1, y0 + spring, zb)}}, {-1, 0, 0}, UVQ, col, 0);
  }
}

/** statues.ts:121 Draw a pedestal stage with its foot at y0, centred at (ox, oz) in the pedestal's frame. */
inline void pedestalStage(MeshBuilder& pb, const PedestalStage& g, double y0, double ox, double oz, const Rgb3& stone, bool under = false) {
  const double h = g.h; const V2 base = g.base, tp = g.top, prow = g.prow, tilt = g.tilt;
  const Rgb3 col = !g.colour.empty() ? hexc(g.colour) : stone;
  auto P = [&](double x, double y, double z) -> Rgb3 { return {x + ox, y, z + oz}; };
  if (g.hasOpening) { archStage(pb, g, y0, P, col); return; }
  const int n = g.sides >= 3 ? (int)jsRound(g.sides) : 0;
  auto ring = [&](V2 wd, double k) {
    const double w = wd[0], d = wd[1];
    std::vector<P2> r;
    if (!n && g.chamfer != 0) {
      const double cx = g.chamfer * w, cz = g.chamfer * d;
      return std::vector<P2>{{-w / 2, -d / 2 + cz}, {-w / 2, d / 2 - cz}, {-w / 2 + cx, d / 2}, {w / 2 - cx, d / 2}, {w / 2, d / 2 - cz}, {w / 2, -d / 2 + cz}, {w / 2 - cx, -d / 2}, {-w / 2 + cx, -d / 2}};
    }
    if (!n) return std::vector<P2>{{-w / 2, -d / 2}, {-w / 2, d / 2}, {0, d / 2 + k}, {w / 2, d / 2}, {w / 2, -d / 2}};
    const double c = 1 / std::cos(M_PI / n);
    for (int i = 0; i < n; i++) {
      const double f = -M_PI + M_PI / n + (2 * M_PI * i) / n;
      r.push_back({(w / 2) * c * std::sin(f), (d / 2) * c * std::cos(f)});
    }
    return r;
  };
  const std::vector<P2> r0 = ring(base, prow[0]), r1 = ring(tp, prow[1]);
  const size_t m = r0.size();
  if (under) for (size_t i = 0; i < m; i++) {
    const size_t j = (i + 1) % m;
    pb.quad({{P(0, y0, 0), P(r0[i].x, y0, r0[i].z), P(r0[j].x, y0, r0[j].z), P(r0[j].x, y0, r0[j].z)}}, {0, -1, 0}, UVQ, shadec(col, 0.8), 0);
  }
  auto yt = [&](const P2& q) { return y0 + h - tilt[0] * (q.x / (tp[0] == 0 ? 1 : tp[0]) + 0.5) - tilt[1] * (q.z / (tp[1] == 0 ? 1 : tp[1]) + 0.5); };
  for (size_t i = 0; i < m; i++) {
    const size_t j = (i + 1) % m;
    const double dx = r0[j].x - r0[i].x, dz = r0[j].z - r0[i].z, l = std::hypot(dx, dz) == 0 ? 1 : std::hypot(dx, dz);
    V3 nn = {dz / l, 0, -dx / l};
    if (nn[0] * (r0[i].x + r0[j].x) + nn[2] * (r0[i].z + r0[j].z) < 0) nn = {-nn[0], 0, -nn[2]};  // (away from the axis)
    pb.quad({{P(r0[i].x, y0, r0[i].z), P(r0[j].x, y0, r0[j].z), P(r1[j].x, yt(r1[j]), r1[j].z), P(r1[i].x, yt(r1[i]), r1[i].z)}}, nn, UVQ, col, 0);
  }
  if (g.rim > 0) {  // an open basin: the rim's top, the wall inside, the floor
    const std::vector<P2> in = ring({tp[0] - 2 * g.rim, tp[1] - 2 * g.rim}, 0); const double t = y0 + h, f = t - g.deep;
    for (size_t i = 0; i < m; i++) {
      const size_t j = (i + 1) % m; const double mx = in[i].x + in[j].x, mz = in[i].z + in[j].z, l = std::max(1e-6, std::hypot(mx, mz));
      pb.quad({{P(r1[i].x, t, r1[i].z), P(r1[j].x, t, r1[j].z), P(in[j].x, t, in[j].z), P(in[i].x, t, in[i].z)}}, {0, 1, 0}, UVQ, shadec(col, 0.98), 0);
      pb.quad({{P(in[i].x, f, in[i].z), P(in[j].x, f, in[j].z), P(in[j].x, t, in[j].z), P(in[i].x, t, in[i].z)}}, {-mx / l, 0, -mz / l}, UVQ, shadec(col, 0.8), 0);
    }
    Ring cap; for (size_t i = in.size(); i-- > 0;) cap.push_back({in[i].x + ox, in[i].z + oz});
    capPolygonWithHoles(pb, {cap}, f, {0.13, 0.20, 0.19}, 0); return;   // (the water's own colour: the drawn water over it is nearly clear)
  }
  if (tilt[0] == 0 && tilt[1] == 0) {
    Ring cap; for (size_t i = r1.size(); i-- > 0;) cap.push_back({r1[i].x + ox, r1[i].z + oz});
    capPolygonWithHoles(pb, {cap}, y0 + h, shadec(col, 0.95), 0);
    return;
  }
  // a tilted top: a fan of the (convex) ring about its centre
  const double tn0 = tilt[0] / (tp[0] == 0 ? 1 : tp[0]), tn1 = 1, tn2 = tilt[1] / (tp[1] == 0 ? 1 : tp[1]), tl = std::hypot(std::hypot(tn0, tn1), tn2);
  const V3 nUp = {tn0 / tl, tn1 / tl, tn2 / tl};
  double cx = 0, cz = 0; for (const P2& q : r1) { cx += q.x; cz += q.z; }
  cx /= (double)m; cz /= (double)m;
  const double cy = yt({cx, cz});
  for (size_t i = 0; i < m; i++) {
    const size_t j = (i + 1) % m;
    pb.quad({{P(cx, cy, cz), P(r1[i].x, yt(r1[i]), r1[i].z), P(r1[j].x, yt(r1[j]), r1[j].z), P(r1[j].x, yt(r1[j]), r1[j].z)}}, nUp, UVQ, shadec(col, 0.95), 0);
  }
}

constexpr const char* STONE_DEFAULT = "#bdb6a8";

/**
 * statues.ts:379 the pedestal of an entry (the constructor's `if (e.plinth || e.pylon || e.parts || e.posts)`), in its own frame (local +z is `bearing`).
 * `e.plinth` must already carry the index's size for an img2glb model (applyIndexPlinth).
 */
inline bool hasPedestal(const Entry& e) { return e.plinth.has_value() || !e.pylon.empty() || !e.parts.empty() || e.posts.has_value(); }
inline MeshBuilder buildPlinth(const Entry& e) {
  const Rgb3 stone = hexc(e.plinthColour.empty() ? STONE_DEFAULT : e.plinthColour);
  MeshBuilder pb;
  double y0 = 0, py = 0;
  for (const PedestalStage& g : e.pylon) { pedestalStage(pb, g, y0, 0, 0, stone); y0 += g.h; }
  for (const PedestalStage& g : e.pylon) py += g.h;
  for (const PedestalStage& g : e.parts) pedestalStage(pb, g, g.at[1], g.at[0], g.at[2], stone, g.at[1] > 0.3);
  if (e.posts) {
    const double pw = e.posts->across[0], pd = e.posts->across[1]; const int nx = (int)e.posts->n[0], nz = (int)e.posts->n[1];
    const double ps = e.posts->size[0], ph = e.posts->size[1], chain = e.posts->chain;
    const Rgb3 pc = !e.posts->colour.empty() ? hexc(e.posts->colour) : shadec(stone, 0.8), iron = {0.12, 0.12, 0.13};
    std::vector<std::pair<double, double>> pts;
    auto side = [&](double ax, double az, double bx, double bz, int k) {
      const int kk = std::max(2, k) - 1;
      for (int i = 0; i < kk; i++) { const double t = (double)i / kk; pts.push_back({ax + (bx - ax) * t, az + (bz - az) * t}); }
    };
    side(-pw / 2, -pd / 2, -pw / 2, pd / 2, nz); side(-pw / 2, pd / 2, pw / 2, pd / 2, nx);
    side(pw / 2, pd / 2, pw / 2, -pd / 2, nz); side(pw / 2, -pd / 2, -pw / 2, -pd / 2, nx);
    for (size_t i = 0; i < pts.size(); i++) {
      const double x = pts[i].first, z = pts[i].second;
      block(pb, x - ps / 2, x + ps / 2, z - ps / 2, z + ps / 2, 0, ph, pc);
      if (chain == 0) continue;
      const double x2 = pts[(i + 1) % pts.size()].first, z2 = pts[(i + 1) % pts.size()].second, t = 0.025;
      block(pb, std::min(x, x2) - t, std::max(x, x2) + t, std::min(z, z2) - t, std::max(z, z2) + t, chain - t, chain + t, iron);
    }
  }
  if (e.plinth) {
    const double w = (*e.plinth)[0], d = (*e.plinth)[1], h = (*e.plinth)[2];
    const double b = py == 0 ? 0.35 : 0;  // (on a pylon: no step out over its edge)
    block(pb, -w / 2 - b, w / 2 + b, -d / 2 - b, d / 2 + b, py, py + std::min(0.4, h * 0.15), shadec(stone, 0.92));
    block(pb, -w / 2, w / 2, -d / 2, d / 2, py + std::min(0.4, h * 0.15), py + h - 0.35, stone);
    block(pb, -w / 2 - 0.18, w / 2 + 0.18, -d / 2 - 0.18, d / 2 + 0.18, py + h - 0.35, py + h, shadec(stone, 0.95));
  }
  if (!e.text.empty()) {  // the name, cut into the front and darkened
    namespace l3 = geo::letters3d; const l3::Font& f = l3::font("engraved"); l3::Look k; k.face = k.side = shadec(stone, 0.3); k.d0 = 0; k.d1 = 0.003;
    const double lh = e.textAt[3], step = lh * 1.7; double v = e.textAt[0] + step * ((double)e.text.size() - 1) / 2 - lh / 2;
    for (const std::string& t : e.text) { const auto c = l3::cps(t); const double nat = l3::length(f, c, 0.06) * lh, hh = nat > e.textAt[2] ? lh * e.textAt[2] / nat : lh;
      l3::line(pb, f, c, hh, 0.06, 0, k, [&](double u, double y, double d) -> V3 { return {-u, v + y, e.textAt[1] + 0.002 + d}; }); v -= step; }
  }
  return pb;
}

// ---- placement ---------------------------------------------------------------------------------------------------------------------------------------------

/** the model's facing axis turned to a compass bearing (statues.ts:313): Babylon's rotation.y θ sends +z to (sin θ, cos θ) */
inline double rotationFor(const std::string& front, double bearing) {
  const double b = (bearing * M_PI) / 180;
  return front == "+z" ? b : front == "+x" ? b - M_PI / 2 : front == "-x" ? b + M_PI / 2 : b + M_PI;
}

struct Placement { double x = 0, y = 0, z = 0, rotation = 0; };

/** the entry's pedestal size from its model's index when it has none of its own (statues.ts:366-373); mutates `e` as the constructor does */
inline void applyIndexPlinth(Entry& e, const ModelIndex& idx) {
  if (e.asset.empty()) return;
  const auto it = idx.find(e.asset);
  const ModelInfo* info = it == idx.end() ? nullptr : &it->second;
  const std::optional<Plinth> ip = info ? info->plinth : std::nullopt;
  if (!e.plinth && !e.raise && ip && ip->state == "needed" && ip->hasSize) {
    e.plinth = ip->size;
    if (e.plinthColour.empty()) e.plinthColour = ip->colour;
  }
}

/** statues.ts:362 the ground height and `at` of an entry that has its own lat/lon (p: its local position); seaLevel < 0 and !hasSea: none */
inline Placement place(const Entry& e, double px, double pz, const std::function<double(double, double)>& heightAt, std::optional<double> seaLevel) {
  const double ground = (e.y ? *e.y : (seaLevel && (e.float_ || e.deckAbove) ? *seaLevel + (e.deckAbove ? *e.deckAbove : 0) : heightAt(px, pz))) + (e.raise ? *e.raise : 0);
  double py = 0; for (const PedestalStage& g : e.pylon) py += g.h;
  const double top = py + (e.plinth ? (*e.plinth)[2] : 0);
  const double bearing = e.bearing ? *e.bearing : 0;
  return {px, ground + top, pz, !e.front.empty() ? rotationFor(e.front, bearing) : (bearing * M_PI) / 180};
}
inline double groundOf(const Entry& e, double px, double pz, const std::function<double(double, double)>& heightAt, std::optional<double> seaLevel) {
  return (e.y ? *e.y : (seaLevel && (e.float_ || e.deckAbove) ? *seaLevel + (e.deckAbove ? *e.deckAbove : 0) : heightAt(px, pz))) + (e.raise ? *e.raise : 0);
}

/** statues.ts:410 the pedestal mesh's position (x, ground − 0.1, z) and yaw */
struct PlinthPose { double x, y, z, rotY; };
inline PlinthPose plinthPose(const Entry& e, double px, double pz, double ground) {
  return {px, ground - 0.1, pz, ((e.pedestalBearing ? *e.pedestalBearing : e.bearing ? *e.bearing : 0) * M_PI) / 180};
}
/** Babylon's mesh.rotation.y θ on a vertex: (x, z) → (x cos θ + z sin θ, −x sin θ + z cos θ); the plinth baked to the world */
inline void bakePose(MeshBuilder& m, double px, double py, double pz, double rotY) {
  const double c = std::cos(rotY), s = std::sin(rotY);
  for (size_t i = 0; i + 2 < m.positions.size(); i += 3) {
    const double x = m.positions[i], z = m.positions[i + 2];
    m.positions[i] = px + x * c + z * s; m.positions[i + 1] += py; m.positions[i + 2] = pz - x * s + z * c;
    const double nx = m.normals[i], nz = m.normals[i + 2];
    m.normals[i] = nx * c + nz * s; m.normals[i + 2] = -nx * s + nz * c;
  }
}

/** statues.ts:464 an attached statue's placement once its host is placed (host x, y?, z, rotation); `hostGround` is the terrain under the point for a draped host */
struct Host { double x = 0, z = 0, rotation = 0; std::optional<double> y; };
inline Placement attachPlace(const Entry& e, const Host& host, const std::function<double(double, double)>& heightAt) {
  const V3 a = e.attach->at;
  const double c = std::cos(host.rotation), sn = std::sin(host.rotation);
  const double wx = host.x + a[0] * c + a[2] * sn, wz = host.z - a[0] * sn + a[2] * c;
  const double base = e.attach->draped ? heightAt(wx, wz) : (host.y ? *host.y : heightAt(host.x, host.z));
  return {wx, base + a[1], wz, host.rotation + rotationFor(e.front.empty() ? "+z" : e.front, e.attach->bearing)};
}

// ---- LOD, files, size --------------------------------------------------------------------------------------------------------------------------------------

TUNE(double, LOD_HYSTERESIS, 0.12);  // statues.ts:308
TUNE(double, PLINTH_RANGE, 350);     // statues.ts:211 (the plinths are per-tile parts in the port: kept for the record)
TUNE(int, MAX_LOADED, 40); TUNE(int, MAX_PLACED, 200); TUNE(int, PLACE_PER_TICK, 8);  // statues.ts:197 :201 :204

/** statues.ts:493 how far away a slot is loaded */
inline double rangeOf(const Entry& e) { return !e.lodRanges.empty() ? e.lodRanges.back() : e.range ? *e.range : 300; }

/** statues.ts:526 the LOD an asset's distance asks for, sticking with the one it has (holderLod >= 0) inside the margin */
inline int lodFor(const Entry& e, double d, int holderLod) {
  const std::vector<double>& r = e.lodRanges;
  if (e.asset.empty() || r.empty()) return 0;
  int want = -1;
  for (size_t i = 0; i < r.size(); i++) if (d < r[i]) { want = (int)i; break; }
  if (want < 0) want = (int)r.size() - 1;
  if (holderLod >= 0 && want != holderLod) {
    const double edge = r[(size_t)std::min(want, holderLod)];
    if (std::fabs(d - edge) < edge * LOD_HYSTERESIS) return holderLod;
  }
  return want;
}

/** statues.ts:540 the file a slot's LOD is, under `models/` (empty for an asset the index does not have) */
inline std::string fileFor(const Entry& e, int lod, const ModelIndex& idx) {
  if (e.asset.empty()) return e.model;
  const auto it = idx.find(e.asset);
  if (it == idx.end()) return "";
  const ModelInfo& info = it->second;
  return (info.region.empty() ? std::string("sf") : info.region) + "/" + e.asset + ".lod" + std::to_string(std::min(lod, info.lods - 1)) + ".glb";
}
inline std::string keyFor(const Entry& e, int lod, const ModelIndex& idx) {
  const std::string file = fileFor(e, lod, idx);
  if (file.empty()) return "";
  return e.float_ ? "float:" + e.id : file + "|" + e.shader;
}

/** statues.ts:632 a model's holder: scale, yaw and position from its bounds at the identity (the loader's frame: Babylon's, x mirrored from glTF's) */
struct Pose { double scale = 1, rotY = 0, x = 0, y = 0, z = 0; };
inline Pose position(const Entry& e, const Placement& at, const ModelInfo* info, V3 mn, V3 mx) {
  const int k = info ? (info->axis == 'x' ? 0 : info->axis == 'y' ? 1 : 2) : 1;
  const double along = info ? (mx[(size_t)k] - mn[(size_t)k]) : mx[1] - mn[1];
  const double metres = e.height ? *e.height : info ? info->metres : 3;
  const double scale = metres / std::max(0.01, along);
  Pose p; p.scale = scale;
  p.rotY = info ? at.rotation + rotationFor(info->front, 0) : at.rotation;
  p.x = at.x; p.y = at.y - mn[1] * scale - (e.float_ ? (info && info->draft ? *info->draft : 0) : 0); p.z = at.z;
  return p;
}

// ---- the shaders (statues.ts:262): an untextured model's metal ----------------------------------------------------------------------------------------------

struct Shader { double r, g, b, metallic, roughness; };
inline const Shader* shaderFor(const std::string& name) {
  static const std::map<std::string, Shader> S = {
    {"bronze", {0.2, 0.14, 0.09, 0.85, 0.5}}, {"copper", {0.6, 0.38, 0.28, 0.9, 0.4}}, {"copperoxide", {0.09, 0.16, 0.13, 0.2, 0.75}},
    {"marble", {0.78, 0.76, 0.72, 0, 0.35}}, {"plaster", {0.75, 0.73, 0.68, 0, 0.9}}, {"concrete", {0.5, 0.49, 0.46, 0, 0.95}},
    {"whitestone", {0.75, 0.73, 0.68, 0, 0.85}}, {"silver", {0.7, 0.72, 0.74, 1, 0.3}},
    // the generic library's four looks (port/assets/statue-models-generic.json; "gs-": the model's grey picture stays, as its crevices; statue_lit.h adds the weather)
    {"gs-green", {0.30, 0.50, 0.42, 0.10, 0.75}}, {"gs-bronze", {0.26, 0.19, 0.13, 0.45, 0.5}}, {"gs-marble", {0.80, 0.78, 0.73, 0, 0.5}}, {"gs-stone", {0.62, 0.57, 0.47, 0, 0.9}}, {"gs-steel", {0.55, 0.56, 0.57, 0.8, 0.35}}, {"gilt", {0.86, 0.64, 0.26, 0.85, 0.32}}};
  const auto it = S.find(S.count(name) ? name : "bronze");
  return &it->second;
}
inline const Rgb3* cartoonShader(const std::string& name) {  // statues.ts:279 CARTOON_SHADERS
  static const Rgb3 limestone = {0.84, 0.81, 0.75};
  return name == "limestone" ? &limestone : nullptr;
}

// ---- roundabout-monuments.ts -------------------------------------------------------------------------------------------------------------------------------

namespace rb {
TUNE(double, FIXED_, 0);
inline const Rgb3 STONE = {0.84, 0.81, 0.74}, DARK_STONE = {0.66, 0.63, 0.57}, BRONZE = {0.3, 0.34, 0.28}, GILT = {0.78, 0.62, 0.26};
inline const Rgb3 GRASS = {0.24, 0.36, 0.19}, WATER = {0.34, 0.48, 0.56};  // :17 :19

/** :22 a standing figure of `h` metres at (x, y, z): the body, the head, an arm raised or not */
inline void figure(MeshBuilder& out, double x, double y, double z, double h, const Rgb3& c, bool raised) {
  prism(out, x, z, y, y + h * 0.55, h * 0.13, 8, c, FIXED_, h * 0.09);
  prism(out, x, z, y + h * 0.55, y + h * 0.82, h * 0.09, 8, c, FIXED_, h * 0.07);
  prism(out, x, z, y + h * 0.82, y + h, h * 0.065, 8, c);
  if (raised) box(out, x + h * 0.08, y + h * 1.0, z, h * 0.025, h * 0.2, h * 0.025, c, FIXED_);
}

/** :29 */
inline void monument(MeshBuilder& out, double x, double y, double z, double r, int kind) {
  const double isl = std::max(4.0, std::min(r - 9, 30.0));
  prism(out, x, z, y, y + 0.2, isl, 16, DARK_STONE);
  prism(out, x, z, y + 0.2, y + 0.24, isl - 0.4, 16, GRASS);
  if (kind == 0) {
    prism(out, x, z, y, y + 1.2, 3.2, 4, STONE);
    prism(out, x, z, y + 1.2, y + 4, 2.2, 4, STONE);
    prism(out, x, z, y + 4, y + 22, 1.1, 12, DARK_STONE, FIXED_, 0.95);
    prism(out, x, z, y + 22, y + 23, 1.5, 4, STONE);
    figure(out, x, y + 23, z, 3.6, GILT, true);
  } else if (kind == 1) {
    prism(out, x, z, y, y + 0.6, 3.0, 4, STONE);
    prism(out, x, z, y + 0.6, y + 4.4, 1.8, 4, STONE);
    prism(out, x, z, y + 4.4, y + 4.8, 2.1, 4, DARK_STONE);
    figure(out, x, y + 4.8, z, 3.4, BRONZE, false);
    for (int s : {-1, 1}) {
      prism(out, x + s * 3.4, z, y, y + 3.6, 0.12, 8, BRONZE);
      prism(out, x + s * 3.4, z, y + 3.6, y + 4.1, 0.28, 8, {0.95, 0.9, 0.7}, 0.5);
    }
  } else if (kind == 2) {
    const double R = std::min(isl - 1, 8.0);
    prism(out, x, z, y, y + 0.8, R, 20, STONE);
    prism(out, x, z, y + 0.6, y + 0.72, R - 0.4, 20, WATER);
    prism(out, x, z, y, y + 2.6, 1.0, 8, STONE);
    prism(out, x, z, y + 2.6, y + 3.0, 2.2, 12, STONE, FIXED_, 1.4);
    prism(out, x, z, y + 2.9, y + 3.0, 1.9, 12, WATER);
    prism(out, x, z, y + 3.0, y + 4.2, 0.4, 8, STONE, FIXED_, 0.6);
  } else {
    prism(out, x, z, y, y + 1.0, 2.6, 4, STONE);
    prism(out, x, z, y + 1.0, y + 3.0, 1.6, 4, DARK_STONE);
    prism(out, x, z, y + 3.0, y + 17, 0.9, 4, {0.78, 0.68, 0.56}, FIXED_, 0.55);
    prism(out, x, z, y + 17, y + 18.2, 0.55, 4, GILT, FIXED_, 0.02);
  }
}

/** :82 the open ground, metres from paris-centre's origin */
inline const std::vector<std::pair<double, double>>& OPEN() {
  static const std::vector<std::pair<double, double>> o = {{-2496, -492}, {-2539.5, 2721.3}, {1724.4, -3235.4}};
  return o;
}
struct Ring { double x, z, r; };
/** :86 the kind of the monument of a ring (the hash of its centre), or -1 for a ring that gets none */
inline int kindOf(const Ring& ring, const std::function<bool(double, double, double)>& taken) {
  if (ring.r < 18 || taken(ring.x, ring.z, ring.r)) return -1;
  for (const auto& o : OPEN()) if (std::hypot(ring.x - o.first, ring.z - o.second) < 25) return -1;
  const int32_t a = toInt32(jsRound(ring.x * 10)), b = imul(jsRound(ring.z * 10), (double)0x27d4eb2d);
  const uint32_t hh = (uint32_t)imul((double)(a ^ b), (double)0x9e3779b1);
  const uint32_t pick = hh % 20;
  return pick < 7 ? 0 : pick < 14 ? 1 : pick < 18 ? 2 : 3;
}

/** :86 roundaboutMonuments: the one mesh of every ring's monument, in ring order (the caller says which rings are taken); y is the ground at each ring's centre */
inline MeshBuilder roundaboutMonuments(const std::vector<Ring>& rings, const std::function<double(double, double)>& groundAt, const std::function<bool(double, double, double)>& taken) {
  MeshBuilder out;
  for (const Ring& ring : rings) {
    const int kind = kindOf(ring, taken);
    if (kind < 0) continue;
    monument(out, ring.x, groundAt(ring.x, ring.z), ring.z, ring.r, kind);
  }
  return out;
}
}  // namespace rb

/** game.ts:1054 the lat/lon of every entry of a landmark manifest that has one, includes expanded (city/manifest.ts expandIncludes: each include read once) */
inline void collectLandmarkPoints(const std::function<std::string(const std::string&)>& read, const std::string& file, std::vector<LatLon>& out, std::set<std::string>& seen) {
  Json a;
  try { a = Json::parse(read(file)); } catch (...) { return; }
  if (a.type != Json::Arr) return;
  for (const Json& e : a.a) {
    if (e.has("include") && e["include"].type == Json::Str) {
      const std::string inc = e["include"].s;
      if (seen.count(inc)) continue;
      seen.insert(inc);
      collectLandmarkPoints(read, inc, out, seen);
    } else if (e.has("lat") && e.has("lon") && e["lat"].type == Json::Num && e["lon"].type == Json::Num) out.push_back({e["lat"].n, e["lon"].n});
  }
}

}  // namespace statues
}  // namespace geo
