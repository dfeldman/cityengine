// skyline_port.cpp — see skyline_port.h. Counterpart: render/landmarks.ts constructor's skyline loop (skyMaterial, mesh) and placeSkyline; game.ts withRuntimeSkyline.
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "skyline_port.h"
#include "skyline_geo.h"
#include "quality.h"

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
constexpr double SKYLINE_PLACE_R = 800, SKYLINE_SINK = 3;  // landmarks.ts:969-973 (SKYLINE_R = 80 is the TS's own final radius: here R = frac x the far plane)
constexpr double FAR_FRAC = 0.8;
}

struct SkylinePort::Impl {
  Node3D* parent = nullptr; gp::GroundMats* mats = nullptr; GroundAt groundAt;
  struct Item { sky::Item d; double x = 0, z = 0; MeshInstance3D* mi = nullptr; Ref<ShaderMaterial> mat; };
  std::vector<Item> items; long tris = 0; double frac = FAR_FRAC; bool log = false;
};

SkylinePort::SkylinePort(Node3D* parent, gp::GroundMats* mats, const std::string& root, const std::string& cityId, GroundAt groundAt) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.groundAt = std::move(groundAt); m.log = envOn("GP_SKYLOG");
  if (const char* f = std::getenv("GP_SKYFAR")) m.frac = std::atof(f);
  if (!gq::cfg().farClusters || envOn("GP_NOFARCLUSTERS") || envOn("GP_NOEXTRAS")) return;
  geo::Json index;
  try { index = geo::Json::parse(geo::cityReadFile(root + "/public/cities/" + cityId + "/v3/index.json")); } catch (const std::exception&) { return; }
  if (!(index["region"].type == geo::Json::Str && index["region"].s == "san-francisco")) return;  // game.ts:82 withRuntimeSkyline: San Francisco only
  std::vector<sky::Item> v;
  if (!sky::buildFar(root, gq::cfg().farClusterMinH, v)) { std::fprintf(stderr, "[skyline] src/city/sf/far/*.json missing: no far clusters\n"); return; }
  const geo::Projection pr({index["origin"]["lat"].n, index["origin"]["lon"].n});
  for (sky::Item& d : v) {
    if (d.indices.empty()) continue;
    Impl::Item it; const auto p = pr.toLocal({d.lat, d.lon}); it.x = p.x; it.z = p.z;
    geo::MeshBuilder mb; mb.positions = d.positions; mb.normals = d.normals; mb.uvs = d.uvs; mb.colors = d.colors; mb.indices = d.indices;
    gp::Part pt; pt.name = "skyline:" + d.name; pt.mat = "cartoonStatic"; pt.tag = "solid"; pt.pri = 0;
    pt.d = gp::pack(mb, true); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
    Ref<ShaderMaterial> base = m.mats->get(pt);  // landmarks.ts:1258 skyMaterial: one material per stand-in, each fogged for its own true distance
    it.mat = base->duplicate();
    it.mi = memnew(MeshInstance3D); it.mi->set_name(String(pt.name.c_str())); it.mi->set_mesh(pt.mesh); it.mi->set_material_override(it.mat);
    it.mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); it.mi->set_visible(false);
    parent->add_child(it.mi);
    m.tris += (long)d.indices.size() / 3;
    if (m.log) std::fprintf(stderr, "[skyline] %s anchor local (%.0f, %.0f) ground %.1f height %.0f: %zu triangles\n", d.name.c_str(), it.x, it.z, d.ground, d.heightM, d.indices.size() / 3);
    d.positions.clear(); d.normals.clear(); d.uvs.clear(); d.colors.clear(); d.indices.clear();
    it.d = std::move(d); m.items.push_back(std::move(it));
  }
  std::fprintf(stderr, "[skyline] %zu far stand-ins (Oakland, Emeryville, Berkeley, Burlingame, port cranes), %ld triangles, min height %.0f m\n", m.items.size(), m.tris, gq::cfg().farClusterMinH);
}
SkylinePort::~SkylinePort() {}
int SkylinePort::count() const { return I ? (int)I->items.size() : 0; }
long SkylinePort::triangles() const { return I ? I->tris : 0; }

// landmarks.ts:2029 placeSkyline, with R = frac x the far plane in place of SKYLINE_R
void SkylinePort::update(Camera3D* cam, double ex, double ey, double ez) {
  Impl& m = *I;
  if (m.items.empty() || !cam) return;
  const double R = m.frac * (double)cam->get_far();
  const double P = SKYLINE_PLACE_R, q = R / P;
  const Vector3 eyeTS((real_t)ex, (real_t)ey, (real_t)ez);
  for (Impl::Item& it : m.items) {
    const double dx = it.x - ex, dy = it.d.ground - ey, dz = it.z - ez;  // (baseY = sea + ground, sea 0: game.ts:84)
    const double d = std::sqrt(dx * dx + dy * dy + dz * dz);
    const double k = P / std::max(P, d);
    const double px = ex + dx * k, pz = ez + dz * k;
    double py = ey + dy * k;
    if (m.groundAt) { const double g = m.groundAt(px, pz); if (std::isfinite(g)) py = std::min(py, g - SKYLINE_SINK); }  // never above the ground it is drawn over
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
