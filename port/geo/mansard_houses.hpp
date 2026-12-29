// mansard_houses.hpp — src/render/paris-houses.ts: the suburban single-family houses of the Paris city (archetype `parishouse`): walls with windows,
// shutters, a door and porch, a hip or gable roof with dormers, skylights and a chimney; and on a DETACHED house's frontage a street wall with piers,
// railings, a pedestrian gate, a garage gate, a drive and a hedge. Line-by-line port, TS names kept; `// paris-houses.ts:N` marks the TS line.
// The layer's Babylon tail (new Mesh, cartoonMaterial 'cartoonLandmark', renderingGroupId 3) is the caller's: buildTile returns the MeshBuilder.
// The generic building loop skips these buildings when the layer is on (city_buildings.hpp BuildingsEnv::housesLayer, city.ts:6825).
// `terrain.heightAt` is the HeightFn std::function<double(double x, double z)>.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "footing.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "landmarks/models.hpp"  // surfaceTag
#include "mesh_builder.hpp"
#include "package.hpp"
#include "limestone_grade.hpp"
#include "roofs.hpp"

namespace geo {
namespace houses {

using P = P2;  // paris-houses.ts:26
using Rgb = V3;
using HeightFn = std::function<double(double, double)>;
inline const std::array<V2, 4> UV{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // :28

/** :31 */
inline bool isMansardHouse(const PackedBuilding& b) { return b.archetype && *b.archetype == "parishouse"; }

/** :35 HOUSES — the numbers; tune here (metres unless said) */
struct HousesT {
  double bay = 2.7, margin = 0.8;
  struct { double w = 0.95, h = 1.55, hGround = 1.45, sill = 0.95, frame = 0.07, shutterW = 0.44; } win;
  struct { double plinth = 0.03, frame = 0.04, glass = 0.07, bar = 0.1, transom = 0.105, shutter = 0.12, doorFrame = 0.04, door = 0.075, doorGlass = 0.11, garage = 0.06; } relief;
  double shutters = 80;
  struct { double w = 1.0, h = 2.15, porchShare = 55; } door;
  double plinth = 0.55;
  double pitch = 0.78, riseMin = 1.5, riseMax = 4.6, hipShare = 60;
  struct { double w = 1.1, h = 1.3; } dormer;
  struct { double w = 0.8, h = 1.1; } skylight;
  double dormerShare = 55;
  double rectFill = 0.82;
  double party = 0.6;
  double partyMinArea = 45, partyMinHeight = 5;
  struct { double h[2] = {1.4, 2.0}; double t = 0.22, coping = 0.1, copingOver = 0.06, pier = 0.44, pierOver = 0.15, pierEvery = 3.6,
    plinthH = 0.28, railShare = 50, lowH = 0.75, railH = 1.75, gate = 1.05, garage = 2.9, garageShare = 70, slat = 0.12;
    double side[2] = {3, 6}; double least = 12, most = 30; } wall;
  double onStreet = 0.9, farthest = 18;
  struct { double w = 0.9; double over[2] = {0.6, 1.4}; double share = 60, behind = 0.75; double lump[2] = {0.9, 1.8}; double bump = 0.22, jitter = 0.2; } hedge;
  double streetReach = 40;
  double eave = 0.3;
};
inline const HousesT HOUSES{};

// :76 WALLS
struct WallLook { std::vector<Rgb> colours; const char* surface; Rgb trim; };
inline const WallLook& wallLook(const std::string& w) {
  static const WallLook brick{{{0.66, 0.31, 0.22}, {0.6, 0.28, 0.2}, {0.7, 0.4, 0.28}}, "brick", {0.9, 0.87, 0.8}};
  static const WallLook render{{{0.97, 0.97, 0.95}, {0.95, 0.95, 0.93}, {0.98, 0.97, 0.94}, {0.94, 0.92, 0.87}}, "stucco", {0.99, 0.99, 0.98}};
  static const WallLook millstone{{{0.72, 0.64, 0.5}, {0.66, 0.58, 0.46}}, "ashlar", {0.66, 0.32, 0.23}};
  static const WallLook stone{{{0.9, 0.88, 0.82}, {0.87, 0.85, 0.8}}, "ashlar", {0.96, 0.95, 0.92}};
  if (w == "brick") return brick;
  if (w == "millstone") return millstone;
  if (w == "stone") return stone;
  return render;
}
inline const std::vector<Rgb> SHUTTER{{0.27, 0.38, 0.32}, {0.35, 0.42, 0.5}, {0.92, 0.9, 0.85}, {0.38, 0.3, 0.24}, {0.5, 0.2, 0.17}, {0.55, 0.57, 0.55}};  // :83
inline const Rgb GLASS{0.2, 0.26, 0.31};
inline const std::vector<Rgb> DOOR{{0.25, 0.3, 0.28}, {0.4, 0.27, 0.2}, {0.2, 0.24, 0.32}, {0.55, 0.2, 0.18}, {0.9, 0.88, 0.82}};
inline const std::vector<Rgb> HEDGE{{0.22, 0.4, 0.19}, {0.27, 0.46, 0.22}, {0.2, 0.36, 0.18}};
inline const Rgb PLINTH{0.55, 0.53, 0.5};
inline const std::vector<Rgb> WALL_RENDER{{0.94, 0.93, 0.9}, {0.96, 0.95, 0.93}, {0.9, 0.89, 0.86}};
inline const Rgb DRIVE{0.5, 0.49, 0.47};
inline const std::vector<Rgb> COPING{{0.84, 0.82, 0.77}, {0.8, 0.79, 0.75}, {0.62, 0.34, 0.25}};  // :91
inline const std::vector<Rgb> GATE_IRON{{0.12, 0.13, 0.14}, {0.2, 0.21, 0.23}, {0.13, 0.22, 0.17}, {0.18, 0.22, 0.28}};
inline const std::vector<Rgb> GARAGE_GATE{{0.22, 0.23, 0.25}, {0.9, 0.9, 0.88}, {0.5, 0.52, 0.54}, {0.16, 0.26, 0.21}};
inline const std::vector<Rgb> TILE_COLOURS{{0.6, 0.32, 0.23}, {0.66, 0.38, 0.26}, {0.52, 0.28, 0.22}};
inline const Rgb SLATE{0.27, 0.29, 0.33};
TUNE(double, TILE_SHARE, 50);  // :99
inline const Rgb CHIMNEY{0.6, 0.38, 0.3};
inline const Rgb ROOF_RGB_TILE{0.6, 0.32, 0.23}, ROOF_RGB_SLATE{0.27, 0.29, 0.33};  // city/paris/materials.ts:26 ROOF_RGB.tile / .slate

// :102 rngOf (mulberry32 on the id)
struct Rng {
  uint32_t s;
  explicit Rng(double seed) : s((uint32_t)(toInt32(seed) ^ toInt32(0x9e3779b9))) {}
  double operator()() {
    s = s + 0x6d2b79f5u;
    uint32_t t = s;
    t = (uint32_t)imul((double)(t ^ (t >> 15)), (double)(t | 1u));
    t ^= t + (uint32_t)imul((double)(t ^ (t >> 7)), (double)(t | 61u));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};
inline Rgb shade(const Rgb& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }  // :112
template <class T> inline const T& pick(Rng& r, const std::vector<T>& l) { return l[(size_t)((long long)std::floor(r() * (double)l.size()) % (long long)l.size())]; }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }

inline bool inside(const std::vector<P>& r, double x, double z) {  // :116
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  }
  return o;
}
struct SegD { double d, t; };
inline SegD distToSeg(double px, double pz, double ax, double az, double bx, double bz) {  // :123
  const double dx = bx - ax, dz = bz - az;
  const double L2 = jsOr1(dx * dx + dz * dz);
  const double t = jsMax(0, jsMin(1, ((px - ax) * dx + (pz - az) * dz) / L2));
  return {jsHypot({px - (ax + dx * t), pz - (az + dz * t)}), t};
}
inline double ringArea(const std::vector<P>& r) {  // :129
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P& p = r[i]; const P& q = r[(i + 1) % r.size()]; a = a + p.x * q.z - q.x * p.z; }
  return std::fabs(a / 2);
}

/** :133 a quad on the wall plane of a→c: `along` metres from a, `y` up, `off` metres out along the normal */
struct Wall {
  double tx = 0, tz = 0, nx = 0, nz = 0, L = 1;
  P a{0, 0};
  Wall(const P& a_, const P& c) : a(a_) {
    L = jsOr1(jsHypot({c.x - a.x, c.z - a.z}));
    tx = (c.x - a.x) / L; tz = (c.z - a.z) / L;
    nx = tz; nz = -tx;  // the ring is anticlockwise: the outward normal of a→c is (ez, −ex)
  }
  V3 at(double along, double y, double off) const { return {a.x + tx * along + nx * off, y, a.z + tz * along + nz * off}; }
  void rect(MeshBuilder& out, double a0, double a1, double y0, double y1, double off, const Rgb& c, double tag = 0) const {
    out.quad({at(a0, y0, off), at(a1, y0, off), at(a1, y1, off), at(a0, y1, off)}, {nx, 0, nz}, UV, c, tag);
  }
};

/** :150 a vertical box along a wall line, between two ground-following heights */
inline void box(MeshBuilder& out, const Wall& w, double a0, double a1, double off0, double off1, double y0, double y1, const Rgb& c, double tag) {
  auto p = [&](double a, double o, double y) { return w.at(a, y, o); };
  auto side = [&](const V3& pa, const V3& pb, double ya, double yb, const V3& n) {
    out.quad({V3{pa[0], ya, pa[2]}, V3{pb[0], ya, pb[2]}, V3{pb[0], yb, pb[2]}, V3{pa[0], yb, pa[2]}}, n, UV, c, tag);
  };
  side(p(a0, off1, 0), p(a1, off1, 0), y0, y1, {w.nx, 0, w.nz});
  side(p(a1, off0, 0), p(a0, off0, 0), y0, y1, {-w.nx, 0, -w.nz});
  side(p(a0, off0, 0), p(a0, off1, 0), y0, y1, {-w.tx, 0, -w.tz});
  side(p(a1, off1, 0), p(a1, off0, 0), y0, y1, {w.tx, 0, w.tz});
  out.quad({p(a0, off0, y1), p(a1, off0, y1), p(a1, off1, y1), p(a0, off1, y1)}, {0, 1, 0}, UV, c, tag);
}

struct Street { const PackedEdge* e; std::vector<P> pts; };  // :160
struct Other { double id; std::vector<P> ring; bool house; double h; double area; };  // :204 (area: |shoelace(ring)|, :230, computed once)
struct NearSt { double qx, qz, tx, tz, d, half; };

/** :164 the nearest street segment to a point: its centreline's closest point, tangent, and the half-corridor (carriageway and pavement) */
inline std::optional<NearSt> nearestStreet(const std::vector<Street>& streets, double x, double z, double reach) {
  std::optional<NearSt> best;
  for (const Street& s : streets) {
    for (size_t i = 1; i < s.pts.size(); i++) {
      const P& a = s.pts[i - 1]; const P& b = s.pts[i];
      const SegD dt = distToSeg(x, z, a.x, a.z, b.x, b.z);
      const double d = dt.d, t = dt.t;
      if (d > reach || (best && d >= best->d)) continue;
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      best = NearSt{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, (b.x - a.x) / L, (b.z - a.z) / L, d, s.e->width / 2 + s.e->walk};
    }
  }
  return best;
}

inline double shoelace(const std::vector<P>& r) { double a = 0; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) a += (r[j].x - r[i].x) * (r[j].z + r[i].z); return a / 2; }  // :203

