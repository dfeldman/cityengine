// boats_own.h — draws the port's own boats (geo/boat_fleet.hpp), moving and moored: a MultiMesh a kind and level, its glass a second one, and round each boat a square of water (shaders/boat.gdshader,
// boat-glass.gdshader, boat-water.gdshader). boats_port.cpp puts them, once a frame. GP_BOXBOATS=1: the TypeScript's boxes instead.
#pragma once
#include "helping.hpp"
#include "../../geo/boat_fleet.hpp"
#include "tune.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace cityport {
using namespace godot;
TUNE(double, BOAT_NEAR, 95);    // m from the camera (less for the small ones, by their length) within which every rail and pot plant is drawn
TUNE(double, BOAT_MID, 420);    // ... and people, windows, rigging
TUNE(double, BOAT_FAR, 3000);
TUNE(double, HARBOUR_KEEN, 0.6);     // a yacht harbour's boats turn simple at this share of the usual distances
TUNE(double, HARBOUR_WATER, 60);     // m within which one of them has her picture in the water
TUNE(double, HARBOUR_NEAR, 130);     // m from a 200 m square of a harbour beyond which its boats are some 60 triangles each and stand still
struct OwnBoat {   // one boat, wherever it is
  int kind = 0; double x = 0, y = 0, z = 0, heading = 0, sz = 1, sx = 1, seed = 0, speed = 0; int side = 0; double gap = 0, rise = 0, keen = 1, ground = -1e9;   // y: the water; side: 1 the quay is to starboard, 2 to port, 0 no lines; keen: how much sooner (below 1) she is drawn simply, one of hundreds
};
struct OwnHarbour { std::string key; int tx = 0, tz = 0; double x = 0, z = 0; std::vector<OwnBoat> boats; bool stale = false; Ref<MultiMesh> mm[4]; MultiMeshInstance3D* node[4] = {nullptr, nullptr, nullptr, nullptr}; };   // a square of a yacht harbour
inline float rgb24(double r, double g, double b) { const auto q = [](double v) { return std::floor(std::clamp(v, 0.0, 1.0) * 255 + .5); }; return (float)(q(r) * 65536 + q(g) * 256 + q(b)); }

