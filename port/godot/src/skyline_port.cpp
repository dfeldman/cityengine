// skyline_port.cpp — see skyline_port.h. Counterpart: render/landmarks.ts constructor's skyline loop (skyMaterial, mesh) and placeSkyline; game.ts withRuntimeSkyline.
#include "tune.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "skyline_port.h"
#include "skyline_geo.h"
#include "quality.h"
#include "places/far_towns.hpp"

#include <cstdlib>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace cityport {
using namespace godot;
namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
TUNE(double, SKYLINE_PLACE_R, 800); TUNE(double, SKYLINE_SINK, 3);  // landmarks.ts:969-973 (SKYLINE_R = 80 is the TS's own final radius: here R = frac x the far plane)
TUNE(double, FAR_FRAC, 0.8);
TUNE(double, SKYLINE_HAZE_MAX, 0.8);  // landmarks.ts:971 the most haze a stand-in takes, unless its entry says
TUNE(double, SKYLINE_SWAP, 1300);     // landmarks.ts:975 within this many metres of a landmark the stand-in gives way to the landmark's own model
TUNE(double, SKYLINE_FIT, 20);        // landmarks.ts:1272 build(mb, { hx: s.hx ?? 20, hz: s.hz ?? 20, height: s.heightM })
// landmarks.ts:989 skylineBoost: far landmarks drawn larger than true, 1x inside 1.5 km, 1.8x by 5 km
double skylineBoost(double d) { return 1 + 0.8 * std::min(1.0, std::max(0.0, (d - 1500) / 3500)); }
// landmarks.ts:1000 distanceToPlaced: how far a point is from a placed model's footprint rectangle (0 inside it)
double distanceToPlaced(double px, double pz, double hx, double hz, double r, double x, double z) {
  const double c = std::cos(r), s = std::sin(r), dx = x - px, dz = z - pz;
  const double lx = std::fabs(dx * c - dz * s) - hx, lz = std::fabs(dx * s + dz * c) - hz;
  return std::hypot(std::max(0.0, lx), std::max(0.0, lz));
}
// landmarks.ts:478 landmarkManifest: the city's entries (includes followed, as ground_port.h loadLandmarks reads them)
void manifest(const std::string& root, const std::string& rel, int depth, std::vector<geo::Json>& out) {
  if (depth > 3) return;
  geo::Json a;
  try { a = geo::Json::parse(geo::cityReadFile(root + "/public/landmarks/" + rel)); } catch (...) { return; }
  if (a.type != geo::Json::Arr) return;
  for (const geo::Json& e : a.a) { if (e.has("include")) manifest(root, e["include"].s, depth + 1, out); else out.push_back(e); }
}
}

struct SkylinePort::Impl {
  Node3D* parent = nullptr; gp::GroundMats* mats = nullptr; GroundAt groundAt;
  struct Item { sky::Item d; double x = 0, z = 0; MeshInstance3D* mi = nullptr; Ref<ShaderMaterial> mat;
    // landmarks.ts:978 SkyItem: hasNear (a manifest entry of this name) and reach (the stand-in's own half-width); `rect` the near model's placed-list
    // record (landmarks.ts:1858 { x, z, hx, hz, rotation } of an entry at its own point; deterministic, so known before its tile builds)
    bool hasNear = false, rect = false; int logN = 0; double reach = 0, rx = 0, rz = 0, rhx = 0, rhz = 0, rrot = 0; };
  std::vector<Item> items; long tris = 0; double frac = FAR_FRAC; bool log = false;
};

