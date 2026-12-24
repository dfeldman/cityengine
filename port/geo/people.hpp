// people.hpp — the people who are placed rather than walk: src/render/beach-crowd.ts (loungers on the sand, their towels, umbrellas and chairs, with avatarkit src/props/beach.ts),
// src/render/buskers.ts (where they play, the instruments, their cases, the listeners), src/render/cable-riders.ts with sf/trains.ts CABLE_SEATS (who sits where on a cable car).
// Placement and meshes only; the bodies' bakes and the instance buffers are godot/src/crowd_bake.cpp and people_port.cpp. TS names kept, `// file:N` tags. Golden: port/golden/people.ts.
#pragma once
#include <algorithm>
#include <map>
#include "avatarkit/bjs.hpp"
#include "avatarkit/jsmath.hpp"
#include "beach_surf.hpp"
#include "street_entertainers.hpp"

namespace geo {
namespace people {

using street_entertainers::Rgb; using street_entertainers::V3; using street_entertainers::hash; using street_entertainers::pick; using street_entertainers::TAU;
using street_entertainers::SKINS; using street_entertainers::HAIRS;
using avatarkit::bjs::Vector3; using avatarkit::jsPow;
constexpr int BAKE_FRAMES = 16;   // beach-crowd.ts:34, buskers.ts:73, cable-riders.ts:33
struct Look4 { Rgb skin, top, bottom, hair; };
struct PersonAt { int variant = 0; double x = 0, y = 0, z = 0, yaw = 0, phase = 0; Look4 look; };   // y without the body's lift

// ================================================================ beach-crowd.ts
namespace beach {
constexpr double NEAR_WATER = 16, FAR_WATER = 80, GRID = 9, SHARE = 0.2, SHORE_REACH = 120, SHORE_CELL = 20;
constexpr int BODIES = 8;                        // the constructor's count
constexpr const char* CLIPS[4] = {"Lie_Back_Loop", "Lie_Front_Loop", "Sit_Ground_Loop", "Sit_Knees_Loop"};
constexpr double TOWEL_AT[4] = {0.1, 0.05, 0.35, 0.15};
inline const Rgb SUITS[9] = {{0.85, 0.15, 0.15}, {0.12, 0.35, 0.85}, {0.95, 0.65, 0.1}, {0.1, 0.6, 0.45}, {0.9, 0.3, 0.55}, {0.1, 0.1, 0.12}, {0.95, 0.95, 0.93}, {0.45, 0.3, 0.75}, {0.15, 0.2, 0.4}};
inline const std::vector<Rgb> TOWELS[6] = {{{0.9, 0.2, 0.2}, {0.96, 0.95, 0.9}}, {{0.15, 0.4, 0.8}, {0.96, 0.95, 0.9}}, {{0.98, 0.75, 0.15}, {0.95, 0.4, 0.2}}, {{0.2, 0.65, 0.6}, {0.96, 0.95, 0.9}, {0.95, 0.55, 0.3}}, {{0.55, 0.3, 0.7}, {0.95, 0.75, 0.85}}, {{0.12, 0.2, 0.35}, {0.9, 0.85, 0.7}}};
inline const std::vector<Rgb> UMBRELLAS[4] = {{{0.92, 0.2, 0.18}, {0.97, 0.96, 0.92}}, {{0.15, 0.45, 0.85}, {0.97, 0.96, 0.92}}, {{0.98, 0.78, 0.2}, {0.97, 0.96, 0.92}}, {{0.1, 0.6, 0.5}, {0.98, 0.9, 0.3}}};
inline const Rgb CHAIRS[3] = {{0.2, 0.45, 0.8}, {0.9, 0.3, 0.25}, {0.15, 0.6, 0.45}};
constexpr int NPROPS = 13;                       // six towels, four umbrellas, three chairs

// props/beach.ts:24 Builder
struct Builder : MeshBuilder {
  uint32_t vertex(const V3& p, const V3& n, const Rgb& c) { positions.insert(positions.end(), {p[0], p[1], p[2]}); normals.insert(normals.end(), {n[0], n[1], n[2]}); colors.insert(colors.end(), {c[0], c[1], c[2], 1}); return (uint32_t)(positions.size() / 3 - 1); }
  void face(const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& col, bool both = false, const Rgb* back = nullptr) {
    const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v[3] = {d[0] - a[0], d[1] - a[1], d[2] - a[2]}; V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double L = jsOr1(jsHypot({n[0], n[1], n[2]})); for (double& x : n) x /= L;
    const uint32_t i = vertex(a, n, col), j = vertex(b, n, col), k = vertex(c, n, col), l = vertex(d, n, col); indices.insert(indices.end(), {i, k, j, i, l, k});
    if (both) { const V3 bn = {-n[0], -n[1], -n[2]}; const Rgb& bc = back ? *back : col; const uint32_t i2 = vertex(a, bn, bc), j2 = vertex(b, bn, bc), k2 = vertex(c, bn, bc), l2 = vertex(d, bn, bc); indices.insert(indices.end(), {i2, j2, k2, i2, k2, l2}); }
  }
  void pole(double x, double z, double y0, double y1, double r, const Rgb& col, int sides = 6) {
    for (int s = 0; s < sides; s++) { const double a0 = ((double)s / sides) * JS_PI * 2, a1 = ((double)(s + 1) / sides) * JS_PI * 2; auto p = [&](double a, double y) { return V3{x + jsCos(a) * r, y, z + jsSin(a) * r}; }; face(p(a0, y0), p(a0, y1), p(a1, y1), p(a1, y0), col); }
  }
  void strut(const V3& a, const V3& b, double w, const Rgb& col) {
    const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, L = jsOr1(jsHypot({d[0], d[1], d[2]})), t[3] = {d[0] / L, d[1] / L, d[2] / L}; const V3 up = std::fabs(t[1]) > 0.9 ? V3{1, 0, 0} : V3{0, 1, 0};
    double s[3] = {t[1] * up[2] - t[2] * up[1], t[2] * up[0] - t[0] * up[2], t[0] * up[1] - t[1] * up[0]}; const double sl = jsHypot({s[0], s[1], s[2]}); for (double& x : s) x = (x / sl) * w;
    double u[3] = {t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]}; const double ul = jsHypot({u[0], u[1], u[2]}); for (double& x : u) x = (x / ul) * w;
    auto c = [&](const V3& p, int i, int j) { return V3{p[0] + s[0] * i + u[0] * j, p[1] + s[1] * i + u[1] * j, p[2] + s[2] * i + u[2] * j}; };
    static const int F[4][4] = {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}}; for (const auto& f : F) face(c(a, f[0], f[1]), c(a, f[2], f[3]), c(b, f[2], f[3]), c(b, f[0], f[1]), col);
  }
};
inline Builder towel(const std::vector<Rgb>& cols, int S, double seed) {   // :79
  Builder b; const double L = 1.7, W = 0.8; const int NX = 4, NZ = S * 2; auto h = [&](int i, int j) { const double v = jsSin(i * 12.9898 + j * 78.233 + seed * 3.17) * 43758.5453; return (v - std::floor(v)) * 0.012; };
  for (int j = 0; j < NZ; j++) { const Rgb& col = cols[(size_t)std::floor(((double)j / NZ) * S) % cols.size()];
    for (int i = 0; i < NX; i++) { const double x0 = -W / 2 + ((double)i / NX) * W, x1 = -W / 2 + ((double)(i + 1) / NX) * W, z0 = -L / 2 + ((double)j / NZ) * L, z1 = -L / 2 + ((double)(j + 1) / NZ) * L; b.face({x0, 0.008 + h(i, j), z0}, {x0, 0.008 + h(i, j + 1), z1}, {x1, 0.008 + h(i + 1, j + 1), z1}, {x1, 0.008 + h(i + 1, j), z0}, col); } }
  return b;
}
inline Builder beachUmbrella(const std::vector<Rgb>& cols) {   // :101
  Builder b; const double R = 1.05, H = 2.15; const int N = 8; const Rgb POLE = {0.92, 0.92, 0.9}; b.pole(0, 0, -0.25, H + 0.32, 0.022, POLE); const double rim = H - 0.05, mid = H + 0.16, apex = H + 0.3;
  for (int s = 0; s < N; s++) {
    const Rgb& col = cols[(size_t)s % cols.size()]; const Rgb sh = {col[0] * 0.55, col[1] * 0.55, col[2] * 0.55}; const double a0 = ((double)s / N) * JS_PI * 2, a1 = ((double)(s + 1) / N) * JS_PI * 2, am = (a0 + a1) / 2; auto at = [](double a, double r, double y) { return V3{jsCos(a) * r, y, jsSin(a) * r}; };
    b.face(at(a0, R, rim), at(a0, R * 0.55, mid), at(a1, R * 0.55, mid), at(a1, R, rim), col, true, &sh); b.face(at(a0, R * 0.55, mid), at(a0, 0.02, apex), at(a1, 0.02, apex), at(a1, R * 0.55, mid), col, true, &sh);
    b.face(at(a0, R, rim - 0.01), at(a0, R, rim - 0.1), at(am, R, rim - 0.17), at(am, R, rim - 0.01), col, true, &sh); b.face(at(am, R, rim - 0.01), at(am, R, rim - 0.17), at(a1, R, rim - 0.1), at(a1, R, rim - 0.01), col, true, &sh);
    b.strut(at(a0, 0.03, mid - 0.02), at(a0, R * 0.98, rim - 0.02), 0.008, POLE);
  }
  b.pole(0, 0, apex, apex + 0.06, 0.03, POLE, 8); return b;
}
inline Builder beachChair(const Rgb& c) {   // :135
  Builder b; const Rgb F = {0.78, 0.79, 0.8}; const double W = 0.27, seatY = 0.22, backTop = 0.75;
  for (const double x : {-W, W}) { b.strut({x, 0, -0.32}, {x, seatY + 0.05, -0.28}, 0.012, F); b.strut({x, 0, 0.18}, {x, seatY, 0.12}, 0.012, F); b.strut({x, seatY + 0.05, -0.28}, {x, seatY, 0.12}, 0.012, F); b.strut({x, seatY, 0.12}, {x, backTop, 0.42}, 0.012, F); b.strut({x, seatY + 0.2, -0.24}, {x, seatY + 0.24, 0.2}, 0.014, F); }
  b.face({-W, seatY + 0.04, -0.27}, {-W, seatY - 0.02, 0.0}, {W, seatY - 0.02, 0.0}, {W, seatY + 0.04, -0.27}, c, true); b.face({-W, seatY - 0.02, 0.0}, {-W, seatY, 0.12}, {W, seatY, 0.12}, {W, seatY - 0.02, 0.0}, c, true); b.face({-W, seatY, 0.12}, {-W, backTop - 0.03, 0.41}, {W, backTop - 0.03, 0.41}, {W, seatY, 0.12}, c, true); return b;
}
inline MeshBuilder propMesh(int i) { return i < 6 ? towel(TOWELS[i], 5 + (i % 3) * 2, i + 1) : i < 10 ? beachUmbrella(UMBRELLAS[i - 6]) : beachChair(CHAIRS[i - 10]); }

// beach-surf.ts:624 shoreFrame
struct Shore { double s, nx, nz; };
struct ShoreFrame {
  struct Q { double x, z, nx, nz; }; std::map<std::pair<int, int>, std::vector<Q>> grid;
  explicit ShoreFrame(const std::vector<beachsurf::Run>& runs) { for (const auto& r : runs) for (size_t i = 0; i < r.pts.size(); i++) grid[{(int)std::floor(r.pts[i].x / SHORE_CELL), (int)std::floor(r.pts[i].z / SHORE_CELL)}].push_back({r.pts[i].x, r.pts[i].z, r.nx[i], r.nz[i]}); }
  bool at(double x, double z, Shore& o, double SHORE_REACH = people::beach::SHORE_REACH) const {
    const int cx = (int)std::floor(x / SHORE_CELL), cz = (int)std::floor(z / SHORE_CELL), R = (int)std::ceil(SHORE_REACH / SHORE_CELL); double best = SHORE_REACH * SHORE_REACH; const Q* n = nullptr;
    for (int j = cz - R; j <= cz + R; j++) for (int i = cx - R; i <= cx + R; i++) { auto it = grid.find({i, j}); if (it != grid.end()) for (const Q& q : it->second) { const double d2 = (q.x - x) * (q.x - x) + (q.z - z) * (q.z - z); if (d2 < best) { best = d2; n = &q; } } }
    if (!n) return false; o = {(x - n->x) * n->nx + (z - n->z) * n->nz, n->nx, n->nz}; return true;
  }
};
inline bool inBeachZone(const std::vector<beachsurf::Zone>& zones, double x, double z) { for (const auto& q : zones) if (q.water == "beach" && x >= q.bbox[0] && x <= q.bbox[2] && z >= q.bbox[1] && z <= q.bbox[3] && beachsurf::inRingFlat(q.ring, x, z)) return true; return false; }

struct PropAt { int prop = 0; double x = 0, y = 0, z = 0; std::array<V3, 3> col; };   // the images of the axes: an umbrella's lean, then its yaw
struct Tile { std::vector<PersonAt> people; std::vector<PropAt> props; };
inline PropAt put(int prop, double x, double y, double z, double yaw, double tilt = 0, double tiltYaw = 0) {   // :200
  const double cy = jsCos(yaw), sy = jsSin(yaw), ct = jsCos(tilt), st = jsSin(tilt), cty = jsCos(tiltYaw), sty = jsSin(tiltYaw); PropAt p; p.prop = prop; p.x = x; p.y = y; p.z = z;
  for (int k = 0; k < 3; k++) { const double px = k == 0, py = k == 1, pz = k == 2; double ax = px * cty - pz * sty, az = px * sty + pz * cty; const double ay = py * ct - az * st; az = py * st + az * ct; const double bx = ax * cty + az * sty, bz = -ax * sty + az * cty; p.col[(size_t)k] = {bx * cy + bz * sy, ay, -bx * sy + bz * cy}; }
  return p;
}
// :181 the layer's build
inline Tile layerBuild(const TileData& tile, double rx0, double rz0, double rx1, double rz1, const ShoreFrame& shore, const std::vector<beachsurf::Zone>& zones, const std::function<double(double, double)>& rawHeightAt) {
  Tile out; std::vector<const TileArea*> sand; for (const TileArea& a : tile.areas) if (a.kind == "sand") sand.push_back(&a); if (sand.empty()) return out;
  auto onSand = [&](double x, double z) { for (const TileArea* a : sand) { if (!beachsurf::inRingFlat(a->ring, x, z)) continue; bool hole = false; for (const auto& h : a->holes) hole = hole || beachsurf::inRingFlat(h, x, z); if (!hole) return true; } return false; };
  for (double gz = std::floor(rz0 / GRID) * GRID; gz < rz1; gz += GRID) for (double gx = std::floor(rx0 / GRID) * GRID; gx < rx1; gx += GRID) {
    if (hash(gx, gz, 1) > SHARE) continue; const double x = gx + (hash(gx, gz, 2) - 0.5) * GRID * 0.7, z = gz + (hash(gx, gz, 3) - 0.5) * GRID * 0.7; if (x < rx0 || x >= rx1 || z < rz0 || z >= rz1) continue;
    Shore f; if (!shore.at(x, z, f) || -f.s < NEAR_WATER || -f.s > FAR_WATER || !inBeachZone(zones, x, z) || !onSand(x, z)) continue;
    const double yaw0 = jsAtan2(f.nx, f.nz) + (hash(gx, gz, 4) - 0.5) * 0.8, tx = jsCos(yaw0), tz = -jsSin(yaw0); const int n = 1 + (int)std::floor(hash(gx, gz, 5) * 2.6);
    for (int p = 0; p < n; p++) {
      const double off = (p - (n - 1) / 2.0) * 1.05, px = x + tx * off, pz = z + tz * off; if (!onSand(px, pz)) continue; auto h = [&](double k) { return hash(gx + p, gz, k); };
      PersonAt q; q.variant = (int)std::floor(h(6) * BODIES) % BODIES; const int clip = q.variant % 4; q.x = px; q.y = rawHeightAt(px, pz); q.z = pz; q.yaw = yaw0 + (h(7) - 0.5) * 0.35 + (clip == 1 && h(8) < 0.5 ? JS_PI : 0); const double along = TOWEL_AT[clip];
      out.props.push_back(put((int)std::floor(h(9) * 6), px + jsSin(q.yaw) * along, q.y, pz + jsCos(q.yaw) * along, q.yaw)); q.phase = h(10) * BAKE_FRAMES; q.look = {pick(SKINS, h(11)), pick(SUITS, h(12)), pick(SUITS, h(13)), pick(HAIRS, h(14))}; out.people.push_back(q);
    }
    if (hash(gx, gz, 15) < 0.4) { const double ux = x - jsSin(yaw0) * 1.25 + tx * 0.52, uz = z - jsCos(yaw0) * 1.25 + tz * 0.52; out.props.push_back(put(6 + (int)std::floor(hash(gx, gz, 16) * 4), ux, rawHeightAt(ux, uz), uz, hash(gx, gz, 17) * JS_PI * 2, 0.22, yaw0 - JS_PI)); }
    if (hash(gx, gz, 18) < 0.18) { const double cx = x + tx * (n * 0.55 + 0.7), cz = z + tz * (n * 0.55 + 0.7); out.props.push_back(put(10 + (int)std::floor(hash(gx, gz, 19) * 3), cx, rawHeightAt(cx, cz), cz, yaw0 + JS_PI)); }
  }
  return out;
}
}  // namespace beach

