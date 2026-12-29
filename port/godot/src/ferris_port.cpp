// ferris_port.cpp — see ferris_port.h. Counterpart: render/sf/ferris.ts FerrisWheel (constructor, update) over geo/ferris.hpp.
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "ferris_port.h"
#include "game/ferris_ride.hpp"
#include "quality.h"
#include "../../geo/ferris.hpp"
#include "places/ferris_wheels.hpp"

#include <cstdlib>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace cityport {
using namespace godot;
namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct FerrisPort::Impl {
  Node3D* parent = nullptr; gp::GroundMats* mats = nullptr; geo::CityData* cd = nullptr;
  bool on = false, has = false, isBuilt = false, isShown = false, log = false;
  geo::ferris::Wheel wheel; std::unique_ptr<geo::game::FerrisRide> ride; double TILE = 200; double px = 0, pz = 0; std::string tileKey;
  Node3D* root = nullptr; MeshInstance3D* rim = nullptr; std::vector<MeshInstance3D*> cabins; long tris = 0;

  MeshInstance3D* addPart(Node3D* to, const std::string& name, const geo::MeshBuilder& mb) {
    gp::Part pt; pt.name = name; pt.mat = "cartoonStatic"; pt.tag = "solid"; pt.pri = 0;  // ferris.ts:339 cartoonMaterial(scene) group 3 (the landmarks' surface)
    pt.d = gp::pack(mb, true); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
    tris += (long)mb.indices.size() / 3;
    Node3D* nd = gp::makeNode(pt, mats->get(pt), String(name.c_str()));
    to->add_child(nd);
    return Object::cast_to<MeshInstance3D>(nd);
  }
  void build() {
    namespace fr = geo::ferris;
    const fr::WheelSpec& W = wheel.W;
    root = memnew(Node3D); root->set_name(String(("ferris:" + W.id).c_str())); parent->add_child(root);
    rim = addPart(root, W.id + ":wheel", fr::wheelMesh(W));
    MeshInstance3D* first = addPart(root, W.id + ":gondola0", W.traditional ? fr::cabinMesh() : fr::gondolaMesh());
    cabins.push_back(first);
    for (int i = 1; i < W.count; i++) {
      MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_name(String((W.id + ":gondola" + std::to_string(i)).c_str())); mi->set_mesh(first->get_mesh());
      root->add_child(mi); cabins.push_back(mi);
    }
    if (W.legs) {  // ferris.ts:355 Matrix.RotationY(face + PI) * Translation(x, ground, z)
      MeshInstance3D* legs = addPart(root, W.id + ":legs", fr::legsMesh(W));
      legs->set_transform(Transform3D(Basis::from_euler(Vector3(0, (real_t)(wheel.face() + M_PI), 0)), Vector3((real_t)wheel.bx, (real_t)wheel.by, (real_t)wheel.bz)));
    }
    isBuilt = true;
    if (log) std::fprintf(stderr, "[ferris] %s built at (%.1f, %.1f) ground %.1f: %ld triangles\n", W.id.c_str(), wheel.bx, wheel.bz, wheel.by, tris);
  }
  void pose() {
    namespace fr = geo::ferris;
    const double yaw = wheel.yaw();
    const geo::V3 hub = wheel.toWorld(0, 0, 0);  // ferris.ts:312 RotationZ(angle) * RotationY(yaw) * Translation(hub): Babylon's yaw-pitch-roll = Godot YXZ
    rim->set_transform(Transform3D(Basis::from_euler(Vector3(0, (real_t)yaw, (real_t)wheel.angle)), Vector3((real_t)hub[0], (real_t)hub[1], (real_t)hub[2])));
    for (int i = 0; i < wheel.W.count; i++) {  // :320 hung from its pivot, upright, swaying a little as it goes over the top
      const geo::V3 p = wheel.pivot(i);
      cabins[(size_t)i]->set_transform(Transform3D(Basis::from_euler(Vector3(0, (real_t)yaw, (real_t)wheel.sway(i))), Vector3((real_t)p[0], (real_t)p[1], (real_t)p[2])));
    }
  }
};

FerrisPort::FerrisPort(Node3D* parent, gp::GroundMats* mats, geo::CityData& cd) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.cd = &cd; m.TILE = cd.TILE; m.log = envOn("GP_FERRISLOG");
  m.on = gq::cfg().ferris && !envOn("GP_NOFERRIS") && !envOn("GP_NOEXTRAS");
  if (!m.on) return;
  const geo::Projection pr({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
  // the wheel that stands near this map; most cities have none
  constexpr double NEAR = 60000;   // m
  m.on = false;
  for (const geo::ferris::WheelSpec& w : cd.profile->places<geo::places::FerrisWheels>().wheels)
    if (const auto at = pr.toLocal({w.lat, w.lon}); std::hypot(at.x, at.z) < NEAR) { m.wheel.W = w; m.on = true; }
  if (!m.on) return;
  const auto p = pr.toLocal({m.wheel.W.lat, m.wheel.W.lon});
  m.px = p.x; m.pz = p.z; m.has = true; m.ride.reset(new geo::game::FerrisRide(m.wheel));
  m.tileKey = geo::tileKeyStr(std::floor(p.x / m.TILE), std::floor(p.z / m.TILE));
}
FerrisPort::~FerrisPort() {}
geo::game::BoardRide* FerrisPort::ride() { return I && I->ride ? I->ride.get() : nullptr; }
bool FerrisPort::built() const { return I && I->isBuilt; }
bool FerrisPort::shown() const { return I && I->isShown; }
long FerrisPort::triangles() const { return I ? I->tris : 0; }
bool FerrisPort::where(double& x, double& z) const { if (!I || !I->has) return false; x = I->px; z = I->pz; return true; }

void FerrisPort::update(double dt, double x, double z) {
  Impl& m = *I;
  if (!m.on || !m.has) return;
  const double range = gq::cfg().ferrisRange;
  const bool near = std::hypot(x - m.px, z - m.pz) < range || envOn("GP_FERRISFORCE");
  if (!m.isBuilt) {
    static const bool force = envOn("GP_FERRISFORCE");  // (test aid: build it wherever the rider is, tile loaded or not, to run the build and the pose)
    if (!force && (!near || !m.cd->has(m.tileKey))) return;  // (the wheel's own tile must be loaded: the ground under it is its foot)
    m.wheel.bx = m.px; m.wheel.bz = m.pz; m.wheel.by = m.cd->heightAt(m.px, m.pz);
    m.build();
  }
  if (near != m.isShown) { m.root->set_visible(near); m.isShown = near; }
  m.ride->ready = near;
  if (!near) return;
  m.wheel.update(std::min(dt, 0.25)); m.ride->turned(std::min(dt, 0.25));
  m.pose();
}
}  // namespace cityport