SkylinePort::SkylinePort(Node3D* parent, gp::GroundMats* mats, const std::string& root, const std::string& cityId, GroundAt groundAt) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.groundAt = std::move(groundAt); m.log = envOn("GP_SKYLOG");
  if (const char* f = std::getenv("GP_SKYFAR")) m.frac = std::atof(f);
  if (envOn("GP_NOEXTRAS")) return;
  geo::Json index;
  try { index = geo::Json::parse(geo::cityReadFile(root + "/public/cities/" + cityId + "/v3/index.json")); } catch (const std::exception&) { return; }
  const geo::Projection pr({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const geo::ProfilePtr profile = geo::profile::load(root, cityId); const std::string& region = profile->id;
  const auto add = [&](sky::Item& d, Impl::Item& it) {
    geo::MeshBuilder mb; const size_t tris = d.indices.size() / 3; mb.positions = std::move(d.positions); mb.normals = std::move(d.normals); mb.uvs = std::move(d.uvs); mb.colors = std::move(d.colors); mb.indices = std::move(d.indices);
    gp::Part pt; pt.name = "skyline:" + d.name; pt.mat = "cartoonStatic"; pt.tag = "solid"; pt.pri = 0;
    pt.d = gp::pack(mb, true); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
    Ref<ShaderMaterial> base = m.mats->get(pt);  // landmarks.ts:1258 skyMaterial: one material per stand-in, each fogged for its own true distance
    it.mat = base->duplicate();
    it.mi = memnew(MeshInstance3D); it.mi->set_name(String(pt.name.c_str())); it.mi->set_mesh(pt.mesh); it.mi->set_material_override(it.mat);
    it.mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); it.mi->set_visible(false);
    parent->add_child(it.mi);
    m.tris += (long)tris;
    if (m.log) std::fprintf(stderr, "[skyline] %s anchor local (%.0f, %.0f) ground %.1f height %.0f: %zu triangles\n", d.name.c_str(), it.x, it.z, d.ground, d.heightM, tris);
    { auto let = [](auto& v) { std::decay_t<decltype(v)>().swap(v); }; let(d.positions); let(d.normals); let(d.uvs); let(d.colors); let(d.indices); }   // (clear() keeps the memory: 35 MB of doubles)
    it.d = std::move(d); m.items.push_back(std::move(it));
  };
  // ---- landmarks.ts:1268 the package's skyline (pkg.skyline: tools/cities.ts `skyline`, baked into the index), every city
  if (index.has("skyline") && index["skyline"].type == geo::Json::Arr && !envOn("GP_NOSKYLINE")) {
    std::vector<geo::Json> entries; manifest(root, region + ".json", 0, entries);
    long t0 = m.tris; size_t n0 = m.items.size();
    for (const geo::Json& s : index["skyline"].a) {
      if (!s.has("procedural") || !s.has("name")) continue;
      sky::Item d; d.name = s["name"].s; d.procedural = s["procedural"].s;
      d.heightM = s.has("heightM") ? s["heightM"].n : 0;
      lmk::StairOut o;
      // landmarks.ts:1272 a footprint-fitted tower needs its own half-extents (OSM's), or it is drawn as a 40 m square
      if (!lmk::buildSkyline(d.procedural, s.has("hx") ? s["hx"].n : SKYLINE_FIT, s.has("hz") ? s["hz"].n : SKYLINE_FIT, d.heightM, o)) {
        if (m.log) std::fprintf(stderr, "[skyline] %s: no port of %s\n", d.name.c_str(), d.procedural.c_str());
        continue;  // landmarks.ts:1270 if (!build) continue
      }
      Impl::Item it; it.x = s["x"].n; it.z = s["z"].n;
      const double d0 = std::hypot(it.x, it.z);  // landmarks.ts:1276 (from the origin, for the boost)
      double y = s.has("baseY") ? s["baseY"].n : 0;
      double rot = s.has("bearing") && s["bearing"].n != 0 ? s["bearing"].n * M_PI / 180 : 0;  // landmarks.ts:1292 turned to its bearing, degrees clockwise from north
      // landmarks.ts:1299 a manifest entry of the same name at its own point (the NEAR level): the far copy stands exactly where it does, same point, bearing and datum
      const geo::Json* near = nullptr; bool hasNear = false;
      for (const geo::Json& e : entries) if (e.has("name") && e["name"].s == d.name) { hasNear = true; if (!near && e.has("lat") && e.has("lon")) near = &e; }
      if (near) {
        const geo::Json& e = *near; const auto p = pr.toLocal({e["lat"].n, e["lon"].n});
        double ox = 0, oy = 0, oz = 0; if (e.has("offset")) { ox = e["offset"][0].n; oy = e["offset"][1].n; oz = e["offset"][2].n; }
        it.x = p.x + ox; it.z = p.z + oz; y = (e.has("baseY") ? e["baseY"].n : y) + oy;
        if (e.has("rotateDeg")) rot = e["rotateDeg"].n * M_PI / 180;
        // landmarks.ts:1858 the placed record of an entry at its own point: centre + offset, half its `size` (20 m square without), turned by rotateDeg (front + 180 with a front)
        it.rect = true; it.rx = it.x; it.rz = it.z;
        it.rhx = (e.has("size") ? e["size"][0].n : 20) / 2; it.rhz = (e.has("size") ? e["size"][1].n : 20) / 2;
        it.rrot = e.has("rotateDeg") ? e["rotateDeg"].n * M_PI / 180 : e.has("front") && e["front"].type == geo::Json::Num ? (e["front"].n + 180) * M_PI / 180 : 0;
      }
      // landmarks.ts:1305 reach: the bounding box's half-diagonal in the model's own (unturned) frame
      double ax = 0, az = 0;
      for (size_t i = 0; i + 2 < o.positions.size(); i += 3) { ax = std::max(ax, std::fabs(o.positions[i])); az = std::max(az, std::fabs(o.positions[i + 2])); }
      it.reach = std::hypot(ax, az); it.hasNear = hasNear;
      // the turn baked into the vertices (Babylon rotation.y: x' = x cos r + z sin r, z' = -x sin r + z cos r, as placement.hpp worldPosition); the per-frame scale is uniform, so it commutes
      if (rot != 0) {
        const double c = std::cos(rot), sn = std::sin(rot);
        for (auto* v : {&o.positions, &o.normals}) for (size_t i = 0; i + 2 < v->size(); i += 3) { const double x = (*v)[i], z = (*v)[i + 2]; (*v)[i] = x * c + z * sn; (*v)[i + 2] = -x * sn + z * c; }
      }
      d.ground = y; d.boost = s.has("boost") ? s["boost"].n : skylineBoost(d0); d.hazeMax = s.has("hazeMax") ? s["hazeMax"].n : SKYLINE_HAZE_MAX;
      d.positions = std::move(o.positions); d.normals = std::move(o.normals); d.uvs = std::move(o.uvs); d.colors = std::move(o.colors); d.indices = std::move(o.indices);
      add(d, it);
    }
    std::fprintf(stderr, "[skyline] %zu package stand-ins, %ld triangles\n", m.items.size() - n0, m.tris - t0);
  }
  // ---- game.ts:80 withRuntimeSkyline: San Francisco's far clusters (those not already in the package's skyline)
  if (!gq::cfg().farClusters || envOn("GP_NOFARCLUSTERS") || !profile->modules.has("far-clusters")) return;
  std::vector<sky::Item> v;
  if (!sky::buildFar(profile->places<geo::places::FarTowns>().towns, gq::cfg().farClusterMinH, v)) { std::fprintf(stderr, "[skyline] no list far-towns: no far clusters\n"); return; }
  const long t1 = m.tris; const size_t n1 = m.items.size();
  for (sky::Item& d : v) {
    if (d.indices.empty()) continue;
    bool have = false; for (size_t i = 0; i < n1; i++) have = have || m.items[i].d.name == d.name;
    if (have) continue;
    Impl::Item it; const auto p = pr.toLocal({d.lat, d.lon}); it.x = p.x; it.z = p.z;
    add(d, it);
  }
  std::fprintf(stderr, "[skyline] %zu far stand-ins (Oakland, Emeryville, Berkeley, Burlingame, port cranes), %ld triangles, min height %.0f m\n", m.items.size() - n1, m.tris - t1, gq::cfg().farClusterMinH);
}
SkylinePort::~SkylinePort() {}
bool SkylinePort::standIn(const char* name, godot::Transform3D& out) const {
  for (const auto& it : I->items) if (it.d.name == name && it.mi && it.mi->is_visible()) { out = it.mi->get_transform(); return true; }
  return false;
}
int SkylinePort::count() const { return I ? (int)I->items.size() : 0; }
long SkylinePort::triangles() const { return I ? I->tris : 0; }

