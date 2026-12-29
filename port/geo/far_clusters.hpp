// far_clusters.hpp -- port of src/render/landmarks/sf/far-clusters.ts: the skyline stand-ins across the bay from San Francisco (downtown Oakland, Emeryville, Berkeley,
// Burlingame) and the Port of Oakland's container cranes. The builders take the far/*.json data as a Json value (the caller reads src/city/sf/far/<name>.json), so this header
// does no file IO. Line-by-line, `// far-clusters.ts:N`; names kept.
// Port-only: `minH` (default 0 = the TS) skips buildings under that height (quality.h farClusterMinH: mobile draws only the tall ones); the building's index in the hash stays
// the file's own, so the survivors keep their looks.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "json.hpp"
#include "roofs.hpp"
#include "landmarks/kit.hpp"
#include "landmarks/parts.hpp"

namespace geo {
namespace farclusters {

// far-clusters.ts:21 tunables, shared by every cluster
TUNE(double, HEIGHT_X, 1.3); TUNE(double, BOOST, 1.4); TUNE(double, HAZE_MAX, 0.55); TUNE(double, LIFT, 0); TUNE(double, BAY, 3); TUNE(double, STOREY, 3.6);

struct Look { Rgb wall; std::string mat; };
inline const Rgb GLASS_C{0.22, 0.27, 0.32};
inline Rgb rgbOf(const Json& j) { return {j[0].n, j[1].n, j[2].n}; }

inline bool startsWith(const std::string& s, const char* p) { return s.compare(0, std::strlen(p), p) == 0; }

// far-clusters.ts:56 STARS: the looks of single buildings, far-towns.json "looks" (the prefixes of a name); the first that matches wins
inline bool starLook(const Json& looks, const std::string& n, Look& l) {
  for (const Json& e : looks.a) for (const Json& p : e["prefixes"].a) if (startsWith(n, p.s.c_str())) { l = {rgbOf(e["wall"]), e["mat"].s}; return true; }
  return false;
}

// far-clusters.ts:69 hash: FNV-1a over the string's UTF-16 code units (Math.imul), then % 1000 / 1000
inline double hash(const std::string& s) {
  uint32_t h = 2166136261u;
  const auto unit = [&](uint32_t u) { h = (h ^ u) * 16777619u; };
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    uint32_t cp; int len;
    if (c < 0x80) { cp = c; len = 1; } else if ((c >> 5) == 6) { cp = c & 0x1f; len = 2; } else if ((c >> 4) == 14) { cp = c & 0x0f; len = 3; } else { cp = c & 0x07; len = 4; }
    for (int k = 1; k < len && i + k < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3f);
    i += len;
    if (cp >= 0x10000) { cp -= 0x10000; unit(0xD800 + (cp >> 10)); unit(0xDC00 + (cp & 0x3ff)); } else unit(cp);
  }
  return (double)(h % 1000u) / 1000.0;
}

// far-clusters.ts:70 lookOf
inline Look lookOf(const Json& looks, const std::string& name, const std::string& kind, int i) {
  Look st;
  if (starLook(looks, name, st)) return st;
  const double k = hash(name + std::to_string(i));
  if (kind == "office" || kind == "commercial" || kind == "hotel") return {{GLASS_C[0] * (0.8 + 0.5 * k), GLASS_C[1] * (0.8 + 0.5 * k), GLASS_C[2] * (0.8 + 0.5 * k)}, "glass"};
  static const Rgb warm[4] = {{0.72, 0.66, 0.56}, {0.6, 0.56, 0.5}, {0.66, 0.6, 0.52}, {0.5, 0.48, 0.46}};
  return {warm[(int)std::floor(k * 4)], "concrete"};
}

// far-clusters.ts:80 walls round an anticlockwise ring from y0 to y1, bay/storey uvs
inline void walls(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag) {
  double run = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % ring.size()];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.3) continue;
    const double ux = (b.x - a.x) / len, uz = (b.z - a.z) / len;
    const double u0 = run / BAY, u1 = (run + len) / BAY, v0 = y0 / STOREY, v1 = y1 / STOREY;
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {uz, 0, -ux}, {{{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}}, c, tag);
    run += len;
  }
}
inline P2 centroid(const Ring& r) {  // :93 reduce with the running sum of p / n
  P2 s{0, 0};
  for (const P2& p : r) { s.x = s.x + p.x / (double)r.size(); s.z = s.z + p.z / (double)r.size(); }
  return s;
}
inline void halfOf(const Ring& r, double& hx, double& hz) {  // :94
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : r) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
  hx = (x1 - x0) / 2; hz = (z1 - z0) / 2;
}
inline Ring scaled(const Ring& r, double k) {  // :98
  const P2 c = centroid(r); Ring o;
  for (const P2& p : r) o.push_back({c.x + (p.x - c.x) * k, c.z + (p.z - c.z) * k});
  return o;
}