// ================================================================ cable-riders.ts
namespace cable {
constexpr int CABLE = 3, BODIES = 4;        // life.ts kind; two standing (0, 2), two sitting (1, 3)
constexpr double FLOOR = 0.78, BOARD = 0.78 - 0.21, CAR_UP = 0.25, TAKEN = 0.68;
inline const Rgb TOPS[9] = {{0.8, 0.2, 0.2}, {0.2, 0.35, 0.7}, {0.95, 0.85, 0.3}, {0.92, 0.92, 0.92}, {0.15, 0.15, 0.18}, {0.3, 0.6, 0.35}, {0.85, 0.5, 0.6}, {0.55, 0.4, 0.3}, {0.9, 0.55, 0.2}};
inline const Rgb BOTTOMS[5] = {{0.18, 0.22, 0.35}, {0.12, 0.12, 0.14}, {0.55, 0.5, 0.42}, {0.3, 0.3, 0.32}, {0.62, 0.62, 0.66}};
struct Seat { double x, y, z, yaw; bool standing; };
inline const std::vector<Seat>& seats(bool california) {   // trains.ts:259
  static const std::vector<Seat> p = [] { std::vector<Seat> o; for (const int sd : {-1, 1}) { for (const double z : {3.5, 2.75, 1.1}) o.push_back({sd * 1.42, BOARD, z, sd * JS_PI / 2, true}); if (sd < 0) for (const double z : {2.9, 1.8}) o.push_back({sd * 0.62, FLOOR, z, sd * JS_PI / 2, false}); for (const double z : {-2.5, -1.3}) o.push_back({sd * 0.7, FLOOR, z, -sd * JS_PI / 2, false}); } return o; }();
  static const std::vector<Seat> c = [] { std::vector<Seat> o; for (const int e : {-1, 1}) for (const int sd : {-1, 1}) { for (const double z : {4.0, 2.3}) o.push_back({sd * 1.44, BOARD, e * z, sd * JS_PI / 2, true}); if (!(e > 0 && sd > 0)) o.push_back({sd * 0.62, FLOOR, e * 3.15, sd * JS_PI / 2, false}); } for (const int sd : {-1, 1}) for (const double z : {-0.8, 0.8}) o.push_back({sd * 0.7, FLOOR, z, -sd * JS_PI / 2, false}); return o; }();
  return california ? c : p;
}
// :150 the people on one car, `y` the car's (0.25 under its floor frame)
template <class F> inline void riders(double x, double y, double z, double heading, double pitch, double len, double seed, F&& each) {
  const auto& list = seats(len > 8.8); const double cp = jsCos(pitch), sp = jsSin(pitch), ch = jsCos(heading), sh = jsSin(heading);
  for (size_t k = 0; k < list.size(); k++) {
    const Seat& s = list[k]; if (hash(seed, (double)k, 0) > TAKEN) continue; PersonAt p; p.variant = 2 * ((int)std::floor(hash(seed + 7, (double)k, 0) * 2) % 2) + (s.standing ? 0 : 1);
    const double ly = s.y * cp - s.z * sp, lz = s.y * sp + s.z * cp; p.x = x + s.x * ch + lz * sh; p.y = CAR_UP + y + ly; p.z = z - s.x * sh + lz * ch; p.yaw = heading + s.yaw;
    const double q = seed * 13 + (double)k; p.phase = std::fmod(q * 3.7, BAKE_FRAMES); p.look = {pick(SKINS, hash(q, 1, 0)), pick(TOPS, hash(q, 2, 0)), pick(BOTTOMS, hash(q, 3, 0)), pick(HAIRS, hash(q, 4, 0))}; each(p);
  }
}
}  // namespace cable