inline std::vector<P> toP(const std::vector<XZ>& v) { std::vector<P> o; o.reserve(v.size()); for (const XZ& q : v) o.push_back({q.x, q.z}); return o; }

// :515
inline void windowAt(MeshBuilder& out, const Wall& w, double c, double yBase, double sh, bool ground, const Rgb& trim, bool shutters, const Rgb& shutterC) {
  const auto& win = HOUSES.win; const auto& rl = HOUSES.relief;
  const double h = ground ? win.hGround : win.h;
  const double sill = yBase + (ground ? win.sill : sh * 0.18);
  const double hw = win.w / 2;
  w.rect(out, c - hw - win.frame, c + hw + win.frame, sill - win.frame, sill + h + win.frame, rl.frame, trim);
  w.rect(out, c - hw, c + hw, sill, sill + h, rl.glass, GLASS, surfaceTag("glass"));
  w.rect(out, c - 0.02, c + 0.02, sill, sill + h, rl.bar, trim);
  w.rect(out, c - hw - 0.03, c + hw + 0.03, sill + h * 0.5 - 0.02, sill + h * 0.5 + 0.02, rl.transom, trim);
  // the sill, a little proud
  out.quad({w.at(c - hw - 0.1, sill - 0.04, 0.12), w.at(c + hw + 0.1, sill - 0.04, 0.12), w.at(c + hw + 0.1, sill - 0.04, 0.0), w.at(c - hw - 0.1, sill - 0.04, 0.0)}, {0, -1, 0}, UV, trim, 0);
  if (shutters) {
    const double sw = win.shutterW;
    w.rect(out, c - hw - 0.04 - sw, c - hw - 0.04, sill - 0.02, sill + h + 0.02, rl.shutter, shutterC, surfaceTag("planks"));
    w.rect(out, c + hw + 0.04, c + hw + 0.04 + sw, sill - 0.02, sill + h + 0.02, rl.shutter, shutterC, surfaceTag("planks"));
  }
}