// far-clusters.ts:100 cluster(data): `data` is one of oakland / emeryville / berkeley / burlingame .json
// `shared` is the whole far-towns.json: its "looks" and "crowns" hold for every town
inline void cluster(MeshBuilder& out, const Json& data, const Json& shared, double minH = 0) {
  const auto& bs = data["buildings"].a;
  const auto tallest = [&](const std::string& prefix) {  // Math.max(...[]) = -Infinity
    double m = -INFINITY;
    for (const Json& b : bs) if (startsWith(b.has("name") ? b["name"].s : std::string(), prefix.c_str())) m = std::max(m, b["h"].n);
    return m;
  };
  // a crown: the first entry of "crowns" whose prefix the name has; "tallest" ones only where the building is the tallest of that prefix
  const auto crownOf = [&](const std::string& name, double h) -> const Json* {
    for (const Json& c : shared["crowns"].a) {
      if (!startsWith(name, c["prefix"].s.c_str())) continue;
      if (c.has("tallest") && c["tallest"].b && h != tallest(c["prefix"].s)) return nullptr;
      return &c;
    }
    return nullptr;
  };
  for (size_t bi = 0; bi < bs.size(); bi++) {
    const Json& b = bs[bi];
    if (b["h"].n < minH) continue;
    const std::string name = b.has("name") ? b["name"].s : std::string();
    Ring ring; for (const Json& p : b["footprint"].a) ring.push_back({p[0].n, p[1].n});
    const Look look = lookOf(shared["looks"], name, b["kind"].s, (int)bi);
    const double tag = surfaceTag(look.mat);
    const double g = LIFT + (b.has("g") ? b["g"].n : 0);
    const double y0 = g + (b.has("min") ? b["min"].n : 0) * HEIGHT_X;
    double y1 = g + b["h"].n * HEIGHT_X;
    const Json* cr = crownOf(name, b["h"].n);
    const std::string shape = cr ? (*cr)["shape"].s : std::string();
    const bool tribune = shape == "tribune", hall = shape == "cupola", campanile = shape == "campanile";
    if (tribune || hall) y1 -= (*cr)["height"].n * HEIGHT_X;
    if (campanile) y1 -= ((*cr)["spire"].n + (*cr)["belfry"].n) * HEIGHT_X;
    walls(out, ring, y0, y1, look.wall, tag);
    const P2 c = centroid(ring); double hx, hz; halfOf(ring, hx, hz);
    if (tribune) {  // the chateau crown: a steep copper hip over the shaft, four corner turrets and a lantern
      const Rgb copper{0.33, 0.52, 0.44};
      RoofSpec rs; rs.shape = "hipped"; rs.y = y1; rs.height = (*cr)["height"].n * 0.8 * HEIGHT_X; rs.colour = copper;
      buildRoof(out, ring, rs);
      for (const auto& s : {std::pair<double, double>{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) box(out, c.x + s.first * (hx - 1), y1 + 3, c.z + s.second * (hz - 1), 1, 3, 1, copper, surfaceTag("copper"));
      box(out, c.x, y1 + (*cr)["height"].n * HEIGHT_X - 1.5, c.z, 1.2, 1.5, 1.2, copper, surfaceTag("copper"));
    } else if (campanile) {  // the open belfry (a darker band set in, with corner piers) and the pyramid over it
      const double yb = y1 + (*cr)["belfry"].n * HEIGHT_X;
      walls(out, scaled(ring, 0.8), y1, yb, {0.25, 0.25, 0.24}, surfaceTag("granite"));
      for (const auto& s : {std::pair<double, double>{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) box(out, c.x + s.first * hx * 0.85, (y1 + yb) / 2, c.z + s.second * hz * 0.85, hx * 0.15, (yb - y1) / 2, hz * 0.15, look.wall, tag);
      RoofSpec rs; rs.shape = "pyramidal"; rs.y = yb; rs.height = (*cr)["spire"].n * HEIGHT_X; rs.colour = {0.56, 0.6, 0.55};
      buildRoof(out, ring, rs);
    } else {
      const double f = look.mat == "glass" ? 0.8 : 0.85;
      RoofSpec rs; rs.shape = "flat"; rs.y = y1; rs.height = 0; rs.colour = {look.wall[0] * f, look.wall[1] * f, look.wall[2] * f};
      buildRoof(out, ring, rs);
    }
    if (hall) {  // the wedding cake's top: a columned drum and a dome, white like the tiers
      CupolaOpts co; co.drum = (*cr)["height"].n * 0.55 * HEIGHT_X; co.dome = (*cr)["height"].n * 0.45 * HEIGHT_X; co.colour = look.wall; co.domeColour = Rgb{0.8, 0.79, 0.74};
      co.material = "granite"; co.domeMaterial = "granite";
      cupola(out, c, y1, std::min(hx, hz) * 0.7, co);
    }
  }
}

// far-clusters.ts:150 A SHIP-TO-SHORE CONTAINER CRANE (metres; +z is out over the water, +x along the quay)
// the crane's numbers and its four colours: far-towns.json "port-cranes" "crane" and "colours"
struct CraneSpec { double gauge, span, portal, outreach, backreach, apex, leg, girder, raised, raisedAngle; };
inline CraneSpec craneOf(const Json& j) { return {j["gauge"].n, j["span"].n, j["portal"].n, j["outreach"].n, j["backreach"].n, j["apex"].n, j["leg"].n, j["girder"].n, j["raised"].n, j["raisedAngle"].n}; }

inline void crane(MeshBuilder& out, double x, double z, double bearing, double seed, const CraneSpec& k, const std::vector<Rgb>& colours) {
  MeshBuilder part;
  const Rgb c = colours[(int)std::floor(seed * 4)];
  const bool up = std::fmod(seed * 7, 1.0) < k.raised;
  const double w = k.span / 2, zl = -k.gauge / 2, zw = k.gauge / 2, y = k.portal;
  for (double sx : {-w, w}) for (double sz : {zl, zw}) beam(part, {sx, 0, sz}, {sx, y, sz}, k.leg, c);  // the legs and the sill beams joining them along the quay
  for (double sz : {zl, zw}) beam(part, {-w, 9, sz}, {w, 9, sz}, 0.8, c);
  for (double sx : {-w, w}) beam(part, {sx, y - 6, zl}, {sx, y - 6, zw}, 0.9, c);
  for (double sx : {-w, w}) beam(part, {sx, y, zl - k.backreach}, {sx, y, zw}, k.girder, c);  // the girder pair, landside
  box(part, 0, y + 4, zl - k.backreach + 6, w, 4, 6, c, 0);
  const double a = up ? (k.raisedAngle * M_PI) / 180 : 0;  // the boom: out over the water, or held up
  const double tip0 = zw + jsCos(a) * k.outreach, tip1 = y + jsSin(a) * k.outreach;
  for (double sx : {-w * 0.8, w * 0.8}) beam(part, {sx, y, zw}, {sx, tip1, tip0}, k.girder * 0.8, c);
  for (double sx : {-w, w}) { beam(part, {sx, y, zl}, {sx * 0.6, k.apex, 0}, 0.9, c); beam(part, {sx, y, zw}, {sx * 0.6, k.apex, 0}, 0.9, c); }  // the A-frame and the stays
  beam(part, {-w * 0.6, k.apex, 0}, {w * 0.6, k.apex, 0}, 0.9, c);
  for (double sx : {-w * 0.6, w * 0.6}) {
    beam(part, {sx, k.apex, 0}, {sx, (y + tip1) / 2, (zw + tip0) / 2}, 0.35, c);
    beam(part, {sx, k.apex, 0}, {sx, y, zl - k.backreach}, 0.35, c);
  }
  const double metal = surfaceTag("metal");  // painted steel: tagged, or pale faces are read as stone
  for (size_t i = 3; i < part.colors.size(); i += 4) part.colors[i] = metal;
  for (size_t i = 1; i < part.positions.size(); i += 3) part.positions[i] *= HEIGHT_X;
  MeshBuilder at;
  rotated(at, part, (bearing * M_PI) / 180);
  for (size_t i = 0; i < at.positions.size(); i += 3) { at.positions[i] += x; at.positions[i + 1] += LIFT; at.positions[i + 2] += z; }
  rotated(out, at, 0);
}

// far-clusters.ts:193 portOfOaklandCranes: `data` is port-cranes.json
inline void portOfOaklandCranes(MeshBuilder& out, const Json& data) {
  const auto& cs = data["cranes"].a;
  const CraneSpec k = craneOf(data["crane"]);
  std::vector<Rgb> colours; for (const Json& c : data["colours"].a) colours.push_back(rgbOf(c));
  for (size_t i = 0; i < cs.size(); i++) crane(out, cs[i]["x"].n, cs[i]["z"].n, cs[i]["bearing"].n, hash("crane" + std::to_string(i)), k, colours);
}

// far-clusters.ts:201 FAR_SKYLINE: the entries game.ts adds at load (anchor, ground over the sea, haze cap)
struct SkyEntry { std::string name, procedural; double lat, lon, ground, heightM, boost, hazeMax; };
inline std::vector<SkyEntry> farSkyline(const Json& oakland, const Json& emeryville, const Json& berkeley, const Json& burlingame, const Json& cranes) {
  std::vector<SkyEntry> v;
  const Json* ds[4] = {&oakland, &emeryville, &berkeley, &burlingame};
  for (int i = 0; i < 4; i++) {
    const Json& d = *ds[i];
    double hm = -INFINITY; for (const Json& b : d["buildings"].a) hm = std::max(hm, b["h"].n);
    v.push_back({d["label"].s, d["procedural"].s, d["anchor"]["lat"].n, d["anchor"]["lon"].n, d["groundMsl"].n, hm, BOOST, HAZE_MAX});
  }
  v.push_back({cranes["label"].s, cranes["procedural"].s, cranes["anchor"]["lat"].n, cranes["anchor"]["lon"].n, cranes["groundMsl"].n, cranes["crane"]["apex"].n, BOOST, HAZE_MAX});
  return v;
}

}  // namespace farclusters
}  // namespace geo