// landmarks.ts:2029 placeSkyline, with R = frac x the far plane in place of SKYLINE_R
void SkylinePort::update(Camera3D* cam, double ex, double ey, double ez) {
  Impl& m = *I;
  if (m.items.empty() || !cam) return;
  const double R0 = m.frac * (double)cam->get_far();
  const double P = SKYLINE_PLACE_R;
  const Vector3 eyeTS((real_t)ex, (real_t)ey, (real_t)ez);
  for (Impl::Item& it : m.items) {
    // landmarks.ts:2047 the stand-in gives way to the landmark's own model within SKYLINE_SWAP of its placed footprint (of its centre less its reach
    // when it has a near model with no point of its own)
    const bool near = it.rect ? distanceToPlaced(it.rx, it.rz, it.rhx, it.rhz, it.rrot, ex, ez) < SKYLINE_SWAP
      : it.hasNear && std::hypot(it.x - ex, it.z - ez) - it.reach < SKYLINE_SWAP;
    const bool lg = m.log && (it.logN++ % 240) == 0 && it.d.name.find("Bridge") != std::string::npos;
    if (lg && near) std::fprintf(stderr, "[skylog] %s eye (%.0f,%.1f,%.0f): hidden, near model within SKYLINE_SWAP\n", it.d.name.c_str(), ex, ey, ez);
    it.mi->set_visible(!near);
    if (near) continue;
    const double dx = it.x - ex, dy = it.d.ground - ey, dz = it.z - ez;  // (baseY = sea + ground, sea 0: game.ts:84)
    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
    const double k = P / std::max(P, d);
    // (port) R per stand-in: a long one (a 2.7 km bridge seen end-on) is pulled in until its far end, reach x boost past its point, is still inside R0
    const double R = std::min(R0, R0 * P / (k * (d + it.reach * it.d.boost))), q = R / P;
    const double px = ex + dx * k, pz = ez + dz * k;
    double py = ey + dy * k;
    double g = NAN;
    if (m.groundAt) { g = m.groundAt(px, pz); if (std::isfinite(g)) py = std::min(py, g - SKYLINE_SINK); }  // never above the ground it is drawn over
    if (lg) std::fprintf(stderr, "[skylog] %s eye (%.0f,%.1f,%.0f) d %.0f k %.3f py %.1f (unclamped %.1f) ground %.1f\n", it.d.name.c_str(), ex, ey, ez, d, k, py, ey + dy * k, g);
    it.mi->set_position(Vector3((real_t)(ex + (px - ex) * q), (real_t)(ey + (py - ey) * q), (real_t)(ez + (pz - ez) * q)));
    it.mi->set_scale(Vector3(1, 1, 1) * (real_t)(k * q * it.d.boost));
    it.mi->set_visible(true);
    const double fog = lk::state().d.fogDensity;  // as hazed as the city would be at its true distance, but never past hazeMax
    const double f = std::min(it.d.hazeMax, 1 - std::exp(-d * fog));
    it.mat->set_shader_parameter("fogDensity", (float)(f > 0 ? -std::log(1 - f) / std::max(R, d * k * q) : 0.0));
    it.mat->set_shader_parameter("camPos", eyeTS); it.mat->set_shader_parameter("eye", eyeTS);
  }
}
}  // namespace cityport