// :533
inline void doorAndPorch(MeshBuilder& out, const Wall& w, double c, double y0, const Rgb& doorC, Rng& r, bool porchOk) {
  const auto& door = HOUSES.door; const auto& rl = HOUSES.relief;
  const double hw = door.w / 2;
  w.rect(out, c - hw - 0.08, c + hw + 0.08, y0, y0 + door.h + 0.08, rl.doorFrame, {0.95, 0.93, 0.88});
  w.rect(out, c - hw, c + hw, y0 + 0.02, y0 + door.h, rl.door, doorC, surfaceTag("planks"));
  w.rect(out, c - hw * 0.6, c + hw * 0.6, y0 + door.h * 0.62, y0 + door.h * 0.92, rl.doorGlass, GLASS, surfaceTag("glass"));
  // two steps up to it
  box(out, w, c - hw - 0.3, c + hw + 0.3, 0, 0.45, y0 - 0.3, y0 + 0.08, {0.66, 0.64, 0.6}, surfaceTag("concrete"));
  if (porchOk && r() * 100 < door.porchShare) {
    // a flat canopy on two brackets
    box(out, w, c - hw - 0.35, c + hw + 0.35, 0.02, 0.95, y0 + door.h + 0.15, y0 + door.h + 0.25, {0.45, 0.46, 0.48}, 0);
  }
}

// :547
inline void chimney(MeshBuilder& out, double x, double z, double y0, double y1) {
  const double h = 0.32;
  const struct { double sx, sz; V3 n; } sides[4] = {{1, 0, {1, 0, 0}}, {-1, 0, {-1, 0, 0}}, {0, 1, {0, 0, 1}}, {0, -1, {0, 0, -1}}};
  for (const auto& sd : sides) {
    const double sx = sd.sx, sz = sd.sz;
    const double px = -sz, pz = sx;
    out.quad({V3{x + sx * h + px * h, y0, z + sz * h + pz * h}, V3{x + sx * h - px * h, y0, z + sz * h - pz * h}, V3{x + sx * h - px * h, y1, z + sz * h - pz * h}, V3{x + sx * h + px * h, y1, z + sz * h + pz * h}},
             sd.n, UV, CHIMNEY, surfaceTag("brick"));
  }
  const double c = 0.4;
  out.quad({V3{x - c, y1, z - c}, V3{x + c, y1, z - c}, V3{x + c, y1, z + c}, V3{x - c, y1, z + c}}, {0, 1, 0}, UV, {0.4, 0.4, 0.42}, 0);
}