struct OwnBoats {
  static constexpr int KINDS = geo::boatfleet::KINDS, LODS = 3;
  struct Lod { Ref<MultiMesh> mm, gm; MultiMeshInstance3D *node = nullptr, *gnode = nullptr; PackedFloat32Array buf; int cap = 0, n = 0, last = 0; };
  struct Kind { Lod lod[LODS]; double L = 1, B = 1, deck = 1, top = 3, mast = 0; } kind[KINDS];
  Lod water; std::vector<Array> arrays, glass; std::thread th; std::atomic<int> stage{0}; int made = 0; bool up = false; Ref<ShaderMaterial> mat, gmat, wmat; long tris = 0; std::string city; bool bay = true;   // bay: San Francisco, so the historic ships are built too
  ~OwnBoats() { if (th.joinable()) th.join(); }
  void start() { helping::start(); th = std::thread([this] { const helping::End end; for (int k = 0; k < KINDS; k++) for (int l = 0; l < LODS; l++) lay(k, l); for (int q = 0; q < 4; q++) lay(KINDS + q, 1); stage = 1; }); }
  void lay(int k, int l) {
    const geo::boatfleet::Boat q = k >= KINDS ? geo::boatfleet::speck(k - KINDS) : (!bay && k >= geo::boatfleet::BALCLUTHA && k <= geo::boatfleet::CARRIER) ? geo::boatfleet::build(geo::boatfleet::ROWBOAT, 0) : geo::boatfleet::build(k, LODS - 1 - l); if (!l) { kind[k].L = q.L; kind[k].B = q.B; kind[k].top = q.top; kind[k].mast = q.mastY; }
    const int64_t n = (int64_t)q.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; P.resize(n); N.resize(n); C.resize(n); U.resize(n); U2.resize(n);
    for (int64_t i = 0; i < n; i++) { const auto& a = q.v[(size_t)i]; const auto c = q.look(a.mat); P.set(i, Vector3(a.p[0], a.p[1], a.p[2])); N.set(i, Vector3(a.n[0], a.n[1], a.n[2])); C.set(i, Color((float)c.mat / 255.f, (float)c.c[0], (float)c.c[1], (float)c.c[2])); U.set(i, Vector2(a.axle[0], a.axle[1])); U2.set(i, Vector2(0, 0)); }
    for (const auto& r : q.runs) for (uint32_t i = r.from; i < r.to; i++) U2.set(i, Vector2(0, (float)r.code));
    const auto pack = [&](const std::vector<uint32_t>& ix) { if (ix.empty()) return Array(); PackedInt32Array I; I.resize((int64_t)ix.size()); for (size_t i = 0; i < ix.size(); i++) I.set((int64_t)i, (int32_t)ix[i]); Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_TEX_UV2] = U2; a[Mesh::ARRAY_INDEX] = I; return a; }; arrays.push_back(pack(q.i)); glass.push_back(pack(q.glass));
  }
  void node(Node* parent, Ref<MultiMesh>& mm, MultiMeshInstance3D*& nd, const Array& a, const Ref<ShaderMaterial>& m, const std::string& name, bool shadow) {
    Ref<ArrayMesh> me; me.instantiate(); me->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); me->park(); me->surface_set_material(0, m); mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_custom_data(true); mm->set_mesh(me); mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    nd = memnew(MultiMeshInstance3D); nd->set_name(name.c_str()); nd->set_multimesh(mm); if (!shadow) nd->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); nd->set_visible(false); parent->add_child(nd);
  }
  void room(Lod& d, int cap) { PackedFloat32Array was = d.buf; d.cap = cap; for (auto* m : {&d.mm, &d.gm}) if (m->is_valid()) { (*m)->set_instance_count(cap); (*m)->set_visible_instance_count(0); } d.buf.resize((int64_t)cap * 16); std::memset(d.buf.ptrw(), 0, (size_t)d.buf.size() * 4); if (!was.is_empty()) std::memcpy(d.buf.ptrw(), was.ptr(), (size_t)std::min(was.size(), d.buf.size()) * 4); }
  bool ready(Node* parent) {   // main thread, once a frame: a mesh or two at a time
    if (up || stage.load() != 1) return up;
    if (!made) { th.join(); const auto load = [&](const char* f, Ref<ShaderMaterial>& m) { Ref<Shader> s = ResourceLoader::get_singleton()->load(f); if (s.is_null()) return false; m.instantiate(); m->set_shader(s); return true; }; if (!load("res://shaders/port/boat.gdshader", mat) || !load("res://shaders/port/boat-glass.gdshader", gmat) || !load("res://shaders/port/boat-water.gdshader", wmat)) { stage = -1; return false; } wmat->set_render_priority(3); gmat->set_render_priority(4); }
    for (int j = 0; j < 2 && made < KINDS * LODS; j++, made++) { Lod& d = kind[made / LODS].lod[made % LODS]; const std::string nm = std::string("own_boat_") + geo::boatfleet::nameOf(made / LODS) + "_" + std::to_string(made % LODS); node(parent, d.mm, d.node, arrays[(size_t)made], mat, nm, made % LODS < 2 || kind[made / LODS].mast > 0); if (glass[(size_t)made].size()) node(parent, d.gm, d.gnode, glass[(size_t)made], gmat, nm + "_glass", false); arrays[(size_t)made] = Array(); glass[(size_t)made] = Array(); room(d, 8); }
    if (made == KINDS * LODS) { PackedVector3Array P, N; PackedInt32Array I; P.resize(4); N.resize(4); I.resize(6); const int ix[6] = {0, 1, 2, 0, 2, 3}; for (int k = 0; k < 4; k++) { P.set(k, Vector3(k == 1 || k == 2 ? 1.f : -1.f, 0, k > 1 ? 1.f : -1.f)); N.set(k, Vector3(0, 1, 0)); } for (int k = 0; k < 6; k++) I.set(k, ix[k]); Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_INDEX] = I; node(parent, water.mm, water.node, a, wmat, "own_boat_water", false); room(water, 32); up = true; under = parent; for (int q = 0; q < 4; q++) specks[q] = arrays[(size_t)(KINDS * LODS + q)]; arrays.clear(); glass.clear(); }
    return up;
  }
  void begin() { if (!up) return; water.n = 0; for (auto& k : kind) for (auto& d : k.lod) d.n = 0; }
  static void write(Lod& d, const Transform3D& x, float a, float b, float c, float e) { float* o = d.buf.ptrw() + (int64_t)d.n * 16; for (int r = 0; r < 3; r++) { for (int k = 0; k < 3; k++) o[r * 4 + k] = (float)x.basis.rows[r][k]; o[r * 4 + 3] = (float)x.origin[r]; } o[12] = a; o[13] = b; o[14] = c; o[15] = e; d.n++; }
  /** her colours, by her kind and number */
  struct Look { uint32_t h; std::array<double, 3> hull, trim, house; int shape, sails; };
  static Look lookOf(const OwnBoat& b) { namespace bf = geo::boatfleet;
    static const double HULL[9][3] = {{.045, .05, .055}, {.05, .09, .19}, {.05, .16, .32}, {.03, .22, .22}, {.05, .18, .09}, {.27, .07, .06}, {.20, .05, .05}, {.05, .05, .06}, {.30, .31, .32}}, BAND[6][3] = {{.85, .84, .78}, {.62, .07, .06}, {.12, .34, .18}, {.85, .62, .10}, {.12, .27, .52}, {.88, .88, .85}}, BRIGHT[6][3] = {{.75, .10, .06}, {.90, .62, .06}, {.07, .30, .55}, {.10, .42, .22}, {.88, .87, .82}, {.86, .34, .05}}, HOUSES[15][3] = {{.10, .42, .46}, {.80, .36, .30}, {.93, .78, .34}, {.55, .66, .84}, {.42, .27, .44}, {.62, .74, .52}, {.36, .25, .17}, {.52, .15, .11}, {.17, .31, .42}, {.72, .53, .20}, {.86, .85, .80}, {.30, .40, .33}, {.24, .27, .30}, {.70, .72, .70}, {.45, .36, .28}}, TRIP[4][3] = {{.88, .89, .88}, {.06, .13, .30}, {.88, .89, .88}, {.36, .05, .06}}, YACHT[7][3] = {{.90, .90, .88}, {.90, .90, .88}, {.90, .90, .88}, {.04, .07, .19}, {.04, .22, .16}, {.35, .05, .05}, {.55, .70, .78}};
    const uint32_t h = (uint32_t)(int64_t)std::llround(std::fabs(b.seed) * 7.0 + b.kind) * 2654435761u; const auto pick = [&](const double (*p)[3], int n, int s) { const double* q = p[(h >> s) % (uint32_t)n]; return std::array<double, 3>{q[0], q[1], q[2]}; }; std::array<double, 3> hull, trim = pick(BAND, 6, 11), house{.55, .53, .47}; int shape = 0, sails = 0;
    switch (b.kind) { case bf::TRIPBOAT: hull = pick(TRIP, 4, 7); trim = hull[0] > .5 ? std::array<double, 3>{.08, .18, .42} : std::array<double, 3>{.90, .90, .88}; shape = 1; house = {.10, .12, .13}; break; case bf::RIVERBUS: hull = {.05, .27, .25}; trim = {.90, .90, .88}; shape = 1; house = {.10, .12, .13}; break;
      case bf::SLOOP: case bf::KETCH: case bf::SLOOP_BERTH: hull = pick(YACHT, 7, 7); trim = hull[0] > .5 ? pick(HULL, 6, 17) : std::array<double, 3>{.88, .87, .82}; shape = 2; house = {.85, .85, .82}; sails = b.kind == bf::SLOOP ? 1 : b.kind == bf::KETCH ? 2 : 0; break; case bf::FERRY: hull = {.90, .91, .92}; trim = {.04, .20, .46}; shape = 3; house = {.88, .89, .90}; break; 
      case bf::MOTORYACHT: case bf::SPEEDBOAT: case bf::CRUISER: hull = pick(YACHT, 7, 7); trim = hull[0] > .5 ? pick(HULL, 6, 17) : std::array<double, 3>{.88, .87, .82}; shape = 2; house = {.60, .62, .62}; break; case bf::POLICE: hull = {.90, .91, .91}; trim = {.05, .12, .42}; shape = 2; house = {.60, .62, .62}; break;
      case bf::ROWBOAT: hull = pick(BRIGHT, 6, 7); shape = 2; house = {.4, .28, .16}; break; case bf::KAYAK: hull = pick(BRIGHT, 6, 7); trim = {.05, .05, .05}; shape = 2; house = hull; break; case bf::FISHER: hull = (h >> 9) % 3 ? std::array<double, 3>{.84, .84, .80} : pick(HULL, 6, 7); trim = hull[0] > .5 ? pick(HULL + 1, 5, 11) : std::array<double, 3>{.88, .87, .82}; shape = 2; house = {.85, .85, .82}; break;
      case bf::TUG: hull = pick(HULL, 7, 7); trim = (h >> 12) % 2 ? std::array<double, 3>{.78, .60, .36} : std::array<double, 3>{.60, .08, .06}; house = {.86, .86, .82}; shape = 1; break; case bf::PUSHER: hull = {.05, .14, .30}; trim = {.86, .86, .82}; house = {.86, .86, .82}; shape = 1; break;
      case bf::VENUE: hull = pick(HULL, 9, 7); shape = 4; house = {.30, .27, .22}; break; case bf::PONTOON: hull = {.16, .22, .26}; trim = {.75, .76, .74}; shape = 4; house = hull; break; case bf::FLOATHOME: hull = pick(HOUSES + 4, 4, 7); trim = {.30, .30, .29}; shape = 4; house = {.36, .26, .17}; break;
      case bf::HOUSEBOAT: case bf::HOUSEBOAT_B: case bf::SHINGLED: case bf::MODERN: case bf::ARK: hull = pick(HOUSES, 15, 7); trim = (h >> 17) % 3 ? pick(HOUSES, 15, 19) : std::array<double, 3>{.86, .86, .82}; shape = 4; house = hull; break; case bf::TAJ: hull = {.93, .92, .87}; trim = hull; shape = 4; house = hull; break; case bf::BALCLUTHA: case bf::HERCULES: case bf::PAMPANITO: hull = {.04, .04, .045}; house = {.80, .79, .73}; shape = 1; break; case bf::THAYER: case bf::EUREKA: hull = {.85, .84, .79}; house = hull; shape = 3; break; case bf::ALMA: hull = {.36, .40, .39}; house = {.8, .8, .75}; shape = 1; break; case bf::OBRIEN: hull = {.33, .37, .40}; house = hull; shape = 3; break; case bf::CARRIER: hull = {.29, .33, .36}; house = hull; shape = 1; break; default: hull = pick(HULL, 9, 7); }
    return {h, hull, trim, house, shape, sails};
  }
  /** t: the clock; cx, cz, fx, fz: the camera and where it looks (0 0: all round) */
  void put(const OwnBoat& b, double t, double cx, double cz, double fx, double fz) {
    if (!up) return; namespace bf = geo::boatfleet; Kind& K = kind[b.kind]; const double dx = b.x - cx, dz = b.z - cz, L = K.L * b.sz, dist = std::max(0.0, std::hypot(dx, dz) - L * .4); if (dist > BOAT_FAR || dx * fx + dz * fz < -(L + 30)) return;
    const auto [h, hull, trim, house, shape, sails] = lookOf(b); const bool way = b.speed > .05;
    const double ph = (h >> 5) % 97 / 97.0, small = std::clamp(L / 32, .30, L > 200 ? 2.4 : 1.25) * b.keen, w = way ? 1.0 : .35, lift = std::sin(t * .9 + ph * 40) * .035 * w, heel = sails ? -.17 - .035 * std::sin(t * .5 + ph * 9) : std::sin(t * .7 + ph * 30) * (shape == 2 ? .022 : .008) * w, nod = std::sin(t * .8 + ph * 21) * (shape == 2 ? .018 : .004) * w; const int l = dist < BOAT_NEAR * small ? 0 : dist < BOAT_MID * small ? 1 : 2; Lod& d = K.lod[l]; if (d.n >= d.cap) room(d, d.cap * 2);
    Basis R = Basis::from_euler(Vector3((real_t)nod, (real_t)b.heading, (real_t)heel)); const Transform3D x(R * Basis(Vector3((real_t)b.sx, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, (real_t)b.sz)), Vector3((real_t)b.x, (real_t)(b.y + lift), (real_t)b.z));
    write(d, x, rgb24(hull[0], hull[1], hull[2]), rgb24(trim[0], trim[1], trim[2]), (float)((int)(h >> 13) % 6 + 8 * b.side + (way ? 32 : 0) + 64 * std::clamp((int)std::lround(b.rise * 8), 0, 63) + 4096 * std::clamp((int)std::lround(b.gap * 8), 0, 63)), (float)ph);
    if (dist < (b.keen < 1 ? HARBOUR_WATER : 900)) { if (water.n >= water.cap) room(water, water.cap * 2); const double half = L > 200 ? .5 : 1, free = L > 200 ? 6.3 : shape == 0 ? 1.5 : shape == 1 ? 1.1 : shape == 2 ? (L < 5 ? .35 : L < 8 ? .7 : 1.05) : shape == 4 ? .8 : 2.4; const Transform3D q(Basis::from_euler(Vector3(0, (real_t)b.heading, 0)), Vector3((real_t)b.x, (real_t)(b.y + .045), (real_t)b.z)); const auto I = [](double v, int hi) { return (double)std::clamp((int)std::lround(v), 0, hi); };
      write(water, q, rgb24(hull[0], hull[1], hull[2]), rgb24(house[0], house[1], house[2]), (float)(I(L * 10 * half, 2047) + 2048 * I(K.B * b.sx * 10 * half, 255) + 524288 * (half < 1 ? 5 : shape)), (float)(I(b.speed * 10, 255) + 256 * I(free * 10, 63) + 16384 * I(K.top * 5, 127) + 2097152 * sails)); }
  }
  Array specks[4]; Node* under = nullptr;
  /** a square of a harbour: near, each boat for herself; far, three still MultiMeshes of simple ones, filled once */
  void harbour(OwnHarbour& q, double t, double cx, double cz, double fx, double fz) {
    if (!up) return; const double dx = std::max(0.0, std::fabs(q.x - cx) - 100), dz = std::max(0.0, std::fabs(q.z - cz) - 100), d = std::hypot(dx, dz); const bool near = d < HARBOUR_NEAR, far_ = !near && d < BOAT_FAR;
    if (near) for (const OwnBoat& b : q.boats) put(b, t, cx, cz, fx, fz);
    if (far_ && (q.stale || !q.node[0])) { q.stale = false; for (int k = 0; k < 4; k++) { if (!q.node[k]) node(under, q.mm[k], q.node[k], specks[k], mat, "own_harbour_" + std::to_string(k), false);
      Lod l; for (const OwnBoat& b : q.boats) { const int s = geo::boatfleet::isHome(b.kind) ? 3 : b.kind == geo::boatfleet::SPEEDBOAT ? 2 : b.kind == geo::boatfleet::SLOOP_BERTH ? 0 : 1; if (s != k) continue; l.buf.resize((int64_t)(l.n + 1) * 16); const Look o = lookOf(b); const Transform3D x(Basis::from_euler(Vector3(0, (real_t)b.heading, 0)) * Basis(Vector3((real_t)b.sx, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, (real_t)b.sz)), Vector3((real_t)b.x, (real_t)b.y, (real_t)b.z)); write(l, x, rgb24(o.hull[0], o.hull[1], o.hull[2]), rgb24(o.trim[0], o.trim[1], o.trim[2]), 0, (float)((o.h >> 5) % 97 / 97.0)); }
      q.mm[k]->set_instance_count(l.n); if (l.n) q.mm[k]->set_buffer(l.buf); q.mm[k]->set_visible_instance_count(l.n); } }
    for (int k = 0; k < 4; k++) if (q.node[k]) q.node[k]->set_visible(far_ && q.mm[k]->get_visible_instance_count() > 0);
  }
  void end() { if (!up) return; const auto out = [](Lod& d) { if (d.n || d.last) for (auto& m : {std::make_pair(&d.mm, d.node), std::make_pair(&d.gm, d.gnode)}) if (m.second) { (*m.first)->set_buffer(d.buf); (*m.first)->set_visible_instance_count(d.n); m.second->set_visible(d.n > 0); } d.last = d.n; }; out(water); for (auto& k : kind) for (auto& d : k.lod) out(d); }
  int count(int l) const { int n = 0; for (auto& k : kind) n += k.lod[l].n; return n; }
};
}  // namespace cityport