// ================================================================ buskers.ts
namespace busk {
enum What { GUITAR = 0, ACCORDION, TRUMPET, CROWD };
constexpr int NKINDS = 4, STRUM_N = 4, BELLOWS_N = 2, BOB_N = 1, LISTEN_MAX = 2, CAP = 64;
constexpr double MIN_WALK = 3.2, MIN_PEDESTRIAN = 6, PER_M = 260, SPACING = 45, METRO_ODDS = 0.35, METRO_AT = 6, ACROSS = 0.62, REPICK = 15, BELLOWS_K = 0.14, CLEAR_H = 0.35, CASE_AT = 0.85, ROAD_MARGIN = 0.4;
constexpr double LISTEN_FWD[2] = {1.3, 2.0}, LISTEN_SIDE[2] = {1.2, 2.2}, LIPS[2] = {-0.05, 0.11};
inline const Rgb TOPS[10] = {{0.12, 0.14, 0.22}, {0.1, 0.1, 0.11}, {0.62, 0.48, 0.32}, {0.45, 0.45, 0.47}, {0.92, 0.91, 0.88}, {0.55, 0.14, 0.14}, {0.2, 0.32, 0.5}, {0.3, 0.36, 0.26}, {0.78, 0.6, 0.5}, {0.85, 0.82, 0.7}};
inline const Rgb BOTTOMS[5] = {{0.16, 0.2, 0.32}, {0.1, 0.1, 0.12}, {0.5, 0.45, 0.38}, {0.28, 0.28, 0.3}, {0.2, 0.26, 0.42}};
inline const Rgb WOODS[5] = {{0.78, 0.55, 0.28}, {0.55, 0.32, 0.16}, {0.88, 0.7, 0.42}, {0.3, 0.17, 0.1}, {0.1, 0.1, 0.1}}, ACCORDIONS[5] = {{0.7, 0.08, 0.1}, {0.08, 0.08, 0.09}, {0.92, 0.9, 0.86}, {0.1, 0.25, 0.55}, {0.15, 0.4, 0.25}};
inline const Rgb BRASS = {0.86, 0.68, 0.25}, DARK = {0.1, 0.09, 0.09}, VELVET = {0.28, 0.04, 0.06}, STEEL = {0.75, 0.76, 0.78}, ONE = {1, 1, 1};
struct Busk { double x = 0, y = 0, z = 0, yaw = 0; int what = GUITAR; double h = 0; };

inline int choose(const std::string& region, double x, double z) {   // :498
  static const double P[3] = {3, 3, 1.5}, SF[3] = {4, 0.8, 2}; const double* w = region == "san-francisco" ? SF : P; double r = hash(x, z, 31) * (0.0 + w[0] + w[1] + w[2]);
  for (int k = 0; k < 3; k++) { r -= w[k]; if (r <= 0) return k; } return GUITAR;
}
// :506 the layer's build: `own` the tile, `roads` its edges and the block's round it
inline std::vector<Busk> layerBuild(const TileData& own, const std::vector<const PackedEdge*>& around, const std::string& region, const std::function<double(double, double)>& heightAt) {
  std::vector<Busk> out; struct Road { std::vector<XZ> p; double half; }; std::vector<Road> roads; bool have = false;
  auto road = [&](const PackedEdge& e) { if (e.kind != "pedestrian" && e.kind != "footway" && !e.tunnel) roads.push_back({unpackPoints(e.points), e.width / 2 + ROAD_MARGIN}); };
  auto onRoad = [&](double x, double z) {
    if (!have) { have = true; for (const PackedEdge& e : own.edges) road(e); for (const PackedEdge* e : around) road(*e); }
    for (const Road& r : roads) for (size_t i = 0; i + 1 < r.p.size(); i++) { const XZ &a = r.p[i], &b = r.p[i + 1]; const double ex = b.x - a.x, ez = b.z - a.z, L = jsOr1(ex * ex + ez * ez), t = jsMax(0, jsMin(1, ((x - a.x) * ex + (z - a.z) * ez) / L)); if (jsHypot({x - a.x - ex * t, z - a.z - ez * t}) < r.half) return true; }
    return false;
  };
  auto add = [&](double x, double z, double yaw) { if (onRoad(x, z) || onRoad(x + jsSin(yaw) * CASE_AT, z + jsCos(yaw) * CASE_AT)) return; out.push_back({x, heightAt(x, z), z, yaw, choose(region, x, z), hash(x, z, 37)}); };
  static const char* STREETS[] = {"primary", "secondary", "tertiary", "residential", "unclassified", "living_street", "pedestrian"};
  for (const PackedEdge& e : own.edges) {
    bool st = false; for (const char* s : STREETS) st = st || e.kind == s; if (!st || e.park || e.onModel || e.inSquare || e.crossing || e.bridge || (e.service && !e.service->empty()) || !onSurface(e)) continue;
    const bool ped = e.kind == "pedestrian" && e.walk < MIN_WALK; if (!ped && e.walk < MIN_WALK) continue; if (ped && e.width < MIN_PEDESTRIAN) continue;
    const double off = ped ? e.width / 2 - 1.3 : e.width / 2 + e.walk * ACROSS; const auto p = unpackPoints(e.points);
    for (size_t i = 0; i + 1 < p.size(); i++) { const XZ &a = p[i], &b = p[i + 1]; const double L = jsHypot({b.x - a.x, b.z - a.z}); if (L < 1) continue; const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
      for (double s = 1; s < L - 1; s += 2) { const double cx = jsRound((a.x + tx * s) / 2), cz = jsRound((a.z + tz * s) / 2); if (hash(cx, cz, 29) > 2 / PER_M) continue; const int side = hash(cx, cz, 33) < 0.5 ? 1 : -1; const double nx = -tz * side, nz = tx * side; add(a.x + tx * s + nx * off, a.z + tz * s + nz * off, jsAtan2(-nx, -nz)); } }
  }
  for (const PackedFurniture& f : own.furniture) { if (f.kind != "metro" || hash(f.x, f.z, 41) > METRO_ODDS) continue; const double a = hash(f.x, f.z, 43) * TAU; add(f.x + jsSin(a) * METRO_AT, f.z + jsCos(a) * METRO_AT, a + (hash(f.x, f.z, 47) - 0.5) * 1.5); }
  return out;
}
inline void clearPoints(const Busk& s, double (&p)[5][2]) { const double fx = jsSin(s.yaw), fz = jsCos(s.yaw); const double q[5][2] = {{0, 0}, {fx * CASE_AT, fz * CASE_AT}, {fz * 0.6, -fx * 0.6}, {-fz * 0.6, fx * 0.6}, {-fx * 0.5, -fz * 0.5}}; for (int i = 0; i < 5; i++) { p[i][0] = s.x + q[i][0]; p[i][1] = s.z + q[i][1]; } }   // :612

// ---- the instruments, built at the baked body's own hands (:248..)
struct Grip { Vector3 handR, handL, head, foreR, foreL; };
using UV = std::array<double, 2>;
inline V3 v3(const Vector3& v) { return {v.x, v.y, v.z}; }
inline Vector3 unit(Vector3 v) { v.normalize(); return v; }
inline Vector3 along(const Vector3& a, const Vector3& b, double t) { return a.add(b.subtract(a).scale(t)); }
inline const std::array<V2, 4> QUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline void slab(MeshBuilder& out, const std::vector<UV>& ring, const Vector3& o, const Vector3& U, const Vector3& V, const Vector3& N, double d0, double d1, const Rgb& face, double faceTag, const Rgb& side, double sideTag = FIXED) {
  auto at = [&](const UV& p, double d) { return v3(o.add(U.scale(p[0])).add(V.scale(p[1])).add(N.scale(d))); }; double cu = 0, cv = 0; for (const UV& p : ring) { cu += p[0] / (double)ring.size(); cv += p[1] / (double)ring.size(); } const UV c = {cu, cv};
  for (size_t i = 0; i < ring.size(); i++) { const UV &p = ring[i], &q = ring[(i + 1) % ring.size()];
    out.quad({at(c, d1), at(p, d1), at(q, d1), at(q, d1)}, v3(N), QUV, face, faceTag); out.quad({at(c, d0), at(p, d0), at(q, d0), at(q, d0)}, v3(N.scale(-1)), QUV, side, sideTag);
    double nu = q[1] - p[1], nv = -(q[0] - p[0]); if (nu * ((p[0] + q[0]) / 2 - cu) + nv * ((p[1] + q[1]) / 2 - cv) < 0) { nu = -nu; nv = -nv; }
    out.quad({at(p, d0), at(q, d0), at(q, d1), at(p, d1)}, v3(unit(U.scale(nu).add(V.scale(nv)))), QUV, side, sideTag); }
}
inline void tube(MeshBuilder& out, const Vector3& a, const Vector3& b, double r0, double r1, const Rgb& colour, int n = 8) {
  const Vector3 t = unit(b.subtract(a)), s = unit(Vector3::Cross(std::fabs(t.y) > 0.9 ? Vector3(1, 0, 0) : Vector3(0, 1, 0), t)), u = Vector3::Cross(t, s); auto dir = [&](double k) { return s.scale(jsCos((k / n) * TAU)).add(u.scale(jsSin((k / n) * TAU))); };
  for (int k = 0; k < n; k++) { const Vector3 d0 = dir(k), d1 = dir(k + 1), mid = dir(k + 0.5); out.quad({v3(a.add(d0.scale(r0))), v3(a.add(d1.scale(r0))), v3(b.add(d1.scale(r1))), v3(b.add(d0.scale(r1)))}, v3(mid), QUV, colour, FIXED); }
}
inline std::vector<UV> circle(double cu, double cv, double r, int n = 12) { std::vector<UV> o; for (int i = 0; i < n; i++) o.push_back({cu + jsCos(((double)i / n) * TAU) * r, cv + jsSin(((double)i / n) * TAU) * r}); return o; }
inline std::vector<UV> rect(double u0, double u1, double v0, double v1) { return {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}; }
constexpr double G_LEN = 0.5, G_LOWER[2] = {0.185, 0.185}, G_UPPER[2] = {0.14, 0.37}, G_WAIST = 0.115, G_HOLE = 0.34, G_HOLER = 0.043, G_BRIDGE = 0.15, G_DEPTH = 0.095;
inline std::vector<UV> guitarOutline(double scale = 1, int n = 14) {
  auto half = [](double v) { const double a = jsPow(G_LOWER[0], 2) - jsPow(v - G_LOWER[1], 2), b = jsPow(G_UPPER[0], 2) - jsPow(v - G_UPPER[1], 2), w = jsMax(a > 0 ? std::sqrt(a) : 0, b > 0 ? std::sqrt(b) : 0); return v > G_LOWER[1] && v < G_UPPER[1] ? jsMax(w, G_WAIST) : w; };
  std::vector<double> vs; for (int i = 0; i <= n; i++) vs.push_back((G_LEN * (1 - jsCos((JS_PI * i) / n))) / 2); std::vector<UV> o; for (double v : vs) o.push_back({half(v) * scale, v * scale}); for (int i = n - 1; i >= 1; i--) o.push_back({-half(vs[(size_t)i]) * scale, vs[(size_t)i] * scale}); return o;
}
inline MeshBuilder guitarMesh(const Grip& g) {   // :316
  MeshBuilder o; const Vector3 hole(g.handR.x * 0.55 + g.handL.x * 0.05, g.handR.y - 0.02, jsMax(0.14, g.handR.z - 0.06)), fret = g.handL.add(unit(g.handL.subtract(g.foreL)).scale(0.04)), V = unit(fret.subtract(hole)), fwd(0, 0, 1), N = unit(fwd.subtract(V.scale(Vector3::Dot(V, fwd)))), U = unit(Vector3::Cross(N, V)), O = hole.subtract(V.scale(G_HOLE)).subtract(N.scale(G_DEPTH / 2));
  const double D = G_DEPTH; const Rgb SIDES = {0.32, 0.18, 0.09}, FRET = {0.13, 0.08, 0.05}, PALE = {0.88, 0.84, 0.72};
  slab(o, guitarOutline(), O, U, V, N, 0, D, ONE, BODY, SIDES); slab(o, circle(0, G_HOLE, G_HOLER + 0.012), O, U, V, N, D, D + 0.002, PALE, FIXED, PALE); slab(o, circle(0, G_HOLE, G_HOLER), O, U, V, N, D, D + 0.004, DARK, FIXED, DARK); slab(o, rect(-0.075, 0.075, G_BRIDGE - 0.015, G_BRIDGE + 0.015), O, U, V, N, D, D + 0.008, FRET, FIXED, FRET);
  const double nut = G_HOLE + fret.subtract(hole).length() + 0.1; slab(o, {{-0.03, G_LEN - 0.02}, {0.03, G_LEN - 0.02}, {0.024, nut}, {-0.024, nut}}, O, U, V, N, D - 0.04, D + 0.004, FRET, FIXED, SIDES);
  const double tip = 0.25; const Vector3 V2_ = V.scale(jsCos(tip)).subtract(N.scale(jsSin(tip))), N2 = N.scale(jsCos(tip)).add(V.scale(jsSin(tip))), O2 = O.add(V.scale(nut)).add(N.scale(D - 0.018)); slab(o, {{-0.03, 0}, {0.03, 0}, {0.04, 0.16}, {-0.04, 0.16}}, O2, U, V2_, N2, 0, 0.02, FRET, FIXED, FRET);
  for (const double k : {0.04, 0.085, 0.13}) for (const int sd : {-1, 1}) { const Vector3 p = O2.add(V2_.scale(k)).add(N2.scale(0.01)); tube(o, p.add(U.scale(sd * 0.035)), p.add(U.scale(sd * 0.06)), 0.006, 0.006, STEEL, 5); }
  slab(o, rect(-0.016, 0.016, G_BRIDGE, nut), O, U, V, N, D + 0.009, D + 0.011, PALE, FIXED, PALE); return o;
}
struct Accordion { MeshBuilder mesh; Vector3 centre; double width = 0; };
inline Accordion accordionMesh(const Grip& g) {   // :350, a metre wide about x = 0 (scaled per frame)
  Accordion a; MeshBuilder& o = a.mesh; a.centre = along(g.handL, g.handR, 0.5); a.centre.z = jsMax(0.24, a.centre.z - 0.02); a.width = jsMax(0.2, std::fabs(g.handL.x - g.handR.x) - 0.08); const double hy = 0.2, hz = 0.12;
  box(o, -0.45, 0, 0, 0.05, hy, hz, ONE, BODY); box(o, 0.45, 0, 0, 0.05, hy, hz, ONE, BODY); for (int i = 0; i < 12; i++) box(o, -0.4 + (0.8 / 12) * (i + 0.5), 0, 0, 0.8 / 24, hy * (i % 2 ? 0.9 : 0.97), hz * (i % 2 ? 0.86 : 0.95), i % 2 ? DARK : Rgb{0.92, 0.9, 0.86}, FIXED);
  const int kx = g.handR.x > g.handL.x ? 1 : -1; box(o, kx * 0.51, 0.01, 0.03, 0.012, hy * 0.9, hz * 0.55, {0.95, 0.94, 0.9}, FIXED); for (int k = 0; k < 6; k++) box(o, kx * 0.522, -0.13 + k * 0.05, 0.05, 0.004, 0.012, hz * 0.3, DARK, FIXED);
  for (int k = 0; k < 4; k++) for (int j = 0; j < 3; j++) box(o, -kx * 0.505, -0.08 + k * 0.05, -0.05 + j * 0.05, 0.008, 0.012, 0.012, STEEL, FIXED); return a;
}
inline MeshBuilder trumpetMesh(const Grip& g) {   // :372
  MeshBuilder o; const Vector3 lips(g.head.x, g.head.y + LIPS[0], g.head.z + LIPS[1]), hands = along(g.handL, g.handR, 0.5), d = unit(Vector3(0, -0.18, 1)), up(0, d.z, -d.y), X(1, 0, 0); auto P = [&](double k, double h = 0) { return lips.add(d.scale(k)).add(up.scale(h)); };
  const double kv = jsMin(0.26, jsMax(0.12, (hands.z - lips.z) / d.z)); auto T = [&](const std::vector<Vector3>& p, double r) { for (size_t i = 0; i + 1 < p.size(); i++) tube(o, p[i], p[i + 1], r, r, BRASS, 7); };
  tube(o, P(0), P(0.035), 0.012, 0.006, STEEL, 7); T({P(0.035), P(kv + 0.14), P(kv + 0.17, -0.02), P(kv + 0.17, -0.055), P(kv + 0.14, -0.075), P(kv - 0.05, -0.075), P(kv - 0.075, -0.05), P(kv - 0.05, -0.035)}, 0.007); T({P(kv - 0.05, -0.035), P(kv + 0.2, -0.035)}, 0.008);
  tube(o, P(kv + 0.2, -0.035), P(kv + 0.25, -0.035), 0.008, 0.018, BRASS, 9); tube(o, P(kv + 0.25, -0.035), P(kv + 0.29, -0.035), 0.018, 0.038, BRASS, 10); tube(o, P(kv + 0.29, -0.035), P(kv + 0.31, -0.035), 0.038, 0.062, BRASS, 12);
  const Rgb TH = {0.45, 0.33, 0.1}; slab(o, circle(0, 0, 0.06, 12), P(kv + 0.305, -0.035), X, up, d, -0.002, 0, TH, FIXED, TH);
  for (const double j : {-0.03, 0.0, 0.03}) { tube(o, P(kv + j, -0.09), P(kv + j, 0.012), 0.011, 0.011, BRASS, 7); tube(o, P(kv + j, 0.012), P(kv + j, 0.035), 0.006, 0.006, STEEL, 5); slab(o, circle(0, 0, 0.009, 8), P(kv + j, 0.035), X, d, up, 0, 0.004, {0.92, 0.9, 0.85}, FIXED, STEEL); } return o;
}
enum Ground { GCASE = 0, HAT, TCASE };      // by instrument: the guitar's case, the accordionist's hat, the trumpet's case
inline MeshBuilder groundMesh(int k) {   // :402
  MeshBuilder o; const Vector3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
  if (k == GCASE) {
    const double S = 1.12, L = G_LEN * S, Hw = G_LOWER[0] * S; const auto shell = guitarOutline(S); auto lining = guitarOutline(S * 0.93); for (UV& p : lining) p[1] += L * 0.035; auto lid = shell; for (UV& p : lid) p[0] += Hw;
    slab(o, shell, Vector3(-L / 2, 0, 0), Z, X, Y, 0, 0.09, DARK, FIXED, DARK); slab(o, lining, Vector3(-L / 2, 0, 0), Z, X, Y, 0.09, 0.092, VELVET, FIXED, VELVET); slab(o, lid, Vector3(-L / 2, 0.09, -Hw - 0.02), Y, X, Z, -0.03, 0, VELVET, FIXED, DARK);
    box(o, -0.15, 0.094, 0.05, 0.012, 0.002, 0.012, BRASS, FIXED); box(o, 0.1, 0.094, -0.03, 0.012, 0.002, 0.012, STEEL, FIXED); box(o, 0.02, 0.094, 0.06, 0.04, 0.002, 0.02, {0.55, 0.7, 0.5}, FIXED);
  } else if (k == TCASE) {
    std::vector<UV> pill; for (const UV& p : circle(0, -0.2, 0.13, 10)) if (p[1] <= -0.2) pill.push_back(p); for (const UV& p : circle(0, 0.2, 0.11, 10)) if (p[1] >= 0.2) pill.push_back(p);
    std::stable_sort(pill.begin(), pill.end(), [](const UV& a, const UV& b) { return jsAtan2(a[1], a[0]) < jsAtan2(b[1], b[0]); }); slab(o, pill, Vector3(), Z, X, Y, 0, 0.1, DARK, FIXED, DARK); for (UV& p : pill) { p[0] *= 0.85; p[1] *= 0.9; } slab(o, pill, Vector3(), Z, X, Y, 0.1, 0.102, VELVET, FIXED, VELVET);
  } else { slab(o, circle(0, 0, 0.2, 14), Vector3(), X, Z, Y, 0, 0.008, DARK, FIXED, DARK); tube(o, Vector3(0, 0.008, 0), Vector3(0, 0.1, 0), 0.13, 0.12, DARK, 12); slab(o, circle(0, 0, 0.12, 12), Vector3(), X, Z, Y, 0.1, 0.102, {0.2, 0.08, 0.08}, FIXED, DARK); }
  return o;
}
// :655 one busker's drawing: the musician, the instrument in their hands (accordion: its bellows' stretch), what lies in front, the listeners
struct Prop { double x = 0, y = 0, z = 0, yaw = 0; };
struct Drawn { PersonAt who; Rgb held; Prop ground; std::vector<PersonAt> crowd; };
inline Drawn layout(const Busk& s, const std::function<double(double, double)>& heightAt) {
  Drawn o; auto h = [&](double k) { return hash(s.x, s.z, k); }; const double fx = jsSin(s.yaw), fz = jsCos(s.yaw);
  o.who.variant = s.what; o.who.x = s.x; o.who.y = s.y; o.who.z = s.z; o.who.yaw = s.yaw; o.who.look = {pick(SKINS, h(3)), pick(TOPS, h(4)), pick(BOTTOMS, h(5)), pick(HAIRS, h(6))}; o.who.phase = std::floor(h(7) * BAKE_FRAMES); o.held = s.what == ACCORDION ? pick(ACCORDIONS, h(8)) : pick(WOODS, h(8));
  const double cx = s.x + fx * CASE_AT, cz = s.z + fz * CASE_AT; o.ground = {cx, heightAt(cx, cz), cz, s.what == GUITAR ? s.yaw + (h(9) - 0.5) * 0.3 : s.what == TRUMPET ? s.yaw + (h(9) - 0.5) * 0.4 : h(9) * TAU};
  const int n = (int)std::floor(h(20) * (LISTEN_MAX + 1));
  for (int i = 0; i < n; i++) { const int side = (i % 2 ? 1 : -1) * (h(21) < 0.5 ? 1 : -1); const double fwd = LISTEN_FWD[0] + h(22 + i) * (LISTEN_FWD[1] - LISTEN_FWD[0]), lat = side * (LISTEN_SIDE[0] + h(24 + i) * (LISTEN_SIDE[1] - LISTEN_SIDE[0])); PersonAt p; p.variant = CROWD; p.x = s.x + fx * fwd + fz * lat; p.z = s.z + fz * fwd - fx * lat; p.y = heightAt(p.x, p.z);
    p.yaw = jsAtan2(s.x - p.x, s.z - p.z) + (h(26 + i) - 0.5) * 0.4; p.look = {pick(SKINS, h(30 + i)), pick(TOPS, h(32 + i)), pick(BOTTOMS, h(34 + i)), pick(HAIRS, h(36 + i))}; p.phase = h(38 + i) * BAKE_FRAMES; o.crowd.push_back(p); }
  return o;
}
inline double bellows(double width, double offset, double time, double fps) { const double phase = std::fmod((offset + time * fps) / BAKE_FRAMES, 1); return width * (1 + BELLOWS_K * jsSin(TAU * BELLOWS_N * phase)); }
}  // namespace busk
}  // namespace people
}  // namespace geo