// :206
inline void drawHouse(MeshBuilder& out, const PackedBuilding& b, const std::vector<Other>& others, const std::vector<Street>& streets, const HeightFn& heightAt,
                      const std::string& bWall = "render") {
  const std::vector<P> ring0 = toP(unpackPoints(b.ring));
  const std::vector<P> ring = simplifyRing(ring0);
  if (ring.size() < 3) return;
  Rng r(b.id);
  const double foot = !b.baseY ? buildingFooting(ring, heightAt).foot : *b.baseY;
  const double y0 = 0.16 + foot;
  const double H = jsMax(2.8, b.height ? *b.height : (b.levels && *b.levels != 0 ? *b.levels * 3.1 : 6));
  const double storeys = jsMax(1, jsMin(3, jsRound((H - 0.4) / 2.9)));
  const double sh = H / storeys;
  const WallLook& look = wallLook(bWall);  // b.wall ?? 'render' (adaptTile never sets `wall`: package.ts:158)
  const Rgb wallC = pick(r, look.colours);
  const double tag = surfaceTag(look.surface);
  const bool shuttered = r() * 100 < HOUSES.shutters;
  const Rgb shutterC = pick(r, SHUTTER);
  const Rgb doorC = pick(r, DOOR);
  P centroid{0, 0};
  for (const P& p : ring) centroid = {centroid.x + p.x / (double)ring.size(), centroid.z + p.z / (double)ring.size()};
  std::vector<Wall> walls;
  for (size_t i = 0; i < ring.size(); i++) walls.emplace_back(ring[i], ring[(i + 1) % ring.size()]);
  const size_t NW = walls.size();

  // :225 which walls are shared with a neighbour (their outline close along the wall's length), and with what
  std::vector<const Other*> party(NW, nullptr);
  for (size_t wi = 0; wi < NW; wi++) {
    const Wall& w = walls[wi];
    if (w.L < 1.5) continue;
    const Other* hit = nullptr;
    for (const Other& o : others) {
      if (o.id == b.id || o.h < HOUSES.partyMinHeight || o.area < HOUSES.partyMinArea) continue;
      int n = 0;
      for (double f : {0.2, 0.5, 0.8}) {
        const double x = w.a.x + w.tx * w.L * f, z = w.a.z + w.tz * w.L * f;
        for (size_t i = 0, j = o.ring.size() - 1; i < o.ring.size(); j = i++) {
          if (distToSeg(x, z, o.ring[j].x, o.ring[j].z, o.ring[i].x, o.ring[i].z).d < HOUSES.party) { n++; break; }
        }
      }
      if (n >= 2) { hit = &o; break; }
    }
    party[wi] = hit;
  }
  bool row = false;
  for (const Other* p : party) if (p) { row = true; break; }

  // :244 the front: the wall facing the nearest street (longest on a tie); row houses never front a party wall
  const std::optional<NearSt> st = nearestStreet(streets, centroid.x, centroid.z, HOUSES.streetReach + 20);
  long front = -1; double bestScore = -std::numeric_limits<double>::infinity();
  for (size_t i = 0; i < NW; i++) {
    const Wall& w = walls[i];
    if (w.L < 2.5 || party[i]) continue;
    double score = w.L * 0.05;
    if (st) {
      const double dx = st->qx - (w.a.x + w.tx * w.L / 2), dz = st->qz - (w.a.z + w.tz * w.L / 2);
      const double d = jsOr1(jsHypot({dx, dz}));
      score += (w.nx * dx + w.nz * dz) / d * 3;
    }
    if (score > bestScore) { bestScore = score; front = (long)i; }
  }
  if (front < 0) {
    size_t bi = 0;
    for (size_t i = 0; i < NW; i++) if (party[i] == nullptr && walls[i].L > walls[bi].L) bi = i;
    front = (long)bi;
  }
  const Wall fw = walls[(size_t)front];

  // :260 ---- walls, windows, shutters, door
  const double doorBay = std::floor(r() * 3);
  auto doorAt = [&]() -> double {
    const double bays = jsMax(1, std::floor((fw.L - 2 * HOUSES.margin) / HOUSES.bay));
    return HOUSES.margin + ((jsMin(doorBay, bays - 1) + 0.5) * (fw.L - 2 * HOUSES.margin)) / bays;
  };
  const double doorAlong = doorAt();
  const bool garageDoor = row && r() < 0.3;
  for (size_t i = 0; i < NW; i++) {
    const Wall& w = walls[i];
    const double h = H;
    w.rect(out, 0, w.L, y0 - 0.4, y0 + h, 0, wallC, tag);
    if (party[i]) continue;
    if (bWall != "stone") w.rect(out, 0, w.L, y0 - 0.4, y0 + HOUSES.plinth, HOUSES.relief.plinth, PLINTH, surfaceTag("ashlar"));
    if (w.L < 1.9) continue;
    const double nb = jsMax(1, std::floor((w.L - 2 * HOUSES.margin) / HOUSES.bay));
    const double pitch = (w.L - 2 * HOUSES.margin) / nb;
    for (double k = 0; k < nb; k++) {
      const double c = HOUSES.margin + (k + 0.5) * pitch;
      const bool isDoor = (long)i == front && k == jsMin(doorBay, nb - 1);
      for (double s = 0; s < storeys; s++) {
        const bool ground = s == 0;
        if (ground && isDoor) { doorAndPorch(out, w, c, y0, doorC, r, !row); continue; }
        if (ground && (long)i == front && garageDoor && k == (nb > 1 ? (jsMin(doorBay, nb - 1) == 0 ? 1 : 0) : -1)) {
          w.rect(out, c - 1.2, c + 1.2, y0, y0 + 2.1, HOUSES.relief.garage, pick(r, DOOR), surfaceTag("planks"));
          continue;
        }
        // a side wall's ground floor is blind more often than the front's
        if ((long)i != front && r() < 0.18) continue;
        windowAt(out, w, c, y0 + s * sh, sh, ground, look.trim, shuttered, shutterC);
      }
    }
  }

  // :293 ---- the roof: a hip or a gable drawn here on a rectangular outline (eaves a little proud, gable ends in the wall), the generic roof otherwise
  // a row house's ridge runs along the street, its gables on the party walls
  const double dir = row ? jsAtan2(fw.tx, fw.tz) : longestEdgeDirection(ring);
  const double ux = jsSin(dir), uz = jsCos(dir), vx = jsCos(dir), vz = -jsSin(dir);
  double u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
  for (const P& p : ring) { const double u = p.x * ux + p.z * uz, v = p.x * vx + p.z * vz; u0 = jsMin(u0, u); u1 = jsMax(u1, u); v0 = jsMin(v0, v); v1 = jsMax(v1, v); }
  const double hu = (u1 - u0) / 2, hv = (v1 - v0) / 2, um = (u0 + u1) / 2, vm = (v0 + v1) / 2;
  const bool rect = ringArea(ring) / jsMax(1, 4 * hu * hv) >= HOUSES.rectFill && ring.size() <= 8;
  const bool hip = !row && r() * 100 < HOUSES.hipShare;
  const double rise = jsMax(HOUSES.riseMin, jsMin(HOUSES.riseMax, (hip ? jsMin(hu, hv) : hv) * HOUSES.pitch));
  const Rgb base = r() * 100 < TILE_SHARE ? pick(r, TILE_COLOURS) : SLATE;
  bool known = false;
  for (const Rgb* c : {&TILE_COLOURS[0], &TILE_COLOURS[1], &TILE_COLOURS[2], &SLATE, &ROOF_RGB_TILE, &ROOF_RGB_SLATE})
    if (jsHypot({(*c)[0] - b.roofColour[0], (*c)[1] - b.roofColour[1], (*c)[2] - b.roofColour[2]}) < 0.04) { known = true; break; }
  const Rgb k0 = gradeRoof(known ? b.roofColour : base);  // render/paris-grade.ts: slate lighter, tile a little less orange
  const double jig = 0.92 + r() * 0.16;
  const Rgb colour{k0[0] * jig, k0[1] * jig, k0[2] * jig};
  const double tile = surfaceTag("tile");
  auto P3 = [&](double u, double v, double y) -> V3 { return {ux * (um + u) + vx * (vm + v), y, uz * (um + u) + vz * (vm + v)}; };
  auto N3 = [&](double nu, double ns, double ny) -> V3 { const double l = jsHypot({nu, ns, ny}); return {(ux * nu + vx * ns) / l, ny / l, (uz * nu + vz * ns) / l}; };
  const double ye = y0 + H;
  double ridgeY = ye + rise;
  std::function<double(double, double)> roofY = [&](double, double) { return ye + rise; };
  if (rect) {
    const double kk = rise / hv;
    const double ov = HOUSES.eave;
    const double HU = hu + ov, HV = hv + ov, yE = ye - ov * kk, yR = ye + rise;
    if (hip) {
      const double rl = jsMax(0, hu - hv);
      for (double sg : {-1.0, 1.0}) {
        out.quad({P3(-HU, sg * HV, yE), P3(HU, sg * HV, yE), P3(rl, 0, yR), P3(-rl, 0, yR)}, N3(0, sg * kk, 1), UV, colour, tile);
        out.quad({P3(sg * HU, HV, yE), P3(sg * HU, -HV, yE), P3(sg * rl, 0, yR), P3(sg * rl, 0, yR)}, N3(sg * kk, 0, 1), UV, colour, tile);
      }
      roofY = [&, rise, hu, hv, ye](double u, double s) { return ye + jsMax(0, jsMin(rise * (1 - std::fabs(s) / hv), rise * (hu - std::fabs(u)) / hv)); };
    } else {
      for (double sg : {-1.0, 1.0}) {
        out.quad({P3(-HU, sg * HV, yE), P3(HU, sg * HV, yE), P3(HU, 0, yR), P3(-HU, 0, yR)}, N3(0, sg * kk, 1), UV, colour, tile);
        // the gable end, in the wall's own material
        out.quad({P3(sg * hu, -hv, ye - 0.05), P3(sg * hu, hv, ye - 0.05), P3(sg * hu, 0, yR), P3(sg * hu, 0, yR)}, N3(sg, 0, 0), UV, wallC, tag);
      }
      roofY = [rise, hv, ye](double, double s) { return ye + rise * (1 - std::fabs(s) / hv); };
    }
  } else {
    const size_t mark = out.colors.size();
    RoofSpec spec; spec.shape = hip ? "hipped" : "gabled"; spec.y = ye; spec.height = rise; spec.direction = dir; spec.colour = colour;
    ridgeY = buildRoof(out, ring, spec);
    for (size_t i = mark + 3; i < out.colors.size(); i += 4) out.colors[i] = tile;
  }

  // :339 ---- dormers, skylights, a chimney (rectangular outlines only)
  if (rect) {
    const double rh = ridgeY - ye;
    const double frontV = (fw.nx * vx + fw.nz * vz) >= 0 ? 1 : -1;
    const double free = jsMax(0, hu - (hip ? hv * 1.05 : 0.9));  // along the ridge, clear of hips and gable ends
    if (free > 0.9 && r() * 100 < HOUSES.dormerShare + (storeys == 1 ? 15 : 0) && rh > 1.7) {
      const double n = jsMin(3, std::floor(free * 2 / 3.2) + 1);
      for (double k = 0; k < n; k++) {
        const double u = n == 1 ? (r() - 0.5) * free : -free + (k + 0.5) * (2 * free) / n;
        const double sF = frontV * hv * 0.6;
        const double yb = roofY(u, sF);
        const double dh = HOUSES.dormer.h, dw = HOUSES.dormer.w / 2;
        const double yt = yb + dh;
        const double sBack = frontV * hv * (1 - (yt - ye) / rh);
        out.quad({P3(u - dw, sF, yb - 0.1), P3(u + dw, sF, yb - 0.1), P3(u + dw, sF, yt), P3(u - dw, sF, yt)}, {fw.nx, 0, fw.nz}, UV, wallC, tag);
        const double g = sF + frontV * HOUSES.relief.glass;
        out.quad({P3(u - dw * 0.62, g, yb + 0.2), P3(u + dw * 0.62, g, yb + 0.2), P3(u + dw * 0.62, g, yt - 0.2), P3(u - dw * 0.62, g, yt - 0.2)}, {fw.nx, 0, fw.nz}, UV, GLASS, surfaceTag("glass"));
        for (double sg : {-1.0, 1.0}) {
          out.quad({P3(u + sg * dw, sF, yb - 0.1), P3(u + sg * dw, sBack, yt), P3(u + sg * dw, sBack, yt), P3(u + sg * dw, sF, yt)}, N3(sg, 0, 0), UV, wallC, tag);
        }
        out.quad({P3(u - dw - 0.1, sF + frontV * 0.12, yt + 0.02), P3(u + dw + 0.1, sF + frontV * 0.12, yt + 0.02), P3(u + dw + 0.1, sBack, yt + 0.02), P3(u - dw - 0.1, sBack, yt + 0.02)},
                 {0, 1, 0}, UV, colour, tile);
      }
    }
    // skylights on the back slope
    if (free > 0.8 && rh > 1.2 && r() < 0.5) {
      const double k = r() < 0.5 ? 1 : 2;
      const double kk = rh / hv;
      for (double i = 0; i < k; i++) {
        const double rr = r();
        const double u = (k == 1 ? 0 : (i - 0.5) * 2) * jsMin(free, 1.6) + (rr - 0.5) * 0.4;
        const double sa = -frontV * hv * 0.25, sb = -frontV * hv * (0.25 + HOUSES.skylight.h / jsHypot({hv, rh}));
        const double w2 = HOUSES.skylight.w / 2;
        auto q = [&](double uu, double s) { return P3(uu, s, roofY(uu, s) + 0.05); };
        out.quad({q(u - w2, sa), q(u + w2, sa), q(u + w2, sb), q(u - w2, sb)}, N3(0, -frontV * kk, 1), UV, {0.18, 0.24, 0.3}, surfaceTag("glass"));
      }
    }
    // a chimney on the ridge, near an end (brick, a cap)
    if (r() < 0.85) {
      const double sgn = r() < 0.5 ? -1 : 1;
      const double reach = jsMax(0, hu - jsMax(1.2, hv * (hip ? 1.2 : 0.35)));
      const double u = sgn * reach * (0.6 + r() * 0.4);
      const V3 c = P3(u, 0, 0);
      chimney(out, c[0], c[2], ridgeY - 0.6, ridgeY + 1.1);
    }
  } else if (r() < 0.8) {
    chimney(out, centroid.x, centroid.z, ye, ridgeY + 0.9);
  }

  // :385 ---- the plot's street wall, garage and gate gaps, and hedge: DETACHED houses only
  if (row || !st) return;
  const double mx = fw.a.x + fw.tx * fw.L / 2, mz = fw.a.z + fw.tz * fw.L / 2;
  const std::optional<NearSt> here = nearestStreet(streets, mx, mz, HOUSES.streetReach);
  if (!here) return;
  const double setback = here->d - here->half;
  if (setback < HOUSES.onStreet || setback > HOUSES.farthest) return;
  // the wall line: along the street's tangent, at the pavement's edge, centred on the house front's foot
  double nx = mx - here->qx, nz = mz - here->qz;
  const double nl = jsOr1(jsHypot({nx, nz}));
  nx /= nl; nz /= nl;
  const double tx = here->tx, tz = here->tz;
  const double o = here->half + 0.2;
  const double Lw = jsMin(HOUSES.wall.most, jsMax(HOUSES.wall.least, fw.L + 2 * lerp(HOUSES.wall.side[0], HOUSES.wall.side[1], r())));
  const P wallBase{here->qx + nx * o, here->qz + nz * o};
  // (a Wall's normal is (tz, −tx): the line runs so that normal faces the STREET, which is what a gate's face needs)
  const P wallDir = tz * nx - tx * nz > 0 ? P{-tx, -tz} : P{tx, tz};
  const Wall wl({wallBase.x - wallDir.x * Lw / 2, wallBase.z - wallDir.z * Lw / 2}, {wallBase.x + wallDir.x * Lw / 2, wallBase.z + wallDir.z * Lw / 2});
  // a positive `off` is OUT to the street, so INTO the plot is negative
  const double intoPlot = -1;
  const P doorWorld{fw.a.x + fw.tx * doorAlong, fw.a.z + fw.tz * doorAlong};
  const double pDoor = (doorWorld.x - wl.a.x) * wl.tx + (doorWorld.z - wl.a.z) * wl.tz;
  const double gateAt = jsMax(1.2, jsMin(Lw - 1.2, pDoor));
  // the wall shall not run into another building: shorten to the first sample inside one, from the gate outward
  auto blocked = [&](double p) -> bool {
    const double x = wl.a.x + wl.tx * p, z = wl.a.z + wl.tz * p;
    for (const Other& q : others) if (q.id != b.id && inside(q.ring, x, z)) return true;
    return false;
  };
  double p0 = gateAt, p1 = gateAt;
  while (p0 > 0 && !blocked(p0 - 0.5)) p0 -= 0.5;
  while (p1 < Lw && !blocked(p1 + 0.5)) p1 += 0.5;
  if (p1 - p0 < 6) return;
  const auto& W = HOUSES.wall;
  const double wallH = lerp(W.h[0], W.h[1], r());
  const bool railed = r() * 100 < W.railShare;
  struct Gap { double a, b; bool gate; };
  std::vector<Gap> gaps{{gateAt - W.gate / 2, gateAt + W.gate / 2, true}};
  if (r() * 100 < W.garageShare) {
    auto room = [&](double side) { return side > 0 ? p1 - (gateAt + W.gate / 2) : gateAt - W.gate / 2 - p0; };
    const double side = room(1) >= room(-1) ? 1 : -1;
    if (room(side) > W.garage + 1.6) {
      const double gc = gateAt + side * (W.gate / 2 + 0.8 + W.garage / 2 + r() * jsMin(1.5, room(side) - W.garage - 1.6));
      gaps.push_back({gc - W.garage / 2, gc + W.garage / 2, false});
    }
  }
  std::stable_sort(gaps.begin(), gaps.end(), [](const Gap& g, const Gap& h) { return g.a - h.a < 0; });
  const Rgb fenceC = pick(r, WALL_RENDER);
  const bool hedgeOn = r() * 100 < HOUSES.hedge.share + (railed ? 25 : 0);
  const Rgb hedgeC = pick(r, HEDGE);
  const double hedgeH = lerp(HOUSES.hedge.over[0], HOUSES.hedge.over[1], r());
  auto gY = [&](double p) { return heightAt(wl.a.x + wl.tx * p, wl.a.z + wl.tz * p); };
  auto off = [&](double d) { return d * intoPlot; };
  std::vector<std::pair<double, double>> pieceSpans;
  double cur = p0;
  for (const Gap& g : gaps) { if (g.a > cur + 0.05) pieceSpans.push_back({cur, g.a}); cur = g.b; }
  if (p1 > cur + 0.05) pieceSpans.push_back({cur, p1});
  const double T = W.t;
  const Rgb copeC = pick(r, COPING);
  const Rgb ironC = pick(r, GATE_IRON);
  // a pier: proud of the wall both sides, a little taller, with a slab cap and a smaller block on it
  auto pillar = [&](double p, double top) {
    const double y = gY(p), h2 = W.pier / 2;
    box(out, wl, p - h2, p + h2, off(-h2), off(h2), y - 0.3, y + top + W.pierOver, fenceC, surfaceTag("stucco"));
    box(out, wl, p - h2, p + h2, off(-h2), off(h2), y - 0.3, y + W.plinthH, PLINTH, surfaceTag("ashlar"));
    const double capY = y + top + W.pierOver;
    box(out, wl, p - h2 - 0.05, p + h2 + 0.05, off(-h2 - 0.05), off(h2 + 0.05), capY, capY + 0.08, copeC, 0);
    box(out, wl, p - h2 + 0.08, p + h2 - 0.08, off(-h2 + 0.08), off(h2 - 0.08), capY + 0.08, capY + 0.16, copeC, 0);
  };
  // iron bars between two points along the line, from yA to yB above the ground there
  auto bars = [&](double s0, double s1, double yA, double yB, const Rgb& c, double spacing) {
    const double n = jsMax(2, std::floor((s1 - s0) / spacing));
    for (double k = 0; k <= n; k++) {
      const double p = s0 + ((s1 - s0) * k) / n;
      box(out, wl, p - 0.012, p + 0.012, off(-0.012), off(0.012), yA, yB + 0.06, c, 0);  // (a spike above the top rail)
    }
    for (double yy : {yA + 0.06, yB - 0.06}) box(out, wl, s0, s1, off(-0.022), off(0.022), yy - 0.025, yy + 0.025, c, 0);
  };
  const double wallTop = railed ? W.lowH : wallH;
  for (const auto& [s0, s1] : pieceSpans) {
    const double ya = gY(s0), yb = gY(s1);
    const double baseY = jsMin(ya, yb) - 0.3;
    const double topY = jsMax(ya, yb) + wallTop;
    box(out, wl, s0, s1, off(-T / 2), off(T / 2), baseY, topY, fenceC, surfaceTag("stucco"));
    box(out, wl, s0, s1, off(-T / 2 - 0.01), off(T / 2 + 0.01), baseY, jsMax(ya, yb) + W.plinthH, PLINTH, surfaceTag("ashlar"));
    box(out, wl, s0, s1, off(-T / 2 - W.copingOver), off(T / 2 + W.copingOver), topY, topY + W.coping, copeC, 0);
    if (railed) bars(s0, s1, topY + W.coping, jsMax(ya, yb) + W.railH, ironC, 0.13);
    // piers at intervals along a long run (not at the run's ends: the gaps' piers and the corners stand there)
    const double n = std::floor((s1 - s0) / W.pierEvery);
    for (double k = 1; k < n; k++) pillar(s0 + ((s1 - s0) * k) / n, railed ? W.railH - 0.1 : wallH);
    if (hedgeOn && s1 - s0 > 1.2) {
      const double hy = topY + (railed ? 0.2 + hedgeH : hedgeH);
      // lumps of shrub, not one slab: each its own length, height, depth and shade (a single box read as a green coping)
      const auto& Hh = HOUSES.hedge;
      for (double q = s0 + 0.1; q < s1 - 0.3;) {
        const double len = jsMin(s1 - 0.1 - q, lerp(Hh.lump[0], Hh.lump[1], r()));
        const double dz = (r() - 0.5) * Hh.jitter;
        const double top = hy + (r() - 0.5) * 2 * Hh.bump;
        const Rgb sc = shade(hedgeC, 0.85 + r() * 0.3);
        box(out, wl, q, q + len, off(Hh.behind - Hh.w / 2 + dz), off(Hh.behind + Hh.w / 2 + dz), baseY + 0.4, top, sc, surfaceTag("clipped"));
        q += len * (0.85 + r() * 0.1);  // (they overlap a little)
      }
    }
  }
  // the run's two ends
  if (!pieceSpans.empty()) { pillar(pieceSpans[0].first, railed ? W.railH - 0.1 : wallH); pillar(pieceSpans.back().second, railed ? W.railH - 0.1 : wallH); }
  for (const Gap& g : gaps) {
    const double gateH = jsMin(jsMax(wallH, W.railH), 1.9);
    pillar(g.a - W.pier / 2, gateH); pillar(g.b + W.pier / 2, gateH);
    const double ym = gY((g.a + g.b) / 2);
    if (g.gate) {
      // a wrought-iron gate: a frame, bars, a solid kick panel at the foot
      const Rgb c = r() < 0.75 ? ironC : pick(r, GATE_IRON);
      bars(g.a + 0.03, g.b - 0.03, ym + 0.05, ym + gateH, c, 0.11);
      wl.rect(out, g.a + 0.03, g.b - 0.03, ym + 0.05, ym + 0.45, off(0), c, surfaceTag("metal"));
      for (double p : {g.a + 0.04, g.b - 0.04}) box(out, wl, p - 0.03, p + 0.03, off(-0.03), off(0.03), ym, ym + gateH + 0.04, c, 0);
      box(out, wl, g.a, g.b, off(-T / 2), off(T / 2), ym - 0.05, ym + 0.02, {0.62, 0.6, 0.57}, 0);
    } else {
      // a sliding garage gate: solid, in horizontal slats (or, a quarter of them, iron bars over a kick panel)
      const double gh = jsMin(gateH, 1.8);
      if (r() < 0.25) {
        bars(g.a + 0.05, g.b - 0.05, ym + 0.05, ym + gh, ironC, 0.12);
      } else {
        const Rgb c = pick(r, GARAGE_GATE);
        wl.rect(out, g.a + 0.05, g.b - 0.05, ym + 0.05, ym + gh, off(0.02), c, surfaceTag("metal"));
        for (double y = ym + 0.05 + W.slat; y < ym + gh - 0.02; y += W.slat) box(out, wl, g.a + 0.05, g.b - 0.05, off(-0.01), off(0.0), y - 0.012, y + 0.012, shade(c, 0.72), 0);
      }
      // the drive: a strip of paving from the pavement to the house
      const double d = jsMin(setback + 0.3, 6);
      out.quad({wl.at(g.a, ym + 0.04, off(0.1)), wl.at(g.b, ym + 0.04, off(0.1)), wl.at(g.b, ym + 0.04, off(d)), wl.at(g.a, ym + 0.04, off(d))}, {0, 1, 0}, UV, DRIVE, surfaceTag("concrete"));
    }
  }
}

/** :181 parisHousesLayer.build up to its Babylon tail: `tileBuildings` the tile's own (near.tile.buildings), `around` / `edges` its 3x3 (near.around).
 *  `hv` (optional) gets the vertex count after each house, as the golden records it. */
struct TileResult { MeshBuilder mesh; int houses = 0; };
inline TileResult buildTile(const std::vector<const PackedBuilding*>& tileBuildings, const std::vector<const PackedBuilding*>& around, const std::vector<const PackedEdge*>& edges,
                            const HeightFn& heightAt, std::vector<size_t>* hv = nullptr) {
  TileResult res;
  std::vector<const PackedBuilding*> hs;
  for (const PackedBuilding* b : tileBuildings) if (isMansardHouse(*b) && (b->minHeight ? *b->minHeight : 0) < 2) hs.push_back(b);
  if (hs.empty()) return res;
  res.houses = (int)hs.size();
  std::vector<Other> others;
  for (const PackedBuilding* b : around) {
    if ((b->minHeight ? *b->minHeight : 0) >= 2) continue;
    Other o{b->id, toP(unpackPoints(b->ring)), isMansardHouse(*b), b->height ? *b->height : 9, 0};
    o.area = std::fabs(shoelace(o.ring));
    others.push_back(std::move(o));
  }
  std::vector<Street> streets;
  for (const PackedEdge* e : edges) if (!e->foot && !e->park && e->width > 2) streets.push_back({e, toP(unpackPoints(e->points))});
  for (const PackedBuilding* b : hs) {
    try { drawHouse(res.mesh, *b, others, streets, heightAt); } catch (...) { /* a bad outline is one house missing, not a tile */ }
    if (hv) hv->push_back(res.mesh.vertexCount());
  }
  return res;
}

}  // namespace houses
}  // namespace geo
